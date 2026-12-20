"""Generate UE 5.9 pine sprays and translucent weather surfaces without external images."""
from pathlib import Path
import runpy
import unreal as u

base=Path(__file__).parent
lib=runpy.run_path(str(base/'ValleyMaterials.py'))
ride=runpy.run_path(str(base/'RideMaterials.py'))
L,E,expr,link=lib['L'],lib['E'],lib['expr'],lib['connect']
ROOT=lib['ROOT']+'Materials'
P=u.MaterialProperty

SPRAY="""
float seed=floor(UV.x);
float2 q=float2(frac(UV.x)*2.-1.,saturate(UV.y));
float x=abs(q.x);
float width=(.78+.18*sin(3.14*q.y))*(1.-.86*pow(q.y,2.4));
float vein=q.y-x*.26+.017*sin(x*8.+seed);
float tooth=abs(frac(vein*9.+seed*.3)-.5)*2.;
float needles=abs(frac((vein+x*.083)*33.)-.5)*2.;
float shape=width*(.69+.22*tooth+.09*needles);
float edge=shape-x;
float twig=.045*(1.-q.y)-x;
float branch=max(twig,min(edge,(.88-tooth)*.69+.25*needles-.21*x));
return smoothstep(-.032,.032,branch);
"""
TINT="""
float seed=floor(UV.x);
float v=UV.y;
float x=abs(frac(UV.x)*2.-1.);
float fleck=sin((v-.23*x)*124.+seed)*.07+cos((v-.38*x)*246.)*.045;
float gain=.76+.40*frac(seed*.61803)+fleck;
float3 shade=lerp(float3(.014,.048,.024),float3(.091,.194,.057),saturate(.6*v+.33*x+.14*frac(seed*.34)));
shade*=float3(.76+.23*frac(seed*.72),1.,1.+.45*frac(seed*.41));
return shade*gain;
"""
SNOW="""
float2 xy=2.*UV-1.;
float d=length(xy);
float h=abs(cos(3.*atan2(xy.y,xy.x+.00001)));
float arms=1.-smoothstep(.45,.99,d+.16*(1.-h));
return .84*arms+.12*(1.-smoothstep(.0,.5,d));
"""
RAIN="""
float2 xy=abs(2.*UV-1.);
float streak=1.-smoothstep(.08,.88,xy.x);
return .39*streak*(1.-smoothstep(.04,1.,xy.y));
"""
WIND="""
float2 q=UV*2.-1.;
return .19*(1.-smoothstep(.3,1.,abs(q.x)))*(1.-smoothstep(.03,.31,abs(q.y-.27*sin(3.*q.x))));
"""

def surface(name,masked):
    """Make a two-sided surface for the existing instanced components."""
    path=ROOT+'/M_'+name
    mat=E.load_asset(path) if E.does_asset_exist(path) else u.AssetToolsHelpers.get_asset_tools().create_asset(
        'M_'+name,ROOT,u.Material,u.MaterialFactoryNew())
    if not mat:
        raise RuntimeError(name)
    L.delete_all_material_expressions(mat)
    mat.set_editor_property('two_sided',True)
    mat.set_editor_property('used_with_instanced_static_meshes',True)
    mat.set_editor_property('blend_mode',u.BlendMode.BLEND_MASKED if masked else u.BlendMode.BLEND_TRANSLUCENT)
    if not masked:
        mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
    return mat,L.create_material_expression(mat,u.MaterialExpressionTextureCoordinate,-1500,-120)

def finish(mat,outputs):
    """Stop the commandlet on a broken pin or a failed package write."""
    for node,prop in outputs:
        if not L.connect_material_property(node,'',prop):
            raise RuntimeError(str(prop))
    L.recompile_material(mat)
    if not E.save_loaded_asset(mat,False):
        raise RuntimeError(mat.get_name())
    u.log('PINE MATERIAL '+mat.get_name())

def needles(mounted):
    """Keep the original spray silhouette when fading an entire pine on the riding path."""
    mat,uv=surface('RideNeedles' if mounted else 'Needles',True)
    color=expr(mat,TINT,{'UV':uv},3,-830,-550)
    opacity=expr(mat,SPRAY,{'UV':uv},1,-880,90)
    if mounted:
        mat.set_editor_property('dither_opacity_mask',True)
        focus=L.create_material_expression(mat,u.MaterialExpressionVectorParameter,-920,990)
        focus.set_editor_property('parameter_name','RiderFocus')
        focus.set_editor_property('default_value',u.LinearColor(0,0,-1.e7,0))
        eye=L.create_material_expression(mat,u.MaterialExpressionCameraPositionWS,-950,820)
        zero=L.create_material_expression(mat,u.MaterialExpressionConstant3Vector,-1690,660)
        transform=L.create_material_expression(mat,u.MaterialExpressionTransformPosition,-1460,660)
        basis=u.MaterialPositionTransformSource
        transform.set_editor_property('transform_source_type',basis.TRANSFORMPOSSOURCE_INSTANCE)
        transform.set_editor_property('transform_type',basis.TRANSFORMPOSSOURCE_WORLD)
        link(zero,transform)
        pivot=L.create_material_expression(mat,u.MaterialExpressionVertexInterpolator,-1200,660)
        link(transform,pivot)
        fade=expr(mat,ride['MASK'],{'Pivot':pivot,'Eye':eye,'Target':focus},1,-660,740)
        opacity=expr(mat,'return Leaf*Fade;',{'Leaf':opacity,'Fade':fade},1,-300,150)
    ambient=expr(mat,'return LeafColor*.085;',{'LeafColor':color},3,-320,-480)
    rough=expr(mat,'return .91;',{'UV':uv},1,-400,-220)
    finish(mat,[(color,P.MP_BASE_COLOR),(ambient,P.MP_EMISSIVE_COLOR),(opacity,P.MP_OPACITY_MASK),(rough,P.MP_ROUGHNESS)])

def weather(name,profile,color):
    """Draw a soft profile on a camera-facing plane instead of a solid cube."""
    mat,uv=surface(name,False)
    alpha=expr(mat,profile,{'UV':uv},1,-670,150)
    rgb=expr(mat,'return float3('+color+');',{'UV':uv},3,-670,-210)
    finish(mat,[(rgb,P.MP_EMISSIVE_COLOR),(alpha,P.MP_OPACITY)])

if __name__=='__main__':
    needles(False)
    needles(True)
    weather('SoftSnow',SNOW,'2.1,2.24,2.48')
    weather('SoftRain',RAIN,'.46,.63,.77')
    weather('SoftWind',WIND,'.65,.68,.59')
    u.log('PINE SHADERS COMPLETE')
