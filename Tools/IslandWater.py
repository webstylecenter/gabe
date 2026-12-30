"""Cross-section of the jungle pools, in local UVs (units of 64 pixels)."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent))
from Weather import create, inputs, edit, u, prop, noise, shader, save

mat=create('M_IslandPool',True)
if mat:
    pins=inputs(mat)
    pins['Seconds']=edit.create_material_expression(mat,u.MaterialExpressionTime,-1800,1200)
    water=noise+"""
float2 p=Coords;
float t=Seconds;
float ripple=.023*sin(p.x*3.2+t*2.)+.012*sin(8.7*p.x-3*t)+.014*g.n(p*15+t);
float d=p.y+ripple;
float foam=1-smoothstep(.018,.062,abs(d));
float beam=pow(g.n(float2(p.x*3+d*.9+t*.45,d*.8)),3);
float caustic=pow(1-abs(sin(p.x*8+4*g.n(p*6+t*.6)+d*14)*cos(d*11-t*1.1)),12.);
"""
    shader(mat,pins,prop.MP_EMISSIVE_COLOR,0,water+"""
float3 sea=lerp(float3(.018,.31,.43),float3(.002,.047,.18),saturate(d*.34));
return sea+float3(.08,.38,.42)*(beam+.27*caustic)*exp(-d*.37)+foam*float3(.55,1.35,1.6);
""")
    shader(mat,pins,prop.MP_OPACITY,350,water+"""
return smoothstep(-.035,.001,d)*saturate(.31+.09*d+.48*foam+.09*beam);
""",True)
    save(mat)
