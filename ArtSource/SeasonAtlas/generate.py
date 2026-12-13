"""Offline static mesh and placement authoring. Run before author.build in the UE editor."""
from shapes import *
O=(0,0,0)
iron='2c203c';bronze='a85833';gilt='f6bd60';hot='ffc45b1';teal='27766d'
def axle(o,a,R,y=0):
    return plus(o,R*cos(a),y,R*sin(a))
def wheel(o,R,width,col,k=48,lo=0,hi=tau):
    for i in range(k):
        a=lo+(hi-lo)*i/k;b=lo+(hi-lo)*(i+1)/k
        tube(axle(o,a,R),axle(o,b,R),width,width,col,6,cap=False)
def beam(o,a,L,w,c):
    tube(o,axle(o,a,L),w,w,c,5)
def vines(o,L):
    p=o
    for i in range(8):
        q=plus(p,r(-7,7),r(-5,5),-L/8)
        tube(p,q,2,1,'375648',4,cap=False)
        leaf(q,i*3.23,r(12,28),-r(14,28),10,pick(['b1c554','6bab56','337754']))
        p=q
def bell(o,h,s=1):
    b=plus(o,z=-h)
    tube(o,b,2*s,2*s,bronze,6)
    lathe(b,[(z*s,R*s) for z,R in [(-56,1),(-22,19),(-15,30),(5,23),(12,18),(53,2)]],[gilt,bronze,hot,'fff3a41',gilt],8)
    tube(plus(b,z=-44*s),plus(b,z=-88*s),2*s,6*s,'c14431',5)
def spray(o,count,pal,scale=1):
    for i in range(count):
        leaf(o,2.4*i+r(-.3,.3),r(16,63)*scale,r(13,65)*scale,r(5,11)*scale,pick(pal))
def bank(pal,flowers):
    for i in range(19):
        o=(r(-145,145),r(-66,66),0)
        spray(o,12,pal,r(.5,1.4))
        for _ in range(3):
            q=P(o,r(0,tau),r(4,45),r(28,73))
            tube(o,q,1,.7,pal[0],3,cap=False)
            c=pick(flowers)
            for j in range(5):leaf(q,j*tau/5,13,7,6,c)
            orb(plus(q,z=5),4,4,4,hot,4,2)
def motes(name,pal,k=66):
    start(name)
    for i in range(k):
        p=(r(-650,650),r(-650,650),r(25,490))
        w=r(1.6,5.8)
        leaf(p,r(0,tau),w*2,r(-7,9),w,pick(pal)+'4')
    save()

# Broken sylvan reliquary, honey fungus and banks of poppies
fern=['245c50','47995c','a4c553','7bb942']
start('HearthOfTheGrove')
for side in [-1,1]:
    b=(side*403,0,0)
    lathe(b,[(-18,131),(41,117),(75,87),(92,95),(114,78),(361,64),(415,87),(428,96),(460,69)],['354956','567261',gilt,'504840','456361','919876',bronze,'acc164'],8)
    for j in range(11):
        a=j*2.401
        tip=P(b,a,r(115,230),-6)
        mid=P(b,a,95,r(70,134))
        tube(plus(b,z=r(160,365)),mid,17,31,'503431')
        tube(mid,tip,32,4,'78543c')
        spray(tip,10,fern)
    for j in range(3):curl(b,j*2,92,5,5,-24,370,28,'6e5134')
    for j in range(9):
        a=j*pi/18
        p=axle((0,0,420),a,403)
        q=axle((0,0,420),a+.166,403)
        p=(p[0]*side,0,p[2]);q=(q[0]*side,0,q[2])
        tube(p,q,70,69,pick(['5f766c','6a897c','788e7a']),8,pi/8)
        tube(p,add(p,mul(sub(q,p),.1)),72,72,bronze,8,pi/8)
        orb(plus(p,z=48),84,72,r(35,74),fern,8,4,.17)
        vines(plus(p,y=-65),r(64,253))
    bell((side*265,-51,689),157,1.42)
