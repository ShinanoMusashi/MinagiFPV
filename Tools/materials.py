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
from pathlib import Path
wx=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))/'Tools'/'weather_graph.py'
exec(compile(wx.read_text(),'weather_graph.py','exec'),globals())
weather_extras()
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
sun=wx_sky(sky)
prop(sun,'EMISSIVE_COLOR');finish()
material('M_Lake',blend_mode=u.BlendMode.BLEND_TRANSLUCENT,use_translucency_vertex_fog=False)
rt=expr('TextureObjectParameter',-1160,-130,parameter_name='LakeView',texture=white)
wind=expr('TextureObject',-1160,-370,texture=u.load_asset('/Game/Textures/T_Wake'))
time=expr('Time',-1180,140)
eye=expr('CameraVectorWS',-1180,410)
pos=expr('WorldPosition',-1180,262)
params={name:expr('VectorParameter',-1550,100+idx*205,parameter_name='Ref'+name)for idx,name in enumerate(['Centre','Forward','Across','Down'])}
params['RotorMap']=expr('TextureObjectParameter',-1710,-431,parameter_name='RotorMap',texture=white)
params['SplashAt']=expr('VectorParameter',-2160,620,parameter_name='SplashAt',default_value=u.LinearColor(0,0,0,0))
params['DiveFlow']=expr('VectorParameter',-2160,898,parameter_name='DiveFlow',default_value=u.LinearColor(0,0,0,0))
params['Jet']=expr('VectorParameter',-1710,-838,parameter_name='RotorAxis',default_value=u.LinearColor(0,0,0,0))
params['AirGrid']=expr('VectorParameter',-1710,-643,parameter_name='WakeFrame',default_value=u.LinearColor(0,0,0,0))
water=shader("""
float2 p=Point.xy*.01;
float2 a=p/9.6+Seconds*float2(-.021,.0045);
float2 b=float2(dot(p,float2(.82,-.573)),dot(p,float2(.573,.82)))/6.24+Seconds*float2(-.018,-.0095);
float3 w=Texture2DSample(Slope,SlopeSampler,a).rgb-.5;
float3 l=Texture2DSample(Slope,SlopeSampler,b).rgb-.5;
float3 m=Texture2DSample(Slope,SlopeSampler,p/35.+Seconds*float2(.007,-.002)).rgb-.5;
// Rotate the small wind normals into the same ENU frame as the shore, including a
// fine crosswind. Project angular offsets with the capture's true lens and roll.
float2 fine=Texture2DSample(Slope,SlopeSampler,p/2.815+Seconds*float2(.028,-.031)).rg-.5;
float2 g=w.rg+.54*float2(.82*l.r+.573*l.g,-.573*l.r+.82*l.g)+.24*m.rg+.41*fine;
// Water impact, radial ring with a short wake along the incident path.
float foamA=0.;
if(SplashAt.z>.0)
{
    float age=SplashAt.z;
    float2 trail=DiveFlow.xy*(1.-exp(-3.5*age))*.25;
    float2 rd=p-SplashAt.xy;
    float2 trailD=rd-trail;
    float forceA=.28+.72*sqrt(DiveFlow.z);
    float radiusA=length(rd)+.043*g.y;
    float distA=radiusA-age*(.86+.72*forceA);
    float ringA=sin(distA*46.)*exp(-abs(distA)*7.4-1.8*age);
    g+=forceA*ringA*rd/max(.033,radiusA)*.84;
    float wakeA=exp(-length(trailD)*3.8-2.4*age);
    foamA=forceA*(.22*abs(ringA)+.57*wakeA)*saturate(.55+3.4*fine.r+1.1*m.g);
    g+=wakeA*(l.rg+w.rg)*2.1;
}
// Small circular interference at the surveyed feet. The disturbance
// travels a short distance and does not interfere with the far bank.
float2 local=p-float2(p.x<0.?-1.832:1.829,22.005);
float rad=max(.01,length(local));
float envelope=1.-smoothstep(.216,1.236,rad);
float ring=sin((rad+.036*w.b)*43.-Seconds*3.38+p.x*.66);
float2 axis=local/rad;
g+=axis*envelope*(.116*ring+.073*m.b+.19*fine.r);
// AirGrid is the snapped origin of the moving wave solver in centimetres.
// Use the actual water point, never screen coordinates, for the wake.
""" + hx("Rings") + """
g+=(.41*splash+.61*fine)*Season.x;
float2 stillNormal=g;
float2 qWake=(Point.xy-AirGrid.xy)*AirGrid.z;
float2 slopeWake=0;
float churn=0, energy=0;
[branch] if(AirGrid.z>.000001 && max(abs(qWake.x),abs(qWake.y))<.485)
{
    float4 impulse=Texture2DSampleLevel(RotorMap,RotorMapSampler,qWake+.503125,0);
    float fringe=1.-smoothstep(.371,.482,max(abs(qWake.x),abs(qWake.y)));
    slopeWake=((impulse.rg*255.-128.)/127.)*fringe;
    churn=impulse.b*fringe;
    energy=impulse.a*fringe;
    // Crossed capillary packets inside the wash. Frequency and orientation
    // vary over each patch; a single perfect concentric ring would look stamped.
    float2 micro=Texture2DSampleLevel(Slope,SlopeSampler,p/.83+Seconds*float2(.198,-.123),0).rg-.5;
    float2 eddy=Texture2DSampleLevel(Slope,SlopeSampler,p.yx/1.72+Seconds*float2(-.073,.139),0).rg-.5;
    float2 d=p-Jet.xy;
    float altitude=saturate(Jet.z);
    float r=length(d);
    float2 radial=d/max(.035,r);
    float2 tanvec=float2(-radial.y,radial.x);
    float a1=dot(radial,float2(.65,.76));
    float a2=dot(radial,float2(-.81,.59));
    float w0=sin(d.x*26.+d.y*11.-Seconds*5.);
    float w1=sin(d.y*29.-d.x*16.-Seconds*7.18);
    float s=length(d+(.013+.013*altitude)*float2(w0,w1)+.063*eddy);
    float hz=1.-altitude*.22;
    float packet=sin(s*102.*hz-Seconds*21.+4.*eddy.x+.55*w1+1.9*a1);
    float inside=sin(r*177.*hz-Seconds*30.+5.*micro.y+1.48*w1+3.*a2);
    float cross=sin(length(d+.065*float2(1,-1)+.046*eddy)*83.-Seconds*19.7+3.1*micro.x-.62*w0);
    float active=1.-smoothstep(.4,.94,r);
    float focus=smoothstep(.016,.16,r)*active;
    float strength=pow(saturate(churn*1.68),.59);
    float2 little=(radial*(packet*.21+inside*.14+cross*.107)+tanvec*(inside*cross*.1+.31*micro.y));
    slopeWake=slopeWake*.41+strength*(little*focus+.78*micro+.32*eddy+.31*fine);
    slopeWake+=energy*(micro*.19+fine*.15);
    g+=slopeWake*1.53;
}
float3 dir=Point.xyz-Centre.xyz;
float co=saturate(abs(Eye.z));
float2 uv=float2(.5,.5)+float2(dot(dir,Across),dot(dir,Down))/max(1.,dot(dir,Forward));
float lakeLimit=smoothstep(.0012,.014,co);
float near=smoothstep(.004,.073,co);
float3 bend=float3(g.xy*co*.0275,dot(Eye.xy,g)*.042);
// Never sample below the reflected horizon, even in a narrow-angle lens.
float elevation=saturate(dir.z*rsqrt(max(1.,dot(dir,dir))));
bend.z=max(-.144*elevation,bend.z);
float2 wobble=float2(dot(bend,Across),dot(bend,Down))-(uv-.5)*dot(bend,Forward);
wobble=clamp(wobble,float2(-.044,-.058),float2(.044,.058));
uv=clamp(uv+wobble*(.23+.77*sqrt(near))*(1.05+.79*m.b),.002,.998);
float3 reflection=Texture2DSample(LakeView,LakeViewSampler,uv).rgb;
float broad=saturate(1.-co*3.09);
float reach=.0048+.013*broad*broad;
float2 up=float2(Across.z,Down.z)-(uv-.5)*Forward.z;
float2 tap=clamp(up*min(.309*elevation,reach*lakeLimit),-.046,.046);
float2 crest=clamp(up*reach*lakeLimit,-.046,.046);
float3 inner=Texture2DSample(LakeView,LakeViewSampler,clamp(uv+crest*.55,.002,.998)).rgb
             +Texture2DSample(LakeView,LakeViewSampler,clamp(uv-tap*.55,.002,.998)).rgb;
float3 outer=Texture2DSample(LakeView,LakeViewSampler,clamp(uv+crest*1.46,.002,.998)).rgb
             +Texture2DSample(LakeView,LakeViewSampler,clamp(uv-tap*1.46,.002,.998)).rgb;
float haze=saturate(.71+(.063-co)*4.51);
reflection=lerp(reflection,.171*outer+.329*inner,.094+.634*haze*haze);
float luminance=dot(reflection,float3(.236,.67,.094));
float skylight=smoothstep(.062,.52,luminance);
float3 lit=reflection*(float3(.735,.808,.793)-saturate((co-.23)*2.)*.088);
float fres=pow(1.-co,4.45);
float3 lake=lerp(float3(.002,.026,.031),float3(.011,.054,.065),saturate(.48+.68*m.b+.105*w.b));
float distant=smoothstep(62.,166.,length(p.xy))*smoothstep(.021,.059,co);
lake+=float3(.041,.053,.056)*distant*(1.-smoothstep(.092,.345,co));
float shine=saturate(dot(stillNormal,float2(1.65,1.1))-.44);
float3 glint=shine*shine*float3(.148,.138,.109);
""" + hx("LakeGlint") + """
float3 surface=lerp(lake,lit,clamp(.062+.745*fres+.027*w.b,.054,.905));
surface=lerp(surface,reflection*float3(.692,.737,.707),.10*smoothstep(.026,.13,co)*(1.-smoothstep(.23,.40,co)));
// Broad daylight through the cloud gaps diffuses in the top layer. Keep the
// grazing forest and the lower two thirds of the posts fully reflected.
float horizon=smoothstep(.045,.208,co)*(1.-smoothstep(.32,.81,co));
float3 veil=float3(.083,.102,.111)*horizon*(.248+.126*l.b+.189*m.b)*skylight;
float littoral=smoothstep(.0,.031,co)*(1.-smoothstep(.14,.28,co));
float3 air=lerp(float3(.017,.021,.018),float3(.055,.063,.049),saturate(.54+1.28*m.b));
// Higher radiance where direct light hits the opposite headland, lower in the
// reflection of the dark cedar canopy. At steep angles the blue lake body dominates.
float woods=smoothstep(.026,.142,luminance)*(1.-smoothstep(.17,.45,luminance));
float lightbank=smoothstep(.002,.062,reflection.g-reflection.r);
float3 film=surface+veil*absorb+air*absorb*littoral*(.26*skylight+woods*(.29+.52*lightbank));
float lip=1.-smoothstep(.207,.281+.044*fine.r,rad);
float meniscus=exp(-abs(rad-.243-.023*fine.r)*43.);
float3 wetBase=film*(1.-.356*lip)+float3(.005,.009,.008)*envelope*(.4+.41*ring);
wetBase+=float3(.044,.058,.069)*meniscus*(.53+.46*ring);
// At a steep viewing angle the sky reflection mostly disappears.
 // Keep visible contrast via the local normal and skylight on the ripples.
 float crestLight=dot(slopeWake,float2(-.52,.85));
 float rough=saturate(churn+.49*energy);
 float3 litWake=float3(.058,.097,.114)*(.059*rough+.44*max(0.,crestLight)+.39*dot(slopeWake,slopeWake));
 float sparkle=smoothstep(.161,.66,crestLight)*smoothstep(.01,.12,rough);
 litWake+=float3(.094,.111,.105)*sparkle*sparkle;
 wetBase*=1.-saturate(-crestLight*.79+churn*.094);
 return wetBase+litWake*absorb+glint*saturate(co*5.)+foamA*float3(.41,.49,.49)*absorb;
""".replace('near','shoreline'),{'LakeView':rt,'Slope':wind,'Seconds':time,'Point':pos,'Eye':eye,**params,**wx_orbit()})
prop(water,'EMISSIVE_COLOR')
ground=expr('SceneDepth',-982,695)
dist=expr('PixelDepth',-982,870)
prop(shader("""
float ray=max(0.,SeaBed-Surface)*.01;
float q=saturate(abs(Eye.z));
float f=pow(1.-q,3.34);
// A static, world-aligned gravel margin follows alternating bars and deeper pockets.
float2 xy=Point.xy*.01;
float bank=Texture2DSample(Slope,SlopeSampler,xy*float2(.048,.102)+float2(.38,.27)).b-.5;
float shoal=Texture2DSample(Slope,SlopeSampler,xy*float2(.187,.296)).b-.5;
float fringe=bank*2.97+shoal*.76+.55*sin(.574*xy.x+.22*xy.y)+.34*cos(.257*xy.x-.60);
float width=abs(xy.x)+fringe*1.36;
float tide=xy.y-fringe*.92+.71*smoothstep(21.,39.,width);
float coast=(1.-smoothstep(5.04,9.93,tide))*smoothstep(1.08,2.26,xy.y)*(1.-smoothstep(32.9,41.42,width));
// Attenuate the lower shelf in deep overhead views. Low level views retain the water clarity.
coast*=1.-.23*smoothstep(1450.,5280.,Surface)*smoothstep(.22,.75,q);
float trans=exp(-ray*.195-.095*ray*ray)*coast*(.974-.969*f)*smoothstep(.051,.21,q);
// See the sinking wing through water before the chase camera reaches
// the interface. No special pass is active during regular flight.
if(SplashAt.z>0.)
{
    float radiusA=length(xy-SplashAt.xy-DiveFlow.xy*(1.-exp(-3.5*SplashAt.z))*.21);
    float localA=1.-smoothstep(.75,2.6,radiusA);
    float visibilityA=exp(-1.6*ray)*(.45+.47*smoothstep(.025,.26,q));
    trans=max(trans,visibilityA*localA);
    // The reflection fades out continuously in front of the near clip.
    // Rays farther than the spray still see the normal lake.
    float lensA=5.2+5.5*sqrt(DiveFlow.z);
    float through=1.-smoothstep(.78*lensA,1.65*lensA,Surface);
    trans=max(trans,through);
}
return saturate(1.-trans);
""",{'Point':pos,'Eye':eye,'SeaBed':ground,'Surface':dist,'Slope':wind,'SplashAt':params['SplashAt'],'DiveFlow':params['DiveFlow']},1,-435,480),'OPACITY')
finish()
material('M_Link',pp=True)
sc=expr('SceneTexture',-1000,0,scene_texture_id=u.SceneTextureId.PPI_POST_PROCESS_INPUT0)
pp=shader(hx("Glass")+"""
float2 coarse = (floor(p*grid)+.5)/grid;
// Slight horizontal chroma bleed, preserving luma and cracks in the centre.
p=clamp(lerp(p,coarse,(.092+.22*r)*LinkMode.x),.001,.999);
float2 d=float2(.704,.092)/grid;
float2 c=ViewportUVToSceneTextureUV(saturate(p),14);
float3 base=SceneTextureLookup(c,14,true).rgb;
float3 left=SceneTextureLookup(ViewportUVToSceneTextureUV(saturate(p-d),14),14,true).rgb;
float3 right=SceneTextureLookup(ViewportUVToSceneTextureUV(saturate(p+d),14),14,true).rgb;
float3 mid=base*.51+(left+right)*.245;
float3 w=float3(.299,.587,.114);
float luma=dot(lerp(base,mid,.364+r*.772),w);
float3 chroma=mid-dot(mid,w);
float3 col=luma+chroma*.928;
col.rb=lerp(col.rb,float2(left.r,right.b),.018+r*.245);
float phase=floor(Seconds*30.);
float h=frac(52.982*frac(dot(floor(p*grid)+float2(phase,phase*3.),float2(.06711056,.00583715))));
float m=frac(52.982*frac(dot(floor(p*grid/12.)+phase,float2(.06711056,.00583715))));
float noise=(h-.5)*lerp(.028,.014,luma)+(m-.5)*.006+sin(uv.y*1840.)*.0015;
float fade=1.-smoothstep(.08,.503,luma);
col=col*float3(1.014,1.01,.998)+float3(.013,.015,.017)*fade;
col-=max(0.,col-.82)*.078;
""" + hx('Veil'),{'Frame':sc,'Seconds':expr('Time',-940,300),'LinkMode':wx_vec('LinkMode',(1,1.777,0),0),
    'Gravity':wx_vec('Gravity',(0,1,0),1),'SunUV':wx_vec('SunUV',(.5,.5,0),2),
    'BeadTravel':wx_vec('BeadTravel',(0,0,0),3)})
