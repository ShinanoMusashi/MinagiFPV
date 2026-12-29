"""Verify the graphics assets used for the paired UE tests. Read-only.

Pass two pairs of project root directories, first old, then revised. Give
the folder of the release build first, followed by its measurement twin.
"""
from pathlib import Path
import hashlib, json, sys

def digest(path):
    h=hashlib.sha256()
    with path.open('rb') as f:
        for buf in iter(lambda:f.read(2**20),b''):h.update(buf)
    return h.hexdigest()

def snapshot(root):
    sources=(root/'Content',root/'Config')
    items={}
    for source in sources:
        for path in sorted(source.rglob('*')):
            if path.is_file() and path.suffix in {'.ini','.bin','.sun','.uasset','.umap'}:
                items[path.relative_to(root).as_posix()]=digest(path)
    return items

def verify(build,test):
    expected=snapshot(Path(build))
    observed=snapshot(Path(test))
    assert expected==observed,[n for n in expected.keys()|observed.keys() if expected.get(n)!=observed.get(n)]
    return {'files':len(expected),'asset_and_config_sha256':hashlib.sha256(json.dumps(expected,sort_keys=True).encode()).hexdigest(),
            'mesh_sha256':expected['Content/Flight/Minagi.bin'],'light_sha256':expected['Content/Flight/Minagi.sun']}

if __name__=='__main__':
    old,measure,new,movie=map(Path,sys.argv[1:])
    # No survey code in the old game. Its measurement copy has the new
    # cameras, without changes to the original input, optics or content.
    camera_files=['PavingTrail.inl','PavingViews.inl','MinagiSurvey.cpp']
    for key in camera_files:
        assert len({digest(p/'Source/MinagiFPV'/key) for p in (measure,new,movie)})==1,key
    print(json.dumps(dict(before=verify(old,measure),after=verify(new,movie),
                          matched_cameras=camera_files),indent=2))