for rad,t in [(317,6),(306,3)]:
    wheel((0,-36,425),rad,t,gilt,36,0,pi)
for a in [0,pi]:
    for j in range(5):leaf((0,-55,830),a+.13*j,144+j*31,238-37*j,32,'d69a38')
gem=(0,-64,683)
wheel(gem,104,10,bronze);wheel(gem,93,3,hot)
facet(plus(gem,z=-92),plus(gem,z=93),55,hot,'fff9bb1')
save()
start('Amanita')
for i in range(9):
    p=P(O,i*2.45,i*13);s=1.3-i*.126
    lathe(p,[(z*s,R*s) for z,R in [(-8,17),(41,13),(72,6),(87,17),(89,58),(100,64),(132,48),(151,18),(153,5)]],['b98566','edcf91','ffe696','ffe4a21','e5944e','ab3b26','e75629','f48137'],10)
    for j in range(9):orb(P(p,j*2.39,(29+14*(j%2))*s,(146-11*(j%2))*s),7*s,8*s,4*s,'fff3bc',5,3)
    spray(p,12,fern)
save()
start('Poppies')
bank(fern,['ffc433','ff7f18','ef4e29','ffdfa4']);save()
start('HoneyBeacon')
lathe(O,[(-15,79),(25,65),(38,42),(162,23),(179,55),(192,56),(270,32),(273,61),(324,15),(380,1)],['485e51',bronze,'374841',gilt,iron,'ffb62e1',bronze,'487461',gilt],6)
for j in range(6):
    a=j*tau/6;tube(P(O,a,56,185),P(O,a,31,273),4,4,bronze)
    vines(P(O,a,59,275),r(51,134))
    spray(P(O,a,63),8,fern)
save()
motes('Fireflies',['fff597','d7fe70','ffa534'])

# Glacial chimes, floes, and frosted larches
ice=['3e83b4','63cdda','bddcfe','8b91ee','d7ffff']
start('PrismShoal')
for i in range(18):
    a=i*2.405;s=1.4/(1+i*.24);p=P(O,a,i*7,-22);q=P(p,a,r(24,148),r(230,384)*s)
    facet(p,q,54*s+11,pick(ice),'eaffff1',.69)
    facet(p,add(p,mul(sub(q,p),.95)),27*s,'518ecf','d2ffff1')
    orb(P(O,a,r(74,160)),r(32,67),41,19,ice,6,3,.12)
save()
start('GlacierLyre')
for s in (-1,1):
    for j in range(6):
        b=(s*(326+j*61),r(-54,73),-49)
        t=plus(b,s*r(46,193),0,954-103*j)
        facet(b,t,108-j*7,pick(ice),'cfffff1',.79)
        facet(plus(b,y=-44),plus(t,y=-30,z=-80),62,'7389de','a0faff',.7)
    for j in range(11):
        a=.13*j
        p=(s*345*cos(a),-80,367+340*sin(a))
        facet(plus(p,z=9),plus(p,s*r(12,45),0,r(80,206)),32,'8acdf1','e6ffff')
        if j%2==0:
            q=plus(p,z=-r(80,180))
            tube(p,q,1,1,'b7fbff1',4)
            facet(q,plus(q,z=-70),16,'73bcfe','f8ffff1')
for R,w,c in [(346,24,'73cbe8'),(321,7,'dfffff1'),(303,4,'598ad2')]:
    wheel((0,-80,367),R,w,c,38,0,pi)
hub=(0,-116,531)
for i in range(6):
    a=i*pi/3
    beam(hub,a,152,7,'deffff1')
    for s in [-1,1]:beam(axle(hub,a,80),a+s*.84,56,6,'ddffff1')
