"""Build two skinned humanoids and baked animations in Blender 4.3+.
Run: blender -b People.blend --python build_rig.py -- --output RigOutput
The input is the original Dzikie Ziemie character asset, not a game screenshot.
"""
import bpy
import sys, json, argparse, math, hashlib
from pathlib import Path
from mathutils import Vector, Quaternion
import numpy as np
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
from rig_math import skeleton,CLIPS,gait,track,attack_phase,two_bone_knee
from profile_morphs import FIELDS, delta, morph_names

def create_rig(mesh,joints):
    """Create the same named hierarchical skeleton on either body."""
    bpy.ops.object.select_all(action='DESELECT')
    data=bpy.data.armatures.new(mesh.name+'_skeleton')
    rig=bpy.data.objects.new(mesh.name+'_rig',data)
    bpy.context.collection.objects.link(rig)
    rig.location=mesh.location.copy()
    rig.show_in_front=True
    bpy.context.view_layer.objects.active=rig
    rig.select_set(True)
    bpy.ops.object.mode_set(mode='EDIT')
    for name,parent,head,tail,deform in skeleton(joints):
        bone=data.edit_bones.new(name);bone.head=head;bone.tail=tail
        bone.use_deform=deform
        if parent:bone.parent=data.edit_bones[parent]
        bone.align_roll(Vector((0,0,1)) if abs((bone.tail-bone.head).normalized().z)<.95 else Vector((0,-1,0)))
    bpy.ops.object.mode_set(mode='OBJECT')
    return rig

def distances(points,bone):
    """Vectorized squared point-to-bone-segment distances."""
    head=np.array(bone.head_local); d=np.array(bone.tail_local)-head
    t=np.clip((points-head)@d/(d@d),0,1)
    return np.sum((points-head-t[:,None]*d)**2,axis=1)

def mesh_islands(mesh):
    """Group mesh vertices into connected islands for separate garment weighting."""
    parent=list(range(len(mesh.data.vertices)))
    def root(a):
        """Find and compress disjoint set parents."""
        while parent[a]!=a:parent[a]=parent[parent[a]];a=parent[a]
        return a
    for edge in mesh.data.edges:
        a,b=(root(i) for i in edge.vertices);parent[a]=b
    islands={}
    for v in mesh.data.vertices:islands.setdefault(root(v.index),[]).append(v.index)
    return list(islands.values())

def skin(mesh,rig):
    """Assign at most four normalized influences, preventing left/right cross-talk."""
    bones=[b for b in rig.data.bones if b.use_deform]
    pts=np.array([v.co[:] for v in mesh.data.vertices]); z=pts[:,2];x=pts[:,0]
    h=max(z)
    ds=np.column_stack([distances(pts,b) for b in bones])
    for i,b in enumerate(bones):
        name=b.name
        if name.endswith('_l'):ds[x<-.025,i]+=2
        if name.endswith('_r'):ds[x>.025,i]+=2
        # Avoid upper arm influence on the cloth skirt and inner torso.
        if any(name.startswith(p) for p in ('upperarm','lowerarm','hand','thumb','index','middle','ring','pinky')):
            ds[(abs(x)<.18)&(z<h*.75),i]+=1
        if name.startswith(('thigh','calf','foot','ball')):
            ds[z>h*.59,i]+=1
        if name.startswith(('calf','foot','ball')):
            ds[z>h*.41,i]+=1
        if name!='head':ds[z>h*.92,i]+=4
        if name=='head':ds[z<h*.78,i]+=.6
    core={'pelvis','spine_01','spine_02','spine_03','neck_01','head'}
    for island in mesh_islands(mesh):
        q=pts[island];lo=q.min(0);hi=q.max(0)
        # Separate torso/tunic/belt hoops must not follow the hands or arms.
        if len(island)<10000 and lo[0]<-.10 and hi[0]>.10 and lo[2]>h*.38 and hi[2]<h*.90:
            allowed=core|({'thigh_l','thigh_r'} if lo[2]<h*.50 else set())
            for i,b in enumerate(bones):
                if b.name not in allowed:ds[island,i]+=4
        # Hair, eyes and facial accessories move with the head as rigid islands.
        if len(island)<10000 and lo[2]>h*.76 and abs(q[:,0]).max()<.15:
            for i,b in enumerate(bones):
                if b.name!='head':ds[island,i]+=4
    # Sparse top influences after a mild mesh-neighbour smoothing pass.
    full=1/(ds+.00008)**2
    full/=full.sum(axis=1,keepdims=True)
    edges=np.array([tuple(e.vertices) for e in mesh.data.edges],dtype=int)
    src=np.r_[edges[:,0],edges[:,1]];dst=np.r_[edges[:,1],edges[:,0]]
    counts=np.bincount(dst,minlength=len(pts))[:,None]
    for _ in range(2):
        avg=np.zeros_like(full);np.add.at(avg,dst,full[src])
        full=.72*full+.28*np.where(counts>0,avg/np.maximum(counts,1),full)
    ids=np.argsort(-full,axis=1)[:,:4]
    w=np.take_along_axis(full,ids,axis=1)
    w/=w.sum(axis=1,keepdims=True)
    mesh.vertex_groups.clear()
    groups=[mesh.vertex_groups.new(name=b.name) for b in bones]
    for v,(indexes,weights) in enumerate(zip(ids,w)):
        for i,k in zip(indexes,weights):groups[i].add([v],float(k),'REPLACE')
    original=mesh.matrix_world.copy()
    mesh.parent=rig;mesh.matrix_world=original
    mod=mesh.modifiers.new('Humanoid Skin','ARMATURE');mod.object=rig;mod.use_deform_preserve_volume=True
    return float(np.max(np.abs(w.sum(axis=1)-1)))

