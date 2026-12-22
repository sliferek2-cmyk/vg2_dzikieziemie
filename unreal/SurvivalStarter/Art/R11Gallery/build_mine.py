"""Generate R11 gallery geometry, custom collision hulls, FBX and actual scene renders."""
import bpy,math,random,sys,json
from pathlib import Path
from mathutils import Vector
HERE=Path(__file__).resolve().parent
BASE=HERE.parent/"ruinart"
if not BASE.exists():BASE=HERE.parent/"RuinsV1"
sys.path[:0]=[str(HERE),str(BASE)]
import build_kit as b
from mine_surfaces import MATERIALS,generate
from mine_layout import manifest,get_gallery
OUT=Path(sys.argv[sys.argv.index("--")+1]).resolve();OUT.mkdir(parents=True,exist_ok=True)
R=random.Random(2011)
NAMES=("SM_RockWallHigh","SM_RockWallHighEdge","SM_RockWallLow","SM_RockLintel","SM_MineGalleryFloor","SM_MineGalleryRoof","SM_MineTunnelFloor","SM_MineTunnelRoof","SM_MineFrame","SM_Rail4","SM_MineCart","SM_OreCluster","SM_RockPile","SM_RockButtress","SM_Puddle","SM_Torch")

def surface(name,verts,faces,mat,secondary=None):
    """Create triangulated original surface, assign world-scale planar UVs."""
    m=bpy.data.meshes.new(name);m.from_pydata(verts,[],faces);m.update()
    o=bpy.data.objects.new(name,m);bpy.context.collection.objects.link(o)
    m.materials.append(b.MATS[mat])
    if secondary:
        m.materials.append(b.MATS[secondary])
        for p in m.polygons:
            if p.center.z<(.65+.45*math.sin(p.center.x*2.7)) and math.sin(p.center.x*3.1+p.center.z*2.1)>.55:p.material_index=1
    b.planar_uv(o)
    # metres -> larger natural texture patch rather than identical 1m stripe.
    if mat in ("Rock","WetGround"):
        for uv in m.uv_layers[-1].data:uv.uv*=.38
    return o

def rocky_wall(length,height):
    """Rugged inward face; rock never protrudes beyond exact playable boundary."""
    nx=math.ceil(length/.42);nz=math.ceil(height/.42);v=[]
    for j in range(nz+1):
        for i in range(nx+1):
            x=-length/2+i*length/nx;z=j*height/nz
            edge=i in (0,nx) or j in (0,nz)
            y=.10 if edge else .42+.21*math.sin(x*2+z*.8)+.17*math.cos(z*2.7+x*1.7)+R.uniform(-.13,.14)
            if not edge:
                x+=R.uniform(-.12,.12);z+=R.uniform(-.12,.12)
            v.append((x,max(0,y),z))
    faces=[]
    for j in range(nz):
        for i in range(nx):
            a=j*(nx+1)+i;c=a+nx+1
            faces += [(a,a+1,c+1),(a,c+1,c)]
    # Front y near 0; winding -Y. Solid backing closes visual gaps.
    o=surface("CaveFace",v,faces,"Rock","Moss")
    backing=b.box((0,1.08,height/2),(length,.36,height),"Rock",.04)
    return [o,backing],[b.box((0,.65,height/2),(length,1.30,height))]

def slab(w,l,roof=False):
    """Closed collision slab and irregular visible exposed face, never inside clearance."""
    z=.74 if roof else -.27
    base=b.box((0,0,z),(w,l,.48),"Rock" if roof else "WetGround",.03)
    nx=math.ceil(w/.8);ny=math.ceil(l/.8);v=[]
    for j in range(ny+1):
        for i in range(nx+1):
            x=-w/2+i*w/nx;y=-l/2+j*l/ny
            edge=i in (0,nx) or j in (0,ny)
            zz=0 if edge else R.uniform(.04,.44) if roof else R.uniform(-.025,0)
            v.append((x,y,zz))
    f=[]
    for j in range(ny):
        for i in range(nx):
            a=j*(nx+1)+i;c=a+nx+1
            tris=[(a,a+1,c+1),(a,c+1,c)]
            f+= [tuple(reversed(t)) for t in tris] if roof else tris
    o=surface("Exposed",v,f,"Rock" if roof else "WetGround")
    return [base,o],[b.box((0,0,.24 if roof else -.24),(w,l,.48))]

