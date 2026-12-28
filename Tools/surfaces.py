"""Material graph extensions imported after materials.py with its shared UE helpers."""
def albedo(y=-128):
 return expr('TextureSampleParameter2D',-1240,y,parameter_name='Albedo',texture=white)
def image(k,y,t=False):
 return expr('TextureObject' if t else 'TextureSample',-1240,y,texture=u.load_asset('/Game/Textures/T_'+k))
def relief(k,y=565):
 return expr('TextureSample',-1280,y,texture=u.load_asset('/Game/Textures/T_Relief'+k),sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS)
def f(k,r,x=-270,y=200):
 prop(expr('Constant',x,y,r=r),k)
def uvlight():return expr('TextureCoordinate',-808,1098,coordinate_index=1)
def temper(col):
 k=mat.get_name()
 if k in ('M_Ground','M_Bed'):return col
 if k in ('M_Spray','M_Sward','M_Blade','M_Vine','M_Twig'):
    expr0={
      'M_Vine':'(.27+.36*amb+.33*Sun)',
      'M_Blade':'(.132+.389*amb+.468*Sun)',
      'M_Spray':'(.086+.36*amb+.577*Sun)',
      'M_Twig':'(.21+.4*amb+.31*Sun)',
      'M_Sward':'(.141+.338*amb+.402*Sun)'}[k]
    return shader("""
float amb=sqrt(saturate(Lux.x));
float Sun=saturate(Lux.y);
float3 hue=lerp(float3(.764,.851,.425),float3(1.237,1.063,.471),saturate(amb*.52+Sun*.59));
float3 p=Location.xyz*.01;
float v=Texture2DSample(Shade,ShadeSampler,p.xy*.043+p.z*float2(.093,.029)).b;
float back=smoothstep(4.,9.,-p.y)*(1.-smoothstep(23.,31.,-p.y))*(1.-smoothstep(4.,8.,abs(p.x+7.86)));
float low=1.-smoothstep(3.91,8.96,p.z);
float through=smoothstep(.312,.765,v)*back;
float herb=lerp(.16,.52,saturate(.67+.6*Sun-.18*amb))*low*back;
hue*=1.+herb*float3(.74,.92,1.02);
float drift=lerp(.644,1.12,smoothstep(.21,.723,v));
return Base.rgb*hue*FACTOR*drift*(1.+through*1.235);
""".replace('FACTOR',expr0),{'Base':col,'Lux':uvlight(),'Location':worldpos(),'Shade':image('Wake',-777,True)},3,-224,-245)
 coeff={
    'M_Bole':(.357,.53,.186),'M_Earth':(.23,.57,.18),
    'M_Timber':(.6,.44,.18),'M_Masonry':(.41,.54,.16),'M_Sill':(.9,.29,.11),
    'M_Paving':(.614,.218,.136),'M_Lacquer':(.678,.198,.012),
    'M_Ajisai':(.488,.679,.131),'M_Crag':(.44,.57,.14),
    'M_Reef':(.42,.63,.117),'M_Stone':(.43,.58,.109),'M_Shale':(.29,.62,.23)
 }.get(k,(.51,.43,.12))
 return shader('return Base.rgb*dot(float3(1.,sqrt(saturate(Lux.x)),Lux.y),float3'+str(coeff)+')*float3(1.047,1.,.944);',{'Base':col,'Lux':uvlight()},3,-235,-222)
def lit(col,r=.74,s=.19,b=.05):
 col=temper(col)
 prop(col,'BASE_COLOR')
 if isinstance(r,float):f('ROUGHNESS',r)
 else:prop(r,'ROUGHNESS')
 f('SPECULAR',s,y=310)
 if b:
    e=expr('Multiply',-190,440,const_b=b);wire(col,e,'A');prop(e,'EMISSIVE_COLOR')
def rgb():
 return expr('VertexColor',-1150,130)
def worldpos():
 return expr('WorldPosition',-1120,360)
