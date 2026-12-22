"""Opt-in import of R11Secret assets into a fresh namespace."""
import sys,json,hashlib
from pathlib import Path
import unreal
HERE=Path(__file__).resolve().parent
BASE=HERE.parent/"RuinsV1"
if not BASE.exists():BASE=HERE.parent/"ruinart"
sys.path.insert(0,str(BASE))
import ImportRuins as base
base.ROOT="/Game/SurvivalArt/R11Secret"
def main():
    """Import eleven modules, verify exact collision shapes and save a receipt."""
    file=base.KIT/"manifest.json";d=json.loads(file.read_text())
    base.require(d["schema"]==3 and d["sector"]=="secret_network","Wrong manifest")
    base.require(not base.E.does_directory_exist(base.ROOT),"Network namespace already exists; preserve work")
    expected={"SM_R11VeinJunction","SM_R11OreCave","SM_R11SecretVault","SM_R11NestLoop","SM_R11BranchT","SM_R11Turn","SM_R11SecretDrift","SM_R11MineralVein","SM_R11SecretPanel","SM_R11CacheBase","SM_R11CacheLid"}
    base.require({r["name"] for r in d["meshes"]}==expected,"Unexpected mesh list")
    names=sorted({n for r in d["meshes"] for n in r["materials"]})
    for p in [base.KIT/"Meshes"/(n+".fbx") for n in expected]+[base.KIT/"Textures"/f"T_{n}_{s}.png" for n in names for s in ("D","N","R")]:
        base.require(p.is_file(),f"Missing {p}")
    unreal.SystemLibrary.execute_console_command(None,"Interchange.FeatureFlags.Import.FBX 0")
    mats={n:base.material(n) for n in names}
    counts={r["name"]:base.mesh(r,mats) for r in d["meshes"]}
    (base.KIT/"UE_import_report.json").write_text(json.dumps({"manifest_sha256":hashlib.sha256(file.read_bytes()).hexdigest(),"simple_collision_counts":counts},indent=2))
if __name__=="__main__":main()
