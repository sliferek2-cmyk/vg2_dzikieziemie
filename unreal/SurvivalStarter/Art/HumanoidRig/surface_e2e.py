"""Reopen the two actual textured FBXs and validate UV, skin, morph and material sections."""
import bpy,sys,json,math
from pathlib import Path
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
from blender_e2e import weights
from profile_morphs import morph_names
OUT=HERE/'surface_study'

def inspect_baked_scene():
    """Confirm packed textures and all original deformation data in the saved Blender file."""
    for sex in ('female','male'):
        mesh=bpy.data.objects[sex]
        assert len(mesh.data.shape_keys.key_blocks)==25
        assert mesh.modifiers['Humanoid Skin'].object==bpy.data.objects[sex+'_rig']
        assert len(mesh.data.uv_layers)==1
        for tex in ('BaseColor','Normal','Roughness'):
            img=bpy.data.images[sex+'_'+tex]
            assert tuple(img.size)==(1024,1024) and img.packed_file
        for mat in mesh.data.materials:
            images={n.image.name for n in mat.node_tree.nodes if n.type=='TEX_IMAGE'}
            assert {sex+'_'+t for t in ('BaseColor','Normal','Roughness')}==images

def roundtrip(sex):
    """Import the exported PBR skeletal FBX and independently inspect the topology."""
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(OUT/(sex+'_PBR_Skeletal.fbx')),use_anim=False)
    rigs=[o for o in bpy.data.objects if o.type=='ARMATURE']
    meshes=[o for o in bpy.data.objects if o.type=='MESH']
    assert len(rigs)==len(meshes)==1
    mesh=meshes[0];rig=rigs[0]
    assert len(rig.data.bones)==55
    assert {k.name for k in mesh.data.shape_keys.key_blocks}=={'Basis',*morph_names()}
    assert len(mesh.data.uv_layers)>=1
    uv=mesh.data.uv_layers.active
    assert len(uv.data)==len(mesh.data.loops)
    assert all(-.0001<=c<=1.0001 for x in uv.data for c in x.uv)
    weights(mesh)
    return {'bones':len(rig.data.bones),'morphs':len(mesh.data.shape_keys.key_blocks)-1,'UVLoops':len(uv.data),'material_sections':len(mesh.data.materials)}

def main():
    """Produce the diagnostic only after real Blender reopen and FBX round trips."""
    inspect_baked_scene()
    result={body:roundtrip(body) for body in ('female','male')}
    (OUT/'SurfaceE2E.json').write_text(json.dumps(result,indent=2))
    print('PBR scene packed images and both actual FBX roundtrips PASS')
if __name__=='__main__':main()
