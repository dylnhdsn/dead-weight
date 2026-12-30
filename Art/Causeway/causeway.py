"""The Sluice of Tithes. Blender 4.1. Run with blender -b -t 6 -P causeway.py"""
import bpy, random, math, sys
from pathlib import Path
from mathutils import Vector as V
from math import sin,cos,tau,pi,radians,exp,sqrt
P=Path(__file__).resolve().parent
bpy.ops.wm.read_factory_settings(use_empty=True)
C=bpy.context; S=C.scene; D=bpy.data
C.preferences.filepaths.save_version=0
S.unit_settings.system='METRIC'; S.unit_settings.scale_length=.01
random.seed(6781)
R=random.uniform; pick=random.choice
pts=[]; cols=[]; tris=[]; sections={}
def section(label):
    print(label,len(tris),flush=True)
    sections[label]=len(pts)
def v(p,c):
    pts.append(tuple(p)); cols.append(tuple(max(0,min(255,round(k))) for k in c))
    return len(pts)-1
def tri(a,b,c):tris.append((a,b,c))
def quad(a,b,c,d):tri(a,b,c);tri(a,c,d)
def join(a,b,close=True):
    for i in range(0 if close else 1,len(a)):quad(a[i-1],a[i],b[i],b[i-1])
def fan(q,o):
    for i in range(len(q)):tri(o,q[i-1],q[i])
def flat(x,y,z,c):return v((x,y,z),c)
def patch(x0,x1,y0,y1,z,c,d=None):
    d=d if d is not None else c
    quad(flat(x0,y0,z,c),flat(x1,y0,z,d),flat(x1,y1,z,d),flat(x0,y1,z,c))
def strip(a,b,w,z,c,d):
    a,b=V(a),V(b); u=(b-a).normalized(); h=V((-u.y,u.x))*w*.5
    quad(flat(*(a-h),z,c),flat(*(b-h),z,d),flat(*(b+h),z,d*.78),flat(*(a+h),z,c*.8))
gold=V((169,121,62)); cold=V((155,182,184)); rust=V((104,58,34)); moss=V((74,76,38)); iron=V((40,39,37)); ink=V((15,17,16))
def sun(x,y):
    a=tau*(x+.36*y+170)/1200
    return (.5+.5*cos(a))**3*(.65+.25*cos(4*a)+.15*cos(11*a))
def stone(x,y,col):
    x+=offset; a=sun(x,y); b=.5+.5*cos(.015708*x-y*.012+.55*sin(.021*y))
    return col*(.74+.12*b+.000085*y)+V((38,26,12))*a+V((6,12,15))*(1-b)
def chip(x,y,z,w,h,c):
    sl=R(-.5,.5)*h
    tri(flat(x-w*.54,y,z,c),flat(x+w*.46,y+sl,z,c*.72),flat(x+R(-.45,.45)*w,y+h,z,c*1.12))
def crack(x,y,z,w,h,base):
    dx=pick([-1,1]); a=V((x-w*.26*dx,y-h*.42))
    for j in range(7):
        b=a+V((dx*w*R(-.022,.124),h*R(.071,.12)))
        strip(a,b,R(1,2.7),z,base*.3,base*.39)
        if j%2:
            strip(a+V((1.35,0)),b+V((1.35,0)),.8,z+.015,base*1.65,base*.86)
        if j==3:strip(a,a+V((-dx*w*.16,h*.22)),1,z,base*.31,base*.76)
        a=b
