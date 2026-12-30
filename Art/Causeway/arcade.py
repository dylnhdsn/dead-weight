# The Sluice of Tithes. View-space carving planes run in X, Z, relief towards -Y.
section('Lock chambers')
slate=V((51,52,48)); salt=V((86,84,72)); black=V((9,15,16))
def face(x,z,d,c):return v((x,-d,z),c)
def board(l,r,lo,hi,d,c,t):
    quad(face(l,lo,d,c),face(r,lo,d,c),face(r,hi,d,t),face(l,hi,d,t))
def stonefront(loop,d,c,width=2,shadow=8):
    o=sum((V(p) for p in loop),V((0,0)))/len(loop)
    back=[];ridge=[];lip=[]
    for x,z in loop:
        a=V((x,z));u=(o-a).normalized();p=a+u*R(.35,1.16)
        h=.5+.49*(z>o.y)
        back.append(face(*p,d-shadow,c*.27))
        ridge.append(face(*p,d-2.6,c*h*R(.43,.74)))
        q=p+u*width*R(.76,1.2)
        lip.append(face(*q,d,c*R(.72,1.31)*(.53+.59*h)))
    join(back,ridge);join(ridge,lip);fan(lip,face(*o,d+.32,c*R(.8,1.12)))
def brick(l,r,lo,hi,d,c):
    a=min(7,(hi-lo)*.19,(r-l)*.13)
    stonefront([(l+a,lo),(r-a*.6,lo),(r,lo+a),(r,hi-a),(r-a,hi),(l+a,hi),(l,hi-a*.6),(l,lo+a)],d,c,a*.82)
def rivet(x,z,d,r,c,n=8):
    l=[face(x+cos(t*tau/n)*r,z+sin(t*tau/n)*r,d,c*(.55+.37*sin(t*tau/n))) for t in range(n)]
    fan(l,face(x,z,d+3,c*1.38))
board(-600,600,-333,1,536,black*.4,black*.87)
for x in [-265,265]:
    # Solid iron grille, seen through the splayed reveals.
    for k in range(-6,7):
        u=x+23*k
        top=-246+179*sqrt(1-(k/7)**2)
        board(u-4,u+4,-331,top,548,black*.75,iron*.73)
        board(u+2,u+4,-320,top,549,slate*.43,rust*.91)
    for h in [-255,-168]:
        board(x-171,x+171,h-6,h+6,553,ink,rust*.49)
        board(x-165,x+165,h+5,h+7,554,iron*.8,slate)
        for k in range(-5,6):rivet(x+23*k,h,556,3,salt*.49,6)
    def arch(a,r):
        return (x+(151+r)*cos(a),-243+(167+r)*sin(a)+12*(1-abs(cos(a)))**4)
    for k in range(17):
        a=k*pi/17;b=(k+1)*pi/17
        p,q=arch(a,0),arch(b,0);t,u=arch(a,40),arch(b,40)
        quad(face(*p,536,black),face(*p,579,iron*.62),face(*q,579,black*1.34),face(*q,536,black*.63))
        quad(face(*t,572,ink),face(t[0],-13,572,ink),face(u[0],-13,572,ink),face(*u,572,ink))
        stonefront([p,t,u,q],589+R(-2,2),slate*R(.85,1.19),5,17)
        stonefront([arch(a,-6),arch(a,1),arch(b,1),arch(b,-6)],593,salt*.76,2)
        stonefront([arch(a,39),arch(a,46),arch(b,46),arch(b,39)],595,salt*.88,2)
        if k<6 or k>10:
            # Coursed spandrel filling between the arch extrados and cornice.
            p0,q0=arch(a,46),arch(b,46)
            for j in range(3):
                def stonept(pair,i):return (pair[0],pair[1]+(-16-pair[1])*i/3)
                stonefront([stonept(p0,j),stonept(p0,j+1),stonept(q0,j+1),stonept(q0,j)],580,slate*R(.6,.86),2)
    for s in (-1,1):
        left=x+151*s
        l,r=sorted([left,left+46*s])
        board(l,r,-333,-242,577,ink,ink)
        for k in range(2):brick(l,r,-333+k*45,-288+k*45,590,slate*.85)
        l,r=sorted([x+s*197,x+s*265])
        board(l,r,-333,-2,574,ink,ink)
        for k in range(7):brick(l,r,-333+45*k,-288+45*k,581,slate*R(.61,.91))
    stonefront([(x-10,-93),(x+10,-93),(x+24,-25),(x-24,-25)],599,salt,4,19)
    stonefront([(x,-87),(x+11,-48),(x,-33),(x-11,-48)],603,rust,3)
    rivet(x,-53,604,6,gold*.76)
