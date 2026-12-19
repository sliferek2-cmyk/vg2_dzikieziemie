"""Resolve source scripts and generated kits in repository or extracted ZIP."""
from pathlib import Path
import sys,os
ROOT=Path(__file__).resolve().parent
def existing(*choices):
    """Prefer repository sibling, fall back to scratch source."""
    return next((p for p in choices if p.exists()),choices[0])
NETWORK=existing(ROOT.parent/"R11Network",ROOT.parent/"networkart")
sys.path.insert(0,str(NETWORK))
from network_paths import RUINS,GALLERY,GALLERY_KIT,SHAFT_KIT
NETWORK_KIT=Path(os.environ.get("R11_NETWORK_KIT",str(existing(NETWORK/"kit",ROOT.parent/"networkbuild/kit"))))
