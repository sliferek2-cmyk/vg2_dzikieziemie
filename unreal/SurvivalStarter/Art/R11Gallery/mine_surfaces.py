"""Original cave PBR maps: layered rock, green moss, copper minerals, damp silt, puddle."""
import math
from pathlib import Path
import numpy as np
from surfaces import png, maps as base_maps

COLORS={"Rock":(81,75,68),"Moss":(68,82,35),"Ore":(107,73,42),"WetGround":(67,49,32),"Water":(39,53,48),"Ember":(235,114,24)}
MATERIALS=(*COLORS,"Wood","Iron")

def maps(name,size=512):
    """Periodic mineral structures with independent albedo, normal and roughness."""
    if name not in COLORS:return base_maps(name,size)
    rng=np.random.default_rng(770+list(COLORS).index(name))
    y,x=np.mgrid[0:size,0:size]/size*2*math.pi
    smooth=sum(np.sin(a*x+b*y+rng.random()*6.28)/math.sqrt(a*a+b*b) for a,b in [(2,1),(3,-5),(7,3),(12,-9),(23,19),(53,47)])
    detail=rng.normal(0,.1,(size,size))
    strata=np.sin(5*y+2*np.sin(2*x)+smooth*2)
    vein=np.exp(-((np.sin(5*x+3*y+smooth*6))/.24)**2)
    if name=="Rock":pat=smooth*.68+strata*.09+detail*.20;rough=.84
    elif name=="Moss":pat=smooth*.45+detail*.65;rough=.94
    elif name=="Ore":pat=smooth*.5+vein*.95+detail*.3;rough=.66
    elif name=="WetGround":pat=smooth*.9+detail*.45;rough=.68
    elif name=="Water":pat=smooth*.12;rough=.17
    else:pat=smooth*.3;rough=.88
    rgb=np.array(COLORS[name])[None,None,:]*(1+pat[:,:,None]*.7)
    if name=="Ore":rgb+=vein[:,:,None]*np.array([55,24,7])
    h=pat+detail*.08;dx=(np.roll(h,-1,1)-np.roll(h,1,1))*.9;dy=(np.roll(h,-1,0)-np.roll(h,1,0))*.9
    norm=np.stack((-dx,dy,np.ones_like(dx)),axis=-1);norm/=np.linalg.norm(norm,axis=-1,keepdims=True)
    rr=np.clip(rough+pat*.1,.08,.98)
    return np.clip(rgb,0,255).astype("uint8"),((norm*.5+.5)*255).astype("uint8"),np.repeat((rr*255).astype("uint8")[:,:,None],3,axis=2)

def generate(target,size=512):
    """Export all maps, including wood and iron inherited from V1."""
    target=Path(target);target.mkdir(parents=True,exist_ok=True)
    for name in MATERIALS:
        for s,a in zip(("D","N","R"),maps(name,size)):png(target/f"T_{name}_{s}.png",a)
