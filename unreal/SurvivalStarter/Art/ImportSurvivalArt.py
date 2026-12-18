"""Generate and import original textures into the dedicated UE editor asset namespace.
Run with UnrealEditor-Cmd -run=pythonscript -script=<this path>. Existing assets
are preserved, and a completion marker is written only after all imports succeed.
"""
import hashlib
import json
import sys
from pathlib import Path
import unreal

HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
from GenerateTextures import SURFACES, generate, generate_icons, FORGE, forge_maps

ROOT="/Game/SurvivalArt"
TEXTURES=ROOT+"/Textures"
MATERIALS=ROOT+"/Materials"


def source_signature():
    """Version the import using source bytes; changes invalidate the installer cache."""
    digest=hashlib.sha256()
    for name in ("GenerateTextures.py","ImportSurvivalArt.py"):
        digest.update((HERE/name).read_bytes())
    return digest.hexdigest()


def import_texture(filename):
    """Refresh only managed inventory sprites whose source digest changed."""
    name=filename.stem; package=f"{TEXTURES}/{name}"
    sprite=name in {f"T_Icon_{i}" for i in range(1,35)}
    tag="SurvivalIconSHA256"
    digest=hashlib.sha256(filename.read_bytes()).hexdigest() if sprite else ""
    existing=unreal.EditorAssetLibrary.load_asset(package) if unreal.EditorAssetLibrary.does_asset_exist(package) else None
    if existing is not None:
        if not isinstance(existing,unreal.Texture2D):
            raise RuntimeError(f"Existing asset is not a Texture2D: {package}")
        if not sprite or unreal.EditorAssetLibrary.get_metadata_tag(existing,tag)==digest:
            return existing
    task=unreal.AssetImportTask()
    for key,value in {"filename":str(filename),"destination_path":TEXTURES,"destination_name":name,
                      "automated":True,"replace_existing":sprite,"save":False}.items():
        task.set_editor_property(key,value)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    if sprite and not task.get_editor_property("imported_object_paths"):
        raise RuntimeError(f"Sprite import failed: {package}")
    texture=unreal.EditorAssetLibrary.load_asset(package)
    if not isinstance(texture,unreal.Texture2D):
        raise RuntimeError(f"Texture import failed: {package}")
    if name.endswith("_N"):
        texture.set_editor_property("compression_settings",unreal.TextureCompressionSettings.TC_NORMALMAP)
        texture.set_editor_property("srgb",False)
    elif name.endswith("_R"):
        texture.set_editor_property("compression_settings",unreal.TextureCompressionSettings.TC_MASKS)
        texture.set_editor_property("srgb",False)
    else:
        texture.set_editor_property("srgb",True)
    if sprite:
        unreal.EditorAssetLibrary.set_metadata_tag(texture,tag,digest)
    if not unreal.EditorAssetLibrary.save_loaded_asset(texture,False):
        raise RuntimeError(f"Texture save failed: {package}")
    return texture


def checked_connect(from_expression,output,to_expression,input_name):
    """Reject failed material graph connections explicitly."""
    if not unreal.MaterialEditingLibrary.connect_material_expressions(from_expression,output,to_expression,input_name):
        raise RuntimeError(f"Material connection failed: {input_name}")


INSTANCED={"Grass","Rain","Snow","Wind","Leaves","Bark","Ground","Stone","Timber","IronOre","CopperOre"}


def upgrade_instancing(name,mat):
    """Preserve existing shader graphs and save only a missing instance usage flag."""
    key="used_with_instanced_static_meshes"
    if name not in INSTANCED or not isinstance(mat,unreal.Material) or mat.get_editor_property(key):
        return
    mat.set_editor_property(key,True)
    unreal.MaterialEditingLibrary.recompile_material(mat)
    if not unreal.EditorAssetLibrary.save_loaded_asset(mat,False):
        raise RuntimeError(f"Cannot save instance usage for {name}")
    unreal.log(f"SurvivalArt: enabled instancing for {name}")


