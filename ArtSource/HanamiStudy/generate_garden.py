"""Original geometry for the Hanami garden. Centimetres, Z up, UE 5.9 GLB import."""
import math, random, struct, json
from pathlib import Path
from math import sin,cos,pi,tau,radians,sqrt
rnd=random.Random(3902)
r=rnd.uniform
pick=rnd.choice
here=Path(__file__).resolve().parent
out=here/'HanamiGeo'
out.mkdir(exist_ok=True)
placed=[]
def place(mesh,x,y,z=174,yaw=0,scale=1):
    placed.append([mesh,round(x,3),round(y,3),round(z,3),round(yaw,3),scale])
def add(a,b): return tuple(x+y for x,y in zip(a,b))
def sub(a,b): return tuple(x-y for x,y in zip(a,b))
def mul(a,t): return tuple(x*t for x in a)
def cross(a,b):
    x,y,z=a;u,v,w=b
    return y*w-z*v,z*u-x*w,x*v-y*u
def norm(a):return mul(a,1/max(.000001,math.hypot(*a)))
def P(o,angle,rad,h=0):return o[0]+rad*cos(angle),o[1]+rad*sin(angle),o[2]+h
def plus(o,x=0,y=0,z=0):return o[0]+x,o[1]+y,o[2]+z
def rgb(c):return tuple(int(c[i:i+2],16)/255 for i in (0,2,4))
def shade(c,t):
    return ''.join('%02x'%min(255,max(0,round(v*255*t))) for v in rgb(c))+c[6:]
def start(name):
    global n,vs,ns,ts,cs,ii
    n=name;vs=[];ns=[];ts=[];cs=[];ii=[]
def f(pts,c):
    normal=norm(cross(sub(pts[1],pts[0]),sub(pts[2],pts[0])))
    if math.hypot(*normal)<.05:return
    i=len(vs)
    cr,cg,cb=rgb(c);flag=int(c[6:]) if len(c)>6 else 0
    U=round(cr*31)*32+round(cg*31)
    V=flag*2+cb
    for j,(x,y,z) in enumerate(pts):
        vs.append((x*.01,z*.01,y*.01))
        ns.append((normal[0],normal[2],normal[1]))
        ts.append((U+.115*cos(tau*j/len(pts)),V+.006*sin(tau*j/len(pts))))
        cs.append((cr**2.2,cg**2.2,cb**2.2,1))
    for j in range(1,len(pts)-1):ii.append((i,i+j+1,i+j))
def save():
    data=bytearray();views=[];acc=[]
    for values,fmt,kind in [(vs,'fff','VEC3'),(ns,'fff','VEC3'),(ts,'ff','VEC2'),(cs,'ffff','VEC4'),(ii,'III','SCALAR')]:
        pos=len(data)
        fmtpack=struct.Struct('<'+fmt).pack
        for val in values:data.extend(fmtpack(*val))
        views.append(dict(buffer=0,byteOffset=pos,byteLength=len(data)-pos,target=34963 if values is ii else 34962))
        attr=dict(bufferView=len(acc),componentType=5125 if values is ii else 5126,count=len(values)*(3 if values is ii else 1),type=kind)
        if values is vs:attr.update(min=list(map(min,zip(*vs))),max=list(map(max,zip(*vs))))
        acc.append(attr)
    title='SM_Hanami_'+n
    content=dict(asset=dict(version="2.0",generator="Baka Studio / Hanami"),scene=0,scenes=[dict(nodes=[0])],nodes=[dict(name=title,mesh=0)],meshes=[dict(name=title,primitives=[dict(attributes=dict(POSITION=0,NORMAL=1,TEXCOORD_0=2,COLOR_0=3),indices=4,mode=4)])],buffers=[dict(byteLength=len(data))],bufferViews=views,accessors=acc)
    js=json.dumps(content,separators=(',',':')).encode();js+=b' '*(-len(js)%4)
    pack=struct.pack
    (out/(title+'.glb')).write_bytes(pack('<4sII',b'glTF',2,28+len(js)+len(data))+pack('<I4s',len(js),b'JSON')+js+pack('<I4s',len(data),b'BIN\0')+data)
    print(n,len(ii),'triangles')
def box(o,w,d,h,c,a=0):
    u=(w*cos(a)/2,w*sin(a)/2,0);v=(-d*sin(a)/2,d*cos(a)/2,0)
    p=[add(add(plus(o,z=z*h/2),mul(u,s)),mul(v,t)) for z in (-1,1) for t in (-1,1) for s in (-1,1)]
    for ids in [(0,2,3,1),(4,5,7,6),(0,1,5,4),(2,6,7,3),(0,4,6,2),(1,3,7,5)]: f([p[i] for i in ids],c)
def tube(a,b,r1,r2,c,k=7,phase=0,cap=True):
    d=norm(sub(b,a));u=norm(cross(d,(0,0,1) if abs(d[2])<.97 else (0,1,0)));v=cross(d,u)
    ring=[add(mul(u,cos(phase+tau*i/k)),mul(v,sin(phase+tau*i/k))) for i in range(k)]
    A=[add(a,mul(t,r1)) for t in ring];B=[add(b,mul(t,r2)) for t in ring]
    if cap:
        f(A[::-1],c)
        if r2>0:f(B,c)
    for j in range(k):f([A[j-1],A[j],B[j],B[j-1]] if r2 else [A[j-1],A[j],b],c)
def lathe(o,rows,c,k=12,phase=0):
    for j,((h,rad),(z,R)) in enumerate(zip(rows,rows[1:])):
        tube(plus(o,z=h),plus(o,z=z),rad,R,c if isinstance(c,str) else c[j%len(c)],k,phase,False)
    f([P(o,tau*j/k+phase,rows[-1][1],rows[-1][0]) for j in range(k)],c if isinstance(c,str) else c[-1])
def orb(o,w,d,h,c,k=8,rows=4,noise=.06):
    rings=[];rot=r(0,6.28)
    for j in range(rows+1):
        th=pi*j/rows
        rings.append([plus(o,cos(rot+i*tau/k+j*.29)*w*sin(th)*r(1-noise,1+noise),sin(rot+i*tau/k+j*.29)*d*sin(th)*r(1-noise,1+noise),-h*cos(th)) for i in range(k)])
    for j,(bot,top) in enumerate(zip(rings,rings[1:])):
        for i in range(k):
            cc=c if isinstance(c,str) else c[min(j,len(c)-1)]
            f([bot[i-1],bot[i],top[i]],cc)
            f([bot[i-1],top[i],top[i-1]],cc)
def band(o,r1,r2,c,k=48,a0=0,a1=tau):
    for i in range(k):
        a=a0+(a1-a0)*i/k;b=a+(a1-a0)/k
        f([P(o,a,r1),P(o,a,r2),P(o,b,r2),P(o,b,r1)],c)
def ribbon(points,w,c):
    for a,b in zip(points,points[1:]):
        d=mul(norm(cross(sub(b,a),(0,0,1))),w*.5)
        f([add(a,d),add(b,d),sub(b,d),sub(a,d)],c)
