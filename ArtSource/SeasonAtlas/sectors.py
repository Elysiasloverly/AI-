"""Build shadow-only sectors from the four original Baka static meshes.

Export the local LOD 0 positions from the UE 5.9 project. In the UE Python
console, add ArtSource/SeasonAtlas to sys.path, then run these two lines.

    import sectors
    sectors.export_sources()

Outside UE, run this in ArtSource/SeasonAtlas using Python 3 and NumPy
(tested with NumPy 2.3.5 and the UE 5.9 glTF exporter).

    python sectors.py

The temporary inputs are Saved/SectorSources/Map01.glb through Map04.glb.
Use --source and --out to override the two directories. Each GLB in Sectors/
is a single opaque shadow mesh. Place SM_Sector_Map01_A through I at the
original SM_Map01_Environment transform, and likewise for Maps 02 to 04.
The meshes keep local pivots and are never suitable for collision or color.
A through C are the low-Z row in Y-up glTF, D through F the middle row,
and G through I the high-Z row.

Simplification rules depend on the material slots and island topology of
the original FourMaps meshes. Validate new source meshes at day, dusk and
night after regeneration. The one-sided shadow pass assumes elevations
from 24 to 48 degrees. The input meshes and original maps stay untouched.
"""
import argparse, json, struct
from pathlib import Path

try:
    import numpy as np
except ImportError:
    np=None  # Export from UE without scientific Python dependencies.

HERE=Path(__file__).resolve().parent
SOURCES=HERE.parent.parent/'Saved'/'SectorSources'

def export_sources(directory=SOURCES):
    """Export the four original static meshes in UE, without saving packages."""
    import unreal as u
    directory=Path(directory).resolve()
    directory.mkdir(parents=True,exist_ok=True)
    options=u.GLTFExportOptions()
    options.set_editor_properties(dict(
        export_uniform_scale=.01, export_vertex_colors=False,
        texture_image_format=u.GLTFTextureImageFormat.NONE,
        bake_material_inputs=u.GLTFMaterialBakeMode.DISABLED,
        default_level_of_detail=0, export_source_model=False, use_mesh_quantization=False))
    for i in range(1,5):
        name='Map%02d'%i
        src='/Game/FourMaps/'+name+'/SM_'+name+'_Environment'
        asset=u.load_asset(src)
        if not isinstance(asset,u.StaticMesh):
            raise ValueError(src)
        path=directory/(name+'.glb')
        report=u.GLTFExporter.export_to_gltf(asset,str(path),options,set())
        if not path.exists() or path.stat().st_size<100000 or report.get_editor_property('errors'):
            raise RuntimeError(str(report))
        u.log('SECTOR exported '+str(path))
        u.SystemLibrary.collect_garbage()

def read(file):
    with file.open('rb') as f:
        magic,ver,size,n,js=struct.unpack('<4sIII4s',f.read(20))
        assert magic==b'glTF' and ver==2 and js==b'JSON'
        doc=json.loads(f.read(n))
        assert len(doc['meshes'])==1 and doc['nodes']==[{'mesh':0}]
        base=28+n
        buf=np.memmap(file,dtype=np.uint8,mode='r',offset=base)
        def accessor(i):
            a=doc['accessors'][i]
            view=doc['bufferViews'][a['bufferView']]
            assert 'byteStride' not in view
            dtype={5121:'<u1',5123:'<u2',5125:'<u4',5126:'<f4'}[a['componentType']]
            width={'SCALAR':1,'VEC3':3}[a['type']]
            return np.frombuffer(buf,dtype,count=a['count']*width,offset=view.get('byteOffset',0)+a.get('byteOffset',0))
        for m in doc['meshes'][0]['primitives']:
            assert m.get('mode',4)==4
            yield doc['materials'][m['material']]['name'],accessor(m['attributes']['POSITION']).reshape(-1,3),accessor(m['indices']).reshape(-1,3)

def groups(v,f):
    # Weld points on the same source object after the flat normals split.
    key=np.round(v.astype('f8')*10000).astype('i8')
    key=(key[:,0]*2000000+key[:,1])*2000000+key[:,2]
    _,inv=np.unique(key,return_inverse=True)
    links=inv[f]
    team=np.arange(inv.max()+1)
    while True:
        corners=team[links]
        root=corners.min(axis=1)
        if np.all(corners==root[:,None]):break
        np.minimum.at(team,corners,root[:,None])
        team=team[team]
        team=team[team]
    _,labels,counts=np.unique(team[inv],return_inverse=True,return_counts=True)
    n=len(counts)
    low=np.full((n,3),np.inf,dtype='f4')
    high=-low
    np.minimum.at(low,labels,v)
    np.maximum.at(high,labels,v)
    ids=labels[f[:,0]]
    return ids,low,high,np.bincount(ids,minlength=n)


