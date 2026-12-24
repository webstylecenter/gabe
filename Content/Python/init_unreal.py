"""Generate editable master materials once. Mesh attributes are supplied by Studio.h."""
import traceback
import unreal as ue

edit = ue.MaterialEditingLibrary
assets = getattr(ue, 'EditorAssetLibrary', None)  # Absent in standalone -game.
props = ue.MaterialProperty


def new_material(name):
    if assets is None or assets.does_asset_exist('/Game/' + name):
        return None
    return ue.AssetToolsHelpers.get_asset_tools().create_asset(
        name, '/Game', ue.Material, ue.MaterialFactoryNew())


def node(mat, kind, x, y, **settings):
    expr = edit.create_material_expression(mat, getattr(ue, 'MaterialExpression' + kind), x, y)
    for key, value in settings.items():
        expr.set_editor_property(key, value)
    return expr


def connect(source, target, pin):
    if not edit.connect_material_expressions(source, '', target, pin):
        raise RuntimeError('Cannot connect ' + pin)


def output(source, prop):
    if not edit.connect_material_property(source, '', prop):
        raise RuntimeError('Cannot connect ' + str(prop))


def save(mat):
    edit.recompile_material(mat)
    if not assets.save_loaded_asset(mat, False):
        raise RuntimeError('Save failed: ' + mat.get_name())


def mask(mat, source, y, green=False):
    channel = node(mat, 'ComponentMask', -490, y, r=not green, g=green, b=False, a=False)
    connect(source, channel, '')
    return channel


def shader(mat, code, y, **pins):
    inputs = []
    for key in pins:
        item = ue.CustomInput()
        item.set_editor_property('input_name', key)
        inputs.append(item)
    custom = node(mat, 'Custom', -780, y, code=code, inputs=inputs,
                  output_type=ue.CustomMaterialOutputType.CMOT_FLOAT3)
    for key, value in pins.items():
        connect(value, custom, key)
    return custom


def surface(name, water=False):
    mat = new_material(name)
    if not mat:
        return
    mat.set_editor_property('two_sided', True)
    packed = node(mat, 'VertexColor', -1600, 0)
    base = node(mat, 'Power', -1320, 0, const_exponent=2.2)
    connect(packed, base, 'Base')
    params = node(mat, 'TextureCoordinate', -1000, 380, coordinate_index=0)
    extra = node(mat, 'TextureCoordinate', -1000, 660, coordinate_index=1)
    output(mask(mat, params, 360), props.MP_ROUGHNESS)
    output(mask(mat, params, 500, True), props.MP_METALLIC)
    glow = node(mat, 'Multiply', -220, 660)
    connect(base, glow, 'A')
    connect(mask(mat, extra, 660), glow, 'B')
    output(glow, props.MP_EMISSIVE_COLOR)
    uv = node(mat, 'TextureCoordinate', -1460, -450, coordinate_index=2)
    # Continuous local coordinates keep the grain attached to moving objects.
    noise = """
struct Grain {
    float hash(float2 p) {
        float3 v=frac(p.xyx*float3(.1031,.1030,.0973));
        v+=dot(v,v.yzx+33.33);
        return frac((v.x+v.y)*v.z);
    }
    float n(float2 p) {
        float2 i=floor(p), f=frac(p);
        f=f*f*(3.-2.*f);
        return lerp(lerp(hash(i),hash(i+float2(1,0)),f.x),
                    lerp(hash(i+float2(0,1)),hash(i+1.),f.x),f.y);
    }
};
Grain g;
"""
    if water:
        clock = node(mat, 'ScalarParameter', -1460, -710, parameter_name='Seconds', default_value=0.0)
        waves = noise + """
float drop=Data.g;
float2 sea=Place*float2(1.7,3.8);
float2 fall=Place*float2(11.,.83)+float2(0,Clock*3.4);
float2 p=lerp(sea,fall,drop);
float a=g.n(p+float2(.42,-.22)*Clock);
float b=g.n(p*2.37+float2(-.83,.56)*Clock+a*.71);
float c=g.n(p*5.7+b+.4*Clock);
float d=g.n(p*11.3+c-.83*Clock);
float drift=.48*a+.28*b+.16*c+.08*d;
"""
        base = shader(mat, waves + """
float foam=lerp(smoothstep(.72,.91,drift),smoothstep(.42,.82,drift),drop);
float3 body=Pigment.rgb*lerp(.54,1.22,drift);
return lerp(body,float3(.62,.79,.78),foam*.86);
""", -300, Pigment=base, Place=uv, Clock=clock, Data=extra)
        normal = shader(mat, waves + """
float2 slope=float2(a+.38*c-.69,b+.38*d-.69);
return normalize(float3(slope*lerp(float2(.37,.54),float2(.52,.15),drop),1));
""", -780, Place=uv, Clock=clock, Data=extra)
    else:
        height = node(mat, 'TextureCoordinate', -1460, -680, coordinate_index=3)
        grain = noise + """
float2 p=float2(Place.x+.42*Place.y,HeightUV.x+.69*Place.y);
float organic=smoothstep(.47,.67,SurfaceData.r);
float plant=smoothstep(.008,.065,Pigment.g-Pigment.r);
float coarse=g.n(p*1.53);
float strata=g.n(p*float2(3.2,17.)+coarse*2.3);
float grit=g.n(p*36.+strata);
float fleck=g.n(p*93.);
"""
        pins=dict(Pigment=base,Place=uv,HeightUV=height,SurfaceData=params)
        base=shader(mat, grain + """
float rock=.55+.38*coarse+.28*strata+.19*grit+.13*fleck;
float leaves=.43+.53*coarse+.33*grit+.31*fleck;
float3 tone=lerp(float3(.82,.88,.92),float3(1.12,1.04,.89),coarse);
float3 finish=lerp(.96+.08*fleck,tone*lerp(rock,leaves,plant),organic);
return saturate(Pigment.rgb*finish);
""", -300, **pins)
        normal=shader(mat, grain + """
float2 pores=float2(grit-.5,fleck-.5);
float2 slope=pores*.32+float2(coarse-.5,strata-.5)*float2(.23,.44);
return normalize(float3(lerp(pores*.025,slope,organic),1));
""", -800, **pins)
    output(normal, props.MP_NORMAL)
    output(base, props.MP_BASE_COLOR)
    save(mat)


def particles():
    mat = new_material('M_Sparks')
    if not mat:
        return
    edit.set_material_usage(mat, ue.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    tint = node(mat, 'VectorParameter', -450, 0, parameter_name='Tint',
                default_value=ue.LinearColor(1, .6, .1, 1))
    output(tint, props.MP_BASE_COLOR)
    output(tint, props.MP_EMISSIVE_COLOR)
    save(mat)


for build in (lambda: surface('M_CoastStone'), lambda: surface('M_CoastWater', True), particles):
    try:
        build()
    except Exception:
        ue.log_error(traceback.format_exc())
