"""Build the weathered central gate and the lighter outer ring mesh in UE centimetres."""
import random
import sys
from math import cos, sin, tau, pi
from pathlib import Path

here = Path(__file__).resolve().parent
sys.path.insert(0, str(here.parent / 'SeasonAtlas'))
import shapes as m
from shapes import box, tube, plus, f, shade, norm

# The atlas exporter stores a flat paint colour and an element id per face in UV0.
ink='25243c2'
roof='3130462'
black='2520312'
red='cb4726'
rust='a52e21'
sun='ed6831'
shadow='6e2629'
brass='e399431'
ochre='a75e301'
gold='ffc86a1'
paper='ffefcb5'
rng=random.Random(2315)

def roof_lift(y):
    v=abs(y)/11800
    return 174*v*v + 988*v**5

def plank(span,bottom,top,half_a,half_b,c1,c2,segments):
    def profile(y):
        z=roof_lift(y)
        return [(-half_a,y,z+bottom),(half_a,y,z+bottom),(half_b,y,z+top),(-half_b,y,z+top)]
    a=profile(-span)
    f(a,c2)
    for k in range(segments):
        y=span*(2*(k+1)/segments-1)
        b=profile(y)
        for j,col in enumerate((c2,c1,shade(c1,1.18),c1)):
            t=(j+1)%4
            f([a[j],b[j],b[t],a[t]],col)
        a=b
    f(a[::-1],c2)

def column(sign,hero):
    # The central posts run straight into the lake. Only the ring has foot sleeves.
    def center(z):return (0,sign*(8630-.079*z),z)
    sides=32 if hero else 14
    def drum(z,z2,r,r2,color):
        tube(center(z),center(z2),r,r2,color,sides,cap=False)
    for lo,hi in ((0,1800),(1800,3400),(3400,10040)):
        drum(lo,hi,731-164*lo/10040,731-164*hi/10040,red)
    if not hero:
        drum(0,1600,763,746,black)
        drum(0,298,827,825,ink)
        drum(298,355,836,823,ochre)
        drum(355,454,817,764,black)
        drum(1490,1600,781,781,ochre)
        drum(1600,1690,806,772,ink)
        drum(1690,1726,773,754,brass)
    drum(6600,6735,676,688,shadow)
    drum(6735,6814,675,677,ochre)
    drum(7870,7950,638,644,brass)
    drum(9250,9390,686,688,shadow)
    drum(9390,9490,725,746,brass)
    drum(9490,9660,842,852,black)
    box(center(9670),1690,1790,160,shadow)
    if not hero:return
    # Broken longitudinal strips of faded paint, set into the facets of the cedar.
    for j in range(sides):
        angle=pi/2+tau*j/sides
        for _ in range(3):
            a=rng.uniform(1850,8600)
            b=min(9250,a+rng.uniform(500,3000))
            def surface(z,t):
                r=731-164*z/10040
                x=(1-t)*cos(angle)+t*cos(angle+tau/sides)
                y=(1-t)*sin(angle)+t*sin(angle+tau/sides)
                return plus(center(z),x*(r+2),y*(r+2))
            t=rng.uniform(.08,.76)
            f([surface(a,t),surface(a+150,t+.12),surface(b,t+.045),surface(b-120,t+.01)],rng.choice(['d4522b','ad3928','b53921']))
    # Upper collar studs.
    for j in range(16):
        a=j*tau/16
        tube(plus(center(9305),cos(a)*690,sin(a)*690),plus(center(9305),cos(a)*718,sin(a)*718),25,19,gold,7)
    for i in range(5):
        z=6840+i*68
        drum(z,z+62,675,682,['af683b4','df9b504'][i%2])

def seal(hero):
    # A double-sided copper tablet with a radial plum blossom in relief.
    box((0,0,8670),598,1430,2140,rust)
    for side in (-1,1):
        for x,y,z,c in [(310,1510,1950,shadow),(356,1390,1870,brass),(386,1270,1750,ink),(409,1130,1570,ochre),(425,1060,1490,black)]:
            box((side*x,0,8680),54,y,z,c)
        if not hero:continue
        for r,x,c in ((455,455,brass),(416,469,ink),(340,479,ochre),(282,493,black),(131,529,gold)):
            tube((side*x,0,8690),(side*(x+19),0,8690),r,r,c,28)
        for j in range(8):
            a=tau*j/8+pi/8
            def pt(r,t):return (side*526,r*cos(t),8690+r*sin(t))
            f([pt(119,a),pt(260,a+.28),pt(389,a),pt(260,a-.28)],gold)
        for z in (8065,9300):
            box((side*478,0,z),45,630,40,brass)

