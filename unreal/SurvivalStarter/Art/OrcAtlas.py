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
    if tile==0:
        pores=42 if grain<-.81 else 0
        shade=215+blot*20+grain*14-pores
        return shade,shade+7,shade-8,161+grain*22,0
    if tile==1:
        scratch=38 if sin(x*.35+y*1.53)>.96 and blot>.15 else 0
        shade=182+grain*28+blot*24+scratch
        return shade+6,shade,shade-5,123+grain*30-scratch,188
    if tile==2:
        seam=55 if y%56<3 else 0
        shade=192+25*blot+grain*23+sin(x*.55+blot*5)*13-seam
        return shade+9,shade,shade-13,185+grain*18,0
    weave=sin(x*1.52)*sin(y*1.52)
    shade=205+weave*32+grain*17+blot*12
    return shade,shade,shade,219+weave*14,0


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
    paths=[folder/'T_OrcTrial_D.png',folder/'T_OrcTrial_R.png']
    write_map(paths[0],colour);write_map(paths[1],masks)
    return paths
