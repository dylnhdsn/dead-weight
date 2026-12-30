# Split windblown train. u traces a section from near torn edge to far edge.
def drape(u,t):
    a=pi*u;w=sin(a)
    ripple=sin(11*a+.37+1.6*t)+.43*sin(23*a-4*t)+.19*cos(35*a+3*t)
    width=69+60*t-19*t*t
    end=511+80*cos(3*a+1.2)+21*sin(7*a)+27*cos(15*a)+8*sin(49*a)-154*(1-u)**7
    z=180+25*abs(cos(a))+(end-180)*t+9*ripple*t
    x=267-70*w-102*t**.6-102*t*t-59*(1-w)*sin(t*3.5)+24*cos(4*a+5*t)*t
    y=-width*cos(a)+19*t*sin(4*a+t)
    fold=(6+14*t)*ripple
    return V((x-fold*w,y-fold*cos(a),z))
def cape():
    n=120;m=35
    grid=[]
    for j in range(m+1):
        ids=[]
        for i in range(n+1):
            u=i/n;t=j/m
            h=sin(11*pi*u+.37+1.6*t)+.41*sin(23*pi*u-4*t)
            c='blood' if h>.4 else 'wine' if h>-.7 else 'blackred'
            if i in [1,n-1] or j==m-1:c='red'
            if j==m:c='blackred'
            ids.append(pt(drape(u,t),c,1+.17*h))
            if i*j:poly((grid[-1][i-1],grid[-1][i],ids[-1],ids[-2]),c)
        grid.append(ids)
    for i in [2,4,22,24,96,98,116,118]:
        rod([drape(i/n,j/m)-V((.45,.5 if i<60 else -.5,0)) for j in range(2,m)],.86 if i%4 else 1.2,'thread' if i%4 else 'ochre',5)
    for i in range(4,n-4,4):
        pts=[drape((i+k)/n,t) for k,t in [(-2,.944),(0,.90),(2,.944)]]
        rod(pts,[.52,1.48,.52],'thread',5)
cape()
# Cascading folds around throat
for k in range(4):
    path=[]
    for a in angles(60)+[0]:
        f=max(cos(a),0)
        path.append((289+(92+4*k)*cos(a)+3*sin(7*a+k), (89+4*k)*sin(a),167+12*k+(54+2*k)*f**2+7*sin(2*a-.35*k)+4*sin(a*5+k)))
    rod(path, [10+3*cos(j*.68+k) for j in range(61)],('wine','blood','red','blood','wine','wine','blood','red','blood','wine','wine','blackred'),12)
# Scalloped layered shoulder defenses
for s in [-1,1]:
    o=V((222,-62,214)) if s<0 else V((337,56,222))
    def pa(a,d,r,k):
        f=cos(a)
        return o+V((f*r+(-14 if s<0 else 6)*k,s*(sin(a)*r+10*k),d+6*k+10*sin(a)-11*f*s+(6+k)*cos(4*a)*max(0,d/20)))
    for k in [1,0]:
        bands=[(-55,6),(-48,26),(-36,42),(-18,51),(1,56),(14,58),(20,60),(23,63),(26,61),(26,55)]
        if k:bands=[(z+17,r*.94) for z,r in bands]
        loft([[pa(a,d,r,k) for a in angles(48)] for d,r in bands],['bronze','steel','iron','dark','iron','dark','bronze','gilt','gold','ink'])
        rod([pa(a,*bands[4],k) for a in angles(48)+[0]],1.45,'gold',6)
        for i in range(8):
            a=tau*(i+.5)/8
            jewel(pa(a,*bands[5],k),2.6,'gilt',7)
            if k:continue
            rod([pa(a+.18*(j/7-1),d,r,k) for j,(d,r) in enumerate(bands[:8])],[1,2,2.8,4,3,1.7,1,.65],'gold',7)
    rod([o+V((x,s*y,z)) for x,y,z in [(0,9,-38),(-4,14,-53),(-4,16,-69),(7,19,-87)]],[15,12,7,.42],['bronze','ochre','bone','ivory'],10)
    center=o+V((26,s*39,-13))
    for r,c,d in [(16,'bronze',0),(13,'gold',4),(10,'ink',7),(6,'gem',9)]:
        jewel(center+s*Y*d,(r,r*.5,r),c,12)
    for a in angles(8):jewel(center+s*Y*8+V((12*cos(a),0,12*sin(a))),1.55,'gilt',6)
finish('Mantle','spine_02')
