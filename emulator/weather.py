#!/usr/bin/env python3
# Weather channels: Up, Down and 1 to 7 choose, also with "Weather alert" on and a station on the air. Build first, as for test.py
from keys import *
import re
bad=0
S=dict(x1ff8=b'KITSUNE1',x1ff0=bytes([255]*4+[1,10,0,0]),x1be0=bytes([7,4,10,11,22,24,2,5,25,26,4,30,10,29,0,76]),x0e90=bytes([43,2,14,24,3,1,0,3]),x0f18=b'\5')
def t(name,cmds,want,alert,sig=True):
    global bad
    r=run((['sig 16255000 200'] if sig else [])+['key 5 900','run 1500']+[x for c in cmds for x in ('key '+c,'run 2500','eepeek 0e80 1')],image(**dict(S,x0e73=bytes([alert])))); got=[None if 200<=x[0]<=206 else x[0]-206 for x in ee(r)]
    bad+=got!=want; print('ok ' if got==want else 'BAD',name,got)
for a in(0,1):
    for g in(False,True): t('alert %d, station %d: up up dn dn dn, 4, 7, 1'%(a,g),['up','up','dn','dn','dn','4','7','1'],[2,3,2,1,7,4,7,1],a,g)
    t('alert %d: 8 is none, weather again goes back to the channel'%a,['3','8','5 900'],[3,3,-206],a)
    t('alert %d: EXIT goes back to the channel, and is A/B again after that'%a,['3','exit','5 900','exit'],[3,-206,3,-206],a)
    t('alert %d: from the VFO and back, EXIT and button'%a,['5 900','f','5 900','exit','5 900','5 900'],[-206,None,1,None,1,None],a)
print('ALL OK' if not bad else 'PROBLEMS')