def braid(hero):
    # Shimenawa hangs clear of the arena, with alternating paper folds and hemp.
    def line(t):
        return (-452-502*(1-t*t),7990*t,6970-2140*(1-t*t))
    if not hero:
        for j in range(20):
            tube(line(j/10-1),line((j+1)/10-1),86,86,'ac67384',6,cap=False)
        return
    for j,c in enumerate(['c3894c4','9356314','f7bd694']):
        def strand(t):
            angle=pi*21*t+j*tau/3
            return plus(line(t),cos(angle)*46,0,sin(angle)*46)
        for i in range(240):
            tube(strand(i/120-1),strand((i+1)/120-1),60,60,c,6,cap=False)
    for j in range(-4,5):
        p=line(j*.201)
        tube(plus(p,z=75),plus(p,z=-145),68,69,ochre,8)
        if j%2==0:
            o=plus(p,-58,0,-122)
            for k in range(4):
                t=1 if k%2==0 else -1
                q=plus(o,37*t,119*t+24,-164)
                f([plus(o,y=-90),plus(o,y=90),plus(q,y=90),plus(q,y=-90)],paper if t==1 else 'c7bec55')
                o=q
        else:
            tube(plus(p,z=-143),plus(p,z=-459),55,119,'d691404',10)
            tube(plus(p,z=-165),plus(p,z=-224),82,86,gold,10)

def ivy(o,length,drift):
    # Uneven trailing shoots. Fold each leaf along its vein.
    old=o
    steps=max(2,int(length/75))
    for i in range(1,steps+1):
        s=i/steps
        q=plus(o,37*sin(4*s),s*drift+sin(8*s)*55,-s*length)
        tube(old,q,15,11,'4f49313',5,cap=False)
        for sign in (-1,1):
            size=rng.uniform(.54,1.21)*(1-.47*s)
            tip=plus(q,-75,sign*154*size,-142*size)
            middle=plus(q,-45,sign*96*size,-62*size)
            c=rng.choice(['8290433','7885433','4b69453','697a393','94964a3'])
            for k in (-1,1):
                wing=plus(middle,k*68*size,k*39*size,k*63*size)
                f([q,wing,tip],c if k<0 else shade(c,.64))
        old=q

def gate(hero):
    m.out=here
    m.start('TideTorii' if hero else 'ReefTorii')
    for side in (-1,1):
        column(side,hero)
    # Nuki, wedges and roof, with a narrow gold line under the dark coping.
    box((0,0,7410),864,22400,889,red)
    box((0,0,7830),918,22480,89,sun)
    box((0,0,6985),910,22426,104,shadow)
    for side in (-1,1):
        box((0,side*11174,7410),942,170,952,ink)
        box((0,side*11015,7410),903,88,935,brass)
        for s in (-1,1):box((0,side*8040+s*801,7940),756,452,231,rust)
    steps=52 if hero else 22
    for profile in [
        (11425,9500,9700,598,678,shadow,shadow),
        (11520,9700,10140,694,723,red,shadow),
        (11640,10140,10335,729,814,sun,rust),
        (11686,10335,10411,816,890,brass,shadow),
        (11855,10411,10596,1006,1006,black,black),
        (11834,10596,10800,1003,655,roof,black),
        (11795,10800,10932,661,379,ink,roof)]:
        plank(*profile,steps)
    if hero:
        for i in (-1,1):
            for j in (-1,1):
                for y in range(970,11400,637):
                    z=roof_lift(y)
                    tube((i*972,j*y,z+10497),(i*1020,j*y,z+10497),54,54,ochre,10)
        for side in (-1,1):
            for k in range(14):
                y=rng.choice([-9300,-7900,-3550,3100,6480,8300])+rng.uniform(-850,850)
                ivy((side*1010,y,10710+roof_lift(y)),rng.uniform(240,1050),rng.uniform(-340,340))
            for i in (-1,1):
                for z,h in [(9350,1220),(7060,1710),(2500,1520)]:
                    if rng.random()<.26:continue
                    for k in range(5):
                        y=i*(8630-.079*z)+rng.uniform(-300,300)
                        ivy((side*(738 if z<3000 else 645),y,z+rng.uniform(-180,145)),h*rng.uniform(.35,1.05),i*225)
    seal(hero)
    braid(hero)
    # Cut the oblique posts on the lake plane; a slanted end cap would
    # leave a gap above its reflection on one side of each foot.
    m.vs[:]=[(x,0. if abs(z)<1. else z,y) for x,z,y in m.vs]
    if hero:
        # Lower the right shoulder and rake both posts without lifting either foot.
        for j,(x,z,y) in enumerate(m.vs):
            scale=1-y*.00132
            m.vs[j]=(x,z*scale,y+.158*z)
            a,b,c=m.ns[j]
            up=(b-.158*c)/(scale+.00132*z*.158)
            m.ns[j]=norm((a,up,c+.00132*z*up))
    m.save()

if __name__=='__main__':
    gate(True)
    gate(False)