def add_profile_morphs(mesh,sex):
    """Preserve detailed creator sliders as named FBX blendshapes on the rigged mesh."""
    mesh.shape_key_add(name='Basis',from_mix=False)
    coords=[v.co.copy() for v in mesh.data.vertices]
    for field in FIELDS:
        for sign,value in [('min',-4),('max',4)]:
            key=mesh.shape_key_add(name=field+'_'+sign,from_mix=False)
            key.slider_min=0.;key.slider_max=1.
            for i,point in enumerate(coords):key.data[i].co=point+Vector(delta(point,sex,field,value))
            key.value=0.
 
def reset_pose(rig):
    """Reset all transforms before constructing an independent pose."""
    for b in rig.pose.bones:
        b.rotation_mode='QUATERNION'
        b.rotation_quaternion=Quaternion()
        b.location=(0,0,0);b.scale=(1,1,1)

def aim(rig,name,direction):
    """Aim a bone in rig space, converting the target orientation into its local basis."""
    b=rig.pose.bones[name]
    rest=b.bone.matrix_local.to_quaternion()
    rest_dir=rest@Vector((0,1,0))
    target=rest_dir.rotation_difference(Vector(direction).normalized())@rest
    basis=b.bone.matrix_local if b.parent is None else b.parent.matrix@b.parent.bone.matrix_local.inverted()@b.bone.matrix_local
    b.rotation_quaternion=basis.to_quaternion().inverted()@target
    bpy.context.view_layer.update()

def body(rig,bob,lean=0.,yaw=0.):
    """Translate the pelvis and rotate the chest around the root."""
    pelvis=rig.pose.bones['pelvis']
    pelvis.location=pelvis.bone.matrix_local.to_quaternion().inverted()@Vector((0,0,bob))
    rig.pose.bones['spine_03'].rotation_quaternion=Quaternion((0,1,0),yaw)@Quaternion((1,0,0),lean)
    bpy.context.view_layer.update()

def legs(rig,stride,bend,phase=None,lift=0.):
    """Use analytic IK to keep stance feet near the ground while flexing knees."""
    for side,sign in [('l',1),('r',-1)]:
        thigh=rig.pose.bones['thigh_'+side];calf=rig.pose.bones['calf_'+side]
        rest=rig.data.bones['foot_'+side].head_local.copy()
        step=stride*sign
        swing=max(0.,math.cos(phase)*sign) if phase is not None else 0
        # A lifted swing foot passes the planted foot. Crouch keeps both ankles grounded.
        target=rest+Vector((0,-step*.54,.12*swing*abs(stride)+lift))
        hip=thigh.head.copy()
        knee,ankle=two_bone_knee(hip,target,Vector((0,-1,0)),thigh.bone.length,calf.bone.length)
        aim(rig,'thigh_'+side,Vector(knee)-hip)
        aim(rig,'calf_'+side,Vector(ankle)-Vector(knee))
        aim(rig,'foot_'+side,(0,-1,-.28))
 
