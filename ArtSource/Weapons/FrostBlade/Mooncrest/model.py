"""Mooncrest. Run with Python 3, then run the adjacent install.py in UE.
The local X axis is the established animation axis. Y measures screen width at rest.
Each triangle has its own UV pigment index so facets stay crisp without textures.
"""
from math import sin, cos, tau, pi, hypot
from pathlib import Path
import json
import struct

NAME = 'SM_FrostMoon_Mooncrest'
METAL, SILK = [], []
# Material regions, shared with Mooncrest.hlsl
INK, BLUE, PEWTER, SILVER, RIM, GRIP, LACE, GEM, GLOW, GLASS, FOIL, ENAMEL = range(12)


def mix(a, b, f):
    return tuple(x+(y-x)*f for x,y in zip(a,b))


def tri(face, slot, st=((0,0),(1,0),(.5,1)), group=METAL):
    a,b,c = face
    i,j,k = (v-u for u,v in zip(a,b))
    f,g,h = (v-u for u,v in zip(a,c))
    normal = j*h-k*g, k*f-i*h, i*g-j*f
    length = hypot(*normal)
    if length < .0001:
        return
    for m in (0,2,1):
        x,y,z = face[m]
        u,v = st[m]
        group.append(((x*.01,z*.01,y*.01), tuple(normal[n]/length for n in (0,2,1)),
                      (slot*2+u,v), (x*.01,y*.01), (z*.01,0.)))


def skin(rows, tones, group=METAL):
    # Each row is an ordered cross section. Faces connect adjacent rows.
    count = len(rows)-1
    for i,(prev,nxt) in enumerate(zip(rows,rows[1:])):
        for j,tone in enumerate(tones):
            a,b = prev[j:j+2]
            d,c = nxt[j:j+2]
            v,w = i/count,(i+1)/count
            tri([a,b,c],tone,[(0,v),(1,v),(1,w)],group)
            tri([a,c,d],tone,[(0,v),(1,w),(0,w)],group)


def lathe(points, tones, steps=12):
    for j in range(steps):
        angles = [tau/steps*(j-.5),tau/steps*(j+.5)]
        rows = [[(x,r*cos(a),r*sin(a)) for x,r in points] for a in angles]
        skin(rows,tones)


def jewel(x,y,z,l,w,h,face,sz=1):
    # Cut table, crown, girdle and pavilion. Crown facets do not lie in one plane.
    edge = [(-1,0),(-.13,.96),(.17,.92),(1,0),(.17,-.92),(-.13,-.96)]
    ring = [(x+i*l,y+j*w,z) for i,j in edge]
    deck = [(x+(i*.46-.09)*l,y+j*.48*w,z+sz*h*.68) for i,j in edge]
    for i in range(len(edge)):
        a,b,c,d = ring[i-1],ring[i],deck[i],deck[i-1]
        tri([a,b,c],face)
        tri([c,d,a],face)
        tri([c,d,(x-.14*l,y,z+sz*h)],face)
        tri([b,a,(x,y,z-sz*h*.48)],face)


def stroke(path, side, face, tones=(BLUE,PEWTER,SILVER,RIM,BLUE)):
    # An arched, knife-edged silver leaf with raised spine and dark underside.
    rows = []
    for i,(x,y,z,w,h) in enumerate(path):
        xp,yp = path[max(i-1,0)][:2]
        xn,yn = path[min(i+1,len(path)-1)][:2]
        length = hypot(yn-yp,xn-xp)
        dx,dy = (yn-yp)*w/length, (xp-xn)*w/length
        rows.append([(x+dx*t,side*(y+dy*t),face*(z+h*k)) for t,k in
                     [(-1,0),(-.79,.55),(.22,1),(.83,.47),(1,0),(0,-.61),(-1,0)]])
    skin(rows,(*tones,INK))


