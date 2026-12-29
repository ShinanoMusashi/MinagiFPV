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
 if k=='M_Reed':k='M_Blade'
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
float east=(1.-smoothstep(2.12,5.14,abs(p.x-11.34)))*smoothstep(3.15,5.9,-p.y)*(1.-smoothstep(7.,14.,-p.y))*low;
float3 pigment=Base.rgb*hue*FACTOR*drift*(1.+through*1.235);
float3 soft=Base.rgb*float3(.116,.153,.101)+float3(.002,.004,.001);
return pigment+soft*east*(.62+v)*(1.-Sun*.81);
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
return smoothstep(3.,23.,Camera.z)*float3(float2(drift*.51,wave*.86)*useWarp,depth*(1.-ratio));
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

def rotor_bend(breeze=None):
 inputs={'Root':expr('TextureCoordinate',-1270,1820,coordinate_index=2),
         'Lever':expr('TextureCoordinate',-1270,1990,coordinate_index=3),
         'Bent':expr('TextureObjectParameter',-1270,2170,parameter_name='StemField',texture=white)}
 if breeze is not None:inputs['Wind']=breeze
 code="""
// All vertices of each blade fetch the same direction. The base has zero
// lever. On a bend the tip also drops; it does not stretch horizontally.
float3 f=Texture2DSampleLevel(Bent,BentSampler,Root.xy,0).rgb;
float2 bend=(f.xy*255.-128.)/127.;
float s=dot(bend,bend);
bend*=rsqrt(max(1.,s/.8464));
float fold=1.-sqrt(max(.06,1.-dot(bend,bend)));
fold+=f.z*.34*(1.-fold);
float3 deflection=float3(bend,-fold)*Lever.x;
"""
 code+='return deflection'+(' + Wind*(1.-.50*f.z)' if breeze is not None else '')+';'
 return shader(code,inputs,3,-43,1670)