wheel(hub,54,6,'c9ffff');save()
start('Larch')
tube(O,(0,0,666),37,6,'3a445d')
for j in range(8):
    R=228-23*j
    for i in range(11):
        a=j+i*tau/11
        b=(0,0,252+63*j)
        q=P(b,a,R*r(.8,1.15),-134)
        facet(b,q,R*.341,'236785','5887b3',.76)
        facet(plus(b,z=42),plus(q,z=15),R*.375,'b4d3f7','f7fffb',.67)
save()
start('Fissures')
for i in range(7):
    a=r(0,tau);p=P(O,a,18,2)
    for j in range(6):
        q=P(p,a+r(-.53,.53),r(22,104))
        ribbon([p,q],10-j*1.4,'347096')
        ribbon([plus(p,z=.36),plus(q,z=.36)],5-.75*j,'91ebff1')
        if j%2:ribbon([p,P(p,a+1,67)],2,'dcffff')
        p=q
save()
motes('Powder',['fcffff','b0defe','fcffff'],127)

# Bamboo festival with suspended tanzaku
jade=['216550','4c934e','89aa58','c6da75']
def wishcord(a,b,sag):
    pts=droop(a,b,sag,4,'b0844c',24)
    for j,p in enumerate(pts[1::2]):
        if j%4==1:
            tube(p,plus(p,z=-30),1,1,gilt)
            lamp(plus(p,z=-65),1.1)
        else:
            q=plus(p,r(-10,10),-12,-24)
            tube(p,q,1,1,gilt)
            w=r(9,14)
            t=plus(q,r(-29,29),r(-30,25),-r(56,127))
            f([plus(q,x=w),plus(q,x=-w),plus(t,x=-w),plus(t,x=w)],pick(['f3d7ae','f05341','31bec1','ffee6a','e57888']))
            tube(q,add(q,mul(sub(t,q),.6)),1,1,iron,4)
start('JadeMoon')
for R,w,c in [(413,39,iron),(432,9,bronze),(382,17,teal),(362,4,hot),(478,12,gilt)]:
    wheel((0,0,395),R,w,c,64)
for i in range(36):
    a=tau*i/36
    q=axle((0,0,395),a,442)
    beam(q,a+.78,57,6,teal);beam(q,a-.78,57,6,teal)
for s in (-1,1):
    o=(s*391,0,0)
    lathe(o,[(-18,109),(58,93),(76,76),(320,51),(341,77),(361,78),(386,56),(456,33)],['394953','84a59a','296c62',gilt,iron,teal,gilt],8)
    lamp(plus(o,-75*s,-85,303),1.5)
    spray(o,35,jade,2.9)
for j in range(3):
    for i in range(-15,16):
        z=841+26*j+i*i*.41
        box((i*39,0,z),40,187-45*j,27,[iron,teal,'315051'][j])
        box((i*39,-91+22*j,z),42,4,6,gilt)
for s in (-1,1):
    bell((s*546,-30,916),203,1.56)
    tube((s*358,-35,687),(s*493,-35,843),14,14,bronze)
wishcord((-385,-100,786),(385,-100,786),78)
save()
start('WishGrove')
for i in range(6):
    a=2.4*i;p=P(O,a,19*i,-12);step=r(62,105)
    for j in range(8):
        q=P(p,a,6+i*3,step)
        tube(p,q,15-i,14-i,pick(jade[:3]),7)
        tube(q,plus(q,z=6),17-i,17-i,'afd081',7)
        if j>=3:
            branch=P(q,a+j*2.51,r(84,160),69)
            tube(q,branch,4,1,jade[0],4)
            for k in range(16):leaf(branch,a+j*2.51+r(-1.6,1.6),r(38,132),r(-62,36),r(6,12),pick(jade))
        p=q
    spray(P(O,a,85),15,jade,1.9)
