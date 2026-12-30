# Iron bloom, salt accretion, wet edge catches and limestone bloom below drain outlets.
section('Lime and verdigris')
def drip(x,z,d,w,h,c):
    bottom=face(x+R(-.32,.32)*w,z-h,d,c*.45)
    ridge=face(x+w*.29,z-h*.23,d,c*.76)
    top=face(x+w*.47,z,d,c*1.15)
    edge=face(x-w*.54,z,d,c)
    quad(bottom,ridge,top,edge)
def scum(x,z,d,w,h,base,n):
    for i in range(n):
        xx=x+R(-.5,.5)*w
        zz=z+R(-.5,.5)*h
        tint=pick([base,base*.74,base*.55,salt*.86,ink])
        drip(xx,zz,d+i*.005,R(.75,4.4),R(1,9),tint*R(.7,1.44))
for j in range(52):
    x=R(-589,589)
    c=pick([moss*.81,rust*.61,salt*.88,slate*.86])
    scum(x,R(-16,-7),644.2,17,6,c,14)
    if j%4==0:
        for i in range(9):
            drip(x+R(-7,7),-23,644.56+i*.023,R(1,3.2),R(5,27),c*R(.54,.93))
for x in [-265,265]:
    for j in range(17):
        a=pi*(j+.5)/17
        xx=x+171*cos(a);z=-243+187*sin(a)+12*(1-abs(cos(a)))**4
        c=pick([slate*.69,moss*.76,salt*.67,iron])
        scum(xx,z,591.5,24,21,c,32)
        for k in range(6):
            aa=a+R(-.079,.079)
            drip(x+191*cos(aa),-243+207*sin(aa)+12*(1-abs(cos(aa)))**4,595.5+k*.01,R(1,4),R(2,7),salt*R(.66,1.43))
    for j in range(-5,6):
        scum(x+23*j,-163,555,7,5,rust,5)
        scum(x+23*j,-250,555,7,5,rust,5)
for x in [-532,0,532]:
    for sg in [-1,1]:
        for j in range(8):
            xx=x+sg*R(30,46);z=R(-255,-46)
            scum(xx,z,607,13,22,moss*.67,21)
            drip(xx,z,607.36,R(1.3,4),R(16,63),pick([moss*.6,iron,rust*.69]))
        scum(x+sg*29,-34,612,55,12,salt*.83,28)
        scum(x+sg*31,-278,609,43,9,moss*.78,37)
        for j in range(11):
            drip(x+sg*R(3,19),R(-148,-60),615+j*.017,R(1,3),R(3,18),pick([rust,iron,gold*.6]))
    for i in range(17):
        a=tau*i/17
        scum(x+20*cos(a),-81+20*sin(a),633.2,4,4,rust*.92,4)
# Chips of gold rubbed off the edging, streaks of stratified slate.
section('Mineral veins')
for y in (-430,0,430):
    for i in range(95):
        x=R(-548,548);yy=y+R(-173,167)
        c=stone(x-offset,yy,pick([slate,salt,salt*1.35,iron,slate*1.37]))*.89
        length=R(3,10)
        for k in range(4):
            b=yy+R(-2.4,2.4)
            strip((x,yy),(x+length,b),R(.35,1.8),4.344+k*.005,c*R(.75,1.15),c*R(.72,1.22))
            x+=length;yy=b
    for sg in [-1,1]:
        for j in range(32):
            x=R(-583,583);yy=y+sg*R(174,194)
            for k in range(6):
                chip(x+R(-9,9),yy+R(-6,6),4.388+k*.006,R(1.3,9),R(.8,3.2),pick([moss*.77,iron,salt*.91,gold*.68,ink]))