for name,coef,glow,cut in [('Spray',(2.24,2.33,1.53),.112,.298),('Sward',(2.48,2.84,1.915),.124,.26),('Vine',(1.14,1.09,.95),.069,.34)]:
 material('M_'+name,True,blend_mode=u.BlendMode.BLEND_MASKED,opacity_mask_clip_value=cut)
 a=albedo();color=shader('return Leaf.rgb*Pigment.rgb*float3'+str(coef)+';',{'Leaf':a,'Pigment':rgb()})
 prop(a,'OPACITY_MASK','A');lit(color,.763,.089,glow)
 if name!='Vine':
    weight=expr('Multiply',-939,1294,const_b=1.);wire(rgb(),weight,'A','A')
    wind0=shader("""
float3 p=Point.xyz*.01;
float pulse=sin(Seconds*1.64-p.x*.94+.42*p.y+.64*p.z);
float detail=sin(Seconds*3.03+.5*p.x-2.4*p.y+.7*p.z);
float breeze=sin(Seconds*.61+p.x*.19-.3*p.y);
float amp=LEVEL*Weight*(.61+.38*breeze);
return amp*float3(pulse+.293*detail,.42*detail-.16*pulse,-.111*abs(detail));
""".replace('LEVEL','1.19' if name=='Sward' else '2.33'),{'Point':worldpos(),'Seconds':expr('Time',-1210,1480),'Weight':weight},3,-360,1166)
    prop(rotor_bend(wind0) if name=='Sward' else wind0,'WORLD_POSITION_OFFSET')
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
material('M_Reed',True)
reed=shader("""
float x=Strip.x, t=Strip.y;
float across=abs(x-.5)*2.;
float fine=1.-smoothstep(.022,.105,across);
float dry=smoothstep(.66,1.,t);
float grain=.037*sin(x*58.+.7*sin(12.*t))+.043*sin(x*94.+t*2.);
float vein=.145*fine-.236*across*across+grain;
return Leaf.rgb*(.86+.25*sqrt(saturate(t))+vein)*lerp(float3(.89,.98,1.),float3(1.19,1.046,.79),dry);
""",{'Leaf':rgb(),'Strip':expr('TextureCoordinate',-978,-412)},3,-690,-419)
lit(reed,.708,.118,.107);upward()
prop(rotor_bend(),'WORLD_POSITION_OFFSET');finish()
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
 ('Lacquer','Vermilion',(.961,.843,.69),.564,.3,.063,.49)]:
 material('M_'+name,True)
 a=albedo();r=relief(src)
 col=shader('return Base.rgb*Pigment.rgb*float3'+str(tint)+';',{'Base':a,'Pigment':rgb()})
 if name=='Oak':col=deck(col,.719)
 if name=='Lacquer':
    col=shader("""
float3 p=Point.xyz*.01;
float2 offset=float2(abs(p.x)-1.831,p.y-22.);
float2 st=float2((p.x+.71*offset.y)*1.64,p.z*1.133);
float t=Texture2DSample(Moss,MossSampler,st).g;
float l=Texture2DSample(Moss,MossSampler,st*3.18).g;
float damp=1.-smoothstep(.014,.156+.061*offset.y+.17*t,p.z);
float high=.038+.147*t+.163*l+.219*(offset.y+.22)+.036*sin(p.x*31.);
float zone=1.-smoothstep(high,high+.094,p.z);
float spot=zone*smoothstep(.107,.51,t*.81+l*.49);
float3 lichens=float3(.043,.056,.014)*(.38+2.71*l);
float3 colour=lerp(Base.rgb,lichens,.32*spot);
float sill=.037+.016*sin(15.*offset.x-8.*offset.y)+.024*l;
float stain=1.-smoothstep(sill,sill+.032,p.z);
float lifted=1.-smoothstep(.04,.38,p.z);
// The scan also has a broad saturated green fringe in its base colour.
// Let the surviving lichen in the separate shell define the silhouette.
float split=.47+.46*sin(16.8*p.x+10.4*offset.y+2.2*l);
float core=lifted*smoothstep(.681,1.29,(colour.g+.002)/(colour.r+.007));
colour=lerp(colour,colour.g*float3(.63,.382,.203)+float3(.038,.007,.002),core*lerp(.72,1.,split));
return colour*(1.-damp*.393)*(1.-.316*stain);
""",{'Point':worldpos(),'Moss':image('Moss',-811,True),'Base':col},3,-569,-503)
 if name=='Masonry':
    # The hut plinth is a different concrete mix from outdoor retaining stones.
    # Reuse the original plaster and patina charts, with rain darkening at floor level.
    plinth=shader("""
float3 p=Point.xyz*.01;
float3 halfspan=abs(p-float3(0.,-5.50,2.017));
float inside=step(halfspan.x,3.158)*step(halfspan.y,1.61)*step(halfspan.z,.399);
float2 st=float2(p.x+p.y,-p.z);
float3 render=Texture2DSample(Plaster,PlasterSampler,st*.526+float2(.319,.147)).rgb;
float dust=Texture2DSample(Fines,FinesSampler,st*.71).r;
float leak=Texture2DSample(Fines,FinesSampler,st*float2(1.561,.239)).r;
float damp=1.-smoothstep(1.625,1.706+leak*1.84,p.z);
float shade=(1.-.51*damp)*clamp(.776+3.91*dust+4.12*(leak-.062),.55,1.346);
float3 facing=render*float3(1.068,.96,.846)*Tint.rgb*shade;
float3 aggregate=lerp(facing,clamp(Old.rgb,.024,.215),.087);
return lerp(Old.rgb,aggregate,inside);
""",{'Point':worldpos(),'Plaster':image('Wall',-860,True),'Fines':image('Crack',-1460,True),'Tint':rgb(),'Old':col},3,-612,-612)
    col=plinth
 if name=='Sill':
    col=shader("""
float3 p=Point.xyz*.01;
float2 uv=float2(p.x*.93+p.y*1.11,p.z*.41);
float g=Texture2DSample(Cracks,CracksSampler,uv*1.77).r;
float3 dirt=Texture2DSample(Muck,MuckSampler,uv*float2(1.72,.81)).rgb;
float mark=Texture2DSample(Muck,MuckSampler,uv*float2(6.8,.32)).r;
float wet=.69*smoothstep(.041,.22,g+mark*.37)+.31*smoothstep(.1,.23,dirt.r);
float3 glaze=Base.rgb*float3(1.,1.02,1.067);
float3 washed=lerp(glaze,dirt*1.39,.64*wet);
float3 doorBox=abs(p-float3(1.09,-4.188,2.155));
float plate=step(doorBox.x,.506)*step(doorBox.y,.031)*step(doorBox.z,.472);
float2 door=float2(p.x-.586,2.625-p.z);
float seam=1.-smoothstep(.004,.076,min(min(door.x,1.008-door.x),min(door.y,.94-door.y)));
float run=Texture2DSample(Cracks,CracksSampler,door*float2(4.61,.313)+.037).r;
float bleeding=1.-smoothstep(.011,.124,length((door-float2(.803,.83))*float2(.79,1.)));
float bottom=1.-smoothstep(1.682,1.798,p.z);
float scar=bleeding*(.54+6.8*mark)+seam*.61+bottom*.424;
float chipped=smoothstep(.45,.99,scar+(g-.063)*6.45+6.47*(run-.061));
float rain=.098+smoothstep(.053,.112,run)*.293+seam*.167;
float3 milk=washed*float3(.974,1.012,1.147)*(1.11-rain);
float3 rust=lerp(milk,dirt*float3(1.73,1.18,.74),chipped);
return lerp(washed,rust,plate);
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
float3 p=Point.xyz*.01;
float age=.5+.29*sin(dot(p,float3(4.07,1.39,3.12)))+.21*sin(dot(p,float3(1.79,5.34,-3.09)));
float3 floret=Bloom.rgb*float3(.618,.651,.553)+float3(.034,.051,.065)+Bloom.b*.052;
floret=lerp(floret,dot(floret,float3(.243,.623,.134))*float3(1.28,1.13,.998),age*.318);
float3 leaf=Bloom.rgb*float3(.456,.57,.334)+float3(.002,.006,.003);
float mesh=saturate((Calyx.r-.048)*1.42);
float key=.117+1.225*mesh*sqrt(mesh);
float3 shade=lerp(float3(.692,.814,.867),float3(1.017,1.089,.962),mesh);
return lerp(leaf*1.24,floret,blue)*Hue.rgb*shade*key;
""",{'Bloom':a,'Hue':rgb(),'Calyx':relief('Calyx',-650),'Point':worldpos()})
petals=relief('Ajisai')
lit(flower,shader("return .34+.392*R.b;",{'R':petals},1,-447,361),.27,.078)
slope(petals,.828);finish()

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
 normalmap=relief({'Reef':'Reef','Stone':'Andesite','Crag':'Schist'}[typ])
 rough=shader('return clamp(.402+N.b*.583-.325*saturate((24.-Point.z)*.039),.21,.92);',{'N':normalmap,'Point':inputs['Point']},1,-422,341)
 lit(col,rough,.239,.186 if typ=='Crag' else .026)
 slope(normalmap,.544 if typ=='Reef' else .83 if typ=='Stone' else .76)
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
float energy=1.01+.312*saturate(slate.g*4.3)+.20*wave.b;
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
float3 bottom=scan*energy*lerp(float3(.763,.803,.905),float3(.368,.606,.761),sea)*depth;
bottom+=sea*float3(.001,.008,.012);
return lerp(land,bottom,lay*(1.-smoothstep(-.061,.007,p.z)));
"""
 else:
    tech+="""
