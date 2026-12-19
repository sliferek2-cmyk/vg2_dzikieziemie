"""Opt-in Unreal Editor importer. Requires generated kit; never overwrites existing assets.
Run via UnrealEditor-Cmd -run=pythonscript -script=<path> with RUIN_KIT_DIR set.
"""
import json, os, hashlib
from pathlib import Path
import unreal

ROOT="/Game/SurvivalArt/RuinsV1"
KIT=Path(os.environ["RUIN_KIT_DIR"]).resolve()
E=unreal.EditorAssetLibrary
TOOLS=unreal.AssetToolsHelpers.get_asset_tools()

def require(ok, message):
    """Stop on any missing or ambiguous import result."""
    if not ok: raise RuntimeError(message)

def save(asset):
    """Check editor asset save result."""
    require(E.save_loaded_asset(asset,False),f"Saving {asset.get_name()} failed")

def import_file(path, folder, opts=None):
    """Import a single new file; reject collisions with existing packages."""
    name=path.stem; package=f"{folder}/{name}"
    require(path.is_file() and not E.does_asset_exist(package),f"Missing source or existing package: {package}")
    task=unreal.AssetImportTask()
    for k,v in {"filename":str(path),"destination_path":folder,"destination_name":name,
                "automated":True,"replace_existing":False,"save":False}.items():task.set_editor_property(k,v)
    if opts:task.set_editor_property("options",opts)
    TOOLS.import_asset_tasks([task])
    asset=E.load_asset(package);require(asset,f"Import failed: {package}")
    return asset

def texture(name,suffix):
    """Import and configure sRGB only for color and normal compression for N."""
    t=import_file(KIT/"Textures"/f"T_{name}_{suffix}.png",ROOT+"/Textures")
    require(isinstance(t,unreal.Texture2D),"Expected Texture2D")
    t.set_editor_property("srgb",suffix=="D")
    if suffix=="N":t.set_editor_property("compression_settings",unreal.TextureCompressionSettings.TC_NORMALMAP)
    if suffix=="R":t.set_editor_property("compression_settings",unreal.TextureCompressionSettings.TC_MASKS)
    save(t);return t

def material(name):
    """Author PBR graph, bind all three maps, enable mesh instancing."""
    m=TOOLS.create_asset("M_"+name,ROOT+"/Materials",unreal.Material,unreal.MaterialFactoryNew());require(m,"Material creation failed")
    m.set_editor_property("used_with_instanced_static_meshes",True)
    edit=unreal.MaterialEditingLibrary
    for i,(suffix,sampler,prop) in enumerate((
        ("D",unreal.MaterialSamplerType.SAMPLERTYPE_COLOR,unreal.MaterialProperty.MP_BASE_COLOR),
        ("N",unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL,unreal.MaterialProperty.MP_NORMAL),
        ("R",unreal.MaterialSamplerType.SAMPLERTYPE_MASKS,unreal.MaterialProperty.MP_ROUGHNESS))):
        node=edit.create_material_expression(m,unreal.MaterialExpressionTextureSample,-400,i*240)
        node.set_editor_property("texture",texture(name,suffix));node.set_editor_property("sampler_type",sampler)
        require(edit.connect_material_property(node,"R" if suffix=="R" else "",prop),"Material connection failed")
    n=edit.create_material_expression(m,unreal.MaterialExpressionConstant,-400,740);n.set_editor_property("r",.65 if name=="Iron" else 0.)
    require(edit.connect_material_property(n,"",unreal.MaterialProperty.MP_METALLIC),"Metallic connection failed")
    edit.recompile_material(m);save(m);return m

def mesh(record,mats):
    """Import single FBX with custom UCX, check hull count and bind slot names."""
    name=record["name"];ui=unreal.FbxImportUI()
    for k,v in {"import_mesh":True,"import_as_skeletal":False,"import_materials":False,"import_textures":False,
                "automated_import_should_detect_type":False,"mesh_type_to_import":unreal.FBXImportType.FBXIT_STATIC_MESH}.items():ui.set_editor_property(k,v)
    data=ui.get_editor_property("static_mesh_import_data")
    for k,v in {"combine_meshes":False,"auto_generate_collision":False,"one_convex_hull_per_ucx":True,
                "generate_lightmap_u_vs":True,"convert_scene":True,"convert_scene_unit":True}.items():data.set_editor_property(k,v)
    asset=import_file(KIT/"Meshes"/(name+".fbx"),ROOT+"/Meshes",ui)
    require(isinstance(asset,unreal.StaticMesh),f"Not a static mesh: {name}")
    slots=asset.get_editor_property("static_materials"); seen=set()
    for i,slot in enumerate(slots):
        tag=str(slot.get_editor_property("imported_material_slot_name"))
        if tag not in mats:tag=str(slot.get_editor_property("material_slot_name"))
        require(tag in mats,f"Unrecognized slot {tag} in {name}")
        asset.set_material(i,mats[tag]);seen.add(tag)
    require(seen==set(record["materials"]),f"Material mismatch in {name}")
    sub=unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
    count=sub.get_simple_collision_count(asset)
    require(count==record["hulls"],f"{name}: imported {count} vs expected {record['hulls']} simple shapes")
    save(asset);return count

def main():
    """Import only into fresh namespace; publish report only after verified asset counts."""
    require(not E.does_directory_exist(ROOT),f"{ROOT} exists; preserve any previous work. Use a disposable project copy.")
    manifest=json.loads((KIT/"manifest.json").read_text())
    require(manifest["schema"]==1 and len(manifest["modules"])==11,"Unexpected manifest")
    expected={"SM_"+n for n in ("Floor","Wall","Arch","Support","Tunnel","Stairs","Ladder","Cache","Pillar","BrokenWall","Rubble")}
    require({r["name"] for r in manifest["modules"]}==expected,"Unexpected mesh names")
    for p in [KIT/"Meshes"/(n+".fbx") for n in expected]+[KIT/"Textures"/f"T_{n}_{s}.png" for n in ("Stone","Wood","Iron","Earth") for s in ("D","N","R")]:
        require(p.is_file(),f"Missing source {p.name}")
    unreal.SystemLibrary.execute_console_command(None,"Interchange.FeatureFlags.Import.FBX 0")
    mats={n:material(n) for n in ("Stone","Wood","Iron","Earth")}
    counts={r["name"]:mesh(r,mats) for r in manifest["modules"]}
    report={"manifest_sha256":hashlib.sha256((KIT/"manifest.json").read_bytes()).hexdigest(),"simple_collision_counts":counts}
    (KIT/"UE_import_report.json").write_text(json.dumps(report,indent=2))
    unreal.log(f"RuinsV1 imported {len(counts)} meshes; collision counts checked. PIE still required.")
if __name__=="__main__":main()
