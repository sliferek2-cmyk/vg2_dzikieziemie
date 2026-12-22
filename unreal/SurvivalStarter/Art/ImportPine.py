"""Run from the UE 5.9 Python commandlet to import the new pine without replacing the original."""
from pathlib import Path
import runpy
import unreal as u

def import_tree():
    """Import one OBJ with Bark and Needles slots using the existing glade axes."""
    root='/Game/SurvivalArt/EquipmentLibrary'
    src=runpy.run_path(str(Path(__file__).with_name('PineGeometry.py')))
    folder=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'Pine82'
    mesh=src['export_obj'](folder)
    package=root+'/'+mesh.stem
    if not u.EditorAssetLibrary.does_asset_exist(package):
        task=u.AssetImportTask()
        for k,v in dict(filename=str(mesh),destination_path=root,destination_name=mesh.stem,automated=True,replace_existing=False,save=True).items():
            task.set_editor_property(k,v)
        u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    tree=u.EditorAssetLibrary.load_asset(package)
    if not isinstance(tree,u.StaticMesh):
        raise RuntimeError('Missing tree asset')
    slots=[str(i.material_slot_name) for i in tree.get_editor_property('static_materials')]
    u.log('PINE SLOTS '+str(slots)+' '+str(tree.get_bounds()))
    if not all(any(name in slot for slot in slots) for name in ('Bark','Needles')):
        raise RuntimeError('Incomplete tree materials')
    u.log('PINE IMPORT COMPLETE')

if __name__=='__main__':
    import_tree()