def deck(source,power):
 return shader("""
float3 p=Point.xyz*.01;
float2 uv=float2(p.x/34.,(p.y+6.35)/8.5);
float3 a=Texture2DSampleBias(West,WestSampler,uv+float2(1.,0.),-.83).rgb;
float3 b=Texture2DSampleBias(East,EastSampler,uv,-.83).rgb;
float3 deck=lerp(a,b,step(0.,p.x));
float3 n=normalize(Parameters.TangentToWorld[2]);
float coverage=(1.-smoothstep(32.2,33.97,abs(p.x)))*smoothstep(-6.34,-6.02,p.y)*(1.-smoothstep(1.96,2.14,p.y));
float3 ground=deck*float3(1.014,1.086,1.214);
return lerp(Base.rgb,ground,coverage*LEVEL*smoothstep(.34,.883,abs(n.z)));
""".replace('LEVEL',str(power)),{'Base':source,'Point':worldpos(),'West':image('ScanWest',-1360,True),'East':image('ScanEast',-1670,True)},3,-525,-287)
def pathstone(source):
 return shader("""
float3 p=Point.xyz*.01;
float2 uv=float2((p.x+18.5)/22.,(27.+p.y)/22.);
float3 a=Texture2DSample(Atlas,AtlasSampler,uv).rgb;
float3 n=normalize(Parameters.TangentToWorld[2]);
float side=abs(p.x+7.5);
float coverage=(1.-smoothstep(6.3,9.37,side))*smoothstep(-26.98,-23.1,p.y)*(1.-smoothstep(-6.49,-5.01,p.y));
float3 ground=a*float3(1.15,1.124,1.183);
return lerp(Base.rgb,ground,.817*coverage*smoothstep(.33,.886,n.z));
""",{'Base':source,'Point':worldpos(),'Atlas':image('ScanPath',-1360,True)},3,-525,-287)
def below_water():
 # Solve Snell's law for apparent depth. Only submerged points move. By sharing
 # this vertex stage the stems, shelf and separate stones remain in contact.
 p=expr('WorldPosition',-1250,1355)
 cam=expr('CameraPositionWS',-1250,1532)
 prop(shader("""
float2 run=Point.xy-Camera.xyz.xy;
float depth=max(.0,-Point.z);
float above=max(.001,Camera.z);
float k=dot(run,run)*.4375;
float ratio=.57;
[unroll] for(int t=0;t<4;++t){
    float z=above+depth*ratio;
    ratio=.750*z*rsqrt(max(.01,z*z+k));
}
float2 xy=Point.xy*.01;
float wave=sin(12.3*xy.x+20.2*xy.y-Seconds*1.7)+.52*sin(14.1*xy.x-5.81*xy.y+Seconds*.923);
float drift=sin(20.1*xy.x+4.12*xy.y+Seconds*.87);
float useWarp=smoothstep(.0,38.,depth);
return float3(float2(drift*.51,wave*.86)*useWarp,depth*(1.-ratio));
""".replace('Camera.xyz.xy','Camera.xy'),{'Point':p,'Camera':cam,'Seconds':expr('Time',-1230,1723)},3,-404,1370),'WORLD_POSITION_OFFSET')
def slope(q,level):
 prop(shader('float2 xy=(Map.rg-.5)*'+str(level*2.)+';return normalize(float3(xy,sqrt(saturate(1.-dot(xy,xy)))));',{'Map':q},3,-570,750),'NORMAL')
def upward():
 prop(shader('return float3(0,0,Face);',{'Face':expr('TwoSidedSign',-1090,680)},3,-410,730),'NORMAL')

