"""Portable, self-contained rig boundary. No URL resolution or editor imports."""
from pathlib import Path
import struct, json, hashlib, io, re, math
import numpy as np
from PIL import Image

def require(test, why):
    if not test:
        raise ValueError(why)

def digest(value):
    return hashlib.sha256(value if isinstance(value,bytes) else json.dumps(
        value,sort_keys=True,allow_nan=False,separators=(',',':')).encode()).hexdigest()

def idx(seq,i):
    require(type(i) is int and 0<=i<len(seq),f'Index outside array: {i}')
    return seq[i]

def finite(v):
    if isinstance(v,dict):
        require('uri' not in v,'Use embedded resources only')
        for child in v.values(): finite(child)
    elif isinstance(v,list):
        for child in v: finite(child)
    elif isinstance(v,float):
        require(math.isfinite(v),'Non-finite number in glTF')

def matrix(n):
    if 'matrix' in n:
        require(not any(k in n for k in ('rotation','scale','translation')),'Ambiguous transform')
        m=np.asarray(n['matrix'],float).reshape(4,4).T
    else:
        x,y,z,w=map(float,n.get('rotation',[0,0,0,1]))
        require(abs(x*x+y*y+z*z+w*w-1)<.001,'Invalid rotation')
        m=np.eye(4)
        m[:3,:3]=np.array([[1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w)],
             [2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w)],
             [2*(x*z-y*w),2*(y*z+x*w),1-2*(y*y+x*x)]])*np.asarray(n.get('scale',[1]*3),float).reshape(3)
        m[:3,3]=np.asarray(n.get('translation',[0]*3),float).reshape(3)
    require(np.isfinite(m).all() and np.allclose(m[3],[0,0,0,1]) and np.linalg.det(m[:3,:3])>1e-14,
            'Invalid, mirrored or singular node')
    return m

