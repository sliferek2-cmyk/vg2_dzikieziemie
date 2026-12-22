"""Reconstruct the original studio and both mesh inputs directly from game source."""
import bpy
from mathutils import Vector
from source_mesh import decode_avatar

def create_material(name,hex_color):
    """Create the original character swatch in Blender's linear working space."""
    mat=bpy.data.materials.new(name)
    mat.diffuse_color=tuple((a/255)**2.2 for a in bytes.fromhex(hex_color))+(1,)
    return mat

def prepare(source):
    """Build both original humanoid meshes and the inspection scene."""
    bpy.ops.wm.read_factory_settings(use_empty=True)
    s=bpy.context.scene
    for i,sex in enumerate(('female','male')):
        points,faces=decode_avatar(source,sex)
        mesh=bpy.data.meshes.new(sex);mesh.from_pydata(points,[],[f[1:] for f in faces]);mesh.update()
        obj=bpy.data.objects.new(sex,mesh);s.collection.objects.link(obj)
        obj.location.x=i*1.25-.625
        for j,color in enumerate(['bd8261','835238' if i else '235a59','353035','482f23','eee5cd',
                                  '397676','120e0c','3a231a','994a40','cb9349','382119','382119','382119','382119']):
            mesh.materials.append(create_material(str(j),color))
        for poly,f in zip(mesh.polygons,faces):
            poly.material_index=f[0];poly.use_smooth=True
    s.world=bpy.data.worlds.new('Studio');s.world.color=(.045,.055,.065)
    for position,power in [((-2,-3,3),235),((2,-2,2),84),((1,1,3),280)]:
        bpy.ops.object.light_add(type='AREA',location=position)
        light=bpy.context.object;light.data.energy=power;light.data.size=2
        light.rotation_euler=(Vector((0,0,1))-light.location).to_track_quat('-Z','Y').to_euler()
    bpy.ops.object.camera_add(location=(0,-6,1.05))
    camera=bpy.context.object;s.camera=camera;camera.rotation_euler=(1.570796,0,0)
    camera.data.type='ORTHO';camera.data.ortho_scale=3.1
    s.render.engine='CYCLES';s.cycles.samples=6;s.cycles.use_denoising=False
    s.render.resolution_x=960;s.render.resolution_y=720;s.render.resolution_percentage=100
