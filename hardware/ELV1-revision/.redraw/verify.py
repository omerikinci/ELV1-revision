import os, sys
from kdraw import full_netsig, Schematic
import lint as L, sch
_pp=sch.Page.paper
def _paper(self):
    import sexp
    p=sexp.get(self.tree,'paper')
    return {'A1':(841.0,594.0)}.get(str(p[1])) or _pp(self)
sch.Page.paper=_paper
H=os.path.dirname(os.path.abspath(__file__))
orig=os.path.join(H,'ELV1 revision.orig.kicad_sch'); new=os.path.join(os.path.dirname(H),'ELV1 revision.kicad_sch')
eo,co=full_netsig(orig); en,cn=full_netsig(new)
po={}; pn={}
for name,m in eo:
    for p in m: po[p]=name
for name,m in en:
    for p in m: pn[p]=name
mo={n:set(m) for n,m in eo}; mn={n:set(m) for n,m in en}
print('components: orig %d new %d'%(len(co),len(cn)))
print('changed comps:',sorted(set(co.items())^set(cn.items())))
# nets whose pin set changed
for n in sorted(set(mo)|set(mn)):
    a=mo.get(n,set()); b=mn.get(n,set())
    if a!=b:
        print('NET %-22s -%s +%s'%(n,sorted(a-b),sorted(b-a)))
# lint/erc new issues
lo=L.lint(orig,verbose=False); ln=L.lint(new,verbose=False)
lo_s=[m for k,m in lo]
for k,m in ln:
    if m in lo_s: lo_s.remove(m)
    else: print('LINT',k,'|',m)
d=Schematic(new,strip=False,work=os.path.join(H,'tmpw'))
KEYS=('U30','C101','C102','C58','R58','R59','U15','U12','J4','USB','#PWR0','#FLG')
for m in d._erc_items(new):
    if any(k in m for k in KEYS): print('ERC',m)
