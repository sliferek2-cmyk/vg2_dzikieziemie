"""Render actual rigged character morph targets at neutral and sample presets."""
from pathlib import Path
import bpy
import sys
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
from profile_morphs import morph_names

def render_preset(name,values,folder):
    """Apply the same sample values to both meshes and render a labeled preset."""
    for sex in ('female','male'):
        mesh=bpy.data.objects[sex]
        for target in morph_names():
            mesh.data.shape_keys.key_blocks[target].value=values.get(target,0.)
        rig=bpy.data.objects[sex+'_rig']
        rig.animation_data.action=bpy.data.actions[sex+'_idle']
    scene=bpy.context.scene
    scene.frame_set(1);bpy.context.view_layer.update()
    scene.render.filepath=str(folder/(name+'.png'))
    bpy.ops.render.render(write_still=True)

def main():
    """Render a neutral, stocky and slender adult appearance comparison."""
    folder=Path(bpy.data.filepath).parent/'morph_preview';folder.mkdir(exist_ok=True)
    s=bpy.context.scene;s.render.engine='CYCLES';s.cycles.samples=10;s.cycles.use_denoising=False
    s.camera.data.ortho_scale=2.65
    for name,preset in [('Neutral',{}),('Strong build',{'build_max':1,'shoulders_max':1,'chest_max':1,
            'jaw_max':.6,'thigh_max':.7,'calf_max':.5}),
            ('Slender build',{'build_min':1,'waist_min':1,'shoulders_min':.5,'proportion_max':.7,
            'jaw_min':.7,'face_min':.5,'thigh_min':.5})]:
        render_preset(name,preset,folder)
if __name__=='__main__':main()
