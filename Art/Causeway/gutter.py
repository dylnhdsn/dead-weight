# A run of paired cast rails and grates. Split the boundary run at the centre of the channel.
section('Bronze sluices')
def mould(x0,x1,y,sgn,c):
    last=None
    for m,(dy,z,k) in enumerate([(13,1.01,.18),(13,3.02,.41),(15,4.22,.91),(17,4.22,.59),(18,3.68,.23),(25,3.68,.42),(26,4.18,.84),(29,4.18,.64),(31,3.1,.32),(31,1.01,.14)]):
        line=[flat(x,y+sgn*dy,z,c*k*R(.79,1.24)) for x in (x0,x1)]
        if last:
            if sgn==1:join(last,line,False)
            else:join(line,last,False)
        last=line
def stud(x,y,z,size,c):
    ring=[flat(x+cos(a*pi/3)*size,y+sin(a*pi/3)*size,z,c*(.42+.34*sin(a*pi/3))) for a in range(6)]
    fan(ring,flat(x,y,z+.53,c*1.36))
def fetter(x,y):
    # Forged double spear over the channel. Clipped brass cheeks leave a dark central eye.
    rings=[]
    for w,h,z,c in [(48,29,4.29,ink),(43,26,4.64,gold*.95),(34,20,4.69,iron),(25,16,4.73,iron*.62),(19,13,4.84,gold*1.17),(12,8,4.89,rust*.37)]:
        r=[flat(x+dx*w,y+dy*h,z,c*k) for dx,dy,k in ((1,0,.78),(.24,.45,.86),(0,1,1.25),(-.24,.45,1.11),(-1,0,.74),(-.24,-.45,.61),(0,-1,.54),(.24,-.45,.8))]
        if rings:join(rings[-1],r)
        rings.append(r)
    fan(r,flat(x,y,4.94,rust*.27))
    stud(x,y,4.98,5.3,gold*.95)
    for j in (-1,1):
        for i in (-1,1):stud(x+j*44,y+i*21,4.31,3.4,gold*.95)
for y in [-645,-215,215,645]:
    a=max(-645,y-13); b=min(645,y+13)
    for i in range(20):
        x=-600+i*60
        patch(x,x+60,a,b,1.56,V((23,35,35)),V((23,35,35)) if i==19 else V((32,43,42)))
        for s in [-1,1]:
            if abs(y+s*31)>645:continue
            c=pick([gold*.86,gold*.8,gold*.68,V((124,100,69))])
            mould(x+.32,x+59.68,y,s,c)
            for j in range(7):
                px=x+R(5,54)
                chip(px,y+s*R(17,25),4.21+.006*j,R(3,10),R(1,3),pick([gold*.71,moss,ink,gold*1.35]))
        for j in range(7):
            xx=x+R(6,53)
            chip(xx,R(a+1.2,b-2.4),1.65+.02*j,R(1,12),R(.6,2.2),pick([cold*.45,cold*.69,ink,cold*.39,gold*.9]))
        if i%5 in [0,4]:
            for j in range(4):
                xx=x+3+15*j
                patch(xx,xx+8,a,b,3.06,iron*.61,iron*1.6)
                patch(xx+6,xx+7.7,a,b,3.14,gold*.71,gold*.54)
        if i%5==2 and abs(y)<600:fetter(x+30,y)
