"""Generate original procedural skin, cloth, leather and metal shaders; bake UV atlases.
This is a Blender material study, separate from the verified R1 animation bundle.
"""
import bpy,sys,json
from pathlib import Path
from mathutils import Vector
from math import floor

HERE=Path(__file__).resolve().parent
OUT=HERE/'surface_study'

def role(index):
    """Classify the original avatar's authored material IDs."""
    return 'skin' if index in (0,8) else 'cloth' if index in (1,2) else 'leather' if index==3 else 'hair' if index in (7,10,11,12,13) else 'metal' if index==9 else 'eye'

def shader(material,index):
    """Build physically motivated microtexture without external image dependencies."""
    base=tuple(material.diffuse_color[:3]);kind=role(index)
    cfg={
        'skin':(35.,440.,.12,.02,.53,.003),
        'cloth':(50.,510.,.25,.04,.86,.006),
        'leather':(28.,255.,.27,.06,.65,.005),
        'hair':(65.,350.,.23,.04,.69,.002),
        'metal':(45.,250.,.18,.08,.42,.002),
        'eye':(70.,440.,.09,.01,.28,.001)
    }[kind]
    broad,fine,contrast,micro,rough,depth=cfg
    material.use_nodes=True;nt=material.node_tree;nt.nodes.clear()
    def node(type,label,x,y):
        """Create and label one reusable shader graph node."""
        n=nt.nodes.new(type);n.label=label;n.location=(x,y);return n
    def connect(a,key,b,target):
        """Connect the declared shader sockets."""
        nt.links.new(a.outputs[key],b.inputs[target])
    uv=node('ShaderNodeTexCoord','Rest-space coordinates',-900,0)
    macro=node('ShaderNodeTexNoise','Natural dye / pigment variation',-680,250)
    macro.inputs['Scale'].default_value=broad;macro.inputs['Detail'].default_value=4
    connect(uv,'Object',macro,'Vector')
    surface=node('ShaderNodeTexNoise','Fine surface relief',-680,-80)
    surface.inputs['Scale'].default_value=fine;surface.inputs['Detail'].default_value=2
    connect(uv,'Object',surface,'Vector')
    ramp=node('ShaderNodeValToRGB','Subtle base-colour contrast',-420,240)
    for el,v in zip(ramp.color_ramp.elements,(1-contrast,1+contrast)):
        el.color=tuple(min(1,c*v) for c in base)+(1,)
    connect(macro,'Fac',ramp,'Fac')
    layer=ramp
    if kind=='cloth':
        weave_x=node('ShaderNodeTexWave','Warp',-680,-390);weave_x.bands_direction='X'
        weave_y=node('ShaderNodeTexWave','Weft',-680,-640);weave_y.bands_direction='Z'
        for wave in (weave_x,weave_y):
            wave.inputs['Scale'].default_value=185;wave.inputs['Distortion'].default_value=.9
            connect(uv,'Object',wave,'Vector')
        weave=node('ShaderNodeMath','Crossed fibers',-400,-400);weave.operation='MULTIPLY'
        connect(weave_x,'Color',weave,0);connect(weave_y,'Color',weave,1)
        micro_source=weave;micro_socket='Value'
    else:
        micro_source=surface;micro_socket='Fac'
    bump=node('ShaderNodeBump','Micro relief',-100,-100)
    bump.inputs['Strength'].default_value=.23 if kind=='cloth' else .17
    bump.inputs['Distance'].default_value=depth
    connect(micro_source,micro_socket,bump,'Height')
    bsdf=node('ShaderNodeBsdfPrincipled',kind.title(),140,200)
    bsdf.inputs['Roughness'].default_value=rough
    roughmap=node('ShaderNodeMapRange','Micro-roughness variation',-130,-350)
    roughmap.inputs['To Min'].default_value=max(.05,rough-.07)
    roughmap.inputs['To Max'].default_value=min(.98,rough+.07)
    connect(surface,'Fac',roughmap,'Value');connect(roughmap,'Result',bsdf,'Roughness')
    if kind=='hair':bsdf.inputs['Specular IOR Level'].default_value=.23
    if kind=='cloth':bsdf.inputs['Sheen Weight'].default_value=.13
    bsdf.inputs['Metallic'].default_value=.62 if kind=='metal' else 0
    if kind=='skin':bsdf.inputs['Subsurface Weight'].default_value=.035
    connect(layer,'Color',bsdf,'Base Color');connect(bump,'Normal',bsdf,'Normal')
    out=node('ShaderNodeOutputMaterial','Surface',460,200);connect(bsdf,'BSDF',out,'Surface')
    return kind

