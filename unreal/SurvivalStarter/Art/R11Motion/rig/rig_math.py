"""Portable skeleton schema and animation timing for Dzikie Ziemie."""
from math import sin, cos, pi, sqrt

def skeleton(j):
    """Return a parent-first, identical humanoid topology for both body types."""
    bones = []
    def add(name, parent, start, end, deform=True):
        """Append a bone from anatomical joint names or explicit coordinates."""
        bones.append((name, parent, j[start] if isinstance(start,str) else start,
                      j[end] if isinstance(end,str) else end, deform))
    add('root', None, (0,0,0), (0,0,.15), False)
    add('pelvis','root','pelvis','spine-4')
    for name,parent,a,b in [('spine_01','pelvis','spine-4','spine-3'),
                            ('spine_02','spine_01','spine-3','spine-2'),
                            ('spine_03','spine_02','spine-2','neck'),
                            ('neck_01','spine_03','neck','head'),
                            ('head','neck_01','head','head-2')]:
        add(name,parent,a,b)
    for s in ('l','r'):
        k=lambda name: s+'-'+name
        suffix=lambda name: name+'_'+s
        add(suffix('clavicle'),'spine_03',k('clavicle'),k('shoulder'))
        add(suffix('upperarm'),suffix('clavicle'),k('shoulder'),k('elbow'))
        add(suffix('lowerarm'),suffix('upperarm'),k('elbow'),k('hand'))
        add(suffix('hand'),suffix('lowerarm'),k('hand'),k('finger-3-1'))
        for i,name in enumerate(('thumb','index','middle','ring','pinky'),1):
            parent=suffix('hand')
            for n in range(1,4):
                child=suffix(f'{name}_{n:02}')
                add(child,parent,k(f'finger-{i}-{n}'),k(f'finger-{i}-{n+1}'))
                parent=child
        add(suffix('thigh'),'pelvis',k('upper-leg'),k('knee'))
        add(suffix('calf'),suffix('thigh'),k('knee'),k('ankle'))
        add(suffix('foot'),suffix('calf'),k('ankle'),k('foot-1'))
        add(suffix('ball'),suffix('foot'),k('foot-1'),k('foot-2'))
        # Non-deforming attachment point; aligned with palm for later tool sockets.
        wrist=j[k('hand')]; knuckle=j[k('finger-3-1')]
        center=lerp(wrist,knuckle,.68)
        across=tuple(a-b for a,b in zip(j[k('finger-2-1')],j[k('finger-5-1')]))
        length=sqrt(sum(v*v for v in across))
        tip=tuple(c+.10*v/length for c,v in zip(center,across))
        add(suffix('grip'),suffix('hand'),center,tip,False)
    return bones

# Each tuple gives duration at 30 fps, contact frame (or None), looping.
CLIPS = {'idle':(60,None,True),'walk':(32,None,True),'run':(24,None,True),
         'sprint':(20,None,True),'crouch_idle':(60,None,True),'crouch_walk':(44,None,True),
         'jump':(32,None,False),'chop_down':(32,19,False),'pick_down':(40,24,False),
         'hammer_down':(28,16,False),'slash_r_to_l':(30,17,False),
         'slash_l_to_r':(30,17,False),'slash_up':(30,17,False),
         'thrust':(30,17,False),'shovel':(44,23,False),
         'bow_draw':(48,33,False),'shield_block':(36,None,False),
         'eat':(52,30,False),'drink':(56,32,False),
         'axe_chop_r_to_l':(32,19,False),'slash_down':(30,17,False),
         'sling_cast':(42,27,False),'hoe_pull':(44,23,False),'sickle_sweep':(34,20,False)}

def lerp(a,b,t):
    """Interpolate scalars or equal length tuples."""
    if isinstance(a,(tuple,list)):
        return tuple(lerp(x,y,t) for x,y in zip(a,b))
    return a+(b-a)*t

def ease(t):
    """Smoothstep clamped to the unit interval."""
    t=max(0.,min(1.,t))
    return t*t*(3-2*t)

def track(keys,t):
    """Sample a key track using smooth interpolation, including endpoint clamping."""
    if t<=keys[0][0]:return keys[0][1]
    for (a,x),(b,y) in zip(keys,keys[1:]):
        if t<=b:return lerp(x,y,ease((t-a)/(b-a)))
    return keys[-1][1]

def attack_phase(name, frame):
    """Frame-based wind-up/contact/recovery envelope with explicit contact alignment."""
    duration,contact,_=CLIPS[name]
    if contact is None:raise ValueError(name)
    return track([(0,0),(contact*.60,-1),(contact,1),(duration,0)],frame)

def gait(name,frame):
    """Return mirrored stride angles, body bob and crouch depth in metres."""
    duration,_,_=CLIPS[name]
    phase=2*pi*frame/duration
    stride={'idle':0,'walk':.46,'run':.70,'sprint':.86,'crouch_idle':0,'crouch_walk':.32}[name]
    crouch=.24 if name.startswith('crouch') else 0
    return (stride*sin(phase), .014*cos(phase*2)-crouch, stride)

def segment_distance_sq(point,a,b):
    """Squared distance to a finite segment, for skin weight tests."""
    d=tuple(y-x for x,y in zip(a,b)); v=tuple(y-x for x,y in zip(a,point))
    den=sum(x*x for x in d)
    t=max(0.,min(1.,sum(x*y for x,y in zip(d,v))/den)) if den else 0.
    return sum((x-t*y)**2 for x,y in zip(v,d))

def normalized_weights(distances,limit=4,epsilon=.00008):
    """Select nearest influences and normalize inverse squared weights."""
    selected=sorted(distances,key=lambda x:x[1])[:limit]
    raw=[(n,1/(d+epsilon)**2) for n,d in selected]
    total=sum(w for _,w in raw)
    return [(n,w/total) for n,w in raw] if total else []

def two_bone_knee(hip, target, pole, upper, lower):
    """Analytic two-link IK knee location; pole gives preferred bend direction."""
    sub=lambda a,b: tuple(x-y for x,y in zip(a,b))
    dot=lambda a,b:sum(x*y for x,y in zip(a,b))
    norm=lambda a:sqrt(dot(a,a))
    unit=lambda a:tuple(x/norm(a) for x in a)
    dvec=sub(target,hip)
    if norm(dvec)<1e-8:raise ValueError("Degenerate target")
    d=max(abs(upper-lower)+1e-6,min(upper+lower-1e-6,norm(dvec)))
    direction=unit(dvec)
    bend=sub(pole,tuple(dot(pole,direction)*x for x in direction))
    if norm(bend)<1e-8:raise ValueError("Pole parallel to limb")
    bend=unit(bend)
    a=(upper*upper-lower*lower+d*d)/(2*d)
    b=sqrt(max(0,upper*upper-a*a))
    knee=tuple(h+a*x+b*y for h,x,y in zip(hip,direction,bend))
    ankle=tuple(h+d*x for h,x in zip(hip,direction))
    return knee,ankle
