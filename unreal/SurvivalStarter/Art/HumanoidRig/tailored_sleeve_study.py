"""Experimental fitted sleeve geometry; test separate garment, not a replacement rig."""
import bpy,sys,numpy as np,math,json
from pathlib import Path
from mathutils import Vector
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
from refine_sleeves import sleeve_island
from build_rig import mesh_islands
from rig_math import ease
from render_preview import set_clip

def make_sleeve(mesh,rig,side,sex):
    """Build a continuous tapered garment spanning the elbow with shared ring weights."""
    upper=rig.data.bones['upperarm_'+side]
    lower=rig.data.bones['lowerarm_'+side]
    # Fit the long sleeve over the existing upper arm fabric, then taper to the wrist.
    rings=[(-1.06,.044),(-.96,.053),(-.85,.064),(-.70,.071),(-.60,.073),(-.35,.072),(-.12,.069),(0,.068),
           (.16,.064),(.36,.060),(.58,.055),(.80,.050),(.91,.047),(.94,.048)]
    if sex=='male':rings=[(t,r*1.10) for t,r in rings]
    verts=[];faces=[];params=[]
    for t,r in rings:
        if t<0:
            center=upper.tail_local+(upper.tail_local-upper.head_local)*t
            direction=(upper.tail_local-upper.head_local).normalized()
        else:
            center=lower.head_local+(lower.tail_local-lower.head_local)*t
            direction=(lower.tail_local-lower.head_local).normalized()
        if abs(t)<.17:
            blend=ease((t+.17)/.34)
            direction=((upper.tail_local-upper.head_local).normalized()*(1-blend)+(lower.tail_local-lower.head_local).normalized()*blend).normalized()
        x=direction.cross(Vector((0,1,0))).normalized()
        y=direction.cross(x).normalized()
        for i in range(24):
            angle=2*math.pi*i/24
            p=center+x*(r*math.cos(angle))+y*(r*.87*math.sin(angle))
            verts.append(tuple(p));params.append(t)
    for k in range(len(rings)-1):
        for i in range(24):
            a=k*24+i;b=k*24+(i+1)%24
            faces.append((a,b,b+24,a+24))
    data=bpy.data.meshes.new(sex+'_tailored_'+side);data.from_pydata(verts,[],faces);data.update()
    obj=bpy.data.objects.new(data.name,data);bpy.context.collection.objects.link(obj)
    obj.parent=rig;obj.matrix_parent_inverse=rig.matrix_world.inverted()
    obj.matrix_world=mesh.matrix_world.copy()
    # Use the original study's procedural cloth and cuff materials rather than a misleading atlas UV reuse.
    obj.data.materials.append(mesh.data.materials[1]);obj.data.materials.append(mesh.data.materials[3])
    for p in obj.data.polygons:p.use_smooth=True;p.material_index=int(p.index//24>=8)
    a=obj.vertex_groups.new(name=upper.name);b=obj.vertex_groups.new(name=lower.name)
    for i,t in enumerate(params):
        w=ease((t+.28)/.56)
        if w<1:a.add([i],1-w,'REPLACE')
        if w>0:b.add([i],w,'REPLACE')
    mod=obj.modifiers.new('Skin','ARMATURE');mod.object=rig;mod.use_deform_preserve_volume=True
    sub=obj.modifiers.new('Rounded cloth rings','SUBSURF');sub.levels=1;sub.render_levels=1
    smooth=obj.modifiers.new('Surface thickness','SOLIDIFY');smooth.thickness=.003
    return obj

def main():
    """Compare new clothing shape in actual idle and tool-use poses."""
    out=HERE/'sleeve_study';out.mkdir(exist_ok=True)
    hide=bpy.data.materials.new('Hidden QA overlay');hide.use_nodes=True
    nt=hide.node_tree;nt.nodes.clear();t=nt.nodes.new('ShaderNodeBsdfTransparent');o=nt.nodes.new('ShaderNodeOutputMaterial')
    nt.links.new(t.outputs[0],o.inputs['Surface'])
    for sex in ('female','male'):
        mesh=bpy.data.objects[sex];rig=bpy.data.objects[sex+'_rig']
        points=np.array([v.co[:] for v in mesh.data.vertices]);hidden=set()
        for ids in mesh_islands(mesh):
            if sleeve_island(points,ids,rig):hidden.update(ids)
        mesh.data.materials.append(hide);index=len(mesh.data.materials)-1
        for p in mesh.data.polygons:
            if all(i in hidden for i in p.vertices):p.material_index=index
        for side in ('l','r'):make_sleeve(mesh,rig,side,sex)
    scene=bpy.context.scene;scene.cycles.samples=16;scene.cycles.use_denoising=False
    for clip,frame in [('idle',1),('axe_chop_r_to_l',11),('pick_down',15)]:
        set_clip(clip,frame);scene.render.filepath=str(out/('tailored_'+clip+'.png'))
        bpy.ops.render.render(write_still=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(out/'TailoredSleeveStudy.blend'),compress=True)
if __name__=='__main__':main()
