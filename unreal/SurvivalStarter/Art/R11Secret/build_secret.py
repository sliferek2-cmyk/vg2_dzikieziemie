"""Build route-specific rock models, ore cluster, secret panel and hinged cache."""
import sys,json,math
from pathlib import Path
ROOT=Path(__file__).resolve().parent;sys.path.insert(0,str(ROOT))
from secret_paths import NETWORK,LOWER_KIT
sys.path.insert(0,str(NETWORK))
import build_network as n
from secret_layout import ROOMS,assembly
import bpy
b=n.b;m=n.m;OUT=n.OUT
def room(w,d,h,doors):
    """Produce sealed room with doorway width/height specific to the connected route."""
    a=([],[]);n.add(a,m.slab(w,d));n.add(a,n.shift(m.slab(w,d,True),(0,0,h)))
    for side,length,p,yaw in (("S",w,(0,-d/2,0),180),("N",w,(0,d/2,0),0),("W",d,(-w/2,0,0),90),("E",d,(w/2,0,0),-90)):
        if side not in doors:n.wall(a,length,h,p,yaw);continue
        dw,dh=doors[side];span=(length-dw)/2;delta=(length+dw)/4
        for sign in (-1,1):
            t=math.radians(yaw);n.wall(a,span,h,(p[0]+sign*delta*math.cos(t),p[1]+sign*delta*math.sin(t),0),yaw)
        n.wall(a,dw,h-dh,(p[0],p[1],dh),yaw)
    for x in (-w/2+.18,w/2-.18):
        for y in (-d/2+.18,d/2-.18):
            a[0].append(b.box((x,y,h/2),(.46,.46,h),"Wood",.035));a[1].append(b.box((x,y,h/2),(.46,.46,h)))
    return a
def module(name):
    """Export authored visual mesh and simple UCX hulls."""
    if name in ROOMS:
        _,w,d,h,doors=ROOMS[name];return room(w,d,h,doors)
    if name=="SM_R11BranchT":return room(8,11.5,3.6,{"S":(4.5,3.6),"N":(4.5,3.6),"W":(4.5,3.6)})
    if name=="SM_R11Turn":return room(8,8,3.6,{"S":(4.5,3.6),"E":(4.5,3.6)})
    if name=="SM_R11SecretDrift":
        a=([],[]);n.add(a,m.slab(1.8,12));n.add(a,n.shift(m.slab(1.8,12,True),(0,0,2.4)))
        for x,yaw in ((-.9,90),(.9,-90)):n.wall(a,12,2.4,(x,0,0),yaw)
        return a
    if name=="SM_R11MineralVein":
        v=[];c=[b.box((0,0,.8),(2.3,1.6,1.6))]
        for i in range(13):
            x=m.R.uniform(-1,1);y=m.R.uniform(-.65,.65);z=m.R.uniform(.2,1.2)
            v.append(m.rock((x,y,z),(.47,.38,.45),"Ore" if i%3 else "Rock",3))
        return v,c
    if name=="SM_R11SecretPanel":
        # X thickness, exact 1.8 m opening; actor supplies physical blocker.
        v=[b.box((0,0,1.2),(.24,1.8,2.4),"Rock",.035)]
        for y in (-.58,0,.58):
            for z in (.3,.9,1.5,2.1):
                v.append(m.rock((.145,y,z),(.11,.29,.26),"Rock",2))
        return v,[]
    if name=="SM_R11CacheBase":
        v,c=n.module("SM_R11Cache")
        # Strip lid and straps above the top edge; original box remains with separate lid.
        for o in list(v):
            if o.location.z>.84:
                v.remove(o);bpy.data.objects.remove(o,do_unlink=True)
        # Fill interior base and keep 0.80 m body collision independent of animated lid.
        for o in c:bpy.data.objects.remove(o,do_unlink=True)
        return v,[b.box((0,0,.42),(1.3,.82,.84))]
    if name=="SM_R11CacheLid":
        # Hinge at local y=0, front projects toward negative Y in Blender.
        v=[b.box((0,-.41,.06),(1.3,.82,.16),"Wood",.055)]
        for x in (-.42,.42):v.append(b.box((x,-.41,.15),(.12,.82,.035),"Iron",.008))
        return v,[]
    raise ValueError(name)
def copy_asset(src,p,yaw=0):
    """Instantiate actual exported mesh in the Blender preview."""
    o=src.copy();o.data=src.data;bpy.context.collection.objects.link(o);o.hide_set(False);o.hide_render=False;o.location=p;o.rotation_euler.z=math.radians(yaw);return o
def preview(assets):
    """Render a real vault with open chest and a mineral chamber sample."""
    a=[]
    for name,p in (("SM_R11SecretVault",(0,0,0)),("SM_R11CacheBase",(-2.5,0,0))):a.append(copy_asset(assets[name],p))
    lid=copy_asset(assets["SM_R11CacheLid"],(-2.5,.41,.8));lid.rotation_euler.x=math.radians(-75);a.append(lid)
    for i in range(5):a.append(m.rock((-2.5+m.R.uniform(-.4,.4),m.R.uniform(-.2,.2),.65),(.12,.1,.10),"Ore",2))
    for p,power,color in [((-3,-2,2.4),430,(1,.57,.23)),((3,1,2.4),320,(.60,.8,1)),((0,2,2.3),220,(1,.6,.35))]:a.append(m.point_light("Vault lamp",p,power,color))
    s=bpy.context.scene;s.render.engine="CYCLES";s.cycles.samples=48;s.cycles.use_denoising=False;s.render.resolution_x=1100;s.render.resolution_y=720;s.render.resolution_percentage=100
    s.camera=m.camera("Vault",(3,-2,1.6),(-2.5,0,.7),25);s.render.filepath=str(OUT/"R11_SecretVault.png")
    bpy.ops.file.pack_all();bpy.ops.wm.save_as_mainfile(filepath=str(OUT/"R11_Secret.blend"));bpy.ops.render.render(write_still=True)
    for obj in bpy.context.scene.objects:obj.hide_render=True
    copy_asset(assets["SM_R11OreCave"],(0,0,0))
    for p,yaw in [((-8,-7,0),25),((8,-7,0),-20),((10,6,0),15),((-10,5,0),30)]:copy_asset(assets["SM_R11MineralVein"],p,yaw)
    copy_asset(assets["SM_R11SecretPanel"],(-14,0,0))
    for p,power,color in [((-7,2,4.4),1300,(.55,.72,1)),((7,-5,3.8),1500,(1,.62,.27)),((-10,-5,3),1200,(1,.57,.25))]:m.point_light("Mineral lamp",p,power,color)
    s.camera=m.camera("Ore cave",(9,-4,1.9),(-8,3,1.7),25);s.render.filepath=str(OUT/"R11_OreCave.png");bpy.ops.render.render(write_still=True)
def main():
    """Export full set and preserve previous manifest joins."""
    b.reset();b.OUT=OUT;(OUT/"Meshes").mkdir(exist_ok=True)
    m.generate(OUT/"Textures");b.MATS={k:b.material(k) for k in m.MATERIALS};b.module=module
    assets={};records=[]
    for name in (*ROOMS,"SM_R11BranchT","SM_R11Turn","SM_R11SecretDrift","SM_R11MineralVein","SM_R11SecretPanel","SM_R11CacheBase","SM_R11CacheLid"):
        assets[name],r=b.export(name);records.append(r)
    d=assembly(json.loads((LOWER_KIT/"manifest.json").read_text()),records)
    (OUT/"manifest.json").write_text(json.dumps(d,indent=2));preview(assets)
if __name__=="__main__":main()
