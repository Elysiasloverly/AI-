"""Re-fit the project's Bow Fairy plush. Run with Python 3 + NumPy.
Work in local UE centimeters, face +Y. The two render sizes use the same seam curves.
"""
from pathlib import Path
import struct, json
import numpy as np
from numpy import sin, cos, pi, exp, abs, clip, maximum as mx
here = Path(__file__).resolve().parent
tau = 2*pi
NAME = 'SM_Blue_Bow_Fairy_Snowbell'
# Retain part IDs in the mesh UVs so existing materials can still recognise them.
FACE,HAND,CAP,FRINGE,LOCK,BOW=range(6)
CROWN,SATIN,SKIRT,LACE,BLOUSE,SCARLET=range(7,13)
BOOT,SHARD,BLUE,ROSE,SOCK=14,16,18,22,25

def source():
    # The three soft patches are extracted from material slot 0 of the project's
    # 06_Blue_Bow_Fairy_UEFixed.fbx, with the FBX axis change already applied.
    with np.load(here/'SewnBase.npz') as pieces:
        return pieces['points'],pieces['triangles']

def vec(*coords):return np.stack(np.broadcast_arrays(*coords),axis=-1)
def norm(a):return a/mx(1.e-12,np.linalg.norm(a,axis=-1,keepdims=True))
def ramp(t,a,b):
    u=clip((t-a)/(b-a),0,1)
    return u*u*(3-2*u)
def pwr(x,a):return np.sign(x)*abs(x)**a
def samples(n):return np.linspace(0.,1.,n+1)
def count(n,k=.50,minimum=4):return max(minimum,int(round(n*k))) if far else n

def append(P,F,UV,kind,extra=1,wrap=False):
    p=np.asarray(P).reshape(-1,3)
    f=np.asarray(F).reshape(-1,3)
    fn=np.cross(p[f[:,1]]-p[f[:,0]],p[f[:,2]]-p[f[:,0]])
    good=np.linalg.norm(fn,axis=-1)>1.e-8
    fn=fn[good];f=f[good]
    N=np.zeros_like(p)
    for k in range(3):np.add.at(N,f[:,k],fn)
    # Weld only smooth normals, leaving UVs and hard crystal facets independent.
    if wrap:
        ns=N.reshape(P.shape)
        p2=p.reshape(P.shape)
        a=ns[:,0]+ns[:,-1]
        ns[:,0]=ns[:,-1]=a
        for i in [0,-1]:
            if np.ptp(p2[i],axis=0).max()<1.e-5:ns[i]=ns[i].sum(axis=0)
    idx=np.unique(f)
    lut=np.empty(len(p),dtype=int);lut[idx]=np.arange(len(idx))
    a=np.broadcast_to(extra,P.shape[:-1]).reshape(-1)[idx]
    batches.append((p[idx],lut[f],norm(N[idx]),UV.reshape(-1,2)[idx],np.full(len(idx),kind),a))

def grid(kind,U,V,func,reverse=False,wrap=True,aa=1):
    u,v=np.meshgrid(samples(U),samples(V))
    p=func(u,v)
    a=np.arange((U+1)*(V+1)).reshape(V+1,U+1)[:-1,:-1]
    f=np.stack((a,a+1,a+U+2,a,a+U+2,a+U+1),-1).reshape(-1,3)
    append(p,f[:,::-1] if reverse else f,vec(u,v),kind,aa(u,v) if callable(aa) else aa,wrap)

def ell(k,center,radii,nu=32,nv=18,rot=0,s=.98,aa=1):
    def form(u,v):
        a,b=tau*u,pi*(v-.5)
        x,y,z=[pwr(t,s)*r for t,r in zip([cos(a)*cos(b),sin(a)*cos(b),sin(b)],radii)]
        return vec(x*cos(rot)-z*sin(rot),y,z*cos(rot)+x*sin(rot))+center
    grid(k,count(nu),count(nv),form,aa=aa)

def curve(points,t):
    # Clamped Catmull-Rom through seam and dart landmarks.
    p=np.array(points,dtype=float)
    d=t*(len(p)-1);j=np.minimum(d.astype(int),len(p)-2)
    d=(d-j)[...,None]
    a,b,c,e=p[mx(0,j-1)],p[j],p[j+1],p[np.minimum(len(p)-1,j+2)]
    return b+.5*d*((c-a)+d*((2*a-5*b+4*c-e)+d*(3*b-3*c+e-a)))

