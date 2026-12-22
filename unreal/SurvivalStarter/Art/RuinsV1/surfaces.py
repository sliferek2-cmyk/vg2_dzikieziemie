"""Original repeatable PBR maps. Requires only NumPy (bundled with Blender)."""
import math, struct, zlib
from pathlib import Path
import numpy as np

SURFACES = {"Stone": (115, 109, 94), "Wood": (110, 75, 43),
            "Iron": (80, 84, 83), "Earth": (83, 68, 47)}

def png(path, pixels):
    """Write filter-zero RGB PNG without third-party imaging dependencies."""
    h, w, c = pixels.shape
    assert c == 3 and pixels.dtype == np.uint8
    def chunk(tag, data):
        """Encode a PNG chunk with CRC."""
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data))
    raw = b"".join(b"\0" + row.tobytes() for row in pixels)
    Path(path).write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w,h,8,2,0,0,0)) +
                           chunk(b"IDAT", zlib.compress(raw, 6)) + chunk(b"IEND", b""))

def maps(name, size=512):
    """Make tileable color, tangent-space normal and roughness from periodic noise."""
    rng = np.random.default_rng(128 + list(SURFACES).index(name))
    y, x = np.mgrid[0:size,0:size] / size * 2 * math.pi
    noise = sum(np.sin(a*x+b*y+rng.random()*6.28)/math.sqrt(a*a+b*b)
                for a,b in [(2,3),(5,-4),(9,7),(15,11),(31,-21),(57,37)])
    grain = rng.normal(0, .08, (size,size))
    if name == "Wood":
        pattern = .38*np.sin(23*x+2*np.sin(2*y)+noise*4) + .16*np.sin(67*x+3*np.sin(y)) + noise*.3
    elif name == "Stone":
        pattern = noise*.85 + .15*np.sin(13*x+5*y)*np.sin(17*y-3*x)
    elif name == "Iron":
        pattern = noise*.26 + .1*np.sin(64*x+3*y)
    else:
        pattern = noise*.9 + .2*np.sin(19*x)*np.sin(23*y)
    height = pattern + grain*.4
    rgb = np.clip(np.array(SURFACES[name])[None,None,:]*(1+pattern[:,:,None]*.6+grain[:,:,None]*.4),0,255).astype('uint8')
    dx = (np.roll(height,-1,1)-np.roll(height,1,1))*.9
    dy = (np.roll(height,-1,0)-np.roll(height,1,0))*.9
    normal = np.stack((-dx,dy,np.ones_like(dx)),axis=-1) # DirectX convention (UE)
    normal /= np.linalg.norm(normal,axis=-1,keepdims=True)
    normal = ((normal*.5+.5)*255).astype('uint8')
    rough = np.clip((.49 if name=="Iron" else .83)+pattern*.12,.2,.98)
    return rgb, normal, np.repeat((rough*255).astype('uint8')[:,:,None],3,axis=2)

def generate(target, size=512):
    """Generate all three maps for all four surfaces."""
    target=Path(target); target.mkdir(parents=True,exist_ok=True)
    for name in SURFACES:
        for suffix,pixels in zip(("D","N","R"),maps(name,size)):
            png(target/f"T_{name}_{suffix}.png",pixels)
