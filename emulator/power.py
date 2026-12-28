#!/usr/bin/env python3
# The three powers, what older codes become, and the half watt of GMRS 8 to 14. The calibration here is 50, 100, 140
from keys import *
import struct
bad=0
def t(name,f,flags,want,narrow=None,cmds=[]):
    global bad
    e=image(); e[0:16]=struct.pack('<II',f,0)+bytes([0,0,0,0,flags,0,4,0]); e[0xd60]=5 if f>40000000 else 2
    r=run(cmds+['bk 1','down ptt','run 1000','release ptt','run 500'],e); tx=r
    a=[int(x[:2],16) for x in re.findall(r'BKW 36=(\w{4})',tx) if x[:2]!='00'] ; n=re.findall(r'BKW 43=(\w+)',tx)
    ok=a[-1:]==[want] and (narrow is None or ('3648' in n)==narrow); bad+=not ok; print('ok ' if ok else 'BAD',name,a,n)
for n,f in(('2 m',14652000),('70 cm',44600000)):
    for m,c,w in((m,c,{55:60,83:94}.get(w,w) if f<28000000 else w) for m,c,w in(('low',0,55),('medium',4,83),('high',8,140),('was user',0x0c,55),('was low 1',0x60,55),('was low 4',0x20,55))): t(n+' '+m,f,c,w)
t('GMRS 8 on high',46756250,8,28,True); t('GMRS 14 on low',46771250,0,28,True); t('GMRS 16R on high',46757500,8,140,False); t('GMRS 1 on high',46256250,8,140,False)
t('GMRS 1 on low',46256250,0,91,False); t('GMRS 1 on medium',46256250,4,101,False); t('GMRS 20R on low',46767500,0,92,False); t('449 MHz on low',44900000,0,61); t('430 MHz on low',43000000,0,55)
t('hold 6: high to low',14652000,8,60,None,['key 6 900','run 800']); t('twice: medium',14652000,8,94,None,['key 6 900','run 800','key 6 900','run 800'])
print('ALL OK' if not bad else 'PROBLEMS')
