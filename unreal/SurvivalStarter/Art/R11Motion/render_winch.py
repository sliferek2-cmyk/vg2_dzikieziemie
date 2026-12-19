"""Offline mechanical preview from actual R11 FBX meshes and distance-based rope geometry."""
import bpy,sys,math
from pathlib import Path
from mathutils import Vector
def mesh(p,name,z):
    """Import one original visual mesh without collision hulls."""
    bpy.ops.import_scene.fbx(filepath=str(p))
    visible=next(o for o in bpy.context.selected_objects if o.type=="MESH" and o.name==name)
    for o in list(bpy.context.selected_objects):
        if o!=visible:bpy.data.objects.remove(o,do_unlink=True)
    visible.location.z=z
    for m in visible.data.materials:
        if m:m.diffuse_color=(.25,.12,.05,1) if "Wood" in m.name else (.29,.32,.34,1)
    return visible
def shape(name,kind,loc,dimensions,parent=None):
    """Construct procedural comparison geometry matching the C++ visual sizes."""
    if kind=="cyl":bpy.ops.mesh.primitive_cylinder_add(radius=.5,depth=1,location=loc)
    else:bpy.ops.mesh.primitive_cube_add(size=1,location=loc)
    o=bpy.context.object;o.name=name;o.scale=dimensions
    if parent:o.parent=parent
    mat=bpy.data.materials.get("Metal") or bpy.data.materials.new("Metal");mat.diffuse_color=(.30,.33,.36,1);o.data.materials.append(mat)
    return o
def main():
    """Render upper six metres of the moving shaft; no UE runtime claim."""
    kit,out=map(Path,sys.argv[sys.argv.index("--")+1:]);out.mkdir(parents=True,exist_ok=True)
    bpy.ops.wm.read_factory_settings(use_empty=True);s=bpy.context.scene
    mesh(kit/"SM_ShaftHeadframe.fbx","SM_ShaftHeadframe",30)
    mesh(kit/"SM_ShaftRoomRingClimb.fbx","SM_ShaftRoomRingClimb",30)
    cabin=mesh(kit/"SM_LiftCabin.fbx","SM_LiftCabin",24)
    pivot=bpy.data.objects.new("WinchPivot",None);s.collection.objects.link(pivot);pivot.location.z=36.15
    drum=shape("Drum","cyl",(0,0,0),(.9,.9,.45),pivot);drum.rotation_euler.x=math.pi/2
    shape("SpokeX","box",(0,-.29,0),(1.35,.09,.09),pivot)
    shape("SpokeZ","box",(0,-.29,0),(.09,.09,1.35),pivot)
    rope=shape("Rope","cyl",(0,0,0),(.055,.055,1))
    for f,z in ((1,24),(31,30),(61,24)):
        cabin.location.z=z;cabin.keyframe_insert("location",frame=f)
        roof=z+2.65;rope.location.z=(36.15+roof)/2;rope.scale.z=36.15-roof
        rope.keyframe_insert("location",frame=f);rope.keyframe_insert("scale",frame=f)
        pivot.rotation_euler.y=z/.45;pivot.keyframe_insert("rotation_euler",frame=f)
    for o in (cabin,rope,pivot):
        for fc in o.animation_data.action.fcurves:
            for k in fc.keyframe_points:k.interpolation="LINEAR"
    bpy.ops.object.camera_add(location=(16,-20,35))
    c=bpy.context.object;c.rotation_euler=(Vector((0,0,31))-c.location).to_track_quat("-Z","Y").to_euler();c.data.type="ORTHO";c.data.ortho_scale=16;s.camera=c
    s.render.engine="BLENDER_WORKBENCH";s.display.shading.color_type="MATERIAL";s.render.resolution_x=720;s.render.resolution_y=720;s.render.fps=30
    s.frame_start=1;s.frame_end=61;s.frame_step=4;s.frame_set(1)
    bpy.ops.wm.save_as_mainfile(filepath=str(out/"R11_Winch.blend"),compress=True)
    s.render.image_settings.file_format="PNG";s.render.filepath=str(out/"winch_");bpy.ops.render.render(animation=True)
if __name__=="__main__":main()
