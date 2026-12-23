"""Generate two deterministic RGB atlases without a third-party Python runtime."""
import math
import struct
import zlib
from random import Random


def chunk(tag, data):
    """Emit a PNG chunk with its length and checksum."""
    return struct.pack('>I',len(data))+tag+data+struct.pack('>I',zlib.crc32(tag+data))


def write_map(path, rows):
    """Write non-interlaced RGB8 scanlines."""
    header=struct.pack('>IIBBBBB',len(rows),len(rows),8,2,0,0,0)
    scan=b''.join(b'\0'+row for row in rows)
    path.write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',header)+chunk(b'IDAT',zlib.compress(scan))+chunk(b'IEND',b''))


def surface(tile,x,y,grain):
    """Return tint, roughness and metallic response for skin, iron, hide or weave."""
    sin=math.sin
    blot=sin(x*.096+sin(y*.19))*sin(y*.117+sin(x*.14))+sin((x+y)*.031)*.65
    # Break up dried mud with finer specks and irregular edges.
    mud=max(0,min(1,(blot+.45*grain-.27)*1.8))
    if tile==0:
        shade=135+blot*14+grain*21-74*mud
        return shade+16*mud,shade+5,shade-17,193+grain*22+25*mud,0
    if tile==1:
        # Interrupt cuts at pits. Exposed metal reflects more than rust.
        cut=abs((x+.48*y+.6*sin(y*.26))%37-18)<1 and blot<-.2
        if cut:return 240,226,207,76,238
        if blot+grain*.36>.55:return 124+grain*33,61+grain*22,29,220,15
        shade=103+grain*32+blot*34-52*mud
        return shade+10,shade,shade-6,146+grain*39+35*mud,181
    if tile==2:
        seam=55 if y%56<3 else 0
        shade=150+18*blot+grain*26+sin(x*.55+blot*5)*17-seam-70*mud
        return shade+9,shade,shade-13,185+grain*18+35*mud,0
    weave=sin(x*1.52)*sin(y*1.52)
    shade=114+weave*32+grain*24+blot*12-74*mud
    return shade+12,shade,shade-10,219+weave*14,0


def generate(folder,size=512):
    """Generate aligned colour and packed roughness/metal maps with the same seed."""
    rng=Random(311);half=size//2
    colour=[];masks=[]
    for y in range(size):
        a=bytearray();b=bytearray()
        for x in range(size):
            r,g,blue,rough,metal=surface(x//half+2*(y//half),x%half,y%half,rng.uniform(-1,1))
            a.extend(max(0,min(255,int(c))) for c in (r,g,blue))
            b.extend((int(rough),metal,0))
        colour.append(a);masks.append(b)
    paths=[folder/'T_OrcAsh_D.png',folder/'T_OrcAsh_R.png']
    write_map(paths[0],colour);write_map(paths[1],masks)
    return paths
