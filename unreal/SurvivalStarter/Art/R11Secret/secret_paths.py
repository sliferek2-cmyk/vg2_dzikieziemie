"""Resolve previous source and generated kits in checkout or portable archive."""
import os,sys
from pathlib import Path
ROOT=Path(__file__).resolve().parent
def existing(*paths):
    """Select first existing input."""
    return next((p for p in paths if p.exists()),paths[0])
LOWER=existing(ROOT.parent/"R11Lower",ROOT.parent/"lowerart")
sys.path.insert(0,str(LOWER))
from lower_paths import NETWORK,NETWORK_KIT,GALLERY_KIT,SHAFT_KIT,RUINS
LOWER_KIT=Path(os.environ.get("R11_LOWER_KIT",str(existing(LOWER/"kit",ROOT.parent/"lowerbuild/kit"))))
