"""Rebuild only the Studio volcanic panorama and lava with the Unreal Python commandlet."""
from pathlib import Path
import unreal as u

ed = u.MaterialEditingLibrary
name = 'M_Marble'
root = '/Game/CoastArt'
if u.EditorAssetLibrary.does_asset_exist(root+'/'+name):
    mat = u.EditorAssetLibrary.load_asset(root+'/'+name)
    ed.delete_all_material_expressions(mat)
else:
    mat = u.AssetToolsHelpers.get_asset_tools().create_asset(name,root,u.Material,u.MaterialFactoryNew())
mat.set_editor_property('two_sided',True)
mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
node = ed.create_material_expression(mat,u.MaterialExpressionCustom,-600,0)
pins = []
channels = {'Coords':0, 'Band':1, 'Altitude':3, 'PositionXY':2}
inputs = (*channels, 'MoveX', 'Clock', 'Slope', 'FlashX', 'FlashZ', 'FlashPower')
for key in inputs:
    pin = u.CustomInput()
    pin.set_editor_property('input_name',key)
    pins.append(pin)
node.set_editor_property('inputs',pins)
node.set_editor_property('code',Path(__file__).with_suffix('.ush').read_text('utf-8-sig'))
node.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT3)
for i,key in enumerate(inputs):
    kind = u.MaterialExpressionScalarParameter
    if key in channels:
        kind = u.MaterialExpressionTextureCoordinate
    elif key == 'Slope':
        kind = u.MaterialExpressionVertexColor
    source = ed.create_material_expression(mat,kind,-1000,200*i)
    if key in channels:
        source.set_editor_property('coordinate_index',channels[key])
    elif key != 'Slope':
        source.set_editor_property('parameter_name',key)
    if not ed.connect_material_expressions(source,'',node,key):
        raise RuntimeError(key)
if not ed.connect_material_property(node,'',u.MaterialProperty.MP_EMISSIVE_COLOR):
    raise RuntimeError('Emissive output')
ed.recompile_material(mat)
if not u.EditorAssetLibrary.save_loaded_asset(mat,False):
    raise RuntimeError(name)
u.log('Marble material saved')