def rock(pos,size,mat="Rock",subdiv=2):
    """Deform an icosphere to asymmetric broken mineral chunks."""
    bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=subdiv,radius=1,location=pos)
    o=bpy.context.object;o.scale=size
    for v in o.data.vertices:
        v.co*=R.uniform(.77,1.20)
    return b.finish(o,mat,0)

def cylinder(pos,radius,depth,mat,axis="Z"):
    """Beveled cylindrical component used by cart wheels and torch."""
    bpy.ops.mesh.primitive_cylinder_add(vertices=16,radius=radius,depth=depth,location=pos)
    o=bpy.context.object
    if axis=="X":o.rotation_euler.y=math.pi/2
    if axis=="Y":o.rotation_euler.x=math.pi/2
    return b.finish(o,mat,.012)

def module(name):
    """Author mesh geometry and conservative convex simple collision separately."""
    if name.startswith("SM_RockWall") or name=="SM_RockLintel":
        dims={"SM_RockWallHigh":(4,7),"SM_RockWallHighEdge":(3.75,7),"SM_RockWallLow":(4,3.6),"SM_RockLintel":(4.5,3.4)}
        return rocky_wall(*dims[name])
    if name in ("SM_MineGalleryFloor","SM_MineGalleryRoof","SM_MineTunnelFloor","SM_MineTunnelRoof"):
        return slab(28,20,"Roof" in name) if "Gallery" in name else slab(4.5,4,"Roof" in name)
    v=[];c=[]
    if name=="SM_MineFrame":
        # Posts outside nominal 4.5 m opening; beam underside 3.6 m.
        for x in (-2.44,2.44):
            v.append(b.box((x,0,1.8),(.32,.43,3.6),"Wood",.055));c.append(b.box((x,0,1.8),(.32,.43,3.6)))
        v.append(b.box((0,0,3.80),(5.2,.52,.40),"Wood",.04));c.append(b.box((0,0,3.80),(5.2,.52,.40)))
    elif name=="SM_Rail4":
        for i in range(7):v.append(b.box((0,-1.8+i*.6,.035),(1.5,.20,.07),"Wood",.018))
        for x in (-.48,.48):v.append(b.box((x,0,.10),(.065,4,.065),"Iron",.012))
    elif name=="SM_MineCart":
        v.append(b.box((0,0,.65),(1.12,1.75,.16),"Wood",.034))
        for x in (-.58,.58):
            for j in range(3):v.append(b.box((x,0,.82+j*.17),(.11,1.78,.16),"Wood",.025))
            for y in (-.67,.67):v.append(b.box((x,y,1.0),(.14,.11,.62),"Iron",.016))
        for y in (-.89,.89):
            for j in range(3):v.append(b.box((0,y,.82+j*.17),(1.12,.11,.16),"Wood",.025))
        for y in (-.59,.59):
            v.append(cylinder((0,y,.27),.055,1.30,"Iron","X"))
            for x in (-.48,.48):v.append(cylinder((x,y,.27),.27,.13,"Iron","X"))
        for i in range(8):
            v.append(rock((R.uniform(-.4,.4),R.uniform(-.65,.65),.74),(.20,.24,.14),"Ore"))
        c=[b.box((0,0,.72),(1.28,1.88,1.18))]
    elif name in ("SM_OreCluster","SM_RockPile"):
        for i in range(10 if name=="SM_OreCluster" else 8):
            x=R.uniform(-.85,.85);y=R.uniform(-.55,.55);s=R.uniform(.14,.38)
            v.append(rock((x,y,s*.7),(s*1.35,s,s*.8),"Ore" if name=="SM_OreCluster" and i%2==0 else "Rock"))
            c.append(b.box((x,y,s*.6),(s*1.6,s*1.25,s*1.2)))
    elif name=="SM_RockButtress":
        for i in range(5):
            z=.44+i*.76;size=(R.uniform(.75,1.15),R.uniform(.65,1.05),R.uniform(.55,.85))
            x=R.uniform(-.22,.22);y=R.uniform(-.16,.16)
            v.append(rock((x,y,z),size,"Moss" if i==0 else "Rock",3))
            c.append(b.box((x,y,z),(size[0]*1.65,size[1]*1.65,size[2]*1.60)))
    elif name=="SM_Puddle":
        # Decorative shallow opaque wet surface, no fluid simulation.
        vs=[(0,0,0)]+[(math.cos(i*math.tau/24)*R.uniform(.9,1.1)*1.8,math.sin(i*math.tau/24)*R.uniform(.9,1.1)*.8,0) for i in range(24)]
        v=[surface("Puddle",vs,[(0,i+1,(i+1)%24+1) for i in range(24)],"Water")]
    elif name=="SM_Torch":
        o=cylinder((0,0,.1),.065,.6,"Wood");o.rotation_euler.x=.25;v.append(o)
        v.append(cylinder((0,-.08,.40),.105,.18,"Iron"))
        v.append(b.box((0,.12,0),(.16,.22,.11),"Iron",.015))
        v.append(rock((0,-.08,.59),(.075,.067,.20),"Ember",2))
        v.append(rock((.026,-.10,.77),(.039,.042,.11),"Ember",2))
    else:raise ValueError(name)
    return v,c