def droop(A,B,sag,radius,c,k=14):
    pts=[plus(add(A,mul(sub(B,A),i/k)),z=-sag*(4*i/k*(1-i/k))) for i in range(k+1)]
    for a,b in zip(pts,pts[1:]):tube(a,b,radius,radius,c,6,cap=False)
    return pts
def jewel(o,size,c):
    lathe(o,[(0,size*.46),(.3*size,size),(size,size*.60),(1.52*size,.05*size)],c,8)
ink='263346';red='c33222';bright='ed532b';gold='efba60';light='ffdf98';plum='582439';indigo='26425b'
wood='713931';cedar='9f5443';rope='c69051';chalk='fff6d4';ivory='f9d999';stone='728485'
def lamp(o,s=1.0):
    # ribbed paper lantern, gold crest and knotted vermilion tassel
    lathe(o,[(z*s,t*s) for z,t in [(-36,11),(-31,19),(-22,23),(0,25),(21,23),(31,18),(35,12)]],['d544251','fa63241','ff8a341','ffac471','ff9a331','fd67221'],14)
    for z in (-33,-25,-16,-7,2,11,20,29,34):
        R=s*(25.8-(abs(z)*.074)**2.85)
        tube(plus(o,z=(z-.71)*s),plus(o,z=(z+.7)*s),R,R,'913036',14)
    for z in (-38,34):
        tube(plus(o,z=z*s),plus(o,z=(z+5)*s),14*s,14*s,ink,10)
        tube(plus(o,z=(z+1)*s),plus(o,z=(z+2.8)*s),15*s,15*s,gold,10)
    for i in range(4):
        a=i*pi/2
        q=P(o,a,25*s)
        tube(q,P(o,a,26*s),8*s,8*s,chalk,5)
        tube(P(o,a,26.1*s),P(o,a,26.4*s),4.4*s,4.4*s,red,5)
    tube(plus(o,z=-40*s),plus(o,z=-50*s),2*s,3*s,gold)
    tube(plus(o,z=-50*s),plus(o,z=-66*s),3*s,6*s,red)
def post(o,h=129):
    lathe(o,[(0,19),(6,20),(13,13),(h-24,12),(h-20,14),(h-16,14),(h-14,12),(h,11)],[ink,stone,red,plum,gold,ink,red],8)
    tube(plus(o,z=h),plus(o,z=h+5),14,15,ink,8)
    jewel(plus(o,z=h+5),10,gold)
def shide(o,s):
    for i in range(3):
        x,y,z=plus(o,i*5*s,0,-i*13*s)
        f([(x-6*s,y,z),(x+8*s,y,z+2*s),(x+12*s,y+4*s,z-14*s),(x-2*s,y+4*s,z-17*s)],chalk)
def arch():
    start('MatsuriGate')
    for sign in (-1,1):
        o=(sign*373,0,0)
        lathe(o,[(0,57),(16,58),(26,48),(32,46),(78,42),(92,39),(509,29),(514,35),(527,39),(536,39)],['56637a','829091',ink,ink,plum,red,plum,gold,ink],12)
        for h in (87,109,400,498):
            tube(plus(o,z=h),plus(o,z=h+7),43-h*.021,43-h*.021,gold if h!=109 else plum,12)
        for t in (-1,1):
            box(plus(o,0,t*180,111),40,40,222,red)
            box(plus(o,0,t*180,218),51,51,15,ink)
            box(plus(o,0,t*180,229),44,44,6,gold)
        box(plus(o,0,0,175),32,438,23,red)
    box((0,0,443),970,40,41,red)
    for i in (-1,1):
        box((i*481,0,443),10,43,43,gold)
        box((i*489,0,443),9,47,50,ink)
    for h,r1,c,wid in [(513,34,red,79),(543,17,bright,95),(560,23,ink,119),(584,8,gold,119),(594,11,indigo,122)]:
        for j in range(-10,10):
            x0=57*j;x1=x0+57
            z0=h+((abs(x0)/570)**3)*65;z1=h+((abs(x1)/570)**3)*65
            pts=[(x,y,z+dz) for dz in (0,r1) for y in (-wid/2,wid/2) for x,z in [(x0,z0),(x1,z1)]]
            for ids in [(0,2,3,1),(4,5,7,6),(0,1,5,4),(2,6,7,3),(0,4,6,2),(1,3,7,5)]:f([pts[i] for i in ids],c)
    for i in (-1,1):
        box((0,i*42,488),87,14,130,gold)
        box((0,i*51,488),74,9,117,indigo)
        for z,rad in [(479,19),(451,7),(519,8)]:
            tube((0,i*55,z),(0,i*58,z),rad,rad,gold,5)
        box((i*373,-57,464),110,52,18,plum)
    pts=droop((-366,-44,414),(366,-44,414),53,9,rope,20)
    for j,q in enumerate(pts):
        if j%2==1:shide(plus(q,z=-7),1.1)
        if j in [2,5,10,15,18]:
            tube(q,plus(q,z=-27),2,2,gold)
            lamp(plus(q,z=-64),1.14 if j==10 else .90)
    save()

def sprig(o,a,l,w,h,c):
    tip=P(o,a,l,h);mid=P(o,a,l*.49,h*.7)
    spine=plus(mid,z=w*.41)
    for e in (-1,1):
        side=P(mid,a+e*pi/2,w)
        f([o,side,spine],c)
        f([side,tip,spine],shade(c,1.13))
def petal(o,a,size,width,h,c):
    q=P(o,a,size*.64,h*.61)
    f([o,P(q,a-1.571,width),P(o,a,size,h),P(q,a+1.571,width)],c)
def blossom(o,size,c,k=5):
    a0=r(0,pi)
    for i in range(k):
        a=a0+i*tau/k
        petal(o,a,size*r(.84,1.07),size*.35,size*r(.13,.47),c)
    if size>6:lathe(plus(o,z=1.5),[(0,size*.26),(size*.15,size*.18)],'ffc56e',5)
def stonegroup(o,L):
    for j in range(8):
        a=j*tau/8
        R=r(.18,.52)*L;h=R*r(.4,1.1)
        p=P(o,a,r(.1,.9)*L,h*.15)
        orb(p,R,R*r(.65,1.15),h,['314450','495662','75828a','9caaa3'],7,4,.16)
        if j%3:orb(plus(p,z=h*.78),R*.83,R*.74,h*.34,['305e53','518451','81ad5a'],7,3,.18)
def flowers(o,L,count):
    for j in range(count):
        a=r(0,tau);p=P(o,a,L*sqrt(r(.02,1)),2)
        tint=pick(['478269','6dad59','518e47','6f9b43','85af4a','3c8364','529859'])
        for k in range(7):
            sprig(p,r(0,tau),r(12,35),r(2.7,5.2),r(12,39),tint)
        for k in range(2):
            c=pick(['ff5c75','ffb6a6','ffa838','f78ab2','fce9c8','ffeaca','f16844'])
            pos=P(p,r(0,tau),r(3,13),r(27,46))
            tube(p,pos,.85,.56,'497849',4,cap=False)
            blossom(pos,r(6,11),c)
