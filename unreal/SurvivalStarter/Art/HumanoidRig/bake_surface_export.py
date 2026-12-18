"""Use the baked textures in a second Blender scene and export two atlas UV skeletal FBXs."""
import bpy,sys,json
from pathlib import Path
from mathutils import Vector
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
from build_rig import export_fbx
OUT=HERE/'surface_study'

def make_baked_material(mesh,sex,index,source):
    """Preserve material sections while using exported UV textures in the actual shader."""
    material=bpy.data.materials.new(f'{sex}_PBR_{index:02}');material.use_nodes=True
    material.diffuse_color=source.diffuse_color
    nt=material.node_tree;nt.nodes.clear()
    def node(kind,label,loc):
        """Create a named shader graph node."""
        n=nt.nodes.new(kind);n.label=label;n.location=loc;return n
    uv=node('ShaderNodeTexCoord','Atlas UV',(-680,0))
    bsdf=node('ShaderNodeBsdfPrincipled','Baked PBR',(20,0))
    out=node('ShaderNodeOutputMaterial','Surface',(330,0))
    nt.links.new(bsdf.outputs['BSDF'],out.inputs['Surface'])
    for i,name in enumerate(('BaseColor','Roughness','Normal')):
        texture=node('ShaderNodeTexImage',name,(-430,240-i*320));texture.image=bpy.data.images[sex+'_'+name]
        nt.links.new(uv.outputs['UV'],texture.inputs['Vector'])
        if name=='Normal':
            normal=node('ShaderNodeNormalMap','Tangent space',(-180,-460))
            normal.inputs['Strength'].default_value=.65;nt.links.new(texture.outputs['Color'],normal.inputs['Color'])
            nt.links.new(normal.outputs['Normal'],bsdf.inputs['Normal'])
        else:
            nt.links.new(texture.outputs['Color'],bsdf.inputs['Base Color' if name=='BaseColor' else 'Roughness'])
    if index==9:bsdf.inputs['Metallic'].default_value=.62
    if index in (0,8):bsdf.inputs['Subsurface Weight'].default_value=.035
    if index in (7,10,11,12,13):bsdf.inputs['Specular IOR Level'].default_value=.23
    if index in (1,2):bsdf.inputs['Sheen Weight'].default_value=.13
    return material

def main():
    """Render the baked materials, export skinned meshes and keep original source untouched."""
    scene=bpy.context.scene
    for sex in ('female','male'):
        mesh=bpy.data.objects[sex]
        original=list(mesh.data.materials)
        for i,source in enumerate(original):mesh.data.materials[i]=make_baked_material(mesh,sex,i,source)
        rig=bpy.data.objects[sex+'_rig']
        export_fbx(OUT/(sex+'_PBR_Skeletal.fbx'),rig,mesh)
        rig.animation_data.action=bpy.data.actions[sex+'_idle']
    scene.frame_set(1);bpy.context.view_layer.update()
    scene.render.filepath=str(OUT/'BakedPreview.png')
    bpy.ops.render.render(write_still=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(OUT/'HumanoidBakedPBR.blend'),compress=True)
    print('Baked atlas PBR material render and skeletal exports completed')

if __name__=='__main__':main()
