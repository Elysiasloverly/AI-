"""Build low-overdraw shadow-only static mesh GLBs from original Season Atlas geometry.

Run in ArtSource/SeasonAtlas or pass --source path/to/ArtSource/SeasonAtlas.
Reads flat indexed GLBs authored by generate.py and HanamiStudy/generate_garden.py.
No changes to source meshes, materials, placement, or actor transforms.
"""
import argparse
import json
import math
import struct
from pathlib import Path


def read_glb(path):
    data = path.read_bytes()
    magic, version, nbytes, size, typ = struct.unpack_from('<4sIII4s', data)
    if (magic, version, nbytes, typ) != (b'glTF', 2, len(data), b'JSON'):
        raise ValueError(path)
    doc = json.loads(data[20:20+size])
    prim, = doc['meshes'][0]['primitives']
    def unpack(idx, fmt, kind):
        acc = doc['accessors'][idx]
        view = doc['bufferViews'][acc['bufferView']]
        assert acc['componentType'] == kind and 'byteStride' not in view
        start = 28 + size + view['byteOffset']
        return struct.iter_unpack('<'+fmt, data[start:start+view['byteLength']])
    # Weld per-face vertices at their exact source positions. Stay in glTF Y-up metres.
    table = {}
    ids = [table.setdefault(v,len(table)) for v in unpack(prim['attributes']['POSITION'],'fff',5126)]
    faces = [(ids[a],ids[b],ids[c]) for a,b,c in unpack(prim['indices'],'III',5125)]
    return list(table),faces


def islands(vertices,faces):
    parent = list(range(len(vertices)))
    def root(i):
        while i != parent[i]:
            parent[i] = parent[parent[i]]
            i = parent[i]
        return i
    for a,b,c in faces:
        p = root(a)
        parent[root(b)] = parent[root(c)] = p
    result = {}
    for face in faces:
        result.setdefault(root(face[0]),[]).append(face)
    return result.values()


def bounds(points):
    axes = list(zip(*points))
    return tuple((max(a)+min(a))/2 for a in axes), tuple((max(a)-min(a))/2 for a in axes)


def sub(a,b):
    return tuple(i-j for i,j in zip(a,b))


def cross(a,b):
    x,y,z=a
    i,j,k=b
    return (y*k-z*j,z*i-x*k,x*j-y*i)


def dot(a,b):
    return sum(i*j for i,j in zip(a,b))


def centroid(points):
    return tuple(sum(axis)/len(points) for axis in zip(*points))


def lobe(center,span,sides,scale=1):
    # Offset the two latitude rings. A different phase on every crown breaks repeated outlines.
    phase = 1.237*center[0]+4.721*center[2]
    def point(x,y,z):
        return tuple(c+s*scale*t for c,s,t in zip(center,span,(x,y,z)))
    top,base = point(0,1,0), point(0,-1,0)
    def ring(j):
        t=phase+j*math.pi/sides
        d=.933+.071*math.sin(3*t+center[1])
        return point(d*math.cos(t),(-1)**j*.46+.09*math.sin(t*2),d*math.sin(t))
    for i in range(sides):
        a,b,c,d=[ring((2*i+j)%(2*sides)) for j in range(4)]
        for face in [(top,c,a),(a,c,b),(b,c,d),(base,b,d)]:
            yield face


