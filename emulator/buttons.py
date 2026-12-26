# What every button does. buttons.py, after build.sh and gcc -O2 -w -o emu emuk5.c -lm
from keys import *
bad=0
def t(name,got,want):
    global bad; ok=got==want; bad+=not ok; print('ok ' if ok else 'BAD',name,got if ok else (got,'want',want))
P='eepeek 0e80 8'; S=['run 600',P]
sc=lambda r,i=-1: ee(r)[i][0]
r=run(['eepeek 1be0 16','eepeek 0e90 8','eepeek 0f18 1','eepeek 0e70 8']); e=ee(r)
t('standard buttons',(list(e[0]),list(e[1][:5]),e[2][0]),([7,4,10,11,22,24,2,5,25,26,4,30,10,29,0,76],[43,2,14,24,3],5))
t('EXIT to side B',ee(run(['exit','run 300','up']+S))[0][3],1); t('EXIT twice',ee(run(['exit','run 500','exit','run 300','up']+S))[0][0],1)
t('# to VFO',sc(run(['f']+S)),205); t('# twice',sc(run(['f','run 500','f']+S)),0)
t('lower side key: weather',sc(run(['s2']+S)),207); t('and back',sc(run(['s2','run 500','s2']+S)),0)
t('upper side key: power',ee(run(['f','run 300','s1','run 800','eepeek 0d28 8']))[0][4]&0x6c!=8,True)
r=run([H('s1'),'run 3000','shot '+W+'/sp1','exit']+S); t('upper held: spectrum and back',sc(r),0)
r=run([H('s2'),'run 500','shot '+W+'/mon','exit']+S); t('lower held: monitor, EXIT ends it only',sc(r),0)
t('EXIT out of the menu',sc(run(['menu','run 300','exit']+S)),0)
t('EXIT twice out of a value',sc(run(['menu','run 300','menu','run 300','exit','run 300','exit']+S)),0)
t('digit then EXIT',sc(run(['1','exit']+S)),0)
t('hold 3',sc(run([H('3')]+S)),205); t('hold 3 twice',sc(run([H('3'),'run 500',H('3')]+S)),0)
t('hold 5 weather',sc(run([H('5')]+S)),207); t('and back',sc(run([H('5'),'run 500',H('5')]+S)),0)
t('hold 9 call',sc(run([H('9')]+S)),4)
r=run([H('2'),'run 500','up']+S); t('hold 2 side B',list(ee(r)[0][:4]),[0,0,205,1])
r=run([H('1'),'run 1500','*','run 500',P,'run 1000',P]); t('hold 1 scans',ee(r)[0][0]==ee(r)[1][0] and ee(r)[0][0]>0,True)
t('hold 6 power',ee(run([H('3'),'run 300',H('6'),'run 800','eepeek 0d28 8','eepeek 0ce8 8']))[0][4]&0x6c!=8,True)
t('hold 7 vox',ee(run([H('7'),'run 800','eepeek 0e75 1']))[0][0],1)
t('hold 8 reverse',ee(run([H('8'),'run 500','shot '+W+'/rv','eepeek 0c 1']))[0][0]&1,0)
t('up',sc(run(['up']+S)),1); t('down',sc(run(['dn']+S)),11)
Z={i:1 for i in (2,5,9)}
z=lambda c,**k: sc(run(c+S,image(zones=Z,**k)))
K=bytes([7,4,10,11,22,24,2,5,25,26,4,30,10,29,0,76])
st=dict(x1be0=K,x0e90=bytes([43,2,14,24,3,1,0,0]))
t('zone 1: up',z(['up'],x0f18=b'\1',**st),2); t('zone 1: up x2',z(['up','up'],x0f18=b'\1',**st),5); t('zone 1: down',z(['dn'],x0f18=b'\1',**st),9)
t('empty zone 2: up',z(['up'],x0f18=b'\2',**st),1); t('no zone: up',z(['up','up'],x0f18=b'\0',**st),3)
r=run([H('*'),'shot '+W+'/z1','up','run 200','shot '+W+'/z2','menu','run 500','eepeek 0f18 1','shot '+W+'/z3','up']+S,image(zones=Z)); t('zone list picks zone 1',(ee(r)[0][0],sc(r)),(1,2))
r=run([H('menu'),'shot '+W+'/c1','dn','dn','menu']+S); t('channel list',sc(r),2)
# scanning
r=run(['*','run 1500','*','run 500',P,'run 1000',P]); t('* starts, * ends the scan, it stays',ee(r)[0][0]==ee(r)[1][0] and ee(r)[0][0]>0,True)
r=run(['sig 14604000 200' if 0 else 'sig 14640000 200','*','run 3000','shot '+W+'/s1','exit','run 500',P]); t('scan stops on 146.400, EXIT stays',sc(r),4)
r=run(['sig 14640000 200','sig 14660000 200','*','run 3000','up','run 3000','exit','run 500',P]); t('Up goes on to 146.600',sc(r),6)
r=run(['sig 14640000 200','sig 14620000 200','*','run 1200','up','run 2500','dn','run 3000','exit','run 500',P]); t('Down goes back to 146.200',sc(r),2)
# locked
r=run([H('f'),'run 300','exit','run 300','f','run 300',H('3'),'run 300',H('menu'),'run 300','*','run 500','s2','run 1000',P,'eepeek 0e74 1','shot '+W+'/lk']); t('locked: nothing changes',(sc(r,0),ee(r)[1][0]),(0,1))
r=run([H('f'),'run 300',H('f'),'run 300','exit']+S); t('unlocked again',sc(r),0)
r=run([H('0'),'run 500','shot '+W+'/fm','exit','run 500']+S); t('FM and back',sc(r),0)
r=run([H('4'),'run 800','shot '+W+'/fc','exit','run 500']+S); t('copy and back',sc(r),0)
r=run([H('exit'),'run 300','1','2','run 300','shot '+W+'/dt']); r=run([H('0'),'run 500',H('0'),'run 500']+S); t('hold 0 opens FM and closes it',sc(r),0)
# 40 FM stations: the 21st place, kept over a restart
im=image(); im[0xe40:0xe68]=b''.join(struct.pack('<H',880+i) for i in range(20)); im[0xe88:0xe8c]=struct.pack('<HBB',1011,0,0)
r=run([H('0'),'run 800','menu','run 800','shot '+W+'/fm21','eepeek 1cd0 4'],im); t('station 21 is saved',struct.unpack('<H',ee(r)[0][:2])[0],1011)
im[0xe70:0xe78]=bytes([4,5,10,1,0,1,3,4]); im[0xe78:0xe80]=bytes([4,0,1,0,0,1,0,1]); r=run(['eepeek 0e70 8','eepeek 0e78 8'],im); t('shared settings, once',[list(x) for x in ee(r)],[[4,5,35,0,0,0,3,2],[0x1a,3,0,4,1,6,1,ee(r)[1][7]]])
# chosen by the user
k=bytearray(K); k[1]=21; k[12]=0
t('own button: hold 1 channel list',sc(run([H('1'),'dn','menu']+S,image(x1be0=bytes(k),x0e90=st['x0e90']))),1)
t('own button: EXIT does nothing',sc(run(['exit']+S,image(x1be0=bytes(k),x0e90=st['x0e90']))),0)
r=run(['eepeek 1be0 16'],image(x1be0=bytes([200]*14)+b'\0L')); print('all bad values: starts'); print('BAD: %d'%bad if bad else 'ALL OK')
