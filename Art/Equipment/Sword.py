# Salt-eaten short falchion. Sections follow the knife, then flare to a clipped tip.
def F(x,z=0,y=0):return V((151+.944*x-.33*z,-146+y,388+.33*x+.944*z))
sections=[(0,0,13),(7,0,15),(14,-1,23),(19,0,18),(32,0,15),(57,0,14),(86,3,14),(116,9,15),(144,15,17),(173,20,20),(194,21,21),(216,20,19),(232,17,16),(248,12,11),(261,5,6),(275,-6,.33)]
profile=[(-1,0),(-.91,-2.8),(-.62,-4.3),(-.39,-3.8),(-.16,-4.4),(.42,-3.8),(.92,-.85),(1,0),(.92,.85),(.42,3.8),(-.16,4.4),(-.39,3.8),(-.62,4.3),(-.91,2.8)]
pat=('edge','silver','steel','iron','temper','steel','silver','edge','silver','steel','temper','iron','steel','silver')
loft([[F(x,z+h*k,y*min(1,h/11)) for k,y in profile] for x,z,h in sections],pat,False)
for s in [-1,1]:
    rod([F(x,z-.41*h,s*4.35) for x,z,h in sections[1:-3]],[1.4]*9+[1.1,.8,.26],'gold',6)
    for i in range(9):
        x=24+i*19;h=max(0,x-73)*.16
        rod([F(x,h-6,4.45*s),F(x+5,h-1,4.6*s),F(x+14,h+2,4.45*s),F(x+18,h+5,4*s)],[.4,1.55,1,.15],'gilt',5)
    for i in range(26):
        x=rng.uniform(72,220); h=min(20,(x-75)*.17)
        jewel(F(x,h+rng.uniform(-4,7),s*4.2),(rng.uniform(.65,2),.38,rng.uniform(.4,1.3)),'rust',5)
    rod([F(x,z*s) for x,z in [(-1,0),(-2,14),(0,25),(6,38),(11,42),(16,40)]],[9,7,5,3.7,3,1],['bronze','gilt','gold','bronze','gold','gilt'],10)
    if s==1:rod([F(x,0) for x in [-2,4,9,14]],[16,18,17,13],'bronze',8,Z,.46)
    jewel(F(4,0,8*s),(11,3.7,11),'gilt')
    jewel(F(4,0,11*s),(7,2,7),'ink')
    jewel(F(4,0,13*s),(4.6,2,4.6),'gem',6)
rod([F(x) for x in [-85,-81,-73,-68,-60,-56,-9,-4]],[2,9,12,10,8.6,8.4,8.5,11],['gilt','gold','bronze','gilt','bronze','leather','oak','gilt'],12)
for i in range(3):rod([F(-65+i*5),F(-63+i*5)],9,'gold',12)
finish('Sword','knife')