material('M_Pane',blend_mode=u.BlendMode.BLEND_TRANSLUCENT,use_translucency_vertex_fog=False)
dirt=image('Wall',-250,True)
pane={'Point':worldpos(),'Eye':expr('CameraVectorWS',-1240,25),'Dust':dirt}
prop(shader("""
float3 p=Point.xyz*.01;
float g=Texture2DSample(Dust,DustSampler,float2(p.x+p.y,-p.z)*float2(2.7,.42)).r;
return float3(.066,.104,.084)*(g*.83+.5);
""",pane),'EMISSIVE_COLOR')
prop(shader("""
float3 p=Point.xyz*.01;
float g=Texture2DSample(Dust,DustSampler,float2(p.x+p.y,-p.z)*float2(2.7,.42)).r;
return .082+.22*pow(1.-saturate(abs(dot(Eye,Parameters.TangentToWorld[2]))),2.)+.10*abs(g-.29)+.094*smoothstep(0.,.13,2.76-p.z);
""",pane,1,-480,465),'OPACITY')
finish()

for name,coef,glow,cut in [('Spray',(2.24,2.33,1.53),.112,.298),('Sward',(2.48,2.84,1.915),.124,.26),('Vine',(1.14,1.09,.95),.069,.34)]:
 material('M_'+name,True,blend_mode=u.BlendMode.BLEND_MASKED,opacity_mask_clip_value=cut)
 a=albedo();color=shader('return Leaf.rgb*Pigment.rgb*float3'+str(coef)+';',{'Leaf':a,'Pigment':rgb()})
 prop(a,'OPACITY_MASK','A');lit(color,.763,.089,glow)
 if name!='Vine':
    weight=expr('Multiply',-939,1294,const_b=1.);wire(rgb(),weight,'A','A')
    prop(shader("""
float3 p=Point.xyz*.01;
float pulse=sin(Seconds*1.64-p.x*.94+.42*p.y+.64*p.z);
float detail=sin(Seconds*3.03+.5*p.x-2.4*p.y+.7*p.z);
float breeze=sin(Seconds*.61+p.x*.19-.3*p.y);
float amp=LEVEL*Weight*(.61+.38*breeze);
return amp*float3(pulse+.293*detail,.42*detail-.16*pulse,-.111*abs(detail));
""".replace('LEVEL','1.19' if name=='Sward' else '2.33'),{'Point':worldpos(),'Seconds':expr('Time',-1210,1480),'Weight':weight},3,-360,1166),'WORLD_POSITION_OFFSET')
 upward()
 finish()
