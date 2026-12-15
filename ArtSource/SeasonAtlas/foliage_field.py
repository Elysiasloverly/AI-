"""Offline foliage coverage for BattleCel. Numerical RGBA data, one channel per planting plan.
Run in an external Python with NumPy. UV covers +/- 13312 cm from world origin.
The four channels are cherry, old-growth, bamboo and larch. White = leaf cover.
"""
import json, math, struct, zlib
from pathlib import Path
import numpy as np

HERE = Path(__file__).resolve().parent
SIZE, STEP = 4096, 6.5
# Radius is the spread of the projected foliage, including outer sprays, in cm.
PLANS = (
    ('SakuraShrine','FloweringCherry',1035, -70,-21),
    ('Forest','GoldenBough',1160, 29,-45),
    ('MoonBamboo','WishGrove',545, 19,-79),
    ('MistyIceLake','Larch',285, 0,0),
)

def cover(field, points, value):
    # Evaluate elliptical leaf groups in small batches, keeping their branch orientation.
    if not points:return
    points=np.asarray(points,np.float32)
    r=np.ceil(np.max(points[:,2:4],axis=1)).astype('i')+2
    for lo,hi in [(0,8),(8,16),(16,28),(28,48),(48,88),(88,180)]:
        group=points[(r>lo)&(r<=hi)]
        if len(group)==0:continue
        gy,gx=np.mgrid[-hi:hi+1,-hi:hi+1].reshape(2,-1).astype('i')
        for part in np.array_split(group,1+len(group)*len(gx)//350000):
            if not len(part):continue
            x,y,a,b,angle,strength=part.T[:,:,None]
            px=gx+x.astype('i')
            py=gy+y.astype('i')
            s,c=np.sin(angle),np.cos(angle)
            dx,dy=px-x,py-y
            along=(dx*c+dy*s)/a
            across=(dx*s-dy*c)/b
            # Pointed leaf tips and a fork on either side of the central vein.
            across += .19*along**2
            dist=along*along+across*across+.82*np.abs(along*across)
            dist += .21*np.sin(9.*along+2.*across+angle)*np.abs(across)
            good=(dist<1.12)&(px>=0)&(py>=0)&(px<SIZE)&(py<SIZE)
            weight=strength*np.minimum(1.,(1.12-dist)*3.0)
            np.maximum.at(field,(py[good],px[good]),(weight[good]*value).astype(np.uint8))

def channel(index,plan):
    theme,tree,spread,ox,oy=plan
    field=np.zeros((SIZE,SIZE),np.uint8)
    rng=np.random.default_rng(1297+index)
    rand=rng.uniform
    for model,x,y,z,yaw,scale in json.loads((HERE/(theme+'.json')).read_text()):
        if model!=tree:continue
        angle=math.radians(yaw)
        ca,sa=math.cos(angle),math.sin(angle)
        x=SIZE/2+(x+scale*(ox*ca-oy*sa))/STEP
        y=SIZE/2+(y+scale*(ox*sa+oy*ca))/STEP
        size=spread*scale/STEP
        # A crown has several spreading boughs, each supporting smaller fans.
        # Negative space between fans remains bright, even under a large tree.
        masses,leaves,gaps=[],[],[]
        def unit(t):return math.cos(t),math.sin(t)
        count=(9,10,7,8)[index]
        for i in range(count):
            theta=angle+(i+rand(-.19,.19))*math.tau/count
            reach=rand(.62,1.11)*size
            tx,ty=unit(theta)
            for j in range(5):
                along=reach*(.12+.187*j+rand(-.05,.065))
                side=rand(.04,.22)*reach*(1 if (i+j)%2 else -1)
                cx,cy=x+tx*along-ty*side,y+ty*along+tx*side
                heading=theta+math.copysign(rand(.23,.91),side)
                w=rand(.115,.235)*size
                if index==2:w*=.71
                if index==3:w*=.76
                masses.append((cx,cy,w*1.35,w*.91,heading,rand(.17,.39)))
                for k in range(12 if index<2 else 7):
                    t=rand(-math.pi,math.pi)
                    h=rand(.12,1.19)*w
                    u,v=unit(heading+t)
                    bx,by=cx+u*h,cy+v*h
                    a=w*rand(.18,.53)
                    b=a*rand(.54,.91)
                    masses.append((bx,by,a,b,heading+t*.43,rand(.52,.95)))
                    for m in range(8):
                        leafAngle=heading+rand(-1.24,1.24)
                        f=rand(.53,1.79)*a
                        lx,ly=unit(leafAngle)
                        length=rand(.11,.29)*w
                        leaves.append((bx+lx*f,by+ly*f,length,length*rand(.33,.64),leafAngle,rand(.69,1.)))
                for k in range(15):
                    t=rand(0,math.tau)
                    u,v=unit(t)
                    span=rand(.085,.215)*w
                    gaps.append((cx+u*w*rand(.37,1.29),cy+v*w*rand(.44,1.24),span,span*rand(.48,.88),heading+t,rand(.55,1.)))
        cover(field,masses,255)
        cover(field,leaves,255)
        cut=np.zeros_like(field)
        cover(cut,gaps,255)
        w=int(1.6*size+4)
        sl=np.s_[max(0,int(y)-w):int(y)+w,max(0,int(x)-w):int(x)+w]
        field[sl]=(field[sl].astype('f')*(1.-.92*cut[sl]/255.)).astype('u1')
    # Finite angular size of the sun, filtered once offline.
    f=field.astype('f')
    for ax in (0,1):
        f=(3*f+np.roll(f,1,ax)+np.roll(f,-1,ax))/5.
    print(theme, 'cover', round(float((f>94).mean()),4),flush=True)
    return np.rint(f).astype('u1')

def chunk(tag,data):
    return struct.pack('>I',len(data))+tag+data+struct.pack('>I',zlib.crc32(tag+data))

if __name__=='__main__':
    texels=np.stack([channel(i,p) for i,p in enumerate(PLANS)],axis=-1)
    # Alpha stores a fourth coverage channel. Avoid transparent-pixel RGB infill on import.
    np.maximum(texels[:,:,3],1,out=texels[:,:,3])
    raw=b''.join(b'\0'+row.tobytes() for row in texels)
    path=HERE/'T_CanopyField.png'
    path.write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',SIZE,SIZE,8,6,0,0,0))+
                     chunk(b'IDAT',zlib.compress(raw,5))+chunk(b'IEND',b''))