prop(pp,'EMISSIVE_COLOR');finish()

material('M_Range',blend_mode=u.BlendMode.BLEND_MASKED)
range0=expr('TextureSampleParameter2D',-960,-85,parameter_name='Albedo',texture=white)
fog=shader("""
float3 a=Summer.rgb;
float2 xy=Point.xy*.01;
float2 atlasUV=xy/1072.+.5;
// Combine the oblique and overhead lighting on the same world surface at a shallow angle.
// No change at platform height. The long horizontal stretches retain overhead canopy detail.
float3 canopy=Texture2DSample(Cover,CoverSampler,atlasUV).rgb;
float facing=smoothstep(.037,.208,Eye.z);
float view=facing*(1.-smoothstep(374.,512.,length(xy)));
float3 mixed=lerp(a,canopy*float3(1.067,1.004,.902),view*.675);
return mixed*float3(.837,.866,.873)+.008;
""",{'Summer':range0,'Cover':expr('TextureObject',-1320,-294,texture=u.load_asset('/Game/Textures/T_RidTop')),'Point':expr('WorldPosition',-1130,264),'Eye':expr('CameraVectorWS',-1050,468)})
prop(fog,'EMISSIVE_COLOR')
# The lower edge of the terrain extends slightly below water. The planar camera
# must only see the part above the waterline, even with global clip planes disabled.
visible=expr('Multiply',-254,530)
wire(range0,visible,'A','A')
wire(shader('return step(-.5,P.z);',{'P':expr('WorldPosition',-1096,772)},1,-636,668),visible,'B')
prop(visible,'OPACITY_MASK')
finish()
from pathlib import Path
source=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))/'Tools'/'surfaces.py'
exec(compile(source.read_text(),'surfaces.py','exec'),globals())
