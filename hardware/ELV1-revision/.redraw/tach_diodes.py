"""Fan TACH series blocking diodes (D34 FAN1/J2, D35 FAN2/J3, 1N4148W).

Fans are switched on their negative lead, so with the fan off J2.1/J3.1 can rise towards +12 V and
reach PB4/PB5 through R79/R74. A series diode (cathode at the fan, anode at the R76/R79 or R75/R74
node) blocks that; when the fan's open-collector TACH pulls low the diode conducts (~0.6 V = low).

Starts from .redraw/ELV1 revision.pre_tach.kicad_sch (snapshot of the sheet the user saved on 10.12).
Run: ~/.claude/skills/kicad-schematic-drawing/scripts/run .redraw/tach_diodes.py
"""
import os, shutil
from kdraw import *

HERE = os.path.dirname(os.path.abspath(__file__))
SHEET = os.path.join(os.path.dirname(HERE), 'ELV1 revision.kicad_sch')
SNAP = os.path.join(HERE, 'ELV1 revision.pre_tach.kicad_sch')
shutil.copyfile(SNAP, SHEET)
U = 1.27

d = Schematic(SHEET, strip=False)


def mm(x, y):
    return (round(x * U, 4), round(y * U, 4))


FP = 'Diode_SMD:D_SOD-123'

# FAN1 (J2): vertical R76 -> J2.1 wire at x=367 is split; the diode sits between the node (y=336) and y=342
d.del_wire(mm(367, 333), mm(367, 342))
d.w('R76.1', (367, 336))
s = d.new('Diode:1N4148W', 'D34', '1N4148W', pin='2', at=(367, 336), rot=90, fields='left')
s.prop('Footprint')[2] = FP
d.w('D34.1', (367, 342))

# FAN2 (J3): same at x=327
d.del_wire(mm(327, 333), mm(327, 342))
d.w('R75.1', (327, 336))
s = d.new('Diode:1N4148W', 'D35', '1N4148W', pin='2', at=(327, 336), rot=90, fields='right')
s.prop('Footprint')[2] = FP
d.w('D35.1', (327, 342))

d.save()
print('saved', SHEET)
