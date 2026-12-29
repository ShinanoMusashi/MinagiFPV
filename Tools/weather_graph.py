"""Shared expressions for the 02.6 time, precipitation, shelter and lamp passes."""
from pathlib import Path
clim_dir=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))/'Tools'/'Climate'
def hx(n):
    return (clim_dir/(n+'.ush')).read_text()
def wx_vec(name,default=(0,0,0),row=0):
    return expr('VectorParameter',-2450,-1020+row*221,parameter_name=name,default_value=u.LinearColor(*default,1))
def wx_img(key,row=0):
    t=u.load_asset('/Game/Textures/T_'+key)
    assert t,key
    return expr('TextureObject',-2060,-916+row*218,texture=t)
def wx_params():
    return dict(Season=wx_vec('Season',(0,0,1),0),Hour=wx_vec('Hour',(0,0,1),1))
def wx_orbit():
    return dict(**wx_params(),Solar=wx_vec('Solar',(-.72,-.094,.685),2),Lunar=wx_vec('Lunar',(-.3,.89,.335),3))
def wx_sky(dome):
    return shader(hx('Sky'),dict(**wx_orbit(),Dome=dome,Eye=expr('CameraVectorWS',-920,270),
        Gaia=wx_img('Gaia',0),Luna=wx_img('Luna',1),Squall=wx_img('Squall',2)))
wx_direct=prop
wx_material=material
wx_domain=None
def material(name,*args,**kw):
    global wx_domain
    wx_domain={}
    return wx_material(name,*args,**kw)
wx_decks={'Court','Apron','Paving'}
wx_needles={'Grove','Vine','Sward','Spray','Blade','Fern','Ajisai','Reed','Traces','Far','Cedar','ReflectionLeaf','Twig'}
wx_proxies={'Reflection','ReflectionLeaf','Far','Range','Cedar'}
wx_open={'Eave','Hall','Lacquer','Bole','Crag','Stone','Reef','Shale','Track','Gravel','Ground','Earth','Masonry','Timber','Station','Twig','Straw','Oak'}
def wx_mask(k):
    if not wx_domain:
        wx_domain.update(wx_params())
        wx_domain.update(Point=expr('WorldPosition',-2470,81),NoisePlate=wx_img('Wake',6))
        shape='top=0.;'
        if k in wx_open:
            shape='top=.684+.267*low;'
        if k in wx_needles:
            # Foliage includes two-sided clusters. Frost their highlighted surfaces
            # and upper lobes while preserving the leaf alpha outline.
            shape="""snowUp=.315+.479*abs(n.z)+.192*max(0.,n.z);
            top=.184+.494*smoothstep(.283,.82,low+.214*(fine-.5));
            top*=.74+.26*smoothstep(1.,6.,p.z);"""
        if k in ('Eave','Hall','Lacquer','Crag','Reef','Shale','Stone'):
            shape='top=.794+.233*low;'
        if k in wx_decks:
            shape="""float walk=1.-smoothstep(.16,.84,abs(p.y+2.774+height*.65+sin(p.x*.87)*.081));
            snowUp=n.z-.253*walk;
            top=.597+.276*low-.187*walk;"""
        if k in ('Range','Reflection'):
            shape='snowUp=.446+.37*low+.341*saturate(p.z*.014);top=.495+.34*mid;'
        if k=='Screed':
            shape='air=0.;damp=0.;'
        pool='pools=0.;'
        if k in wx_decks:
            pool="""float depression=(low-.5)*.91+.39*(mid-.5)+.123*(fine-.53);
            float pool=smoothstep(.037,.094,depression+.021*sin(p.x*3.48+p.y*2.07));
            pools=pool*air*smoothstep(.869,.989,n.z)*Season.x;"""
        code=hx('Surface').replace('_SNOW_SHAPE_',shape).replace('_POOL_SHAPE_',pool)
        wx_domain['Mask']=shader(code,{a:b for a,b in wx_domain.items() if a!='Hour'},3,-1980,663)
    return wx_domain