def make_material(name,textures):
    """Create one original PBR material referencing its own color, normal and roughness maps."""
    asset_name=f"M_{name}"; package=f"{MATERIALS}/{asset_name}"
    if unreal.EditorAssetLibrary.does_asset_exist(package):
        old=unreal.EditorAssetLibrary.load_asset(package)
        if not isinstance(old,unreal.MaterialInterface):
            raise RuntimeError(f"Unexpected asset type in {package}")
        upgrade_instancing(name,old)
        unreal.log(f"SurvivalArt: preserving existing {package}")
        return
    mat=unreal.AssetToolsHelpers.get_asset_tools().create_asset(asset_name,MATERIALS,unreal.Material,unreal.MaterialFactoryNew())
    if not mat:
        raise RuntimeError(f"Material creation failed: {package}")
    if name in INSTANCED:
        mat.set_editor_property("used_with_instanced_static_meshes",True)
    edit=unreal.MaterialEditingLibrary
    coords=edit.create_material_expression(mat,unreal.MaterialExpressionTextureCoordinate,-740,0)
    coords.set_editor_property("u_tiling",float((FORGE if name in FORGE else SURFACES)[name][2]))
    coords.set_editor_property("v_tiling",float((FORGE if name in FORGE else SURFACES)[name][2]))
    props=(("D",unreal.MaterialSamplerType.SAMPLERTYPE_COLOR,unreal.MaterialProperty.MP_BASE_COLOR),
           ("N",unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL,unreal.MaterialProperty.MP_NORMAL),
           ("R",unreal.MaterialSamplerType.SAMPLERTYPE_MASKS,unreal.MaterialProperty.MP_ROUGHNESS))
    for i,(suffix,sampler,prop) in enumerate(props):
        sample=edit.create_material_expression(mat,unreal.MaterialExpressionTextureSample,-420,i*260)
        sample.set_editor_property("texture",textures[f"T_{name}_{suffix}"])
        sample.set_editor_property("sampler_type",sampler)
        checked_connect(coords,"",sample,"UVs")
        if not edit.connect_material_property(sample,"R" if suffix=="R" else "",prop):
            raise RuntimeError(f"Material property connection failed: {package}/{suffix}")
    metallic=edit.create_material_expression(mat,unreal.MaterialExpressionConstant,-420,820)
    metallic.set_editor_property("r",.79 if name in ("Steel","Forged","Honed","Brass") else .18 if name in ("IronOre","CopperOre") else 0.)
    if not edit.connect_material_property(metallic,"",unreal.MaterialProperty.MP_METALLIC):
        raise RuntimeError(f"Material metallic connection failed: {package}")
    edit.recompile_material(mat)
    if not unreal.EditorAssetLibrary.save_loaded_asset(mat,False):
        raise RuntimeError(f"Material save failed: {package}")


def create_avatar_material():
    """Create the lit vertex-color shader used by the local appearance preview."""
    name="M_AvatarV1"
    if unreal.EditorAssetLibrary.does_asset_exist(f"{MATERIALS}/{name}"):
        return
    mat=unreal.AssetToolsHelpers.get_asset_tools().create_asset(name,MATERIALS,unreal.Material,unreal.MaterialFactoryNew())
    mat.set_editor_property("two_sided",True)
    edit=unreal.MaterialEditingLibrary
    node=edit.create_material_expression(mat,unreal.MaterialExpressionVertexColor,-320,0)
    if not edit.connect_material_property(node,"",unreal.MaterialProperty.MP_BASE_COLOR):
        raise RuntimeError("Avatar palette connection failed")
    edit.recompile_material(mat)
    if not unreal.EditorAssetLibrary.save_loaded_asset(mat,False):
        raise RuntimeError("Avatar shader save failed")


