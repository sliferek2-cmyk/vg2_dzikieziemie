"""Original, deterministic, tileable survival PBR textures using only Python stdlib.
Run from desktop Python or the Unreal embedded interpreter; no network or Pillow.
"""
import argparse
import hashlib
import math
import struct
import zlib
from pathlib import Path

SIZE = 256
# Material palette, roughness, UV repeat. RGB values in sRGB.
SURFACES = {
    "Bark": ((88, 52, 29), .86, 2),
    "Leaves": ((59, 105, 35), .82, 3),
    "Stone": ((124, 129, 121), .90, 2),
    "IronOre": ((125, 75, 48), .76, 2),
    "CopperOre": ((62, 115, 93), .69, 2),
    "Grass": ((68, 113, 42), .82, 1),
    "Ground": ((94, 103, 53), .91, 24),
    "Timber": ((149, 102, 59), .78, 2),
    "StoneWall": ((109, 115, 111), .89, 2),
    "Leather": ((115, 67, 39), .82, 2),
    "Cloth": ((119, 124, 92), .92, 3),
    "Steel": ((142, 153, 159), .38, 1),
    "Berry": ((145, 32, 52), .55, 1),
    "Water": ((66, 132, 169), .20, 2),
    "Snow": ((230, 239, 244), .50, 1),
    "Rain": ((112, 175, 207), .24, 1),
    "Wind": ((157, 125, 69), .80, 1),
}
FORGE={"Ashwood":((153,91,49),.59,1),"Hide":((89,40,27),.72,1),
       "Cord":((195,152,91),.81,1),"Flint":((108,103,99),.79,1),
       "Forged":((92,106,125),.43,1),"Honed":((191,207,212),.26,1),"Brass":((205,144,63),.34,1)}
TAU = math.tau


def clamp_byte(value):
    """Clamp and round a channel to a valid byte."""
    return max(0, min(255, int(round(value))))


def noise_grid(seed, cells):
    """Make a stable periodic grid without process-dependent random hashes."""
    return [[int.from_bytes(hashlib.sha256(f"{seed}:{x}:{y}".encode()).digest()[:2], "big") / 65535
             for x in range(cells)] for y in range(cells)]


def noise_at(grid, u, v):
    """Smooth periodic interpolation across an integer-cell lattice."""
    n = len(grid)
    x, y = (u % 1) * n, (v % 1) * n
    ix, iy = int(x), int(y)
    a, b = x-ix, y-iy
    a, b = a*a*(3-2*a), b*b*(3-2*b)
    left = grid[iy % n][ix % n] * (1-a) + grid[iy % n][(ix+1) % n] * a
    right = grid[(iy+1) % n][ix % n] * (1-a) + grid[(iy+1) % n][(ix+1) % n] * a
    return left*(1-b) + right*b


def periodic_distance(value):
    """Distance to the nearest periodic unit boundary."""
    value %= 1
    return min(value, 1-value)


