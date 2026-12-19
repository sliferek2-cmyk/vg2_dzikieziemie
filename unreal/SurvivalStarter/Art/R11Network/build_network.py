"""Create textured original mine modules, convex collision and actual Blender preview."""
import sys,json,math
from pathlib import Path
ROOT=Path(__file__).resolve().parent
sys.path.insert(0,str(Path(__file__).resolve().parent))
from network_paths import RUINS,GALLERY,GALLERY_KIT,SHAFT_KIT
sys.path[:0]=[str(ROOT),str(GALLERY),str(RUINS)]
import build_mine as m
from network_layout import ROOMS,assembly,verify_catalog
import bpy
b=m.b;OUT=m.OUT
def shift(parts,position,yaw=0):
    """Rotate and translate modular objects around their origin."""
    from mathutils import Matrix
    matrix=Matrix.Translation(position)@Matrix.Rotation(math.radians(yaw),4,"Z")
    for group in parts:
        for obj in group:obj.matrix_world=matrix@obj.matrix_world
    return parts
def add(target,parts):
    """Append render and collision objects consistently."""
    for x,y in zip(target,parts):x.extend(y)
def wall(target,length,height,p,yaw=0):
    """Place a rugged wall with defined walkable boundary."""
    if length>0 and height>0:add(target,shift(m.rocky_wall(length,height),p,yaw))
def room(w,d,h,doors):
    """Enclose rectangular chamber while preserving 4.5 m doorway apertures."""
    a=([],[]);add(a,m.slab(w,d));add(a,shift(m.slab(w,d,True),(0,0,h)))
    for side,length,p,yaw in (("S",w,(0,-d/2,0),180),("N",w,(0,d/2,0),0),("W",d,(-w/2,0,0),90),("E",d,(w/2,0,0),-90)):
        if side not in doors:wall(a,length,h,p,yaw);continue
        span=(length-4.5)/2;delta=(length+4.5)/4
        for sign in (-1,1):
            t=math.radians(yaw);wall(a,span,h,(p[0]+sign*delta*math.cos(t),p[1]+sign*delta*math.sin(t),0),yaw)
        wall(a,4.5,h-3.6,(p[0],p[1],3.6),yaw)
    # Corner timber covers seams and braces the rock; no obstruction on centre routes.
    for x in (-w/2+.18,w/2-.18):
        for y in (-d/2+.18,d/2-.18):
            a[0].append(b.box((x,y,h/2),(.46,.46,h),"Wood",.035))
            a[1].append(b.box((x,y,h/2),(.46,.46,h)))
    for y in (-d/2+.23,d/2-.23):
        a[0].append(b.box((0,y,h-.22),(w,.46,.44),"Wood",.035))
    for x in (-w/2+.23,w/2-.23):
        a[0].append(b.box((x,0,h-.22),(.46,d,.44),"Wood",.035))
    if w==18: # workshop bench and lower shelf, away from centreline
        for z in (.38,.9):a[0].append(b.box((-5.1,-3.9,z),(3,1,.15),"Wood",.03))
        for x in (-6.45,-3.75):
            for y in (-4.25,-3.55):a[0].append(b.box((x,y,.46),(.18,.18,.92),"Wood",.02))
        a[1].append(b.box((-5.1,-3.9,.49),(3,1,.98)))
    return a
def module(name):
    """Build mesh and independent simple collision for each authored module."""
    if name in ROOMS:
        _,w,d,h,doors=ROOMS[name];return room(w,d,h,doors)
    if name=="SM_R11Drift12":
        a=([],[]);add(a,m.slab(4.5,12));add(a,shift(m.slab(4.5,12,True),(0,0,3.6)))
        for x,yaw in ((-2.25,90),(2.25,-90)):wall(a,12,3.6,(x,0,0),yaw)
        for y in (-4,0,4):
            add(a,shift(m.module("SM_MineFrame"),(0,y,0)))
            add(a,shift(m.module("SM_Rail4"),(0,y,0)))
        return a
    if name=="SM_R11EndCap":return m.rocky_wall(4.5,3.6)
    if name=="SM_R11Cache":
        v=[];c=[b.box((0,0,.49),(1.3,.82,.98))]
        for i in range(5):v.append(b.box((0,-.32+i*.16,.13),(1.25,.15,.22),"Wood",.025))
        for x in (-.58,.58):
            for j in range(3):v.append(b.box((x,0,.32+j*.18),(.12,.8,.17),"Wood",.018))
        for y in (-.36,.36):
            for j in range(3):v.append(b.box((0,y,.32+j*.18),(1.1,.12,.17),"Wood",.018))
        v.append(b.box((0,0,.88),(1.3,.82,.16),"Wood",.06))
        for x in (-.42,.42):v.append(b.box((x,0,.97),(.12,.82,.035),"Iron",.007))
        v.append(b.box((0,-.425,.63),(.18,.06,.22),"Iron",.02))
        return v,c
    raise ValueError(name)
def preview(assets):
    """Render the actual workshop module, cache and connecting drift."""
    for name,p,yaw in (("SM_R11Workshop",(0,0,0),0),("SM_R11Cache",(-5,3,0),90),("SM_R11Cache",(-6.5,3,0),90),("SM_R11Drift12",(0,-13,0),0),("SM_R11Drift12",(15,0,0),-90)):
        o=assets[name].copy();o.data=assets[name].data;bpy.context.collection.objects.link(o);o.hide_set(False);o.hide_render=False;o.location=p;o.rotation_euler.z=math.radians(yaw)
    for p,power,color in [((-5,2,2.75),650,(1,.55,.25)),((5,-2,2.8),440,(.67,.76,1)),((0,-10,2.6),280,(1,.55,.25)),((12,0,2.8),300,(1,.55,.25)),((0,1,3.4),480,(.70,.79,1))]:m.point_light("Preview lamp",p,power,color)
    s=bpy.context.scene;s.render.engine="CYCLES";s.cycles.samples=48;s.cycles.use_denoising=False;s.render.resolution_x=1100;s.render.resolution_y=720;s.render.resolution_percentage=100
    s.camera=m.camera("Workshop", (1,-5,1.65),(-4.3,2,1.2),24);s.render.filepath=str(OUT/"R11_Workshop.png")
    bpy.ops.file.pack_all();bpy.ops.wm.save_as_mainfile(filepath=str(OUT/"R11_Network.blend"));bpy.ops.render.render(write_still=True)
def main():
    """Validate source catalog, export FBX and emit placement metadata."""
    verify_catalog(RUINS/"CatalogV2.json.gz")
    b.reset();b.OUT=OUT;(OUT/"Meshes").mkdir(exist_ok=True)
    m.generate(OUT/"Textures");b.MATS={n:b.material(n) for n in m.MATERIALS};b.module=module
    assets={};records=[]
    for name in ("SM_R11Drift12",*ROOMS,"SM_R11EndCap","SM_R11Cache"):
        assets[name],r=b.export(name);records.append(r)
    gallery=json.loads((GALLERY_KIT/"manifest.json").read_text());shaft=json.loads((SHAFT_KIT/"manifest.json").read_text())
    (OUT/"manifest.json").write_text(json.dumps(assembly(gallery,shaft,records),indent=2))
    preview(assets)
if __name__=="__main__":main()
