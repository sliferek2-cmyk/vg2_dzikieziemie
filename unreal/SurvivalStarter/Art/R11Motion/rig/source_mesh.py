"""Read the game's immutable embedded avatar geometry without downloading assets."""
import re
from pathlib import Path

PATTERN=re.compile(r'\{\s*(-?\d+(?:\s*,\s*-?\d+){2,3})\s*\}')

def decode_avatar(source,sex):
    """Expand the three game source fragments and return vertex positions in metres."""
    source=Path(source)
    if sex not in ('female','male'):raise ValueError(sex)
    stem='SurvivalAvatar'+sex.capitalize()
    text='\n'.join((source/(stem+suffix+'.inl')).read_text() for suffix in ('','1','2'))
    rows=[tuple(map(int,m.group(1).split(','))) for m in PATTERN.finditer(text)]
    points=[(x/10000,-y/10000,z/10000) for x,y,z in (r for r in rows if len(r)==3)]
    faces=[r for r in rows if len(r)==4 and r[0]!=(11 if sex=='female' else 12)]
    if not points or not faces or any(min(f[1:])<0 or max(f[1:])>=len(points) for f in faces):
        raise ValueError(f'Invalid avatar source: {sex}')
    return points,faces