def flag(l,r,f,b,sl,sr):
    w=r-l; h=b-f; x=(l+r)/2;y=(f+b)/2;z=R(3.1,4.03)
    base=pick([V((101,95,85)),V((81,83,79)),V((101,98,90)),V((90,87,79)),V((91,94,91))])*R(.86,1.13)
    if abs(y)%430>145 and abs(y)%430<285: base*=.8
    ring=[]
    # Staggered hammer cuts, a deep spall on one or two arrises.
    for j,(a,t) in enumerate([((l+sl,f),(r+sr,f)),((r+sr,f),(r-sr,b)),((r-sr,b),(l-sl,b)),((l-sl,b),(l+sl,f))]):
        a=V(a); u=V(t)-a; n=V((-u.y,u.x)).normalized()
        m=R(.26,.73)
        for k,depth in ([(R(.03,.109),0),(m-.08,.4),(m,R(3,10)),(m+.07,1),(1-R(.035,.115),0)] if random.random()<.44 else [(R(.045,.116),0),(m,R(.2,2.1)),(1-R(.03,.135),0)]):
            p=a+u*k+n*(depth+R(.72,1.65))
            ring.append((p,j))
    bottom=[];rim=[];top=[];mid=[]
    center=V((x+R(-.11,.11)*w,y+R(-.08,.08)*h))
    for p,j in ring:
        col=stone(*p,base); edge=R(.48,.97)
        q=p.lerp(center,R(.029,.085))
        bottom.append(flat(*p,.96,ink*.68))
        rim.append(flat(*p,z-R(.7,1.8),col*edge*.62))
        top.append(flat(*q,z,col*R(.74,1.41)*[1.43,1.14,.87,.9][j]))
        t=p.lerp(center,R(.28,.62))
        mid.append(flat(*t,z,stone(*t,base)*R(.67,1.25)))
    join(bottom,rim);join(rim,top);join(top,mid);fan(mid,flat(*center,z,stone(*center,base)*R(.88,1.19)))
    if R(0,1)<.46:crack(x,y,z+.045,w,h,base)
    for i in range(26):
        xx=x+R(-.4,.4)*w;yy=y+R(-.42,.4)*h
        c=stone(xx,yy,base)*pick([.49,.72,.78,.83,1.13,1.32,1.64])
        chip(xx,yy,z+.065+i*.002,R(1.4,13),R(.7,4.8),c)
    # Grit and wet lichen cling to gaps, leaving the foot-worn middle clear.
    for i in range(2):
        xx=x+R(-.38,.38)*w; yy=pick([f+3,b-4])
        c=pick([moss*.85,base*.6,moss*.67,base*.81])
        for j in range(10):
            chip(xx+R(-9,9),yy+R(-4,4),z+.136+.006*j,R(2,9),R(1,5),c*R(.51,1.54))
    weather(x,y,z,w,h,base)
def pavement():
    global offset
    section('Cut slate')
    patch(-600,600,-645,645,1,ink)
    for lane in [-430,0,430]:
        edges=[-184,-126,-43,44,128,184]
        for i,(f,b) in enumerate(zip(edges,edges[1:])):
            start=len(tris);offset=(lane*.42+i*327.1+91.12)%1200
            n=pick([9,10,11]) if i in (0,4) else pick([7,8,9])
            cuts=[(-600,0)]+[(-600+(k+R(-.32,.32))*1200/n,R(-8,8)) for k in range(1,n)]+[(600,0)]
            for (l,sl),(r,sr) in zip(cuts,cuts[1:]):
                flag(l,r,f+lane,b+lane,sl,sr)
            wrap_row(start,offset)
def pool(x,y,w,h,warm):
    n=34; core=[];edge=[];shell=[];light=V((237,152,69)) if warm else V((163,203,211))
    c=V((51,44,34)) if warm else V((33,47,49))
    for i in range(n):
        a=tau*i/n;r=R(.84,1.06)+.162*sin(3*a+2*y)+.07*cos(7*a)
        dx=cos(a)*w*r;dy=sin(a)*h*r
        tint=c*R(.68,1.16)+light*(.07+.05*cos(4*a))
        core.append(flat(x+dx*.68,y+dy*.68,4.45,tint))
        edge.append(flat(x+dx,y+dy,4.36,tint*R(.42,.85)))
        shell.append(flat(x+dx*1.05,y+dy*1.12,4.24,pick([tint*.65,tint,light*.81 if sin(a)<0 else tint*.66])))
    fan(core,flat(x,y,4.45,c*.85));join(edge,core);join(shell,edge)
    for i in range(32):
        v0=R(-.77,.8);u=R(-.63,.62) if i<16 else R(-.16,.14)+v0*.14
        chip(x+w*u,y+v0*h,4.48+i*.003,R(.034,.34)*w,R(.8,3),light*R(.42,1.2))
    for i in range(18):
        a=R(0,tau)
        chip(x+cos(a)*w*R(1,1.4),y+sin(a)*h*R(1,1.42),4.26+i*.003,R(2,17),R(1,6),pick([c,c*.65,light*.65]))
def rain():
    section('Storm pools')
    for x,y,w,h,fire in [(-335,-472,98,63,1),(-198,-413,38,22,1),(252,-364,108,47,0),(430,-528,57,28,0),(-485,-33,65,43,0),(-70,55,95,54,1),(77,91,44,29,1),(364,-103,92,33,0),(-364,525,94,32,0),(115,358,71,41,1),(389,470,130,62,0)]:pool(x,y,w,h,fire)
def run(f):
    exec(compile((P/f).read_text('utf8'),f,'exec'),globals())
run('wear.py')
pavement();clean();rain()
run('gutter.py')
run('arcade.py')
run('stains.py')
run('publish.py')
