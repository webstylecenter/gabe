"""Run in the Unreal Python commandlet after staging Poly Haven sources."""
import unreal as u
from pathlib import Path

src = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_intermediate_dir())) / 'CoastArt'
lib = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
edit = u.MaterialEditingLibrary
prop = u.MaterialProperty
root = '/Game/CoastArt'


def put(obj, **fields):
    for k,v in fields.items():
        obj.set_editor_property(k,v)
    return obj


def ingest(file, name, options=None):
    task = put(u.AssetImportTask(), filename=str(src/file), destination_path=root,
               destination_name=name, automated=True, save=True, replace_existing=False)
    if options:
        put(task, options=options, factory=u.FbxFactory())
    tools.import_asset_tasks([task])
    objects = task.get_objects()
    if not objects:
        raise RuntimeError(file)
    return objects


def material(asset, alias=None, tint=None, resolution='4k'):
    name = 'M_'+(alias or asset)
    if lib.does_asset_exist(root+'/'+name):
        return lib.load_asset(root+'/'+name)
    mat=tools.create_asset(name,root,u.Material,u.MaterialFactoryNew())
    edit.set_material_usage(mat,u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    plant = asset in ['fern_02','grass_bermuda_01']
    if plant:
        put(mat,blend_mode=u.BlendMode.BLEND_MASKED,two_sided=True,opacity_mask_clip_value=.4,
            shading_model=u.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
    for i,channel in enumerate(['diff','nor_dx','arm']+(['alpha'] if plant else [])):
        suffix=asset+'_'+channel+'_'+resolution
        n='T_'+suffix
        tex=lib.load_asset(root+'/'+n) if lib.does_asset_exist(root+'/'+n) else ingest(suffix+'.jpg',n)[0]
        if i and not alias:
            comp=u.TextureCompressionSettings
            put(tex,compression_settings=comp.TC_NORMALMAP if i==1 else comp.TC_MASKS,srgb=False)
            lib.save_loaded_asset(tex,False)
        sample=edit.create_material_expression(mat,u.MaterialExpressionTextureSample,-720,420*i-440)
        put(sample,texture=tex,sampler_type=[u.MaterialSamplerType.SAMPLERTYPE_COLOR,
            u.MaterialSamplerType.SAMPLERTYPE_NORMAL,u.MaterialSamplerType.SAMPLERTYPE_MASKS,
            u.MaterialSamplerType.SAMPLERTYPE_MASKS][i])
        pins=[[('RGB',prop.MP_BASE_COLOR)],[('RGB',prop.MP_NORMAL)],
              [('R',prop.MP_AMBIENT_OCCLUSION),('G',prop.MP_ROUGHNESS)],[('R',prop.MP_OPACITY_MASK)]][i]
        if plant and i==0:
            pins.append(('RGB',prop.MP_SUBSURFACE_COLOR))
        if i==0 and tint:
            color=edit.create_material_expression(mat,u.MaterialExpressionConstant3Vector,-680,-700)
            put(color,constant=u.LinearColor(*tint,1.0))
            mul=edit.create_material_expression(mat,u.MaterialExpressionMultiply,-320,-440)
            assert edit.connect_material_expressions(sample,'RGB',mul,'A')
            assert edit.connect_material_expressions(color,'',mul,'B')
            sample=mul
            pins=[('',dest) for pin,dest in pins]
        for pin,dest in pins:
            if not edit.connect_material_property(sample,pin,dest):
                raise RuntimeError(str(dest))
    edit.recompile_material(mat)
    lib.save_loaded_asset(mat,False)
    return mat


def import_model(asset,resolution='4k'):
    mat=material(asset,resolution=resolution)
    nanite='rock' in asset or asset=='mountainside'
    if nanite:
        edit.set_material_usage(mat,u.MaterialUsage.MATUSAGE_NANITE)
        edit.recompile_material(mat)
        lib.save_loaded_asset(mat,False)
    options=put(u.FbxImportUI(),import_materials=False,import_textures=False,import_as_skeletal=False,
                automated_import_should_detect_type=False,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH)
    put(options.static_mesh_import_data,combine_meshes=False,auto_generate_collision=False,
        generate_lightmap_u_vs=False,build_nanite=nanite)
    existing=[p for p in lib.list_assets(root) if '/SM_'+asset in p]
    meshes=[lib.load_asset(p) for p in existing] if existing else ingest(asset+'_'+resolution+'.fbx','SM_'+asset,options)
    for mesh in meshes:
        for i in range(len(mesh.get_editor_property('static_materials'))):
            mesh.set_material(i,mat)
        lib.save_loaded_asset(mesh,False)
        box=mesh.get_bounding_box()
        u.log('GALE_MODEL '+mesh.get_name()+' '+str(box.min)+' '+str(box.max))


def fronds():
    name='M_PalmFrond'
    if lib.does_asset_exist(root+'/'+name):
        return
    mat=tools.create_asset(name,root,u.Material,u.MaterialFactoryNew())
    put(mat,two_sided=True,shading_model=u.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
    vertex=edit.create_material_expression(mat,u.MaterialExpressionVertexColor,-860,-100)
    uv=edit.create_material_expression(mat,u.MaterialExpressionTextureCoordinate,-860,190)
    fields=[put(u.CustomInput(),input_name=k) for k in ['LeafColor','LeafUV']]
    node=edit.create_material_expression(mat,u.MaterialExpressionCustom,-420,0)
    put(node,inputs=fields,output_type=u.CustomMaterialOutputType.CMOT_FLOAT3,code='''
float rib=1.-smoothstep(.0,.075,abs(LeafUV.x-.5));
float grain=.055*sin(LeafUV.x*39.+LeafUV.y*2.);
float light=.64+.46*LeafUV.y+.28*rib+grain;
return pow(saturate(LeafColor.rgb),2.2)*light;
''')
    assert edit.connect_material_expressions(vertex,'',node,'LeafColor')
    assert edit.connect_material_expressions(uv,'',node,'LeafUV')
    assert edit.connect_material_property(node,'',prop.MP_BASE_COLOR)
    assert edit.connect_material_property(node,'',prop.MP_SUBSURFACE_COLOR)
    edit.recompile_material(mat)
    lib.save_loaded_asset(mat,False)


def sea_mist():
    name='M_SeaMist'
    if lib.does_asset_exist(root+'/'+name):
        return
    mat=tools.create_asset(name,root,u.Material,u.MaterialFactoryNew())
    put(mat,two_sided=True,blend_mode=u.BlendMode.BLEND_TRANSLUCENT,
        shading_model=u.MaterialShadingModel.MSM_UNLIT)
    color=edit.create_material_expression(mat,u.MaterialExpressionConstant3Vector,-450,-180)
    put(color,constant=u.LinearColor(.74,.97,1.08,1.0))
    assert edit.connect_material_property(color,'',prop.MP_EMISSIVE_COLOR)
    uv=edit.create_material_expression(mat,u.MaterialExpressionTextureCoordinate,-850,100)
    clock=edit.create_material_expression(mat,u.MaterialExpressionTime,-850,350)
    fields=[put(u.CustomInput(),input_name=k) for k in ['MistUV','Seconds']]
    mist=edit.create_material_expression(mat,u.MaterialExpressionCustom,-460,110)
    put(mist,inputs=fields,output_type=u.CustomMaterialOutputType.CMOT_FLOAT1,code="""
struct Field {
    float h(float2 p) {
        float3 v=frac(p.xyx*float3(.1031,.103,.0973));
        v+=dot(v,v.yzx+33.33);
        return frac((v.x+v.y)*v.z);
    }
    float n(float2 p) {
        float2 i=floor(p),f=frac(p);
        f=f*f*(3.-2.*f);
        return lerp(lerp(h(i),h(i+float2(1,0)),f.x),
                    lerp(h(i+float2(0,1)),h(i+1.),f.x),f.y);
    }
};
Field g;
float2 uv=MistUV;
float2 p=uv*float2(8,3)-float2(Seconds*.023,0);
float a=g.n(p);
float b=g.n(p*2.7+a+.007*Seconds);
float c=g.n(p*6.4+b);
float cover=smoothstep(.31,.77,.53*a+.32*b+.15*c);
float2 edge=uv*(1.-uv)*4.;
return .19*cover*edge.x*edge.y*edge.y;
""")
    assert edit.connect_material_expressions(uv,'',mist,'MistUV')
    assert edit.connect_material_expressions(clock,'',mist,'Seconds')
    assert edit.connect_material_property(mist,'',prop.MP_OPACITY)
    edit.recompile_material(mat)
    lib.save_loaded_asset(mat,False)



for asset in ['rock_face_01','fern_02','grass_bermuda_01','rock_moss_set_01','coast_rocks_03']:
    if not lib.does_asset_exist(root+'/M_'+asset) or not any('/SM_'+asset in p for p in lib.list_assets(root)):
        import_model(asset)
for asset in ['cliff_side','leafy_grass','palm_tree_bark','aerial_grass_rock']:
    material(asset)
material('leafy_grass','SpringTurf',(.37,2.1,.29))
material('grass_bermuda_01','SpringBlades',(.65,1.63,.43))
fronds()
if not lib.does_asset_exist(root+'/SM_mountainside_mountainside_LOD0'):
    import_model('mountainside','8k')
material('aerial_grass_rock','IslandMoss',(.52,1.5,.51))
sea_mist()

# Seasonal ground and animated water. Texture sources use the same naming as above.
material('snow_02')
material('brown_mud_leaves_01')
material('brown_mud_leaves_01','AmberTrail',(2.5,1.35,.6))
material('grass_bermuda_01','AmberBlades',(2.2,.78,.26))
material('leafy_grass','RainTurf',(.20,.68,.25))
material('aerial_grass_rock','AmberRidge',(1.72,.76,.32))
material('aerial_grass_rock','FrostRidge',(1.96,2.52,3.55))
import runpy
runpy.run_path(str(Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())) / 'Tools/Weather.py'))