material('M_Far',blend_mode=u.BlendMode.BLEND_MASKED,opacity_mask_clip_value=.29)
leaf=albedo()
far=shader("""
float3 c=Leaf.rgb*Tint.rgb*float3(2.043,2.215,1.48);
float shade=saturate((distance(Point.xyz,Cam.xyz)-3700.)*.000064);
float3 pos=Point.xyz*.01;
float grove=sin(.36*pos.x-.31*pos.y+.118*pos.z)*.169+sin(.67*pos.x+.339*pos.y)*.103;
float bank=1.-smoothstep(.21,2.02,pos.z);
float3 lit=c*clamp(.56+.46*saturate(pos.z*.12)+grove,.23,1.44);
float3 growth=lerp(lit+float3(.0016,.002,.0002),float3(.030,.037,.015),bank*.41);
return lerp(growth,float3(.111,.155,.194),shade*.426);
""",{'Leaf':leaf,'Tint':rgb(),'Point':worldpos(),'Cam':expr('CameraPositionWS',-1180,630)})
prop(far,'EMISSIVE_COLOR');prop(leaf,'OPACITY_MASK','A');finish()
material('M_Blade',True)
lit(rgb(),.708,.118,.124);upward();finish()
material('M_Twig',True)
lit(rgb(),.86,.13,.065);finish()
material('M_Bole',True)
bark=albedo();moss=image('Moss',-438,True)
grn=rgb();angle=expr('Multiply',-865,-815,const_b=1.)
wire(grn,angle,'A','A')
trunk=shader("""
float3 p=Point.xyz*.01;
float3 n=normalize(Parameters.TangentToWorld[2]);
float2 tile=float2(p.x+p.y*.47,p.y*.84-p.z*.84);
float3 lichen=Texture2DSample(Moss,MossSampler,tile*.66).rgb;
float growth = smoothstep(.056,.23,lichen.g+(.18-Bark.r)*.34);
float age = saturate(.14+.42*n.z+.21*n.y+.61*saturate((2.66-p.z)*1.07));
float3 box=p*float3(.724,.67,.515);
float3 blend=pow(abs(n),float3(5.,5.,5.));
blend/=max(.0001,blend.x+blend.y+blend.z);
float3 across=Texture2DSample(Grain,GrainSampler,box.yz*float2(1.,-1.)).rgb*blend.x
             +Texture2DSample(Grain,GrainSampler,box.xz*float2(1.,-1.)).rgb*blend.y
             +Texture2DSample(Grain,GrainSampler,float2(box.y,-box.x)).rgb*blend.z;
float3 wood=lerp(Bark.rgb,across,Flute)*float3(1.055,1.107,.937);
float vein=Texture2DSample(Grain,GrainSampler,float2(p.x+.73*p.y,p.z*.47)*1.93).r;
float fern=saturate((3.07-p.z)*.94);
wood*=.81+.34*saturate(vein*4.7);
wood*=1.+.33*fern;
float earth=saturate((2.13-p.z)*1.48);
float3 hyb=lerp(wood,lichen*float3(.539,.494,.198),saturate(growth*age*(.67+.21*fern)));
return hyb*Hue.rgb*lerp(float3(1.,1.,1.),float3(.84,.97,.64),earth);
""",{'Bark':bark,'Hue':grn,'Point':worldpos(),'Moss':moss,'Grain':image('Bark',-730,True),'Flute':angle})
bump=relief('Bark')
lit(trunk,shader('return clamp(.38+.58*R.b,.54,.86);',{'R':bump},1,-580,288),.225,.035)
prop(shader('float2 g=(Map.rg-.5)*lerp(1.88,.48,Flute);return normalize(float3(g,1.));',{'Map':bump,'Flute':angle},3,-522,735),'NORMAL');finish()
for name,src,tint,rough,spec,glow,powr in [
 ('Oak','Planks',(.89,.87,.86),.76,.18,.032,1.24),
 ('Timber','Planks',(.83,.85,.81),.67,.22,.037,.92),
 ('Earth','Moss',(.80,.92,.78),.85,.13,.032,.62),
 ('Masonry','Slab',(.74,.79,.85),.74,.16,.045,.76),
 ('Sill','Patina',(1.44,1.26,1.13),.48,.29,.064,1.3),
 ('Lacquer','Planks',(.89,.73,.6),.56,.27,.05,.4)]:
 material('M_'+name,True)
 a=albedo();r=relief(src)
 col=shader('return Base.rgb*Pigment.rgb*float3'+str(tint)+';',{'Base':a,'Pigment':rgb()})
 if name=='Oak':col=deck(col,.719)
 if name=='Sill':
    col=shader("""
float3 p=Point.xyz*.01;
float2 uv=float2(p.x*.93+p.y*1.11,p.z*.41);
float g=Texture2DSample(Cracks,CracksSampler,uv*1.77).r;
float3 dirt=Texture2DSample(Muck,MuckSampler,uv*float2(1.72,.81)).rgb;
float mark=Texture2DSample(Muck,MuckSampler,uv*float2(6.8,.32)).r;
float wet=.69*smoothstep(.041,.22,g+mark*.37)+.31*smoothstep(.1,.23,dirt.r);
float3 glaze=Base.rgb*float3(1.,1.02,1.067);
return lerp(glaze,dirt*1.39,.64*wet);
""",{'Base':col,'Point':worldpos(),'Cracks':image('Crack',-1350,True),'Muck':image('Rust',-1570,True)},3,-510,-312)
 lit(col,shader('return clamp((R.b-.5)*.53+'+str(rough)+',.24,.94);',{'R':r},1,-460,360),spec,glow)
 slope(r,powr);finish()