def planes(tris,n):
    """Sort repeated islands of n faces into one point cloud per instance."""
    return tris.reshape(-1,n*3,3)

def principal_cloud(cloud):
    centre=cloud.mean(axis=1,keepdims=True)
    local=cloud-centre
    _,axes=np.linalg.eigh(local.transpose(0,2,1)@local)
    # Rows of basis are the long, intermediate and short axes.
    frame=axes[:,:,::-1].transpose(0,2,1)
    frame[:,2]=np.cross(frame[:,0],frame[:,1])
    rot=local@frame.transpose(0,2,1)
    lo,hi=rot.min(axis=1),rot.max(axis=1)
    origin=centre+((hi+lo)[:,None,:]*.5)@frame
    return origin,frame,(hi-lo)*.5

def leaf(cloud,petal=False,fir=False):
    """Fit cards to the plane of each flower and to the midrib of each leaf."""
    origin,axes,size=principal_cloud(cloud)
    if petal or fir:
        # Flat 6-point flower and pine clusters. Slight radial compensation
        # for the difference in area between a hexagon and a circular blossom.
        polygon=np.array([(1,0),(.5,.866),(-.5,.866),(-1,0),(-.5,-.866),(.5,-.866)],dtype='f4')
        shape=polygon[None,:,:]@(axes[:,:2]*size[:,:2,None])*(1.055 if petal else .985)
        faces=[[0,1,5],[5,1,2],[2,3,4],[2,4,5]]
    else:
        polygon=np.array([(1,0),(0,1),(-1,0),(0,-1)],dtype='f4')
        shape=polygon[None,:,:]@(axes[:,:2]*size[:,:2,None])*1.07
        faces=[[0,1,2],[0,2,3]]
    result=(shape+origin)[:,faces]
    flip=axes[:,2,1]<0
    result[flip]=result[flip,:,::-1]
    return result.reshape(-1,3,3)

def bamboo_leaves(cloud):
    """Retain the bend of narrow bamboo leaves, including the tips' drop."""
    # A leaf arches more than it is wide. Its centreline is the longest
    # axis in XZ. A 3D fit can mistake a drooping blade for a vertical fin.
    local=cloud-cloud.mean(axis=1,keepdims=True)
    plan=local[:,:,[0,2]]
    _,axes=np.linalg.eigh(plan.transpose(0,2,1)@plan)
    coords=plan@axes
    length=coords[:,:,1]
    width=coords[:,:,0]
    row=np.arange(len(cloud))
    t=(length-length.min(axis=1,keepdims=True))/np.maximum(np.ptp(length,axis=1,keepdims=True),.00001)
    # The original generator uses six longitudinal rows of vertices spaced
    # equally along each midrib. Keep both sides of the arch.
    def edge(j):
        distance=np.abs(t-.2*j)
        a=cloud[row,(width-distance*4).argmax(axis=1)]
        b=cloud[row,(-width-distance*4).argmax(axis=1)]
        return a+(a-b)*.02,b+(b-a)*.02
    start=cloud[row,length.argmin(axis=1)]
    end=cloud[row,length.argmax(axis=1)]
    a,b=edge(1)
    c,d=edge(2)
    e,f=edge(3)
    g,h=edge(4)
    # Interpolate two cross-sections to keep the outline and the arched profile.
    strips=np.stack([start,.58*a+.42*c,.58*b+.42*d,.58*g+.42*e,.58*h+.42*f,end],axis=1)
    faces=[[0,1,2],[2,1,3],[2,3,4],[4,3,5]]
    t=strips[:,faces].reshape(-1,3,3)
    flip=np.cross(t[:,1]-t[:,0],t[:,2]-t[:,0])[:,1]<0
    t[flip]=t[flip,::-1]
    return t

def sticks(cloud,sides=4):
    """Fit closed tapering prisms for trunks and narrow sticks, preserving tilt."""
    origin,axes,size=principal_cloud(cloud)
    theta=np.arange(sides,dtype='f4')*(2*np.pi/sides)
    rings=np.stack([np.cos(theta),np.sin(theta)],axis=1)@axes[:,1:]
    projected=(cloud-origin)@axes.transpose(0,2,1)
    radius=np.linalg.norm(projected[:,:,1:],axis=2)
    top=np.max(np.where(projected[:,:,0]>0,radius,0.),axis=1)
    base=np.max(np.where(projected[:,:,0]<=0,radius,0.),axis=1)
    tips=axes[:,0]*size[:,:1]
    a=origin-tips[:,None,:]+rings*base[:,None,None]*1.05
    b=origin+tips[:,None,:]+rings*top[:,None,None]*1.05
    idx=np.arange(sides)
    next_idx=(idx+1)%sides
    faces=[np.stack(x,axis=2).reshape(-1,3,3) for x in ((a,a[:,next_idx],b),(a[:,next_idx],b[:,next_idx],b))]
    cap=[[0,j,j+1] for j in range(1,sides-1)]
    faces.extend([a[:,cap][:,:,::-1,:].reshape(-1,3,3),b[:,cap].reshape(-1,3,3)])
    return np.concatenate(faces)

