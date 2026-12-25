"""USB-B UART isolation (ADuM1201 digital isolator) added to the ELV1 revision sheet.

Run with the kicad-schematic-drawing skill runner:
    ~/.claude/skills/kicad-schematic-drawing/scripts/run .redraw/usb_isolation.py
Always starts from .redraw/ELV1 revision.orig.kicad_sch (snapshot of the sheet before this change).
Coordinates are grid units (1 u = 1.27 mm), absolute page positions.
"""
import os, sys, re
from kdraw import *
import sexp, sch, lint as L
from sexp import Sym

HERE = os.path.dirname(os.path.abspath(__file__))
SHEET = os.path.join(os.path.dirname(HERE), 'ELV1 revision.kicad_sch')
U = 1.27

d = Schematic(SHEET, strip=False)
OLD_POWER = {id(s.node) for s in d.symbols if s.is_power}


def mm(x, y):
    return (round(x * U, 4), round(y * U, 4))


def del_wire(a, b):
    d.del_wire(mm(*a), mm(*b))


def del_junction(x, y):
    p = mm(x, y)
    for j in d.nodes('junction'):
        a = sexp.get(j, 'at')
        if abs(float(a[1]) - p[0]) < 0.01 and abs(float(a[2]) - p[1]) < 0.01:
            d.tree.remove(j)
            return
    raise AssertionError('no junction at %s' % ((x, y),))


def del_label(name, x, y):
    d.del_label(name, mm(x, y))


def set_value(ref, val):
    d.sym(ref).prop('Value')[2] = val


def global_label(name, x, y, angle):
    """Global label whose connection point is (x, y); angle 0 = flag points right, text to the right."""
    X, Y = mm(x, y)
    just = 'left' if angle == 0 else 'right'
    d._insert([Sym('global_label'), name, [Sym('shape'), Sym('passive')], [Sym('at'), X, Y, angle],
               [Sym('fields_autoplaced'), Sym('yes')],
               [Sym('effects'), [Sym('font'), [Sym('size'), 1.27, 1.27]], [Sym('justify'), Sym(just)]],
               [Sym('uuid'), sch.new_uuid()],
               [Sym('property'), 'Intersheetrefs', '${INTERSHEET_REFS}', [Sym('at'), X, Y, 0],
                [Sym('effects'), [Sym('font'), [Sym('size'), 1.27, 1.27]], [Sym('justify'), Sym(just)], [Sym('hide'), Sym('yes')]]]])
    d._ends.add((X, Y))


def power_template(src, value):
    node = sch._copy(d.tpl[src])
    for pr in sexp.find(node, 'property'):
        if pr[1] == 'Value':
            pr[2] = value
    d.tpl['power:' + value] = node


power_template('power:GND', 'USB_GND')
power_template('power:+3.3V', 'USB_VBUS')

# ------------------------------------------------------------------ remove the old 3,3 V CH340G wiring
for a, b in [((156, 233), (157, 233)), ((161, 233), (162, 233)),      # R58 to CH340G TXD, RX label
             ((156, 235), (157, 235)), ((161, 235), (162, 235)),      # R59 to CH340G RXD, TX label
             ((148, 229), (148, 227)), ((148, 227), (146, 227)),      # V3 tied to VCC (3,3 V mode)
             ((146, 220), (151, 220)), ((151, 220), (151, 221)),      # C58 on the 3,3 V rail
             ((151, 225), (151, 226))]:
    del_wire(a, b)
del_junction(146, 227)
del_label('RX', 162, 233)
del_label('TX', 162, 235)
d.sym('#PWR094').delete()                                             # C58 GND, redrawn below

# CH340G side becomes the PC (USB) domain
for ref in ('#PWR062', '#PWR069', '#PWR070', '#PWR073', '#PWR075'):
    set_value(ref, 'USB_GND')
set_value('#PWR074', 'USB_VBUS')
for ref in ('#PWR073', '#PWR074'):
    d.sym(ref).set_orient(0, None)

# J4 is left exactly as on the original sheet (pins 8, 9 = GND). The user adds a separate USB-B connector.

# ------------------------------------------------------------------ CH340G V3: own 100 nF (5 V mode)
d.place('C58', pin='1', at=(155, 223), rot=0, mirror=None, fields='top', fdy=-3.2)
d.w('U15.4', (148, 223), 'C58.1')
d.pflag((148, 223))
d.gnd('C58.2', name='USB_GND')

# ------------------------------------------------------------------ new parts
FP_C = 'Capacitor_SMD:C_0805_2012Metric'


def new(lib, ref, val, fp, **kw):
    s = d.new(lib, ref, val, **kw)
    s.prop('Footprint')[2] = fp
    return s


