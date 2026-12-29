from stationlib import *
import sys
order=['Support','Trees','Grove','Verge','Foot','Bank','Ridges']
if len(sys.argv)>1:order=sys.argv[1:]
else:
    from silt import between
    from joint_roots import reseat
    order[0]=reseat()
    order.extend(between())
parts=[bake/(k+'.bin') for k in order]
combine(parts,bake/'LightMesh.bin','source_groups.json')