def skin():
    # Retain the original three sewn skin patches, reshape the cheeks around the mouth,
    # and broaden the hands at the mittens. Eye decoration follows this surface in the shader.
    raw,ids=fbx
    for hand in [False,True]:
        fs=ids[(raw[ids[:,0],2]<17)==hand]
        idx,local=np.unique(fs,return_inverse=True)
        p=raw[idx].copy()
        x,y,z=p.T
        if hand:
            t=clip((16.13-z)/7.56,0,1)
            x[:]=x*1.027
            y[:]=y*(1.04+.12*t)+.87*t
            z[:]=z-.28*t
            kind=HAND
        else:
            x[:]*=1.07+.046*exp(-((z-24)/3.3)**2)
            y[:]=y*1.085+.15
            z[:]=29.2+(z-29.2)*.993
            kind=FACE
        append(p,local.reshape(-1,3),vec(x/27+.5,z/48),kind)


def hair():
    def crown(u,v):
        th=tau*u
        phi=(1.177+1.42*ramp(1-cos(th),.10,1.5))*v
        return vec(13.99*sin(th)*sin(phi),-1.93+12.09*cos(th)*sin(phi),30.0+13.75*cos(phi))
    grid(CAP,count(80),count(32),crown)

    def lock(frames,ax=0,flavor=FRINGE,band=1.,rows=28):
        def form(u,v):
            x,y,z,w,h=np.moveaxis(curve(frames,v),-1,0)
            angle=tau*u
            a=pwr(cos(angle),.78)*mx(.005,w)
            b=pwr(sin(angle),.84)*mx(.008,h)
            b-=a*a*.071
            return vec(x+a*cos(ax)+b*sin(ax),y+b*cos(ax)-a*sin(ax),z-.12*abs(a))
        grid(flavor,count(24,.52),count(rows,.54),form,reverse=True,aa=band)
    # Broad, softly overlapping locks leave a round bob at game-camera distance.
    for i,th in enumerate(np.linspace(.91,tau-.91,12)):
        sn,cs=sin(th),cos(th)
        s=(1 if sn>0 else -1)
        zbot=20.99+1.23*cs+.43*cos(6.7*th)
        w=3.55+.18*cos(5*th)
        def node(r,z,width,height,lean):
            return [14.42*sn*r+lean*cs,-2+12.34*cs*r-lean*sn,z,width,height]
        lock([node(.421,42.32,.28,.15,-s*.51),node(.90,37.2,w*.96,1.2,-s*.68),
              node(1.,32.6,w,1.32,0),node(1,27.6,w,1.24,s*.73),
              node(.937,zbot+2.4,w*.78,1.21,s*.67),node(.86,zbot,.04,.04,-s*.36)],th,LOCK,.963+.018*(i%3),24)
    for s in (-1,1):
        def mirror(nodes):return [(s*x,y,z,w,h) for x,y,z,w,h in nodes]
        # Round side locks frame the cheeks without covering the eyes.
        lock(mirror([(7.1,3.1,41,.08,.05),(10.6,4.66,37,2.5,1.22),(12.21,5.95,31.85,3.5,1.78),
                     (12.32,5.7,27.38,3.,1.9),(11.25,5.74,23.9,2.34,1.55),(9.62,5.88,21.9,.04,.03)]),s*.74,LOCK,.99)
        lock(mirror([(3.15,.48,42.4,.1,.04),(4.78,5.2,41.32,2.43,1.76),(6.95,8.,38.,3.65,2.33),
                     (7.76,8.64,34.5,3.23,2.02),(8.33,8.2,31.59,1.86,1.33),(9.57,7.31,28.41,.03,.04)]),s*.47,FRINGE,1.01)
        lock(mirror([(6.5,.45,41.8,.08,.06),(9.73,4.53,39.37,2.39,1.26),(11.81,6.33,35.63,3.0,1.77),
                     (12.9,5.9,32.25,2.26,1.44),(13.2,5.43,30.77,1.05,1.),(13.53,5.13,29.71,.02,.02)]),s*.83,FRINGE,.96,23)
    # A single broad, almost centred point above the bridge of the nose.
    lock([(.23,1.85,42.77,.05,.04),(.14,5.8,42.31,2.76,1.21),(-.05,9.29,39.56,4.37,1.9),
          (-.26,10.29,36.63,4.20,2.01),(-.06,10.37,33.84,2.98,1.76),(.38,10.32,31.28,1.24,1.00),
          (.64,9.82,29.83,.03,.03)],-.03,FRINGE,1.012,34)

