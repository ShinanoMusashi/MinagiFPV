"""Fit a non-colliding snow load to the existing survey, keeping the original stream intact.
Run with Blender's numpy-enabled interpreter. All working positions are centimetres.
"""
import numpy as np, struct
from stationlib import raw,flight,unit
class Patch:
    def __init__(self,key,region,z,step,powder=4.6,thin=False):
        self.key=key
        self.xy=np.array(region[:2])
        self.step=step
        self.load=powder
        self.thin=thin
        self.z=z
        self.field=np.zeros(tuple((np.ceil((np.asarray(region[2:])-self.xy)/step)+3).astype(int)[::-1]),dtype='f')
    def cast(self,pos,t):
        # Rasterise only the world-facing upper envelope of the original triangles.
        if self.thin:
            # Top surfaces are clockwise in Minagi.bin. Intersecting or open
            # shells at branch forks must not grow a bright underside.
            a,b,c=pos[t,:3].transpose(1,0,2)
            face=unit(np.cross(c-a,b-a))[:,2]
            smooth=pos[t,5].mean(1)
            t=t[(face>.19)&(smooth>.23)]
            if not len(t): return
        p=pos[:,:3].copy()
        p[:,:2]=(p[:,:2]-self.xy)/self.step
        pts=p[t]
        h,w=self.field.shape
        lo=pts.min(1); hi=pts.max(1)
        keep=(hi[:,2]>self.z[0])&(lo[:,2]<self.z[1])&(lo[:,0]<w-1)&(lo[:,1]<h-1)&(hi[:,0]>0)&(hi[:,1]>0)
        ij=np.maximum(0,np.ceil(lo[keep,:2])).astype('i')
        ext=np.minimum((w-1,h-1),np.floor(hi[keep,:2])).astype('i')-ij+1
        u=pts[keep]
        delta=u[:,1:]-u[:,:1]
        n=np.cross(delta[:,0],delta[:,1])
        valid=(ext.min(1)>0)&(abs(n[:,2])>1.e-6)
        area=ext[:,0]*ext[:,1]
        idx=np.where(valid)[0]
        if not len(idx):return
        budget=np.cumsum(area[idx],dtype='int64')//490000
        for batch in np.split(idx,np.where(np.diff(budget)>0)[0]+1):
            sizes=area[batch]
            indices=np.repeat(batch,sizes)
            pixels=np.arange(len(indices))-np.repeat(np.cumsum(sizes)-sizes,sizes)
            iy,ix=np.divmod(pixels,ext[indices,0])
            ix+=ij[indices,0];iy+=ij[indices,1]
            rx,ry=ix-u[indices,0,0],iy-u[indices,0,1]
            a,b=delta[indices,0],delta[indices,1]
            d=1./n[indices,2]
            wa=(rx*b[:,1]-ry*b[:,0])*d
            wb=(ry*a[:,0]-rx*a[:,1])*d
            z=u[indices,0,2]+wa*a[:,2]+wb*b[:,2]
            ok=(wa>=-1e-5)&(wb>=-1e-5)&(wa+wb<1.00001)&(z>self.z[0])&(z<self.z[1])
            np.maximum.at(self.field,(iy[ok],ix[ok]),z[ok])
    def mesh(self):
        z=self.field.copy()
        h,w=z.shape
        y,x=np.mgrid[:h,:w]*self.step
        x=x+self.xy[0];y=y+self.xy[1]
        depth=self.load*(.876+.092*np.sin(.047*x+.021*y)+.105*np.sin(.036*y-.011*x)+.062*np.cos(x*.238)*np.cos(y*.17))
        depth+=.16*np.sin(x*.644+y*.227)
        slope=np.zeros_like(z)
        for iteration in range(2):
            # Smooth only across neighbours on the same local surface.
            total=z*3.; weight=np.full(z.shape,3.)
            for ij in ((1,0),(-1,0),(0,1),(0,-1)):
                v=np.roll(z,ij,axis=(0,1))
                ok=(v>0)&(np.abs(v-z)<self.step*1.67)
                weight+=ok
                total+=v*ok
                if iteration==0:slope+=ok
            z=np.where(z>0,total/weight,0)
        thick=depth*np.clip(slope*.303,.24,1.)
        grid=np.stack((x,y,z+thick),axis=-1).reshape(-1,3)
        a=np.arange((h-1)*w).reshape(h-1,w)[:,:-1].reshape(-1)
        tri=np.concatenate([np.stack((a,a+1,a+w+1),1),np.stack((a,a+w+1,a+w),1)])
        samples=z.ravel()[tri]
        ok=(samples.min(1)>0)&(np.ptp(samples,axis=1)<self.step*(1.66 if self.thin else 2.25))
        tri=tri[ok]
        if not len(tri):return np.empty((0,6)),tri
        edges=np.concatenate([tri[:,[0,1]],tri[:,[1,2]],tri[:,[2,0]]])
        _,ei,count=np.unique(np.sort(edges,axis=1),axis=0,return_index=True,return_counts=True)
        rim=edges[ei[count==1]]
        # A rolled-over lip goes down into the actual eave rather than leaving a
        # paper-thin floating sheet at the edge or a horizontal cap across a gap.
        ix,inv=np.unique(rim,return_inverse=True); inv=inv.reshape(-1,2)+len(grid)
        g,h0=rim.T
        if self.thin:
            # Marching across a steep rock with a rectangular grid creates
            # staircase-shaped rims. Relax *along each connected outline*,
            # never across a gap between a branch and its neighbour.
            count=np.bincount(rim.ravel(),minlength=len(grid))
            loop=ix[count[ix]==2]
            before=grid[loop].copy()
            for iteration in range(5):
                goal=np.zeros_like(grid)
                np.add.at(goal,g,grid[h0])
                np.add.at(goal,h0,grid[g])
                delta=(goal[loop]*.5-grid[loop])*.49
                move=grid[loop]+delta-before
                limit=np.maximum(1.,np.linalg.norm(move,axis=1)/(.76*self.step))
                grid[loop]=before+move/limit[:,None]
            # Fade the last centimetres of cover into the existing, rough
            # frost material instead of terminating in a vertical wall.
            # On organic forms gravity thins the cap on steep faces and the
            # last band sinks into the base geometry. Use actual samples for the
            # slope. Do not smooth over empty cells, cliff drops or fork gaps.
            raw=self.field
            support=np.zeros_like(raw)
            for axis in (0,1):
                prev=np.roll(raw,1,axis=axis)
                nxt=np.roll(raw,-1,axis=axis)
                support+=np.minimum(3.,((prev-nxt)*(.5/self.step))**2)
            up=1./np.sqrt(1.+support)
            fade=np.clip((up-.65)/.28,0.,1.)
            fade*=fade*(3.-2.*fade)
            blend=np.clip((slope-2)/2.,0.,1.)*fade
            # Diffuse the load over a few centimetres before intersecting it
            # with stone or bark, while leaving deep cracks exposed.
            for iteration in range(3):
                total=blend*3.
                weight=np.full(z.shape,3.)
                for ij in ((1,0),(-1,0),(0,1),(0,-1)):
                    near=np.roll(raw,ij,axis=(0,1))
                    same=(near>0)&(np.abs(near-raw)<self.step*1.33)
                    total+=np.roll(blend,ij,axis=(0,1))*same
                    weight+=same
                blend=total/weight
                blend.ravel()[ix]=0.
            cover=(.27*raw+.73*z)+thick*blend-1.71*(1.-blend)
            grid[:,2]=cover.ravel()
            grid[ix,2]=np.minimum(grid[ix,2],raw.ravel()[ix]-1.43)
            inside=grid[:,2]-raw.ravel()
            tri=tri[inside[tri].max(1)>-.24]
        normal=np.zeros_like(grid)
        n=np.cross(grid[tri[:,1]]-grid[tri[:,0]],grid[tri[:,2]]-grid[tri[:,0]])
        for i in range(3):np.add.at(normal,tri[:,i],n)
        normal=unit(normal)
        if self.thin:
            # No separate overhang is necessary on these buried boundaries.
            data=np.column_stack((grid,normal))
            use,idx=np.unique(tri,return_inverse=True)
            return data[use],idx.reshape(-1,3)
        n=np.zeros_like(grid)
        along=grid[h0]-grid[g]
        side=unit(np.column_stack((along[:,1],-along[:,0],np.zeros(len(along)))))
        np.add.at(n,g,side);np.add.at(n,h0,side)
        side=unit(n[ix])
        normal[ix]=unit(.86*normal[ix]+.71*side)
        skirt=grid[ix].copy()
        skirt[:,:2]-=side[:,:2]*min(.39*self.step,.86)
        skirt[:,2]=self.field.ravel()[ix]-.88
        g1,h1=inv.T
        tri=np.concatenate([tri,np.stack((h0,g,g1),1),np.stack((h0,g1,h1),1)])
        data=np.column_stack((np.vstack((grid,skirt)),np.vstack((normal,side))))
        use,idx=np.unique(tri,return_inverse=True)
        return data[use],idx.reshape(-1,3)