wishcord((-163,-75,400),(164,-97,482),40);save()
start('RiverLantern')
for i in range(5):
    p=P(O,i*2.4,27*i);H=214-i*35
    lathe(p,[(-7,34),(H-45,24),(H-36,25),(H,25),(H+7,24)],['236159',bronze,'ffdb891','3f9077'],8)
    band(plus(p,z=H+8),7,23,'fff59f1',8)
    spray(p,12,jade)
save()
start('Iris')
bank(jade,['bc80ef','9271ff','e2e6ff','9667d6']);save()
motes('Swallows',['81e692','e6d884','95e0b4'])

# Observatory mechanism, clockwork inlaid in the terrace
def gear(o,R,N,face=False):
    for rad,w,col in [(1.,.061,bronze),(.951,.014,hot),(.894,.04,iron),(.871,.012,gilt),(.21,.06,gilt)]:
        wheel(o,R*rad,w*R,col,2*N)
    for i in range(N):
        a=tau*i/N
        tube(axle(o,a,R*1.03),axle(o,a,R*1.14),R*1.1/N,R*1.02/N,gilt,4,pi/4)
        if i%4==0:
            tube(axle(o,a,R*.17),axle(o,a,R*.91),R*.051,R*.027,bronze,6)
            orb(axle(o,a,.88*R,-R*.04),R*.037,R*.025,R*.037,hot,6,3)
    if face:
        for j in range(60):
            a=j*pi/30
            beam(axle(o,a,.83*R,-32),a+pi,(.143 if j%5==0 else .052)*R,7 if j%5==0 else 3,'ffce791' if j%5==0 else gilt)
        for a,L in [(2.6,242),(.74,315)]:
            facet(axle(o,a,-102,-59),axle(o,a,L,-59),26,'dc3436',hot,.23)
        orb(plus(o,y=-78),39,27,39,hot)
    else:tube(plus(o,y=-22),plus(o,y=22),R*.18,R*.18,iron,12)
start('Horologium')
gear((0,0,517),406,48,True)
for s in [-1,1]:
    b=(s*460,0,0)
    lathe(b,[(-31,137),(58,132),(76,82),(411,54),(436,68),(519,45),(690,5)],[iron,gilt,'5a2638',bronze,iron,gilt],8)
    gear(plus(b,-72*s,-107,238),171,24)
    gear(plus(b,104*s,-105,435),84,16)
    droop(plus(b,0,0,518),(0,0,926),158,5,gilt)
    bell(plus(b,0,-103,594),166)
save()
start('Escapement')
gear((0,0,125),183,24)
gear((216,-18,94),83,16)
for i in range(9):orb((r(-153,195),r(-65,55),-4),56,40,r(25,68),[iron,bronze,'5a3542'],6,3)
save()
start('Pennant')
lathe(O,[(-12,66),(45,46),(66,16),(486,9),(508,29),(583,2)],[iron,bronze,iron,gilt,hot],8)
tube((-95,0,462),(96,0,462),9,9,gilt)
for i in range(15):
    p=(-80,i**1.48,461-i*21)
    q=(-80,(i+1)**1.48,440-i*21)
    for x,w,c in [(0,160,'a31035'),(5,5,gilt),(150,5,gilt),(65 if i<7 else 58+(i-7)*2,18,'db3442')]:
        f([plus(p,x,-1,0),plus(p,x+w,-1,0),plus(q,x+w,-1,0),plus(q,x,-1,0)] if not x else [plus(p,x,-3,0),plus(p,x+w,-3,0),plus(q,x+w,-3,0),plus(q,x,-3,0)],c)
for i in [-1,1]:
    bell((91*i,0,460),87,.57)
    f([(-80*i,58,146),(0,58,146),(-80*i,94,61)],'bd1037')
wheel((0,-12,331),44,4,hot,20)
beam((0,-13,331),.75,32,4,gilt);beam((0,-13,331),2.4,35,4,gilt)
save()
start('Roses')
bank(['163749','1e5547','4f6352'],['ef2243','ff4a41','c40a2a','ff99a4']);save()
motes('Embers',['ffc861','ff6a43','f02f54'])