# U30 ADuM1201: side 1 (left, pins 1-4) = PC/USB domain, side 2 (right, pins 5-8) = board domain
#   pin 3 VIB <- CH340G TXD  ==>  pin 6 VOB -> R58 -> RX (PB7)
#   pin 7 VIA <- R59 <- TX (PB6)  ==>  pin 2 VOA -> CH340G RXD
new('Isolator:ADuM1201BR', 'U30', 'ADuM1201', 'Package_SO:SOIC-8_3.9x4.9mm_P1.27mm',
    x=186, y=170, rot=0, mirror=None, fields='top')
new('Device:C_Small', 'C101', '100nF X7R', FP_C, pin='1', at=(166, 156), rot=0, fields='left')
new('Device:C_Small', 'C102', '100nF X7R', FP_C, pin='1', at=(206, 156), rot=0, fields='right')
d.place('R59', pin='2', at=(204, 168), rot=270, mirror=None, fields='top')
d.place('R58', pin='1', at=(204, 172), rot=90, mirror=None, fields='bottom')

# ------------------------------------------------------------------ side 1 (USB)
d.w('U15.2', (160, 233), (160, 172), 'U30.3')                    # CH340G TXD -> VIB
d.w('U15.3', (162, 235), (162, 168), 'U30.2')                    # VOA -> CH340G RXD
d.w('U30.1', (172, 166), (172, 156))
d.pwr('USB_VBUS', (172, 156), (172, 148))
d.w((172, 156), 'C101.1')
d.pflag((169, 156))
d.gnd('C101.2', name='USB_GND')
d.gnd('U30.4', (172, 174), (172, 180), name='USB_GND')
d.pflag((172, 177)).set_orient(90, None)                         # USB_GND flag, lying left of the drop

# ------------------------------------------------------------------ side 2 (board)
d.w('U30.8', (200, 166), (200, 156))
d.pwr('+3.3V', (200, 156), (200, 148))
d.w((200, 156), 'C102.1')
d.gnd('C102.2', name='GND')
d.gnd('U30.5', (200, 174), (200, 178), name='GND')
d.w('U30.7', 'R59.2')
d.w('R59.1', (214, 168))
d.lab_end('TX', (214, 168))
d.w('U30.6', 'R58.1')
d.w('R58.2', (214, 172))
d.lab_end('RX', (214, 172))

NOTE = [
    'USB-B UART izolasyonu: U30 ADuM1201 (dijital izolator).',
    'Sol taraf PC: CH340G, SRV05-4, kristal; USB_VBUS / USB_GND (PC beslemesi).',
    'USB_GND kart GND\'sine hicbir yerde baglanmaz (U30 pin 4 ile pin 5 ayri).',
    'USB_VBUS / USB_GND icin ayri konnektor eklenecek (J4 degismedi).',
]
for i, line in enumerate(NOTE):
    d.text(line, 120, 124 + 2.5 * i)

# ------------------------------------------------------------------ junctions only where this script added T points
# (no sheet-wide tidy: the rest of the A1 sheet stays byte-identical)
def finalize():
    segs = d.segs()
    pins = set()
    for s in d.symbols:
        pins.update(s.pins().values())
    ends = {}
    for a, b in segs:
        for p in (a, b):
            ends[p] = ends.get(p, 0) + 1
    mine = d._ends
    # split any wire whose interior holds an end point this script created
    for p in list(mine):
        p = sch.P(*p)
        for a, b, w in list(d.wires()):
            if sch._on_interior(p, a, b):
                d.tree.remove(w)
                d.wire(a, p); d.wire(p, b)
    segs = d.segs()
    ends = {}
    for a, b in segs:
        for p in (a, b):
            ends[p] = ends.get(p, 0) + 1
    have = {sch.P(float(sexp.get(j, 'at')[1]), float(sexp.get(j, 'at')[2])) for j in d.nodes('junction')}
    for p in mine:
        p = sch.P(*p)
        deg = ends.get(p, 0) + (1 if p in pins else 0)
        if deg >= 3 and p not in have:
            d._insert([Sym('junction'), [Sym('at'), p[0], p[1]], [Sym('diameter'), 0], [Sym('color'), 0, 0, 0, 0],
                       [Sym('uuid'), sch.new_uuid()]])
    # unique references for the power symbols this script created
    used = [s.ref for s in d.symbols if s.is_power]
    n = max(int(m.group(1)) for r in used for m in [re.match(r'#(?:PWR|FLG)0*(\d+)$', r)] if m) + 1
    for s in d.symbols:
        if s.is_power and id(s.node) not in OLD_POWER:
            ref = '#PWR%04d' % n; n += 1
            s.prop('Reference')[2] = ref
            inst = sexp.get(s.node, 'instances')
            for pr in sexp.find(inst, 'project'):
                for pa in sexp.find(pr, 'path'):
                    sexp.get(pa, 'reference')[1] = ref


finalize()
d.save()
print('saved', SHEET)
