"""Place combined R11 sector in an explicitly named blank editor map."""
import os,json
from pathlib import Path
import unreal
ROOTS={"gallery":"R11Gallery","shaft":"R11ShaftClimb","network":"R11Network","lower":"R11Lower","secret":"R11Secret"}
def main():
    """Preflight all assets/classes, then place with rollback on failure."""
    if os.environ.get("R11_SECRET_CONFIRM")!="YES":raise RuntimeError("Explicit confirmation required")
    sub=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    if world.get_name()!="R11SecretTest":raise RuntimeError("Open a new map named R11SecretTest")
    if any(a.get_actor_label().startswith("R11_Secret_") or isinstance(a,unreal.PlayerStart) for a in sub.get_all_level_actors()):raise RuntimeError("Use empty map without PlayerStart")
    d=json.loads((Path(os.environ["RUIN_KIT_DIR"])/"manifest.json").read_text())
    if d["schema"]!=3 or d["sector"]!="secret_network":raise RuntimeError("Wrong manifest")
    assets={}
    for r in d["placements"]:
        k=(r["kit"],r["mesh"])
        if k not in assets:
            m=unreal.EditorAssetLibrary.load_asset("/Game/SurvivalArt/"+ROOTS[k[0]]+"/Meshes/"+k[1])
            if not isinstance(m,unreal.StaticMesh):raise RuntimeError("Missing "+str(k))
            assets[k]=m
    lift=unreal.load_class(None,"/Script/SurvivalStarter.SurvivalMineLift")
    ladder=unreal.load_class(None,"/Script/SurvivalStarter.SurvivalMineLadder")
    cabin=unreal.EditorAssetLibrary.load_asset("/Game/SurvivalArt/R11ShaftClimb/Meshes/SM_LiftCabin")
    if not lift or not ladder or not isinstance(cabin,unreal.StaticMesh):raise RuntimeError("Compile shaft classes and import cabin")
    door_class=unreal.load_class(None,"/Script/SurvivalStarter.SurvivalMineSecretDoor")
    cache_class=unreal.load_class(None,"/Script/SurvivalStarter.SurvivalMineCache")
    interactive={}
    for name in ("SM_R11SecretPanel","SM_R11CacheBase","SM_R11CacheLid"):
        asset=unreal.EditorAssetLibrary.load_asset("/Game/SurvivalArt/R11Secret/Meshes/"+name)
        if not isinstance(asset,unreal.StaticMesh):raise RuntimeError("Missing "+name)
        interactive[name]=asset
    ore_class=unreal.load_class(None,"/Script/SurvivalStarter.SurvivalMineOre")
    if not door_class or not cache_class or not ore_class:raise RuntimeError("Compile exploration classes first")
    spawned=[]
    def spawn(cls,p,yaw,label):
        """Track all actors so partially placed map can be cleanly rolled back."""
        a=sub.spawn_actor_from_class(cls,unreal.Vector(*p),unreal.Rotator(yaw=yaw))
        if not a:raise RuntimeError("Spawn failed "+label)
        spawned.append(a);a.set_actor_label("R11_Secret_"+label);return a
    try:
        for i,r in enumerate(d["placements"]):
            a=spawn(unreal.StaticMeshActor,r["position_cm"],r["yaw"],f"{i:03}_{r['mesh']}")
            a.set_actor_scale3d(unreal.Vector(*r["scale"]))
            c=a.static_mesh_component;c.set_static_mesh(assets[r["kit"],r["mesh"]]);c.set_collision_profile_name("BlockAll" if r["collision"] else "NoCollision")
        spawn(unreal.PlayerStart,d["player_start_cm"],0,"PlayerStart")
        a=spawn(lift,d["shaft_origin_cm"],0,"Lift");a.get_editor_property("cabin_visual").set_static_mesh(cabin)
        spawn(ladder,d["ladder_anchor_cm"],0,"Ladder")
        b=spawn(lift,d["shaft_b_origin_cm"],0,"Lift_B")
        b.set_editor_property("deep_shaft",True);b.get_editor_property("cabin_visual").set_static_mesh(cabin)
        bl=spawn(ladder,d["shaft_b_ladder_cm"],0,"Ladder_B");bl.set_editor_property("deep_shaft",True)
        door=spawn(door_class,d["secret_door"]["position_cm"],d["secret_door"]["yaw"],"SecretDoor")
        door.get_editor_property("panel").set_static_mesh(interactive["SM_R11SecretPanel"])
        cache=spawn(cache_class,d["cache"]["position_cm"],d["cache"]["yaw"],"Cache")
        cache.get_editor_property("body").set_static_mesh(interactive["SM_R11CacheBase"])
        cache.get_editor_property("lid").set_static_mesh(interactive["SM_R11CacheLid"])
        for i,r in enumerate(d["ore_nodes"]):
            ore=spawn(ore_class,r["position_cm"],0,f"MineableOre_{i}");ore.set_editor_property("mineral",r["mineral"])
        for i,(x,y,z) in enumerate(d["lights"]):
            a=spawn(unreal.PointLight,(x*100,-y*100,z*100),0,f"Light_{i:03}")
            c=a.get_component_by_class(unreal.PointLightComponent);c.set_intensity(1800);c.set_attenuation_radius(1250);c.set_light_color(unreal.LinearColor(1,.62,.34,1))
            c.set_editor_property("cast_shadows",False)
    except Exception:
        for a in reversed(spawned):sub.destroy_actor(a)
        raise
    unreal.log(f"R11 secret sector: {len(spawned)} actors, unsaved. Run PIE before saving. Verify both shafts, loop, secret door and finite cache. F5/F6 disabled.")
if __name__=="__main__":main()