def ribbon(origin,scale,k,angle=0):
    # A single broad fold in each padded lobe.
    big=k==BOW
    for s in (-1,1):
        def at(a,t):
            sl=sin(a);c=cos(a)
            b=ramp(t,.867,1.)
            w=(2.04+6.98*t**.89)*(1-.98*b**2)
            x=1.+14.49*t
            z=.73*t+1.47*sin(t*1.71)+w*pwr(c,.73)
            y=-1.62*t+1.37*t*t+(1.-.78*b)*pwr(sl,.62)*(1.94+.99*t)
            y+=.28*cos(c*4.2)*sin(pi*t)**.76+.23*abs(c)**2*t
            return vec(s*x*cos(angle)-z*sin(angle),y,z*cos(angle)+s*x*sin(angle))*scale+origin
        grid(k,count(48 if big else 28,.52),count(30 if big else 16),
             lambda u,v:at(u*tau,v),reverse=s>0,aa=lambda u,v:.90+.10*ramp(v,.06,.43))
    # A single smooth knot, visible from the top-down battle camera.
    if big:
        ell(k,origin+[0.,.21,1.12],[2.29,2.7,3.27],36,22,s=.93)
    else:
        ell(k,origin+np.array([0,1.26,.1])*scale,np.array([2.34,2.53,3.18])*scale,20,14,s=.84)
        for s in (-1,1):
            def tail(u,v):
                t=2*u-1
                return vec(s*(.59+1.22*v+t*(.5+.56*v)),origin[1]+.06+.24*sin(pi*v)+.19*t,origin[2]-.1-3.2*v+.83*v*(1-abs(t)))
            grid(ROSE,10,14,tail,reverse=s<0,wrap=False)

def dress():
    def tunic(u,v):
        a=tau*u
        w=6.1+1.81*v+.51*sin(pi*v)
        return vec(w*sin(a),-1.36+w*.708*cos(a),19.3-10.1*v)
    grid(SATIN,count(64),count(18),tunic)
    def collar(u,v):
        a=tau*u
        r=4.2+2.77*v-.25*v*cos(a*14)
        return vec(r*sin(a),-1.12+.84*r*cos(a),19.77-2.55*v+.92*v*abs(sin(a))+.45*v*cos(a*2.))
    grid(BLOUSE,count(88,.64),count(10),collar)
    # One white scalloped petticoat under a blue shell with broad, soft folds.
    for k in (SKIRT,LACE):
        def fold(u,v):
            a=tau*u
            f=cos(12*a-.28*v)+.10*sin(5*a)
            g=.53*sin(v*pi*.9)
            if k==SKIRT:
                r=7.25+6.19*v+g+f*(.10+v*.34)
                z=9.9-4.91*v+.16*f*v+.47*cos(2*a)*v
            else:
                r=10.18+5.39*v+g*.71+.29*f+.095*cos(24*a)*v
                z=6.53-4.48*v+.21*f+.46*cos(2*a)+.36*cos(24*a)*v*v
            return vec(r*sin(a),-1.84-.38*v+r*.753*cos(a),z)
        grid(k,count(144 if k==SKIRT else 168,.57),count(14 if k==SKIRT else 12),fold)
    def belt(u,v):
        a=tau*u
        r=8.09+.25*sin(v*pi)
        return vec(r*sin(a),-1.44+.735*r*cos(a),10.94-1.5*v+.15*cos(a*2))
    grid(CROWN,count(60),count(8),belt)
    for s in (-1,1):
        # Small round, untrimmed puff sleeves.
        def puff(u,v):
            a=tau*u
            r=3.31*sin(pi*v)**.81
            x=r*sin(a)
            z=3.85*cos(pi*v)
            return vec(s*(8.66+x*.9-z*.43),-.35+.86*v+r*cos(a),15.93+z*.9+x*.43)
        grid(BLOUSE,count(48),count(18),puff,reverse=s<0)
        # Plain rounded feet with a soft seam where they meet the white socks.
        ell(SOCK,[s*6.41,6.44,3.74],[3.12,4.21,3.25],36,20)
        def shoe(u,v):
            a=tau*u
            phi=v*pi
            x=3.51*pwr(sin(a)*sin(phi),.86)
            z=3.45*pwr(cos(a)*sin(phi),.85)
            y=4.44*pwr(cos(phi),.83)
            z-=.29*y/4.
            return vec(s*(6.79+x+.114*y),9.16+y,4.02+z)
        grid(BOOT,count(52),count(26),shoe,reverse=s>0)
    ribbon(np.array([0,4.68,16.94]),.232,SCARLET)

