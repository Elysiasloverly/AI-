"""A faceted ice spire, six outriders, a chipped foot and ballistic splinters.
Run with Python 3 to rebuild the source GLB. Positions are centimetres in Z-up UE space.
"""
import math, random, json, struct
from pathlib import Path
from math import sin, cos, tau
rng=random.Random(49167)
R=rng.uniform
points=[]; normals=[]; pigments=[]; extent=[]; profile=[]; indices=[]
def ray(a,r,h):return cos(a)*r,sin(a)*r,h
def add(u,v):return tuple(x+y for x,y in zip(u,v))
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
        extent.append((X,Y))
        profile.append((Z,serial))
    indices.append((start,start+2,start+1))
def crystal(serial,base,reach,width,tall,angle,k=6):
    chip=serial>=24
    twist=R(0,tau)
    rings=[]
    for f,radius in ((0,.19),(.22,1.),(.68,.62)):
        ring=[]
        for q in range(k):
            a=twist+tau*q/k
            h=f+(R(-.115,.1) if f>.4 else 0)
            pos=add(base,ray(angle,reach*(h**1.3),tall*h))
            ring.append(add(pos,(cos(a)*width*radius,sin(a)*width*radius,0)))
        rings.append(ring)
    tip=add(base,ray(angle,reach,tall))
    for q in range(k):
        tone=(q*3+serial*7)%8
        if chip:tone=8+q%3
        for j in (0,1):
            v0,v1=[0.,.22,.68][j:j+2]
            l,r=rings[j][q-1],rings[j][q]
            u,v=rings[j+1][q-1],rings[j+1][q]
            triangle((l,r,u),((0,v0),(1,v0),(0,v1)),tone,serial)
            triangle((u,r,v),((0,v1),(1,v0),(1,v1)),tone,serial)
        triangle((rings[2][q-1],rings[2][q],tip),((0,.68),(1,.68),(.5,1.)),tone,serial)
# One long asymmetric prismatic point and two staggered layers of slanting crystal.
crystal(0,(0,0,-13),79,85,852,.72,7)
for i in range(6):
    a=tau*i/6+.17
    crystal(i+1,ray(a,29,-16),R(166,243),R(53,73),[542,407,649,456,624,357][i],a,5)
for i in range(12):
    a=tau*(i+.21)/12
    crystal(7+i,ray(a,52,-8),R(98,231),R(23,47),R(117,326),a,5)
for i in range(39):
    a=i*2.39996
    crystal(24+i,ray(a,R(190,465),R(120,647)),R(12,67),R(6,18),R(11,80),a,4)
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
    name='SM_Season_FrostBloom'
    info=dict(asset=dict(version="2.0",generator="Baka / Frost Pursuit"),scene=0,scenes=[dict(nodes=[0])],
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