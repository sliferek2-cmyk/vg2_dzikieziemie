"""Portable contract test for the dedicated preview-material import graph.
Does not replace an actual Unreal shader compile or render.
"""
import ast
import pathlib
import unittest
from types import SimpleNamespace

class MockNode:
    """Record graph expression type and assigned properties."""
    def __init__(self,kind):
        self.kind=kind;self.properties={}
    def set_editor_property(self,name,value):
        self.properties[name]=value

class Graph:
    """Small Unreal editor test double for graph creation paths."""
    def __init__(self,existing=None,fail_connection=False,fail_save=False):
        self.existing=existing;self.fail_connection=fail_connection;self.fail_save=fail_save
        self.nodes=[];self.edges=[];self.outputs=[];self.material=None;self.compiled=False
    def does_asset_exist(self,path):return self.existing is not None
    def load_asset(self,path):return self.existing
    def create_asset(self,*args):self.material=MockNode('Material');return self.material
    def create_material_expression(self,mat,kind,x,y):
        node=MockNode(kind);self.nodes.append(node);return node
    def connect_material_expressions(self,a,aport,b,bport):
        self.edges.append((a.kind,aport,b.kind,bport));return not self.fail_connection
    def connect_material_property(self,a,port,prop):
        self.outputs.append((a.kind,prop));return not self.fail_connection
    def recompile_material(self,mat):self.compiled=True
    def save_loaded_asset(self,mat,only_dirty):return not self.fail_save

def make_importer(graph):
    """Execute the actual two import graph functions against the editor double."""
    tree=ast.parse(pathlib.Path(__file__).with_name('ImportSurvivalArt.py').read_text())
    functions=[n for n in tree.body if isinstance(n,ast.FunctionDef) and n.name in
               {'checked_connect','create_avatar_preview_material'}]
    defs=ast.Module(body=functions,type_ignores=[])
    types={kind:kind for kind in ('MaterialExpressionVertexColor','MaterialExpressionPixelNormalWS',
        'MaterialExpressionConstant3Vector','MaterialExpressionDotProduct','MaterialExpressionSaturate',
        'MaterialExpressionMultiply','MaterialExpressionAdd','MaterialExpressionConstant')}
    unreal=SimpleNamespace(EditorAssetLibrary=graph,AssetToolsHelpers=SimpleNamespace(get_asset_tools=lambda:graph),
        MaterialEditingLibrary=graph,Material=MockNode,MaterialFactoryNew=lambda:object(),
        LinearColor=lambda *v:v,MaterialShadingModel=SimpleNamespace(MSM_UNLIT='unlit'),
        MaterialProperty=SimpleNamespace(MP_EMISSIVE_COLOR='emissive'),**types)
    env={'unreal':unreal,'MATERIALS':'/Game/SurvivalArt/Materials'}
    exec(compile(defs,'ImportSurvivalArt.py','exec'),env)
    return env['create_avatar_preview_material']

class PreviewTests(unittest.TestCase):
    """Validate successful graph, existing assets and failure paths."""
    def test_graph(self):
        """Unlit shader must combine vertex palette, normal term and ambient."""
        g=Graph();make_importer(g)()
        self.assertEqual(g.material.properties['shading_model'],'unlit')
        self.assertTrue(g.material.properties['two_sided'])
        self.assertTrue(g.compiled)
        self.assertEqual(g.outputs,[('MaterialExpressionMultiply','emissive')])
        self.assertTrue(any(a=='MaterialExpressionVertexColor' for a,*_ in g.edges))
        self.assertEqual(len(g.edges),9)
    def test_preserve(self):
        """Existing material is preserved; wrong class fails."""
        g=Graph(existing=MockNode('Material'));make_importer(g)();self.assertEqual(g.nodes,[])
        with self.assertRaises(RuntimeError):make_importer(Graph(existing=object()))()
    def test_failures(self):
        """No success is claimed after a broken graph or failed save."""
        with self.assertRaises(RuntimeError):make_importer(Graph(fail_connection=True))()
        with self.assertRaises(RuntimeError):make_importer(Graph(fail_save=True))()

if __name__=='__main__':unittest.main()