def point_light(name,p,energy,color):
    """Create point light with warm spectral color."""
    light=bpy.data.lights.new(name,"POINT");light.energy=energy;light.color=color;light.shadow_soft_size=.24
    o=bpy.data.objects.new(name,light);bpy.context.collection.objects.link(o);o.location=p
    return o

def camera(name,pos,target,lens=28,ortho=None):
    """Place inspection camera."""
    d=bpy.data.cameras.new(name);o=bpy.data.objects.new(name,d);bpy.context.collection.objects.link(o)
    o.location=pos;o.rotation_euler=(Vector(target)-o.location).to_track_quat("-Z","Y").to_euler()
    d.lens=lens
    if ortho:d.type="ORTHO";d.ortho_scale=ortho
    return o

def scene(assets,data):
    """Assemble exact gallery, set up independent interior and cutaway render."""
    placed=[]
    for i,r in enumerate(data["placements"]):
        src=assets[r["mesh"]];o=src.copy();o.data=src.data;bpy.context.collection.objects.link(o);o.name=f"Placed_{i:03}_{r['mesh']}"
        o.hide_set(False);o.hide_render=False;o.location=r["xyz"];o.rotation_euler.z=math.radians(r["yaw_deg"]);placed.append((o,r))
    for i,r in enumerate(data["lights"]):point_light(f"Torch_{i}",r["xyz"],460,(1,.55,.23))
    point_light("Gallery cool fill",(0,0,5.4),1650,(.58,.72,1))
    point_light("North fill",(0,11,2.5),300,(.50,.65,1))
    point_light("West fill",(-12,0,2.5),250,(.55,.7,1))
    w=bpy.data.worlds.new("CaveDark");w.use_nodes=True;w.node_tree.nodes["Background"].inputs[1].default_value=.06;bpy.context.scene.world=w
    s=bpy.context.scene;s.render.engine="CYCLES";s.cycles.samples=48;s.cycles.use_denoising=False;s.render.resolution_x=1440;s.render.resolution_y=900;s.render.resolution_percentage=100;s.render.image_settings.file_format="PNG"
    s.camera=camera("Interior",(-10,-2.5,1.68),(7,1,1.5),27);s.render.filepath=str(OUT/"R11_wnetrze.png")
    bpy.ops.file.pack_all();bpy.ops.wm.save_as_mainfile(filepath=str(OUT/"R11_Gallery.blend"))
    bpy.ops.render.render(write_still=True)
    # Cutaway illustration: hide roofs only for readability, not game scene.
    for o,r in placed:
        if "Roof" in r["mesh"]:o.hide_render=True
    d=bpy.data.lights.new("Cutaway","AREA");d.energy=3900;d.shape="DISK";d.size=25
    o=bpy.data.objects.new("Cutaway",d);bpy.context.collection.objects.link(o);o.location=(0,0,22)
    s.camera=camera("Cutaway",(37,-43,43),(0,3,0),ortho=61);s.render.filepath=str(OUT/"R11_przekroj.png");bpy.ops.render.render(write_still=True)

def main():
    """Export all modules, author manifest, and render the genuine assembled assets."""
    get_gallery(HERE/"CatalogV2.json.gz" if (HERE/"CatalogV2.json.gz").exists() else BASE/"CatalogV2.json.gz")
    b.reset();b.OUT=OUT;(OUT/"Meshes").mkdir(exist_ok=True);generate(OUT/"Textures");b.MATS={n:b.material(n) for n in MATERIALS};b.module=module
    bs=b.MATS["Ember"].node_tree.nodes.get("Principled BSDF")
    bs.inputs["Emission Color"].default_value=(1,.24,.035,1);bs.inputs["Emission Strength"].default_value=4.0
    assets={};records=[]
    for name in NAMES:assets[name],r=b.export(name);records.append(r)
    data=manifest(records);(OUT/"manifest.json").write_text(json.dumps(data,indent=2))
    scene(assets,data)
if __name__=="__main__":main()