def mosaic(name,c,style):
    start(name)
    for R,w in [(166,4),(192,1),(426,3),(472,8),(493,2)]:band(O,R,R+w,c,96)
    count=[9,6,8,12][style]
    for i in range(count):
        a=tau*i/count
        if style==0:
            for s in [1,-1]:
                ribbon([P(O,a+s*.219*sin(t*pi/22),194+228*t/22) for t in range(23)],5,c)
            leaf(P(O,a,266),a,90,.1,24,c)
        elif style==1:
            ribbon([P(O,a,118),P(O,a,412)],7,c)
            for t in [245,300]:
                for s in [-1,1]:ribbon([P(O,a,t),P(O,a+s*.221,t+72)],6,c)
        elif style==2:
            for j in range(3):band(P(O,a,257),117+j*21,121+j*21,c,30,a-1.19,a+1.19)
        else:
            for j in range(5):
                t=a+j*tau/60
                ribbon([P(O,t,274 if not j else 374),P(O,t,414)],13 if not j else 6,c)
        band(O,438,460,c,9,a+.04,a+tau/count-.04)
    save()
for i,(name,color) in enumerate([('SunDial','c99844'),('Rime','bbf6ff'),('Waves','58b791'),('Brass','e39649')]):
    mosaic(name,color,i)

# Root each group to the walkable surface. Spacing is measured in world units.

# Feature pieces with asymmetrical silhouettes, scaled for the game camera.
seed=rnd.getstate()
start('GoldenBough')
trunk=[(0,0,-42),(-37,-20,186),(58,-37,380),(77,0,577),(-33,20,816),(-102,97,1132)]
for j,(a,b) in enumerate(zip(trunk,trunk[1:])):
    tube(a,b,185-j*31,154-j*31,'634036',11)
    for i in range(11):
        t=tau*i/11+j*.17
        tube(P(a,t,178-j*31),P(b,t+.17,149-j*31),32-j*5,27-j*5,pick(['593335','724237','906342']),5)
for i in range(17):
    a=i*2.4
    p=P(O,a,r(146,254),87);q=P(O,a,r(258,435),-21)
    tube(P(trunk[1],a,112),p,48,65,'512939',6);tube(p,q,65,12,'654033')
    spray(q,12,fern,1.4)
    b=P(trunk[2],a,139,r(-170,95))
    lathe(b,[(0,39),(13,70),(20,79),(32,72),(42,35)],['a96238','fff6a31','fa8d24','d45122'],7)
for i in range(11):
    a=2.4*i
    b=trunk[2+(i%3)]
    p=P(b,a,r(216,371),r(82,187))
    t=P(p,a-.2,r(115,228),r(80,184))
    tube(b,p,80,34,'644133');tube(p,t,43,17,'493331')
    if i%2==0:bell(t,r(190,337),1.35)
    for k in range(5):
        b=P(t,k*2.4,125,r(-48,152))
        pal=pick([['cf5a1e','f58d29','ffc143'],['e6a72b','f1cb46','ffe781'],['a88725','cfb929','efe26c']])
        orb(b,r(103,216),r(150,234),r(65,166),pal,9,5,.18)
        vines(b,r(173,359))
        for j in range(20):
            v=r(0,tau)
            leaf(P(b,v,173,r(-83,79)),v,56,29,27,pick(pal))
save()
start('Icefall')
for j in range(23):
    a=j*2.397
    x=r(-320,297)
    p=(x,r(-131,141),-33)
    q=plus(p,x*.76,r(-126,141),r(671,1604)*(1.-.0025*abs(x)))
    facet(p,q,r(57,144),pick(['588adc','395c98','7eaee9','44a6c8']),pick(['c6fffc','70ffe51','95c0ff']),.74)
    facet(plus(p,y=-68),plus(q,y=-25),22,'5bc6e3','afffff1',.4)
    orb(plus(p,z=15),r(82,184),145,76,ice,7,4,.15)