def features(name, u, v, low, fine):
    """Return variation, surface height and roughness offset with distinct motifs."""
    coarse, detail = low-.5, fine-.5
    value, height = coarse*.52+detail*.20, coarse*.32+detail*.12
    if name=="Ashwood":
        warp=u+.022*math.sin(TAU*(2*v+u))+.023*coarse
        knot=math.hypot(periodic_distance(u-.44)*1.6,periodic_distance(v-.61)*.73)
        phase=TAU*(warp*19+1.6*math.exp(-knot*18))
        ring=(.5+.5*math.sin(phase))**6
        swirl=math.sin(145*knot)*math.exp(-knot*17)
        grain=.08*math.sin(phase*3)+.12*math.sin(phase)-.27*ring+.4*swirl
        return value*.7+grain,height*.28+grain*.16,.07*ring
    if name=="Cord":
        twist=math.sin(TAU*(u*11+v*4))
        return value*.6+.18*twist+.04*math.sin(TAU*(u*66+v*24)),twist*.18,.04*detail
    if name=="Hide":
        return value+.12*detail,height*.6,.08*coarse
    if name=="Flint":
        chips=abs(math.sin(TAU*(u*4+v*3+coarse)))
        return value+.24*(chips-.5),height+.14*chips,.08*coarse
    if name in ("Forged","Honed","Brass"):
        scratch=max(0.,math.cos(TAU*(u*53+v*3+coarse*.25)))**14
        return value*.58+.1*scratch,height*.21+.025*scratch,.15*coarse-.08*scratch
    if name == "Bark":
        grain = .5+.5*math.sin(TAU*(u*16+coarse*.6+math.sin(TAU*v*3)*.10))
        valley = grain**9*(.65+.35*math.sin(TAU*(v*5+u*3+coarse)))
        return value-.35*valley, height-.4*valley, .05*valley
    if name == "Timber":
        grain = math.sin(TAU*(u*24+coarse*.45+math.sin(TAU*v*2)*.12))
        seam = max(0, 1-periodic_distance(u*4)*45)
        return value+grain*.16-seam*.48, height+grain*.09-seam*.45, .05*seam
    if name == "Leaves":
        vein = max(0,1-periodic_distance(u*9+math.sin(TAU*v*6)*.18)*20)
        patch = math.sin(TAU*(u*7+v*5+coarse*.35))
        return value+.12*patch+.15*vein, height+.12*vein, .02
    if name in ("Stone", "IronOre", "CopperOre", "StoneWall"):
        crack = max(0,1-abs(math.sin(TAU*(u*5+v*3+coarse*.8)))*7)
        if name == "StoneWall":
            row = int((v%1)*6)
            mortar = max(0,1-periodic_distance(v*6)*28,1-periodic_distance(u*4+(row%2)*.5)*22)
            return value-.36*mortar-.12*crack,height-.42*mortar-.15*crack,.03
        fleck = max(0,(fine-.54)*2.5) if name != "Stone" else 0
        return value-.16*crack+.38*fleck,height-.22*crack+.14*fleck,-.16*fleck
    if name=="Ground":
        speck=detail*.38
        patch=math.sin(TAU*(u*3+v*2+coarse*.6))*coarse
        return value+speck+patch*.22,height+speck*.18,.04
    if name=="Grass":
        blade=math.sin(TAU*(u*21+v*5+coarse*1.6))
        return value+.10*blade,height+.06*blade,.02
    if name in ("Leather", "Cloth"):
        weave = math.sin(TAU*u*32)*math.sin(TAU*v*32)
        return value+.10*weave,height+.09*weave,.04
    if name == "Steel":
        scratch = math.sin(TAU*(u*36+coarse*.10))
        return value*.55+.08*scratch,height*.25+.025*scratch,-.04*detail
    if name in ("Rain","Water"):
        wave = math.sin(TAU*(u*5+v*9+coarse*.1))
        return value*.55+.10*wave,height*.22+.05*wave,-.04
    return value,height,.03*detail


def png_chunk(kind, data):
    """Encode one PNG chunk with length and CRC."""
    return struct.pack(">I",len(data))+kind+data+struct.pack(">I",zlib.crc32(kind+data)&0xffffffff)


def write_png(path, size, pixels):
    """Write standards-compliant 8-bit RGB PNG without external libraries."""
    if len(pixels)!=size*size*3:
        raise ValueError("RGB byte count mismatch")
    rows=b"".join(b"\0"+pixels[i:i+size*3] for i in range(0,len(pixels),size*3))
    png=b"\x89PNG\r\n\x1a\n"+png_chunk(b"IHDR",struct.pack(">IIBBBBB",size,size,8,2,0,0,0))
    png+=png_chunk(b"IDAT",zlib.compress(rows,9))+png_chunk(b"IEND",b"")
    Path(path).write_bytes(png)


def normal_pixels(heights, size):
    """Derive wrapped tangent-space normals from the same periodic heightfield."""
    output=bytearray()
    for y in range(size):
        for x in range(size):
            dx=(heights[y*size+(x+1)%size]-heights[y*size+(x-1)%size])*1.9
            dy=(heights[((y+1)%size)*size+x]-heights[((y-1)%size)*size+x])*1.9
            length=math.sqrt(dx*dx+dy*dy+1)
            output.extend((clamp_byte(127.5*(1-dx/length)),clamp_byte(127.5*(1-dy/length)),clamp_byte(127.5*(1+1/length))))
    return bytes(output)