def tree(name,vertices,faces):
    cherry=name=='FloweringCherry'
    crowns=[]
    for part in islands(vertices,faces):
        points=[vertices[v] for v in sorted({v for f in part for v in f})]
        p,s=bounds(points)
        n=len(part)
        if (n,len(points))==(72,38):
            crowns.append((p,s,[]))
            continue
        if cherry and (n,len(points))==(48,26):
            crowns[-1][2].append((p,s))
            continue
        # Closed, tapered branches and trunks. Their first two faces are triangulated end caps.
        if (n,len(points)) in ([(24,14),(36,20)] if cherry else [(24,14),(20,12),(40,22)]):
            k=len(points)//2
            lo,hi=points[:k][::-1],points[k:]
            if math.dist(centroid(lo),centroid(hi)) < .32:
                continue
            ring=sorted({int(i*k/(5 if k>=9 else 4)) for i in range(5 if k>=9 else 4)})
            for i,j in zip(ring[-1:]+ring[:-1],ring):
                yield lo[i],hi[j],lo[j]
                yield lo[i],hi[i],hi[j]
            for i in range(1,len(ring)-1):
                yield lo[0],lo[ring[i]],lo[ring[i+1]]
                yield hi[0],hi[ring[i+1]],hi[ring[i]]
        elif (cherry and n==180) or (not cherry and n==86):
            yield from lobe(p,s,4)
    assert len(crowns)==(11 if cherry else 55), 'Tree generator changed, review canopy groups'
    for center,span,group in crowns:
        if cherry:
            # Follow six to eight outer sprays per branch, including those on the low side.
            assert len(group)==14
            yield from lobe(center,span,6,1.09)
            edge=set()
            for j in range(8):
                t=j*math.pi/4
                d=(math.cos(t),.47*(-1)**j,math.sin(t))
                edge.add(max(group,key=lambda q:dot(d,q[0])+math.hypot(*(a*b for a,b in zip(d,q[1])))))
            for p,s in sorted(edge):
                yield from lobe(p,s,4,1.12)
        else:
            yield from lobe(center,span,5,1.04)


def extrusion(low, high):
    """Solid between two rings in positive axial order."""
    for i in range(len(low)):
        yield low[i-1],low[i],high[i]
        yield low[i-1],high[i],high[i-1]
    for i in range(1,len(low)-1):
        yield low[0],low[i+1],low[i]
        yield high[0],high[i],high[i+1]


def prop(name,vertices,faces):
    stems=[]
    for part in islands(vertices,faces):
        points=[vertices[v] for v in sorted({v for f in part for v in f})]
        p,s=bounds(points)
        n=len(part)
        if name=='WishGrove':
            # Each stalk runs through eight nearly collinear joints. Connect the end rings.
            if n==24 and s[1]>.20:
                stems.append(points)
                if len(stems)==8:
                    yield from extrusion(stems[0][:7],stems[-1][7:][::-1])
                    stems=[]
            elif n==12 and len(points)==8:
                # Twig or fine paper tag support.
                if max(s)>.27:
                    yield from extrusion(points[:3],points[5:][::-1])
            elif (n,len(points)) in ((64,65),(60,61)):
                # Fold the dominant blades into closed wedges, so a 1-sided opaque material
                # casts the same leaves in morning and evening. Preserve gaps between tips.
                leaves=[points[j:j+4] for j in range(1,len(points),4)]
                leaves.sort(key=lambda q:math.dist(points[0],q[1]),reverse=True)
                for a,tip,_,b in leaves[:11 if n==64 else 7]:
                    if dot(cross(sub(b,a),sub(tip,a)),sub(points[0],a))>0:
                        a,b=b,a
                    yield points[0],a,tip
                    yield points[0],tip,b
                    yield points[0],b,a
                    yield a,b,tip
            elif n==180:
                yield from lobe(p,s,5,1.03)
            elif n in (2,288):
                # The main rope and strips of hanging paper.
                for a,b,c in part:yield vertices[a],vertices[b],vertices[c]
        elif name=='AzaleaBorder':
            if n in (48,54):
                yield from lobe(p,s,5 if n==54 else 4,1.10)
        elif name=='PrismShoal':
            if n==16:
                # The second set of eight faces is a highlight inset, invisible in silhouette.
                for a,b,c in part[:8]:yield vertices[a],vertices[b],vertices[c]
            elif n==24:
                yield from lobe(p,s,3,1.17)
        elif name=='Escapement':
            if (n,len(points)) in ((12,8),(20,12),(44,24)):
                # Keep exact teeth, spokes and axle spacing.
                for a,b,c in part:yield vertices[a],vertices[b],vertices[c]
            elif n==24 and s[1]>.16:
                yield from lobe(p,s,4)
    if name=='Escapement':
        # Merge five nested decorative tubes into a hollow rim per wheel.
        for cx,cy,cz,r,res in ((0,1.25,0,1.83,32),(2.16,.94,-.18,.83,20)):
            def rim(i):
                a=i*math.tau/res
                return [(cx+r*t*math.cos(a),cy+r*t*math.sin(a),cz+r*d)
                        for t,d in ((.857,-.045),(1.052,-.045),(1.052,.045),(.857,.045))]
            for i in range(res):
                ring,other=rim(i),rim((i+1)%res)
                for j in range(4):
                    yield ring[j-1],other[j-1],other[j]
                    yield ring[j-1],other[j],ring[j]
    if name=='AzaleaBorder':
        # Rounded plinth follows the original stone perimeter, with bevels omitted.
        def ring(z):
            angles=(i*math.tau/36 for i in range(36))
            return [(3.61*math.cos(a),z,1.68*math.sin(a)*(1+.18*math.sin(4*a))) for a in angles]
        yield from extrusion(ring(.26),ring(0))


