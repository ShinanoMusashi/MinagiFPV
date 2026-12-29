"""Check left and right against the actual exported recordings, omitting labels."""
from pathlib import Path
import json, math, hashlib, subprocess
import numpy as np

here = Path(__file__).resolve().parents[1]/'Preview'/'Ground'
data = here/'Data'
frames = [0, 24, 42, 144, 216, 351, 413, 540, 591, 680, 843, 951, 1130, 1356,
          1424, 1520, 1620, 1710, 1800, 1859]

def luma(title):
    file = here/(title+'.mp4')
    info = json.loads((data/(title+'.audit.json')).read_text())
    assert info['digest'] == hashlib.sha256(file.read_bytes()).hexdigest()
    # Select by decoded frame index, including the very last picture.
    expr = 'select='+'+'.join(r'eq(n\,%d)'%f for f in frames)+',extractplanes=y'
    cmd = ['ffmpeg', '-nostdin', '-v', 'error', '-xerror', '-i', str(file),
           '-vf', expr, '-fps_mode', 'passthrough', '-pix_fmt', 'gray',
           '-f', 'rawvideo', 'pipe:1']
    return np.frombuffer(subprocess.check_output(cmd), 'u1').reshape(len(frames),810,1440)

original = luma('Original')
current = luma('Pass')
split = luma('Wipe')
records = []
for i,n in enumerate(frames):
    x = 2*round(720*(.5 + .377*math.cos(n/60*1.43+.515)))
    row = {'frame':n, 'divider_px':x}
    for side,src,area in [('left',original,slice(0,x-10)), ('right',current,slice(x+10,None))]:
        crop = (i,slice(80,None),area)
        err = np.abs(split[crop].astype(np.int16)-src[crop])
        row[side+'_mae'] = round(float(err.mean()),4)
        row[side+'_p99'] = round(float(np.percentile(err,99)),2)
        assert err.mean() < 2.5, row
    records.append(row)
report = {'source_left':'Original.mp4', 'source_right':'Pass.mp4','comparison':'Wipe.mp4',
          'metric':'absolute luma error, video code values. Skip top 80 px and 10 px on either side of divider.',
          'samples':records}
(data/'wipe_check.json').write_text(json.dumps(report,indent=2)+'\n')
print('Wipe checked on both sides of',len(records),'frames. Largest mean absolute error:',
      max(row[side+'_mae'] for side in ('left','right') for row in records))
