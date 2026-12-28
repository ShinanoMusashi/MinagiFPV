"""Create editable materials under /Game/Materials from the station's texture sources."""
import unreal as u
tools=u.AssetToolsHelpers.get_asset_tools()
L=u.MaterialEditingLibrary
P=u.MaterialProperty
path='/Game/Materials/'
def edit(o,**opts):
    for k,v in opts.items():o.set_editor_property(k,v)
    return o
def material(name,lit=False,pp=False,**kw):
    global mat
    mat=u.load_asset(path+name) if u.EditorAssetLibrary.does_asset_exist(path+name) else tools.create_asset(name,path[:-1],u.Material,u.MaterialFactoryNew())
    L.delete_all_material_expressions(mat)
    if pp:edit(mat,material_domain=u.MaterialDomain.MD_POST_PROCESS,blendable_location=u.BlendableLocation.BL_SCENE_COLOR_AFTER_TONEMAPPING)
    else:edit(mat,two_sided=True,shading_model=u.MaterialShadingModel.MSM_DEFAULT_LIT if lit else u.MaterialShadingModel.MSM_UNLIT,**kw)
def expr(name,x,y,**kwargs):
    return edit(L.create_material_expression(mat,getattr(u,'MaterialExpression'+name),x,y),**kwargs)
def wire(a,b,pin,out=''):
    assert L.connect_material_expressions(a,out,b,pin),(str(a),str(b),pin,out)
import re
build_filter=re.search(r'(?:^|\s)-surfaces=(\S+)',u.SystemLibrary.get_command_line())
build_keys=set(build_filter.group(1).split(',')) if build_filter else set()
def finish():
    if build_keys and mat.get_name()[2:] not in build_keys:return
    if "-nullrhi" not in u.SystemLibrary.get_command_line().lower():L.recompile_material(mat)
    assert u.EditorAssetLibrary.save_loaded_asset(mat,False)
    u.log('Minagi material '+mat.get_name())
def prop(n,key,output=''):
    assert L.connect_material_property(n,output,getattr(P,'MP_'+key)),key
def shader(code,inputs,dim=3,x=-420,y=0):
    ins=[edit(u.CustomInput(),input_name=k)for k in inputs]
    obj=expr('Custom',x,y,inputs=ins,output_type=getattr(u.CustomMaterialOutputType,'CMOT_FLOAT'+str(dim)),code=code,description='Minagi  /  '+mat.get_name())
    for k,n in inputs.items():wire(n,obj,k)
    return obj