for j in range(6):
    a=j*pi/3
    center=(57,-194,450)
    beam(center,a,211,7,'b5ffff1')
    for s in [-1,1]:
        beam(axle(center,a,128),a+s*.84,75,6,'ddffff1')
        beam(axle(center,a,83),a+s*.84,42,5,'bbdeff1')
wheel(center,91,4,'caefff1');save()
start('MilkyWay')
for s in [-1,1]:
    p=(s*571,0,0)
    lathe(p,[(-7,39),(75,25),(494,13),(531,25),(563,4)],[iron,teal,gilt,bronze],8)
    lamp(plus(p,z=598),1.21)
    spray(p,18,jade,1.5)
wishcord((-571,0,489),(571,0,489),136)
pts=droop((-571,0,540),(571,0,540),63,3,gilt,18)
for q in pts[1::2]:bell(q,50,.59)
save()
start('Regulator')
lathe(O,[(-14,137),(74,136),(105,94),(719,63),(766,93),(799,112),(864,51),(955,5)],[iron,bronze,'64233a',gilt,iron,bronze,hot],8)
for s in [-1,1]:
    p=(s*59,-79,730)
    tube(p,(s*31,-124,288),5,5,gilt)
gear((0,-156,232),125,20)
for h in [107,147,662,702]:
    lathe((0,0,h),[(0,94),(13,94),(19,90)],gilt,10)
save()
rnd.setstate(seed)

centers={"Forest":[165,80,100],"SakuraShrine":[120,3068,170],"MistyIceLake":[120,2676,497],"MoonBamboo":[-6348,-4242,162],"ScarletClock":[120,4266,170]}
families={
 'Forest':('HearthOfTheGrove','HoneyBeacon','Amanita','Poppies','Fireflies','SunDial'),
 'MistyIceLake':('GlacierLyre','Larch','PrismShoal','Fissures','Powder','Rime'),
 'MoonBamboo':('JadeMoon','WishGrove','RiverLantern','Iris','Swallows','Waves'),
 'ScarletClock':('Horologium','Pennant','Escapement','Roses','Embers','Brass')}
