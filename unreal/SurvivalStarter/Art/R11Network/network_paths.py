"""Resolve sibling source and generated kit locations for checkout or standalone ZIP."""
from pathlib import Path
import os
ROOT=Path(__file__).resolve().parent
def existing(*paths):
    """Select first existing path; otherwise return first for actionable error."""
    return next((p for p in paths if p.exists()),paths[0])
RUINS=existing(ROOT.parent/"RuinsV1",ROOT.parent/"ruinart")
GALLERY=existing(ROOT.parent/"R11Gallery",ROOT.parent/"mineart")
GALLERY_KIT=Path(os.environ.get("R11_GALLERY_KIT",str(existing(GALLERY/"kit",ROOT.parent/"minebuild/kit"))))
SHAFT_KIT=Path(os.environ.get("R11_SHAFT_KIT",str(existing(ROOT.parent/"R11ShaftClimb/kit",ROOT.parent/"ladderbuild/kit"))))
