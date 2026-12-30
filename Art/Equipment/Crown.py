# The Penitent. Eyeless visor beneath an overhanging peaked brow.
q=Quaternion(Z,-.34)
def H(x,y,z):return V((332.4,0,166.3))+q@V((x-331,y,z-167))*1.055
def shell(a,z,rear,fwd,w,dip=0,bloat=0):
    f=cos(a); l=sin(a); k=max(f,0)**6
    return H((fwd+rear)/2+(fwd-rear)*.5*f+k*bloat,w*l,z+dip*k)
profile=[(96,327,341,6,0,0),(99,311,350,18,0,0),(108,296,366,30,0,0),(120,289,376,36,0,0),(133,285,379,39,0,0),(141,283,379,40,5,4),(145,282,380,41,7,6),(148,281,378,40,8,6),(150,281,376,39,8,5),(158,280,376,38,7,5),(161,280,380,39,7,7),(167,282,381,40,7,8),(182,287,380,38,6,7),(195,296,376,35,8,5),(201,302,374,32,10,3),(205,308,372,30,9,3)]
loft([[shell(a,*row) for a in angles(56)] for row in profile],['gold','iron','steel','iron','dark','iron','gold','bronze','abyss','abyss','bronze','steel','iron','dark','gold','ink'])
for k,c,r in [(6,'gilt',1.55),(10,'ochre',1),(14,'gilt',1.45)]:
    rod([shell(a,*profile[k]) for a in angles(56)+[0]],r,c,7)
# Central keel and fluted nasal
rod([H(x,0,z) for x,z in [(295,116),(314,101),(334,95),(355,99),(374,114),(380,132),(389,153),(390,163),(392,175),(386,184),(381,203),(376,216)]],[2,3,4,3,3,5,5,3,4,2,1.6,.5],'gold',6,Y,.76,False)
for s in (-1,1):
    # swept antler with longitudinal ridges and chased collars
    base=[(324,30,132,16),(316,44,119,15),(300,52,104,12),(300,58,88,10),(313,66,75,8),(329,72,63,6),(332,76,51,4),(326,80,39,2),(316,84,31,.32)]
    path=spline([H(x,s*y,z) for x,y,z,r in base],4)
    def radius(i):
        j=min(len(base)-2,i//4);k=i/4-j
        return base[j][-1]*(1-k)+k*base[j+1][-1]
    rod(path,[radius(i)*(1+.048*cos(i*pi)) for i in range(len(path))],tuple(['bone','ivory','bone','bone','bone','ivory']*3),18)
    for i in [1,3,5,9,15,21]:
        c='gold' if i<6 else 'ochre'
        rod([blend(path[i],path[i-1],.46),path[i],blend(path[i],path[i+1],.46)],[radius(i)+.9,radius(i)+1.55,radius(i)+.25],['bronze',c,'gilt'],14)
    jewel(H(325,38*s,139),(17,8,16),'bronze')
    jewel(H(326,44*s,139),(12,5,12),'gold')
    jewel(H(327,48*s,139),(8,3,8),'ink')
    jewel(H(327,51*s,139),(4,3,4),'gem')
    for a in [.38,.78,1.12,2.1,2.63]:
        rod([shell(a*s,*r) for r in profile[1:7]],[.5,1,1.5,1.9,2.6,.9],'gold',6)
    for j in range(5):
        a=s*(.24+j*.145)
        rod([shell(a,*row) for row in profile[11:15]],[.62,1.85,1.5,.2],'abyss',7)
    rod([shell(s*a,*profile[i]) for i,a in [(14,.22),(13,.8),(12,1.06),(11,1.2),(8,1.42),(6,1.68)]],[.45,2,2.2,3,3,1],'gilt',7)
    for j in range(9):jewel(shell(s*(.14+j*.335),*profile[5]),1.55,'gilt',6)
finish('Crown','head')
