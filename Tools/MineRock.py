"""Build the mine's world-aligned cliff material from the local rock scan."""
import unreal as u

ed = u.MaterialEditingLibrary
lib = u.EditorAssetLibrary
root, name = '/Game/CoastArt', 'M_MineRock'
if lib.does_asset_exist(root+'/'+name):
    mat = lib.load_asset(root+'/'+name)
    ed.delete_all_material_expressions(mat)
else:
    mat = u.AssetToolsHelpers.get_asset_tools().create_asset(name,root,u.Material,u.MaterialFactoryNew())
mat.set_editor_property('tangent_space_normal', False)

def expression(kind,x,y,**attrs):
    result = ed.create_material_expression(mat,kind,x,y)
    for k,v in attrs.items():
        result.set_editor_property(k,v)
    return result

pos = expression(u.MaterialExpressionWorldPosition,-1200,-400)
normal = expression(u.MaterialExpressionVertexNormalWS,-1550,-180)
surface = expression(u.MaterialExpressionVertexInterpolator,-1200,-180)
assert ed.connect_material_expressions(normal,'',surface,'')
prop = u.MaterialProperty
samplers = u.MaterialSamplerType
# Use the mesh normals for the projection even on Nanite surfaces.
# Each planar projection uses the same scale in centimetres.
projection = """
float3 p = P / 760.;
float3 n = normalize(N);
float3 w = pow(abs(n),4.);
w /= max(dot(w,float3(1,1,1)),.0001);
float3 a = Texture2DSample(T,TSampler,float2(p.y,-p.z)).rgb;
float3 b = Texture2DSample(T,TSampler,float2(p.x,-p.z)).rgb;
float3 c = Texture2DSample(T,TSampler,p.xy).rgb;
float3 blend = a*w.x+b*w.y+c*w.z;
"""
for i,(suffix,kind,output,code) in enumerate([
    ('diff',samplers.SAMPLERTYPE_COLOR,prop.MP_BASE_COLOR,"""
float variation=.91+.12*sin(p.x*3.1+p.z*2.7)+.09*sin(p.z*8.6-p.y*1.6);
return blend*float3(.82,.94,1.05)*variation;
"""),
    ('nor_dx',samplers.SAMPLERTYPE_NORMAL,prop.MP_NORMAL,"""
// Raw BC5 samples store the two tangent components in [0,1].
a.xy=a.xy*2.-1.; b.xy=b.xy*2.-1.; c.xy=c.xy*2.-1.;
float3 bump = float3(0,a.x,-a.y)*w.x + float3(b.x,0,-b.y)*w.y + float3(c.x,c.y,0)*w.z;
return normalize(n+.8*(bump-n*dot(n,bump)));
"""),
    ('arm',samplers.SAMPLERTYPE_MASKS,prop.MP_ROUGHNESS,'return clamp(blend.g,.45,.96);')
]):
    tex=expression(u.MaterialExpressionTextureObject,-1200,160+i*320,
                   texture=lib.load_asset(root+'/T_cliff_side_'+suffix+'_4k'),sampler_type=kind)
    inputs={'P':pos,'N':surface,'T':tex}
    pins=[]
    for key in inputs:
        pin=u.CustomInput()
        pin.set_editor_property('input_name',key)
        pins.append(pin)
    kind=u.CustomMaterialOutputType
    shader=expression(u.MaterialExpressionCustom,-480,i*340-350,inputs=pins,
                      output_type=kind.CMOT_FLOAT1 if i==2 else kind.CMOT_FLOAT3,code=projection+code)
    for key,source in inputs.items():
        assert ed.connect_material_expressions(source,'',shader,key)
    assert ed.connect_material_property(shader,'',output)
ed.recompile_material(mat)
assert lib.save_loaded_asset(mat,False)
