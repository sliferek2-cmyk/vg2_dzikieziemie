"""Validate the exact generated rig bundle before an Unreal asset import."""
import json,hashlib
from pathlib import Path
from rig_math import CLIPS
from profile_morphs import morph_names

def digest(path):
    """SHA-256 of a single generated file."""
    h=hashlib.sha256()
    with Path(path).open('rb') as f:
        for chunk in iter(lambda:f.read(1<<20),b''):h.update(chunk)
    return h.hexdigest()

def validate(root):
    """Require both rig sets, all clips and exact hashes, without accepting arbitrary paths."""
    root=Path(root);manifest=json.loads((root/'manifest.json').read_text())
    if manifest.get('fps')!=30 or manifest.get('clips')!={n:list(v) for n,v in CLIPS.items()}:
        raise ValueError("Unexpected clip timing schema")
    expected={'Humanoids.blend'}
    for sex in ('female','male'):
        asset=manifest['assets'][sex]
        if asset['bones']!=55 or set(asset['morphs'])!=set(morph_names()) or set(asset['clips'])!=set(CLIPS):
            raise ValueError(f'Unexpected asset schema: {sex}')
        expected.add(f'{sex}/SkeletalMesh.fbx')
        expected.update(f'{sex}/{name}.fbx' for name in CLIPS)
    hashes={name.replace('\\','/'):value for name,value in manifest['sha256'].items()}
    if set(hashes)!=expected:raise ValueError("Unexpected artifact set")
    for name in sorted(expected):
        if digest(root/name)!=hashes[name]:raise ValueError(f'Invalid checksum: {name}')
    signature=hashlib.sha256(json.dumps(hashes,sort_keys=True).encode()).hexdigest()
    return manifest,signature