material('M_Ground',True)
col=shader("""
float d=saturate((distance(P.xyz,C.xyz)-2500.)/10200.);
float3 p=P.xyz*.01;
float2 uv=float2(.38*p.x-.22*p.y+.17*p.z,.24*p.x+.57*p.y-.53*p.z);
float v=Texture2DSample(Fill,FillSampler,uv*.46).b*.85+.108*sin(dot(p,float3(.46,.73,1.41)));
float fs=1.-smoothstep(.29,1.56,p.z+.63*(v-.58));
float3 col=Leaf.rgb*Tint.rgb*float3(.597,.527,.44);
col=lerp(col,float3(.021,.038,.028),d*.42)*(.72+.69*v);
float3 shore=lerp(float3(.021,.026,.016),float3(.064,.061,.029),smoothstep(.421,.73,v));
return lerp(col,shore,fs);
""",{'Leaf':albedo(),'Tint':rgb(),'P':worldpos(),'C':expr('CameraPositionWS',-1180,640),'Fill':image('Wake',-861,True)})
lit(col,.87,.105,.082);finish()
material('M_Paving',True)
a=albedo();b=relief('Slab')
mask=shader("""
float2 p=Point.xy*.01;
float g=Texture2DSample(Dirt,DirtSampler,p*float2(.097,.155)).r;
float3 w=Texture2DSample(Noise,NoiseSampler,p*.047+.22).rgb;
float2 warp=lerp(.5,w.rg,.45)-.5;
float3 v=Texture2DSample(Noise,NoiseSampler,p*.025+warp*.03).rgb;
float wear=Texture2DSample(Dirt,DirtSampler,p*.42+float2(.21,.055)).r;
float t=dot(w,float3(.152,.102,.276))+v.b*.49;
float pock=Texture2DSample(Noise,NoiseSampler,p*.197).b;
return smoothstep(.642,.729,t+g*.17-.018+pock*.063-wear*.69);
""",{'Point':worldpos(),'Dirt':image('Crack',-421,True),'Noise':image('Wake',-743,True)},1,-832,-531)
col=shader("""
float3 c=Base.rgb*Tint.rgb;
float d=dot(c,float3(.28,.55,.17));
d=.072+d*.51;
float2 slab=Point.xy*.01*float2(.293,.502)+float2(.14,.12);
float3 worn=Texture2DSample(Wear,WearSampler,slab).rgb;
float wear=dot(worn,float3(.333,.334,.333));
float3 base=lerp(c,d*float3(1.055,1.,.983),.8)*(.49-.24*Wet);
return base*(.78+saturate(wear*6.1)*.77);
""",{'Base':a,'Tint':rgb(),'Wet':mask,'Point':worldpos(),'Wear':image('Crack',-900,True)})
col=deck(col,.799)
lit(col,shader('return lerp(.51+R.b*.31,.182,Wet);',{'R':b,'Wet':mask},1,-457,330),.36,0)
prop(shader("""
float2 bump=(Map.rg-.5)*lerp(1.47,.18,Wet);
return normalize(float3(bump,1.));
""",{'Map':b,'Wet':mask},3,-421,550),'NORMAL')
prop(shader("""
float2 uv=float2(atan2(Eye.x,-Eye.y)*.15915494+.5,1.-asin(saturate(Eye.z))*.63662);
float3 sky=Texture2DSample(Dome,DomeSampler,uv).rgb;
float f=.04+.51*pow(1.-saturate(abs(Eye.z)),4.);
return (.005+sky*.079)*Wet*f+Base.rgb*.119;
""",{'Wet':mask,'Base':col,'Eye':expr('CameraVectorWS',-1170,944),'Dome':image('Sky',1177,True)},3,-390,950),'EMISSIVE_COLOR')
finish()

