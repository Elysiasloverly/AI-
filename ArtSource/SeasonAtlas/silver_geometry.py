"""Silver Moon. Run with Python 3 to rebuild the single-slot Niagara ornament.
XY in orbit space, +X inwards, +Y trailing. UV0 carries pigment band and enamel coordinates.
"""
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
        extent.append((X,Y))
        profile.append((Z,serial))
    indices.append((start,start+2,start+1))
def loft(rows,tones,channel=0):
    n=len(rows)-1
    for i,(prev,nxt) in enumerate(zip(rows,rows[1:])):
        for j,tone in enumerate(tones):
            a,b=prev[j:j+2];c,d=nxt[j:j+2]
            triangle([a,b,d],[(0,i/n),(1,i/n),(1,(i+1)/n)],tone,channel)
            triangle([d,c,a],[(1,(i+1)/n),(0,(i+1)/n),(0,i/n)],tone,channel)

# The white rim, cold facets, indigo inlay and wire trim all meet at a single tapered tip.
for side in (1,-1):
    rows=[]
    for i in range(39):
        s=i/38
        a=s*2-1
        y=84*a+5
        x=-34+76*a*a+9*a
        w=39*(1-a*a)**.81*(1-.29*a)
        h=side*6.5*(1-a*a)
        rows.append([(x+u*w,y,z*h) for u,z in [
            (0,0),(.062,.17),(.26,.63),(.48,.99),(.6,.76),
            (.67,.65),(.715,.76),(.88,.8),(.933,.63),(1,0)]])
    loft(rows,[0,1,2,3,4,5,6,5,0])
    # Split inner quills join the raised setting, leaving a sliver of sky through the centre.
    for sign in (-1,1):
        rows=[]
        for i in range(17):
            s=i/16
            y=sign*(2+(55 if sign<0 else 64)*s)
            x=3+42*s*s+3*s*sign
            w=16*(1-s)**.77
            rows.append([(x+u*w,y,side*(2+z*w*.36)) for u,z in [(0,0),(.20,.4),(.86,1),(1,0)]])
        loft(rows,[5,6,1])
    # Star-shaped bezel and a cut jade centre. Paired faces allow the ornament to bank.
    loops=[]
    for radius,z,ratio in [(23,3,.46),(23,6,.46),(18,10,.46),(11.4,10,.69),
                            (9.2,10.7,.77),(5.5,14,.92),(0,16,1)]:
        loop=[]
        for i in range(9):
            a=i*tau/8
            r=radius*(ratio if i%2 else 1)
            loop.append((2+r*cos(a),r*1.23*sin(a),side*z))
        loops.append(loop)
    for i,(prev,nxt) in enumerate(zip(loops,loops[1:])):
        for j in range(8):
            a,b=prev[j:j+2];c,d=nxt[j:j+2]
            tone=[0,5 if j%2 else 7,7 if j%2 else 5,0,8 if j%2 else 9,9][i]
            triangle([a,b,d],[(0,j/8),(1,j/8),(1,(j+1)/8)],tone,0)
            triangle([d,c,a],[(1,(j+1)/8),(0,(j+1)/8),(0,j/8)],tone,0)
# Flowing red silk with a forked end. The material billows it in Z without moving the mount.
for k in range(2):
    rows=[]
    for i in range(31):
        s=i/30
        y=6+(113-19*k)*s
        x=10+53*s*s+(10+5*k)*sin(7*s-.46*k)+k*(5+4*s)
        w=(10-4*k)*(1-s**3)*(.8+.21*cos(s*11))
        z=6+4*k+6*sin(9*s+k)
        rows.append([(x+w*u,y,z+u*w*.45*cos(10*s)) for u in [-.5,-.38,.39,.5]])
    loft(rows,[7,10+k,11],k+1)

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
    name='SM_Season_SilverMoon'
    info=dict(asset=dict(version="2.0",generator="Baka / Silver Moon"),scene=0,scenes=[dict(nodes=[0])],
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
