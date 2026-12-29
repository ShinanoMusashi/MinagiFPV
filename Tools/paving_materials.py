"""The three measured pavement sections, detached leaves and the old benches.
Loaded from surfaces.py. All measurements below are in metres after converting
the engine's coordinates. The detailed normal remains independent of the sun.
"""
def pore_map(name,y):
    return expr('TextureObject',-1280,y,texture=u.load_asset('/Game/Textures/T_Relief'+name),
                sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS)

def substrate(k,room):
    material('M_'+k,True)
    a=albedo(-681)
    pigment=expr('Multiply',-924,-398,const_b=1.)
    wire(a,pigment,'A','A')
    point=worldpos()
    tint=rgb()
    # A second, rotated octave avoids a grid of identical pits below the pilot.
    detail=shader("""
float3 p=Point.xyz*.01;
float2 uv=(p.xy+float2(.36,.18)*p.z)*FREQ;
float3 first=Texture2DSample(Pore,PoreSampler,uv).rgb;
float2 secondUV=float2(-uv.y,uv.x)*2.71+float2(.103,.701);
float3 second=Texture2DSample(Pore,PoreSampler,secondUV).rgb;
float2 fine=(first.rg-.5)+float2(second.g-.5,.5-second.r)*.34;
return float3(fine,first.b*.77+second.b*.23);
""".replace('FREQ','1.03' if room else '.531'),{'Point':point,'Pore':pore_map('Indoor' if room else 'Apron',705)},3,-858,710)
    offset={'Apron':(1.,.5,0.),'Court':(1.,.25,.5),'Screed':(.5,.25,.75)}[k]
    water=shader("""
float2 uv=Coord*float2(%s,%s)+float2(0.,%s);
return Texture2DSample(Rain,RainSampler,uv).rgb;
"""%offset,{'Coord':expr('TextureCoordinate',-1270,962,coordinate_index=0),'Rain':pore_map('Rain',1297)},3,-847,1022)
    p={'Plan':a,'Density':pigment,'Layer':tint,'Point':point,'Bite':detail,'Rain':water}
    if room:
        col=shader("""
float d=Density*Density;
float shade=smoothstep(.006,.146,dot(Plan.rgb,float3(.28,.58,.14)));
float3 chalk=d*float3(1.11,.919,.668);
float3 concrete=.375*Plan.rgb+(.032+.232*shade)*chalk;
float exposure=clamp(1.+(.134-d)*2.08,.804,1.28);
float foot=1.-.447*Rain.b-.171*Rain.r;
return concrete*clamp(1.+(Bite.b-.94)*.617-.236*Layer.r,.59,1.17)*foot*exposure;
""",p,3,-420,-634)
        bounced=shader("""
float patina=clamp(1.+.581*(Bite.b-.94)-.217*Layer.r,.636,1.11);
float exposure=clamp(1.+(.131-Density*Density)*2.69,.761,1.26);
float foot=1.-.473*Rain.b-.162*Rain.r;
return (Plan.rgb*float3(.841,.785,.732)*exposure+.00135)*patina*foot;
""",p,3,-390,-138)
        damp=shader("""
float apron=smoothstep(-468.,-394.,Point.y)*(1.-smoothstep(56.,139.,abs(Point.x+25.)));
return clamp(.723+(Bite.b-.87)*.74+.147*Layer.r-.109*apron-.128*Rain.r,.46,.94);
""",p,1,-421,238)
    else:
        col=shader("""
float d=Density*Density;
float3 mineral=lerp(float3(.967,.991,.973),float3(.471,.482,.359),Layer.r*.94);
float3 concrete=Plan.rgb*float3(.718,.704,.678)+d*min(1.,.18+14.*Plan.g)*.54;
float shade=clamp(1.+(Bite.b-.52)*.81+Layer.g*.16-Layer.b*.21,.54,1.26);
float3 matrixColour=concrete*mineral*shade*(1.-.178*Rain.r-.355*Rain.b);
float3 rim=float3(.073,.062,.049)*(.18+1.43*Bite.b)*(.24+min(.81,9.*Plan.g));
return lerp(matrixColour,rim,CORNER);
""".replace('CORNER','Rain.g*.56' if k=='Court' else '0.'),p,3,-420,-634)
        # Very thin, broken films of water. Crevices retain water first.
        wet=shader("""
float pool=smoothstep(.24,.97,Rain.g+.19*(Bite.b-.52));
return saturate(.813*pool+.142*Layer.b+.146*Rain.r);
""" if k=='Apron' else 'return .36*Rain.r;',p,1,-729,-937)
        bounced=shader("""
float3 damp=float3(1.036,.988,.904)*(1.-.239*Layer.r-.159*Wet-.119*Rain.r-.341*Rain.b);
float3 shade=Plan.rgb*.518*damp*clamp(1.+(Bite.b-.52)*.61+.15*Layer.g,.67,1.17);
float3 wave=normalize(float3(Bite.rg*lerp(.73,.15,Wet),1.));
float3 view=reflect(-Eye.xyz,wave);
float2 uv=float2(atan2(view.x,-view.y)*.15915494+.5,1.-asin(saturate(view.z))*.63662);
float3 sky=Texture2DSample(Dome,DomeSampler,uv).rgb;
// Broken sky through the canopy. Lift at grazing angles independently of
// direct sunlight, otherwise the wet patch disappears into the tree shadow.
float fresnel=.068+.598*pow(1.-saturate(dot(Eye.xyz,wave)),2.81);
float diffuseLimit=clamp(14.*Plan.g,.53,.87);
float3 through=min(sky,.39)*float3(.216,.249,.285)+float3(.067,.089,.108);
float3 glint=Wet*fresnel*through*diffuseLimit*smoothstep(.51,.96,Wet);
return shade+glint;
""",dict(p,Wet=wet,Eye=expr('CameraVectorWS',-1211,-945),Dome=image('Sky',1115,True)),3,-390,-138)
        damp=shader("""
return clamp(.676+.932*(Bite.b-.526)-.304*Wet+.051*Layer.r-.045*Rain.r,.284,.858);
""",dict(p,Wet=wet),1,-421,238)
    prop(col,'BASE_COLOR')
    prop(bounced,'EMISSIVE_COLOR')
    prop(damp,'ROUGHNESS')
    f('SPECULAR',.209 if room else .308,y=411)
    prop(shader("""
float2 v=D.rg*POWER*lerp(.465,1.,smoothstep(.22,.66,R));
return normalize(float3(v,1.));
""".replace('POWER','2.69' if room else '1.37'),{'D':detail,'R':damp},3,-323,659),'NORMAL')
    finish()

