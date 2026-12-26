"""Build Gale's weather shaders. Invoked by ImportCoast.py in the editor."""
import unreal as u

edit = u.MaterialEditingLibrary
prop = u.MaterialProperty
root = '/Game/CoastArt'


def put(obj, **fields):
    for k, v in fields.items():
        obj.set_editor_property(k, v)
    return obj


def create(name, transparent=False):
    if u.EditorAssetLibrary.does_asset_exist(root+'/'+name):
        if '-GaleRefreshWeather' not in u.SystemLibrary.get_command_line():
            return None
        mat=u.EditorAssetLibrary.load_asset(root+'/'+name)
        edit.delete_all_material_expressions(mat)
    else:
        mat = u.AssetToolsHelpers.get_asset_tools().create_asset(name,root,u.Material,u.MaterialFactoryNew())
    put(mat,two_sided=True)
    if transparent:
        put(mat,blend_mode=u.BlendMode.BLEND_TRANSLUCENT,shading_model=u.MaterialShadingModel.MSM_UNLIT)
    return mat


def save(mat):
    edit.recompile_material(mat)
    if not u.EditorAssetLibrary.save_loaded_asset(mat,False):
        raise RuntimeError(mat.get_name())


def inputs(mat):
    pins={}
    for i,k in enumerate(['Coords','Data','Loc','Aux']):
        pins[k]=put(edit.create_material_expression(mat,u.MaterialExpressionTextureCoordinate,-1500,i*220),
                    coordinate_index=i)
    for i,k in enumerate(['Clock','Season','MoveX','MoveZ','Flash']):
        pins[k]=put(edit.create_material_expression(mat,u.MaterialExpressionScalarParameter,-1900,i*230),
                    parameter_name=k,default_value=0.)
    return pins


def shader(mat,pins,dest,y,code,scalar=False):
    used={k:v for k,v in pins.items() if k in code}
    kind=u.CustomMaterialOutputType
    expr=put(edit.create_material_expression(mat,u.MaterialExpressionCustom,-760,y),
             inputs=[put(u.CustomInput(),input_name=k) for k in used],code=code,
             output_type=kind.CMOT_FLOAT1 if scalar else kind.CMOT_FLOAT3)
    for k,v in used.items():
        if not edit.connect_material_expressions(v,'',expr,k):
            raise RuntimeError(k)
    if not edit.connect_material_property(expr,'',dest):
        raise RuntimeError(str(dest))


noise="""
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
"""

# UV1.y distinguishes vertical water from open sea. UV3 holds cross-stream
# position and normalized free-fall time, or distance to the impact zone.
waves=noise+"""
float storm=abs(Season-1.)<.1 ? 1.:0.;
float falls=Data.y;
float t=Clock*(1.+storm*.72);
float2 swell=Loc*float2(1.7,3.2);
// Advect coherent bodies of water along the parabolic mesh. Their
// vertical scale grows as they accelerate towards the impact zone.
float flight=Aux.y-Clock*.52;
float2 stream=float2(Aux.x*8.6,flight*22.);
float warp=g.n(stream*.61+float2(0.,Clock*.37));
stream+=float2(.84*(warp-.5)+.22*sin(flight*23.+Aux.x*9.),.65*warp);
float2 p=lerp(swell,stream,falls);
float a=g.n(p+float2(-.37,.19)*t);
float b=g.n(p*2.15+.62*a+float2(.21,-.51)*t);
float c=g.n(p*5.31+.8*b-float2(.71,.34)*t);
float d=g.n(p*13.7+c+.48*t);
float roll=sin(Loc.x*2.36+Loc.y*1.85-t*1.53+.66*a);
float foam=.39*a+.31*b+.2*c+.1*d;
float lip=abs(Aux.x-.5)*2.;
float bubbles=g.n(p*float2(6.7,4.3)+1.4*c+.23*t);
float spray=g.n(float2(Aux.x*83.+2.*c,flight*160.+warp*3.-Clock*4.));
float froth=.62*foam+.15*bubbles+.13*spray+.10*d;
float aeration=smoothstep(.15,.98,Aux.y);
float white=lerp(max(smoothstep(.72-.12*storm,.91-.12*storm,foam+.09*roll),
            saturate((1.-Aux.y)*1.8+c*.5-.25)*step(Aux.y,1.2)),
            saturate(.64*smoothstep(.47,.78,froth+.056*aeration)
                +.16*smoothstep(.47,.87,spray)*aeration
                +.39*smoothstep(.84,1.,Aux.y)+.055*lip*lip),falls);
"""

