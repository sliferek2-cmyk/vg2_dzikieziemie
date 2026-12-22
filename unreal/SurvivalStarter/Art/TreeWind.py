"""Generate disposable pine and grass WPO material copies before cooking Demo 8.6."""
from pathlib import Path
import runpy
import unreal as u

HERE = Path(__file__).parent
LIB = runpy.run_path(str(HERE / 'ValleyMaterials.py'))
L, E = LIB['L'], LIB['E']
ROOT = '/Game/SurvivalArt/'
SLOTS = ('Strength', 'Radius', 'TipX', 'TipY', 'TipZ')


def pin(mat, slot):
    """Match DzTreeWind::Slot on both masked and ordinary materials."""
    node = L.create_material_expression(mat, u.MaterialExpressionScalarParameter, -2420, 1300+slot*180)
    node.set_editor_property('parameter_name', 'DzWind'+(SLOTS[slot] if slot<len(SLOTS) else 'Contact'+str(slot)))
    node.set_editor_property('use_custom_primitive_data', True)
    node.set_editor_property('primitive_data_index', slot)
    return node


def world(mat, point, y):
    """Preserve individual ISM/HISM pivots, scale, and the felling rotation."""
    node = L.create_material_expression(mat, u.MaterialExpressionTransformPosition, -1640, y)
    basis = u.MaterialPositionTransformSource
    node.set_editor_property('transform_source_type', basis.TRANSFORMPOSSOURCE_INSTANCE)
    node.set_editor_property('transform_type', basis.TRANSFORMPOSSOURCE_WORLD)
    LIB['connect'](point, node)
    return node


def relative(mat, point, root, y):
    """Subtract the world pivot before passing positions into float shader code."""
    node = L.create_material_expression(mat, u.MaterialExpressionSubtract, -1030, y)
    LIB['connect'](point, node, 'A')
    LIB['connect'](root, node, 'B')
    return node


def inputs(mat):
    """Supply the same solver inputs for bark, needles and mounted rendering."""
    strength, radius, x, y, z = [pin(mat, i) for i in range(len(SLOTS))]
    tip = LIB['expr'](mat, 'return float3(X,Y,Z);', {'X':x,'Y':y,'Z':z}, 3, -2030, 1800)
    zero = L.create_material_expression(mat, u.MaterialExpressionConstant3Vector, -2030, 1450)
    root = world(mat, zero, 1450)
    vertex = L.create_material_expression(mat, u.MaterialExpressionWorldPosition, -1640, 2100)
    eye = L.create_material_expression(mat, u.MaterialExpressionCameraPositionWS, -1640, 2400)
    return dict(Strength=strength, Radius=radius, Root=root,
                Axis=relative(mat, world(mat, tip, 1800), root, 1800),
                Vertex=relative(mat, vertex, root, 2100),
                EyeDelta=relative(mat, eye, root, 2400),
                Seconds=L.create_material_expression(mat, u.MaterialExpressionTime, -1030, 2700))


def material_copy(name, source):
    """Refresh only tagged generated assets, never the source material."""
    path = ROOT+'TreeWind/M_'+name
    if E.does_asset_exist(path):
        previous = E.load_asset(path)
        if not previous or E.get_metadata_tag(previous, 'DZGenerator') != 'TreeWind':
            raise RuntimeError('Unexpected material in generated folder '+path)
        if not E.delete_asset(path):
            raise RuntimeError('Cannot refresh generated material '+path)
    mat = E.duplicate_asset(ROOT+'Materials/M_'+source, path)
    if not mat:
        raise RuntimeError('Cannot duplicate '+source)
    return mat, path


def brood_material():
    """Give the creature a UV-locked stone pattern, independent tint and eye emission."""
    mat, path = material_copy('Brood','Stone')
    L.delete_all_material_expressions(mat)
    uv = L.create_material_expression(mat,u.MaterialExpressionTextureCoordinate,-1500,-120)
    grain = LIB['texture'](mat,'Stone',0,uv,-120)
    tint = L.create_material_expression(mat,u.MaterialExpressionVectorParameter,-920,180)
    tint.set_editor_property('parameter_name','BroodTint')
    glow = L.create_material_expression(mat,u.MaterialExpressionVectorParameter,-920,470)
    glow.set_editor_property('parameter_name','BroodGlow')
    base = LIB['expr'](mat,'return Tint.rgb * (0.50 + Grain.rgb * 2.4);',
                       {'Tint':tint,'Grain':grain},3,-460,0)
    for node, prop in [(base,u.MaterialProperty.MP_BASE_COLOR),(glow,u.MaterialProperty.MP_EMISSIVE_COLOR)]:
        if not L.connect_material_property(node,'',prop):
            raise RuntimeError('Missing creature material property')
    E.set_metadata_tag(mat,'DZGenerator','TreeWind')
    L.recompile_material(mat)
    if not E.save_loaded_asset(mat,False):
        raise RuntimeError('Cannot save '+path)


def generate(name):
    """Refuse to replace an authored WPO graph and fail on incomplete generation."""
    mat, path = material_copy(name,name)
    prop = u.MaterialProperty.MP_WORLD_POSITION_OFFSET
    if not mat or L.get_material_property_input_node(mat, prop):
        raise RuntimeError('Missing source or existing displacement '+name)
    mat.set_editor_property('used_with_instanced_static_meshes', True)
    shader = (HERE/('MeadowWind.ush' if name == 'Grass' else 'TreeWind.ush')).read_text(encoding='utf-8')
    params = inputs(mat)
    if name == 'Grass':
        # Interleaved player and nearest pawn, newest pair first.
        for i in range(8):
            xyz = {key:pin(mat, 5+3*i+j) for j,key in enumerate('XYZ')}
            params['Track'+str(i)] = LIB['expr'](mat, 'return float3(X,Y,Z);', xyz, 3, -2030, 2450+i*540)
    result = LIB['expr'](mat, shader, params, 3, -500, 1400)
    if not L.connect_material_property(result, '', prop):
        raise RuntimeError('WPO link failed '+name)
    E.set_metadata_tag(mat, 'DZGenerator', 'TreeWind')
    L.recompile_material(mat)
    if not E.save_loaded_asset(mat, False):
        raise RuntimeError('Cannot save '+path)


if __name__ == '__main__':
    for surface in ('Bark','Needles','RideBark','RideNeedles','Grass'):
        generate(surface)
    brood_material()
    u.log('DZ_TREE_WIND_COMPLETE')