def bouquet(o,sz):
    orb(plus(o,z=sz*.16),sz,sz*.8,sz*.47,['264d51','386955','4f8251','8eab55'],10,4,.15)
    for j in range(48):
        a=r(0,tau);z=r(.1,.98)
        pos=P(o,a,sz*.95*sqrt(1-z*z),sz*(z*.51+.12))
        sprig(pos,a+r(-1,1),r(11,29),r(4,11),r(3,20),pick(['87b95a','a3ba54','437c4e','549959','729743']))
        if j%3==0:blossom(plus(pos,z=7),r(7,13),pick(['ff6880','ffe2c9','f892bf']))
def garden():
    start('AsterBank')
    orb((0,0,2),139,91,15,'445c52',12,3,.09)
    stonegroup((0,12,7),96)
    for p,s in [((-81,14,11),70),((54,39,14),56),((80,-36,10),64),((-51,-31,8),52)]:
        bouquet(p,s)
    flowers((0,-32,7),117,20)
    for i in range(28):
        a=r(0,tau);p=P((0,0,0),a,r(106,152))
        orb(p,r(7,17),r(6,14),r(3,8),'899485',6,3,.23)
    save()
def crown(o,w,d,h,cshift):
    palette=['c645743','ec598a3','fe7a9b3','ffb5c93','ffd1db3']
    # Overlapping coloured masses give the canopy an ink-dark underside and broken lit contour.
    orb(o,w*.88,d*.92,h*.87,palette,9,5,.13)
    for j in range(14):
        a=j*2.401
        t=r(.43,.95)
        x=w*t*cos(a);y=d*t*sin(a);z=h*r(-.36,.53)
        R=r(.36,.57)
        q=plus(o,x,y,z)
        cc=['a5496a','e37898','fba4b6','ffd5db'] if j%3 else ['ad4167','de648c','fa879f','ffb9c6']
        orb(q,w*R,d*R,h*R*1.24,[c+'3' for c in cc],8,4,.17)
        for _ in range(33):
            al=r(0,tau);u=r(-.56,.96);lenxy=sqrt(1-u*u)
            p=plus(q,cos(al)*lenxy*w*R,sin(al)*lenxy*d*R,h*R*1.33*u)
            c=pick(['ffd9d9','ffe0d9','ffb3c9','ffebea'] if u>.17 else ['ef729a','e67197','ff9fb6','ffb3c0'])
            for k in range(3):
                petal(p,k*2.093+al,r(15,32),r(7,16),r(-13,23),c+'3')
            if _%4==0:
                orb(p,r(15,28),r(12,24),r(9,19),[cc[1]+'3',c+'3',cc[3]+'3'],5,3,.24)
def sakura(model,variant):
    start(model)
    bark='583541'
    h=1 if not variant else -1
    trunk=[(0,0,-12),(22*h,-4,83),(-17*h,4,167),(-60*h,22,252),(-35*h,36,362),(7*h,31,464)]
    for j,a in enumerate(trunk[:-1]):
        tube(a,trunk[j+1],52-j*8,48-j*8,shade(bark,r(.91,1.18)),10)
        orb(a,52-j*8,49-j*8,40-j*5,bark,9,4)
    for i in range(9):
        a=tau*i/9
        tube((6,0,89),P((0,0,0),a,r(81,163)),25,5,bark)
    for i in range(10):
        a=2.4*i+(1.18 if variant else -.52);startpt=trunk[2+i%3]
        mid=P(startpt,a,r(86,148),r(73,114))
        reach=92 if i>6 else 172
        tip=P(mid,a+r(-.4,.4),r(reach*.7,reach*1.45),r(40,146))
        tip=plus(tip,z=0 if i<7 else 99)
        tube(startpt,mid,30,18,bark);tube(mid,tip,20,9,bark)
        for side in [-1,1]:
            fork=P(mid,a+side*.60,r(99,147),r(42,91))
            tube(mid,fork,13,4,bark)
            tube(fork,P(fork,a,r(34,94),r(42,85)),5,1,bark)
        crown(plus(tip,z=14),r(133,183),r(119,163),r(79,133),i)
        if i in (0,3,5):
            b=plus(tip,z=-r(102,157))
            tube(tip,b,1.7,1.7,plum,5)
            lamp(plus(b,z=-34),.87)
    crown((11,19,655),189,146,108,0)
    for z in (130,141):
        for i in range(16):
            tube(P((-6*h,2,z),i*tau/16,49),P((-6*h,2,z),(i+1)*tau/16,49),6,6,rope,6,cap=False)
    for i in range(8): shide(P((-6*h,2,129),i*tau/8,54),.96)
    stonegroup((-52,10,12),116);flowers((17,6,7),158,25)
    save()

def lily(o,sz):
    a=r(0,tau);d=pick(['3a9180','55a96d','72b864','448765','89bb5c'])
    for j in range(11):
        u=a+tau*j/12
        f([o,P(o,u,sz,1),P(o,u+tau/12,sz,1)],d if j%4 else shade(d,1.15))
    if r(0,1)<.46:
        for k in range(2):
            for j in range(7):
                petal(plus(o,z=2+2*k),j*tau/7+k,sz*(.85-.42*k),sz*.25,sz*(.44+.22*k),['ff8fab','ffe4d6'][k])
        orb(plus(o,z=sz*.57),sz*.18,sz*.18,sz*.18,gold,6,3)
def koi(o,a,L,c):
    def p(x,y,z=0):return P(P(o,a,x*L,z),a+pi/2,y*L)
    def face(arr,col):f([p(*q) for q in arr],col)
    path=[(-.30,.031,.05),(-.13,.082,.0),(.14,.104,.0),(.30,.076,.01),(.36,.016,.01)]
    for (x,w,t),(X,W,T) in zip(path,path[1:]):
        face([(x,t-w),(X,T-W),(X,T+W),(x,t+w)],c)
    face([(-.28,.04),(-.53,.18),(-.46,.048),(-.55,-.07),(-.28,.07)],shade(c,.82))
    for i in [-1,1]:
        face([(.08,.07*i),(-.07,.195*i),(-.105,.16*i),(-.055,.05*i)],'ffc996')
        orb(p(.27,.059*i,.85),1.7,1.8,1.1,ink,6,2)
    for i in range(3):
        t=.20-i*.175
        face([(t+.047,0,1.1),(t,.072,1.1),(t-.081,.042,1.1),(t-.078,-.056,1.1),(t+.029,-.054,1.1)],'ed4b24' if c!='ff8c22' else 'fff9d2')
