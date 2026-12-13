"""Continuous backing below the lakes, then two irregular mountain ranges beyond play."""
from shapes import *
# inner shoreline, highland, shadow, light, canopy, distant haze, summit
biomes={
'MistyIceLake':('7eadd0','7393b6','405a83','accce4','417599','98b2d5','f0fcff'),
'Forest':('364f48','587c6b','304555','74946c','476c42','7fa798','b0c17c'),
'MoonBamboo':('346763','48756a','2d4654','66997c','286e58','6ea697','99c79b'),
'ScarletClock':('553849','744152','37263e','925052','533044','bc7671','df9964'),
'SakuraShrine':('52516d','886385','55486b','ba86a1','924f73','ac89a8','ffcee0')}
def horizon(theme,colors):
    water,mid,shade0,rock,leaf,far,snow=colors
    ice=theme=='MistyIceLake'
    city=theme=='ScarletClock'
    bamboo=theme=='MoonBamboo'
    flower=theme=='SakuraShrine'
    start('Horizon'+theme)
    # A single closed lake bed (even under bridges). No horizon geometry in the playable volume.
    box((0,0,-845),102000,102000,470,water)
    k=240
    for layer in [1,0]:
        phase=r(0,tau)
        rings=[[] for j in range(6)]
        for i in range(k):
            a=i*tau/k
            length=1/max(.01,(abs(sin(a))**5+abs(cos(a))**5)**.2)
            crest=(.45+.18*sin(7*a+phase)+.13*cos(13*a-phase)+.1*sin(31*a)+r(0,.19))
            crest*= (9700 if layer else 5600) if ice else (8400 if layer else 4300)
            width=30400 if layer else 20400
            for j,(R,z) in enumerate([
              (13150 if ice else 13800,-805),
              (15200 if ice else 16100,r(35,190) if ice else r(-180,95)),
              (17680,r(260,530) if ice else r(100,340)),
              (width-1700,.57*crest),(width,crest),(width+4300,-1040)]):
                if layer and j<3:R=23600+j*1100;z=-810+j*950
                rings[j].append(P((0,0,0),a,(R+r(-280,320))*(length if not layer else 1),z))
        for j in range(5):
            for i in range(k):
                u,v=rings[j][i-1],rings[j][i]
                w,q=rings[j+1][i],rings[j+1][i-1]
                for tri in ((u,q,w),(w,v,u)):
                    col=(water,rock,mid,shade0,mid)[j]
                    if layer:col=far
                    if j==3 and ice and (q[2]>2850 or w[2]>3450):col=snow if not layer else 'c8dbf1'
                    if j==3 and not ice and not layer:col=pick([rock,mid,mid])
                    f(tri,shade(col,r(.85,1.06)))
    # Break the skyline with trees, tiled towers or snowy foothills.
    for i in range(124 if not city else 60):
        a=i*2.39996
        R=r(17830,19100)/(abs(sin(a))**5+abs(cos(a))**5)**.2
        o=P((0,0,0),a,R)
        s=r(.58,1.35)
        if city:
            h=s*r(1750,3830);side=r(490,1100);n=pick([4,6,8])
            tube(o,plus(o,z=h),side,side*.82,pick([shade0,leaf,mid]),n,a)
            tube(plus(o,z=h),plus(o,z=h+1720*s),side*1.12,22,'412b47',n,a)
            for z in (h*.48,h*.78,h*.96):
                tube(plus(o,z=z),plus(o,z=z+64),side,side*.91,'cd7545',n,a)
            for m in [-.53,0,.53]:
                t=P(o,a+pi+m,side*.93,h*.8)
                tube(t,plus(t,z=290),44,29,'ffbd651',5)
            tube(plus(o,z=h+1670*s),plus(o,z=h+1930*s),55,0,'eaac5e',6)
        elif bamboo:
            for j in range(4):
                t=P(o,r(0,tau),r(0,750));h=s*r(2000,4140)
                top=plus(t,x=r(-450,450),z=h)
                tube(t,top,75,43,leaf,5)
                for z in (.71,.89,1.):
                    c=add(t,mul(sub(top,t),z))
                    orb(c,380*s,420*s,215*s,pick([mid,rock,leaf]),5,2,.29)
        elif ice:
            for j in range(3):
                t=P(o,r(0,tau),r(0,800));h=s*r(1030,2920)
                for z,w in ((.19,.285),(.45,.214),(.63,.164)):
                    b=plus(t,z=h*z);top=plus(b,z=h*.44)
                    tube(b,top,h*w,0,leaf,7,a)
                    tube(plus(b,z=h*.1),plus(top,z=50),h*w*.86,0,pick([snow,rock,'cee8f8']),7,a)
        else:
            t=plus(o,z=r(1550,2910)*s)
            tube(o,t,203,91,shade0)
            for j in range(5):
                e=P(t,a+j*1.26,r(210,940)*s,r(-380,805)*s)
                tube(plus(t,z=-620),e,102,44,shade0,5)
                orb(e,917*s,885*s,700*s,[leaf,mid,rock,pick([snow,rock])],7,4,.18)
    save()
if __name__=='__main__':
    for theme,colors in biomes.items():
        rnd.seed(8000+sum(map(ord,theme)))
        horizon(theme,colors)