substrate('Screed',True)
substrate('Apron',False)
substrate('Court',False)

# The exposed bedding under each missing corner remains recessed by 8 mm.
# Give its broken edge water-darkened fines and recover the individual chips.
material('M_Fines',True)
grit=shader("""
float2 uv=Point.xy*.01;
float3 g=Texture2DSample(Chert,ChertSampler,uv*2.413).rgb;
float3 earth=Texture2DSample(Fill,FillSampler,uv*.79+float2(.29,.23)).rgb;
float pick=smoothstep(.07,.326,g.g+earth.r*.42);
float3 sediment=lerp(float3(.112,.093,.076),float3(.186,.159,.137),pick);
float3 stones=Tint.rgb*float3(.621,.579,.526)+float3(.025,.023,.02);
float cover=step(.785,Tint.r);
float light=.572+.47*sqrt(saturate(Lux.x))+.142*Lux.y;
return lerp(stones,sediment,cover)*light*(.627+pick*.443+g.b*.87);
""",{'Point':worldpos(),'Tint':rgb(),'Lux':uvlight(),'Chert':image('Slate',-455,True),'Fill':image('Crack',-633,True)})
prop(grit,'BASE_COLOR')
prop(shader("return Pigment*.234+float3(.0131,.0109,.0089);",{'Pigment':grit},3,-209,372),'EMISSIVE_COLOR')
prop(shader("return .683-.162*q.b;",{'q':relief('Slab',1008)},1,-367,608),'ROUGHNESS')
f('SPECULAR',.19)
slope(relief('Slab',655),1.21)
finish()

# The original curled geometry has an autumn tint attribute per leaf. Use the
# atlas for transmitted veins and contours, not its living summer-green hue.
material('M_Drift',True,blend_mode=u.BlendMode.BLEND_MASKED,opacity_mask_clip_value=.27)
a=albedo()
leaf_mode=expr('Multiply',-800,670,const_b=1.)
wire(rgb(),leaf_mode,'A','A')
cutout=expr('Multiply',-855,829,const_b=1.)
wire(a,cutout,'A','A')
prop(shader("return lerp(1.,Mask,Atlas);",{'Mask':cutout,'Atlas':leaf_mode},1,-461,817),'OPACITY_MASK')
leaf=shader("""
float vein=dot(Base.rgb,float3(.341,.572,.087));
float k=clamp(.33+vein*2.84,.374,1.61);
float3 colour=Tint.rgb*float3(.532,.572,.472);
colour=lerp(colour,float3(.24,.209,.094),.139);
float dist=abs(ST.y-.5);
float rib=(1.-smoothstep(.007,.037,dist))*.418;
float curl=.07*cos(21.*ST.x-6.*ST.y);
float side=frac(ST.x*6.14-dist*1.14);
float veins=(1.-smoothstep(.009,.056,abs(side-.5)))*.136;
float veinsK=clamp(.819+rib+veins+curl-.27*dist+.39*vein,.53,1.34);
float lit=.326+.33*sqrt(saturate(Sky.x))+.112*Sky.y;
return lerp(Tint.rgb*veinsK,colour*k,Atlas)*lit;
""",{'Tint':rgb(),'Base':a,'Sky':uvlight(),'Atlas':leaf_mode,'ST':expr('TextureCoordinate',-1120,976,coordinate_index=0)})
prop(leaf,'BASE_COLOR')
aside=expr('Multiply',-200,403,const_b=.167)
wire(leaf,aside,'A')
prop(aside,'EMISSIVE_COLOR')
f('ROUGHNESS',.794)
f('SPECULAR',.155,y=310)
finish()