def align_hand(rig,side,shaft,preferred):
    """Align the palm's transverse socket axis with a held shaft, preserving wrist roll."""
    hand=rig.pose.bones['hand_'+side];grip=rig.data.bones['grip_'+side]
    axis=(grip.tail_local-grip.head_local).normalized()
    target=Vector(shaft).normalized()
    palm=(hand.bone.tail_local-hand.bone.head_local).normalized()
    q=axis.rotation_difference(target)
    current=q@palm;current-=target*current.dot(target)
    desired=Vector(preferred);desired-=target*desired.dot(target)
    if current.length>1e-5 and desired.length>1e-5:
        current.normalize();desired.normalize()
        ang=math.atan2(target.dot(current.cross(desired)),current.dot(desired))
        q=Quaternion(target,ang)@q
    world=q@hand.bone.matrix_local.to_quaternion()
    basis=hand.parent.matrix@hand.parent.bone.matrix_local.inverted()@hand.bone.matrix_local
    hand.rotation_quaternion=basis.to_quaternion().inverted()@world
    bpy.context.view_layer.update()

def curl_fingers(rig,side,curl):
    """Flex each phalanx along the anatomical rest curvature instead of one shared world axis."""
    for digit in ('thumb','index','middle','ring','pinky'):
        bones=[rig.pose.bones[f'{digit}_{n:02}_{side}'] for n in range(1,4)]
        first=(bones[0].bone.tail_local-bones[0].bone.head_local).normalized()
        last=(bones[-1].bone.tail_local-bones[-1].bone.head_local).normalized()
        axis=first.cross(last)
        if axis.length<1e-5:axis=Vector((1,0,0))
        else:axis.normalize()
        for b,angle in zip(bones,(.82,1.04,.55)):
            local=b.bone.matrix_local.to_quaternion().inverted()@axis
            b.rotation_quaternion=Quaternion(local,curl*angle*(.50 if digit=='thumb' else 1.))
    bpy.context.view_layer.update()

def arms(rig,left,right,curl=0.,shaft=None,two_handed=False):
    """Pose limbs, align a held tool, and optionally solve a supporting hand to its shaft."""
    for side,(upper,fore) in [('l',left),('r',right)]:
        aim(rig,'upperarm_'+side,upper)
        aim(rig,'lowerarm_'+side,fore)
        aim(rig,'hand_'+side,fore)
    if shaft is not None:
        align_hand(rig,'r',shaft,right[1])
        if two_handed:
            # Adjust the leading hand into the overlap of both arms' reach before solving the off-hand.
            axis=Vector(shaft).normalized()
            hand=rig.pose.bones['hand_l'];rest_offset=rig.data.bones['grip_l'].head_local-hand.bone.head_local
            align_hand(rig,'l',shaft,left[1])
            upper=rig.pose.bones['upperarm_l'];lower=rig.pose.bones['lowerarm_l']
            reach=upper.bone.length+lower.bone.length-.015
            for _ in range(4):
                target=rig.pose.bones['grip_r'].head-axis*.15
                transform=hand.matrix@hand.bone.matrix_local.inverted()
                offset=transform.to_3x3()@rest_offset
                wrist=target-offset
                delta=wrist-upper.head
                excess=delta.length-reach
                if excess<=0:break
                right_upper=rig.pose.bones['upperarm_r'];right_lower=rig.pose.bones['lowerarm_r']
                lead=rig.pose.bones['hand_r'].head-delta.normalized()*excess*1.08
                elbow,tip=two_bone_knee(right_upper.head,lead,Vector((-1,.2,-.25)),
                                         right_upper.bone.length,right_lower.bone.length)
                aim(rig,'upperarm_r',Vector(elbow)-right_upper.head)
                aim(rig,'lowerarm_r',Vector(tip)-Vector(elbow))
                align_hand(rig,'r',shaft,right[1])
            target=rig.pose.bones['grip_r'].head-axis*.15
            transform=hand.matrix@hand.bone.matrix_local.inverted()
            wrist=target-transform.to_3x3()@rest_offset
            elbow,tip=two_bone_knee(upper.head,wrist,Vector((1,.2,-.25)),upper.bone.length,lower.bone.length)
            aim(rig,'upperarm_l',Vector(elbow)-upper.head)
            aim(rig,'lowerarm_l',Vector(tip)-Vector(elbow))
            align_hand(rig,'l',shaft,left[1])
    curl_fingers(rig,'r',curl);curl_fingers(rig,'l',curl if two_handed else curl*.15)

