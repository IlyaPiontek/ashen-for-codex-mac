"""BVH FK for ASHEN. World joint arrays in source units. Requires numpy."""
import numpy as np
def decode(text):
    hierarchy,motion=text.split('MOTION',1)
    names=[]; parents=[]; offsets=[]; channels=[]; stack=[]
    for row in hierarchy.splitlines():
        a=row.split()
        if not a: continue
        if a[0] in ('ROOT','JOINT','End'):
            names.append(a[1] if a[0]!='End' else names[stack[-1]]+'End')
            parents.append(stack[-1] if stack else -1)
            offsets.append(None);channels.append([])
        elif a[0]=='{': stack.append(len(names)-1)
        elif a[0]=='}': stack.pop()
        elif a[0]=='OFFSET': offsets[-1]=list(map(float,a[1:]))
        elif a[0]=='CHANNELS':
            channels[-1]=a[2:]
            assert int(a[1])==len(a)-2
    assert not stack and len(names)==len(set(names))
    n,dt,values=motion.strip().split('\n',2)
    n=int(n.split(':')[1]);dt=float(dt.split(':')[1])
    v=np.fromstring(values,sep=' ').reshape(n,sum(map(len,channels)))
    assert dt>0 and np.isfinite(v).all()
    joints={}; rotations=[]; k=0
    for i,name in enumerate(names):
        r=np.tile(np.eye(3),(n,1,1))
        p=np.tile(np.array(offsets[i],float),(n,1))
        parent=parents[i]
        for ch in channels[i]:
            axis='XYZ'.index(ch[0])
            if ch[1:]=='position': p[:,axis]+=v[:,k]
            else:
                assert ch[1:]=='rotation'
                t=np.deg2rad(v[:,k]);a,b=(axis+1)%3,(axis+2)%3
                m=np.tile(np.eye(3),(n,1,1))
                m[:,a,a]=m[:,b,b]=np.cos(t)
                m[:,a,b]=-np.sin(t);m[:,b,a]=np.sin(t)
                r=r@m
            k+=1
        if parent>=0:
            p=joints[names[parent]]+np.einsum('nij,nj->ni',rotations[parent],p)
            r=rotations[parent]@r
        rotations.append(r)
        joints[name]=p
    return dt,joints
