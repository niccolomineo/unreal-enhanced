# builds the mod's classes from what the exporter wrote: mod.py <out> <x> <y> <z> <reach>
import sys, os, shutil, subprocess, math, struct, zlib, random
from concurrent.futures import ThreadPoolExecutor
from PIL import Image
out, src, code = sys.argv[1], 'src/EnhancedArt/', 'src/UnrealEnhanced/Classes/'  # the models are a package of their own, so that the scripts can change without them
focus, reach = tuple(map(float, sys.argv[2:5])), float(sys.argv[5])
skip = sys.argv[6].split(',') if len(sys.argv) > 6 else []
os.makedirs(src+'Classes', exist_ok=True)
for d in ('Models', 'Textures'):
    if os.path.isdir(src+d): shutil.move(src+d, 'old/%s-%d' % (d, len(os.listdir('old'))))
    os.makedirs(src+d)

def png(path, w, h, px):  # px: rows of (r,g,b,a)
    raw = b''.join(b'\0' + bytes(c for p in row for c in p) for row in px)
    chunk = lambda t, d: struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d))
    open(path, 'wb').write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 6, 0, 0, 0)) + chunk(b'IDAT', zlib.compress(raw, 9)) + chunk(b'IEND', b''))
random.seed(5)
# Plain: a soft grain around middle grey, that repeats
n = 128
g = [[0.0]*n for _ in range(n)]
for size, amount in ((4, 9), (8, 9), (16, 12), (64, 12)):
    k = [[random.uniform(-1, 1) for _ in range(size)] for _ in range(size)]
    for y in range(n):
        for x in range(n):
            u, v = x*size/n, y*size/n; i, j = int(u), int(v); u -= i; v -= j
            u, v = u*u*(3-2*u), v*v*(3-2*v)
            a = k[j][i]*(1-u) + k[j][(i+1) % size]*u; b = k[(j+1) % size][i]*(1-u) + k[(j+1) % size][(i+1) % size]*u
            g[y][x] += amount*(a*(1-v) + b*v)
png(src+'Textures/Plain.png', n, n, [[(int(128+c),)*3 + (255,) for c in row] for row in g])
pieces, hide, shades, twice, facts, cards = [], [], [], [], [], set()
for line in open(out+'/pieces.txt'):
    f = line.split()
    if f[0] == 'piece': pieces.append([f[1], tuple(map(float, f[2:5])), tuple(map(float, f[5:7])), []])
    elif f[0] == 'lod': pieces[-1][3].append([g.split(',') for g in f[1:]])
    elif f[0] == 'shade': shades.append(tuple(map(float, f[1:])))
    elif f[0] == 'deep': twice.append(f[1])
    elif f[0] == 'mix': continue
    elif f[0] == 'tint': cards.add('Card' + f[1])
    elif f[0] == 'sun': sun = tuple(map(float, f[1:]))
    elif f[0] in ('of', 'thing', 'part', 'bole', 'hole', 'near', 'block', 'hinge', 'crown', 'fire', 'lit', 'row'): facts.append(f)
    else: hide.append(f[1])
hide += sorted({f[2] for f in map(str.split, open(out+'/water.txt')) if f[0] == 'water' and 'Fire' not in f[2]} - set(hide))  # water.py makes new ones
pieces = [p for p in pieces if math.dist(p[1], focus) < reach and p[0][:4] not in skip]
# GrassCard: blades rooted along the bottom; the same strip in every colour the light gives them
w, h = 1024, 64
cover = [[0.0]*w for _ in range(h)]; tone = [[.8]*w for _ in range(h)]
for b in range(150):
    x0, tall, lean, wide, t = random.uniform(0, w), random.uniform(.35, .97)*h, random.uniform(-.4, .4)*h, random.uniform(3.2, 6.0), random.uniform(.62, 1.15)
    for y in range(int(tall)):
        u = y/tall; x = x0 + lean*u*u; half = wide*(1-u)**.7*.5
        for i in range(int(x-half-1), int(x+half+2)):
            c = max(0, min(1, half + .5 - abs(i - x)))
            if c > 0:
                q, k = h-1-y, i % w
                tone[q][k] = tone[q][k]*(1-c) + t*(.5+.6*u)*(1.12 if i < x else .88)*c; cover[q][k] = max(cover[q][k], c)