float3 rock=slate*float3(.73,.694,.661)+Hue.rgb*.077;
float3 bottom=(scan*.764+slate*.119)*energy*depth*lerp(float3(.743,.764,.952),float3(.419,.636,.686),smoothstep(3.21,6.66,p.y));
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
rail=shader("""
float3 p=Point.xyz*.01;
float2 band=float2(p.x*.255,(p.y+1.73*p.z)*2.146);
float film=Texture2DSample(Oxide,OxideSampler,band).r;
float tone=.5+.25*sin(p.x*1.28+p.y*12.3)+.25*cos(p.x*3.6-p.y*6.28);
float patch=smoothstep(.25,.826,tone*.73+film*1.02);
return smoothstep(.41,.605,Hue.r)*(.963-patch*.471);
""",{'Hue':vc,'Point':worldpos(),'Oxide':image('Rust',-540,True)},1,-830,165)
c=shader("""
float3 base=Hue.rgb*(Rust.rgb*2.72+float3(.068,.055,.043));
float3 clean=float3(.132,.146,.153)*(.622+2.86*Rust.r);
return lerp(base,clean,Polish);
""",{'Hue':vc,'Rust':a,'Polish':rail})
lit(c,shader('return lerp(.651,.284,Polish);',{'Polish':rail},1,-420,235),.365,.028)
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
# Leaf coordinates from the original woodland bushes, kept independent of the camera.
material('M_Fern',True)
leaf_uv=expr('TextureCoordinate',-1160,-930,coordinate_index=0)
leaf_lux=uvlight()
parts={'LeafUV':leaf_uv,'Light':leaf_lux,'Pigment':rgb(),'Position':worldpos(),'Shade':image('Wake',-870,True)}
plant=shader("""
float3 p=Position.xyz*.01;
float f=Texture2DSample(Shade,ShadeSampler,p.xy*.15+float2(p.z*.13,-p.z*.096)).b;
float s=saturate(Light.r), sun=saturate(Light.g);
float y=LeafUV.y;
float x=LeafUV.x-.5;
float vein=abs(x);
float width=.081*max(.19,1.-y);
float centre=1.-smoothstep(.002,width+.002,vein);
float arc=frac(6.67*y-2.06*vein+sin(y*12.33)*.091);
float rib=(1.-smoothstep(.016,.083,abs(arc-.5)))*(1.-smoothstep(.26,.49,vein));
float edge=1.-smoothstep(.010,.12,abs(.50-vein));
float through=smoothstep(.251,.673,Texture2DSample(Shade,ShadeSampler,p.xy*.29+float2(.064,-.17)*p.z).b);
float dew=(.46+.93*smoothstep(.25,.71,f)+.24*sun)*(.83+.57*through);
float3 old=Pigment.rgb*float3(.97,.991,.642);
float3 young=Pigment.rgb*float3(1.241,1.117,.692);
float3 body=lerp(old,young,clamp(y*.72+f*.47-.17,.0,1.));
float3 tint=lerp(float3(.86,.89,.68),float3(1.12,1.05,.8),f);
return body*tint*dew*(.241+.847*sqrt(s)+.37*sun)*(.81+.21*y+.29*centre+.099*rib+.052*edge);
""",parts,3,-414,-231)
prop(plant,'BASE_COLOR')
f('SPECULAR',.38)
f('ROUGHNESS',.432,y=310)
upward()
shine=shader("""
float3 n=normalize(Parameters.TangentToWorld[2]);
float3 p=Point.xyz*.01;
float s=saturate(Light.r);
float v=saturate(Light.g);
float a=abs(dot(n,Eye.xyz));
float sky=saturate(reflect(-Eye.xyz,n).z);
float scatter=pow(sky,12.)*.097+pow(1.-a,4.)*.011;
float fold=sin(p.x*7.4+p.y*6.9+p.z*11.26);
float sheen=scatter*(.075+1.23*s+.69*v)*(.81+fold*.22);
float facing=saturate(dot(n,float3(.42,-.23,.876)));
float3 back=Base.rgb*(.081+facing*.219+v*.21)*float3(1.06,1.03,.77);
float shoulder=(1.-smoothstep(2.09,5.13,abs(p.x-11.38)))*smoothstep(4.41,6.03,-p.y)*(1.-smoothstep(7.2,13.3,-p.y));
float opensky=shoulder*(1.-smoothstep(4.56,8.15,p.z))*(1.-v)*(.35+.49*facing+.18*fold);
return back+float3(.804,.887,.868)*sheen+opensky*(.41*Base.rgb+float3(.0032,.0058,.0019));
""",{'Point':worldpos(),'Light':leaf_lux,'Base':plant,'Eye':expr('CameraVectorWS',-1304,412)},3,-364,490)
prop(shine,'EMISSIVE_COLOR')
finish()
# The hall's rain-stained walls and roof have different texel charts. UVs are in
# building space. The drone can move independently, including behind the eaves.
material('M_Hall',True)
sides=expr('TextureObjectParameter',-1170,-180,parameter_name='Albedo',texture=white)
ch=shader("""
float3 p=Point.xyz*float3(.01,-.01,.01)-float3(-8.11,29.,10.25);
float3 n=normalize(Parameters.TangentToWorld[2].xyz);
float lateral=step(abs(p.y)*1.067,abs(p.x));
float east=step(0.,p.x), rear=step(0.,p.y);
float xo=lerp(p.x*(1.-2.*rear),p.y*(2.*east-1.),lateral);
float2 tile=float2(lateral,lerp(rear,1.-east,lateral));
float2 uv=(tile+.5+clamp(float2(xo,-p.z)/8.64,-.492,.492))*.5;
float2 plan=.5+clamp(float2(p.x,-p.y)/8.64,-.493,.493);
float3 facade=Texture2DSample(Walls,WallsSampler,uv).rgb;
float3 roof=Texture2DSample(Top,TopSampler,plan).rgb;
float topface=max(Tint.g,smoothstep(.287,.56,p.z)*smoothstep(.44,.72,n.z));
float3 scan=lerp(facade,roof,topface);
float3 wet=Base.rgb*float3(.36,.35,.27);
float underside=Tint.r*(1.-smoothstep(-.72,-.27,n.z))*smoothstep(-.03,.41,p.z);
float3 light=lerp(scan,wet,clamp(underside*.41+Tint.r*.035,0.,.52));
return light*float3(1.032,1.,.976)*lerp(1.,.849,topface);
""",{'Walls':sides,'Top':image('ScanGable',-593,True),'Base':image('TP11',-944),'Point':worldpos(),'Tint':rgb()})
direct=expr('Multiply',-190,-44,const_b=.256);wire(ch,direct,'A')
prop(direct,'BASE_COLOR')
bounce=expr('Multiply',-264,382,const_b=.968);wire(ch,bounce,'A');prop(bounce,'EMISSIVE_COLOR')
f('SPECULAR',.146,y=247);f('ROUGHNESS',.82,y=140)
slope(relief('Planks'),.264);finish()
# Shared node constructors above also serve the two photographic ground sections.
paving_source=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))/'Tools'/'paving_materials.py'
exec(compile(paving_source.read_text(),paving_source.name,'exec'),globals())
