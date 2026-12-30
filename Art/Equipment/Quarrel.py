# Articulated-looking cuirass on the chest mount. Separate belts retain the stock.
def chest(a,row,lift=0):
    x,z,rx,ry,rib=row
    f=cos(a)
    return V((x+(rx+lift)*f+max(f,0)**10*6,(ry+lift)*sin(a),z+rib*max(f,0)**5+sin(3*a)*2.5))
plate=[(291,171,40,45,14),(289,176,56,61,14),(282,185,79,83,9),(278,207,89,88,8),(278,231,91,89,11),(275,251,89,83,17),(274,256,88,82,17),(273,260,84,78,17)]
def cuirass(rows,colors):
    loft([[chest(a,b) for a in angles(60)] for b in rows],colors)
    for i,r,c in [(-2,2.1,'gold'),(-3,.86,'ochre')]:
        rod([chest(a,rows[i],.75) for a in angles(60)+[0]],r,c,6)
cuirass(plate,['bronze','gold','dark','iron','iron','dark','bronze','ink'])
for i in range(3):
    z=239+i*26;x=275-6*i;r=[87,82,82][i]
    rows=[(x,z,r-7,r-13,9),(x,z+13,r-2,r-8,10),(x,z+28,r,r-6,13),(x,z+32,r+1,r-4,13),(x,z+36,r-2,r-6,13)]
    cuirass(rows,['ink','iron','dark','gold' if i==2 else 'steel','ink'])
    for s in [-1,1]:
        rod([chest(s*a,rows[k],d) for a,k,d in [(1.96,2,1),(1.52,1,1),(1.11,1,2),(.71,2,1),(.06,3,2)]],[.1,1.3,2.1,1.5,.24],'gold')
        for j in range(5):jewel(chest(s*(.21+j*.47),rows[2],1),1.75,'gilt',6)
for s in [-1,1]:
    rod([chest(s*a,plate[i],3) for a,i in [(1.6,2),(1.48,3),(1.12,4),(.77,4),(.43,5),(0,7)]],[.6,2.2,3.1,2.2,4,.9],'gold',7)
    rod([chest(s*a,plate[i],4) for a,i in [(.88,3),(.54,4),(.32,4),(.2,5),(0,7)]],[.32,1.7,3,4.2,1],'gilt',7)
    strap=spline([(182,29*s,243),(207,61*s,206),(255,79*s,182),(294,80*s,182),(330,76*s,206),(352,55*s,232),(364,29*s,255),(359,26*s,282),(351,26*s,324)])
    rod(strap,9,'oak',10,Y,.38)
    for p in strap[6::3]:jewel(p+V((2,1*s,-1)),2.35,'gold',6)
    for j in range(2):rod([(364,14*s,272+j*14),(362,39*s,272+j*14)],2.6,'gilt',6)
    # Rack with two extra leather cuffs, attached to rear plate
    rod([(216,s*36,211),(181,s*36,205),(147,s*27,212),(132,s*12,243)],[12,10,9,6],['iron','oak','strap','gold'],8)
    rod([(205,s*42,295),(161,s*46,291),(117,s*35,292),(99,15,293)],[10,8,9,7],'oak',8)
rod([(363,0,211),(379,0,241),(376,0,255),(367,0,276),(360,0,295),(346,0,319)],[2,5,6,4,3,.45],'gold',6,Y,.78,False)
# Tiller and laminated bow arms in a tilted frame
z=V((.405,-.29,-.87)).normalized()
y=V((-.24,.85,-.4));x=y.cross(z).normalized();y=z.cross(x)
def T(l,b=0,h=0):return V((163,-33,140))+z*l+y*b+x*h
loft([[T(l,b*w,h*d) for b,h in [(-.65,-1),(-1,-.6),(-1,.65),(-.66,1),(.66,1),(1,.65),(1,-.6),(.65,-1)]] for l,w,d in [(-186,12,15),(-181,13,15),(-151,9,11),(-122,6,7),(-90,9,11),(-68,8,10),(-18,8,10),(-4,10,12),(7,11,12),(12,9,11)]],['gold','bronze','oak','strap','oak','bronze','strap','gold','iron','gold'],False)
for i in [-155,-146,-138,-98,-86,-31,-22,-12,0,8]:
    rod([T(i-1),T(i+2)],14 if i>=-110 else 12,'gold' if i in (-98,-12,8) else 'iron',8,y)
for s in [-1,1]:
    arm=[(0,0),(-1,16),(-6,34),(-14,52),(-25,67),(-34,75),(-36,83)]
    for h,r,c in [(3,5,'iron'),(7,2,'gold')]:
        rod([T(l,b*s,h) for l,b in arm],[r*k for k in [1.5,1.45,1.2,1,.87,.76,.54]],c,8,z,.65)
    for j in (2,4,6):
        l,b=arm[j]
        rod([T(l,b*s-2,4),T(l,b*s+2,4)],5.7 if j==2 else 4,'gold',8)
    rod([T(-36,83*s,4),T(-39,82*s,15),T(-92,0,16)],1.15,'bone',6)
    rod([T(-90,s*4,12),T(11,s*4,12)],1.5,'temper',6)
rod([T(8,-8),T(22,-14),T(32,-13),T(36,0),T(32,13),T(22,14),T(8,8)],3,'steel',8)
rod([T(-94,0,16),T(15,0,16),T(17,0,16),T(33,0,16)],[2.3,2.3,5,.25],['oak','strap','steel','edge'],6)
for s in [-1,1]:rod([T(-89,5*s,16),T(-78,4*s,16),T(-65,0,16)],[3.6,3,1],'red',6,y,.31)
finish('Quarrel','spine_02')
