"""Attach existing original armory meshes to the humanoid grip for offline QA."""
import bpy,sys,math,argparse
from pathlib import Path
from mathutils import Vector,Matrix
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
from rig_math import CLIPS

def append_tool(file,name,rig,textures):
    """Append a model from the armory, preserving geometry and metre scale."""
    with bpy.data.libraries.load(str(file),link=False) as (source,destination):
        if name not in source.objects:raise KeyError(name)
        destination.objects=[name]
    obj=destination.objects[0];bpy.context.collection.objects.link(obj)
    obj.name=rig.name+'_'+name
    obj.parent=None;obj.rotation_euler=(0,0,0);obj.location=(0,0,0)
    # Armory geometry is authored in centimetres, with a butt-of-handle origin.
    obj.scale=(.01,.01,.01)
    for material in obj.data.materials:
        if not material or not material.use_nodes:continue
        for node in material.node_tree.nodes:
            if node.type=='TEX_IMAGE' and node.image and not node.image.packed_file:
                source=textures/Path(node.image.filepath).name
                if not source.is_file():raise FileNotFoundError(source)
                node.image.filepath=str(source);node.image.reload()
    return obj

def grip_transform(rig,obj,grip_height):
    """Build a rigid tool transform from the grip socket and align its shaft."""
    grip=rig.pose.bones['grip_r']
    m=rig.matrix_world@grip.matrix
    axis=m.to_quaternion()@Vector((0,1,0))
    blade=m.to_quaternion()@Vector((0,0,1))
    # Local +Z shaft, local +X blade face. Orthogonal frame preserves blade orientation.
    x=blade.normalized();z=axis.normalized();y=z.cross(x).normalized();x=y.cross(z).normalized()
    rotation=Matrix((x,y,z)).transposed().to_quaternion()
    obj.rotation_mode='QUATERNION';obj.rotation_quaternion=rotation
    obj.location=m.translation-axis*grip_height

def set_frame(rigs,tools,clip,frame,height):
    """Evaluate the animation first, then update both rigid grip attachments."""
    for sex,rig in rigs.items():rig.animation_data.action=bpy.data.actions[sex+'_'+clip]
    bpy.context.scene.frame_set(frame);bpy.context.view_layer.update()
    for sex,rig in rigs.items():grip_transform(rig,tools[sex],height)
    bpy.context.view_layer.update()

def main():
    """Render a short sequence of actual equipped Blender poses."""
    p=argparse.ArgumentParser()
    p.add_argument('--armory',type=Path,required=True);p.add_argument('--output',type=Path,required=True)
    p.add_argument('--textures',type=Path,required=True);p.add_argument('--clip',default='chop_down');p.add_argument('--tool',default='StoneAxe')
    p.add_argument('--height',type=float,default=.18)
    args=p.parse_args(sys.argv[sys.argv.index('--')+1:]);args.output.mkdir(parents=True,exist_ok=True)
    rigs={sex:bpy.data.objects[sex+'_rig'] for sex in ('female','male')}
    tools={sex:append_tool(args.armory,args.tool,rig,args.textures.resolve()) for sex,rig in rigs.items()}
    scene=bpy.context.scene;scene.render.engine='CYCLES';scene.cycles.samples=6
    scene.cycles.use_denoising=False;scene.render.resolution_x=960;scene.render.resolution_y=720;scene.render.resolution_percentage=100
    scene.camera.data.ortho_scale=3.6;scene.camera.location.z=1.12
    if args.tool in ('LongSword','Spear','FlintSpear'):
        rigs['female'].location.x=-1.25;rigs['male'].location.x=1.25
        scene.camera.data.ortho_scale=5.
    for frame in range(1,CLIPS[args.clip][0]+2):
        set_frame(rigs,tools,args.clip,frame,args.height)
        # Exact transform test: grip point remains at socket after evaluation.
        for sex,rig in rigs.items():
            pos=tools[sex].matrix_world@Vector((0,0,args.height*100))
            socket=rig.matrix_world@rig.pose.bones['grip_r'].head
            assert (pos-socket).length<1e-4,(pos,socket)
        scene.render.filepath=str(args.output/f'{frame:03}.png')
        bpy.ops.render.render(write_still=True)
if __name__=='__main__':main()
