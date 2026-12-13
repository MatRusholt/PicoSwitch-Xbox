"""PicoSwitch, Pico W with 2x20 downward headers. Run with FreeCAD 1.1 Python.
Coordinates follow the official PicoW.stp. All dimensions in mm.
Optional first argument points to PicoW.stp to check the enclosure.
"""
from pathlib import Path
import sys
import FreeCAD as App, Part, MeshPart
V=App.Vector
folder=Path(__file__).resolve().parent
def path(name): return str(folder/name)
FREE=10.0  # space below PCB for the two downward rows
FLOOR=1.6
BOTTOM=FLOOR+FREE
TOP=BOTTOM+1.0
SEAM=TOP+5.0
HEIGHT=SEAM+1.6
# x runs across the PCB, y from the antenna to the USB connector
def box(x,y,z,a,b,c): return Part.makeBox(a,b,c,V(x,y,z))
def cyl(x,y,z,r,h): return Part.makeCylinder(r,h,V(x,y,z))
def rounded(x,y,z,a,b,c,r):
    s=box(x,y,z,a,b,c)
    return s.makeFillet(r,[e for e in s.Edges if e.BoundBox.ZLength>c-.01])
def chamfer(s,z,d):
    return s.makeChamfer(d,[e for e in s.Edges if abs(e.BoundBox.ZMax-z)<1e-5 and abs(e.BoundBox.ZMin-z)<1e-5])
def xz(points,y,length):
    v=[V(x,y,z) for x,z in points]
    return Part.Face(Part.makePolygon(v+[v[0]])).extrude(V(0,length,0))
def other(s): return s.mirror(V(10.5,0,0),V(1,0,0))
def both(s): return [s,other(s)]
def join(a,parts): return a.multiFuse(parts).removeSplitter()
def mesh(s,name):
    m=MeshPart.meshFromShape(Shape=s,LinearDeflection=.028,AngularDeflection=.11,Relative=False)
    m.write(path(name+'.stl'))
def shell(z,h): return rounded(-3.2,-2.6,z,27.4,56.2,h,3.2)
base=chamfer(shell(0,SEAM),0,.72)
base=chamfer(base,SEAM,.24)
base=base.cut(rounded(-1.6,-.36,FLOOR,24.2,51.72,HEIGHT,1.35))
# Split at the cable opening to avoid a bridge over the micro USB plug.
base=base.cut(box(2.8,50.9,TOP-3.4,15.4,5,9.5))
# Short edge guides and six PCB supports. Keep the 14 x 9 antenna zone clear.
pieces=[]
for y in (3.3,23.5,44.5):
    pieces+=both(xz([(-1.7,FLOOR-.1),(-.32,FLOOR-.1),(-.32,TOP+.15),(-1.12,TOP+.95),(-1.7,TOP+.95)],y,3.4))
for y in (11.7,32.8,48.8):
    pieces+=both(rounded(3.55,y-1.6,FLOOR-.1,2.95,3.2,FREE+.1,.56))
base=join(base,pieces)
# Snap sockets and a thumbnail recess at the end opposite USB.
for y in (13.7,37.3):
    for pocket in both(xz([(-1.48,SEAM-7.85),(-2.31,SEAM-7.85),(-2.31,SEAM-6.1),(-1.48,SEAM-5.27)],y-3.75,7.5)):
        base=base.cut(pocket)
base=base.cut(Part.makeCylinder(5.2,1.42,V(10.5,-2.75,SEAM+3.45),V(0,1,0)))
lid=chamfer(shell(SEAM,HEIGHT-SEAM),HEIGHT,.54)
lid=chamfer(lid,SEAM,.24)
parts=[]
for y in (13.7,37.3):
    # 0.95 thick cantilever, 0.28 mm undercut, tapered lead and release.
    parts+=both(xz([(-.50,SEAM+.1),(-.50,SEAM-8.0),(-1.17,SEAM-8.0),
                    (-1.88,SEAM-7.14),(-1.88,SEAM-6.60),(-1.45,SEAM-6.01),
                    (-1.45,SEAM+.1)],y-3.2,6.4))
# Stops clear of the header solder and the metal shield.
for y in (23.6,48.9):
    parts+=both(rounded(3.58,y-1.37,TOP+.25,2.58,2.74,SEAM-TOP-.15,.42))
# Registration against end walls, leaving access to the plug.
for x in (.1,18.55): parts.append(rounded(x,-.08,SEAM-2.1,2.35,1.28,2.2,.35))
for x in (.1,18.55): parts.append(rounded(x,49.5,SEAM-2.45,2.35,1.58,2.55,.32))
lid=join(lid,parts)
# Recessed front panel markings, printed face down.
for x,y,r,d in [(4.795,46.195,1.65,.50),(7,39,2.85,.55)]:
    lid=lid.cut(cyl(x,y,SEAM-.2,r,2.1))
    lid=lid.cut(Part.makeCone(r,r+d,d,V(x,y,HEIGHT-d)))
def engrave(tool):
    global lid
    lid=lid.cut(tool)
z=HEIGHT-.48
for dx,dy in [(0,2.65),(0,-2.65),(2.65,0),(-2.65,0)]:
    engrave(cyl(10.5+dx,16.9+dy,z,1.1,.7))
cross=rounded(6.7,30.05,z,7.6,2.2,.7,.42).fuse(rounded(9.4,27.35,z,2.2,7.6,.7,.42)).removeSplitter()
engrave(cross)
for x in (9.1,11.9):
    engrave(rounded(x-.5,22.64,z,1.0,2.75,.7,.46))
# Two shallow transverse grip lines on each side of the button area.
for x in (2.1,18.9):
    engrave(rounded(x-.53,12.42,z,1.06,22.7,.7,.51))
base=base.removeSplitter()
lid=lid.removeSplitter()
def check(name,a,b):
    v=a.common(b).Volume
    print(name,round(v,5))
    assert abs(v)<1e-5,name
for n,s in [('base',base),('lid',lid)]:
    print(n,s.BoundBox,s.Volume,s.isValid(),len(s.Solids))
    assert s.isValid() and len(s.Solids)==1
check('lid/base',base,lid)
case=Part.makeCompound([base,lid])
for x in (1.61,19.39):
    check('headers',case,box(x-1.35,.04,BOTTOM-9.5,2.70,50.92,12.85))
check('plug',case,box(3.25,52.35,TOP-2.4,14.5,12,7.15))
check('RF',case,box(3.5,0,FLOOR+.01,14,9,SEAM-FLOOR-.02))
check('BOOTSEL tool',lid,cyl(7,39,TOP+2.5,2,7))
check('LED',lid,cyl(4.795,46.195,TOP+.7,1.3,7))
if len(sys.argv)>1:
    pcb=Part.read(sys.argv[1])
    pcb.translate(V(0,0,TOP))
    for k,s in enumerate(pcb.Solids):
        check('PCB '+str(k),case,s)
doc=App.newDocument("PicoSwitch")
items=[]
for name,shape in [('Bund',base),('Laag',lid)]:
    item=doc.addObject("Part::Feature",name)
    item.Shape=shape
    items.append(item)
doc.recompute()
doc.saveAs(path('PicoSwitch.FCStd'))
Part.export(items,path('PicoSwitch.step'))
mesh(base,'Bund')
lid.rotate(V(10.5,0,HEIGHT/2),V(0,1,0),180)
mesh(lid,'Laag')