def write_glb(path,faces):
    # All shadow casters use one opaque section. Emit flat normals and one small UV chart per face.
    positions,normals,uv,indices=[],[],[],[]
    for a,b,c in faces:
        n=cross(sub(b,a),sub(c,a))
        length=math.hypot(*n)
        if length<1e-7:continue
        normals.extend([tuple(v/length for v in n)]*3)
        positions.extend([a,b,c])
        uv.extend([(0,0),(1,0),(0,1)])
        indices.append((len(positions)-3,len(positions)-2,len(positions)-1))
    blob=bytearray()
    views,accessors=[],[]
    for vals,fmt,attr in [(positions,'fff','VEC3'),(normals,'fff','VEC3'),(uv,'ff','VEC2'),(indices,'III','SCALAR')]:
        offset=len(blob)
        pack=struct.Struct('<'+fmt).pack
        for v in vals:blob.extend(pack(*v))
        views.append(dict(buffer=0,byteOffset=offset,byteLength=len(blob)-offset,target=34963 if vals is indices else 34962))
        acc=dict(bufferView=len(accessors),type=attr,componentType=5125 if vals is indices else 5126,count=len(vals)*(3 if vals is indices else 1))
        if vals is positions:
            acc.update(min=list(map(min,zip(*positions))),max=list(map(max,zip(*positions))))
        accessors.append(acc)
    title=path.stem
    section=dict(attributes=dict(POSITION=0,NORMAL=1,TEXCOORD_0=2),indices=3,mode=4)
    doc=dict(asset=dict(version='2.0',generator='Season Atlas shadow_shapes'),scene=0,scenes=[dict(nodes=[0])],
             nodes=[dict(name=title,mesh=0)],meshes=[dict(name=title,primitives=[section])],
             buffers=[dict(byteLength=len(blob))],bufferViews=views,accessors=accessors)
    js=json.dumps(doc,separators=(',',':')).encode()
    js+=b' '*(-len(js)%4)
    header=struct.pack('<4sIII4s',b'glTF',2,28+len(js)+len(blob),len(js),b'JSON')
    path.write_bytes(header+js+struct.pack('<I4s',len(blob),b'BIN\0')+blob)
    return len(indices)


def main():
    here=Path(__file__).resolve().parent
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source',type=Path,default=here)
    parser.add_argument('--out',type=Path,default=here/'Proxies')
    trees=('FloweringCherry','GoldenBough')
    props=('AzaleaBorder','PrismShoal','WishGrove','Escapement')
    parser.add_argument('--models',nargs='+',choices=trees+props,default=trees+props)
    args=parser.parse_args()
    args.out.mkdir(exist_ok=True,parents=True)
    for name in args.models:
        source=args.source.parent/'HanamiStudy'/'HanamiGeo'/('SM_Hanami_'+name+'.glb')
        if not source.exists():source=args.source/'Sculptures'/('SM_Season_'+name+'.glb')
        v,f=read_glb(source)
        dest=args.out/('SM_Shadow_'+name+'.glb')
        n=write_glb(dest,(tree if name in trees else prop)(name,v,f))
        print(source.name,'->',dest.name,len(f),'->',n,'triangles')


if __name__=='__main__':
    main()