def pond():
    start('MirrorPool')
    # A shallow ribbon of jade water. The rim is below the height of the pawn's broom.
    sectors=104
    def q(j,scale,z=0):
        a=j*tau/sectors
        shape=1+.065*sin(5*a-.4)+.043*sin(9*a+1.7)
        return (cos(a)*1070*shape*scale,sin(a)*360*shape*scale,z)
    for j in range(sectors):
        f([(0,0,2),q(j,.74,2),q(j+1,.74,2)],'1d8d9f2')
        for a,b,c in [(.74,.92,'28aeb02'),(.92,1,'61cbb52'),(1,1.045,'304653')]:
            f([q(j,a,2),q(j,b,2),q(j+1,b,2),q(j+1,a,2)],c)
        x,y,z=q(j,1.008)
        if abs(x)>278:
            rock=pick(['62747e','5a687a','84948e','70938b','789190'])
            a=q(j,1.05);b=q(j+1,1.05)
            orb((x,y,8),r(27,59),r(29,56),r(18,44),['354c57','566679',rock,'92a295'],7,4,.16)
            if j%4==0:
                for i in range(11):sprig((x,y,26),r(0,tau),r(26,79),r(4,8),r(19,79),pick(['509654','8eb758','3c8158']))
            if j%2==1:
                for i in range(4):
                    p=q(j+r(-1.,1.),r(.77,.94),r(3,6))
                    lily(p,r(12,31))
    for side in (-1,1):
        for i in range(11):
            p=(r(355,863)*side,r(-141,148),3.12)
            if i<6:
                center=plus(p,z=1)
                for j in range(2):band(center,29+j*18,31+j*18,'97e3d82',17,r(0,3),r(4,6.25))
            else:koi(p,r(0,6),r(68,107),pick(['fff0cc','ff8c22','ffe3b7']))
        for i in range(35):
            x=r(310,913)*side;y=r(-177,177);dx=r(16,62)
            f([(x-dx,y,3),(x,y-1.5,3),(x+dx*.4,y,3),(x,y+1.4,3)],pick(['79d8c72','3cbbba2','a6eddf2']))
    save()
def bridge():
    start('TaikoCrossing')
    # Shallow camber keeps the original walk plane usable.
    def hill(y):return 8+13*max(0,1-(y/489)**2)
    for i in range(-12,13):
        y=39*i;z=hill(y)
        box((0,y,z-6),586,37.9,12,pick(['a35b46','9b5748','b16e50','b16b4b','ae6345']))
        for x in (-261,-227,227,261):
            tube((x,y,z),(x,y,z+1.4),3.5,3.5,ink,6)
        for k in range(6):
            x=r(-198,204)
            ribbon([(x,y+1,z+.28),(x+r(24,77),y+r(-1,4),z+.28)],1.1,'875144')
    for side in (-1,1):
        x=274*side
        for j in range(-2,3):
            y=225*j
            post((x,y,4),98+hill(y))
        for j in range(-10,10):
            y=j*45+22.5
            for z,c,w,h in [(30,red,18,15),(81,red,21,18),(94,bright,25,7)]:
                box((x,y,hill(y)+z),w,45.3,h,c)
            box((x,y,hill(y)+55),10,11,47,red)
            if j%5==1:box((x,y,hill(y)+55),12,14,20,gold)
        for s in (-1,1):
            o=(x,445*s,112)
            box(plus(o,z=27),42,42,10,ink)
            box(plus(o,z=57),32,32,55,'ffb4521')
            for i in (-1,1):
                for j in (-1,1):box(plus(o,x=i*17,y=j*17,z=56),4,4,55,plum)
            lathe(o,[(84,38),(90,38),(109,9)],indigo,4,pi/4);jewel(plus(o,z=110),9,gold)
    save()
def carpet():
    start('SakuraScatter')
    for i in range(155):
        x=r(-278,277);y=r(-104,104)*(1-.003*abs(x))+29*sin(x*.016)
        if i<45:y+=r(-68,82)
        a=r(0,tau);l=r(3.3,10.1)
        petal((x,y,r(.1,1.5)),a,l,l*.35,r(.3,1.7),pick(['ffd3d8','ffa9c7','ff8baf','fff4d9','ffb6be']))
    save()
def rosette(size,c,d,e):
    o=(0,0,0)
    for j in range(5):
        angle=tau*j/5+pi*.5;pts=[]
        for i in range(41):
            t=i/40
            a=angle+.501*sin(t*tau)
            rad=(.046+.92*sin(t*pi)**.95-.129*math.exp(-((t-.5)/.054)**2))*size
            pts.append(P(o,a,rad))
        for x,y in zip(pts,pts[1:]):
            f([o,y,x],c)
        ribbon([plus(p,z=.3) for p in pts],size*.028,d)
        for k in (-1,0,1):
            a=angle+.21*k
            p=P(o,a,size*(.49 if k==0 else .39),.69)
            ribbon([plus(o,z=.69),p],.014*size,e)
            band(p,size*.01,size*.033,e,9)
        p=P(o,angle+pi/5,.755*size,.5)
        petal(p,angle+pi/5,.22*size,.05*size,.1,d)
    band((0,0,.85),size*.05,size*.122,d,20)
def seal():
    start('InlaidCrest')
    for radius,width,c in [(307,15,'607a80'),(320,3,'dca550'),(335,4,'677784'),(368,5,'927b6d'),(379,1.9,'ffc86c')]:
        band((0,0,.2),radius,radius+width,c,104)
    for i in range(40):
        a=i*tau/40
        p=P((0,0,.7),a,353)
        if i%4==0:
            f([P(p,a,21),P(p,a+1.57,15),P(p,a,-21),P(p,a+1.57,-15)],'c88745')
        else:band(p,6,9,'707e7c',8)
    rosette(287,'ae7b7c','ffe0a1','743a45')
    save()
def paving():
    start('PetalPaving')
    # Inlaid edge key pattern underfoot
    for i in range(10):
        x=(i-4.5)*84
        for y in (-26,26):box((x,y,0),83.8,4,1,'a18764')
        for y in (-20,20):box((x,y,0),83.8,1.6,1,'dbb266')
        a=(x,0,.42)
        f([plus(a,x=-23),plus(a,y=-15),plus(a,x=23),plus(a,y=15)],'526a72')
        f([plus(a,x=-12,z=.31),plus(a,y=-8,z=.31),plus(a,x=12,z=.31),plus(a,y=8,z=.31)],'edb561')
        for s in (-1,1):band((x+s*38,0,.4),7,9,'99775f',8)
    save()

def apron():
    start('CrestPlinth')
    lathe((0,0,0),[(-33,445),(-18,445),(-12,417),(-8,414),(-3,401),(0,400)],['536774','778787','b5966e','788483','c8b99c'],64)
    for i in range(16):
        a=i*tau/16
        band((0,0,.22),273,385,pick(['b2ada2','c2b4a2','c9bba7']),6,a+.002,a+tau/16-.002)
    for rad,w in [(389,3.2),(393,1.8),(292,3.2)]:band((0,0,.47),rad,rad+w,'6c625a',112)
    save()
def chime(o):
    lathe(o,[(-12,13),(0,14),(8,10),(12,4)],'48bcb6',10)
    tube(plus(o,z=-19),o,1,1.6,gold)
    box(plus(o,z=-35),11,1,29,ivory,.14)
    box(plus(o,z=-43),11,1.3,3,red,.14)
