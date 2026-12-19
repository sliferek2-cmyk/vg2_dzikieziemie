"""Export authored shaft geometry and actual Blender cutaway preview."""
import bpy,sys,math,json,random
from pathlib import Path
from mathutils import Vector
HERE=Path(__file__).resolve().parent
BASE=HERE.parent/"ruinart"
if not BASE.exists():BASE=HERE.parent/"RuinsV1"
MINE=HERE.parent/"mineart"
if not MINE.exists():MINE=HERE.parent/"R11Gallery"
sys.path[:0]=[str(HERE),str(BASE),str(MINE)]
import build_kit as b
from mine_surfaces import MATERIALS,generate
from shaft_layout import source,manifest
OUT=Path(sys.argv[sys.argv.index("--")+1]).resolve();OUT.mkdir(parents=True,exist_ok=True)
R=random.Random(301)
NAMES=("SM_ShaftWall6","SM_ShaftWallDoor6","SM_ShaftLandingClimb","SM_ShaftRoomRing","SM_ShaftRoomRingClimb","SM_ShaftGuard","SM_AccessGuard","SM_RoomGuard","SM_RoomGuardShort","SM_ShaftLadder6","SM_LiftGuide6","SM_ShaftHeadframe","SM_ShaftAccess","SM_LiftCabin","SM_LadderGuardShort","SM_LadderGuardLong","SM_LadderMarker","SM_LadderGrip")

def wall(length,height,x=0,z=0):
    """Rough rock wall facing inward from Y=0, with continuous convex backing."""
    v=[];nx=math.ceil(length/.5);nz=math.ceil(height/.5)
    for j in range(nz+1):
        for i in range(nx+1):
            xx=x-length/2+i*length/nx;zz=z+j*height/nz
            y=.15 if i in (0,nx) or j in (0,nz) else max(.02,.38+.23*math.sin(xx*2+zz)+R.uniform(-.12,.15))
            v.append((xx,y,zz))
    faces=[]
    for j in range(nz):
        for i in range(nx):
            a=j*(nx+1)+i;c=a+nx+1;faces.extend(((a,a+1,c+1),(a,c+1,c)))
    me=bpy.data.meshes.new("Rock");me.from_pydata(v,[],faces);me.update()
    o=bpy.data.objects.new("Rock",me);bpy.context.collection.objects.link(o);me.materials.append(b.MATS["Rock"]);b.planar_uv(o)
    for uv in me.uv_layers[-1].data:uv.uv*=.35
    return [o,b.box((x,.68,z+height/2),(length,.36,height),"Rock",.04)],[b.box((x,.44,z+height/2),(length,.88,height))]

def ring(outer,climb=False):
    """Generate exact structural rectangles with the continuous ladder aperture."""
    v=[];c=[];h=outer/2;inner=2.2
    rectangles=[(-h,h,-h,-inner),(inner,h,-inner,inner),(-h,-inner,-inner,inner)]
    if not climb:rectangles.append((-h,h,inner,h))
    else:
        rectangles.extend([(-h,-.9,inner,h),(.9,h,inner,h),(-.9,.9,inner,2.55)])
        if h>4:rectangles.append((-.9,.9,4,h))
    for x0,x1,y0,y1 in rectangles:
        p=((x0+x1)/2,(y0+y1)/2,-.12);sz=(x1-x0,y1-y0,.24)
        v.append(b.box(p,sz,"Wood",.012));c.append(b.box(p,sz))
        # Planks are constrained to the same rectangle so they never cover the hatch.
        n=max(1,math.ceil((x1-x0)/.5));w=(x1-x0)/n
        for k in range(n):
            v.append(b.box((x0+(k+.5)*w,p[1],-.015),(w*.95,y1-y0,.03),"Wood",.004))
    return v,c

def guard(length):
    """Rail visual with conservative blocking hull prevents walking into the shaft."""
    v=[b.box((0,0,.68),(length,.14,.12),"Wood",.02),b.box((0,0,1.32),(length,.15,.13),"Wood",.02)]
    for i in range(math.ceil(length/.9)+1):
        x=-length/2+i*length/math.ceil(length/.9);v.append(b.box((x,0,.66),(.13,.14,1.42),"Wood",.018))
    return v,[b.box((0,0,.71),(length,.14,1.42))]