def pose(rig,name,frame):
    """Produce a body pose for a locomotion or contextual action."""
    reset_pose(rig)
    duration,contact,_=CLIPS[name]
    t=frame/duration
    neutral_l=((.23,0,-1),(.12,-.2,-1))
    neutral_r=((- .23,0,-1),(-.12,-.2,-1))
    if name in ('idle','walk','run','sprint','crouch_idle','crouch_walk'):
        stride,bob,amp=gait(name,frame)
        bend=.80 if name.startswith('crouch') else .08
        body(rig,bob,amp*.14);legs(rig,stride,bend,2*math.pi*frame/duration)
        arms(rig,((.24,stride,-1),(.08,stride-.24,-1)),
                  ((-.24,-stride,-1),(-.08,-stride-.24,-1)),.15)
    elif name=='jump':
        lift=track([(0,0),(.18,-.16),(.5,.32),(.78,.04),(1,0)],t)
        bend=track([(0,.1),(.18,.85),(.5,.36),(.78,.75),(1,.1)],t)
        body(rig,lift);legs(rig,0,bend,lift=max(0,lift)+.10*math.sin(math.pi*t))
        arms(rig,((.45,-.5,-.5),(.2,-.8,.4)),((-.45,-.5,-.5),(-.2,-.8,.4)))
    else:
        p=attack_phase(name,frame) if contact else math.sin(math.pi*t)
        body(rig,-.035*abs(p),.10*max(0,p),.13*p);legs(rig,.16,.18)
        # Directional actions are distinct, with anticipation, impact and recovery.
        if name in ('chop_down','pick_down','hammer_down','shovel','axe_chop_r_to_l','hoe_pull'):
            ready=((- .12,-.65,-.65),(.46,-.75,.12))
            points=[(0,ready),(.34,((-.12,-.15,.92),(.12,-.55,.9))),
                    ((contact or 16)/duration,((-.12,-.8,-.52),(.18,-.95,-.65))),(1,ready)]
            right=track(points,t)
            left=track([(0,neutral_l),(.34,((.25,-.6,.65),(-.4,-.8,.5))),
                        ((contact or 16)/duration,((.22,-.8,-.35),(-.3,-1,-.3))),(1,neutral_l)],t)
            if name=='hammer_down':
                left=neutral_l
                right=track([(0,neutral_r),(.34,((-.22,-.15,.15),(-.10,-.1,1))),
                    (contact/duration,((-.2,-.7,-.55),(-.08,-1,-.25))),(1,neutral_r)],t)
            elif name=='shovel':
                right=track([(0,ready),(.24,((-.2,-.4,-.9),(.1,-.6,-.6))),
                    (contact/duration,((-.20,-.9,-.5),(-.05,-1,-.3))),
                    (.75,((-.22,-.65,.25),(.2,-.45,.75))),(1,ready)],t)
                left=track([(0,neutral_l),(.25,((.24,-.7,-.4),(-.3,-1,-.2))),
                    (.75,((.30,-.8,.1),(-.5,-.4,.7))),(1,neutral_l)],t)
            elif name=='axe_chop_r_to_l':
                right=track([(0,ready),(.34,((-.65,.15,.45),(-.45,-.35,.72))),
                    (contact/duration,((.35,-.85,-.35),(.65,-.62,-.48))),(1,ready)],t)
            elif name=='hoe_pull':
                right=track([(0,ready),(.25,((-.10,-.95,-.20),(.15,-.98,0))),
                    (contact/duration,((-.12,-.75,-.55),(.24,-.80,-.48))),
                    (.78,((-.24,.10,-.95),(.18,-.65,-.7))),(1,ready)],t)
            elif name=='pick_down':
                right=track([(0,ready),(.34,((-.1,-.18,.98),(.15,.10,.9))),
                    (contact/duration,((-.1,-.90,-.43),(.20,-.96,-.75))),(1,ready)],t)
        elif name.startswith('slash_'):
            if name=='slash_r_to_l':wind=((-1,.25,.25),(-.65,.35,.3));hit=((.35,-1,0),(.9,-.35,0))
            elif name=='slash_l_to_r':wind=((.35,-1,.1),(.95,-.35,.2));hit=((-1,-.2,.15),(-.8,-.5,.15))
            elif name=='slash_down':wind=((- .40,-.05,.95),(-.15,.15,1));hit=((- .15,-.8,-.4),(.05,-.8,-.7))
            else:wind=((- .45,.15,-1),(-.5,-.4,-.7));hit=((- .3,-.4,.95),(.1,-.5,.9))
            right=track([(0,neutral_r),(.34,wind),(contact/duration,hit),(1,neutral_r)],t);left=neutral_l
        elif name=='thrust':
            right=track([(0,neutral_r),(.34,((-.4,.65,-.4),(.05,-.65,.30))),
                         (contact/duration,((-.12,-1,.05),(.03,-1,0))),(1,neutral_r)],t)
            left=((.35,-.65,-.3),(-.3,-.9,.05))
        elif name=='sling_cast':
            right=track([(0,neutral_r),(.30,((-.25,.25,.95),(-.22,.55,.72))),
                (.48,((-.68,-.12,.65),(-.65,-.65,.4))),
                (contact/duration,((-.18,-1,.05),(.06,-1,.02))),(1,neutral_r)],t);left=neutral_l
        elif name=='sickle_sweep':
            right=track([(0,neutral_r),(.30,((-.68,-.2,-.55),(-.75,-.4,-.3))),
                (contact/duration,((.3,-.6,-.65),(.7,-.4,-.2))),(1,neutral_r)],t);left=neutral_l
        elif name=='bow_draw':
            left=track([(0,neutral_l),(.35,((.40,-1,.12),(.02,-1,.05))),(.72,((.40,-1,.12),(.02,-1,.05))),(1,neutral_l)],t)
            right=track([(0,neutral_r),(.24,((-.35,-1,.1),(.32,-1,.05))),(.60,((-.95,.1,.1),(.75,-.3,.12))),(.72,((-.95,.1,.1),(.75,-.3,.12))),(1,neutral_r)],t)
        elif name=='shield_block':
            left=track([(0,neutral_l),(.23,((.25,-.9,.2),(-.75,-.25,.25))),(.76,((.25,-.9,.2),(-.75,-.25,.25))),(1,neutral_l)],t);right=neutral_r
        else: # Eat and drink approach the mouth, then return to neutral.
            right=track([(0,neutral_r),(.4,((-.25,-.8,-.3),(.48,-.05,1))),
                         (.68,((-.25,-.8,-.3),(.48,-.05,1))),(1,neutral_r)],t);left=neutral_l
        shaft=None;two_handed=False
        if name in ('chop_down','pick_down','hammer_down','shovel','axe_chop_r_to_l','hoe_pull'):
            ready_axis=(-.12,-1,.18)
            wind,hit=(0,.38,1),(0,-.82,-.7)
            if name=='axe_chop_r_to_l':wind=(-.85,.1,.5);hit=(.88,-.25,-.45)
            if name=='hoe_pull':wind=(0,-1,.1);hit=(0,-.75,-.65)
            shaft=track([(0,ready_axis),(.34,wind),((contact or 16)/duration,hit),(1,ready_axis)],t)
            two_handed=name in ('chop_down','pick_down','shovel','axe_chop_r_to_l','hoe_pull')
        elif name.startswith('slash_'):
            wind,hit={'slash_r_to_l':((-1,.1,.4),(1,-.2,.25)),
                      'slash_l_to_r':((1,-.15,.25),(-1,-.2,.3)),
                      'slash_up':((-.3,-.25,-1),(.1,-.28,1)),
                      'slash_down':((-.15,.25,1),(.05,-.82,-.7))}[name]
            shaft=track([(0,(0,-.5,.9)),(.34,wind),(contact/duration,hit),(1,(0,-.5,.9))],t)
        elif name=='thrust':
            shaft=(0,-1,.1)
        elif name=='sickle_sweep':
            shaft=track([(0,(0,-.5,.8)),(.30,(-.7,-.2,.25)),(contact/duration,(.7,-.2,.25)),(1,(0,-.5,.8))],t)
        elif name=='sling_cast':
            shaft=track([(0,(0,-.5,-.8)),(.30,(-.3,.4,.8)),(contact/duration,(0,-1,0)),(1,(0,-.5,-.8))],t)
        arms(rig,left,right,.95 if name not in ('eat','drink') else .5,shaft,two_handed)

