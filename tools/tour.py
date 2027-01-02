"""tour.py <map> [<turns>]: views from every place of a map that its makers marked, for views.sh: x,y,z,pitch,yaw"""
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from level import Level
kinds = ('PathNode', 'InventorySpot', 'PlayerStart', 'Health', 'TranslatorEvent', 'MaleBodyTwo', 'Teleporter'); got = []
for a in Level(sys.argv[1]).actors:
    if a['class'] not in kinds: continue
    p = a['Location']
    if all(math.dist(p, q) > 220 for q in got): got.append(tuple(p))
turns = int(sys.argv[2]) if len(sys.argv) > 2 else 2
print(*('%d,%d,%d,0,%d' % (x, y, z + 25, (65536 * k // turns + i * 9000) % 65536) for i, (x, y, z) in enumerate(got) for k in range(turns)))
