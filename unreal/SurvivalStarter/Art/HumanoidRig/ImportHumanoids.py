"""Opt-in Unreal Editor importer for tested FBX rigs. Requires DZ_HUMANOID_ROOT.
Does not connect the clips to gameplay, alter existing assets or overwrite custom meshes.
"""
import os,json,sys
from pathlib import Path
import unreal
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
from validate_bundle import validate
from rig_math import CLIPS
from profile_morphs import morph_names

def import_asset(file,folder,name,kind,skeleton=None):
    """Import one asset through the explicit FBX factory, or verify its existing counterpart."""
    package=folder+'/'+name
    if unreal.EditorAssetLibrary.does_asset_exist(package):
        asset=unreal.EditorAssetLibrary.load_asset(package)
    else:
        ui=unreal.FbxImportUI()
        mesh=kind==unreal.SkeletalMesh
        props={'automated_import_should_detect_type':False,'import_mesh':mesh,'import_as_skeletal':True,
               'import_animations':not mesh,'import_materials':mesh,'import_textures':False,
               'create_physics_asset':False,
               'mesh_type_to_import':unreal.FBXImportType.FBXIT_SKELETAL_MESH if mesh else unreal.FBXImportType.FBXIT_ANIMATION}
        for key,value in props.items():ui.set_editor_property(key,value)
        if mesh:
            ui.skeletal_mesh_import_data.set_editor_property('import_morph_targets',True)
        else:
            ui.set_editor_property('skeleton',skeleton)
            ui.anim_sequence_import_data.set_editor_property('use_default_sample_rate',True)
        task=unreal.AssetImportTask()
        for key,value in {'filename':str(file),'destination_path':folder,'destination_name':name,
                          'automated':True,'replace_existing':False,'save':False,'options':ui,
                          'factory':unreal.FbxFactory()}.items():
            task.set_editor_property(key,value)
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        asset=unreal.EditorAssetLibrary.load_asset(package)
        # Some importers append a source stack name; accept only one object of the requested class.
        if not asset:
            matches=[unreal.EditorAssetLibrary.load_asset(p) for p in task.get_editor_property('imported_object_paths')]
            matches=[a for a in matches if isinstance(a,kind)]
            if len(matches)==1:
                asset=matches[0]
                if not unreal.EditorAssetLibrary.rename_asset(asset.get_path_name(),package):
                    raise RuntimeError(f'Unable to normalize imported asset name: {package}')
                asset=unreal.EditorAssetLibrary.load_asset(package)
    if not isinstance(asset,kind):raise RuntimeError(f'Wrong or missing asset class: {package}')
    return asset

def import_body(root,folder,sex,manifest):
    """Import the skeletal mesh, validate morph names and bind every clip to that skeleton."""
    folder=folder+'/'+sex.capitalize()
    if not unreal.EditorAssetLibrary.does_directory_exist(folder):
        if not unreal.EditorAssetLibrary.make_directory(folder):raise RuntimeError(f'Cannot create {folder}')
    mesh=import_asset(root/sex/'SkeletalMesh.fbx',folder,'SK_'+sex.capitalize(),unreal.SkeletalMesh)
    skeleton=mesh.get_editor_property('skeleton')
    if not isinstance(skeleton,unreal.Skeleton):raise RuntimeError(f'Missing skeleton: {sex}')
    names=set(str(n) for n in mesh.get_all_morph_target_names())
    missing=set(morph_names())-names
    if missing:raise RuntimeError(f'Missing imported morphs ({sex}): {sorted(missing)}')
    if not unreal.EditorAssetLibrary.save_loaded_asset(skeleton,False):raise RuntimeError('Skeleton save failed')
    if not unreal.EditorAssetLibrary.save_loaded_asset(mesh,False):raise RuntimeError('Mesh save failed')
    result={'mesh':mesh.get_path_name(),'skeleton':skeleton.get_path_name(),'morphs':sorted(names),'clips':{}}
    for clip,(duration,contact,loop) in CLIPS.items():
        sequence=import_asset(root/sex/(clip+'.fbx'),folder,'A_'+clip,unreal.AnimSequence,skeleton)
        if sequence.get_editor_property('skeleton')!=skeleton:raise RuntimeError(f'Wrong skeleton: {clip}')
        actual=unreal.AnimationLibrary.get_sequence_length(sequence)
        if abs(actual-duration/manifest['fps'])>2/manifest['fps']:
            raise RuntimeError(f'Unexpected imported clip duration {clip}: {actual}')
        unreal.EditorAssetLibrary.set_metadata_tag(sequence,'DZContactFrame',str(contact if contact is not None else -1))
        unreal.EditorAssetLibrary.set_metadata_tag(sequence,'DZContactSeconds',str(contact/manifest['fps'] if contact is not None else -1))
        unreal.EditorAssetLibrary.set_metadata_tag(sequence,'DZLoop',str(loop))
        if not unreal.EditorAssetLibrary.save_loaded_asset(sequence,False):raise RuntimeError(f'Clip save failed: {clip}')
        result['clips'][clip]=sequence.get_path_name()
    return result

def main():
    """Publish a versioned import marker only after all assets validate and save."""
    root=Path(os.environ['DZ_HUMANOID_ROOT']).resolve()
    saved=Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()))
    marker=saved/'HumanoidImport.json'
    if marker.exists():marker.unlink()
    manifest,signature=validate(root)
    folder='/Game/SurvivalArt/Humanoids/V_'+signature[:12]
    result={sex:import_body(root,folder,sex,manifest) for sex in ('female','male')}
    if not unreal.EditorAssetLibrary.save_directory(folder,False,True):
        raise RuntimeError('Could not save versioned humanoid assets and generated materials')
    marker.write_text(json.dumps({'signature':signature,'assets':result,'fps':30},indent=2),encoding='utf-8')
    unreal.log(f'Humanoid import verified: {signature}; 2 skeletal meshes, {len(CLIPS)*2} clips.')
if __name__=='__main__':main()
