from pathlib import Path
import math
W=Path(__file__).parent;D=W;D.mkdir(exist_ok=True)

def crystal(name,rings,n=8):
    vertices=[];faces=[];uv=[]
    for z,r,twist in rings:
        for i in range(n):
            angle=2*math.pi*i/n+twist
            vertices.append((r*math.cos(angle),r*math.sin(angle),z))
            uv.append((i/n,(z-rings[0][0])/(rings[-1][0]-rings[0][0])))
    for j in range(len(rings)-1):
        for i in range(n):
            a=j*n+i;b=j*n+(i+1)%n;c=(j+1)*n+(i+1)%n;d=(j+1)*n+i
            faces.extend([(a,b,c),(a,c,d)])
    faces.extend([(0,i+1,i)for i in range(1,n-1)])
    base=(len(rings)-1)*n;faces.extend([(base,base+i,base+i+1)for i in range(1,n-1)])
    write(name,vertices,uv,faces)

def write(name,vertices,uv,faces):
    out=['o '+name,'s off']
    out+=['v %.6f %.6f %.6f'%v for v in vertices]
    out+=['vt %.6f %.6f'%v for v in uv]
    out+=['f '+' '.join(f'{i+1}/{i+1}'for i in f)for f in faces]
    (D/(name+'.obj')).write_text('\n'.join(out)+'\n',encoding='utf-8')

crystal('SM_BossIceCocoon',[(-50,24,0),(-34,47,0),(19,50,0),(43,31,0),(61,.5,0)],8)
crystal('SM_BossIceShard',[(-50,8,0),(-25,23,0),(8,19,0),(50,.2,0)],5)
crystal('SM_BossRevivalEssence',[(-50,.2,0),(-11,34,0),(12,34,0),(50,.2,0)],6)
verts=[];uv=[];faces=[]
for angle in (0,math.pi/3,math.pi*2/3):
    x,y=math.cos(angle)*35,math.sin(angle)*35
    start=len(verts);verts.extend([(-x,-y,-50),(x,y,-50),(x,y,50),(-x,-y,50)])
    uv.extend([(0,0),(1,0),(1,1),(0,1)]);faces.extend([(start,start+1,start+2),(start,start+2,start+3)])
write('SM_BossEssenceLightTrail',verts,uv,faces)
print('Created four original faceted ice/essence meshes.')