material('M_Ajisai',True)
a=albedo()
flower=shader("""
float blue=smoothstep(.006,.088,Bloom.b-max(Bloom.r,Bloom.g)*.92);
float3 floret=Bloom.rgb*float3(.61,.685,.626)+float3(.029,.062,.086)+Bloom.b*.049;
float3 leaf=Bloom.rgb*float3(.456,.57,.334)+float3(.002,.006,.003);
return lerp(leaf,floret,blue)*Hue.rgb;
""",{'Bloom':a,'Hue':rgb()})
lit(flower,.62,.189,.087);finish()

for typ in ('Stone','Crag','Reef'):
 material('M_'+typ,True)
 inputs={'Point':worldpos(),'Hue':rgb(),'Lichen':image('Moss',-530,True),'Rock':image('Rock',-778,True),'Slate':image('Slate',-1010,True)}
 if typ=='Reef':inputs['Shore']=albedo()
 source="""
float3 p=Point.xyz*.01;
float3 w=normalize(Parameters.TangentToWorld[2].xyz);
float3 n=pow(abs(w),float3(3.,3.,3.));
n=n/max(.001,dot(n,float3(1.,1.,1.)));
float3 a=p*FREQUENCY;
float3 block=Texture2DSample(Rock,RockSampler,a.yz).rgb*n.x+
             Texture2DSample(Rock,RockSampler,a.xz).rgb*n.y+
             Texture2DSample(Rock,RockSampler,a.xy).rgb*n.z;
float2 uv=float2(dot(p,float3(.65,-.21,.094)),dot(p,float3(.19,.42,.56)));
float3 flake=Texture2DSample(Slate,SlateSampler,uv*1.51).rgb;
float3 moss=Texture2DSample(Lichen,LichenSampler,uv*2.46).rgb;
float3 base=block*.78+flake*.48;
float wet=saturate((.183-p.z)*3.75+flake.r*1.22);
float slope=saturate((w.z-.3)*.88+w.y*.15);
float damp=saturate(slope*1.68+wet*.48);
float growth=smoothstep(.124,.254,moss.g*.88+flake.g*.27-.019+wet*.043);
float3 tint=base*float3(1.08,1.035,.992);
BASE
float3 outc=lerp(tint,moss*float3(.74,.68,.53),damp*growth*AMOUNT)*Hue.rgb;
return outc*(1.-.405*wet)*(1.0+.195*saturate(w.z));
""".replace('FREQUENCY','1.24' if typ=='Stone' else '.83').replace('BASE','tint=lerp(Shore.rgb*float3(1.23,1.18,1.04),tint,.29);' if typ=='Reef' else '').replace('AMOUNT','.43' if typ=='Reef' else '.94' if typ=='Crag' else '.79')
 col=shader(source,inputs)
 if typ=='Crag':col=pathstone(col)
 normalmap=relief('Andesite' if typ!='Crag' else 'Schist')
 rough=shader('return clamp(.42+N.b*.57-.27*saturate((24.-Point.z)*.039),.21,.92);',{'N':normalmap,'Point':inputs['Point']},1,-422,341)
 lit(col,rough,.239,.186 if typ=='Crag' else .026)
 slope(normalmap,.48 if typ=='Reef' else .83 if typ=='Stone' else .76)
 if typ!='Crag':below_water()
 finish()