def module(name):
    """Construct models with separate structural UCX or explicit visual-only policy."""
    if name=="SM_ShaftWall6":return wall(8,6)
    if name=="SM_ShaftWallDoor6":
        v=[];c=[]
        for x in (-3.125,3.125):
            a,d=wall(1.75,6,x);v+=a;c+=d
        a,d=wall(4.5,2.4,0,3.6);return v+a,c+d
    if name=="SM_ShaftLandingClimb":return ring(8,True)
    if name=="SM_ShaftRoomRingClimb":return ring(12,True)
    if name=="SM_ShaftRoomRing":return ring(12)
    if name in ("SM_ShaftGuard","SM_AccessGuard","SM_RoomGuard","SM_RoomGuardShort"):
        return guard({"SM_ShaftGuard":4.4,"SM_AccessGuard":8,"SM_RoomGuard":4,"SM_RoomGuardShort":3.75}[name])
    if name=="SM_LadderGuardShort":return guard(1.45)
    if name=="SM_LadderGuardLong":return guard(1.8)
    v=[];c=[]
    if name=="SM_LadderMarker":
        v=[b.box((0,0,.012),(.85,.65,.025),"Iron",.008)]
        for x in (-.34,0,.34):v.append(b.box((x,0,.028),(.08,.58,.012),"Wood",.004))
    elif name=="SM_LadderGrip":
        for x in (-.37,.37):v.append(b.box((x,0,.65),(.11,.18,1.3),"Wood",.02))
    elif name=="SM_ShaftLadder6":
        for x in (-.37,.37):v.append(b.box((x,0,3),(.11,.18,6),"Wood",.02))
        for j in range(20):v.append(b.box((0,0,.15+j*.30),(.85,.12,.08),"Wood",.016))
    elif name=="SM_LiftGuide6":
        v=[b.box((0,0,3),(.15,.16,6),"Iron",.012)]
        for j in (1,3,5):v.append(b.box((0,0,j),(.40,.17,.12),"Wood",.012))
    elif name=="SM_ShaftHeadframe":
        for x in (-2.65,2.65):
            for y in (-2.65,2.65):
                v.append(b.box((x,y,3.5),(.40,.40,7),"Wood",.07));c.append(b.box((x,y,3.5),(.40,.40,7)))
        for y in (-2.65,2.65):
            v.append(b.box((0,y,6.8),(5.7,.45,.48),"Wood",.05));c.append(b.box((0,y,6.8),(5.7,.45,.48)))
        for x in (-2.65,2.65):
            v.append(b.box((x,0,6.8),(.45,5.7,.48),"Wood",.05));c.append(b.box((x,0,6.8),(.45,5.7,.48)))
        v.append(b.box((0,0,6.9),(5.7,.4,.5),"Wood",.05));c.append(b.box((0,0,6.9),(5.7,.4,.5)))
        # Hand winch wheel and axle decorative, high overhead.
        bpy.ops.mesh.primitive_torus_add(major_radius=.74,minor_radius=.085,major_segments=28,minor_segments=8,location=(0,0,6.15),rotation=(math.pi/2,0,0));v.append(b.finish(bpy.context.object,"Iron",0))
    elif name=="SM_ShaftAccess":
        v=[b.box((0,0,-.12),(4.5,8,.24),"Wood",.025)];c=[b.box((0,0,-.12),(4.5,8,.24))]
        for j in range(16):v.append(b.box((0,-3.75+j*.5,-.015),(4.5,.47,.03),"Wood",.006))
    elif name=="SM_LiftCabin":
        # Art only; runtime cabin collision is a separately authored cage.
        v.append(b.box((0,0,-.12),(3.9,3.9,.24),"Wood",.035))
        for y in (-1.84,1.84):
            for x in (-1.78,-.9,0,.9,1.78):v.append(b.box((x,y,1.24),(.09,.12,2.48),"Iron",.015))
            for z in (.12,1.16,2.40):v.append(b.box((0,y,z),(3.85,.14,.14),"Wood",.022))
        for x in (-1.7,-.85,0,.85,1.7):v.append(b.box((x,0,2.53),(.13,3.88,.15),"Wood",.02))
        for i in range(8):v.append(b.box((-1.7+i*.48,0,-.015),(.44,3.86,.03),"Wood",.008))
    else:raise ValueError(name)
    return v,c