def make_actions(rig,sex):
    """Bake rig-specific quaternion actions with contact markers at 30 fps."""
    rig.animation_data_create()
    actions={}
    for name,(duration,contact,loop) in CLIPS.items():
        action=bpy.data.actions.new(f'{sex}_{name}');action.use_fake_user=True
        rig.animation_data.action=action
        frames=range(duration+1) # per-frame bake preserves the supporting grip through fast rotations
        previous={}
        for f in frames:
            pose(rig,name,f)
            for b in rig.pose.bones:
                # Quaternions q and -q are equivalent; enforce continuity before interpolation.
                q=b.rotation_quaternion.copy()
                if b.name in previous and q.dot(previous[b.name])<0:q.negate()
                previous[b.name]=q;b.rotation_quaternion=q
                b.keyframe_insert('rotation_quaternion',frame=f+1,group=b.name)
                if b.name=='pelvis':b.keyframe_insert('location',frame=f+1,group=b.name)
        if contact:action.pose_markers.new('CONTACT').frame=contact+1
        action['loop']=loop;action['contact_frame']=contact+1 if contact else -1
        actions[name]=action
    rig.animation_data.action=actions['idle']
    return actions

def export_fbx(path,rig,mesh=None,action=None):
    """Export a bind-pose skeletal mesh or one baked clip; no unrelated actions."""
    bpy.ops.object.select_all(action='DESELECT')
    rig.select_set(True);bpy.context.view_layer.objects.active=rig
    if mesh:mesh.select_set(True)
    rig.animation_data.action=action
    reset_pose(rig)
    bpy.context.scene.frame_set(1)
    if action:
        bpy.context.scene.frame_start=1;bpy.context.scene.frame_end=int(action.frame_range[1])
    bpy.context.view_layer.update()
    # Export both body types at the origin rather than studio display offsets.
    offset=rig.location.copy();original_name=rig.name;rig.location=(0,0,0);rig.name='DZHumanoidRig'
    try:
        bpy.ops.export_scene.fbx(filepath=str(path),use_selection=True,
            object_types={'ARMATURE','MESH'} if mesh else {'ARMATURE'},
            add_leaf_bones=False,axis_forward='-Y',axis_up='Z',use_mesh_modifiers=False,
            apply_unit_scale=True,bake_anim=bool(action),bake_anim_use_all_actions=False,
            bake_anim_use_nla_strips=False,bake_anim_force_startend_keying=True,
            bake_anim_simplify_factor=0.)
    finally:rig.location=offset;rig.name=original_name