mat=create('M_Breakers')
if mat:
    pins=inputs(mat)
    put(mat,blend_mode=u.BlendMode.BLEND_MASKED,opacity_mask_clip_value=.4)
    shader(mat,pins,prop.MP_BASE_COLOR,0,waves+"""
float3 deep=lerp(float3(.004,.072,.118),float3(.009,.31,.32),g.n(Loc*.18));
if(Season>2.5) deep=float3(.035,.145,.215);
deep=lerp(deep,float3(.011,.05,.077),storm);
float3 sea=deep*(.6+.64*b+.16*roll);
float glint=smoothstep(.75,.93,c*.6+d*.4+.13*roll);
sea+=float3(.21,.32,.38)*glint*(1.-storm*.5);
float3 river=lerp(float3(.006,.078,.099),float3(.082,.34,.36),saturate(.55*a+.45*warp));
return lerp(lerp(sea,river,falls),float3(.74,.87,.91),white);
""")
    shader(mat,pins,prop.MP_NORMAL,330,waves+"""
float2 slope=float2(a+.38*c-.69,b+.39*d-.695);
float2 sea=(slope*float2(.47,.63)+float2(.052,.09)*roll)*(1.+storm*1.55);
float2 ripples=float2(spray-.5,bubbles-.5);
return normalize(float3(lerp(sea,slope*float2(.28,.34)+ripples*.26,falls),1.));
""")
    shader(mat,pins,prop.MP_ROUGHNESS,660,waves+"""
return .085+.085*storm+.21*falls+.34*white;
""",True)
    shader(mat,pins,prop.MP_OPACITY_MASK,970,waves+"""
return (falls<.5 || lip < .88+.25*(foam-.38)+.057*sin(Clock*5.+Aux.y*28.)) ? 1.:0.;
""",True)
    shader(mat,pins,prop.MP_WORLD_POSITION_OFFSET,1280,"""
float storm=abs(Season-1.)<.1 ? 1.:0.;
float t=Clock*(1.+storm*.7);
float2 p=Loc;
float z=sin(.91*p.x+.47*p.y-t*1.51)+.59*sin(.43*p.x-1.42*p.y-t*1.98)+.24*sin(2.1*p.x+1.6*p.y-t*2.8);
if(Data.y>.5) return float3(-storm*Aux.y*Aux.y*104.+9.*Aux.y*sin(2.*p.x+25.*Aux.y-Clock*13.),
    13.*sin(p.x*2.-Clock*12.+Aux.y*23.)+storm*Aux.y*18.,0.);
return float3(0.,0.,z*(14.+storm*47.));
""")
    save(mat)

# Particles are individual world-space quads. Wrap them in a volume following the
# camera, preserving wind velocity when the player accelerates or reverses.
mat=create('M_Squall',True)
if mat:
    pins=inputs(mat)
    shader(mat,pins,prop.MP_WORLD_POSITION_OFFSET,0,"""
float r=Data.x, phase=Data.y*6.283185;
bool rain=Season<1.5, snow=Season>2.5;
float wind=rain ? -340.-94.*sin(Clock*1.3) : (snow? 47.:79.);
float speed=rain ? 900.+r*450. : (snow ? 45.+r*55. : 53.+r*47.);
float travel=rain ? -Clock*340.-(94./1.3)*(1.-cos(1.3*Clock)) : Clock*wind+22.*sin(Clock*1.6+phase);
float2 center=float2(MoveX,MoveZ);
float2 base=float2(Loc.x,Aux.x);
float2 dims=float2(2350.,1170.);
float2 pos=frac((base+float2(travel,-Clock*speed)-center)/dims+.5)*dims-.5*dims+center;
float2 corner=Coords-.5;
float2 delta;
if(rain) {
    float exposure=.008+.006*Data.y;
    delta=float2(corner.x*(.61+.62*r)-corner.y*wind*exposure,corner.y*speed*exposure);
}
else if(snow) delta=corner*(1.15+3.1*r);
else {
    float angle=Clock*(2.+r*3.)+phase;
    delta=mul(float2x2(cos(angle),-sin(angle),sin(angle),cos(angle)),
          corner*float2(6.+4.*r,4.*cos(angle*.72)));
}
return float3(pos.x-base.x+delta.x,0.,pos.y-base.y+delta.y)*4.;
""")
    shader(mat,pins,prop.MP_OPACITY,350,"""
float2 q=Coords*2.-1.;
if(Season<1.5) return (.19+.34*Data.x)*(1.-abs(q.y))*(1.-abs(q.x));
return (1.-smoothstep(.37,1.,dot(q,q)))*(.61+Data.x*.36);
""",True)
    shader(mat,pins,prop.MP_EMISSIVE_COLOR,680,"""
if(Season<1.5) return float3(.46,.69,.97)*(.61+Flash);
if(Season>2.5) return float3(1.2,1.48,1.76);
return lerp(float3(.88,.09,.009),float3(2.,.7,.04),Data.y);
""")
    save(mat)