patches=[
 Patch('Lacquer',(-330,2164,330,2237),(421,520),1.95,6.2),
 Patch('Lacquer',(-300,2164,300,2237),(293,413),1.68,3.47),
 Patch('Eave',(-366,-766,366,-259),(400,505),3.55,6.6),
 Patch('Hall',(-1221,-3295,-396,-2508),(1016,1325),4.15,8.41),
 Patch('Rock',(-1047,-2591,-985,-2526),(871,916),1.26,4.1),
 Patch('Rock',(-636,-2574,-574,-2511),(869,915),1.26,4.3),
 Patch('Crag',(-1450,-2654,-234,-827),(177,929),3.37,3.51,True),
 Patch('Bole',(102,-1236,1352,-233),(272,1255),2.94,3.86,True),
]
for k,flags,v,tri in raw(flight/'Minagi.bin'):
    if flags&24:continue
    for patch in patches:
        if patch.key==k.split('~')[0]:patch.cast(v,tri)
meshes=[];indices=[];offset=0
for patch in patches:
    a,b=patch.mesh()
    print(patch.key,len(a),len(b),a[:,:3].min(0).round(1) if len(a) else '-')
    assert len(a)>12
    meshes.append(a);indices.append(b+offset);offset+=len(a)
v=np.concatenate(meshes).astype('<f4');# The station exporter changes the sign of survey Y. Our raster is already in
# engine coordinates, so reverse only the triangle winding, not its up normals.
t=np.concatenate(indices)[:,[0,2,1]].astype('<u4')
a,b,c=v[t,:3].transpose(1,0,2)
test=(np.cross(b-a,c-a)*v[t[:,0],3:6]).sum(1)<0
assert test.mean()>.95, 'UE front face orientation'
assert np.isfinite(v).all() and t.max()<len(v)
with (flight/'Snow.bin').open('wb')as out:
    out.write(struct.pack('<4sII',b'SNO1',len(v),t.size))
    v.tofile(out);t.tofile(out)

