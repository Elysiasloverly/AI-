"""Original geometry for the Season Atlas garden. Centimetres, Z up, UE 5.9 GLB import."""
import math, random, struct, json
from pathlib import Path
from math import sin,cos,pi,tau,radians,sqrt
rnd=random.Random(3902)
r=rnd.uniform
pick=rnd.choice
here=Path(__file__).resolve().parent
out=here/'Sculptures'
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
    title='SM_Season_'+n
    content=dict(asset=dict(version="2.0",generator="Baka Studio / Season Atlas"),scene=0,scenes=[dict(nodes=[0])],nodes=[dict(name=title,mesh=0)],meshes=[dict(name=title,primitives=[dict(attributes=dict(POSITION=0,NORMAL=1,TEXCOORD_0=2,COLOR_0=3),indices=4,mode=4)])],buffers=[dict(byteLength=len(data))],bufferViews=views,accessors=acc)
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

O=(0,0,0)
def facet(a,b,w,c,hi,ratio=.38):
    axis=sub(b,a)
    radial=norm(cross(axis,(0,0,1) if abs(norm(axis)[2])<.96 else (1,0,0)))
    side=norm(cross(axis,radial))
    m=add(a,mul(axis,ratio))
    pts=[add(m,mul(radial,w)),add(m,mul(side,w*.52)),sub(m,mul(radial,w)),sub(m,mul(side,w*.52))]
    for j,cc in enumerate([c,shade(c,.53),hi,shade(c,1.2)]):
        f([b,pts[j-1],pts[j]],cc)
        f([a,pts[j],pts[j-1]],shade(cc,.72))
def curl(o,angle,rad,dtheta,h,dr,dz,w,c,steps=28,twist=0):
    L=[];R=[]
    for i in range(steps+1):
        t=i/steps; a=angle+t*dtheta; width=w*(.015+sin(pi*t)**.83)
        dist=rad+t*dr; height=h+t*dz+twist*sin(pi*t)
        L.append(P(o,a,dist-width*.5,height+width*.36))
        R.append(P(o,a,dist+width*.5,height-width*.36))
        if i:f([L[i-1],L[i],R[i],R[i-1]],c)
def leaf(o,a,dist,h,w,c):
    tip=P(o,a,dist,h)
    center=P(o,a,dist*.54,h*.62+w*.6)
    for sign in [-1,1]:
        mid=P(center,a+pi/2,sign*w,-w*.48)
        f([o,mid,tip,center],c if sign==1 else shade(c,.74))