white=u.load_asset('/Engine/EngineResources/WhiteSquareTexture')
material('M_Station',True)
al=expr('TextureSampleParameter2D',-980,-140,parameter_name='Albedo',texture=white)
vc=expr('VertexColor',-970,205)
col=expr('Multiply',-580,-55);wire(vc,col,'A');wire(al,col,'B')
ao=expr('TextureCoordinate',-835,481,coordinate_index=1)
col=shader('return Tint.rgb*(.48+.46*sqrt(saturate(Key.x))+.13*Key.y)*float3(1.067,1.,.947);',{'Tint':col,'Key':ao},3,-345,-177)
prop(col,'BASE_COLOR')
prop(expr('Constant',-360,110,r=.79),'ROUGHNESS')
prop(expr('Constant',-360,190,r=.24),'SPECULAR')
bounce=expr('Multiply',-330,345,const_b=.075);wire(col,bounce,'A');prop(bounce,'EMISSIVE_COLOR')
finish()
material('M_Grove',True,blend_mode=u.BlendMode.BLEND_MASKED)
fol=expr('TextureSample',-940,-190,texture=u.load_asset('/Game/Textures/T_Moss'))
vcol=expr('VertexColor',-940,90)
blade=shader("""
float d=Leaves.g;
float3 v=Pigment.rgb*float3(.84,.95,1.02);
return v*clamp(.24+6.1*d,.24,2.2)+Leaves.rgb*float3(.12,.06,.12);
""",{'Leaves':fol,'Pigment':vcol})
mask=shader('return saturate(Leaves.g*8.7-.17);',{'Leaves':fol},1,-435,300)
prop(mask,'OPACITY_MASK');prop(blade,'BASE_COLOR')
prop(expr('Constant',-230,136,r=.84),'ROUGHNESS')
prop(expr('Constant',-230,239,r=.13),'SPECULAR')
bounce=expr('Multiply',-210,389,const_b=.15);wire(blade,bounce,'A');prop(bounce,'EMISSIVE_COLOR')
finish()
material('M_Sky',is_sky=True)
sky=expr('TextureSample',-920,-30,texture=u.load_asset('/Game/Textures/T_Sky'))
sun=shader("""
float3 rgb = pow(max(float3(0.0005,0.0005,0.0005),Dome.rgb),0.45455)*3.31;
float rim=saturate(1.0+Eye.z*3.0);
return lerp(rgb,float3(.75,.97,1.13),rim*rim*.71);
""",{'Dome':sky,'Eye':expr('CameraVectorWS',-920,270)})
prop(sun,'EMISSIVE_COLOR');finish()
material('M_Lake',blend_mode=u.BlendMode.BLEND_TRANSLUCENT,use_translucency_vertex_fog=False)
rt=expr('TextureObjectParameter',-1160,-130,parameter_name='LakeView',texture=white)
wind=expr('TextureObject',-1160,-370,texture=u.load_asset('/Game/Textures/T_Wake'))
time=expr('Time',-1180,140)
eye=expr('CameraVectorWS',-1180,410)
pos=expr('WorldPosition',-1180,262)
params={name:expr('VectorParameter',-1550,100+idx*205,parameter_name='Ref'+name)for idx,name in enumerate(['Centre','Forward','Across','Down'])}
water=shader("""
float2 p=Point.xy*.01;
float2 a=p/9.6+Seconds*float2(-.021,.0045);
float2 b=float2(dot(p,float2(.82,-.573)),dot(p,float2(.573,.82)))/6.24+Seconds*float2(-.018,-.0095);
float3 w=Texture2DSample(Slope,SlopeSampler,a).rgb-.5;
float3 l=Texture2DSample(Slope,SlopeSampler,b).rgb-.5;
float3 m=Texture2DSample(Slope,SlopeSampler,p/35.+Seconds*float2(.007,-.002)).rgb-.5;
float2 g=w.rg+.58*l.rg+.24*m.rg;
float3 dir=Point.xyz-Centre.xyz;
float co=saturate(abs(Eye.z));
float2 uv=float2(.5,.5)+float2(dot(dir,Across),dot(dir,Down))/max(1.,dot(dir,Forward));
float near=smoothstep(.006,.088,co);
float2 wobble=g*float2(.0046,.0385)*(.15+.85*sqrt(near))*(.97+.62*m.b);
uv=clamp(uv+wobble,.002,.998);
float3 reflection=Texture2DSample(LakeView,LakeViewSampler,uv).rgb;
float broad=saturate(1.-co*3.39);
float2 tap=float2(.0004,.0033+.0073*broad)*smoothstep(.004,.048,co);
float3 scatter=Texture2DSample(LakeView,LakeViewSampler,clamp(uv+tap,.002,.998)).rgb
              +Texture2DSample(LakeView,LakeViewSampler,clamp(uv-tap,.002,.998)).rgb;
reflection=lerp(reflection,scatter*.5,.11+.39*broad);
float3 lit=reflection*(float3(.735,.808,.793)-saturate((co-.23)*2.)*.088);
float fres=pow(1.-co,4.45);
float3 lake=lerp(float3(.005,.038,.039),float3(.014,.068,.065),saturate(.48+.68*m.b+.105*w.b));
float distant=smoothstep(62.,166.,length(p.xy))*smoothstep(.021,.059,co);
lake+=float3(.066,.082,.075)*distant;
float shine=saturate(dot(g,float2(1.65,1.1))-.44);
float3 glint=shine*shine*float3(.148,.138,.109);
float3 surface=lerp(lake,lit,clamp(.073+.736*fres+.03*w.b,.06,.905));
surface=lerp(surface,reflection*float3(.692,.737,.707),.10*smoothstep(.026,.13,co)*(1.-smoothstep(.23,.40,co)));
// Broad daylight through the cloud gaps diffuses in the top layer. Keep the
// grazing forest and the lower two thirds of the posts fully reflected.
float horizon=smoothstep(.045,.208,co)*(1.-smoothstep(.32,.81,co));
float3 veil=float3(.112,.135,.165)*horizon*(.373+.16*l.b+.22*m.b);
return surface+veil+glint*saturate(co*5.);
""".replace('near','shoreline'),{'LakeView':rt,'Slope':wind,'Seconds':time,'Point':pos,'Eye':eye,**params})
prop(water,'EMISSIVE_COLOR')
ground=expr('SceneDepth',-982,695)
dist=expr('PixelDepth',-982,870)
prop(shader("""
float ray=max(0.,SeaBed-Surface)*.01;
float q=saturate(abs(Eye.z));
float f=pow(1.-q,3.34);
float coast=(1.-smoothstep(574.,924.,Point.y))*smoothstep(108.,226.,Point.y)*(1.-smoothstep(3770.,4150.,abs(Point.x)));
float trans=exp(-ray*.195-.095*ray*ray)*coast*(.974-.969*f)*smoothstep(.051,.21,q);
return saturate(1.-trans);
""",{'Point':pos,'Eye':eye,'SeaBed':ground,'Surface':dist},1,-435,480),'OPACITY')
finish()
material('M_Link',pp=True)
sc=expr('SceneTexture',-1000,0,scene_texture_id=u.SceneTextureId.PPI_POST_PROCESS_INPUT0)
pp=shader("""
float2 uv=GetViewportUV(Parameters);
float2 q=uv-.5;
float r=dot(q,q);
float2 p= .5+q*(.919+.145*r);
float2 grid=float2(1088.,612.);
float2 coarse = (floor(p*grid)+.5)/grid;
p=clamp(lerp(p,coarse,.30),.005,.995);
float2 d=.44/grid;
float2 c=ViewportUVToSceneTextureUV(saturate(p),14);
float3 base=SceneTextureLookup(c,14,true).rgb;
float3 left=SceneTextureLookup(ViewportUVToSceneTextureUV(saturate(p-d),14),14,true).rgb;
float3 right=SceneTextureLookup(ViewportUVToSceneTextureUV(saturate(p+d),14),14,true).rgb;
float3 col=base*.58 + (left+right)*.21;
col.rb=lerp(col.rb,float2(left.r,right.b),.11+r*.78);
float grey=dot(col,float3(.299,.587,.114));
col=lerp(grey.xxx,col,.92);
float phase=floor(Seconds*30.);
float h=frac(52.982*frac(dot(floor(p*grid)+float2(phase,phase*3.),float2(.06711056,.00583715))));
float m=frac(52.982*frac(dot(floor(p*grid/12.)+phase,float2(.06711056,.00583715))));
float noise=(h-.5)*.033+(m-.5)*.009+sin(uv.y*1840.)*.0028;
col=col*float3(1.016,1.01,.992) + float3(.012,.014,.016);
return saturate(lerp(col,floor(col*82.+.5)/82.,.34)*(1.-.52*r*r)+noise + Frame.rgb*.000001);
""",{'Frame':sc,'Seconds':expr('Time',-940,300)})
prop(pp,'EMISSIVE_COLOR');finish()

material('M_Range',blend_mode=u.BlendMode.BLEND_MASKED)
range0=expr('TextureSampleParameter2D',-960,-85,parameter_name='Albedo',texture=white)
fog=shader("""
float3 a=Summer.rgb;
return a*float3(.82,.862,.877)+.008;
""",{'Summer':range0})
prop(fog,'EMISSIVE_COLOR')
prop(range0,'OPACITY_MASK','A')
finish()
from pathlib import Path
source=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))/'Tools'/'surfaces.py'
exec(compile(source.read_text(),'surfaces.py','exec'),globals())