png(src+'Textures/GrassCard.png', w, h*len(shades), [[tuple(int(min(1, c*tone[q][k])*255) for c in s) + (int(cover[q][k]*255),) for k in range(w)] for s in shades for q in range(h)])
packages = sorted({g[0].split('.')[0] for p in pieces for l in p[3] for g in l if '.' in g[0]})
used = {g[0] for p in pieces for l in p[3] for g in l if '.' in g[0]}
twice = [t for t in twice if t in used]
deep = twice + sorted(t for t in used - set(twice) if t[:8] == 'GenEarth' or t in ('NaliCast.Wrck2', 'Ancient.ABasic4')) # first those that are their own macro texture, then rock and earth, which get our grain
# What stands within reach of a shot fired by someone: cubes of the level (seen.txt) where one can be, and the box of every model
room, lit = [], set()
for line in open(out+'/seen.txt'):
    f = line.split()
    if f[0] == 'see': room.append((f[1], list(map(float, f[2:8]))))
    elif f[0] == 'grid': grid, been = list(map(float, f[1:])), set()
    else: been.add(tuple(map(int, f[1:4])))
for name, b in room:
    if name[:3] not in ('Roc', 'Hou', 'Wal', 'Gap'): continue
    lo, hi = [int((b[k] - 250 - grid[k])//grid[3]) for k in range(3)], [int((b[k+3] + 250 - grid[k])//grid[3]) for k in range(3)]
    if any((x, y, z) in been for x in range(lo[0], hi[0]+1) for y in range(lo[1], hi[1]+1) for z in range(lo[2], hi[2]+1)): lit.add(name)
print(len(lit), 'models that shadows of moving lamps can fall on')
execs = ['#exec OBJ LOAD FILE="..\\Textures\\%s.utx" PACKAGE=%s' % (k, k) for k in packages]
execs += ['#exec TEXTURE IMPORT NAME=Plain FILE="../EnhancedArt/Textures/Plain.png" MIPS=ON LODSET=LODSET_None', '#exec TEXTURE IMPORT NAME=GrassCard FILE="../EnhancedArt/Textures/GrassCard.png" MIPS=ON LODSET=LODSET_None FLAGS=2']
for t in ('leaves', 'grounds'):
    if subprocess.run([sys.executable, 'tools/%s.py' % t, src+'Textures', out+'/pieces.txt']).returncode: sys.exit(1)
execs += ['#exec TEXTURE IMPORT NAME=%s FILE="../EnhancedArt/Textures/%s.dds" MIPS=ON LODSET=LODSET_None' % (f[:-4], f[:-4]) for f in sorted(os.listdir(src+'Textures')) if f[:3] == 'Mix']
execs += ['#exec TEXTURE IMPORT NAME=%s FILE="../EnhancedArt/Textures/%s.dds" MIPS=ON LODSET=LODSET_None FLAGS=2' % (c, c) for c in sorted(cards)]
light_ones = {f[1] for f in facts if f[0] == 'thing' and f[11] == '1'}
carried, gain = {f[2] for f in facts if f[0] == 'of' and f[1] in light_ones}, {}
def light(name): # its colours are few: one byte each instead of four
    picture = Image.open('%s/Textures/%s.png' % (out, name)).convert('RGB')
    if name in carried: # as bright as can be, and drawn darker: so it can also get brighter where there is more light
        gain[name] = [255/max(hi, 8) for lo, hi in picture.getextrema()]; picture = Image.merge('RGB', [c.point(lambda v: min(round(v*f), 255)) for c, f in zip(picture.split(), gain[name])])
    picture.quantize(256, Image.Quantize.MEDIANCUT, 2, dither=Image.Dither.NONE).save(src+'Textures/%s.pcx' % name)
with ThreadPoolExecutor() as pool: list(pool.map(light, [p[0] for p in pieces if p[0][:4] not in ('Gras', 'Card')]))
shutil.copy('art/Hull.png', src+'Textures/')
execs += ['#exec TEXTURE IMPORT NAME=Hull FILE="../EnhancedArt/Textures/Hull.png" MIPS=ON LODSET=LODSET_None']
full = lambda t: {'NaliCast.wood1': 'NaliCast.Panel.wood1'}.get(t, t)  # without its group the compiler takes another package's of that name; imports.py finds such
near = dict(Plan=.75, Leaf=.75, Card=.75, Rock=.75) # how much sooner than exported the lighter models come in
for name, at, until, lods in pieces:
    flat, bare = name[:4] in ('Gras', 'Card'), name[:4] in ('Leaf', 'Shad') # no light to lay over them: grass and leaves have it in their picture, bare things are drawn with their light alone
    if not flat: execs.append('#exec TEXTURE IMPORT NAME=L%s FILE="../EnhancedArt/Textures/%s.pcx" MIPS=OFF LODSET=LODSET_None' % (name, name))
    for l, groups in list(enumerate(lods))[::-1]:
        m = name + 'abc'[l]
        for e in ('.obj',) if flat else ('_uv2.obj',) if bare else ('.obj', '_uv2.obj'): shutil.copy('%s/Models/%s%s' % (out, m, e), src+'Models/')
        execs.append('#exec MESH MODELIMPORT STATICMESH MODELFILE="../EnhancedArt/Models/%s.obj" %sNAME=%s' % (m + '_uv2' * bare, '' if flat or bare else 'UV2="../EnhancedArt/Models/%s_uv2.obj" ' % m, m))
        if not flat and not bare: execs.append('#exec STATICMESH UV2 MESH=%s MODE=UV2_TextureOverlay STYLE=STY_Modulated' % m)
        for i, g in enumerate(groups):
            execs.append('#exec MESHMAP SETTEXTURE MESHMAP=%s NUM=%d TEXTURE=%s' % (m, i, 'L' + name if bare else full(g[0])))
            flags = [n for c, n in (('M', 'Masked'), ('T', 'TwoSided')) if c in g[1]]
            if flags or i: execs.append('#exec STATICMESH GROUP NAME=%s INDEX=%d FLAGS="%s" TEX=%d SMOOTH=0' % (m, i, ','.join(flags), i))
    for l in range(1, len(lods)):
        execs.append('#exec STATICMESH LOD NAME=%sa BIAS=%.4f LODMESH=%s' % (name, 800/(until[l-1]*near.get(name[:4], 1)), name + 'abc'[l]))
    if name in lit: # once more, for the light of moving lamps: added to what is there, and shadows fall on it. Not as it looks from farthest away: there is no such light there
        for l, groups in list(enumerate(lods[:2]))[::-1]:
            m = 'G' + name + 'abc'[l]
            execs.append('#exec MESH MODELIMPORT STATICMESH MODELFILE="../EnhancedArt/Models/%s.obj" NAME=%s' % (m[1:], m))
            for i, g in enumerate(groups):
                execs.append('#exec MESHMAP SETTEXTURE MESHMAP=%s NUM=%d TEXTURE=%s' % (m, i, full(g[0])))
                execs.append('#exec STATICMESH GROUP NAME=%s INDEX=%d FLAGS="Translucent" TEX=%d SMOOTH=0' % (m, i, i))
        for l in range(1, len(lods[:2])): execs.append('#exec STATICMESH LOD NAME=G%sa BIAS=%.4f LODMESH=G%s' % (name, 800/(until[l-1]*near.get(name[:4], 1)), name + 'abc'[l]))
spare = [p for p in pieces if p[0][:4] in ('Part', 'Shad')]  # what comes out of a thing when it breaks, and the light that gets to the ground then; the others stand where they are
pieces = [p for p in pieces if p[0][:4] not in ('Part', 'Shad')]
index = {p[0]: i for i, p in enumerate(pieces)}
V = lambda v: '(X=%g,Y=%g,Z=%g)' % tuple(v)
def turn(x, y, z):  # the engine's angles for three axes
    yaw, pitch = math.atan2(x[1], x[0]), math.atan2(x[2], math.hypot(x[0], x[1]))
    side = (-math.sin(yaw), math.cos(yaw), 0.0)
    up = (-math.sin(pitch)*math.cos(yaw), -math.sin(pitch)*math.sin(yaw), math.cos(pitch))
    roll = math.atan2(-sum(a*b for a, b in zip(y, up)), sum(a*b for a, b in zip(y, side)))
    return '(Pitch=%d,Yaw=%d,Roll=%d)' % tuple(round(a*32768/math.pi) for a in (pitch, yaw, roll))
part_of, things, parts, boles, holes, blocks, hinges, near_only, number, fires, lit_at, rows = {}, [], [], [], [], [], [], [], {}, [], [], []
have, under = {p[0] for p in spare}, {int(p[0][4:]): p for p in spare if p[0][:4] == 'Shad'}
crowns = [V(map(float, f[1:])) for f in facts if f[0] == 'crown']
owners = {f[1] for f in facts if f[0] == 'of' and f[2] in index}
for f in facts:
    if f[0] == 'thing' and (f[1] in owners or int(f[4]) >= 0):
        mine = [q for q in facts if q[0] == 'part' and q[1] == f[1] and q[2] in have]
        number[f[1]] = len(things)
        if f[11] == '1':  # how far its models reach: what the exporter says has room around it
            b = [q for o in facts if o[0] == 'of' and o[1] == f[1] for n, q in room if n == o[2]]
            lo, hi = [min(q[k] for q in b) for k in range(3)], [max(q[k+3] for q in b) for k in range(3)]
            f[5:11] = ['%.1f' % ((u + v)/2) for u, v in zip(lo, hi)] + ['%.1f' % ((v - u)/2) for u, v in zip(lo, hi)]
        things.append('(Of=%s,Health=%s,Hole=%s,P=%s,E=%s,First=%d,Count=%d,bLight=%s%s)' % (f[2], f[3], f[4], V(map(float, f[5:8])), V(map(float, f[8:11])), len(parts), len(mine), f[11] == '1', ',Under="%s",U=%s' % (under[int(f[1])][0], V(under[int(f[1])][1])) if int(f[1]) in under else ''))
        for q in mine:
            n = list(map(float, q[3:18]))
            parts.append('(N="%s",P=%s,R=%s,H=%s,bRooted=%s,bWood=%s)' % (q[2], V(n[:3]), turn(n[3:6], n[6:9], n[9:12]), V(n[12:15]), q[18] == '1', q[19] == '1'))
for f in facts:
    if f[0] == 'of' and f[2] in index and f[1] in number: part_of[f[2]] = number[f[1]] + 1
    elif f[0] == 'bole' and (f[6] == '-1' or f[6] in number): boles.append('(P=%s,R=%s,H=%s,T=%d)' % (V(map(float, f[1:4])), f[4], f[5], number.get(f[6], -1) + 1))
    elif f[0] == 'near' and f[1] in index: near_only.append(index[f[1]])
    elif f[0] == 'block' and (f[8] == '-1' or f[8] in number): blocks.append('(P=%s,E=%s,Yaw=%d,T=%d)' % (V(map(float, f[1:4])), V(map(float, f[4:7])), round(float(f[7])*32768/math.pi), number.get(f[8], -1) + 1))
    elif f[0] == 'hinge' and f[1] in number: hinges.append('(T=%d,On=%d,P=%s,X=%s,Far=%s)' % (number[f[1]] + 1, number.get(f[2], -1) + 1, V(map(float, f[3:6])), V(map(float, f[6:9])), f[9]))
    elif f[0] == 'fire': fires.append('(Kind=%s,P=%s)' % (f[1], V(map(float, f[2:5]))))
    elif f[0] == 'lit': lit_at.append('(P=%s,X=%s,Y=%s,Z=%s,First=%d)' % (V(map(float, f[1:4])), f[5], f[6], f[7], len(rows)))
    elif f[0] == 'row': rows.append(f[1])
    elif f[0] == 'hole': holes.append('(P=%s,Out=%s,Half=%s,Tall=%s,Deep=%s,T=%d)' % (V(map(float, f[2:5])), V(map(float, f[5:8])), f[8], f[9], f[10], number[f[1]] + 1))
# What is in sight from each cube of the level: the sets as text, 5 models a letter; for each column of cubes the numbers of theirs, 3 letters each
names, grid, sets, column, box = [], None, {}, {}, {}
for line in open(out+'/seen.txt'):
    f = line.split()
    if f[0] == 'see': names.append(f[1]); box[f[1]] = f[2:8]
    elif f[0] == 'grid': grid = list(map(int, f[1:]))
    else:
        bits = [0]*len(pieces)
        for n, c in zip(names, f[4]):
            if c == '1' and n in index: bits[index[n]] = 1
        bits += [0]*(-len(bits) % 5)
        text = ''.join(chr(48 + sum(b << k for k, b in enumerate(bits[i:i+5]))) for i in range(0, len(bits), 5))
        column.setdefault(int(f[1]) + int(f[2])*grid[4], {})[int(f[3])] = sets.setdefault(text, len(sets) + 1)
three = lambda n: chr(48 + (n & 31)) + chr(48 + (n >> 5 & 31)) + chr(48 + (n >> 10))
assert len(sets) < 32768
columns = [''.join(three(column.get(i, {}).get(z, 0)) for z in range(grid[6])) for i in range(grid[4]*grid[5])]
print(len(things), 'things', len(parts), 'parts', len(boles), 'posts and trees', len(sets), 'sets of', len(columns), 'columns')
row = 'A(%d)=(N="%s",P=(X=%g,Y=%g,Z=%g),T=%d%s,Lo=(X=%s,Y=%s,Z=%s),Hi=(X=%s,Y=%s,Z=%s))'
open(src+'Classes/EnhancedArt.uc', 'w').write('// The models of the mod and their light\nclass EnhancedArt extends Object;\n' + '\n'.join(execs) + '\n')
open(code+'EnhancedPlaces.uc', 'w').write('''// Written by mod.py: what stands where in NyLeve's Falls, and which textures of the game it takes the place of
class EnhancedPlaces extends Mutator;
struct ThingIs { var int Of; var float Health; var int Hole; var vector P, E; var int First, Count; var bool bLight; var string Under; var vector U; }; // Of: 0 wood, 1 clay, 2 staves, 3 stone. First, Count: of Q. bLight: one can carry it. Under, U: what makes the ground as light as it is without it
struct PartIs { var string N; var vector P; var rotator R; var vector H; var bool bRooted, bWood; };
struct BoleIs { var vector P; var float R, H; var int T; }; // trees, posts, round huts: one cannot walk through them
struct BlockIs { var vector P, E; var int Yaw, T; }; // solid with flat sides: floors, steps, rails. E: half its size
struct HingeIs { var int T, On; var vector P, X; var float Far; }; // what opens: turns around X in P by so much. On: what it hangs on, 0 = nothing that breaks
struct HoleIs { var vector P, Out; var float Half, Tall, Deep; var int T; }; // where a wall can give way: from its inner face on the floor outwards
struct FireIs { var int Kind; var vector P; }; // 0 smoke from a pipe, 1 a kiln, 2 a hearth, 3 what has nearly gone out
struct LitIs { var vector P; var int X, Y, Z, First; }; // cubes of 64, three letters each, for red, green and blue: how light it is there. First: of Row, one for each line along X
var FireIs Fire[%(fires)d];
var LitIs Lit[%(lits)d];
var string Row[%(lines)d];
var byte Bare[%(things)d]; // the ground under it has been made lighter
var ThingIs T[%(things)d];
var PartIs Q[%(parts)d];
var BoleIs B[%(boles)d];
var HoleIs H[%(holes)d];
var BlockIs Slab[%(blocks)d];
var HingeIs Hinge[%(hinges)d];
var int Inner[%(near)d]; // of A: only to be seen from near
var string Seen[%(sets)d], Column[%(columns)d]; // what is in sight from each cube of the level
var vector Corner;
var int Cube, Wide, High;
// As the game goes on
var EnhancedMesh Piece[%(pieces)d];
var BoundingBox Box[%(pieces)d];
var byte Away[%(pieces)d];      // 1 = broken, or a gap in a wall that still stands: never shown. 2 = moves about: always shown
var float Health[%(things)d];
var byte Broken[%(things)d];
var vector Now[%(things)d]; var rotator Turn[%(things)d]; // where it is, and how it lies
struct Place { var string N; var vector P; var int T; var vector G, Lo, Hi; }; // T: which thing it is part of, counted from 1. G: how much of its picture's red, green and blue it shows where it stands; none = all. Lo, Hi: how far it reaches; the engine's own answer counts specks in the air
var Place A[%(pieces)d];
struct Which { var string From; var name N; }; // package and name: other packages have textures of the same name
var Which Hide[%(hide)d], Deep[%(deep)d];
var Texture Hidden[%(hide)d], Deeper[%(deep)d], Detail[%(deep)d], Macro[%(deep)d]; // found in the game, and what those had before
var vector Sun; // where it is
var vector Crown[%(crowns)d]; // of the trees one can walk up to
var int Twice; // the first so many of Deep are their own macro texture, the others get our grain
defaultproperties
{
	Twice=%(twice)d
	Sun=(X=%(x)g,Y=%(y)g,Z=%(z)g)
%(rows)s
}
''' % dict(pieces=len(pieces), hide=len(hide), deep=len(deep), twice=len(twice), x=sun[0], y=sun[1], z=sun[2], things=len(things), parts=len(parts), boles=len(boles), holes=len(holes), blocks=len(blocks), hinges=len(hinges), near=len(near_only), crowns=len(crowns), fires=len(fires), lits=len(lit_at), lines=len(rows), sets=len(sets) + 1, columns=len(columns), rows='\n'.join(
	['\tCorner=' + V(grid[:3]), '\tCube=%d' % grid[3], '\tWide=%d' % grid[4], '\tHigh=%d' % grid[6]] + ['\tSeen(%d)="%s"' % (n, t) for t, n in sets.items()] + ['\tColumn(%d)="%s"' % c for c in enumerate(columns)] + ['\tRow(%d)="%s"' % c for c in enumerate(rows)] + ['\t%s(%d)=%s' % (w, i, x) for w, l in (('T', things), ('Q', parts), ('B', boles), ('H', holes), ('Slab', blocks), ('Hinge', hinges), ('Inner', near_only), ('Crown', crowns), ('Fire', fires), ('Lit', lit_at)) for i, x in enumerate(l)] +
	['\t' + row % (i, p[0], *p[1], part_of.get(p[0], 0), ',G=' + V([1/f for f in gain[p[0]]]) if p[0] in gain else '', *box.get(p[0], [0]*6)) for i, p in enumerate(pieces)] + ['\t%s(%d)=(From="%s.",N=%s)' % (w, i, *h.split('.')) for w, l in (('Hide', hide), ('Deep', deep)) for i, h in enumerate(l)])))
print(len(pieces), 'models', len(packages), 'packages', len(execs), 'commands')