def cluster(points,width):
    # Small clusters affect only dense architectural trims, never the paving or walls.
    q=np.floor(points/np.array(width,dtype='f4')).astype('i8')
    k=(q[:,0]*8192+q[:,1])*8192+q[:,2]
    _,inv=np.unique(k,return_inverse=True)
    count=np.bincount(inv)
    mean=np.stack([np.bincount(inv,weights=p)/count for p in points.T],axis=1).astype('f4')
    return mean[inv].reshape(-1,3,3)

def reduce_material(map_id,name,v,f):
    tag=name.removeprefix('MI_Paint_')
    if len(f)<30000 or (name.startswith('MI_Ground') and len(f)<100000):
        return v[f]
    ids,lo,hi,n=groups(v,f)
    sorted_idx=ids.argsort(kind='stable')
    ids=ids[sorted_idx]
    f=f[sorted_idx]
    pieces=[]
    remaining=np.ones(len(n),dtype=bool)
    def use(rule):
        remaining[rule]=False
        return v[f[rule[ids]]]
    if 'Sakura' in tag or tag=='Rose_petals':
        for count in [100,300]:
            if np.any(n==count):pieces.append(leaf(planes(use(n==count),count),petal=True))
    if tag in ('Foliage_emerald','Leaf_light','Leaf_shadow','Moss'):
        for count in [20,40,80,160]:
            if not np.any(n==count):continue
            cloud=planes(use(n==count),count)
            if map_id==3 and count==20:
                pieces.append(bamboo_leaves(cloud))
            else:
                pieces.append(leaf(cloud,count>20 and map_id!=2,map_id==2 or (map_id==4 and count>20)))
        if map_id==3 and tag=='Moss':
            # Tiny raised rings inside each bamboo stem.
            remaining[n==36]=False
    if tag=='M_Bamboo_olive':
        pieces.append(sticks(planes(use(n==360),360),6))
        pieces.append(sticks(planes(use(n==20),20),3))
    if tag=='Living_bark':
        for count in [16,24]:
            if np.any(n==count):
                pieces.append(sticks(planes(use(n==count),count),3))
    if tag=='Snow' and map_id==2:
        # Flatten the thin snow caps only. Leave rocks and architecture intact.
        snow=planes(use(n==16),16)
        caps=snow.reshape(-1,16,3,3)
        normals=np.cross(caps[:,:,1]-caps[:,:,0],caps[:,:,2]-caps[:,:,0])
        pieces.append(caps[normals[:,:,1]>.7*np.linalg.norm(normals,axis=2)])
    dense=remaining&(n>=96)
    widths={'Cliff_slate':(.29,.24,.29),'Roof_blue_slate':(.105,.066,.105),
            'Antique_gold':(.066,.066,.066),'MI_Ground_Stone_warm':(.065,.065,.065),'Snow':(.12,.09,.12)}
    if tag in widths and np.any(dense):
        pieces.append(cluster(use(dense).reshape(-1,3),widths[tag]))
    pieces.append(v[f[remaining[ids]]])
    return np.concatenate(pieces)

def clean(t):
    norm=np.cross(t[:,1]-t[:,0],t[:,2]-t[:,0])
    mag=np.linalg.norm(norm,axis=1)
    # Horizontal undersides facing away from every available key direction
    # (24-48 degrees above horizon) cannot cast using the single-sided pass.
    # Retain every step, overhang and vertical face.
    keep=(mag>2.e-6)&(norm[:,1]>-.95*mag)
    return t[keep]

