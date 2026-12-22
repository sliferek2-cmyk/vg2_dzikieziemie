"""Opt-in import of two independent mesh/clip pairs; no overwrite or map mutation."""
import os,json,hashlib
from pathlib import Path
import unreal
ROOT="/Game/SurvivalArt/R11Motion"
def require(ok,message):
    """Raise for any failed preflight or import."""
    if not ok:raise RuntimeError(message)
def import_asset(file,folder,name,kind,skeleton=None):
    """Import one skeletal mesh or sequence via legacy FBX factory."""
    ui=unreal.FbxImportUI();mesh=kind==unreal.SkeletalMesh
    props={"automated_import_should_detect_type":False,"import_mesh":mesh,"import_as_skeletal":True,
           "import_animations":not mesh,"import_materials":mesh,"import_textures":False,
           "create_physics_asset":False,"mesh_type_to_import":unreal.FBXImportType.FBXIT_SKELETAL_MESH if mesh else unreal.FBXImportType.FBXIT_ANIMATION}
    for k,v in props.items():ui.set_editor_property(k,v)
    if mesh:ui.skeletal_mesh_import_data.set_editor_property("import_morph_targets",True)
    else:
        ui.set_editor_property("skeleton",skeleton)
        ui.anim_sequence_import_data.set_editor_property("use_default_sample_rate",True)
    task=unreal.AssetImportTask()
    for k,v in {"filename":str(file),"destination_path":folder,"destination_name":name,"automated":True,"replace_existing":False,"save":False,"options":ui,"factory":unreal.FbxFactory()}.items():task.set_editor_property(k,v)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    path=folder+"/"+name;asset=unreal.EditorAssetLibrary.load_asset(path)
    if not asset:
        candidates=[unreal.EditorAssetLibrary.load_asset(p) for p in task.get_editor_property("imported_object_paths")]
        candidates=[a for a in candidates if isinstance(a,kind)]
        if len(candidates)==1:
            require(unreal.EditorAssetLibrary.rename_asset(candidates[0].get_path_name(),path),"Asset rename failed")
            asset=unreal.EditorAssetLibrary.load_asset(path)
    require(isinstance(asset,kind),"Wrong asset class "+path)
    return asset
def main():
    """Validate SHA256, import separate namespace, bind matching skeleton and verify duration."""
    base=Path(os.environ["R11_MOTION_KIT"]).resolve()
    m=json.loads((base/"manifest.json").read_text())
    require(m["fps"]==30 and m["travel_cm"]==60,"Wrong manifest")
    require(not unreal.EditorAssetLibrary.does_directory_exist(ROOT),"Existing namespace; use a clean test project")
    require(set(m["sha256"])=={f"{sex}/{name}" for sex in ("female","male") for name in ("climb.fbx","SkeletalMesh.fbx")},"Wrong set")
    for p,digest in m["sha256"].items():
        require(hashlib.sha256((base/p).read_bytes()).hexdigest()==digest,"SHA mismatch "+p)
    unreal.SystemLibrary.execute_console_command(None,"Interchange.FeatureFlags.Import.FBX 0")
    result={}
    for sex in ("female","male"):
        folder=ROOT+"/"+sex.capitalize()
        mesh=import_asset(base/sex/"SkeletalMesh.fbx",folder,"SK_"+sex.capitalize(),unreal.SkeletalMesh)
        skeleton=mesh.get_editor_property("skeleton");require(isinstance(skeleton,unreal.Skeleton),"Missing skeleton")
        clip=import_asset(base/sex/"climb.fbx",folder,"A_climb",unreal.AnimSequence,skeleton)
        require(clip.get_editor_property("skeleton")==skeleton,"Skeleton mismatch")
        duration=unreal.AnimationLibrary.get_sequence_length(clip)
        require(abs(duration-1)<.08,"Unexpected clip duration")
        for a in (mesh,skeleton,clip):require(unreal.EditorAssetLibrary.save_loaded_asset(a,False),"Save failed")
        result[sex]={"mesh":mesh.get_path_name(),"clip":clip.get_path_name(),"seconds":duration}
    require(unreal.EditorAssetLibrary.save_directory(ROOT,False,True),"Directory save failed")
    (base/"UE_motion_import.json").write_text(json.dumps(result,indent=2))
    unreal.log("R11 climb motion imported; actual PIE validation required")
if __name__=="__main__":main()