def render(name,size=SIZE):
    """Render a surface's albedo, normal and roughness maps from a shared seed."""
    if name not in SURFACES and name not in FORGE or not 8<=size<=1024:
        raise ValueError("Unknown surface or texture size")
    color,rough,_=(FORGE if name in FORGE else SURFACES)[name]
    low_grid=noise_grid(name+"low",8)
    fine_grid=noise_grid(name+"fine",48)
    colors,roughness,heights=bytearray(),bytearray(),[]
    for y in range(size):
        v=y/size
        for x in range(size):
            u=x/size
            value,height,offset=features(name,u,v,noise_at(low_grid,u,v),noise_at(fine_grid,u,v))
            colors.extend(clamp_byte(c*(1+value)+value*12) for c in color)
            r=clamp_byte((rough+offset)*255); roughness.extend((r,r,r)); heights.append(height)
    return bytes(colors),normal_pixels(heights,size),bytes(roughness)


def generate(directory,size=SIZE):
    """Write all material maps to a dedicated output folder and return filenames."""
    directory=Path(directory); directory.mkdir(parents=True,exist_ok=True)
    files=[]
    for name in SURFACES:
        for suffix,pixels in zip(("D","N","R"),render(name,size)):
            path=directory/f"T_{name}_{suffix}.png"
            write_png(path,size,pixels); files.append(path)
    return files


class IconCanvas:
    """Small deterministic RGB icon canvas with original shaded silhouettes."""
    def __init__(self,size=64):
        self.size=size
        self.pixels=bytearray([25,38,39])*(size*size)
    def ellipse(self,x,y,rx,ry,color):
        """Draw an ellipse in normalized coordinates with gentle edge shading."""
        for py in range(self.size):
            for px in range(self.size):
                dx=(px+.5)/self.size-x; dy=(py+.5)/self.size-y
                distance=(dx/rx)**2+(dy/ry)**2
                if distance<=1:
                    k=.82+.18*(1-distance)+.14*(.5-dy)
                    offset=(py*self.size+px)*3
                    self.pixels[offset:offset+3]=bytes(clamp_byte(v*k) for v in color)
    def line(self,x1,y1,x2,y2,width,color):
        """Draw a rounded segment from normalized endpoints."""
        vx,vy=x2-x1,y2-y1; length=vx*vx+vy*vy
        for py in range(self.size):
            for px in range(self.size):
                x,y=(px+.5)/self.size,(py+.5)/self.size
                t=max(0,min(1,((x-x1)*vx+(y-y1)*vy)/max(length,1e-8)))
                if (x-x1-t*vx)**2+(y-y1-t*vy)**2<=width*width:
                    offset=(py*self.size+px)*3; self.pixels[offset:offset+3]=bytes(color)


