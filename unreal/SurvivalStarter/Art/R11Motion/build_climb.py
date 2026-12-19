"""Build two compatible, skinned characters and one in-place climb clip per body."""
import bpy,sys,math,json,hashlib
from pathlib import Path
from mathutils import Vector
HERE=Path(__file__).resolve().parent
sys.path[:0]=[str(HERE/"rig"),str(HERE)]
import build_rig as r
from prepare_scene import prepare
from climb_math import limb
from rig_math import two_bone_knee

def solve(rig,upper,lower,target,pole):
    """Aim each limb bone using the shared analytic two-link solver."""
    a=rig.pose.bones[upper];b=rig.pose.bones[lower]
    elbow,end=two_bone_knee(a.head,target,Vector(pole),a.bone.length,b.bone.length)
    r.aim(rig,upper,Vector(elbow)-a.head);r.aim(rig,lower,Vector(end)-Vector(elbow))

def pose(rig,sex,t):
    """Alternating opposite hands and feet; no animation-driven root displacement."""
    r.reset_pose(rig)
    pelvis=rig.pose.bones["pelvis"]
    pelvis.location=pelvis.bone.matrix_local.to_quaternion().inverted()@Vector((0,-.12,-.035))
    bpy.context.view_layer.update()
    errors=[]
    for side,sign,off in (("l",1,0),("r",-1,.5)):
        h,release,planted=limb(t,off,1.30 if sex=="female" else 1.60)
        # Grip aligned across horizontal rung, then target wrist from measured offset.
        r.align_hand(rig,side,(1,0,0),(0,-1,.1))
        hand=rig.pose.bones["hand_"+side];grip=rig.pose.bones["grip_"+side]
        target=Vector((.25*sign,-.53+release,h))
        wrist=target-(grip.head-hand.head)
        solve(rig,"upperarm_"+side,"lowerarm_"+side,wrist,(sign,.2,-.4))
        r.align_hand(rig,side,(1,0,0),(0,-1,.1))
        r.curl_fingers(rig,side,.9 if planted else .25)
        errors.append(("hand",side,planted,(rig.pose.bones["grip_"+side].head-target).length))
        z,release,planted=limb(t,(off+.5)%1,.40)
        r.aim(rig,"foot_"+side,(0,-1,-.28))
        foot=rig.pose.bones["foot_"+side];ball=rig.pose.bones["ball_"+side]
        goal=Vector((.16*sign,-.50+release,z+.025))
        ankle=goal-(ball.head-foot.head)
        solve(rig,"thigh_"+side,"calf_"+side,ankle,(sign*.35,-1,0))
        r.aim(rig,"foot_"+side,(0,-1,-.28))
        errors.append(("foot",side,planted,(rig.pose.bones["ball_"+side].head-goal).length))
    return errors

def action(rig,sex):
    """Bake a 31-frame loop, with identical endpoints and fixed root bone."""
    rig.animation_data_create()
    a=bpy.data.actions.new(sex+"_climb");a.use_fake_user=True;rig.animation_data.action=a
    errors=[]
    for i in range(31):
        errors.extend(pose(rig,sex,i/30))
        for b in rig.pose.bones:
            b.keyframe_insert("rotation_quaternion",frame=i+1,group=b.name)
            b.keyframe_insert("location",frame=i+1,group=b.name)
    return a,errors

def ladder_preview(scene,rigs):
    """Show both real skinned avatars in side-by-side ladder demonstrations."""
    def cube(name,loc,scale,color):
        """Create a simple preview-only rung or upright."""
        bpy.ops.mesh.primitive_cube_add(size=1,location=loc)
        o=bpy.context.object;o.name=name;o.scale=scale
        mat=bpy.data.materials.get("LadderWood") or bpy.data.materials.new("LadderWood");mat.diffuse_color=color;o.data.materials.append(mat)
        return o
    for rig in rigs:
        x=rig.location.x
        root=bpy.data.objects.new(rig.name+"_previewTravel",None);scene.collection.objects.link(root)
        # Parent the mesh/rig assembly using original world offsets.
        original=rig.matrix_world.copy();rig.parent=root;rig.matrix_world=original
        for sign in (-1,1):cube("Upright",(x+sign*.37,-.53,1.25),(.10,.12,2.6),(.27,.12,.045,1))
        for k in range(9):cube("Rung",(x,-.53,.10+k*.30),(.85,.08,.08),(.27,.12,.045,1))
        root.location.z=0;root.keyframe_insert("location",frame=1)
        root.location.z=.60;root.keyframe_insert("location",frame=31)
        for f in root.animation_data.action.fcurves:
            for k in f.keyframe_points:k.interpolation="LINEAR"
    c=scene.camera;c.location=(3.3,4.7,2.4);c.rotation_euler=(Vector((0,-.15,1.25))-c.location).to_track_quat("-Z","Y").to_euler();c.data.ortho_scale=3.35
    scene.render.engine="BLENDER_WORKBENCH";scene.display.shading.light="STUDIO";scene.display.shading.color_type="MATERIAL";scene.display.shading.show_shadows=True
    scene.render.resolution_x=800;scene.render.resolution_y=680;scene.render.resolution_percentage=100
    scene.render.image_settings.file_format="PNG";scene.frame_start=1;scene.frame_end=31;scene.render.fps=30

def main():
    """Export mesh/animation pair per sex and report actual IK target errors."""
    source,out=map(Path,sys.argv[sys.argv.index("--")+1:]);out.mkdir(parents=True,exist_ok=True)
    prepare(source);j=json.loads((HERE/"rig/joints.json").read_text());scene=bpy.context.scene
    rigs=[];result={}
    for sex in ("female","male"):
        mesh=bpy.data.objects[sex];rig=r.create_rig(mesh,j[sex]);weight=r.skin(mesh,rig);r.add_profile_morphs(mesh,sex)
        a,errs=action(rig,sex);folder=out/sex;folder.mkdir(exist_ok=True)
        r.export_fbx(folder/"SkeletalMesh.fbx",rig,mesh);r.export_fbx(folder/"climb.fbx",rig,action=a)
        rig.animation_data.action=a;rigs.append(rig)
        result[sex]={"bones":len(rig.data.bones),"vertices":len(mesh.data.vertices),"weight_error":weight,
            "planted_hand_max_error_m":max(e[3] for e in errs if e[0]=="hand" and e[2]),
            "planted_foot_max_error_m":max(e[3] for e in errs if e[0]=="foot" and e[2])}
    manifest={"fps":30,"duration_s":1.0,"travel_cm":60,"assets":result,"sha256":{p.relative_to(out).as_posix():hashlib.sha256(p.read_bytes()).hexdigest() for p in out.rglob("*.fbx")}}
    (out/"manifest.json").write_text(json.dumps(manifest,indent=2));print(manifest,flush=True)
    ladder_preview(scene,rigs);scene.frame_set(1)
    bpy.ops.wm.save_as_mainfile(filepath=str(out/"R11_Climb.blend"),compress=True)
    scene.render.filepath=str(out/"frames"/"climb_");scene.frame_step=2;bpy.ops.render.render(animation=True)
if __name__=="__main__":main()
