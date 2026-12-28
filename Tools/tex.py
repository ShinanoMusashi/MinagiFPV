from pathlib import Path
import bpy as b,json,re,numpy as np
root=Path(__file__).resolve().parents[1]
to=root/'SourceArt';to.mkdir(exist_ok=True)
refs={}
for i in b.data.images:
 if not i.packed_file:continue
 nm=i.name;k=''
 if nm.startswith('TP ') and ('color' in nm.lower()):k='TP'+nm[3:5]
 if nm.startswith('Color_'):k='Pole' if '01a2bd45' in nm else 'Hut'+nm[10:14]
 for tag,n in [('LeafSet029_Color','Leaf'),('dark_wooden_planks_Diff','Dark'),('worn_planks_Diff','Wood'),('weathered_peeling','Flake'),('bark_brown_02_Dif','Bark'),('concrete_floor_01_Diff','Stone'),('damaged_concrete_floor_Dif','Crack'),('concrete_wall_008_Diff','Wall'),('Rock010_Color','Rock'),('Rock028_Color','Slate'),('rusty_iron_02_Diff','Rust'),('Moss003_Color','Moss')]:
    if tag in nm and not ('rough' in nm.lower()or 'nor_' in nm):k=n
 if k:
    raw=i.packed_file.data
    ext='.png'if raw.startswith(b'\x89PNG')else '.jpg'if raw.startswith(b'\xff\xd8')else '.tex'
    (to/(k+ext)).write_bytes(raw);refs[nm]=k;print(nm[:30],k,ext)
 if nm.startswith('14 '):
    # Store the scene's original linear equirectangular sky scaled into the 8-bit runtime range.
    i.scale(4096,1024)
    pix=np.empty(4096*1024*4,'f');i.pixels.foreach_get(pix)
    pix=pix.reshape((-1,4));print('sky percentiles',np.quantile(pix[:,:3],[.05,.5,.75,.95,.99,.999,.99999]))
    pix[:,:3]=np.clip(pix[:,:3]/4,0,1);pix[:,3]=1
    i.pixels.foreach_set(pix.ravel());i.filepath_raw=str(to/'Sky.png');i.file_format='PNG';i.save()
(root/'Proof/textures.json').write_text(json.dumps(refs,ensure_ascii=False,indent=1))
