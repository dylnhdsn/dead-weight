# Dry-brush stone inclusions and flakes. These persist without needing texture samples.
def flake(x,y,z,w,h,c):
    dx=R(-.27,.3)*w;dy=R(-.45,.45)*h
    a=flat(x-w*.58,y,z,c*.69)
    b=flat(x+dx,y-.6*h,z,c*.87)
    d=flat(x+w*.54,y+dy,z,c*.8)
    e=flat(x+dx*.7,y+.6*h,z,c*1.24)
    quad(a,b,d,e)
def weather(x,y,z,w,h,base):
    # Keep inclusion detail within the same flags. Isolate its seed from the stone layout.
    state=random.getstate()
    try:
        for i in range(5):
            xx=x+R(-.33,.33)*w; yy=y+R(-.33,.33)*h
            c=stone(xx,yy,base)*R(.59,1.34)
            if i==1:c=pick([moss*.84,(rust+slateLight)*.43,slateLight*.6,c])
            flake(xx,yy,z+.22+i*.002,R(12,37),R(4,16),c)
            for k in range(4):
                flake(xx+R(-13,13),yy+R(-6,6),z+.235+(5*i+k)*.0018,R(2,15),R(1.8,7.5),c*R(.58,1.45))
        for j in range(9):
            xx=x+R(-.4,.4)*w; yy=y+R(-.44,.44)*h
            c=stone(xx,yy,base)*R(.67,1.48)
            chip(xx,yy,z+.28+.001*j,R(.4,5.4),R(1,4.5),c*pick([.3,1.48]))
    finally:random.setstate(state)
slateLight=V((79,92,94))
def wrap_row(start,off):
    # Split a stone across the boundary exactly, including painted colour interpolants.
    old=tris[start:]
    del tris[start:]
    mapping={}
    for tr in old:
        inside=[];outside=[]
        for j,b in enumerate(tr):
            a=tr[j-1];xa=pts[a][0]+off;xb=pts[b][0]+off
            def move(i,side):
                if (i,side) not in mapping:
                    x,y,z=pts[i]
                    mapping[i,side]=v((x+off-side*1200,y,z),cols[i])
                return mapping[i,side]
            if (xa>600)!=(xb>600):
                t=(600-xa)/(xb-xa)
                y=pts[a][1]*(1-t)+pts[b][1]*t
                z=pts[a][2]*(1-t)+pts[b][2]*t
                c=[(1-t)*u+t*w for u,w in zip(cols[a],cols[b])]
                inside.append(v((600,y,z),c));outside.append(v((-600,y,z),c))
            side=xb>600
            (outside if side else inside).append(move(b,side))
        for p in (inside,outside):
            for j in range(2,len(p)):tri(p[0],p[j-1],p[j])
def clean():
    # Retain only referenced vertices, in sculpt group order.
    keep=sorted(set(i for t in tris for i in t));ref={a:b for b,a in enumerate(keep)}
    from bisect import bisect_left
    for key,i in sections.items():sections[key]=bisect_left(keep,i)
    pts[:]=[pts[i] for i in keep];cols[:]=[cols[i] for i in keep]
    tris[:]=[tuple(ref[i] for i in t) for t in tris]
