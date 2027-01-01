"""Rebuild the translucent player effects material in Unreal."""
from pathlib import Path
import unreal as u

ed = u.MaterialEditingLibrary
root, name = '/Game/CoastArt', 'M_Power'
if u.EditorAssetLibrary.does_asset_exist(root+'/'+name):
    mat = u.EditorAssetLibrary.load_asset(root+'/'+name)
    ed.delete_all_material_expressions(mat)
else:
    mat = u.AssetToolsHelpers.get_asset_tools().create_asset(name,root,u.Material,u.MaterialFactoryNew())
mat.set_editor_property('two_sided',True)
mat.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)

def link(a,b,key=''):
    if not ed.connect_material_expressions(a,'',b,key):
        raise RuntimeError('Connection failed '+key)

def custom(x,inputs,code,output):
    node = ed.create_material_expression(mat,u.MaterialExpressionCustom,x,0)
    pins = []
    for key in inputs:
        pin = u.CustomInput()
        pin.set_editor_property('input_name',key)
        pins.append(pin)
    node.set_editor_property('inputs',pins)
    node.set_editor_property('code',code)
    node.set_editor_property('output_type',output)
    for key,source in inputs.items():
        link(source,node,key)
    return node

params = {'P':ed.create_material_expression(mat,u.MaterialExpressionTextureCoordinate,-1800,0)}
for i,key in enumerate(['Clock','Style','DriftX','DriftZ','Pulse']):
    param = ed.create_material_expression(mat,u.MaterialExpressionScalarParameter,-1800,200+i*150)
    param.set_editor_property('parameter_name',key)
    params[key] = param

offset = custom(-1400,params,"""
float r=length(P);
float2 bend=P*float2(-.006,.0107)*(.3+r*r*r)+float2(DriftX,-DriftZ)*.002;
return Style==5?float2(0,0):bend;
""",u.CustomMaterialOutputType.CMOT_FLOAT2)
scene = ed.create_material_expression(mat,u.MaterialExpressionSceneColor,-1050,0)
scene.set_editor_property('input_mode',u.MaterialSceneAttributeInputMode.OFFSET_FRACTION)
link(offset,scene)
params['Behind'] = scene
fx = custom(-730,params,Path(__file__).with_suffix('.ush').read_text(),u.CustomMaterialOutputType.CMOT_FLOAT4)
for alpha,prop in [(False,u.MaterialProperty.MP_EMISSIVE_COLOR),(True,u.MaterialProperty.MP_OPACITY)]:
    mask = ed.create_material_expression(mat,u.MaterialExpressionComponentMask,-250,200*int(alpha))
    for channel in 'rgba':
        mask.set_editor_property(channel,(channel=='a')==alpha)
    link(fx,mask)
    if not ed.connect_material_property(mask,'',prop):
        raise RuntimeError('Mask')
ed.recompile_material(mat)
if not u.EditorAssetLibrary.save_loaded_asset(mat,False):
    raise RuntimeError(name)
