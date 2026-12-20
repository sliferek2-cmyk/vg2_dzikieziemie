"""Run in the UE editor after ValleyMaterials.py to create the three riding variants."""
from pathlib import Path
import runpy
import unreal as u

library=runpy.run_path(str(Path(__file__).with_name('ValleyMaterials.py')))
L,E=library['L'],library['E']
ROOT=library['ROOT']+'Materials/M_'
MASK="""
// The pivot is constant for every triangle in one tree, including instanced pines.
// A single opacity for the whole tree avoids leaving its tip floating over the rider.
float2 path=Target.xy-Eye.xy;
float span=length(path);
if(span<15. || span>2000. || abs(Target.z-Eye.z)>2000.) return 1.;
float2 dir=path/span;
float2 relative=Pivot.xy-Eye.xy;
float depth=dot(relative,dir);
float crossTrack=abs(dot(relative,float2(-dir.y,dir.x)));
float behindEye=1.-smoothstep(-105.,-52.,depth);
float behindRider=smoothstep(span+10.,span+76.,depth);
float beside=smoothstep(103.,155.,crossTrack);
float vertical=smoothstep(410.,535.,abs(Pivot.z-Target.z));
return max(max(behindEye,behindRider),max(beside,vertical));"""

def make_variant(name):
    """Retain the source PBR graph and add an eye-to-rider opacity mask."""
    dst=ROOT+'Ride'+name
    mat=E.load_asset(dst) if E.does_asset_exist(dst) else E.duplicate_asset(ROOT+name,dst)
    if not mat:
        raise RuntimeError(dst)
    mat.set_editor_property('blend_mode',u.BlendMode.BLEND_MASKED)
    mat.set_editor_property('dither_opacity_mask',True)
    mat.set_editor_property('used_with_instanced_static_meshes',True)
    # Reuse the mask's nodes on subsequent runs.
    old=L.get_material_property_input_node(mat,u.MaterialProperty.MP_OPACITY_MASK)
    if old:
        if not isinstance(old,u.MaterialExpressionCustom):
            raise RuntimeError('Unexpected opacity graph '+dst)
        old.set_editor_property('code',MASK)
    else:
        focus=L.create_material_expression(mat,u.MaterialExpressionVectorParameter,-950,990)
        focus.set_editor_property('parameter_name','RiderFocus')
        focus.set_editor_property('default_value',u.LinearColor(0,0,-1.e7,0))
        eye=L.create_material_expression(mat,u.MaterialExpressionCameraPositionWS,-950,820)
        zero=L.create_material_expression(mat,u.MaterialExpressionConstant3Vector,-1690,660)
        transform=L.create_material_expression(mat,u.MaterialExpressionTransformPosition,-1460,660)
        basis=u.MaterialPositionTransformSource
        transform.set_editor_property('transform_source_type',basis.TRANSFORMPOSSOURCE_INSTANCE)
        transform.set_editor_property('transform_type',basis.TRANSFORMPOSSOURCE_WORLD)
        library['connect'](zero,transform)
        pivot=L.create_material_expression(mat,u.MaterialExpressionVertexInterpolator,-1200,660)
        library['connect'](transform,pivot)
        mask=library['expr'](mat,MASK,{'Pivot':pivot,'Eye':eye,'Target':focus},1,-390,800)
        if not L.connect_material_property(mask,'',u.MaterialProperty.MP_OPACITY_MASK):
            raise RuntimeError('Cannot connect '+dst)
    L.recompile_material(mat)
    if not E.save_loaded_asset(mat,False):
        raise RuntimeError('Cannot save '+dst)
    u.log('RIDE MATERIAL '+name)

if __name__ == '__main__':
    for source in ('Leaves','Bark','PineLog'):
        make_variant(source)
    u.log('RIDE MATERIALS COMPLETE')
