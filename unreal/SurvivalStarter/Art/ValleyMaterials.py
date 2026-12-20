"""Rebuild Demo 8 surface shaders from shipped UE textures. No filesystem imports."""
import unreal as u

L = u.MaterialEditingLibrary
E = u.EditorAssetLibrary
ROOT = '/Game/SurvivalArt/'
# Value noise in centimetres. Interpolation gives continuous, low frequency colour
# transitions even across the seams between independently scaled terrain meshes.
NOISE = """
struct TerrainNoise {
    float hash(float2 cell) {
        float3 v=frac(cell.xyx*float3(.1031,.1030,.0973));
        v+=dot(v,v.yzx+33.33);
        return frac((v.x+v.y)*v.z);
    }
    float field(float2 pt) {
        float2 i=floor(pt), f=frac(pt);
        f=f*f*(3.-2.*f);
        return lerp(lerp(hash(i),hash(i+float2(1,0)),f.x),
                    lerp(hash(i+float2(0,1)),hash(i+1.),f.x),f.y);
    }
};
TerrainNoise t;
"""
GROUND = NOISE + """
float2 v=P.xy;
float patch=t.field(v/620.)*.59+t.field(v/198.)*.27+t.field(v/65.)*.14;
float dry=smoothstep(.35,.68,patch+(D.r-.11)*.65);
float3 moss=float3(.047,.081,.024);
float3 earth=float3(.134,.091,.046);
float3 meadow=lerp(moss,float3(.093,.115,.033),smoothstep(.2,.52,patch));
float3 base=lerp(meadow,earth,dry*.78);
float detail=clamp(dot(D,float3(2.6,2.,1.))+dot(B,float3(1.,1.4,.4)),.43,1.56);
return base*(.22+.78*detail)*(.82+.34*t.field(v/40.));
"""
ROOF = """
// Offset cedar shakes in overlapping courses, with filtered grooves.
float2 q=float2(P.y/20.,P.x/29.);
q.x+=.5*frac(floor(q.y)*.5)*2.;
float2 tile=floor(q);
float2 edge=min(frac(q),1.-frac(q));
float2 w=max(float2(.001,.001),fwidth(P.yx/float2(20.,29.)));
float2 joint=1.-smoothstep(float2(.014,.028)-w*.55,float2(.014,.028)+w*.55,edge);
joint*=1.-smoothstep(.09,.55,w);
float3 h=frac(tile.xyx*float3(.1031,.1030,.0973));
h+=dot(h,h.yzx+33.33);
float tint=frac((h.x+h.y)*h.z);
float fade=1.-smoothstep(.18,.7,max(w.x,w.y));
float shade=lerp(.94,.74+.4*tint,fade)*(1.-.56*max(joint.x,joint.y));
return D*float3(.52,.335,.245)*shade;
"""
LOG = """
float2 v=P.xy/50.;
float2 core=v-float2(.088,-.076);
float r=length(core)+.014*sin(v.x*12.+v.y*6.)+.009*cos(v.y*19.);
float phase=r*59.+1.28*sin(r*17.);
float fade=1.-smoothstep(1.65,4.6,fwidth(phase));
float ring=lerp(.18,smoothstep(.51,.995,sin(phase)),fade);
float3 cut=lerp(float3(.39,.17,.061),float3(.62,.385,.157),smoothstep(.68,.84,r));
cut*= (.68+min(.52,D.r*1.7))*(1.-.52*ring);
float rim=smoothstep(.866,.925,length(v));
float3 bark=D*float3(.83,.71,.64);
return abs(P.z)>49.97 ? lerp(cut,bark,rim) : bark;
"""
ROCK = NOISE + """
float2 pt=P.xy+float2(.42,.75)*P.z;
float f=t.field(pt/71.)*.64+t.field(pt/16.)*.36;
float3 rock=lerp(float3(.18,.205,.226),float3(.41,.37,.31),f);
float moss=smoothstep(.61,.79,f+(B.g-.2)*.7);
return lerp(D,B,.44)*lerp(rock,float3(.186,.226,.103),moss)*(.79+1.15*B.g);
"""
# World projection for static materials. Derive a dominant plane from the face,
# keeping board scale independent of mesh UVs and building dimensions.
PLANE = """
float3 n=abs(cross(ddx(P),ddy(P)));
float side=n.x>n.y?P.y:P.x;
bool topFace=n.z>max(n.x,n.y);
"""
# Map name, UV expression, diffuse expression, normal strength, roughness floor.
SURFACES = {
 'Ground':('Ground','return mul(float2x2(.8,.6,-.6,.8),P.xy)/158.;',GROUND,.34,.82),
 'Stone':('Stone','return (P.xy+float2(.67,-.72)*P.z)/88.;',ROCK,.32,.79),
 'Leaves':('Leaves','return UV*1.75;',"""
     float low=saturate(UV.y);
     return D*lerp(float3(.54,.56,.77),float3(.19,.265,.36),low)*(.85+.24*D.g);
 """,.26,.83),
 'Grass':('Grass','return UV;',"""
     return D*lerp(float3(.65,.66,.42),float3(.26,.32,.16),saturate(UV.y));
 """,.24,.84),
 'Cloth':('Cloth','return UV*2.;','return D*float3(.65,.63,.64);',.25,.84),
 'PineLog':('knotted_pine_bark','return float2(atan2(P.y,P.x)*.15915494+.5,-P.z*.017);',LOG,.51,.73),
 'OakRoof':('brown_planks_03','return P.yx/float2(148.,183.);',ROOF,.42,.71),
}
WOOD = {
 'Oak':('oak_wood_planks',244,'float2(-P.z,side)',(.52,.46,.39)),
 'OakFrame':('oak_wood_planks',173,'float2(side,-P.z)',(.22,.157,.128)),
 'OakFurniture':('oak_wood_planks',119,'float2(side,-P.z)',(.52,.42,.32)),
 'OakFloor':('wood_table',192,'float2(side,-P.z)',(.65,.70,.73)),
 'OakDoor':('medieval_wood',152,'float2(side,-P.z)',(.66,.44,.28)),
 'Timber':('oak_wood_planks',215,'float2(-P.z,side)',(.47,.35,.27)),
}
for name,(maps,size,faces,tone) in WOOD.items():
    SURFACES[name]=(maps,PLANE+f'return (topFace?P.yx:{faces})/{size}.;',
        f'return max(D*float3{tone},0.0);',.41,.63)