section('Cornice and pier irons')
for l,r in [(-600,-523),(523,600)]:board(l,r,-333,0,578,ink,slate*.53)
for x in [-532,0,532]:
    for j in range(6):
        z=-332+j*50
        brick(x-52,x+52,z,z+50,599,slate*R(.82,1.16))
        for s in [-1,1]:brick(x+s*40-8,x+s*40+8,z,z+50,606,salt*.7)
    brick(x-62,x+62,-49,-24,611,salt*.81)
    brick(x-58,x+58,-301,-274,608,slate*.92)
    stonefront([(x,-198),(x+26,-151),(x+26,-48),(x-26,-48),(x-26,-151)],611,iron,6,14)
    stonefront([(x,-179),(x+14,-145),(x+14,-51),(x-14,-51),(x-14,-145)],614,rust*.84,4)
    for j in [-148,-96,-61]:rivet(x,j,617,6,gold*.69)
    # Front-facing mooring ring
    def torus(x,z,r,t,d):
        rings=[]
        for j in range(16):
            a=tau*j/16
            rings.append([face(x+cos(a)*(r+t*cos(b)),z+sin(a)*(r+t*cos(b)),d+t*sin(b),rust*(.7+.39*sin(a)*cos(b)+.16*sin(b))*R(.78,1.22)) for b in [tau*k/6 for k in range(6)]])
        for i in range(len(rings)):join(rings[i],rings[i-1])
    torus(x,-81,20,5,628)
    rivet(x,-61,633,10,gold*.83)
board(-600,600,-30,1,618,ink,ink*.63)
for k in range(12):
    x=-600+k*100
    brick(x,x+100,-27,1.1,643,slate*R(.81,1.16))
    board(x+.5,x+99.5,-6,-4,644,gold*.43,gold*.73)
    brick(x,x+100,-36,-27,619,salt*.64)
    for j in range(15):
        xx=x+R(2,98);z=R(-24,-7);w=R(.5,2)
        c=pick([slate,ink,moss*.65,rust,salt*.74])
        tri(face(xx-w,z,644,c),face(xx+w,z,644,c*.74),face(xx,z-R(2,11),644,c*.48))
section('Load chains')
def chain(a,b,sag,count):
    def pivot(t):return V((a+(b-a)*t,-627,-76-4*t*(1-t)*sag))
    for i in range(count):
        o=pivot((i+.5)/count)
        delta=pivot((i+1)/count)-pivot(i/count); u=delta.normalized()
        theta=R(-.23,.23)+(.99 if i%2 else -.26)
        w=V((-u.z,0,u.x))*cos(theta)+V((0,1,0))*sin(theta)
        normal=u.cross(w);rings=[]
        for j in range(10):
            a0=j*tau/10
            p=o+u*cos(a0)*(delta.length*.71)+w*sin(a0)*7.3
            side=(u*cos(a0)+w*sin(a0)*1.64).normalized()
            ring=[]
            for k in range(5):
                angle=tau*k/5
                N=side*cos(angle)+normal*sin(angle)
                c=pick([rust*.86,V((69,57,50)),V((69,63,57))])*(.7+.52*N.z+.13*N.y)*R(.78,1.15)+cold*max(0,N.z*.78-N.y*.62)**6*.44
                ring.append(v(p+N*3.05,c))
            rings.append(ring)
        for j in range(10):join(rings[j],rings[j-1])
chain(-513,-19,90,23);chain(19,513,74,23)
