"""Import the three exported palm trees with the Unreal Python commandlet."""
from pathlib import Path
import unreal as u
src=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_intermediate_dir()))/'Palms'
root='/Game/Palms'
lib=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
edit=u.MaterialEditingLibrary
def put(obj,**attrs):
    for k,v in attrs.items():obj.set_editor_property(k,v)
    return obj

def load(file,name,opts=None):
    if lib.does_asset_exist(root+'/'+name):return lib.load_asset(root+'/'+name)
    task=put(u.AssetImportTask(),filename=str(src/file),destination_path=root,destination_name=name,automated=True,save=True)
    if opts:put(task,options=opts,factory=u.FbxFactory())
    tools.import_asset_tasks([task])
    u.log('PALM IMPORT '+str(task.imported_object_paths))
    return task.get_objects()[0]

for i in [1,2,3]:
    anim=i==3
    opts=put(u.FbxImportUI(),import_materials=False,import_textures=False,import_as_skeletal=anim,
        import_animations=anim,create_physics_asset=False,automated_import_should_detect_type=False,
        mesh_type_to_import=u.FBXImportType.FBXIT_SKELETAL_MESH if anim else u.FBXImportType.FBXIT_STATIC_MESH)
    if not anim:
        put(opts.static_mesh_import_data,combine_meshes=True,auto_generate_collision=False,generate_lightmap_u_vs=False)
    mesh=load(f'Palm{i}.fbx',f'Palm{i}',opts)
    u.log('PALM MESH '+str(mesh)+' '+str(mesh.get_bounds() if anim else mesh.get_bounding_box()))
    slots=mesh.get_editor_property('materials' if anim else 'static_materials')
    for index,slot in enumerate(slots):
        key=str(slot.get_editor_property('material_slot_name'))
        u.log('PALM SLOT '+key)
        if not key.startswith('Palm'):key=f'Palm{i}_{index}'
        masked=key in ('Palm1_0','Palm2_0')
        tex=load(key+('.png' if masked else '.jpg'),'T_'+key)
        name='M_'+key
        if lib.does_asset_exist(root+'/'+name):mat=lib.load_asset(root+'/'+name)
        else:
            mat=tools.create_asset(name,root,u.Material,u.MaterialFactoryNew())
            edit.set_material_usage(mat,u.MaterialUsage.MATUSAGE_SKELETAL_MESH if anim else u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
            put(mat,two_sided=True)
            if masked:put(mat,blend_mode=u.BlendMode.BLEND_MASKED,opacity_mask_clip_value=.37)
        if mat:
            edit.delete_all_material_expressions(mat)
            sample=edit.create_material_expression(mat,u.MaterialExpressionTextureSample,-510,0)
            put(sample,texture=tex)
            assert edit.connect_material_property(sample,'RGB',u.MaterialProperty.MP_BASE_COLOR)
            if masked:assert edit.connect_material_property(sample,'A',u.MaterialProperty.MP_OPACITY_MASK)
            fill=edit.create_material_expression(mat,u.MaterialExpressionMultiply,-220,240)
            put(fill,const_b=1.2)
            assert edit.connect_material_expressions(sample,'RGB',fill,'A')
            assert edit.connect_material_property(fill,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
            edit.recompile_material(mat)
            lib.save_loaded_asset(mat,False)
        if anim:
            put(slot,material_interface=mat)
            slots[index]=slot
        else:mesh.set_material(index,mat)
    if anim:
        put(mesh,materials=slots)
        u.log('PALM MATERIAL '+str(mesh.get_editor_property('materials')[0].material_interface))
    lib.save_loaded_asset(mesh,False)
for suffix in ['_Skeleton','_Anim']:
    assert lib.save_loaded_asset(lib.load_asset(root+'/Palm3'+suffix),False)
u.log('PALM DONE '+str(lib.list_assets(root)))
