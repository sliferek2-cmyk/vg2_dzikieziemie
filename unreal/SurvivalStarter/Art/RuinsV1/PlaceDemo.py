"""Place kit in the currently open disposable level only; no auto-save.
Explicitly set RUIN_DEMO_CONFIRM=YES and RUIN_KIT_DIR before starting editor.
"""
import os,json
from pathlib import Path
import unreal
ROOT="/Game/SurvivalArt/RuinsV1/Meshes"

def main():
    """Preflight mesh assets then spawn demo at map origin; rollback on failure."""
    if os.environ.get("RUIN_DEMO_CONFIRM")!="YES":raise RuntimeError("Explicit demo confirmation required")
    data=json.loads((Path(os.environ["RUIN_KIT_DIR"])/"manifest.json").read_text())
    sub=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    if any(a.get_actor_label().startswith("RuinsV1_Demo_") for a in sub.get_all_level_actors()):
        raise RuntimeError("Demo already placed; avoid duplicates")
    world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    if "Ruin" not in world.get_name() or "Test" not in world.get_name():
        raise RuntimeError("Use a new empty map named RuinsV1Test; never the survival map")
    entries=[]
    for r in data["demo"]:
        mesh=unreal.EditorAssetLibrary.load_asset(ROOT+"/"+r["mesh"])
        if not isinstance(mesh,unreal.StaticMesh):raise RuntimeError("Missing "+r["mesh"])
        entries.append((r,mesh))
    spawned=[]
    try:
        for i,(r,m) in enumerate(entries):
            a=sub.spawn_actor_from_class(unreal.StaticMeshActor,unreal.Vector(*r["position_cm"]),unreal.Rotator(yaw=r["yaw"]))
            if not a:raise RuntimeError("Spawn failed")
            spawned.append(a);a.set_actor_label(f"RuinsV1_Demo_{i:02}_{r['mesh']}")
            comp=a.static_mesh_component;comp.set_static_mesh(m)
            comp.set_collision_profile_name("BlockAll" if r["collision"] else "NoCollision")
    except Exception:
        for a in spawned:sub.destroy_actor(a)
        raise
    unreal.log("Demo placed, unsaved. Add lighting and PlayerStart; verify actual collision in PIE.")
if __name__=="__main__":main()
