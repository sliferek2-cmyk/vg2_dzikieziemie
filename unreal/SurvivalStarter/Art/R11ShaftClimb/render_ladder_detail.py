"""Render a close-up of the actual authored ladder aperture, not gameplay."""
import bpy,sys
from pathlib import Path
from mathutils import Vector

def main():
    """Load packed assembly and frame the side ladder without the east wall."""
    out=Path(sys.argv[sys.argv.index("--")+1])
    scene=bpy.context.scene
    for o in scene.objects:
        if o.name.startswith("Shaft_") and "SM_ShaftWall" in o.name and (o.location.x>0 or o.location.y<0):
            o.hide_render=True
    cam=scene.camera
    cam.location=(7,2.65,15.9)
    cam.rotation_euler=(Vector((0,3.1,12.8))-cam.location).to_track_quat("-Z","Y").to_euler()
    cam.data.ortho_scale=6.4
    light=bpy.data.lights.new("LadderDetail","AREA");light.energy=1200;light.shape="DISK";light.size=4
    lamp=bpy.data.objects.new("LadderDetail",light);scene.collection.objects.link(lamp);lamp.location=(3,1,16)
    lamp.rotation_euler=(Vector((0,3.3,12.5))-lamp.location).to_track_quat("-Z","Y").to_euler()
    scene.render.resolution_x=1000;scene.render.resolution_y=1000
    scene.cycles.samples=32;scene.cycles.use_denoising=False
    scene.render.filepath=str(out);bpy.ops.render.render(write_still=True)
if __name__=="__main__":main()