def create_avatar_preview_material():
    """Create a dedicated, light-independent, vertex-colour preview shader.

    The isolated scene capture may receive limited lighting on a fresh machine.
    Use an ambient term plus a fixed directional diffuse term; keep the world
    and original AvatarV1 material unchanged.
    """
    name="M_AvatarPreviewV2"
    package=f"{MATERIALS}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(package):
        old=unreal.EditorAssetLibrary.load_asset(package)
        if not isinstance(old,unreal.Material):
            raise RuntimeError(f"Unexpected avatar preview asset type: {package}")
        return
    mat=unreal.AssetToolsHelpers.get_asset_tools().create_asset(name,MATERIALS,unreal.Material,unreal.MaterialFactoryNew())
    if not mat:
        raise RuntimeError("Avatar preview shader creation failed")
    mat.set_editor_property("two_sided",True)
    mat.set_editor_property("shading_model",unreal.MaterialShadingModel.MSM_UNLIT)
    edit=unreal.MaterialEditingLibrary
    def node(kind,x,y):
        """Create a material node with a deterministic editor position."""
        return edit.create_material_expression(mat,kind,x,y)
    def scalar(value,x,y):
        """Create an explicit scalar constant for the ambient/diffuse terms."""
        result=node(unreal.MaterialExpressionConstant,x,y)
        result.set_editor_property("r",value)
        return result
    color=node(unreal.MaterialExpressionVertexColor,-740,-260)
    normal=node(unreal.MaterialExpressionPixelNormalWS,-1120,0)
    light=node(unreal.MaterialExpressionConstant3Vector,-1120,220)
    light.set_editor_property("constant",unreal.LinearColor(.70,-.35,.62,1.0))
    dot=node(unreal.MaterialExpressionDotProduct,-900,40)
    checked_connect(normal,"",dot,"A")
    checked_connect(light,"",dot,"B")
    saturate=node(unreal.MaterialExpressionSaturate,-700,40)
    checked_connect(dot,"",saturate,"")
    diffuse=node(unreal.MaterialExpressionMultiply,-480,70)
    checked_connect(saturate,"",diffuse,"A")
    checked_connect(scalar(.45,-700,220),"",diffuse,"B")
    ambient=node(unreal.MaterialExpressionAdd,-260,60)
    checked_connect(diffuse,"",ambient,"A")
    checked_connect(scalar(.55,-480,280),"",ambient,"B")
    lit_color=node(unreal.MaterialExpressionMultiply,-40,-120)
    checked_connect(color,"",lit_color,"A")
    checked_connect(ambient,"",lit_color,"B")
    if not edit.connect_material_property(lit_color,"",unreal.MaterialProperty.MP_EMISSIVE_COLOR):
        raise RuntimeError("Avatar preview shader emissive connection failed")
    edit.recompile_material(mat)
    if not unreal.EditorAssetLibrary.save_loaded_asset(mat,False):
        raise RuntimeError("Avatar preview shader save failed")


def main():
    """Generate sources, import every map, build every material and publish a success marker."""
    saved=Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir())).resolve()
    stamp=saved/"SurvivalArtImport.json"
    if stamp.exists():
        stamp.unlink()
    files=generate(saved/"SurvivalArtSources")
    icons=generate_icons(saved/"SurvivalArtSources")
    for folder in (TEXTURES,MATERIALS):
        if not unreal.EditorAssetLibrary.does_directory_exist(folder):
            if not unreal.EditorAssetLibrary.make_directory(folder):
                raise RuntimeError(f"Cannot create asset directory {folder}")
    extra=forge_maps(saved/"SurvivalArtSources",1024)
    textures={file.stem:import_texture(file) for file in files+icons+extra}
    for name in (*SURFACES,*FORGE):
        make_material(name,textures)
    create_avatar_material()
    create_avatar_preview_material()
    expected=[f"{MATERIALS}/M_{name}" for name in (*SURFACES,*FORGE)]+[f"{TEXTURES}/{f.stem}" for f in files+icons+extra]
    expected.extend([f"{MATERIALS}/M_AvatarV1",f"{MATERIALS}/M_AvatarPreviewV2"])
    if not all(unreal.EditorAssetLibrary.does_asset_exist(asset) for asset in expected):
        raise RuntimeError("SurvivalArt import incomplete")
    stamp.write_text(json.dumps({"signature":source_signature(),"materials":len(SURFACES),"textures":len(files),"icons":len(icons),"forgeMaps":len(extra),"forgeMaterials":len(FORGE)},indent=2),encoding="utf-8")
    unreal.log(f"SurvivalArt: verified {len(SURFACES)} materials and {len(files)} textures and {len(icons)} icons plus {len(extra)} forge maps")


if __name__=="__main__":
    main()
