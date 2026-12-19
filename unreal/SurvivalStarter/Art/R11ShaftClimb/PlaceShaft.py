"""Place the R11 shaft into a NEW R11ShaftClimbTest map at local origin, not SurvivalMap."""
import os,json
from pathlib import Path
import unreal
ROOT="/Game/SurvivalArt/R11ShaftClimb/Meshes"

def main():
    """Preflight, create static modules and point lights, rollback spawned actors on failure."""
    if os.environ.get("R11_CLIMB_CONFIRM")!="YES":raise RuntimeError("Explicit R11 confirmation required")
    sub=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    if world.get_name()!="R11ShaftClimbTest":raise RuntimeError("Open a new map named R11ShaftClimbTest")
    if any(a.get_actor_label().startswith("R11_Climb_") for a in sub.get_all_level_actors()):raise RuntimeError("Avoid duplicate placement")
    data=json.loads((Path(os.environ["RUIN_KIT_DIR"])/"manifest.json").read_text())
    if data["schema"]!=2 or data["ruin"]!="R11" or data["shaft"]!="V1":raise RuntimeError("Wrong manifest")
    entries=[]
    for r in data["placements"]:
        m=unreal.EditorAssetLibrary.load_asset(ROOT+"/"+r["mesh"])
        if not isinstance(m,unreal.StaticMesh):raise RuntimeError("Missing "+r["mesh"])
        entries.append((r,m))
    lift_class=unreal.load_class(None,"/Script/SurvivalStarter.SurvivalMineLift")
    ladder_class=unreal.load_class(None,"/Script/SurvivalStarter.SurvivalMineLadder")
    cabin=unreal.EditorAssetLibrary.load_asset(ROOT+"/SM_LiftCabin")
    if not lift_class or not ladder_class or not isinstance(cabin,unreal.StaticMesh):raise RuntimeError("Compile SurvivalMineLift and import cabin first")
    if any(isinstance(a,unreal.PlayerStart) for a in sub.get_all_level_actors()):raise RuntimeError("Remove existing PlayerStart from empty test map")
    spawned=[]
    try:
        for i,(r,m) in enumerate(entries):
            a=sub.spawn_actor_from_class(unreal.StaticMeshActor,unreal.Vector(*r["position_cm"]),unreal.Rotator(yaw=r["yaw"]))
            if not a:raise RuntimeError("Spawn failed")
            spawned.append(a);a.set_actor_label(f"R11_Climb_{i:03}_{r['mesh']}")
            comp=a.static_mesh_component;comp.set_static_mesh(m)
            comp.set_collision_profile_name("BlockAll" if r["collision"] else "NoCollision")
        if not any(isinstance(a,unreal.PlayerStart) for a in sub.get_all_level_actors()):
            player=sub.spawn_actor_from_class(unreal.PlayerStart,unreal.Vector(*data["player_start_cm"]),unreal.Rotator(yaw=180))
            if not player:raise RuntimeError("PlayerStart spawn failed")
            spawned.append(player);player.set_actor_label("R11_Climb_PlayerStart")
        lift=sub.spawn_actor_from_class(lift_class,unreal.Vector(),unreal.Rotator())
        if not lift:raise RuntimeError("Lift spawn failed")
        spawned.append(lift);lift.set_actor_label("R11_Climb_Lift")
        lift.get_editor_property("cabin_visual").set_static_mesh(cabin)
        ladder=sub.spawn_actor_from_class(ladder_class,unreal.Vector(*data["ladder_anchor_cm"]),unreal.Rotator())
        if not ladder:raise RuntimeError("Ladder anchor spawn failed")
        spawned.append(ladder);ladder.set_actor_label("R11_Climb_Ladder")
        for i,z in enumerate(data["levels_m"]):
            a=sub.spawn_actor_from_class(unreal.PointLight,unreal.Vector(315,0,z*100+235),unreal.Rotator())
            if not a:raise RuntimeError("Light spawn failed")
            spawned.append(a);a.set_actor_label(f"R11_Climb_Light_{i:02}")
            comp=a.get_component_by_class(unreal.PointLightComponent)
            comp.set_intensity(1800);comp.set_light_color(unreal.LinearColor(1,.55,.23,1));comp.set_attenuation_radius(900)
    except Exception:
        for a in reversed(spawned):sub.destroy_actor(a)
        raise
    unreal.log("R11ShaftClimb test map placed, unsaved. Verify both docks and player movement in PIE.")
if __name__=="__main__":main()
