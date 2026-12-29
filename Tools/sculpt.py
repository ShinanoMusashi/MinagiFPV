"""Unpack the original Tripo charts. glTF metallic/roughness uses G for roughness."""
from stationlib import *
from pack import read
for key, asset in [('Ajisai','06'),('Reef','09'),('Vermilion','10')]:
    file=root.parent/('S03_'+asset)/'Models'/(asset+'.glb')
    with open(file,'rb') as source:
        magic,num,bytesIn=struct.unpack('<4sII',source.read(12))
        assert magic==b'glTF' and num==2
        n,code=struct.unpack('<I4s',source.read(8)); assert code==b'JSON'
        g=json.loads(source.read(n));n,code=struct.unpack('<I4s',source.read(8))
        assert code==b'BIN\0'
        data=source.read(n)
        def get(tex):
            image=g['images'][g['textures'][tex['index']]['source']]
            fmt={'image/png':'png','image/jpeg':'jpg'}[image['mimeType']]
            v=g['bufferViews'][image['bufferView']]
            o=v.get('byteOffset',0)
            dst=bake/'Native'/(image['name']+'.'+fmt)
            dst.write_bytes(data[o:o+v['byteLength']])
            return read(dst,2048)
        material=g['materials'][0]; normal=get(material['normalTexture'])
        rough=get(material['pbrMetallicRoughness']['metallicRoughnessTexture'])[:,:,1]
        print(key,normal[:,:,:2].std().round(4),np.percentile(rough,[10,50,90]).round(3),flush=True)
        # glTF tangent space +Y becomes -Y on DX/UE textures.
        # Keep micro-relief above BC1 quantisation. The master material reverses this gain.
        x=(normal[:,:,0]-.5)*3.35+.5
        y=(.5-normal[:,:,1])*3.35+.5
        r=np.clip((rough-np.median(rough))*2.9+.5,.02,.98)
        raster(tiles/('Relief'+key+'.png'),np.stack([x,y,r],2))

