"""Animated on-screen typography. Render at native resolution using macOS fonts."""
from PIL import Image,ImageFont,ImageDraw
import numpy as np
from functools import lru_cache
import math
from pathlib import Path
W,H=1920,1080
paper='#fff9e9'; mint='#a7e5d5'; red='#fa694e'
def ease(t):
    u=min(1,max(0,t));return u*u*(3-2*u)
def gate(t,a,b,fade=.38):return ease((t-a)/fade)*ease((b-t)/fade)
@lru_cache(None)
def font(key,size):
    name,idx={'title':('Supplemental/Songti.ttc',1),'cn':('Hiragino Sans GB.ttc',0),'b':('Hiragino Sans GB.ttc',2),'latin':('Avenir Next.ttc',2),'reg':('Avenir Next.ttc',5),'mono':('SFNSMono.ttf',0)}[key]
    return ImageFont.truetype('/System/Library/Fonts/'+name,size,index=idx)
@lru_cache(None)
def words(s,k,n,c,track):
    f=font(k,n)
    text=Image.new('RGBA',(int(f.getlength(s))+len(s)*(track+8)+100,n*2+36))
    dr=ImageDraw.Draw(text)
    if not track:dr.text((20,n+8),s,fill=c,font=f,anchor='ls')
    else:
        x=16
        for ch in s:
            dr.text((round(x),n+8),ch,fill=c,font=f,anchor='ls')
            x+=f.getlength(ch)+track
    return text.crop(text.getbbox())
def label(im,x,y,s,k='cn',n=32,c=paper,tracking=0,alpha=1,center=False):
    a=words(s,k,n,c,tracking)
    if alpha<1:
        if alpha<=0:return
        a=a.copy();a.putalpha(a.getchannel(3).point(lambda v:round(v*alpha)))
    im.alpha_composite(a,(round(x-(a.width/2 if center else 0)),round(y-a.height/2)))
@lru_cache(None)
def wash(side):
    y,x=np.mgrid[0:H,0:W].astype('f')/np.array([[[H]],[[W]]],dtype='f')
    if side=='lake':a=.76*np.minimum(1,(1-x)**1.5*1.65)*np.clip((y-.17)*1.69,0,1)
    elif side=='keys':a=.86*np.clip((x-.34)*2.75,0,1)**1.35
    elif side=='end':a=.74*np.clip((.77-x)*2,0,1)
    else:a=.9*np.clip((y-.855)*8.1,0,1)
    layer=Image.new('RGBA',(W,H),(4,16,22,255));layer.putalpha(Image.fromarray((a*255).astype('uint8')))
    return layer
def shade(im,key,u=1):
    if u<=0:return im.convert('RGBA')
    g=wash(key)
    if u<1:
        g=g.copy();g.putalpha(g.getchannel(3).point(lambda v:round(v*u)))
    return Image.alpha_composite(im.convert('RGBA'),g)
def emblem(im,x,y,u=1):
    # A disc breaks through three lines of lake reflection.
    m=Image.new('RGBA',(78,72));d=ImageDraw.Draw(m)
    d.pieslice((8,4,66,62),180,360,fill=red)
    for yy,x0,x1 in [(39,1,74),(48,12,64),(57,25,51)]:d.line((x0,yy,x1,yy),fill=paper,width=3)
    if u<1:m.putalpha(m.getchannel(3).point(lambda v:round(v*u)))
    im.alpha_composite(m,(x,y))
def apply(image,name,t):
    if name=='title':
        a=gate(t,.15,5.28,.59);im=shade(image,'lake',a)
        emblem(im,111,565,a)
        label(im,211,597,'MINAGI   /   FPV  02.6   /   II','latin',29,paper,5,a)
        for i,c in enumerate('水凪駅'):
            e=gate(t,.32+i*.105,5.06+i*.055,.52)
            label(im,115+i*169,727+22*(1-e),c,'title',147,paper,0,e)
        label(im,121,858,'湖畔穿越机模拟器','cn',42,paper,6,gate(t,.73,5.08))
        label(im,121,939,'Tripo 3D 建模    /    Blender 精修    /    UE 5.9 实时飞行','cn',28,paper,0,gate(t,.96,5.02))
        if t<.55:im=Image.blend(Image.new('RGBA',im.size,(4,10,13)),im,ease(t/.55))
    elif name=='rail':
        a=gate(t,0,5.86,.42);im=shade(image,'keys',a)
        label(im,1204,246,'FPV    /    KEYBOARD','latin',26,mint,4,a)
        label(im,1203,339,'从站台起飞','title',72,paper,5,a)
        label(im,1206,432,'双击 Start60.command 启动','cn',32,paper,0,a)
        for j,(key,value) in enumerate([('SPACE  /  CTRL','升高  /  降低'),('W A S D','前后左右'),('MOUSE','转向'),('SHIFT','加速'),('P','切换运动模式'),('R','复飞')]):
            q=gate(t,.11+j*.052,5.72,.29)
            x=1205+17*(1-q);y=533+j*76
            label(im,x,y,key,'latin',33,mint,1,q)
            label(im,x+306,y,value,'cn',33,paper,0,q)
    elif name=='desk':
        im=shade(image,'caption')
        if t<2.05:s='I   打开遥控器设置，校准美国手摇杆';a=gate(t,0,2.05,.13)
        elif t<239/60:s='CH5   加速       CH7   切换模式       CH8   复飞';a=gate(t,2.05,239/60,.13)
        else:s='Tab   打开设置       Y   切天气       O   换时段';a=gate(t,239/60,6,.13)
        label(im,960,1026,s,'b',34,paper,1,a,True)
    elif name=='lamp' and t>12:
        a=gate(t,12.15,15.57,.65);im=shade(image,'end',a)
        emblem(im,110,698,a)
        label(im,214,731,'MINAGI   /   FPV','latin',29,paper,5,a)
        label(im,113,834,'水凪駅','title',89,paper,14,a)
        label(im,117,933,'配乐   /   雨後の水凪','cn',31,paper,3,a)
        if t>15:im=Image.blend(im,Image.new('RGBA',im.size,(3,8,11)),ease(t-15))
    else:return image
    return im.convert('RGB')