def write_glb(file,t):
    xyz=t.reshape(-1,3).astype('<f4')
    n=np.cross(t[:,1]-t[:,0],t[:,2]-t[:,0])
    n/=np.linalg.norm(n,axis=1)[:,None]
    normals=np.repeat(n.astype('<f4'),3,axis=0)
    uv=np.tile(np.array([[0,0],[1,0],[0,1]],'<f4'),(len(t),1))
    indices=np.arange(len(xyz),dtype='<u4')
    views,accessors=[],[]
    size=0
    sections=[xyz,normals,uv,indices]
    for val,ty in zip(sections,['VEC3','VEC3','VEC2','SCALAR']):
        index=val is indices
        views.append(dict(buffer=0,byteOffset=size,byteLength=val.nbytes,target=34963 if index else 34962))
        size+=val.nbytes
        a=dict(bufferView=len(accessors),type=ty,componentType=5125 if index else 5126,count=len(val))
        if val is xyz:a.update(min=val.min(axis=0).tolist(),max=val.max(axis=0).tolist())
        accessors.append(a)
    section=dict(attributes=dict(POSITION=0,NORMAL=1,TEXCOORD_0=2),indices=3,mode=4)
    doc=dict(asset=dict(version='2.0',generator='Baka Sector Proxies'),scene=0,scenes=[dict(nodes=[0])],
             nodes=[dict(name=file.stem,mesh=0)],meshes=[dict(name=file.stem,primitives=[section])],
             buffers=[dict(byteLength=size)],bufferViews=views,accessors=accessors)
    js=json.dumps(doc,separators=(',',':')).encode()
    js+=b' '*(-len(js)%4)
    assert np.isfinite(xyz).all() and np.isfinite(normals).all()
    with file.open('wb') as h:
        h.write(struct.pack('<4sIII4s',b'glTF',2,28+len(js)+size,len(js),b'JSON')+js+struct.pack('<I4s',size,b'BIN\0'))
        for a in sections:h.write(a.tobytes())

def split_at(t,axis,cut):
    """Cut large triangles at sector edges so they do not defeat bound culling."""
    value=t[:,:,axis]
    left=value.max(axis=1)<=cut
    right=(value.min(axis=1)>=cut)&~left
    crosses=t[~(left|right)]
    if not len(crosses):
        return t[left],t[right]
    is_left=crosses[:,:,axis]<cut
    lone=is_left.sum(axis=1)==1
    first=np.where(lone[:,None],is_left,~is_left).argmax(axis=1)
    row=np.arange(len(first))
    a=crosses[row,first]
    b=crosses[row,(first+1)%3]
    c=crosses[row,(first+2)%3]
    def intersect(x):
        f=(cut-a[:,axis])/(x[:,axis]-a[:,axis])
        p=a+(x-a)*f[:,None]
        p[:,axis]=cut
        return p
    ab,ac=intersect(b),intersect(c)
    side=np.stack([a,ab,ac],axis=1)
    quad1=np.stack([ab,b,c],axis=1)
    quad2=np.stack([ab,c,ac],axis=1)
    lo=np.concatenate([t[left],side[lone],quad1[~lone],quad2[~lone]])
    hi=np.concatenate([t[right],side[~lone],quad1[lone],quad2[lone]])
    return lo,hi

def thirds(t,axis,lo,hi):
    cut=(hi-lo)/3
    first,suffix=split_at(t,axis,lo+cut)
    middle,last=split_at(suffix,axis,hi-cut)
    return first,middle,last

def generate(file,out):
    name=file.stem
    number=int(name[-2:])
    parts=[]
    total=0
    for material,v,f in read(file):
        total+=len(f)
        t=clean(reduce_material(number,material,v,f))
        print(name,material,len(f),'->',len(t))
        parts.append(t)
    t=np.concatenate(parts)
    low=t.min(axis=(0,1))
    high=t.max(axis=(0,1))
    reduced=0
    # Original GLB coordinates are X/Z horizontal and Y vertical, in metres.
    # Keep the original pivot for each tile. Discard slivers on a cut edge.
    for row,strip in enumerate(thirds(t,2,low[2],high[2])):
        for col,block in enumerate(thirds(strip,0,low[0],high[0])):
            block=clean(block)
            assert len(block)>0
            span=np.ptp(block,axis=(0,1))
            assert np.all(span[[0,2]]<=(high-low)[[0,2]]/3+.001)
            path=out/('SM_Sector_'+name+'_'+chr(65+row*3+col)+'.glb')
            write_glb(path,block)
            reduced+=len(block)
            print(path.name,len(block),span.round(2))
    print(name,'reduced',total,'->',reduced,'bounds',low,high)
    print('complete',name,flush=True)

if __name__=='__main__':
    if np is None:
        raise RuntimeError("Use Python with NumPy to build sector meshes.")
    if not __debug__:
        raise RuntimeError("Enable Python assertions to validate the exported meshes.")
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source',type=Path,default=SOURCES)
    parser.add_argument('--out',type=Path,default=HERE/'Sectors')
    parser.add_argument('--maps',nargs='+',type=int,default=[1,2,3,4])
    args=parser.parse_args()
    args.out.mkdir(exist_ok=True,parents=True)
    for i in args.maps:generate(args.source/('Map%02d.glb'%i),args.out)