def icon_pixels(item,size=64):
    """Produce a readable unique icon for each of the 34 inventory IDs."""
    c=IconCanvas(size); L=c.line; E=c.ellipse
    wood=(163,112,62); stone=(159,164,159); cloth=(158,168,112); metal=(179,190,194)
    leather=(124,78,43); rope=(202,170,102)
    if item==1:
        for x,y in ((.35,.49),(.55,.38),(.65,.62),(.4,.68)): E(x,y,.16,.15,(181,48,70))
        L(.5,.32,.6,.16,.04,(95,146,69))
    elif item==2: E(.5,.58,.25,.30,(67,153,213));L(.43,.29,.51,.15,.07,(103,183,226))
    elif item in (3,5,6):
        L(.2,.72,.75,.30,.13 if item==3 else .07,wood if item!=5 else leather)
        if item==3:E(.75,.30,.13,.09,rope)
        if item==6:L(.46,.51,.35,.30,.045,wood)
    elif item in (4,7,8):
        E(.50,.51,.33,.28,stone)
        if item!=4:
            for x,y in ((.35,.42),(.57,.53),(.48,.69),(.64,.36)):
                E(x,y,.075,.065,(190,109,58) if item==7 else (91,184,147))
    elif item==9:
        for r in (.25,.16,.08):
            for k in range(24):
                a=TAU*k/24;b=TAU*(k+1)/24
                L(.5+r*math.cos(a),.5+r*.70*math.sin(a),.5+r*math.cos(b),.5+r*.70*math.sin(b),.025,rope)
    elif item==10:
        L(.37,.82,.59,.30,.055,wood);E(.61,.24,.13,.19,(244,145,67));E(.61,.29,.075,.10,(246,214,105))
    elif item in (11,22):
        L(.22,.80,.42,.60,.065,wood);L(.39,.61,.77,.21,.08 if item==22 else .055,stone if item==11 else wood)
        L(.32,.54,.49,.70,.035,metal)
    elif item==12:
        E(.5,.49,.26,.23,cloth);L(.26,.65,.76,.65,.045,leather)
    elif item==13:
        L(.5,.31,.5,.75,.20,cloth);L(.34,.35,.18,.53,.095,cloth);L(.66,.35,.82,.53,.095,cloth)
    elif item==14:
        L(.5,.28,.5,.43,.20,cloth);L(.37,.44,.32,.78,.09,cloth);L(.63,.44,.68,.78,.09,cloth)
    elif item==15:
        for x in (.34,.66):L(x,.29,x,.67,.085,leather);L(x,.68,x+.12,.68,.10,leather)
    elif item==16:
        for x in (.34,.66):E(x,.5,.12,.23,leather);L(x-.09,.52,x-.17,.39,.05,leather)
    elif item==17:
        L(.5,.20,.5,.72,.13,cloth);L(.36,.43,.23,.78,.12,cloth);L(.64,.43,.77,.78,.12,cloth)
    elif item==18:
        L(.25,.79,.69,.32,.075,wood);E(.70,.30,.15,.13,wood)
    elif item==19:
        E(.5,.5,.31,.33,wood);E(.5,.5,.09,.09,metal);L(.5,.23,.5,.77,.035,leather)
    elif item in (20,21,25):
        L(.26,.80,.67,.26,.055,wood)
        L(.44,.30,.79,.49,.07 if item==21 else .12,stone if item!=25 else metal)
    elif item==23:
        L(.2,.84,.73,.26,.035,wood);L(.70,.29,.82,.16,.06,stone)
    elif item==24:
        L(.36,.16,.36,.83,.018,rope)
        for a,b in (((.36,.16),(.60,.28)),((.60,.28),(.67,.50)),((.67,.50),(.60,.72)),((.60,.72),(.36,.83))):
            L(*a,*b,.035,wood)
    elif item==26:L(.22,.85,.77,.15,.06,wood)
    elif item==27:L(.23,.82,.62,.35,.065,wood);E(.67,.29,.19,.15,stone)
    elif item==28:L(.27,.20,.48,.62,.025,rope);L(.74,.20,.52,.62,.025,rope);E(.50,.67,.15,.08,leather)
    elif item==29:L(.22,.82,.62,.33,.06,wood);L(.47,.26,.78,.42,.13,stone)
    elif item==30:L(.23,.83,.68,.25,.05,wood);L(.56,.27,.83,.28,.09,wood)
    elif item==31:L(.24,.82,.65,.34,.055,wood);E(.71,.28,.16,.13,wood)
    elif item==32:E(.50,.42,.25,.29,cloth);E(.50,.49,.14,.17,(40,50,43));L(.35,.68,.65,.68,.06,cloth)
    elif item==33:L(.34,.27,.34,.75,.13,cloth);L(.66,.27,.66,.75,.13,cloth);L(.48,.57,.53,.57,.035,rope)
    elif item==34:
        for x in (.33,.67):E(x,.58,.13,.26,leather);L(x-.09,.43,x+.09,.60,.035,rope)
    else: raise ValueError("Unknown inventory item")
    return bytes(c.pixels)


def generate_icons(directory):
    """Write all inventory icon PNG sources, using stable numeric item IDs."""
    directory=Path(directory);directory.mkdir(parents=True,exist_ok=True)
    files=[]
    for item in range(1,35):
        path=directory/f"T_Icon_{item}.png"
        write_png(path,64,icon_pixels(item));files.append(path)
    return files


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory",type=Path)
    parser.add_argument("--size",type=int,default=SIZE)
    args=parser.parse_args()
    print(f"Generated {len(generate(args.directory,args.size))} original PBR maps and {len(generate_icons(args.directory))} icons.")

def forge_maps(directory,size=512):
    """Emit the three PBR channels for each additional equipment surface."""
    root=Path(directory);root.mkdir(exist_ok=True,parents=True)
    files=[]
    for name in FORGE:
        for suffix,pixels in zip(("D","N","R"),render(name,size)):
            path=root/f"T_{name}_{suffix}.png"
            write_png(path,size,pixels);files.append(path)
    return files