def ema():
    start('WishRack')
    for s in [-1,1]:
        o=(s*148,0,0)
        lathe(o,[(0,28),(14,28),(26,15),(220,13),(227,22)],['495465','a4aaa5',red,gold],8)
        box(plus(o,z=6),35,116,18,wood)
        for t in (-1,1):tube(plus(o,y=t*46,z=13),plus(o,z=62),7,8,cedar)
    for z in [40,91,147,210]:box((0,0,z),354,18,12,wood)
    for j in range(3):
        for i in range(10):
            p=(i*26.5-119.25,-16,178-55*j+r(-4,4))
            if r(0,1)<.16:continue
            col=pick(['db995c','efb56b','f5cd88','d99355','e3a563'])
            box(p,24,4,21,col)
            f([plus(p,-12,-2,10),plus(p,12,-2,10),plus(p,0,-2,17)],col)
            for side in (-1,1):
                tube(plus(p,0,-2,12),plus(p,6*side,0,31),1,1,red,4,cap=False)
            box(plus(p,0,-2.7,0),21,1,1,red)
            tube(plus(p,0,-2,2),plus(p,0,-4,2),4,4,pick([red,'985461','b6754e']),6)
    for q in (-1,1):
        f([(-204,0,281),(204,0,281),(204,q*72,231),(-204,q*72,231)],indigo)
        box((0,q*71,230),419,9,13,ink)
        box((0,q*71,226),418,10,3,gold)
        for j in range(-10,11):
            tube((j*20,0,281),(j*20,q*75,232),4,4,'466077',7)
    tube((-216,0,282),(216,0,282),12,12,'305067',10)
    for i in [-1,1]:lamp((i*179,-33,175),.59)
    save()
def flag():
    start('IndigoNobori')
    lathe((0,0,0),[(0,24),(9,25),(13,18),(25,16)],stone,7)
    tube((0,0,15),(0,0,334),5,4.5,wood)
    tube((-7,0,314),(145,0,314),4,3,cedar)
    jewel((0,0,332),11,gold)
    for j in range(7):
        y=r(-3,3)
        box((80,y,306-30*j),122,3,29,indigo)
        for x in (22,138):box((x,y,306-30*j),3,4,29,ivory)
    for s in [-1,1]:
        for i in range(5):
            a=i*tau/5
            tube((80+19*cos(a),s*4,232+19*sin(a)),(80+19*cos(a),s*7,232+19*sin(a)),12,12,chalk,6)
        tube((80,s*4,232),(80,s*8,232),7,7,red,6)
    for z in [131,142,289]:box((80,0,z),121,10,4,gold)
    lamp((0,-2,94),.71)
    save()
def festoon():
    start('LanternString')
    for s in [-1,1]:
        o=(s*510,0,0)
        lathe(o,[(0,27),(10,29),(18,17),(37,16),(43,9),(280,8),(286,11),(298,9)],[stone,'93a091',plum,ink,red,bright,gold],8)
        jewel(plus(o,z=299),16,gold)
    chain=droop((-510,0,274),(510,0,274),77,3.6,wood,26)
    for i in range(1,26):
        p=chain[i]
        if i%3==1:lamp(plus(p,z=-31),.81)
        elif i%3==2:shide(p,.94)
    save()
def pavilion():
    start('KaguraHall')
    # A raised timber platform under two flared roof tiers.
    for i in range(4):
        box((0,0,17*i+6),1210-65*i,850-54*i,17,['49596a','938b7d','6e5148','9b543f'][i])
        box((0,0,17*i+14),1216-65*i,856-54*i,4,'bd976c')
    for j in range(-9,10):
        box((j*54,0,71),52,678,7,pick(['ae664d','ae674a','ad6847','b47352']))
    for x in (-455,-224,224,455):
        for y in (-260,260):
            o=(x,y,74)
            lathe(o,[(0,43),(15,43),(25,32),(45,32),(49,34),(64,29),(422,25),(429,29),(450,29),(456,36),(466,30)],[stone,ivory,ink,gold,plum,red,ink,gold,plum,bright],10)
            for i in range(3):box(plus(o,z=466+i*21),80+42*i,80+41*i,17,[plum,red,bright][i])
    for i in (-1,1):
        box((492*i,0,432),36,760,47,red)
        box((0,304*i,514),1200,50,41,red)
        box((0,304*i,530),1270,55,13,gold)
        for t in range(-7,8):
            box((t*73,i*351,495),29,156,19,'9a362d')
            box((t*73,i*421,495),31,28,23,ivory)
        for t in range(6):
            post((i*503,-306+122*t,74))
        for h in (116,184):
            box((i*503,0,h),14,672,16,red)
        for k in [-1,1]:
            lamp((i*356,k*336,419),1.43)
            lamp((i*125,k*336,412),1.33)
    # gold radial fan screen between back pillars
    box((0,242,276),889,17,383,plum)
    for j in range(-17,18):
        box((j*25,225,268),12,22,370,cedar)
    tube((0,208,292),(0,196,292),143,143,gold,40)
    tube((0,195,292),(0,186,292),129,129,red,40)
    for j in range(12):
        a=j*pi/6
        tube((0,174,292),(107*cos(a),174,292+107*sin(a)),4,13,ivory,5)
    for j in [-1,1]:
        for i in range(3):
            x=j*(262+i*70)
            box((x,-304,402),65,7,135,'293752')
            box((x,-304,352),65,8,5,ivory)
            box((x,-304,367),65,8,4,gold)
        chime((j*504,-366,443))
    for i in (-1,1):
        box((0,157*i,714),720,22,160,red)
        box((357*i,0,714),20,318,160,plum)
        box((0,170*i,740),703,18,76,ink)
        for t in range(-10,11):box((t*33,181*i,740),9,9,76,gold)
    for tier,(height,W,D,rise) in enumerate([(560,727,525,233),(797,467,293,160)]):
        for side in (-1,1):
            for axis in (False,True):
                w,d=(D,W) if axis else (W,D)
                def roof(x,t):
                    xx=x*w*(1.-.53*t);yy=d*side*(1.-t)
                    z=height+rise*t**1.92+103*abs(x)**4*(1.-t)**1.48
                    return (yy,xx,z) if axis else (xx,yy,z)
                # hips and ridge use overlapping folded panels
                for j in range(-16,16):
                    a=j/16;b=(j+1)/16
                    for i in range(6):
                        t=i/6;u=(i+1)/6
                        p=roof(a,t);q=roof(b,t);v=roof(b,u);w0=roof(a,u)
                        if axis:
                            def end(x,t):
                                xx=side*W*(1.-.53*t);yy=x*D*(1.-t)
                                return(xx,yy,height+rise*t**1.92+103*abs(x)**4*(1.-t)**1.48)
                            p,q,v,w0=end(a,t),end(b,t),end(b,u),end(a,u)
                        f([p,q,v,w0],pick(['2c405c','314764','334b62','364e67']))
                        tube(p,w0,7,7,'526880',5,cap=False)
                        if not i:
                            tube(p,q,18,18,ink,8,cap=False)
                            tube(plus(p,z=-18),plus(q,z=-18),5,5,gold,6,cap=False)
                            tube(plus(p,z=-30),plus(q,z=-30),10,10,red,6,cap=False)
                corner=roof(1,0)
                jewel(corner,32,gold)
        tube((-W*.58,0,height+rise),(W*.58,0,height+rise),26,26,indigo,12)
        for i in (-1,1):jewel((i*W*.56,0,height+rise+10),32,gold)
    lathe((0,0,943),[(0,67),(30,72),(46,29),(83,25),(102,35),(162,0.5)],gold,12)
    save()
