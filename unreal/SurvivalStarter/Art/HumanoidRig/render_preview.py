"""Render actual Blender poses for inspection, not Unreal gameplay evidence."""
import bpy,sys,math
from pathlib import Path
from mathutils import Vector
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
from rig_math import CLIPS

def set_clip(name,frame):
    """Select the same clip and frame for both visible body types."""
    for sex in ('female','male'):
        rig=bpy.data.objects[sex+'_rig']
        rig.animation_data.action=bpy.data.actions[sex+'_'+name]
    bpy.context.scene.frame_set(frame)
    bpy.context.view_layer.update()

def render(name,frame,output):
    """Render a single scene pose with the original asset palette."""
    set_clip(name,frame)
    scene=bpy.context.scene
    scene.render.filepath=str(output/f'{name}_{frame:02}.png')
    bpy.ops.render.render(write_still=True)

def main():
    """Generate an inspection strip at rest, anticipation and contact."""
    scene=bpy.context.scene
    out=Path(bpy.data.filepath).parent/'preview';out.mkdir(exist_ok=True)
    scene.render.resolution_x=960;scene.render.resolution_y=720;scene.render.resolution_percentage=100
    scene.render.engine='CYCLES';scene.cycles.samples=6
    scene.cycles.use_denoising=False
    for name,frame in [('idle',1),('walk',9),('chop_down',12),('chop_down',20),
                       ('slash_r_to_l',11),('slash_r_to_l',18),('crouch_idle',1)]:
        render(name,frame,out)
if __name__=='__main__':main()
