"""Experimental shared arm weighting across concentric garment sleeves; preserve R1 unchanged."""
import bpy,sys,numpy as np,json
from pathlib import Path
from mathutils import Vector
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
from build_rig import mesh_islands
from rig_math import ease
from render_preview import set_clip

def sleeve_island(points,ids,rig):
    """Select only disconnected sleeve layers near the lower arm; never skin/body/torso."""
    if len(ids)<25 or len(ids)>500:return None
    q=points[ids];center=Vector(q.mean(0))
    side='l' if center.x>0 else 'r'
    bone=rig.data.bones['lowerarm_'+side]
    axis=bone.tail_local-bone.head_local
    t=(center-bone.head_local).dot(axis)/axis.length_squared
    distance=(center-(bone.head_local+axis*t)).length
    if .12<t<.88 and distance<.14 and abs(center.x)>.20 and q[:,2].max()-q[:,2].min()>.08:
        return side
    return None

def apply(mesh,rig):
    """Use one smooth longitudinal weight field for the three overlapping sleeve layers."""
    points=np.array([v.co[:] for v in mesh.data.vertices]);count=0
    for ids in mesh_islands(mesh):
        side=sleeve_island(points,ids,rig)
        if side is None:continue
        bone=rig.data.bones['lowerarm_'+side];axis=bone.tail_local-bone.head_local
        # The sleeve layers share lower-arm pose except for a short elbow blending region.
        for i in ids:
            p=mesh.data.vertices[i].co
            t=(p-bone.head_local).dot(axis)/axis.length_squared
            w=ease((t+.18)/.48)
            for x in list(mesh.data.vertices[i].groups):mesh.vertex_groups[x.group].remove([i])
            if w>1e-6:mesh.vertex_groups['lowerarm_'+side].add([i],w,'REPLACE')
            if w<1-1e-6:mesh.vertex_groups['upperarm_'+side].add([i],1-w,'REPLACE')
            count+=1
    return count

def main():
    """Render the same QA studio after modifying only the selected vertices."""
    out=HERE/'sleeve_study';out.mkdir(exist_ok=True)
    records={sex:apply(bpy.data.objects[sex],bpy.data.objects[sex+'_rig']) for sex in ('female','male')}
    assert all(200<=v<=700 for v in records.values()),records
    for sex in records:
        mesh=bpy.data.objects[sex]
        assert all(abs(sum(g.weight for g in v.groups)-1)<1e-5 and len(v.groups)<=4 for v in mesh.data.vertices)
    scene=bpy.context.scene
    scene.render.resolution_x=1440;scene.render.resolution_y=1000;scene.cycles.samples=16;scene.cycles.use_denoising=False
    for clip,frame in [('idle',1),('axe_chop_r_to_l',11),('pick_down',15)]:
        set_clip(clip,frame)
        scene.render.filepath=str(out/(clip+'.png'))
        bpy.ops.render.render(write_still=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(out/'SleeveStudy.blend'),compress=True)
    (out/'SleeveStudy.json').write_text(json.dumps(records,indent=2))
    print(records)
if __name__=='__main__':main()
