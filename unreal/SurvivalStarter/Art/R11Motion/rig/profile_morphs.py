"""Portable translation of SurvivalAvatarModel.h additive profile slider formulas.
Coordinates here use Blender metres (+X left, -Y forward, +Z up). Height is
an independent uniform actor scale, not a morph that distorts the skeleton.
"""
FIELDS=('build','shoulders','waist','jaw','face','nose','proportion','chest','bust','cheeks','thigh','calf')

def falloff(d):
    """Quadratic influence confined to [-1,1]."""
    return max(0.,1.-d*d)

def blend(d):
    """Smooth compact influence matching the C++ profile."""
    return falloff(d)**2

def delta(point,sex,field,value):
    """Return one slider's displacement at -4..4 in native body dimensions."""
    if field not in FIELDS or sex not in ('female','male') or not -4<=value<=4:
        raise ValueError((sex,field,value))
    if value==0:return (0.,0.,0.)
    s,f,z=point[0]*100,-point[1]*100,point[2]*100
    h=174.813 if sex=='male' else 160.542;t=z/h
    ds=df=dz=0.
    head=falloff((t-.94)/.08)
    torso=falloff((t-.64)/.24)*falloff(s/46.)
    if field=='build':ds=s*.025*value*torso;df=f*.026*value*torso
    elif field=='shoulders':ds=s*.018*value*falloff((t-.78)/.12)
    elif field=='waist':ds=s*.025*value*falloff((t-.58)/.09)*falloff(s/33.)
    elif field=='face':ds=s*.021*value*head
    elif field=='jaw':ds=s*.025*value*falloff((h-z-17)/4.)
    elif field=='nose':df=.23*value*falloff(s/2.1)*falloff((h-z-13.5)/2.8)*falloff((f-(17. if sex=='male' else 15.5))/3.)
    elif field=='proportion':dz=h*.008*value*blend((t-.49)/(.46 if t<.49 else .34))
    elif field=='chest':
        rib=.023*value*blend((t-.711)/.113)*blend(s/26.);ds=rib*s;df=rib*(f-4.)
    elif field=='bust':df=.58*value*blend((t-.72)/.066)*blend((abs(s)-8.)/9.)*blend((f-16.)/15.)
    elif field=='cheeks':
        cheek=.16*value*blend((t-.918)/.023)*blend((abs(s)-5.)/5.)*blend((f-11.)/10.)
        df=cheek;ds=-cheek if s<0 else cheek
    elif field=='thigh':df=.035*value*blend((t-.395)/.125)*(f-4.)
    elif field=='calf':df=.04*value*blend((t-.165)/.095)*(f-3.)
    return (ds/100,-df/100,dz/100)

def morph_names():
    """Stable names for the 24 positive and negative blendshape targets."""
    return [f'{field}_{sign}' for field in FIELDS for sign in ('min','max')]