def wind():
    start('DriftingPetals')
    for j in range(137):
        p=(r(-907,917),r(-780,780),r(3,441));a=r(0,tau)
        c=pick(['fdd8de4','ff95ba4','ffc1d24','ffe6df4'])
        petal(p,a,r(6.4,14.1),r(3.1,5.3),r(-9,9),c)
    save()

arch()
apron()

ema()
flag()
festoon()
pavilion()
wind()
garden()
sakura('FloweringCherry',False)
pond()
bridge()
carpet()
seal()
paving()
# Azimuth follows the standard 45 degree battle camera. Local (0,0) is the first playable courtyard.
def yard(model,u,v,z=174,angle=0,scale=1):
    place(model,120+(v-u)*.70710678,4568+(v+u)*.70710678,z,angle-45,scale)
yard('MatsuriGate',0,884,179,0,.77)
yard('TaikoCrossing',0,914,178,0,.845)
yard('MirrorPool',0,914,177,0,.91)
yard('FloweringCherry',-1220,621,171,24,.98)
yard('FloweringCherry',1225,558,172,155,1.01)
for x,y in [(-1050,600),(-1140,380),(-804,819),(-897,934),(-1122,1160),(813,892),(1070,555),(1159,810),(945,425),(1260,338),(-616,603),(552,1302)]:
    yard('AsterBank',x,y,172,r(0,360),r(.71,1.09))
for x,y in [(1015,2575),(1240,2480),(-747,3690),(-833,3818),(1434,2998)]:
    place('AsterBank',x,y,172,r(0,360),r(.71,1.07))
yard('CrestPlinth',0,22,176.4,0,.84)
yard('InlaidCrest',0,22,177.4,0,.84)
for x in (-402,402):
    for y in [29,1690]:yard('PetalPaving',x,y,175,90,1.125)
for x,y,angle in [(-470,483,-29),(260,577,24),(-755,293,-70),(705,669,35),(-535,-235,40),(954,-348,-25),(765,25,80),(899,332,64),(-975,147,-53),(-223,-392,9),(83,292,10),(-710,1394,0),(360,1690,25)]:
    yard('SakuraScatter',x,y,176+r(0,2),angle,r(.65,1.12))

yard('KaguraHall',20,3260,165,0,1.3)
yard('FloweringCherry',-1150,3040,172,-83,1.31)
yard('FloweringCherry',1180,3550,173,105,1.54)
yard('WishRack',729,1429,172,23,.92)
yard('LanternString',-806,1622,172,-26,.96)
yard('IndigoNobori',-599,472,182,15,.85)
yard('IndigoNobori',568,534,175,-22,.84)
yard('IndigoNobori',-480,2046,172,3,.99)
yard('IndigoNobori',450,2114,172,-26,1.04)
yard('DriftingPetals',-599,408,242)
yard('DriftingPetals',878,1051,244)
for s in [-1,1]:
    for t in range(4):
        yard('AsterBank',s*r(537,735),1499+t*288,172,r(-90,114),r(.78,1.19))
    yard('SakuraScatter',s*683,1807,178,46,1.31)
    yard('SakuraScatter',s*477,2323,179,-67,1.65)
    yard('SakuraScatter',s*292,-565,174,-34,1.1)
    yard('SakuraScatter',s*828,-417,175,28,.92)
yard('WishRack',-1453,-60,171,-41,.91)
yard('IndigoNobori',-1421,-269,172,-56,.81)
yard('IndigoNobori',1463,147,174,49,.81)

def tea():
    start('Wagasa')
    pole=(-88,14,0)
    lathe(pole,[(0,29),(11,28),(19,22),(25,7),(228,6),(235,10),(297,6),(308,11),(320,3)],['455460',ink,gold,wood,red,plum,gold,plum],10)
    for i in range(32):
        a=i*tau/32;b=a+tau/32
        for j,(rad,z,outer,Z,c) in enumerate([(6,298,32,294,plum),(32,294,116,263,red),(116,263,136,254,ivory),(136,254,176,230,red),(176,230,189,223,plum)]):
            p=P(pole,a,rad,z);q=P(pole,b,rad,z)
            f([p,P(pole,a,outer,Z),P(pole,b,outer,Z),q],shade(c,1.18 if i%2 else 1))
            tube(p,P(pole,a,outer,Z),1.15,1.2,'ecb370',4,cap=False)
        tube(plus(pole,z=203),P(pole,a,128,256),1.4,1.45,wood,5)
    box((17,2,48),341,103,21,wood)
    for x in [-119,154]:
        for y in (-32,34):box((x,y,21),17,19,53,plum)
    box((19,2,63),352,110,11,red)
    for x in (51,139):
        box((x,1,74),67,68,13,indigo)
        box((x,1,81),58,58,3,'547389')
        box((x,1,83),23,23,1,ivory,.785398)
    box((-22,1,72),61,74,6,ink)
    lathe((-21,8,75),[(0,9),(5,18),(24,16),(28,11),(32,5)],'289790')
    tube((-26,8,85),(-45,8,106),6,3,indigo)
    for y in (-23,29):lathe((-29,y,75),[(0,5),(10,8),(11,8)],[chalk,indigo],10)
    save()
def trail():
    start('SteppingStones')
    for j in range(-4,5):
        a=r(-.3,.3)
        o=(j*98,r(-22,22),-3)
        for z,w,c in [(0,1.,'546171'),(3,.94,pick(['b6aba5','9c9b91','96a7a5','aca79f']))]:
            pts=[]
            for i in range(8):
                x=r(.92,1.05)*cos(tau*i/8)*45*w;y=sin(tau*i/8)*68*w
                pts.append(plus(o,x*cos(a)-y*sin(a),y*cos(a)+x*sin(a),z))
            f(pts,c)
    save()
def shrineLight():
    start('StoneBeacon')
    lathe((0,0,-5),[(0,57),(15,57),(24,48),(31,50),(48,25),(63,21),(146,17),(157,23),(166,35),(171,56),(180,56),(186,40)],['48515d','75818b','555f69','808685','52616b','758583','63796e','73848a','515564','788385','9b9e8a'],8,pi/8)
    box((0,0,213),43,43,66,'ffc75f1')
    for i in (-1,1):
        for j in (-1,1):box((25*i,25*j,216),9,9,67,stone)
    for z in (191,211,242):box((0,0,z),58,58,6,ink)
    lathe((0,0,0),[(243,42),(251,76),(259,77),(274,39),(298,14)],['314750','455966','557273','668b76'],6,pi/6)
    jewel((0,0,298),21,stone)
    for i in range(21):
        a=r(0,tau);p=P((0,0,0),a,r(36,71),1)
        sprig(p,a,r(12,46),6,r(19,56),pick(['417454','78ad60','93ac62']))
    save()