def flight():
    # Each wing has a folded spine with tapered facets, opaque even against a pale sky.
    for s in (-1,1):
        for i,(dx,dz,half) in enumerate([(11.9,6.41,1.97),(12.74,1.08,2.17),(8.52,-5.43,1.82)]):
            org=np.array([s*4.61,-6.58,13.12-i*.45])
            right=np.array([-s*dz,0,dx])/np.hypot(dx,dz)
            def pt(t,w,h):return org+np.array([dx*s,-4.7,dz])*t+right*(w*half)+[0,h,0]
            edge=[(0.,0),(.19,-.5),(.76,-.92),(1.,0),(.81,1.),(.28,.81)]
            outline=[pt(t,w,0) for t,w in edge]
            for side in [1,-1]:
                q=pt(.59,-.12,side*.55)
                for n in range(len(edge)):
                    face=np.array([q,outline[n-1],outline[n]])
                    A,B=face[1:]
                    indices=np.array([[0,1,2]])
                    if np.cross(A-q,B-q)[1]*side<0:indices=indices[:,::-1]
                    uv=np.array([(.59,.5),edge[n-1],edge[n]])
                    append(face,indices,uv,SHARD,[1.,.96,.93,1.,.96,.99][n])
        ell(BLUE,[s*5,-7.81,13.24],[1.68,1.14,2.94],28,16,.76*s)

def export(dest):
    buf=bytearray()
    views,access=[],[]
    def attr(A,kind,idx=False):
        a=np.ascontiguousarray(A,dtype='<u4' if idx else '<f4')
        i=len(views)
        views.append(dict(buffer=0,byteOffset=len(buf),byteLength=a.nbytes,target=34963 if idx else 34962))
        desc=dict(bufferView=i,componentType=5125 if idx else 5126,count=len(a),type=kind)
        if kind=='VEC3':desc.update(min=a.min(0).tolist(),max=a.max(0).tolist())
        access.append(desc)
        buf.extend(a.tobytes())
        return i
    off=0
    tri=[]
    for p,f,n,uv,k,c in batches:
        tri.append(f[:,::-1]+off)
        off+=len(p)
    P,_,N,UV,K,C=[np.concatenate(row) for row in zip(*batches)]
    indices=np.concatenate(tri).reshape(-1)
    assert np.isfinite(P).all() and np.isfinite(N).all()
    print(dest,len(P),'vertices',len(indices)//3,'triangles',P.min(0).round(2),P.max(0).round(2))
    attrs=dict(POSITION=attr(P[:,[0,2,1]]*.01,'VEC3'),NORMAL=attr(N[:,[0,2,1]],'VEC3'),
        TEXCOORD_0=attr(UV,'VEC2'),TEXCOORD_1=attr(P[:,:2],'VEC2'),
        TEXCOORD_2=attr(vec(P[:,2],K),'VEC2'),TEXCOORD_3=attr(vec(C,C*0),'VEC2'))
    prim=dict(attributes=attrs,indices=attr(indices,'SCALAR',True),mode=4,material=0)
    model=dict(asset=dict(version='2.0',generator='Baka / Snowbell'),scene=0,scenes=[dict(nodes=[0])],
        nodes=[dict(name=dest.stem,mesh=0)],meshes=[dict(name=dest.stem,primitives=[prim])],
        materials=[dict(name='Plush')],accessors=access,bufferViews=views,buffers=[dict(byteLength=len(buf))])
    js=json.dumps(model,separators=(',',':')).encode()
    js+=b' '*(-len(js)%4)
    dest.write_bytes(struct.pack('<4s4I',b'glTF',2,28+len(js)+len(buf),len(js),0x4E4F534A)+js+struct.pack('<I4s',len(buf),b'BIN\0')+buf)

if __name__=='__main__':
    fbx=source()
    for far in [False,True]:
        batches=[]
        skin()
        hair()
        ribbon(np.array([0.,-1.95,41.58]),1.,BOW,.012)
        dress()
        flight()
        export(here/(NAME+('_Far' if far else '')+'.glb'))