# The sand field is projected in metres onto both the original shelf and its separate cobbles.
# It does not move with the camera. Add under-surface parallax and moving fine light at grazing angles.
for typ in ('Shale','StoneBed'):
 material('M_'+typ,True)
 inputs={'Point':worldpos(),'Hue':rgb(),'Sand':image('Sand',-978,True),'Slate':image('Slate',-424,True),
         'Wake':image('Wake',-1289,True),'Seconds':expr('Time',-1240,367)}
 tech="""
float3 p=Point.xyz*.01;
float2 uv=p.xy+float2(.25,-.57)*p.z;
float3 slate=Texture2DSample(Slate,SlateSampler,uv*1.78).rgb;
float3 wave=Texture2DSample(Wake,WakeSampler,p.xy*.143+float2(-.018,.006)*Seconds).rgb-.5;
float2 probe=p.xy+wave.rg*saturate(-p.z*4.)*.041;
float3 scan=Texture2DSampleBias(Sand,SandSampler,float2(probe.x/84.+.5,(probe.y-1.5)/10.5),-.61).rgb;
float lay=(1.-smoothstep(38.9,41.4,abs(p.x)))*smoothstep(1.51,2.33,p.y)*(1.-smoothstep(10.2,11.93,p.y));
float energy=.773+.248*saturate(slate.g*4.3)+.182*wave.b;
float3 depth=lerp(float3(.29,.56,.53),float3(1.008,1.,.984),saturate(1.45+.77*p.z));
"""
 if typ=='Shale':
    inputs.update({'Stone':albedo(),'Growth':image('Moss',-704,True)})
    tech+="""
float3 moss=Texture2DSample(Growth,GrowthSampler,uv*1.72).rgb;
float wet=smoothstep(-.24,.42,p.z);
float3 bank=(Stone.rgb*.19+slate*.74)*Hue.rgb*float3(.94,1.03,1.19);
float3 land=lerp(bank*.71,moss*float3(.48,.47,.27),wet*smoothstep(.069,.251,moss.g)*.89);
float sea=smoothstep(3.71,7.61,p.y);
float3 bottom=scan*energy*lerp(float3(.655,.744,.812),float3(.351,.573,.698),sea)*depth;
bottom+=sea*float3(.001,.008,.012);
return lerp(land,bottom,lay*(1.-smoothstep(-.061,.007,p.z)));
"""
 else:
    tech+="""
float3 rock=slate*float3(.73,.694,.661)+Hue.rgb*.077;
float3 bottom=(scan*.764+slate*.119)*energy*depth*lerp(float3(.657,.743,.866),float3(.419,.636,.686),smoothstep(3.21,6.66,p.y));
return lerp(rock,bottom,lay);
"""
 col=shader(tech,inputs)
 lit(col,.775,.092,.039);slope(relief('Schist'),.61);below_water();finish()
material('M_Bed',True)
col=shader("""
float3 p=Point.xyz*.01;
float2 uv=p.xy*1.9+p.z*float2(.23,.64);
float g=Texture2DSample(Rock,RockSampler,uv).g;
float f=Texture2DSample(Wake,WakeSampler,uv*.13+float2(.009,-.002)*Seconds).b;
float3 bright=lerp(float3(.21,.38,.32),float3(.82,.87,.82),saturate(1.+p.z));
return Hue.rgb*(.382+2.43*g+.21*f)*bright;
""",{'Rock':image('Rock',-424,True),'Wake':image('Wake',-710,True),'Seconds':expr('Time',-1300,616),'Point':worldpos(),'Hue':rgb()})
lit(col,.82,.13,.032);below_water();finish()


material('M_Letter')
prop(shader('return Type.rgb*float3(.61,.583,.54);',{'Type':rgb()}),'EMISSIVE_COLOR')
finish()

material('M_Eave',True)
a=albedo()
c=shader("""
float3 p=Point.xyz*.01;
float2 wand=float2(p.x+p.y*.86,-p.z);
float3 rust=Texture2DSample(Rust,RustSampler,wand*float2(.7,.42)).rgb;
float stain=Texture2DSample(Cracks,CracksSampler,wand*float2(.91,.25)).r;
float3 paint=Wall.rgb*float3(.235,.247,.293)*Hue.rgb;
return lerp(paint,rust*1.31,saturate(stain*3.3+rust.r*1.13));
""",{'Point':worldpos(),'Hue':rgb(),'Wall':a,'Rust':image('Rust',-474,True),'Cracks':image('Crack',-702,True)})
lit(c,.625,.33,.042);slope(relief('Patina'),.67);finish()
material('M_Track',True)
a=albedo();vc=rgb()
c=shader("""
float polish=smoothstep(.41,.605,Hue.r);
float3 base=Hue.rgb*(Rust.rgb*2.72+float3(.068,.055,.043));
float3 clean=float3(.112,.154,.193)*(.625+3.09*Rust.r);
return lerp(base,clean,polish);
""",{'Hue':vc,'Rust':a})
lit(c,shader('return lerp(.646,.243,smoothstep(.41,.605,Hue.r));',{'Hue':vc},1,-420,235),.39,.028)
f('METALLIC',.371,-318,682);slope(relief('Patina'),.59);finish()