def dais():
    start('MoonWheel')
    for radius,width,c,z in [(595,12,'c98948',220),(638,7,'416071',220),(646,3,'dca558',220),(714,8,'587383',220),(765,5,'bd8746',220),(1330,14,'698482',199),(1363,7,'d08643',199),(1424,5,'c38d54',199),(1488,11,'849481',199)]:
        band((0,0,z),radius,radius+width,c,144)
    for j in range(24):
        a=tau*j/24
        for k in range(2):
            pt=P((0,0,221 if not k else 200),a,685 if not k else 1399)
            for s in (-1,1):
                A=P(pt,a,53*s);B=P(pt,a+1.57,30*s)
                f([pt,A,B], '8e795e')
                f([pt,P(pt,a,-53*s),B], 'e7b364')
        if j%2==0:
            # Negative space in each silk fan leaves the central combat surface open.
            pts=[]
            for k in range(24):
                t=k/23
                pts.append(P((0,0,216),a+.163*sin(t*tau),726+552*sin(t*pi)))
            ribbon(pts,9,'aa8460')
    save()
def lanternPath():
    start("CanalEdge")
    for s in (-1,1):
        x=s*153
        post((x,0,0),78)
        post((x*1.04,0,6),92)
    for z,c in [(28,'a43628'),(73,'c6321d'),(83,'e8723a')]:
        box((0,0,z),332,16,10,c)
    for t in range(-4,5):
        box((t*32,0,48),9,10,47,red)
    save()

tea()
trail()
shrineLight()
dais()
lanternPath()
farm=random.Random(9557)
def patch(x,y,scale=1):
    place('AsterBank',x,y,171,r(0,360),scale)
def scatter(x,y,scale=1):
    place('SakuraScatter',x,y,r(174.5,177.3),r(0,180),scale)
def cherry(x,y,s=1,foot=True):
    place('FloweringCherry',x,y,170,r(0,360),s)
    if foot:
        for j in range(2):
            q=P((x,y,0),j*2.14+r(0,1.3),r(105,223))
            patch(q[0],q[1],r(.64,1.15))
        for j in range(3):
            q=P((x,y,0),r(0,tau),r(268,569))
            scatter(q[0],q[1],r(.85,1.39))
def light(x,y,s=1):
    place('StoneBeacon',x,y,171,r(0,180),s)
    patch(x+37,y+5,r(.53,.86))
def crossing(x,y,angle,s=1,gate=False):
    place('MirrorPool',x,y,175,angle,s)
    place('TaikoCrossing',x,y,178,angle,s*.94)
    if gate:place('MatsuriGate',x,y,177,angle,s*.93)
    for side in (-1,1):
        u=P((x,y,0),radians(angle),s*1082*side)
        cherry(u[0],u[1],r(.78,1.20))
        for j in range(4):
            q=P((x,y,0),radians(angle),s*r(445,1011)*side)
            v=P(q,radians(angle)+1.57,r(276,415)*s*pick([-1,1]))
            patch(v[0],v[1],r(.81,1.36))
        q=P((x,y,0),radians(angle),s*396*side)
        v=P(q,radians(angle)+1.57,-442*s)
        light(v[0],v[1],r(.71,.96))
    place('DriftingPetals',x,y,220,angle,s)
def rest(x,y,angle):
    place('Wagasa',x,y,175,angle,1.06)
    p=P((x,y,0),radians(angle)+1.57,185)
    patch(p[0],p[1])
    place('CanalEdge',p[0],p[1],174,angle,1.)
    q=P(p,radians(angle),252)
    light(q[0],q[1],.82)
    scatter(x-27,y+106,.73)
# complete the entrance and its foreground
yard('StoneBeacon',-773,-389,174,18,.75)
yard('StoneBeacon',799,-358,175,18,.78)
for x,y in [(-778,-407),(-921,-310),(-1046,-399),(-679,-483),(814,-378),(957,-268),(735,-430),(1124,-217),(-1238,33),(1346,77),(-1155,111),(1477,224)]:
    yard('AsterBank',x,y,171,r(0,360),r(.68,1.04))
for x,y,angle in [(-1075,-291,-23),(1103,-213,31),(-843,1420,0),(832,1285,-15),(-1343,50,78),(1344,112,79)]:
    yard('CanalEdge',x,y,174,angle,1.12)
for x in (-1,1):
    for j in range(4):
        yard('SakuraScatter',x*r(265,656),r(-752,-381),177+r(.1,1.2),r(-30,55),.88)
    yard('StoneBeacon',491*x,2488,173,0,1.16)
    yard('StoneBeacon',1100*x,1791,174,0,.94)
    yard('SteppingStones',970*x,1817,178,70,1.)
    for i in range(2):
        yard('AsterBank',x*(1075+i*279),1821,171,r(-45,45),1.27)
    yard('PetalPaving',x*392,2461,175,90,.8)
yard('Wagasa',1208,1963,176,-16,1.10)
yard('Wagasa',-1297,2318,175,52,1.26)
yard('WishRack',-1467,1931,176,-33,1.1)
yard('DriftingPetals',0,2860,209,0,1.33)
# Central plaza is an open fighting space, surrounded by four seasonal gardens.
place('MoonWheel',120,-10,0,0,1)
for sx in [-1,1]:
    for sy in [-1,1]:
        x,y=120+sx*2720,sy*2720
        if sy>0 and sx>0:y=2052
        if sy>0 and sx<0:x=-3100
        cherry(x,y,1.33)
        light(x-277*sx,y-228*sy,.87)
        for j in range(3):
            patch(x+r(-370,330),y+r(-261,291),r(.98,1.40))
        place('DriftingPetals',x,y,221,r(0,180),1.34)
for x in [-1,1]:
    light(x*1890+120,-2720,1.11)
    place('IndigoNobori',x*1630+120,-2930,172,32*x,1.17)
    place('LanternString',x*2313+120,-3840,170,90,1.15)
    for dy in (-3060,-4090):
        place('WishRack',x*2740+120,dy,173,74*x,.98)
        patch(x*2860+120,dy+109)
# West bank: carp gardens, stone lanterns, tea pavilions and a grove.
crossing(-5910,3252,31,1.28,True)
crossing(-6930,-3546,-13,1.44,False)
place('KaguraHall',-10145,1620,164,83,1.57)
for j,(x,y) in enumerate([(-10200,3500),(-10001,-367),(-8835,-2336),(-4560,548),(-7753,7173),(-5299,7567),(-2873,7722),(-7951,-6538),(-9900,-4837),(-4575,-7283)]):
    cherry(x,y,r(.98,1.54))
    if j%2==1:
        place('DriftingPetals',x,y,222,r(-180,180),1.4)
for x,y,a in [(-6838,6041,165),(-5074,5890,206),(-7680,536,45),(-4307,-1511,115),(-3429,6613,25),(-10276,-1400,66)]:
    rest(x,y,a)
for j in range(4):
    x=-8740+j*1126
    place('SteppingStones',x,1667+216*sin(j),177,8*cos(j),1.2)
    light(x+206,2236+191*cos(j),.88)
# East garden: festival route to the existing shop. Leave its approach open.
crossing(5290,-415,70,1.11,True)
crossing(8156,-3502,7,1.22)
for x,y,s in [(5615,-6418,1.56),(8104,-6112,1.29),(11074,-4443,1.64),(10210,-792,1.36),(8883,1841,1.45),(3846,2895,1.07),(5570,6972,1.24),(10892,6820,1.45),(3963,-3286,1.07)]:
    cherry(x,y,s)
