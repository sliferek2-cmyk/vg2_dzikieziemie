"""Opt-in UE editor import of the independent R11Gallery asset namespace."""
import os,sys,json,hashlib
from pathlib import Path
import unreal
HERE=Path(__file__).resolve().parent
BASE=HERE.parent/"RuinsV1"
if not BASE.exists():BASE=HERE.parent/"ruinart"
sys.path.insert(0,str(BASE))
import ImportRuins as base
base.ROOT="/Game/SurvivalArt/R11Gallery"
MATERIALS=("Rock","Moss","Ore","WetGround","Water","Ember","Wood","Iron")
NAMES={"SM_"+s for s in ("RockWallHigh","RockWallHighEdge","RockWallLow","RockLintel","MineGalleryFloor","MineGalleryRoof","MineTunnelFloor","MineTunnelRoof","MineFrame","Rail4","MineCart","OreCluster","RockPile","RockButtress","Puddle","Torch")}

def main():
    """Preflight source, preserve existing assets, import and verify collision counts."""
    kit=base.KIT;file=kit/"manifest.json";data=json.loads(file.read_text())
    base.require(not base.E.does_directory_exist(base.ROOT),"R11Gallery namespace already exists; preserve previous work")
    base.require(data["schema"]==1 and data["ruin"]=="R11" and data["room"]=="gallery" and {r["name"] for r in data["meshes"]}==NAMES,"Wrong kit manifest")
    for p in [kit/"Meshes"/(n+".fbx") for n in NAMES]+[kit/"Textures"/f"T_{n}_{s}.png" for n in MATERIALS for s in ("D","N","R")]:
        base.require(p.is_file(),f"Missing {p.name}")
    unreal.SystemLibrary.execute_console_command(None,"Interchange.FeatureFlags.Import.FBX 0")
    mats={n:base.material(n) for n in MATERIALS}
    # Visible static ember tip, separate point lights; no Niagara flame system.
    edit=unreal.MaterialEditingLibrary
    node=edit.create_material_expression(mats["Ember"],unreal.MaterialExpressionConstant3Vector,-400,980)
    node.set_editor_property("constant",unreal.LinearColor(4.0,.96,.14,1))
    base.require(edit.connect_material_property(node,"",unreal.MaterialProperty.MP_EMISSIVE_COLOR),"Emissive connection failed")
    edit.recompile_material(mats["Ember"]);base.save(mats["Ember"])
    counts={r["name"]:base.mesh(r,mats) for r in data["meshes"]}
    report={"manifest_sha256":hashlib.sha256(file.read_bytes()).hexdigest(),"simple_collision_counts":counts}
    (kit/"UE_import_report.json").write_text(json.dumps(report,indent=2))
    unreal.log("R11Gallery asset import complete; PIE validation required")
if __name__=="__main__":main()
