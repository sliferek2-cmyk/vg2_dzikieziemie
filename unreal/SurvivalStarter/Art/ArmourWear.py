"""Bake periodic PBR tiles in stock Unreal Python. RMA stores roughness, metal and occlusion."""
from random import Random
from math import hypot, sqrt, cos, sin
from OrcAtlas import write_map

NAMES=('Iron','Hide','Bronze')


def clamp(x):
    """Saturate coverage."""
    return min(1.,max(0.,x))


def noise(n,k,rng):
    """Interpolate a wraparound random lattice."""
    grid=[rng.random() for _ in range(k*k)]
    rows=[]
    for y in range(n):
        j=y*k//n
        t=y*k/n-j
        row=[grid[j*k+i]*(1-t)+grid[((j+1)%k)*k+i]*t for i in range(k)]
        row.append(row[0])
        rows.extend(row[x*k//n]+(row[x*k//n+1]-row[x*k//n])*(x*k/n-x*k//n) for x in range(n))
    return rows


def scars(n,rng):
    """Etch grazing blade scores and smaller parallel burrs across tile boundaries."""
    field=[0.]*(n*n)
    for i in range(110):
        x,y=rng.randrange(n),rng.randrange(n)
        a=rng.uniform(-1.35,1.35)
        length=rng.randint(6,n//3)
        for t in range(length):
            u,v=round(x+t*cos(a)),round(y+t*sin(a))
            w=sin(3.14159*t/length)**.45
            for d in (0,1,-1):
                key=((v+d)%n)*n+u%n
                field[key]=max(field[key],w*(1 if d==0 else .34))
    return field


def paint(kind,grain,stain,pit,score,x,y):
    """Separate exposed metal, oxide, mud and distressed leather, with raised rivet heads."""
    leather=kind==1
    base=((76,82,90),(95,46,24),(152,85,37))[kind]
    oxide=((121,50,21),(155,91,47),(37,91,73))[kind]
    dirt=clamp((stain-.56)*4+pit*.5)
    bloom=clamp((pit*.55+grain*.16+stain*.29-.57)*8)
    dx=(x*5+.5)%1-.5
    dy=min(abs(y-.205),abs(y-.81))*5
    r=hypot(dx,dy)
    stud=clamp((.138-r)*65)
    recess=clamp((.198-r)*36)*(1-stud)
    thread=leather and abs(dx)<.32 and abs(dy-.237)<.022
    light=.56+.47*grain+.45*pit-.42*dirt
    rgb=[]
    for b,o,metal in zip(base,oxide,(223,177,106)):
        value=(b+(o-b)*bloom)*light*(1-.79*recess)
        value+=(204-value)*score*.83
        value+=(metal*(.71+.28*grain)-value)*stud
        rgb.append(int(168 if thread else min(255,value)))
    rough=.36+.31*dirt+.17*bloom+.12*grain+.20*leather-.17*score
    shiny=(0 if leather else .94*(1-bloom)*(1-dirt)**2)
    height=.27*grain+.31*pit-.42*score-.34*recess+.32*thread+1.9*sqrt(max(0,1-(r/.14)**2))
    return rgb,(int(255*clamp(rough-.15*stud)),int(255*max(stud*.89,shiny)),int(255-149*recess-40*dirt)),height


def normals(h,n):
    """Compute unit tangent-space normals from periodic central differences."""
    rows=[]
    for y in range(n):
        row=bytearray()
        for x in range(n):
            a=h[y*n+(x-1)%n]-h[y*n+(x+1)%n]
            b=h[((y-1)%n)*n+x]-h[((y+1)%n)*n+x]
            s=127/sqrt(a*a+b*b+.36)
            row.extend((round(128+s*a),round(128+s*b),round(128+s*.6)))
        rows.append(row)
    return rows


def bake(kind,n):
    """Bake a matched colour, RMA and normal triplet in one deterministic pass."""
    rng=Random(6012+kind)
    clouds=noise(n,5,rng)
    flecks=noise(n,24,rng)
    cuts=scars(n,rng)
    colors,masks,h=[],[],[]
    for y in range(n):
        c,m=bytearray(),bytearray()
        for x in range(n):
            i=y*n+x
            rgb,rma,z=paint(kind,rng.random(),clouds[i],flecks[i],cuts[i],x/n,y/n)
            c.extend(rgb)
            m.extend(rma)
            h.append(z)
        colors.append(c)
        masks.append(m)
    return colors,masks,normals(h,n)


def generate(folder,kind,n=512):
    """Write maps using the importer's colour-space suffix convention."""
    folder.mkdir(exist_ok=True,parents=True)
    paths=[]
    for suffix,rows in zip('DRN',bake(kind,n)):
        path=folder/f'T_DZPatina{NAMES[kind]}_{suffix}.png'
        write_map(path,rows)
        paths.append(path)
    return paths