def iceblade():
    # A flat optical plane between two folded silver edges and a proud central ridge.
    stations = [(52,6.3,2),(59,8.1,2.5),(64,11.6,2.96),(70,10.1,3.05),
                (77,9.45,3.),(82,10.05,3.),(122,9.85,2.83),(151,9.43,2.7),
                (166,8.9,2.45),(173,7.35,2.28),(190,0,0)]
    for face in (-1,1):
        rows = []
        for x,w,h in stations:
            rows.append([(x,y*w,z*h*face) for y,z in [
                (-1,0),(-.956,.21),(-.785,.69),(-.745,.70),(-.057,.965),
                (0,1),(.057,.965),(.745,.70),(.785,.69),(.956,.21),(1,0)]])
        skin(rows,[INK,FOIL,BLUE,GLASS,FOIL,SILVER,GLASS,RIM,FOIL,INK])
        for side in (-1,1):
            # Long, recessed filigree at the shoulder and an echo near the tip.
            stroke([(63,7.9,2.1,1.6,.9),(69,8.45,2.35,1.1,.7),
                    (77,5.9,2.9,1.,.49),(86,2.6,3.04,.64,.45),(97,0,3.1,.06,.1)],
                   side,face,(INK,BLUE,SILVER,FOIL,INK))
            stroke([(154,.0,2.9,.01,.04),(159,1.95,2.84,.34,.31),(164,2.4,2.58,.5,.28),
                    (174,0,2.45,.035,.08)],side,face,(INK,BLUE,SILVER,FOIL,INK))
        jewel(82,0,3.4*face,7.1,2.5,.95,BLUE,face)
        jewel(82,0,4.2*face,4.4,1.40,.96,GLOW,face)
        jewel(161,0,2.96*face,4.3,1.19,.58,ENAMEL,face)


def handle():
    lathe([(1,0),(1,3.4),(6,3.8),(14,3.36),(30,3.27),(42,4.15),(49,5.8),(49,0)],
          [INK,BLUE,GRIP,GRIP,GRIP,BLUE,BLUE])
    for x,r in [(3,4.15),(6.6,4.21),(39.7,4.8),(43,5.2)]:
        lathe([(x-1,r-1.5),(x-.69,r-.22),(x,r),(x+.6,r-.21),(x+1.18,r-1)],
              [INK,PEWTER,RIM,BLUE])
    # Braided indigo leather with a fine spiral of silver wire.
    for sign in (-1,1):
        rows=[]
        for i in range(89):
            t=i/88
            angle=sign*4.25*tau*t+.85
            r=3.68+.16*cos(2*angle)+.62*t**4+.15*cos(angle*2+sign*pi*.5)
            rows.append([(7.55+31.24*t+k,(r+h)*cos(angle),(r+h)*sin(angle))
                         for k,h in [(-.99,-.21),(-.65,.08),(.52,.24),(.84,.09),(1.03,-.22)]])
        skin(rows,[INK,LACE,PEWTER if sign==1 else BLUE,INK])
    lathe([(35.4,3.8),(36,4.54),(36.65,4.86),(37.4,4.4),(38,3.96)],
          [BLUE,SILVER,PEWTER,INK])
    for face in (-1,1):
        jewel(-4.6,0,0,8.8,5.20,4.5,GEM,face)
        for side in (-1,1):
            stroke([(5,.3,1.2,1.3,.8),(2,3.,1.1,1.86,1.),(-1.8,5.,.68,.96,.64),
                    (-6.9,4.22,.52,0,0)],side,face)
        jewel(2,0,3.4*face,3,1.9,1.31,RIM,face)
        jewel(42,0,4.98*face,3.52,1.64,1.25,SILVER,face)


