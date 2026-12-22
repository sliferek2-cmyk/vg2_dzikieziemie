"""Opt-in UE editor import of the independent R11ShaftClimb asset namespace."""
import os,sys,json,hashlib
from pathlib import Path
import unreal
HERE=Path(__file__).resolve().parent
BASE=HERE.parent/"RuinsV1"
if not BASE.exists():BASE=HERE.parent/"ruinart"
sys.path.insert(0,str(BASE))
import ImportRuins as base
base.ROOT="/Game/SurvivalArt/R11ShaftClimb"
MATERIALS=("Rock","Wood","Iron")
NAMES=['SM_AccessGuard', 'SM_LadderGrip', 'SM_LadderGuardLong', 'SM_LadderGuardShort', 'SM_LadderMarker', 'SM_LiftCabin', 'SM_LiftGuide6', 'SM_RoomGuard', 'SM_RoomGuardShort', 'SM_ShaftAccess', 'SM_ShaftGuard', 'SM_ShaftHeadframe', 'SM_ShaftLadder6', 'SM_ShaftLandingClimb', 'SM_ShaftRoomRing', 'SM_ShaftRoomRingClimb', 'SM_ShaftWall6', 'SM_ShaftWallDoor6']
NAMES=set(NAMES)
def main():
    """Preflight source, preserve existing assets, import and verify collision counts."""
    kit=base.KIT;file=kit/"manifest.json";data=json.loads(file.read_text())
    base.require(not base.E.does_directory_exist(base.ROOT),"R11ShaftClimb namespace already exists; preserve previous work")
    base.require(data["schema"]==2 and data["ruin"]=="R11" and data["shaft"]=="V1" and {r["name"] for r in data["meshes"]}==NAMES,"Wrong kit manifest")
    for p in [kit/"Meshes"/(n+".fbx") for n in NAMES]+[kit/"Textures"/f"T_{n}_{s}.png" for n in MATERIALS for s in ("D","N","R")]:
        base.require(p.is_file(),f"Missing {p.name}")
    unreal.SystemLibrary.execute_console_command(None,"Interchange.FeatureFlags.Import.FBX 0")
    mats={n:base.material(n) for n in MATERIALS}
    counts={r["name"]:base.mesh(r,mats) for r in data["meshes"]}
    report={"manifest_sha256":hashlib.sha256(file.read_bytes()).hexdigest(),"simple_collision_counts":counts}
    (kit/"UE_import_report.json").write_text(json.dumps(report,indent=2))
    unreal.log("R11ShaftClimb asset import complete; PIE validation required")
if __name__=="__main__":main()
