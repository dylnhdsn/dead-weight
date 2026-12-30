# Radial repoussé and layered rolled iron rim
normal=V((.85,-.51,-.16)).normalized();u=Z.cross(normal).normalized();v=normal.cross(u)
center=V((445,35,365))+normal*43+V((28,-29,-17))
def B(a,r,d):return center+r*(u*cos(a)+v*sin(a))+normal*d
def dish(r):return 13*(1-(r/88)**2)
def spin(rings,n=72):
    # Revolve a section with the seam welded around the circumference
    rings2=[[pt(B(a,r,d),c) for a in angles(n)] for r,d,c in rings]
    for i,ring in enumerate(rings2):
        prev=rings2[i-1]
        for j in range(n):poly((prev[j-1],ring[j-1],ring[j],prev[j]),rings[i][2])
spin([(1,8,'iron'),(48,4,'dark'),(81,-6,'ink'),(88,-5,'bronze'),(90,-2,'gold'),(89,3,'gilt'),(87,5,'gold'),(83,5,'bronze'),(82,3,'gilt'),(81,1,'ink'),(75,dish(75),'iron'),(59,dish(59),'dark'),(39,dish(39),'iron'),(1,13,'ink')])
spin([(1,10,'iron'),(27,10,'bronze'),(26,15,'gold'),(23,17,'gilt'),(20,17,'bronze'),(19,20,'gold'),(16,24,'iron'),(9,29,'steel'),(1,30,'temper')],48)
rod([center+normal*9,center+normal*31,center+normal*35],[4,6,2],'gold',10)
for a in angles(24):
    R=76 if round(a*24/tau)%2==0 else 53
    def spike(r,w,d):return B(a,r,dish(r)+d)+w*(-u*sin(a)+v*cos(a))
    loft([[spike(r,-w,.15),spike(r,0,h),spike(r,w,.15),spike(r,0,-1)] for r,w,h in [(22,4,5),(32,4.2,4.2),(R-8,1.35,2),(R,.14,.7)]],('bronze','gilt','gold','bronze'),False)
    jewel(B(a,85,5),1.7,'gilt',6)
    if R==53:jewel(B(a,66,dish(66)),2.3,'gold',7)
rod([center+v*z-normal*d-V((28,-29,-17))*max(0,d/43) for z,d in [(-32,-5),(-28,34),(-16,43),(14,43),(27,35),(33,-4)]],[9,6,6,6,6,9],['bronze','iron','strap','oak','iron','bronze'],10)
finish('Shield','hand_l')
