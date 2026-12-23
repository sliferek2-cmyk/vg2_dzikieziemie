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
    name=filename.stem.replace("T_IronOrc_","T_IronOrcV2_"); package=f"{TEXTURES}/{name}"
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


def create_orc_trial(folder):
    """Combine stable per-part UVs with vertex tint and packed surface properties."""
    import OrcAtlas
    name="M_OrcAsh"
    if unreal.EditorAssetLibrary.does_asset_exist(f"{MATERIALS}/{name}"):
        return
    folder.mkdir(exist_ok=True,parents=True)
    maps=[import_texture(p) for p in OrcAtlas.generate(folder)]
    mat=unreal.AssetToolsHelpers.get_asset_tools().create_asset(name,MATERIALS,unreal.Material,unreal.MaterialFactoryNew())
    mat.set_editor_property("two_sided",True)
    edit=unreal.MaterialEditingLibrary
    tint=edit.create_material_expression(mat,unreal.MaterialExpressionVertexColor,-670,-210)
    multiply=edit.create_material_expression(mat,unreal.MaterialExpressionMultiply,-290,-80)
    samples=[]
    for i,texture in enumerate(maps):
        node=edit.create_material_expression(mat,unreal.MaterialExpressionTextureSample,-670,300*i)
        node.set_editor_property("texture",texture)
        node.set_editor_property("sampler_type",unreal.MaterialSamplerType.SAMPLERTYPE_MASKS if i else unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
        samples.append(node)
    checked_connect(tint,"",multiply,"A")
    checked_connect(samples[0],"",multiply,"B")
    props=unreal.MaterialProperty
    for node,pin,prop in [(multiply,"",props.MP_BASE_COLOR),(samples[1],"R",props.MP_ROUGHNESS),(samples[1],"G",props.MP_METALLIC)]:
        if not edit.connect_material_property(node,pin,prop):
            raise RuntimeError("Orc shader property connection failed")
    edit.recompile_material(mat)
    if not unreal.EditorAssetLibrary.save_loaded_asset(mat,False):
        raise RuntimeError("Orc material save failed")
    unreal.log("OrcTrial: packed material and both maps saved")


def create_iron_orc():
    """Combine stable per-part UVs with vertex tint and packed surface properties."""
    name="M_IronOrcV2"
    if unreal.EditorAssetLibrary.does_asset_exist(f"{MATERIALS}/{name}"):
        return
    maps=[import_texture(HERE/"IronOrc"/f"T_IronOrc_{suffix}.jpg") for suffix in ("D","R","N")]
    mat=unreal.AssetToolsHelpers.get_asset_tools().create_asset(name,MATERIALS,unreal.Material,unreal.MaterialFactoryNew())
    mat.set_editor_property("two_sided",True)
    edit=unreal.MaterialEditingLibrary
    tint=edit.create_material_expression(mat,unreal.MaterialExpressionVertexColor,-670,-210)
    multiply=edit.create_material_expression(mat,unreal.MaterialExpressionMultiply,-290,-80)
    samples=[]
    for i,texture in enumerate(maps):
        node=edit.create_material_expression(mat,unreal.MaterialExpressionTextureSample,-670,300*i)
        node.set_editor_property("texture",texture)
        node.set_editor_property("sampler_type",(unreal.MaterialSamplerType.SAMPLERTYPE_COLOR,unreal.MaterialSamplerType.SAMPLERTYPE_MASKS,unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)[i])
        samples.append(node)
    checked_connect(tint,"",multiply,"A")
    checked_connect(samples[0],"",multiply,"B")
    props=unreal.MaterialProperty
    for node,pin,prop in [(multiply,"",props.MP_BASE_COLOR),(samples[1],"R",props.MP_ROUGHNESS),(samples[1],"G",props.MP_METALLIC),(samples[2],"",props.MP_NORMAL)]:
        if not edit.connect_material_property(node,pin,prop):
            raise RuntimeError("Orc shader property connection failed")
    edit.recompile_material(mat)
    if not unreal.EditorAssetLibrary.save_loaded_asset(mat,False):
        raise RuntimeError("Orc material save failed")
    unreal.log("IronOrc: tangent normal, colour and masks saved")


def create_armour(folder):
    """Generate the three armour sets and verify connections in the editor."""
    import ArmourWear
    for kind,label in enumerate(ArmourWear.NAMES):
        name="M_DZPatina"+label
        if not unreal.EditorAssetLibrary.does_asset_exist(f"{MATERIALS}/{name}"):
            build_armour(name,[import_texture(path) for path in ArmourWear.generate(folder,kind)])
        unreal.log("Fitted PBR ready "+name)


def build_armour(name,maps):
    """Wire tangent normals and linear RMA channels independently of vertex colour."""
    mat=unreal.AssetToolsHelpers.get_asset_tools().create_asset(name,MATERIALS,unreal.Material,unreal.MaterialFactoryNew())
    mat.set_editor_property("two_sided",True)
    edit=unreal.MaterialEditingLibrary
    tint=edit.create_material_expression(mat,unreal.MaterialExpressionVertexColor,-670,-210)
    multiply=edit.create_material_expression(mat,unreal.MaterialExpressionMultiply,-290,-80)
    samples=[]
    for i,texture in enumerate(maps):
        node=edit.create_material_expression(mat,unreal.MaterialExpressionTextureSample,-670,300*i)
        node.set_editor_property("texture",texture)
        node.set_editor_property("sampler_type",(unreal.MaterialSamplerType.SAMPLERTYPE_COLOR,unreal.MaterialSamplerType.SAMPLERTYPE_MASKS,unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)[i])
        samples.append(node)
    checked_connect(tint,"",multiply,"A")
    checked_connect(samples[0],"",multiply,"B")
    props=unreal.MaterialProperty
    for node,pin,prop in [(multiply,"",props.MP_BASE_COLOR),(samples[1],"R",props.MP_ROUGHNESS),(samples[1],"G",props.MP_METALLIC),(samples[2],"",props.MP_NORMAL),(samples[1],"B",props.MP_AMBIENT_OCCLUSION)]:
        if not edit.connect_material_property(node,pin,prop):
            raise RuntimeError("Armour shader property connection failed")
    edit.recompile_material(mat)
    if not unreal.EditorAssetLibrary.save_loaded_asset(mat,False):
        raise RuntimeError("Armour material save failed")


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
    if "-DZOrcs" in unreal.SystemLibrary.get_command_line():
        create_orc_trial(saved/"OrcTrial")
        create_iron_orc()
        create_armour(saved/"ArmourWear")
    expected=[f"{MATERIALS}/M_{name}" for name in (*SURFACES,*FORGE)]+[f"{TEXTURES}/{f.stem}" for f in files+icons+extra]
    if not all(unreal.EditorAssetLibrary.does_asset_exist(asset) for asset in expected):
        raise RuntimeError("SurvivalArt import incomplete")
    stamp.write_text(json.dumps({"signature":source_signature(),"materials":len(SURFACES),"textures":len(files),"icons":len(icons),"forgeMaps":len(extra),"forgeMaterials":len(FORGE)},indent=2),encoding="utf-8")
    unreal.log(f"SurvivalArt: verified {len(SURFACES)} materials and {len(files)} textures and {len(icons)} icons plus {len(extra)} forge maps")


if __name__=="__main__":
    main()
