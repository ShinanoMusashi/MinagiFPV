from pack import *
import struct
for k in ('Sprig','Clump','Crown','Ivy'):
 x=read(root/('Proof/'+k+'.png')) if k!='Ivy' else read(tiles/'Ivy.png')
 with (bake/(k+'.alpha')).open('wb') as out:
    out.write(struct.pack('<II',x.shape[1],x.shape[0]))
    np.asarray(x[:,:,3]*255,dtype='u1').tofile(out)
