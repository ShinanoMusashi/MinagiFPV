"""Trowelled concrete. Work in Blender metres before changing handedness.
Averaging the normals of a crack wall and the unbroken floor stretches a
several-mm divot into a room-sized highlight. Split the shoulders instead.
"""
import numpy as np

ROOM='NK  Worn screed'
EAST='R1   •   Root heave    /    east apron'
def split_rims(pos,tri,reverse,indoor):
    a,b,c=pos[tri].transpose(1,0,2)
    cross=np.cross(b-a,c-a)*(-1. if reverse else 1.)
    area=np.linalg.norm(cross,axis=1)
    unit=cross/np.maximum(area[:,None],1.e-15)
    # Preserve the flat trowel datum even where the long empty triangles
    # meet the rolled edge of a tiny cavity. The apron really rises at the tree.
    level=(np.min(pos[tri,2],axis=1)>pos[:,2].max()-.00002) if indoor else np.zeros(len(tri),bool)
    level&=unit[:,2]>.999
    top=unit[:,2]>.80
    # A weighted reference normal for the walkable skin only. Steep sidewalls,
    # undersides, and eroded rims have their own corners.
    acc=np.zeros_like(pos)
    wt=np.minimum(area,.0016)*np.clip((unit[:,2]-.78)*5.,0.,1.)
    for axis in range(3):
        np.add.at(acc,tri[:,axis],unit*wt[:,None])
    acc/=np.maximum(np.linalg.norm(acc,axis=1,keepdims=True),1.e-18)
    acc[acc[:,2]<.2]=[0,0,1]
    N=acc[tri]
    agree=np.min((N*unit[:,None,:]).sum(axis=-1),axis=1)
    hard=(~top)|(agree<.942)
    if indoor:hard|=(~level)&(unit[:,2]<.994)
    N[hard]=unit[hard,None,:]
    N[level]=[0,0,1]
    N[area<1.e-14]=[0,0,1]
    # Only duplicate corners that have genuinely different shading normals.
    ids=tri.reshape(-1)
    v=np.column_stack((ids,np.rint(N.reshape(-1,3)*15000).astype(np.int32)))
    _,pick,inv=np.unique(v,axis=0,return_index=True,return_inverse=True)
    ix=ids[pick]
    return pos[ix],N.reshape(-1,3)[pick],inv.reshape(-1,3).astype('I'),ix

def apron_tint(mesh):
    # Preserve the artist's actual R1 crack centres, weathered lips and dampness.
    fields=[]
    for key in ('R1 Silt','R1 Lip','R1 Damp'):
        attr=mesh.attributes[key]
        assert attr.domain=='POINT'
        v=np.empty(len(mesh.vertices),'f')
        attr.data.foreach_get('value',v)
        fields.append(v)
    return np.stack(fields,1)