def main():
    """Generate the editable scene, separate mesh/animation FBX and metadata."""
    parser=argparse.ArgumentParser();parser.add_argument('--output',type=Path,required=True)
    parser.add_argument('--no-fbx',action='store_true');parser.add_argument('--source',type=Path)
    args=parser.parse_args(sys.argv[sys.argv.index('--')+1:]);out=args.output.resolve();out.mkdir(parents=True,exist_ok=True)
    if args.source:
        from prepare_scene import prepare
        prepare(args.source.resolve())
    joints=json.loads((HERE/'joints.json').read_text())
    scene=bpy.context.scene;scene.render.fps=30
    info={}
    for sex in ('female','male'):
        mesh=bpy.data.objects[sex];rig=create_rig(mesh,joints[sex])
        error=skin(mesh,rig);add_profile_morphs(mesh,sex);actions=make_actions(rig,sex)
        info[sex]={'bones':len(rig.data.bones),'vertices':len(mesh.data.vertices),'weight_error':error,'clips':list(actions),'morphs':morph_names()}
        if not args.no_fbx:
            d=out/sex;d.mkdir(exist_ok=True)
            export_fbx(d/'SkeletalMesh.fbx',rig,mesh)
            for name,action in actions.items():export_fbx(d/(name+'.fbx'),rig,action=action)
        rig.animation_data.action=actions['idle']
    scene.frame_start=1;scene.frame_end=61;scene.frame_set(1)
    bpy.ops.wm.save_as_mainfile(filepath=str(out/'Humanoids.blend'),compress=True)
    checksums={f.relative_to(out).as_posix():hashlib.sha256(f.read_bytes()).hexdigest() for f in out.rglob('*.fbx')}
    checksums['Humanoids.blend']=hashlib.sha256((out/'Humanoids.blend').read_bytes()).hexdigest()
    (out/'manifest.json').write_text(json.dumps({'fps':30,'clips':CLIPS,'assets':info,'sha256':checksums},indent=2))
if __name__=='__main__':main()