mat=create('M_Cloudbank')
if mat:
    put(mat,shading_model=u.MaterialShadingModel.MSM_UNLIT)
    pins=inputs(mat)
    shader(mat,pins,prop.MP_EMISSIVE_COLOR,0,noise+"""
float2 p=Coords*float2(19.,5.)+float2(Clock*.065,0.);
float a=g.n(p), b=g.n(p*2.12+a), c=g.n(p*5.1+b), d=g.n(p*11.4+c);
float density=.48*a+.3*b+.15*c+.07*d;
float3 cloud=lerp(float3(.007,.012,.034),float3(.08,.14,.208),smoothstep(.27,.75,density));
return cloud+Flash*float3(.33,.51,.85)*(.4+density);
""")
    save(mat)

# Leaf clusters: irregular silhouettes cut into each crossed canopy card.
mat=create('M_Maple')
if mat:
    put(mat,blend_mode=u.BlendMode.BLEND_MASKED,opacity_mask_clip_value=.4,
        shading_model=u.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
    pins=inputs(mat)
    pins['Pigment']=edit.create_material_expression(mat,u.MaterialExpressionVertexColor,-1220,-240)
    leaves=noise+"""
float2 p=Coords*5.2;
float id=g.h(floor(p));
float2 q=(frac(p)-.5)*2.;
float angle=atan2(q.y,q.x)+id*6.28;
float edge=.78+.17*cos(5.*angle)+.085*cos(10.*angle);
float shape=length(q)/edge;
float dist=length(Coords-.5)*2.;
"""
    shader(mat,pins,prop.MP_OPACITY_MASK,0,leaves+"""
return max(1.-smoothstep(.44,.77,dist),step(shape,1.)*step(dist,.78+id*.38));
""",True)
    shader(mat,pins,prop.MP_BASE_COLOR,320,leaves+"""
return pow(saturate(Pigment.rgb),2.2)*(.54+.5*id+.1*shape);
""")
    shader(mat,pins,prop.MP_SUBSURFACE_COLOR,640,"return pow(saturate(Pigment.rgb),2.2)*.49;")
    save(mat)

# Preserve the original bark maps and leaf shading when adding wind.
for name,source in [('M_WindBark','M_palm_tree_bark'),('M_WindLeaves','M_PalmFrond')]:
    path=root+'/'+name
    if u.EditorAssetLibrary.does_asset_exist(path):
        if '-GaleRefreshWeather' not in u.SystemLibrary.get_command_line():
            continue
        mat=u.EditorAssetLibrary.load_asset(path)
        # Reuse the connected expression on subsequent shader rebuilds.
        node=edit.get_material_property_input_node(mat,prop.MP_WORLD_POSITION_OFFSET)
    else:
        mat=u.EditorAssetLibrary.duplicate_asset(root+'/'+source,path)
        node=None
    wind="""
// Both sides of the crown joint use the same height weight and phase.
// Distal leaflets add a faster oscillation to the slower trunk sway.
float phase=Data.y;
float gust=sin(Clock*1.3+phase*.14)+.46*sin(Clock*2.7+phase);
float flex=sin(Clock*4.7+phase+Loc.x*.92+Loc.y*.68);
float sway=lerp(-.016+.019*gust,-.064-.063*gust,Season);
float tip=Aux.x*(.075+.25*Season);
float x=Data.x*sway+tip*(.58*flex-.8-.48*gust);
float z=-Data.x*sway*sway*.5+tip*(.66*flex-.43*gust);
return 4.*float3(x,.23*Data.x*sway,z);
"""
    if node:
        put(node,code=wind)
    else:
        shader(mat,inputs(mat),prop.MP_WORLD_POSITION_OFFSET,1150,wind)
    save(mat)
