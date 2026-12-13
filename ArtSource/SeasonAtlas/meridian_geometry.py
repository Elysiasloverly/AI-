"""A brass and enamel celestial instrument for the boss crown. Units are centimetres."""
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
        dx,dy,dz=(X,Y,Z)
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



def polar(r,a,z,tilt=0,spin=0):
    x,y=r*cos(a),r*sin(a)
    y,z=y*cos(tilt)-z*sin(tilt),y*sin(tilt)+z*cos(tilt)
    return x*cos(spin)-y*sin(spin),x*sin(spin)+y*cos(spin),z

def ring(r,wide,tilt,spin,n,ratio,phase,h,tones):
    for i in range(n):
        rows=[]
        count=max(9,120//n)
        for k in range(count+1):
            u=k/count
            a=tau*(i+u*ratio)/n+phase
            w=wide*(1 if ratio==1 else .085+.915*sin(math.pi*u)**.51)
            rows.append([polar(r+w*f,a,h+w*g,tilt,spin) for f,g in [(-1,0),(-.81,.5),(-.18,.85),(.85,.42),(1,0),(.2,-.37),(-1,0)]])
        loft(rows,tones,i)
def jewel(r,a,z,w,length,tip,tilt=0,spin=0):
    def pt(dr,da,dz):return polar(r+dr,a+da/r,z+dz,tilt,spin)
    mid=[pt(w,0,0),pt(0,w*.85,0),pt(-w,0,0),pt(0,-w*.85,0)]
    crown=pt(0,0,length)
    foot=pt(0,0,-length*tip)
    for j in range(4):
        triangle([crown,mid[j],mid[(j+1)%4]],[(.5,1),(0,0),(1,0)],[1,3,0,4][j],j)
        triangle([foot,mid[(j+1)%4],mid[j]],[(.5,0),(1,1),(0,1)],[3,5,2,0][j],j)
warm=[1,0,2,1,3,5]
cold=[1,3,5,0,4,2]
ring(273,15,0,0,1,1,0,0,warm)
ring(302,3.4,0,0,1,1,0,7,cold)
ring(249,5.5,0,0,8,.72,.115,-6,cold)
for s in [-1,1]:
    ring(341,8,s*.51,.31,3,.92,-s*.5,0,warm if s==1 else cold)
    ring(353,2.4,s*.51,.31,3,.79,-s*.5,0,cold)
ring(160,10,1.28,.41,1,1,0,0,warm)
ring(130,5,1.28,.41,6,.72,0,0,cold)
for i in range(16):
    a=tau*i/16
    if i%4==0:
        jewel(302,a,12,22,68,1.5)
        jewel(302,a,-120,7,16,1.9)
    else:jewel(274,a,0,10,21,.78)
    rows=[]
    for r,w,z in [(279,2,9),(313,18,19),(343,8,27),((443 if i%4==0 else 374),.1,53)]:
        rows.append([polar(r,a+w*d/r,z+w*h) for d,h in [(-1,0),(-.78,.37),(0,.8),(.78,.3),(1,0),(-1,0)]])
    loft(rows,[1,3,5,0,2],i)
# Hollow lantern around an eight-sided crystal. The stars outside it remain independently animated.
for i in range(8):
    a=tau*i/8
    rows=[]
    for z,r,w in [(-113,4,1),(-52,64,15),(0,90,24),(44,62,15),(111,4,1)]:
        rows.append([polar(r+w*h,a+w*d/r,z) for d,h in [(-1,0),(-.78,.32),(0,.65),(.78,.32),(1,0),(-1,0)]])
    loft(rows,[0,4,3,1,5],i)
jewel(45,0,0,43,85,1.)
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
    name='SM_Season_Meridian'
    info=dict(asset=dict(version="2.0",generator="Baka / Meridian"),scene=0,scenes=[dict(nodes=[0])],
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