def make_uv(mesh):
    """Create a dedicated atlas UV channel without altering vertex order or weights."""
    bpy.ops.object.select_all(action='DESELECT');mesh.select_set(True);bpy.context.view_layer.objects.active=mesh
    if not mesh.data.uv_layers:mesh.data.uv_layers.new(name='SurfaceUV')
    bpy.ops.object.mode_set(mode='EDIT');bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.uv.smart_project(angle_limit=1.15,island_margin=.004)
    bpy.ops.object.mode_set(mode='OBJECT')
    assert all(0-1e-4<=c<=1+1e-4 for loop in mesh.data.uv_layers.active.data for c in loop.uv)

def bake_map(mesh,sex,scene,kind,name):
    """Bake a diffuse, tangent-space normal or roughness atlas in the rest geometry."""
    bpy.ops.object.select_all(action='DESELECT');mesh.select_set(True);bpy.context.view_layer.objects.active=mesh
    image=bpy.data.images.new(sex+'_'+name,width=1024,height=1024,alpha=False)
    if kind!='DIFFUSE':image.colorspace_settings.name='Non-Color'
    for mat in mesh.data.materials:
        nt=mat.node_tree
        target=nt.nodes.new('ShaderNodeTexImage');target.image=image;target.label='Exported '+name
        for n in nt.nodes:n.select=False
        target.select=True;nt.nodes.active=target
    arm=mesh.modifiers.get('Humanoid Skin');arm.show_viewport=False;arm.show_render=False
    scene.render.engine='CYCLES';scene.cycles.samples=6
    scene.render.bake.use_pass_direct=False;scene.render.bake.use_pass_indirect=False;scene.render.bake.use_pass_color=True
    scene.render.bake.margin=5
    try:
        scene.render.bake.normal_space='TANGENT'
        bpy.ops.object.bake(type=kind,target='IMAGE_TEXTURES')
    finally:
        arm.show_viewport=True;arm.show_render=True
    image.filepath_raw=str(OUT/(sex+'_'+name+'.png'));image.file_format='PNG';image.save();image.pack()
    return image

def main():
    """Author, bake and render both rigs without changing the existing R1 file."""
    OUT.mkdir(exist_ok=True)
    scene=bpy.context.scene
    report={}
    for sex in ('female','male'):
        mesh=bpy.data.objects[sex]
        before=(len(mesh.data.vertices),len(mesh.data.shape_keys.key_blocks))
        roles=[shader(mat,i) for i,mat in enumerate(mesh.data.materials)]
        make_uv(mesh)
        for kind,name in [('DIFFUSE','BaseColor'),('NORMAL','Normal'),('ROUGHNESS','Roughness')]:
            bake_map(mesh,sex,scene,kind,name)
        assert before==(len(mesh.data.vertices),len(mesh.data.shape_keys.key_blocks))
        report[sex]={'vertex_count':before[0],'morph_count':before[1]-1,'material_roles':roles,'uv_count':len(mesh.data.uv_layers.active.data),'atlas_size':1024,'maps':['BaseColor','Normal','Roughness']}
    scene.render.engine='CYCLES';scene.cycles.samples=24;scene.cycles.use_denoising=False
    scene.render.resolution_x=1440;scene.render.resolution_y=1000;scene.render.resolution_percentage=100
    scene.camera.data.ortho_scale=2.9
    scene.camera.location=(0,-6,1.15)
    scene.camera.rotation_euler=(Vector((0,0,.98))-scene.camera.location).to_track_quat('-Z','Y').to_euler()
    scene.render.filepath=str(OUT/'SurfacePreview.png')
    bpy.ops.render.render(write_still=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(OUT/'HumanoidSurfaceStudy.blend'),compress=True)
    (OUT/'SurfaceReport.json').write_text(json.dumps(report,indent=2))
    print('SURFACE STUDY COMPLETE: actual UV and PBR map bake for two skinned bodies')

if __name__=='__main__':main()