# The weathering is aligned along the three long bench rails, retaining the
# original sculpture and UVs for local knots, screw heads, patches and ends.
material('M_Trestle',True)
point=worldpos()
seat=shader("""
float3 p=Point.xyz*.01;
float3 n=abs(normalize(Parameters.TangentToWorld[2].xyz));
// The scan has longitudinal fibres along image V. V follows X on both long
// rails, Z on the legs. Blend the samples, never stretched positions at corners.
float row=step(2.135,p.z)+step(2.281,p.z)+step(2.41,p.z);
float2 run=float2((p.y-p.z)*.614+row*.337,p.x*.306+row*.289);
float2 leg=float2((p.x+p.y)*.548,p.z*.46);
return p.z<2.016?leg:run;
""",{'Point':point},2,-961,498)
endface=shader("""
float3 p=Point.xyz*.01;
float3 n=abs(normalize(Parameters.TangentToWorld[2].xyz));
float nearEnd=smoothstep(.42,.87,n.x)*smoothstep(2.012,2.074,p.z);
float2 endUV=float2(p.y*1.96+p.x*.371,p.z*2.38+p.x*.193);
return float3(endUV,nearEnd);
""",{'Point':point},3,-991,1214)
grain=shader("""
float3 side=Texture2DSample(Grain,GrainSampler,ST).rgb;
float3 end=Texture2DSample(Grain,GrainSampler,Face.xy).rgb;
return lerp(side,end,Face.z);
""",{'ST':seat,'Face':endface,'Grain':pore_map('Planks',829)},3,-626,676)
board=shader("""
float3 p=Point.xyz*.01;
float3 grain=Texture2DSample(Wood,WoodSampler,ST).rgb;
float2 fibreUV=ST*float2(3.06,1.53)+float2(.27,.043);
float3 pore=Texture2DSample(Wood,WoodSampler,fibreUV).rgb;
float t=dot(grain,float3(.21,.65,.14));
float weather=smoothstep(.041,.308,t);
float dirt=1.-smoothstep(1.63,1.796,p.z);
float3 brown=Base.rgb*float3(1.181,1.273,1.227);
float fade=1.-smoothstep(9.,64.,distance(Point.xyz,Cam.xyz));
float3 aged=lerp(brown,grain*float3(1.196,1.228,1.216),.173+.169*fade);
float fibres=clamp(.749+dot(pore,float3(.756,1.208,.427)),.67,1.359);
aged*=lerp(1.,fibres,.31+.57*fade);
// On the two exposed ends the long-axis lookup collapses. Use an
// independent crosscut photograph sample warped into irregular end grain.
float3 coarse=Texture2DSample(Wood,WoodSampler,Face.xy).rgb;
float3 micro=Texture2DSample(Wood,WoodSampler,float2(Face.y*2.57,-Face.x*2.65)).rgb;
float2 delta=p.yz-float2(p.y<-6.508?-6.731:-6.365,2.013);
float radius=length(delta*float2(.94,1.07))+.0009*coarse.r+.0011*micro.g;
float freq=radius*192.+coarse.r*.46+.47*sin(96.*radius)+.13*sin(475.*radius);
float rings=(sin(freq*6.2831853)*.068+.039*cos(freq*12.56637))*(1.-smoothstep(.27,.53,fwidth(freq)));
float pits=clamp(.692+coarse.g*1.284+micro.g*1.61,.63,1.413);
float3 cap=lerp(brown*float3(.915,.851,.817),float3(.177,.118,.075),.289)*(pits+rings);
aged=lerp(aged,cap,Face.z*.98);
float light=lerp(.424,1.121,sqrt(saturate(Sky.x)))+.205*Sky.y;
return aged*light*lerp(.863+.342*weather,1.,Face.z)*lerp(1.,.52,dirt);
""",{'Face':endface,'Base':albedo(),'Wood':image('Wood',-633,True),'Point':point,'ST':seat,'Sky':uvlight(),'Cam':expr('CameraPositionWS',-1396,1442)},3,-437,-110)
prop(board,'BASE_COLOR')
tail=expr('Multiply',-243,298,const_b=.136)
wire(board,tail,'A')
prop(tail,'EMISSIVE_COLOR')
f('SPECULAR',.258,y=141)
prop(shader('return clamp(.563+(G.b-.57)*.64,.432,.802);',{'G':grain},1,-438,402),'ROUGHNESS')
slope(grain,1.45)
finish()