class GLB:
    def __init__(self,path):
        p=Path(path)
        require(not p.is_symlink() and p.is_file() and 28<=p.stat().st_size<=1024**3,'Expected a local GLB under 1 GiB')
        b=p.read_bytes()
        magic,version,size,n,chunk=struct.unpack_from('<4sIII4s',b)
        require((magic,version,size,chunk)==(b'glTF',2,len(b),b'JSON') and 0<n<=16000000 and not n%4 and n+28<=size,'Invalid GLB header')
        length,kind=struct.unpack_from('<I4s',b,20+n)
        require(kind==b'BIN\0' and length+n+28==size and length%4==0,'Invalid GLB binary chunk')
        d=self.d=json.loads(b[20:20+n])
        finite(d)
        require(d['asset']['version']=='2.0' and len(d['buffers'])==1,'Use single-buffer glTF 2.0')
        require(not d.get('extensionsRequired'),'Unsupported required extension. Export uncompressed Portable GLB')
        actual=d['buffers'][0]['byteLength']
        require(type(actual) is int and 0<=length-actual<=3,'Invalid buffer length')
        self.bin=memoryview(b)[28+n:28+n+actual]
        self.sha=digest(b)
        for v in d['bufferViews']:
            start=v.get('byteOffset',0)
            require(v['buffer']==0 and type(start) is int and type(v['byteLength']) is int
                and start>=0 and 0<v['byteLength']<=actual-start and not v.get('extensions'),'Invalid view or compressed buffer')
        self.arr=[]
        # Bound decoded memory including sparse accessors.
        total=0
        for a in d['accessors']:
            k={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4,'MAT4':16}[a['type']]
            c=a['count']
            total+=c*k
            require(type(c) is int and c>0 and total<120000000,'Invalid or oversized accessor')
            typ=a['componentType']
            if 'bufferView' in a: x=self.read(a,c,k,typ)
            else:
                require('sparse' in a,'Missing accessor data')
                x=np.zeros((c,k),dtype=self.dtype(typ))
            if 'sparse' in a:
                s=a['sparse']; count=s['count']; it=s['indices']['componentType']
                require(0<count<=c and it in (5121,5123,5125),'Invalid sparse index type or count')
                ii=self.read(s['indices'],count,1,it).ravel()
                require(ii[-1]<c and np.all(ii[1:]>ii[:-1]),'Invalid sparse index range')
                x=x.copy()
                x[ii]=self.read(s['values'],count,k,typ)
            if a.get('normalized'):
                require(typ in (5120,5121,5122,5123),'Invalid normalized data')
                x=np.maximum(-1,x.astype(np.float32)/np.iinfo(x.dtype).max)
            require(np.isfinite(x).all(),'Non-finite accessor')
            self.arr.append(x)

    @staticmethod
    def dtype(t):
        return np.dtype({5120:'i1',5121:'u1',5122:'<i2',5123:'<u2',5125:'<u4',5126:'<f4'}[t])

    def read(self,a,c,k,typ):
        v=idx(self.d['bufferViews'],a['bufferView']); dt=self.dtype(typ)
        width=k*dt.itemsize
        stride=v.get('byteStride',width); offset=a.get('byteOffset',0)
        require(type(offset) is int and type(stride) is int and 0<=offset and width<=stride<=252
                and not (offset%dt.itemsize or stride%dt.itemsize) and offset+(c-1)*stride+width<=v['byteLength'],
                'Accessor outside buffer view')
        return np.ndarray((c,k),dtype=dt,buffer=self.bin,offset=v.get('byteOffset',0)+offset,strides=(stride,dt.itemsize))

    def values(self,i,k=None,n=None):
        a=idx(self.arr,i)
        require((not k or a.shape[1]==k) and (not n or len(a)==n),'Accessor shape mismatch')
        return a

    def textures(self):
        d=self.d
        images=[]
        for image in d.get('images',[]):
            v=idx(d['bufferViews'],image['bufferView']); start=v.get('byteOffset',0)
            raw=bytes(self.bin[start:start+v['byteLength']])
            with Image.open(io.BytesIO(raw)) as im:
                require({'PNG':'image/png','JPEG':'image/jpeg'}.get(im.format)==image['mimeType'] and im.width*im.height<=67108864,'Unsupported texture')
                im.verify()
            with Image.open(io.BytesIO(raw)) as im: im.load()
            images.append(digest(raw))
        refs=[]
        for tx in d.get('textures',[]):
            if 'sampler' in tx: idx(d['samplers'],tx['sampler'])
            refs.append(idx(images,tx['source']))
        mats=[]
        for mat in d.get('materials',[]):
            slots={}
            for name,t in {**mat,**mat.get('pbrMetallicRoughness',{})}.items():
                if name.endswith('Texture'):
                    slots[name]=dict(hash=idx(refs,t['index']),uv=t.get('texCoord',0),
                        space='sRGB' if name in ('baseColorTexture','emissiveTexture') else 'linear')
            require(mat.get('alphaMode','OPAQUE') in ('OPAQUE','MASK','BLEND'),'Bad alpha mode')
            mats.append(dict(name=mat.get('name'),alpha=mat.get('alphaMode','OPAQUE'),maps=slots))
        return mats,images

    def inspect(self,*,posed=False):
        d=self.d; nodes=d['nodes']; world={}; parents={}
        def visit(i,parent,depth):
            require(i not in world and depth<=256,'Repeated joint, cycle or excessive hierarchy')
            node=idx(nodes,i)
            require('camera' not in node and 'KHR_lights_punctual' not in node.get('extensions',{}),'Actors cannot add cameras or lamps')
            parents[i]=parent
            world[i]=(np.eye(4) if parent is None else world[parent])@matrix(node)
            for child in node.get('children',[]): visit(child,i,depth+1)
        for i in idx(d['scenes'],d.get('scene',0))['nodes']: visit(i,None,0)
        require(len(world)==len(nodes),'Unreachable joint or secondary scene')
        mats,images=self.textures()
        joints=set(); binds=[]; labels={i:n.get('name',f'node_{i}') for i,n in enumerate(nodes)}
        for s in d.get('skins',[]):
            js=s['joints']
            require(js and len(set(js))==len(js) and all(j in world for j in js),'Missing or duplicate joint')
            if 'skeleton' in s: idx(nodes,s['skeleton'])
            joints.update(js)
            inv=self.values(s['inverseBindMatrices'],16,len(js)).reshape(-1,4,4).transpose(0,2,1)
            require(np.allclose(inv[:,3,:],[0,0,0,1],atol=2e-5) and np.all(abs(np.linalg.det(inv[:,:3,:3]))>1e-14),'Singular inverse bind')
            binds.append((digest(inv.tobytes()),np.stack([world[j] for j in js])@inv))
        jointmap={labels[i]:i for i in sorted(joints)}
        require(len(jointmap)==len(joints),'Duplicate joint names')
        meshes=[]; lows=[]; highs=[]; names={}; maxw=0; shapes=set(); worst=0.; opposed=0; seen=0
        import hashlib
        mh=hashlib.sha256()
        for i,n in enumerate(nodes):
            if 'mesh' not in n: continue
            mesh=idx(d['meshes'],n['mesh']); key=mesh.get('name',labels[i])
            num=len(mesh['primitives'][0].get('targets',[]))
            targets=mesh.get('extras',{}).get('targetNames',[str(k) for k in range(num)])
            require(len(targets)==num and len(set(targets))==num,'Missing or duplicate morph names')
            for weights in [mesh.get('weights'),n.get('weights')]:
                if weights is not None: require(len(weights)==num,'Invalid default morph weights')
            names[i]=targets; shapes.update(targets)
            for primitive in mesh['primitives']:
                require(primitive.get('mode',4)==4,'Only triangle meshes supported')
                attrs=primitive['attributes']; p=self.values(attrs['POSITION'],3); size=len(p)
                for k,v in sorted(attrs.items()):
                    ar=self.values(v,None,size)
                    mh.update(k.encode()); mh.update(ar.tobytes())
                faces=self.values(primitive['indices'],1).ravel() if 'indices' in primitive else np.arange(size,dtype='u4')
                require(faces.dtype.kind=='u' and len(faces)%3==0 and faces.max()<size,'Triangle indices outside mesh')
                mh.update(faces.tobytes())
                if 'NORMAL' in attrs:
                    normal=self.values(attrs['NORMAL'],3)
                    require(np.allclose(np.linalg.norm(normal,axis=1),1,atol=.025),'Invalid normal lengths')
                    a,b,c=p[faces.reshape(-1,3)].transpose(1,0,2)
                    dots=np.sum(np.cross(b-a,c-a)*normal[faces.reshape(-1,3)].mean(axis=1),axis=1)
                    opposed+=int((dots< -1e-12).sum()); seen+=int((abs(dots)>1e-12).sum())
                if 'TANGENT' in attrs:
                    tan=self.values(attrs['TANGENT'],4)
                    require(np.allclose(abs(tan[:,3]),1,atol=.005),'Bad tangent sign')
                if 'material' in primitive:
                    for tx in idx(mats,primitive['material'])['maps'].values():
                        self.values(attrs['TEXCOORD_'+str(tx['uv'])],2,size)
                require(len(primitive.get('targets',[]))==num,'Morph count mismatch')
                for t in primitive.get('targets',[]):
                    for v in t.values(): mh.update(self.values(v,3,size).tobytes())
                if 'skin' in n:
                    _,bind=idx(binds,n['skin'])
                    sets={a[7:] for a in attrs if a.startswith('JOINTS_')}
                    require(sets=={a[8:] for a in attrs if a.startswith('WEIGHTS_')} and sets in ({'0'},{'0','1'}),'Use 4 or 8 influences with paired joints and weights')
                    sums=np.zeros(size); counts=np.zeros(size,int)
                    if posed: skinned=np.zeros((size,3))
                    for s in sorted(sets):
                        j=self.values(attrs['JOINTS_'+s],4)
                        w=self.values(attrs['WEIGHTS_'+s],4)
                        require(j.dtype.kind=='u' and j.max()<len(bind),'Missing bone index')
                        require(w.min()>=0 and w.max()<=1,'Negative or excessive weights')
                        sums+=w.sum(axis=1); counts+=(w>0).sum(axis=1)
                        if posed:
                            for col in range(4):
                                for lo in range(0,size,65536):
                                    sl=slice(lo,lo+65536)
                                    m=bind[j[sl,col]]
                                    skinned[sl]+=w[sl,col,None]*(np.einsum('ijk,ik->ij',m[:,:3,:3],p[sl])+m[:,:3,3])
                    require(np.max(abs(sums-1))<.002,'Skin weights do not sum to one')
                    maxw=max(maxw,int(counts.max()))
                    error=float(np.max(abs(bind-bind[0])))
                    worst=max(worst,error)
                    require(posed or error<.002,'Joint bind transforms disagree. Export a neutral animation rig')
                    transform=bind[0]
                else:
                    require(not any(a.startswith(('JOINTS_','WEIGHTS_')) for a in attrs),'Missing skin on weighted mesh')
                    transform=world[i]
                pos=skinned if posed and 'skin' in n else p@transform[:3,:3].T+transform[:3,3]
                lows.append(pos.min(0)); highs.append(pos.max(0))
                meshes.append(dict(mesh=key,node=labels[i],triangles=len(faces)//3,vertices=size,skin=n.get('skin'),
                    material=primitive.get('material'),morphs=targets,attributes=sorted(attrs)))
        require(meshes and seen>=opposed*2,'Missing meshes or inverted normals')
        low=np.min(lows,axis=0); high=np.max(highs,axis=0)
        require(np.isfinite([low,high]).all(),'Invalid rest bounds')
        clips=[]; ranges={}; owners=set()
        for a in d.get('animations',[]):
            channels=[]; end=0.; seen_channels=set()
            for ch in a['channels']:
                s=idx(a['samplers'],ch['sampler']); kind=ch['target']['path']; i=ch['target']['node']
                idx(nodes,i)
                require((i,kind) not in seen_channels and 'matrix' not in nodes[i],'Duplicate or matrix animation')
                seen_channels.add((i,kind))
                clock=self.values(s['input'],1).ravel()
                require(clock[0]>=0 and (np.diff(clock)>0).all(),'Invalid clip clock')
                interp=s.get('interpolation','LINEAR')
                require(interp in ['LINEAR','STEP'],'Bake clip to linear or step keys')
                end=max(end,float(clock[-1]))
                if kind=='weights':
                    require(names.get(i),'Missing morph targets')
                    values=self.values(s['output'],1,len(clock)*len(names[i])).reshape(len(clock),-1)
                    for key,v in zip(names[i],values.T):
                        bounds=ranges.get(key,[float(v.min()),float(v.max())])
                        ranges[key]=[min(bounds[0],float(v.min())),max(bounds[1],float(v.max()))]
                        if np.ptp(v)>1e-6: owners.add(key)
                else:
                    require(kind in ('rotation','translation','scale'),'Unsupported animation channel')
                    v=self.values(s['output'],4 if kind=='rotation' else 3,len(clock))
                    if kind=='rotation': require(np.allclose(np.linalg.norm(v,axis=1),1,atol=.002),'Invalid animated quaternion')
                    if kind=='scale': require((v>0).all(),'Invalid animated scale')
                channels.append([labels[i],kind,len(clock)])
            clips.append(dict(name=a.get('name',''),duration=end,channels=channels))
        mapping={}
        for semantic,pattern in [('head',r'(head|headjoint)'),('hips',r'(pelvis|hips)'),('jaw','jaw'),
            ('leftFoot','(footl|leftfoot|lfoot)'),('rightFoot','(footr|rightfoot|rfoot)'),
            ('leftEye','(eyel|lefteye|leye)'),('rightEye','(eyer|righteye|reye)')]:
            found=[name for name in jointmap if re.fullmatch(pattern,re.sub('[^a-z]','',name.lower().split(':')[-1]))]
            if len(found)==1: mapping[semantic]=found[0]
        caps={k:sorted(x for x in shapes if re.search(pat,x,re.I)) for k,pat in
              [('blink','blink|lidclose'),('smile','smile'),('gaze','eyelook|gaze'),('speech','viseme|mouthclose|phoneme')]}
        if all(x in mapping for x in ['leftEye','rightEye']): caps['gaze']+=[mapping['leftEye'],mapping['rightEye']]
        missing=[k for k,v in {**caps,'rig':maxw,'clip':clips,'normal coverage':seen,'head joint':mapping.get('head')}.items() if not v]
        return dict(glbSha256=self.sha,meshes=meshes,materials=mats,images=images,extensions=d.get('extensionsUsed',[]),
            hierarchy=[[labels[i],parents[i]] for i in range(len(nodes))],jointMap=jointmap,semantics=mapping,
            unmapped=sorted(set(jointmap)-set(mapping.values())),bindHash=digest([v[0] for v in binds]),maxBindError=worst,
            meshHash=mh.hexdigest(),materialsHash=digest([mats,images,d.get('materials',[])]),maxInfluences=maxw,
            inverseBindCounts=[len(b) for _,b in binds],bounds=[low.tolist(),high.tolist()],height=float(high[1]-low[1]),
            footPlane=float(low[1]),opposedNormals=opposed,clips=clips,morphs=sorted(shapes),morphRanges=ranges,
            animatedMorphs=sorted(owners),capabilities=caps,missing=missing)

def inspect(path,*,posed=False):
    try:
        return GLB(path).inspect(posed=posed)
    except (KeyError,IndexError,TypeError,OverflowError,AttributeError,RecursionError,struct.error,ArithmeticError) as e:
        raise ValueError(f'Invalid GLB field or missing dependency: {e}') from e
