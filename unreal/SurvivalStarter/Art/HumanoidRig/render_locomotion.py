"""Render locomotion from actual R1 Blender actions, and measure ankle motion."""
import bpy,sys,json,math
from pathlib import Path
from mathutils import Vector
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
from rig_math import CLIPS
from render_preview import set_clip

def setup(scene):
    """Use a simple neutral studio floor and oblique camera for readable foot contact."""
    bpy.ops.mesh.primitive_plane_add(size=200,location=(0,0,-.015))
    floor=bpy.context.object;floor.name='QA studio floor'
    material=bpy.data.materials.new('StudioFloor');material.diffuse_color=(.08,.105,.115,1)
    floor.data.materials.append(material)
    scene.camera.location=(2.8,-6,2.3)
    scene.camera.rotation_euler=(Vector((0,0,.92))-scene.camera.location).to_track_quat('-Z','Y').to_euler()
    scene.camera.data.ortho_scale=3.45
    scene.render.engine='CYCLES';scene.cycles.samples=4;scene.cycles.use_denoising=False
    scene.render.resolution_x=720;scene.render.resolution_y=480;scene.render.resolution_percentage=100

def metrics(clip):
    """Record actual socket positions across every authored frame; do not infer foot planting."""
    values={}
    for sex in ('female','male'):
        rig=bpy.data.objects[sex+'_rig']
        values[sex]={s:[] for s in ('l','r')}
        for frame in range(1,CLIPS[clip][0]+2):
            set_clip(clip,frame)
            for s in ('l','r'):
                v=rig.matrix_world@rig.pose.bones['foot_'+s].head
                assert all(math.isfinite(x) for x in v)
                values[sex][s].append(tuple(v))
    result={}
    for sex,feet in values.items():
        result[sex]={s:{'ankle_min_z_m':round(min(p[2] for p in points),4),
                        'ankle_max_z_m':round(max(p[2] for p in points),4),
                        'stride_range_m':round(max(p[1] for p in points)-min(p[1] for p in points),4),
                        'loop_delta_m':round((Vector(points[0])-Vector(points[-1])).length,6)}
                     for s,points in feet.items()}
    return result

def main():
    """Render five motion families from the action data, with in-place framing."""
    scene=bpy.context.scene;setup(scene)
    out=Path(bpy.data.filepath).parent/'locomotion_preview';out.mkdir(exist_ok=True)
    records={}
    for clip in ('walk','run','sprint','crouch_walk','jump'):
        records[clip]=metrics(clip)
        sub=out/clip;sub.mkdir(exist_ok=True)
        for i,frame in enumerate(range(1,CLIPS[clip][0]+2,2)):
            set_clip(clip,frame)
            scene.render.filepath=str(sub/f'{i:03}.png')
            bpy.ops.render.render(write_still=True)
    (out/'ankle_metrics.json').write_text(json.dumps(records,indent=2))
    print('Actual locomotion preview complete')
if __name__=='__main__':main()
