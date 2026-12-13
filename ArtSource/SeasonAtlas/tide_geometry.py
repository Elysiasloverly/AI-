"""Frost Tide. UE centimetres, X follows flight. UV0 encodes face tint and flow.
UV1 and UV2 encode local offsets from each drifting fragment's centre and its phase id.
Run with Python 3 to regenerate the Niagara geometry.
"""
import random
rand=random.Random(1206).uniform
centres={0:(0,0,0)}
import math, json, struct
from pathlib import Path
from math import sin, cos, tau
points=[]; normals=[]; pigments=[]; extent=[]; profile=[]; indices=[]
def delta(a,b):return tuple(x-y for x,y in zip(a,b))
def triangle(vertices,coords,tone,serial):
    a,b,c=vertices
    i,j,k=delta(b,a)
    x,y,z=delta(c,a)
    normal=(j*z-k*y,k*x-i*z,i*y-j*x)
    size=math.hypot(*normal)
    if size<.001:return
    start=len(points)
    for (X,Y,Z),(U,V) in zip(vertices,coords):
        points.append((X*.01,Z*.01,Y*.01))
        normals.append(tuple(normal[i]/size for i in (0,2,1)))
        # Keep the vertical facet coordinate intact through UV quantization.
        pigments.append((tone*2.+U,V))
        dx,dy,dz=delta((X,Y,Z),centres[serial])
        extent.append((dx,dy))
        profile.append((dz,serial))
    indices.append((start,start+2,start+1))
def loft(rows,tones,channel=0):
    n=len(rows)-1
    for i,(prev,nxt) in enumerate(zip(rows,rows[1:])):
        for j,tone in enumerate(tones):
            a,b=prev[j:j+2];c,d=nxt[j:j+2]
            triangle([a,b,d],[(0,i/n),(1,i/n),(1,(i+1)/n)],tone,channel)
            triangle([d,c,a],[(1,(i+1)/n),(0,(i+1)/n),(0,i/n)],tone,channel)


def leading(s):
    return 240*(.112-.54*s*s-.38*s**6)

# One continuous, very thin luminous lip. Two offset rows refract light into sapphire facets.
rows=[]
for i in range(65):
    s=i/32-1
    w=(1-s*s)**.8
    width=(53+5*cos(17*s)+3*sin(27*s))*w
    x=leading(s)
    rows.append([(x-width*f,240*s,4+h*w) for f,h in
                 [(0,0),(.095,3),(.25,9),(.48,14),(.78,9),(.925,7),(1,2),(.67,-3),(0,0)]])
loft(rows,[0,1,2,3,4,5,4,3])

# A prism has an asymmetric cross section and an independent visual axis.
def prism(x,y,z,dx,dy,dz,width,colors,ident=0):
    leng=math.hypot(dx,dy)
    ux,uy=-dy/leng,dx/leng
    p=(x,y,z)
    q=(x+dx,y+dy,z+dz)
    k=rand(.23,.48)
    c=x+dx*k,y+dy*k,z+dz*k
    if ident:centres[ident]=c
    ring=[(c[0]+ux*width*u,c[1]+uy*width*u,c[2]+width*v)
          for u,v in [(1,0),(.06,1.2),(-1,0),(-.16,-.73),(1,0)]]
    for j,(a,b) in enumerate(zip(ring,ring[1:])):
        triangle([p,a,b],[(.45,0),(0,k),(1,k)],colors[j],ident)
        triangle([q,b,a],[(.46,1),(1,k),(0,k)],colors[(j+1)%4],ident)

# Broken scallops, with gaps, following the current down both wings.
for side in [-1,1]:
    for j,s in enumerate([.067,.152,.21,.325,.398,.48,.565,.61,.73,.81,.87]):
        s+=rand(-.018,.018)
        tail=(1-s*s)**.63
        length=(96 if j in [1,4,7,9] else rand(48,71))*tail
        prism(leading(s)-tail*rand(20,37),240*s*side,8,-length,
              side*(rand(12,26)+s*23)*tail,rand(3,21)*tail,rand(8,16)*tail,
              [6,7,3,2] if j%3 else [8,4,2,3])
    for j in range(6):
        s=.13+.125*j
        prism(leading(s)-26,240*s*side,10,-rand(43,74),side*rand(8,29),rand(-6,8),
              rand(1.5,3.1),[1,0,6,3])

# Loose splinters share one mesh draw. Each has its own launch, fall and dissolve phase.
for i in range(1,39):
    s=rand(-.87,.87)
    length=rand(17,42) if i%4==0 else rand(8,22)
    prism(leading(s)-73,240*s,rand(4,21),-length,rand(-5,5)+s*10,rand(-7,7),
          length*rand(.095,.23),[6,1,7,2] if i%5 else [9,0,6,5],i)
def save():
    data=bytearray();views=[];accessors=[]
    for values,fmt,kind in [(points,'fff','VEC3'),(normals,'fff','VEC3'),(pigments,'ff','VEC2'),
                            (extent,'ff','VEC2'),(profile,'ff','VEC2'),(indices,'III','SCALAR')]:
        offs=len(data)
        pack=struct.Struct('<'+fmt).pack
        for val in values:data.extend(pack(*val))
        index=values is indices
        views.append(dict(buffer=0,byteOffset=offs,byteLength=len(data)-offs,target=34963 if index else 34962))
        acc=dict(bufferView=len(accessors),componentType=5125 if index else 5126,count=len(values)*(3 if index else 1),type=kind)
        if values is points:acc.update(min=list(map(min,zip(*points))),max=list(map(max,zip(*points))))
        accessors.append(acc)
    name='SM_Season_FrostTide'
    info=dict(asset=dict(version="2.0",generator="Baka / Frost Tide"),scene=0,scenes=[dict(nodes=[0])],
         nodes=[dict(name=name,mesh=0)],meshes=[dict(name=name,primitives=[dict(attributes=dict(
         POSITION=0,NORMAL=1,TEXCOORD_0=2,TEXCOORD_1=3,TEXCOORD_2=4),indices=5,mode=4)])],
         buffers=[dict(byteLength=len(data))],bufferViews=views,accessors=accessors)
    js=json.dumps(info,separators=(',',':')).encode();js+=b' '*(-len(js)%4)
    out=Path(__file__).parent/'Sculptures'
    out.mkdir(exist_ok=True)
    (out/(name+'.glb')).write_bytes(struct.pack('<4sII',b'glTF',2,28+len(js)+len(data))+
          struct.pack('<I4s',len(js),b'JSON')+js+struct.pack('<I4s',len(data),b'BIN\0')+data)
    print(name,len(indices),'triangles')
if __name__=='__main__':save()