for i in range(4):
    x=6185+76*sin(i);y=1424+i*1190
    place('LanternString',x,y,177,90,1.08)
    place('IndigoNobori',x+716,y-153,172,48,1.17)
    place('WishRack' if i%2 else 'Wagasa',x-480,y+131,173,80+6*i,1.28)
    place('SteppingStones',x+1087,y,179,88,1.29)
    light(x+1610,y+185,.86)
    patch(x-472,y-104,1.33)
    scatter(x+365,y+146,1.49)
for x,y,a in [(9237,3402,-88),(5145,8013,165),(7603,6553,208),(10119,-2237,-65),(3078,-5257,18)]:
    rest(x,y,a)
for x,y,a in [(1931,7710,45),(-1694,8031,-29),(9001,-6865,-5),(-4980,-6486,6)]:
    place('LanternString',x,y,178,a,1.38)
# Forecourt of the original main hall
for s in (-1,1):
    for i in range(3):
        place('CanalEdge',120+s*1888,-5048+i*466,172,90,1.47)
        light(120+s*1900,-5193+i*471,.86)
    for j in range(4):
        patch(120+s*2071,-3563-j*415,1.22)
    cherry(120+s*3360,-5782,1.41)
place('MatsuriGate',120,-3977,173,0,1.59)
place('DriftingPetals',120,-3882,218,0,1.67)
for x,y in [(130,-3510),(3381,-2790),(-4487,3212),(-3479,2044),(5291,2222),(-6577,8167),(-7391,-2933),(6664,6096),(8747,-2468)]:
    scatter(x,y,1.36)

def tsubo():
    start('AzaleaBorder')
    # Sculpted low moss island with split stone edging and folded sunlit blades.
    def loop(j,scale,height):
        a=tau*j/36
        return (347*scale*cos(a),155*scale*sin(a)*(1+.18*sin(4*a)),height)
    for j in range(36):
        u=loop(j,1.,10);v=loop(j+1,1.,10)
        f([(0,0,11),u,v],pick(['4c7653','507b56','507652']))
        p=mul(add(u,v),.5)
        d=sub(v,u);ang=math.atan2(d[1],d[0]);ln=math.hypot(*d)
        box(p,ln*.977,29,25,pick(['718185','5a7274','617580','718080']),ang)
        box(plus(p,z=14),ln*.977,27,4,pick(['98aaa3','879894','9ca79a']),ang)
    for j in range(21):
        x=r(-294,294);y=r(-103,103)*sqrt(1-(x/300)**2)
        orb((x,y,18),r(30,77),r(34,62),r(19,47),['274c40','386548','5f995d','8caa65'],8,4,.13)
    for x,y,s,hue in [(-211,-18,65,'df4163'),(-94,-47,53,'f989a3'),(-41,51,58,'d5609c'),(110,-10,87,'ee4568'),(241,-41,48,'f47783')]:
        o=(x,y,41)
        orb(o,s,s*.8,s*.69,['295044','347550','4e874f','679e58'],9,4,.13)
        for i in range(59):
            a=r(0,tau); t=r(-.19,.98);l=s*sqrt(1-t*t)
            p=plus(o,l*cos(a),l*.84*sin(a),t*s*.72)
            if i%4:
                for _ in range(4):
                    petal(p,a+_*pi/2,r(7,14),r(4,7),r(2,8),pick([hue+'3',shade(hue,1.22)+'3','ffa8973']))
            else:sprig(p,a,r(8,17),5,r(7,18),'73a75a')
    for x in [-201,-84,33,172,249]:
        for j in range(13):
            o=(x+r(-23,23),r(32,74),21)
            sprig(o,r(0,tau),r(14,62),r(3,10),r(31,98),pick(['37644c','5f9b5f','75a547','8fae54','c3c86b']))
    save()
def runner():
    start('Seigaiha')
    # Hand laid band of overlapping blue-green wave tiles.
    for i in range(-4,5):
        x=i*90
        box((x,0,0),89.1,144,2.8,pick(['70858a','6c8688','749092']))
        for y in [-68,-60,60,68]:
            box((x,y,1.5),89.9,2.65,.3,'e2ba77' if abs(y)==60 else '3d5c68')
        for j in range(3):
            cx=x-45*(j%2)
            cy=24-37*j
            p=(cx,cy,1.87+j*.2)
            for k in (1,2,3):
                band(p,10.8*k,10.8*k+2.3,['a7b0a0','b8bca5','d2b881'][k-1],13,0,pi)
            band(p,3,6,'ebc577',7)
    save()
tsubo()
runner()
# Continuous natural borders along the water gardens, kept low on the camera side.
for s in (-1,1):
    for u,v,a,k in [(956,-385,17,.84),(1120,580,65,1.08),(737,1405,11,.90),(802,2490,84,1.25),(1334,3267,82,1.06)]:
        yard('AzaleaBorder',s*u,v,170,a*s, k)
    for j in range(2):
        yard('Seigaiha',s*327,1599+j*612,174,90,.746)
    yard('StoneBeacon',s*490,1433,175,27,.72)
    yard('SakuraScatter',s*209,1543,179,-51,.76)
    yard('SakuraScatter',s*873,-641,177,-32,.95)
for x,y,ang in [(-7951,2018,74),(-6552,2627,29),(-4611,3726,-56),(-6859,6460,3),(-6577,5784,-24),(-4758,5782,37),(-8881,1326,88),(-8248,-3016,-38),(-5618,-4026,8),(8284,-2867,11),(7076,-4301,34),(4106,2276,62),(4796,-750,78),(6188,-1763,118),(6120,-6018,16),(9050,4157,80),(8532,6851,150),(-3246,3053,-21),(-3121,-2673,71),(2668,-2237,-32),(2216,2153,81)]:
    place('AzaleaBorder',x,y,170,ang,r(.89,1.46))
for ix in [-1,1]:
    # At the gate of the original main hall
    for j in range(3):
        place('AzaleaBorder',120+ix*1928,-4951+578*j,170,90,.81)
    for j in range(2):
        place('Seigaiha',120+ix*696,-4432+885*j,175,90,1.09)
for i in range(4):
    place('AzaleaBorder',5900,1569+i*1166,170,88,1.19)
    place('AzaleaBorder',7534,1572+i*1165,170,93,1.39)
    for x in [6390,7120]:place('Seigaiha',x,1520+i*1148,174,90,1.412)
for i in range(4):
    place('AzaleaBorder',-8743+i*1108,2281+181*cos(i),169,5*cos(i),1.39)
for cx,cy,angle in [(-5910,3252,31),(-6930,-3546,-13),(5290,-415,70),(8156,-3502,7)]:
    for s in (-1,1):
        p=P((cx,cy,0),radians(angle),635*s)
        q=P(p,radians(angle)+1.571,375)
        place('AzaleaBorder',q[0],q[1],172,angle,.89)

(out/'layout.json').write_text(json.dumps(placed))
