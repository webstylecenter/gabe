"""Run with Blender 4.3 in background from the project root, auto-execution disabled."""
import bpy as b, numpy as np
from pathlib import Path
from mathutils import Vector
import shutil
base=Path("Intermediate/Palms").resolve()
out=Path("Atelier/Palms").resolve()
out.mkdir(exist_ok=True)
for i in [1,2,3]:
    src=base/str(i)
    f=next((src/'source').glob('*'))
    if i==2:
        b.ops.wm.read_factory_settings(use_empty=True)
        b.ops.import_scene.fbx(filepath=str(f))
    else:
        b.ops.wm.open_mainfile(filepath=str(f),use_scripts=False)
    sc=b.context.scene
    sc.frame_set(0)
    o=next(o for o in sc.objects if o.type=='MESH')
    b.ops.object.select_all(action='DESELECT')
    for item in sc.objects:
        if item.type in ['MESH','ARMATURE']:item.select_set(True)
    b.context.view_layer.objects.active=o
    v=np.array([o.matrix_world@x.co for x in o.data.vertices])
    low=v[v[:,2]<np.min(v[:,2])+.06]
    root=Vector((*(.5*(low.min(0)+low.max(0)))[:2],v[:,2].min()))
    print('ROOT',i,root,flush=True)
    if i!=3:
        o.location-=root
        b.ops.object.transform_apply(location=True,rotation=True,scale=True)
    for j,key in enumerate({1:['palm_tree*','palm-tree-trunk*'],2:['Tree.png'],3:['Palm_BaseColor*']}[i]):
        tex=next((src/'textures').glob(key))
        mat=b.data.materials.new('Palm%d_%d'%(i,j))
        o.material_slots[j].material=mat
        mat.use_nodes=True
        nodes=mat.node_tree.nodes
        img=nodes.new('ShaderNodeTexImage')
        img.image=b.data.images.load(str(tex))
        shader=nodes.get("Principled BSDF")
        mat.node_tree.links.new(img.outputs['Color'],shader.inputs['Base Color'])
        if tex.suffix=='.png':mat.node_tree.links.new(img.outputs['Alpha'],shader.inputs['Alpha'])
        shader.inputs['Roughness'].default_value=.67
        shutil.copyfile(tex,base/(mat.name+('.png' if tex.suffix=='.png' else '.jpg')))
    b.ops.export_scene.fbx(filepath=str(base/f'Palm{i}.fbx'),use_selection=True,add_leaf_bones=False,
        bake_anim=i==3,bake_anim_use_all_actions=False,bake_anim_use_nla_strips=False,bake_anim_step=2,
        bake_anim_simplify_factor=0,mesh_smooth_type='FACE',use_mesh_modifiers=True)
    sc.world=b.data.worlds.new('Studio')
    sc.world.color=(1.05,1.1,1.18)
    sc.render.engine='CYCLES'
    sc.cycles.device='CPU'
    sc.cycles.samples=36
    sc.cycles.use_denoising=True
    sc.cycles.transparent_max_bounces=32
    sc.render.film_transparent=True
    sc.render.image_settings.file_format='PNG'
    sc.render.image_settings.color_mode='RGBA'
    sc.render.resolution_x=sc.render.resolution_y=320
    sc.render.resolution_percentage=100
    sc.render.use_border=False
    sc.render.pixel_aspect_x=sc.render.pixel_aspect_y=1
    sc.use_nodes=False
    sc.view_settings.view_transform='Standard'
    sc.view_settings.look='None'
    sc.view_settings.exposure=0
    sc.view_settings.gamma=1
    height=v[:,2].max()-root.z
    b.ops.object.camera_add(location=(0,-16,height*.5))
    sc.camera=b.context.object
    sc.camera.rotation_euler=(1.57079633,0,0)
    sc.camera.data.type='ORTHO'
    sc.camera.data.ortho_scale=height*1.07
    b.ops.object.light_add(type='SUN')
    sun=b.context.object
    sun.rotation_euler=Vector((.45,.65,-1)).to_track_quat('-Z','Y').to_euler()
    sun.data.energy=3
    sc.render.filepath=str(out/f'{i}.png')
    b.ops.render.render(write_still=True)