material('M_Gravel',True)
a=albedo()
c=shader("""
float3 p=Point.xyz*.01;
float2 uv=float2(dot(p,float3(.41,.488,.23)),dot(p,float3(-.41,.22,.46)));
float3 grit=Texture2DSample(Slate,SlateSampler,uv*3.81).rgb;
float3 stain=Texture2DSample(Crack,CrackSampler,uv*1.93).rgb;
float3 ballast=Stone.rgb*float3(.358,.391,.577)+grit*.49;
return Hue.rgb*ballast*(.72+.7*saturate(stain.r*5.42));
""",{'Point':worldpos(),'Hue':rgb(),'Stone':a,'Slate':image('Slate',-403,True),'Crack':image('Crack',-752,True)})
c=deck(c,.875)
lit(c,.75,.155,.069);slope(relief('Slab'),.91);finish()

material('M_Straw',True)
c=shader('return Hue.rgb*float3(1.18,1.021,.85)*(.8+min(.73,Grain.r*2.03));',{'Hue':rgb(),'Grain':image('Wood',-404)})
lit(c,.81,.158,.046);slope(relief('Planks'),.62);finish()
material('M_Traces',True)
c=shader('return Hue.rgb*(.79+saturate(Dust.r*3.01)*.54);',{'Hue':rgb(),'Dust':image('Crack',-403)})
lit(c,.756,.181,.045);slope(relief('Moss'),.72);finish()

# Mirror-only captures keep the original contact colour and lighting.
material('M_Reflection')
d=shader("""
float3 n=normalize(Parameters.TangentToWorld[2]);
float key=saturate(dot(n,float3(-.723,-.0935,.685)));
float env=.108+.29*sat0;
float3 sun=key*Lux.y*float3(1.429,1.236,.888);
return Hue.rgb*(env*float3(1.,1.024,.946)+sun);
""".replace('sat0','saturate(Lux.x)'),{'Hue':rgb(),'Lux':uvlight()})
prop(d,'EMISSIVE_COLOR');finish()
material('M_ReflectionLeaf',blend_mode=u.BlendMode.BLEND_MASKED,opacity_mask_clip_value=.267)
t=albedo()
v=shader("""
float3 col=Leaf.rgb*Hue.rgb;
float fig=.155+.682*sqrt(saturate(Lux.x))+.787*Lux.y;
return col*float3(1.76,1.72,1.035)*fig;
""",{'Hue':rgb(),'Leaf':t,'Lux':uvlight()})
prop(v,'EMISSIVE_COLOR');prop(t,'OPACITY_MASK','A')
finish()

material('M_Cedar')
col=shader("""
float3 p=Point.xyz*.01;
float d=saturate((distance(Point.xyz,Cam.xyz)-3150.)*.000062);
float s=Texture2DSample(Needles,NeedlesSampler,float2(p.x+p.y,p.z)*.84).g;
float3 shade=Hue.rgb*(.41+1.462*s)*float3(.525,.631,.787);
return lerp(shade,float3(.111,.155,.194),d*.413);
""",{'Point':worldpos(),'Cam':expr('CameraPositionWS',-1250,714),'Hue':rgb(),'Needles':image('Moss',-501,True)})
prop(col,'EMISSIVE_COLOR')
finish()