def connect(a,b,pin=''):
    """A missing pin must fail the commandlet before it writes a broken graph."""
    if not L.connect_material_expressions(a,'',b,pin):
        raise RuntimeError(f'Cannot connect {a} to {b} on {pin}')

def expr(mat,code,args,size,x,y):
    """Build a typed custom expression and connect every named input."""
    node=L.create_material_expression(mat,u.MaterialExpressionCustom,x,y)
    node.set_editor_property('code',code)
    node.set_editor_property('output_type',getattr(u.CustomMaterialOutputType,'CMOT_FLOAT'+str(size)))
    pins=[]
    for k in args:
        pin=u.CustomInput()
        pin.set_editor_property('input_name',k)
        pins.append(pin)
    node.set_editor_property('inputs',pins)
    for k,v in args.items():
        connect(v,node,k)
    return node

def texture(mat,maps,index,coords,y):
    """Use existing colour, DirectX normal and linear roughness maps."""
    key=('COLOR','NORMAL','MASKS')[index]
    stem=(maps+'_'+('Diffuse','nor_dx','Rough')[index] if '_' in maps
          else 'T_'+maps+'_'+('D','N','R')[index])
    tex=E.load_asset(ROOT+'Textures/'+stem)
    if not tex:
        raise RuntimeError(stem)
    node=L.create_material_expression(mat,u.MaterialExpressionTextureSample,-830,y)
    node.set_editor_property('texture',tex)
    node.set_editor_property('sampler_type',getattr(u.MaterialSamplerType,'SAMPLERTYPE_'+key))
    connect(coords,node,'UVs')
    return node

def build(name,spec):
    """Replace only the selected shaders, keeping their asset paths and mesh usage."""
    maps,uv,colour,strength,floor=spec
    mat=E.load_asset(ROOT+'Materials/M_'+name)
    if not mat:
        raise RuntimeError(name)
    L.delete_all_material_expressions(mat)
    if name in ('Ground','Grass','Leaves','Stone','Timber'):
        mat.set_editor_property('used_with_instanced_static_meshes',True)
    if name in ('Leaves','Grass','Cloth'):
        args={'UV':L.create_material_expression(mat,u.MaterialExpressionTextureCoordinate,-1650,-170)}
    else:
        pos=L.create_material_expression(mat,u.MaterialExpressionWorldPosition,-1850,-80)
        if name=='PineLog':
            local=L.create_material_expression(mat,u.MaterialExpressionTransformPosition,-1580,-80)
            trans=u.MaterialPositionTransformSource
            for prop,s in [('transform_source_type','WORLD'),('transform_type','LOCAL')]:
                key=next(k for k in dir(trans) if k.endswith('_'+s) and 'TRANSLATED' not in k and 'PERIODIC' not in k)
                local.set_editor_property(prop,getattr(trans,key))
            connect(pos,local)
            pos=local
        args={'P':pos}
    coords=expr(mat,uv,args,2,-1250,-180)
    channels=[texture(mat,maps,j,coords,-380+j*325) for j in range(3)]
    inputs=dict(args,D=channels[0])
    if name in ('Ground','Stone'):
        small=expr(mat,'return float2(V.x+V.y,V.y-V.x)*2.136;',{'V':coords},2,-1250,-730)
        inputs['B']=texture(mat,maps,0,small,-730)
    normal=f'return normalize(float3(N.xy*{strength},N.z));'
    n_args={'N':channels[1]}
    if name=='PineLog':
        normal='if(abs(P.z)>49.97)return float3(0,0,1);'+normal
        n_args.update(args)
    outputs=[expr(mat,colour,inputs,3,-390,-445),expr(mat,normal,n_args,3,-390,-80),
             expr(mat,f'return max({floor},R.r);',{'R':channels[2]},1,-390,260)]
    for channel,node in zip(('MP_BASE_COLOR','MP_NORMAL','MP_ROUGHNESS'),outputs):
        if not L.connect_material_property(node,'',getattr(u.MaterialProperty,channel)):
            raise RuntimeError(name+'/'+channel)
    L.recompile_material(mat)
    if not E.save_loaded_asset(mat,False):
        raise RuntimeError('Save failed '+name)
    u.log('DEMO8 saved '+name)

if __name__ == '__main__':
    for label,spec in SURFACES.items():
        build(label,spec)
    u.log('DEMO8 COMPLETE')