def prop(n,key,output=''):
    k=mat.get_name()[2:]
    if k not in ('Sky','Lake','Link','Flurry','Lamp','Frost','Glow') and key in ('BASE_COLOR','EMISSIVE_COLOR','ROUGHNESS','SPECULAR'):
        d=wx_mask(k)
        inputs=dict(Paint=n,Mask=d['Mask'],Hour=d['Hour'],Season=d['Season'])
        if key=='BASE_COLOR':
            text="""float3 under=Paint.rgb*(1.-Mask.x*.486)*(1.-Mask.z*.524);
            float flash=saturate(dot(under,float3(.29,.517,.193))*1.91);
            float3 snow=float3(.68,.772,.866)*(.75+.21*flash);
            float green=max(0.,under.g-.61*under.r-.39*under.b);
            under+=float3(.04,-.21,.083)*green*max(Season.y,max(Season.x,Hour.y));
            return lerp(under,snow,Mask.y);"""
        elif key=='ROUGHNESS':
            text='return lerp(lerp(Paint.x,max(.113,Paint.x*.47),Mask.x)*(1.-.82*Mask.z),.822,Mask.y);'
        elif key=='SPECULAR':
            text='return lerp(lerp(Paint.x,max(Paint.x,.481),Mask.x),.173,Mask.y);'
        else:
            # These materials combine measured ambient occlusion with a daylight
            # texture bake. Retire the daylight at night independently of real lights.
            text="""
            float3 src=Paint.rgb;
            float3 whitecap=float3(.062,.078,.092);
            float3 dusk=float3(.581,.389,.383);
            float3 night=float3(.287,.416,.634);
            float3 cool=float3(.708,.804,.892);
            _KIND_
            float3 Out=lerp(src*(1.-Mask.x*.293),whitecap,Mask.y);
            Out*=lerp(float3(1.,1.,1.),cool,Season.x);
            Out*=lerp(float3(1.,1.,1.),dusk,Hour.x)*lerp(float3(1.,1.,1.),night,Hour.y);
            _POOL_
            """
            kind=''
            if k in wx_proxies:
                kind="""float l=dot(src,float3(.244,.68,.076));
                src=lerp(src,l*float3(.903,.99,1.105),.44*Season.x+.638*Season.y+.711*Hour.y+.419*Hour.x);
                src*=1.-.22*Season.x-.123*Season.y;
                whitecap=float3(.302,.366,.441)*min(1.,.141+2.37*l);
                dusk=float3(.543,.264,.326);night=float3(.118,.214,.369);"""
            if k=='Lacquer':kind='night=float3(.776,.511,.446);dusk=float3(.93,.62,.49);'
            if k=='Pane':kind='night=float3(.071,.136,.227);'
            if k=='Hall':kind='night=float3(.124,.177,.275);'
            pool='return Out;'
            if k in wx_decks:
                pool=hx('Puddles').replace('_RINGS_',hx('Rings'))
                inputs.update(Point=d['Point'],NoisePlate=d['NoisePlate'],Seconds=expr('Time',-2320,787),Eye=expr('CameraVectorWS',-1420,-1008),
                    MirrorLake=expr('TextureObjectParameter',-2220,-2002,parameter_name='LakeView',texture=white))
                for i,a in enumerate(('Forward','Across','Down')):
                    inputs[a]=wx_vec('Ref'+a,(0,0,0),i+10)
            text=text.replace('_KIND_',kind).replace('_POOL_',pool)
        if k in wx_needles:
            if key=='ROUGHNESS':text='return lerp(lerp(Paint.x,.589,Mask.x),.86,Mask.y);'
            if key=='SPECULAR':text='return lerp(lerp(Paint.x,.134,Mask.x),.123,Mask.y);'
        dim=3 if key in ('BASE_COLOR','EMISSIVE_COLOR') else 1
        n=shader(text,inputs,dim,144,{'BASE_COLOR':-544,'ROUGHNESS':68,'SPECULAR':343,'EMISSIVE_COLOR':712}[key])
    return wx_direct(n,key,output)