def light(p,energy,size,color):
    """Wide area for readable section and a warm lantern-like accent."""
    d=bpy.data.lights.new("Area","AREA");d.energy=energy;d.shape="DISK";d.size=size;d.color=color
    o=bpy.data.objects.new("Area",d);bpy.context.collection.objects.link(o);o.location=p
    o.rotation_euler=(Vector((0,0,16))-o.location).to_track_quat("-Z","Y").to_euler()

def render(assets,data):
    """Actual shaft assembly; front walls hidden only in offline cutaway."""
    placed=[]
    for i,r in enumerate(data["placements"]):
        o=assets[r["mesh"]].copy();o.data=assets[r["mesh"]].data;bpy.context.collection.objects.link(o);o.hide_set(False);o.hide_render=False;o.location=r["xyz"];o.rotation_euler.z=math.radians(r["yaw_deg"]);o.name=f"Shaft_{i:03}_{r['mesh']}";placed.append((o,r))
    cabin=assets["SM_LiftCabin"].copy();cabin.data=assets["SM_LiftCabin"].data;bpy.context.collection.objects.link(cabin);cabin.hide_set(False);cabin.hide_render=False;cabin.location=(0,0,15);cabin.name="PreviewCabin"
    # Preview cable is illustrative, not runtime physics.
    cable=b.box((0,0,25.9),(.055,.055,16.9),"Iron",.005)
    for x in (-1.85,1.85):b.box((x,0,16.18),(.12,3.5,2.36),"Wood",.025)
    # Use full geometry in saved .blend, then remove near walls for cutaway only.
    w=bpy.data.worlds.new("ShaftAmbient");w.use_nodes=True;w.node_tree.nodes["Background"].inputs[0].default_value=(.24,.30,.40,1);w.node_tree.nodes["Background"].inputs[1].default_value=.5;bpy.context.scene.world=w
    light((25,-23,34),4200,18,(1,.80,.62));light((-18,12,19),3000,16,(.60,.76,1))
    s=bpy.context.scene;d=bpy.data.cameras.new("ShaftSection");o=bpy.data.objects.new("ShaftSection",d);bpy.context.collection.objects.link(o);o.location=(45,-58,34);o.rotation_euler=(Vector((0,0,16))-o.location).to_track_quat("-Z","Y").to_euler();d.type="ORTHO";d.ortho_scale=46;s.camera=o
    s.render.engine="CYCLES";s.cycles.samples=24;s.cycles.use_denoising=False;s.render.resolution_x=1000;s.render.resolution_y=1300;s.render.resolution_percentage=100;s.render.image_settings.file_format="PNG"
    s.render.filepath=str(OUT/"R11_drabina_przekroj.png");bpy.ops.file.pack_all();bpy.ops.wm.save_as_mainfile(filepath=str(OUT/"R11_ShaftClimb.blend"))
    for o,r in placed:
        if r["mesh"].startswith("SM_ShaftWall") and (r["xyz"][0]>0 or r["xyz"][1]<0):o.hide_render=True
    bpy.ops.render.render(write_still=True)
    # Detail cutaway of middle landing, ladder slot and metal approach marker.
    o.location=(7,2.65,15.9);o.rotation_euler=(Vector((0,3.1,12.8))-o.location).to_track_quat("-Z","Y").to_euler()
    d.ortho_scale=6.4;s.render.resolution_x=1000;s.render.resolution_y=1000
    light((3,1,16),1200,4,(1,.82,.60))
    s.render.filepath=str(OUT/"R11_drabina_detal.png");bpy.ops.render.render(write_still=True)

def main():
    """Validate exact catalogue, export asset set, generate manifest and cutaway."""
    source(BASE/"CatalogV2.json.gz");b.reset();b.OUT=OUT;(OUT/"Meshes").mkdir(exist_ok=True)
    generate(OUT/"Textures");b.MATS={n:b.material(n) for n in MATERIALS};b.module=module
    assets={};records=[]
    for name in NAMES:assets[name],r=b.export(name);records.append(r)
    m=manifest(records);(OUT/"manifest.json").write_text(json.dumps(m,indent=2))
    render(assets,m)
if __name__=="__main__":main()