def crown():
    lathe([(43,2),(46,6.1),(52,6.8),(55,5),(59,6),(60,0)],[PEWTER,BLUE,INK,SILVER,BLUE])
    for side in (-1,1):
        # Hollow sweep through the two pairs of wings, visible even at game distance.
        for face in (-1,1):
            stroke([(53,0,1.9,5.4,2.9),(51,8,1.8,4.45,2.88),(47.1,13,1.54,3.23,2.4),
                    (46,17.8,1.08,2.04,1.5),(47.6,22,.85,1.39,.89),
                    (46.5,26.3,.42,.99,.54),(42.3,31.6,.09,.0,.0)],side,face)
            stroke([(51,2,2.55,4.5,2.7),(52.4,9,2.2,3.96,2.42),(54.2,15,1.58,3.6,2.35),
                    (56.4,19,.86,2.8,1.64),(58.85,23.8,.57,2.1,1.02),
                    (61.1,29,.03,.0,.0)],side,face,(INK,PEWTER,SILVER,FOIL,BLUE))
            stroke([(54,12.5,1.68,1.2,1.46),(56.2,16.5,2.53,1.54,1.34),(59.4,18.3,2,.86,.79),
                    (64.7,18.1,1.02,.0,.0)],side,face)
            stroke([(49,3.5,3.69,1.82,1.36),(45.2,7.6,3.8,1.96,1.01),(43.9,10.34,2.4,.94,.81),
                    (39,11.6,1.75,0,0)],side,face,(BLUE,SILVER,RIM,RIM,INK))
            # Moon-silver fork extending down the flat; second spur framed by negative space.
            stroke([(53,6.5,4.3,3.,1.86),(58.4,10.5,3.26,2.43,1.78),(63.4,11.35,2.58,1.82,1.4),
                    (67,9.56,2.44,1.21,1.36),(72.2,9.15,2.28,.65,.79),
                    (76,11.42,1.64,0,0)],side,face)
            stroke([(53,4.7,5.,2.36,1.71),(58,6.4,4.,2.76,1.94),(63,4.9,3.84,1.61,1.35),
                    (68,2.34,3.6,1.27,1.22),(73,1.69,3.33,.60,.72),(78,0,3,.0,.0)],side,face)
            jewel(51.1,side*13.6,3.1*face,2.8,1.9,1.4,ENAMEL,face)
            stroke([(49.1,5.6,5.66,.2,.54),(49.8,9.3,4.62,.79,.8),
                    (49.25,12.1,4.83,.64,.57),(47.14,17.32,3.09,.04,.14)],side,face,
                   (BLUE,PEWTER,RIM,FOIL,INK))
            # Upper dark recess and lit bevel of the jewel setting.
            stroke([(42,0,4.8,.05,.1),(47.2,4.68,5.27,1.62,1.42),(52.4,7.45,5.1,1.51,1.69),
                    (58.5,4.4,5.,1.27,1.28),(63.3,0,4.1,.04,.08)],side,face,
                   (INK,SILVER,FOIL,PEWTER,BLUE))
    for face in (-1,1):
        jewel(52,0,5.8*face,10.64,8.12,2.1,BLUE,face)
        jewel(52,0,6.64*face,9.62,7.23,1.6,SILVER,face)
        jewel(52,0,7.22*face,8.6,6.27,4.48,GEM,face)
        jewel(68.2,0,4.05*face,4.1,2.19,1.49,PEWTER,face)
        jewel(68.2,0,5.26*face,2.4,1.19,.95,GLOW,face)

def curve(path,t):
    s=t*(len(path)-1)
    i=min(int(s),len(path)-2)
    a,b,c,e=path[max(0,i-1)],path[i],path[i+1],path[min(len(path)-1,i+2)]
    u=s-i
    return tuple(b0+u*.5*((c0-a0)+u*((2*a0-5*b0+4*c0-e0)+u*(-a0+3*b0-3*c0+e0)))
                 for a0,b0,c0,e0 in zip(a,b,c,e))


def scarf(path,tone):
    rows=[]
    n=8*(len(path)-1)
    for i in range(n+1):
        t=i/n
        x,y,z,w=curve(path,t)
        w*=1.24+.12*sin(t*25.)
        prev=curve(path,max(t-.002,0))
        nxt=curve(path,min(t+.002,1))
        a,b,c=(v-u for u,v in zip(prev[:3],nxt))
        # Rotate the transverse vector around the path tangent.
        p=hypot(a,b)
        h=hypot(a,b,c)
        ang=.52*sin(t*tau*1.5+tone*1.39)
        dx=(-b*cos(ang)-a*c/h*sin(ang))/p
        dy=(a*cos(ang)-b*c/h*sin(ang))/p
        dz=p/h*sin(ang)
        rows.append([(x+k*w*dx,y+k*w*dy,z+k*w*dz) for k in (-1,1)])
    skin(rows,[tone],SILK)