def weather_extras():
    material('M_Flurry',blend_mode=u.BlendMode.BLEND_TRANSLUCENT,use_translucency_vertex_fog=False,enable_responsive_aa=True)
    p=dict(Coord=expr('TextureCoordinate',-980,-230,coordinate_index=0),Attr=expr('TextureCoordinate',-980,60,coordinate_index=1),**wx_params())
    prop(shader("""
    float rain=step(.5,Attr.x);
    float3 c=lerp(float3(1.61,1.72,1.81),float3(.646,.736,.867),rain);
    c*=lerp(float3(1.,1.,1.),float3(.685,.534,.545),Hour.x);
    c*=lerp(float3(1.,1.,1.),float3(.23,.328,.51),Hour.y);
    return c;
    """,p),'EMISSIVE_COLOR')
    prop(shader("""
    float2 q=2.*Coord-1.;
    float r=length(q);
    float a=atan2(q.y,q.x);
    float points=.87+.053*cos(6.*a+Attr.y*4.8)+.068*sin(7.*a+Attr.y*41.);
    float snow=1.-smoothstep(.297,points,r);
    float rain=(1.-smoothstep(.03,.97,abs(q.x)))*(1.-q.y*q.y)*(.66+.34*Coord.y);
    return saturate(Attr.y*lerp(snow,rain,step(.5,Attr.x)));
    """,p,1,-430,350),'OPACITY')
    finish()
    material('M_Glow',blend_mode=u.BlendMode.BLEND_ADDITIVE,use_translucency_vertex_fog=False)
    p=dict(Coord=expr('TextureCoordinate',-980,-230,coordinate_index=0),Attr=expr('TextureCoordinate',-980,60,coordinate_index=1))
    prop(shader("""
    float dist=length(Coord*2.-1.);
    float3 c=lerp(float3(1.04,1.39,.163),float3(1.47,.454,.107),Attr.x);
    float n=(.512*exp(-dist*5.)+2.66*exp(-dist*18.)+3.61*exp(-dist*dist*466.));
    float aura=.357*exp(-dist*dist*3.71);
    return c*lerp(n,aura,Attr.x)*(1.-smoothstep(.77,1.,dist))*Attr.y;
    """,p),'EMISSIVE_COLOR')
    prop(expr('Constant',-230,136,r=1.),'OPACITY')
    finish()
    material('M_Lamp')
    prop(shader("""
    if(Coord.x>1.5){
        // The inset lattice is actual geometry. Give the bevels a narrow amber return.
        return lerp(float3(.019,.008,.003),float3(.184,.059,.009),Coord.y)*(.55*Hour.x+.78*Hour.y);
    }
    float2 a=Coord*2.-1.;
    float2 st=float2(Coord.x*2.,Coord.y);
    float r=length(a*float2(.71,.563)+float2(.091,-.086));
    float drops=Texture2DSample(Grain,GrainSampler,st*.421).b;
    float power=1.27+.041*sin(Seconds*7.24)+.032*cos(Seconds*5.214);
    float shade=pow(saturate(1.-r*.956),1.491);
    float3 hot=float3(2.334,1.078,.292)*shade*power;
    float3 base=float3(.84,.226,.048)*(.703+.46*drops);
    return (base+hot)*(.58*Hour.x+.887*Hour.y);
    """,dict(Coord=expr('TextureCoordinate',-980,-220),Seconds=expr('Time',-980,134),Grain=wx_img('Wake'),**wx_params())),'EMISSIVE_COLOR')
    finish()
    material('M_Frost',True)
    f=shader("""
    float3 p=Point.xyz*.01;
    float2 uv=p.xy+p.z*float2(.346,.571);
    float t=Texture2DSample(Grit,GritSampler,uv*.661).b;
    float2 n=Texture2DSample(Grit,GritSampler,uv*3.5).rg-.5;
    return float3(n,t);
    """,dict(Point=expr('WorldPosition',-1500,716),Grit=wx_img('Wake')),3,-981,312)
    prop(shader('return float3(.674,.782,.866)*(.859+.263*Density.z);',{'Density':f}),'BASE_COLOR')
    prop(shader('return normalize(float3(Density.xy*.285,1.));',{'Density':f},3,-456,697),'NORMAL')
    prop(expr('Constant',-230,136,r=.79),'ROUGHNESS')
    prop(expr('Constant',-230,238,r=.184),'SPECULAR')
    prop(shader('return float3(.049,.071,.096)*(1.-.37*Hour.x-.576*Hour.y);',wx_params(),3,-345,455),'EMISSIVE_COLOR')
    finish()