for theme,(cx,cy,h) in centers.items():
    placed.clear()
    grid=json.loads((here/'Terrain'/(theme+'_Day_grid.json')).read_text())
    def height(x,y):
        col,row=round(x/250)+66,round(y/250)+60
        if 0<=col<len(grid[0]) and 0<=row<len(grid):
            z=grid[row][col]
            if z!=None and abs(z-h)<60:return z
    def sit(name,x,y,sc=1,yaw=-45,dz=-3):
        z=height(x,y)
        if z==None:return False
        place(name,x,y,z+dz,yaw,sc)
        return True
    def line(name,u,v,sc=1,yaw=-45,dz=-3):
        return sit(name,cx+(v+u)*.7071,cy+(v-u)*.7071,sc,yaw,dz)
    if theme=='SakuraShrine':
        placed.extend(json.loads((here.parent/'HanamiStudy/HanamiGeo/layout.json').read_text()))
        for j in [-1,1]:
            line('StoneBeacon',j*802,325,1.05)
            line('AzaleaBorder',j*940,250,.84,-97)
            line('AsterBank',j*765,247,.75,16)
            line('Wagasa',j*1270,-74,.84)
            line('PetalPaving',j*570,350,.76,19,4)
            line('DriftingPetals',j*663,93,.78)
        line('InlaidCrest',0,25,.66,-45,5)
    else:
        arch,tall,small,banklet,drift,crest=families[theme]
        isIce=theme=='MistyIceLake'
        if isIce:
            line('Icefall',-794,1387,1.14,-32)
            line('Icefall',1170,2030,.65,-27)
            line('Larch',-1596,1277,.96)
            line('Larch',-1316,1211,.72)
            line('Larch',1493,1832,.88)
            line('PrismShoal',874,1487,1.62)
        elif theme=='Forest':
            line('GoldenBough',-1000,968,1.16,-15)
            line('GoldenBough',1630,2211,.88,30)
            line(arch,480,1770,.88,-52)
            for j in range(9):
                line('Poppies',-1360+j*113,671-j*21+sin(j)*93,.86+j*.07,15*j)
        elif theme=='MoonBamboo':
            line(arch,58,1453,1.12)
            line('MilkyWay',-1262,1043,1.04,-18)
            line('MilkyWay',1667,648,.95,-96)
            line('WishGrove',1369,870,.8,-72)
        else:
            line(arch,-30,1560,1.23)
            for j in [-1,1]:
                line('Regulator',j*1001,1665,1.25)
                line('Regulator',j*1380,1827,.75)
                line('Escapement',j*1033,1311,1.17,-45-j*27)
        line(crest,0,47,.91,-45,4)
        for j in [-1,1]:
            line(tall,j*1190,548+j*156,1.04-j*.22)
            line(tall,j*1726,1250+j*232,.77+j*.12)
            line(small,j*775,326-j*121,.77+j*.19)
            line(small,j*681,1155-j*81,1.13-j*.29)
            line(banklet,j*673,260,.9,-106,3 if isIce else -2)
            line(banklet,j*981,439,1.22,-83,3 if isIce else -2)
            line(banklet,j*635,1072,1.36,-22,3 if isIce else -2)
            line(banklet,j*842,-334,.88,21,3 if isIce else -2)
            line(drift,j*613,368)
            line(drift,j*1229,1370)
        # Choose dispersed secondary landmarks and break up the periphery with banks.
        points=[]
        sites=[(250*(i-66),250*(j-60)) for j,row in enumerate(grid) for i,z in enumerate(row) if z!=None and abs(z-h)<47 and abs(i-66)<(37 if theme=='Forest' else 54) and abs(j-60)<(37 if theme=='Forest' else 54)]
        rnd.shuffle(sites)
        for x,y in sites:
            if math.hypot(x-cx,y-cy)<1940 or any(math.hypot(x-X,y-Y)<(1390 if theme=='Forest' else 1130) for X,Y in points):continue
            yaw=pick([-45,45,0,90])+r(-13,13)
            a=radians(yaw)
            sc=r(.72,1.23)
            if len(points)<4 and math.hypot(x-cx,y-cy)>3600 and all(height(x+d*cos(a),y+d*sin(a))!=None for d in [-500,500]):
                sit(arch,x,y,sc,yaw)
                for s in (-1,1):
                    sit(tall,x+s*728*cos(a),y+s*728*sin(a),sc*.86,yaw)
                    sit(small,x+s*426*cos(a)+167*sin(a),y+s*426*sin(a)-167*cos(a),sc*.98,yaw)
            else:
                if len(points)%6==1:
                    icon={'Forest':'GoldenBough','MistyIceLake':'Icefall','MoonBamboo':'MilkyWay','ScarletClock':'Regulator'}[theme]
                    sit(icon,x,y,sc*.87,yaw)
                elif r(0,1)<.56:sit(tall,x,y,sc,yaw)
                if r(0,1)<.81:sit(small,x+156*cos(a),y+156*sin(a),sc*r(.53,1.16),yaw)
                for j in range(rnd.randint(1,3)):
                    ang=a+j*r(1.2,2.2)
                    sit(banklet,x+240*cos(ang),y+240*sin(ang),r(.67,1.23),yaw+90,3 if isIce else -3)
            if r(0,1)<.68:sit(drift,x,y,sc,yaw)
            points.append((x,y))
            if len(points)>=81:break
    print(theme,len(placed),placed[0])
    (here/(theme+'.json')).write_text(json.dumps(placed,indent=None))