def streams():
    # Two separate arcs duck behind the sword. No luminous sheet across the centre stone.
    scarf([(47,4,1,.0),(38,9,-4,1.65),(31,19,-8,3.45),(24,29,-5,2.75),
           (14,33,1,4.6),(3,28,3,3.1),(-6,20,6,1.45),(-13,18,7,0)],0)
    scarf([(44,6,-2,.0),(32,11,-7,1.1),(29,25,-8,.83),(25,34,-6,1.22),
           (17,38,-4,.0)],2)
    scarf([(64,-6,1,.0),(80,-17,-4,1.8),(91,-15,-15,4.45),
           (101,-5,-21,3.2),(109,12,-19,2.6),(117,24,-10,4.19),(128,31,-1,1.82),
           (138,28,7,.65),(144,22,10,0)],1)
    scarf([(86,-23,-4,0),(96,-17,-13,1.64),(101,-7,-18,.8),
           (102,5,-20,.46),(99,19,-17,0)],2)
    scarf([(103,11,14,0),(114,-4,19,1.1),(123,-19,13,2.2),(135,-31,3,4.5),
           (146,-34,-10,3.9),(155,-26,-22,2.6),(163,-10,-24,3.7),(172,6,-17,2.55),
           (178,13,-10,.86),(188,13,1,0)],3)
    scarf([(122,-17,12,0),(137,-36,3,1.),(147,-39,-11,.8),(153,-36,-18,0)],2)
    scarf([(143,-23,-15,0),(149,-19,-19,1.48),(151,-11,-21,.46),(157,2,-17,.0)],2)
    # Thin recurved tips: the tails separate with the motion of the blade.
    scarf([(110,10,-18,0),(108,16,-21,1.48),(103,20,-19,1.03),(100,22,-19,0)],2)
    scarf([(125,-22,11,0),(127,-28,6,1.1),(124,-30,6,.32),(119,-32,4,0)],2)
    scarf([(151,-30,-15,0),(161,-24,-15,2.14),(166,-20,-21,1.05),(172,-17,-18,0)],2)
    # Small chips travel with the veil.
    for n,(x,y,z,r) in enumerate([(13,39,0,1.),(30,34,-2,.5),(33,-16,1,.63),(70,21,5,.68),
                      (86,-26,-11,1.),(96,15,8,.56),(109,28,-8,.63),(110,-21,12,.48),
                      (134,35,-1,1.02),(140,-41,11,.67),(153,17,7,.82),(164,-28,5,.67),(177,-19,1,.49)]):
        a=n*1.32+.95
        u,v=cos(a)*r,sin(a)*r
        rows = [[(x-3.6*u,y-3.6*v,z)]*3,
                [(x+1.33*v,y-1.33*u,z),(x,y,z+1.24*r),(x-1.33*v,y+1.33*u,z)],
                [(x+3.6*u,y+3.6*v,z)]*3]
        skin(rows,[4,5],SILK)


def save():
    buf=bytearray()
    views,accessors,primitives=[],[],[]
    def attr(values,fmt,kind):
        pos=len(buf)
        pack=struct.Struct('<'+fmt).pack
        for value in values:
            buf.extend(pack(*value))
        i=len(views)
        index=kind=='SCALAR'
        views.append(dict(buffer=0,byteOffset=pos,byteLength=len(buf)-pos,target=34963 if index else 34962))
        spec=dict(bufferView=i,componentType=5125 if index else 5126,count=len(values),type=kind)
        if kind=='VEC3':
            spec.update(min=list(map(min,zip(*values))),max=list(map(max,zip(*values))))
        accessors.append(spec)
        return i
    for slot,group in enumerate([METAL,SILK]):
        points,normals,tint,xy,depth=zip(*group)
        attrs=dict(POSITION=attr(points,'fff','VEC3'),NORMAL=attr(normals,'fff','VEC3'),
                   TEXCOORD_0=attr(tint,'ff','VEC2'),TEXCOORD_1=attr(xy,'ff','VEC2'),
                   TEXCOORD_2=attr(depth,'ff','VEC2'))
        indices=attr([(i,) for i in range(len(group))],'I','SCALAR')
        primitives.append(dict(attributes=attrs,indices=indices,mode=4,material=slot))
        print(NAME,slot,len(group)//3,'triangles')
    assert abs(max(p[0][0] for p in METAL)-1.90)<.0001
    gltf=dict(asset=dict(version="2.0",generator="Baka / Mooncrest"),scene=0,scenes=[dict(nodes=[0])],
              nodes=[dict(name=NAME,mesh=0)],meshes=[dict(name=NAME,primitives=primitives)],
              materials=[dict(name='Mooncrest'),dict(name='Veil',alphaMode='BLEND',doubleSided=True)],
              buffers=[dict(byteLength=len(buf))],bufferViews=views,accessors=accessors)
    js=json.dumps(gltf,separators=(',',':')).encode()
    js+=b' '*(-len(js)%4)
    pack=struct.pack
    Path(__file__).with_name(NAME+'.glb').write_bytes(
        pack('<4sII',b'glTF',2,28+len(js)+len(buf))+pack('<I4s',len(js),b'JSON')+js+
        pack('<I4s',len(buf),b'BIN\0')+buf)


if __name__=='__main__':
    iceblade()
    handle()
    crown()
    streams()
    save()
