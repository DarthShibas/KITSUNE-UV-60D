# What the menu changes, and what is kept. menu.py, after build.sh and gcc -O2 -w -o emu emuk5.c -lm
from keys import *
bad=0
# a radio that has the shared buttons and settings already, so that the first start changes nothing
_run=run; STD=dict(x1be0=bytes([7,4,10,11,22,24,2,5,25,26,4,30,10,29,0,76]),x0e90=bytes([43,2,14,24,3,1,0,0]),x0f18=b'\5')
def run(c,img=None): return _run(c,img or image(**STD))
def t(name,got,want):
    global bad; ok=got==want; bad+=not ok; print('ok ' if ok else 'BAD',name,got if ok else (got,'want',want))
def item(n,steps=0,k='up',pre=[]): return pre+['menu','run 200']+list('%02d'%n)+['run 200','menu','run 200']+[k]*steps+['menu','run 700','exit','run 700']
more=lambda n,s=0,k='up': ['menu','run 200','3','5','run 200','menu','run 200']+list('%02d'%n)+['run 200','menu','run 200']+[k]*s+['menu','run 700','exit','run 700']
def e(r,i=0): return ee(r)[i]
r=run(item(3,1)+['eepeek 000c 1']); t('power of a channel is kept',e(r)[0]&0x6c in(0,4,8,0x0c),True)
r=run(item(3,2,'dn')+['eepeek 000c 1']); t('power: High, two down: Low',e(r)[0]&0x6c,0)
r=run(item(4,1)+['eepeek 000c 1']); t('narrow',e(r)[0]&2,2)
r=run(item(6,13)+['eepeek 0008 3']); t('RX tone 100.0',list(e(r)),[12,0,1])
r=run(item(7,1,'dn')+['eepeek 0008 3']); t('TX tone: the last one, D754I',list(e(r)),[0,103,0x30])
r=run(item(6,0,pre=[])[:-4]+['0','5','1','run 200','menu','run 700','exit','run 700','eepeek 0008 3']) if 0 else run(['menu','run 200','0','6','run 200','menu','run 200','0','5','1','run 200','menu','run 700','eepeek 0008 3']); t('RX tone by number 51: D023N',list(e(r)),[0,0,2])
r=run(item(8,1)+['eepeek 000b 1']); t('shift +',e(r)[0],1)
vfo=['f','run 400','1','4','6','9','4','0','run 1200']
r=run(vfo+['menu','run 200','1','1','run 200','menu','run 200','menu','run 200','menu','run 900','eepeek 00c0 16','eepeek 0e80 1']); a=struct.unpack('<II',e(r)[:8]); t('VFO 146.940 into the first free channel, with its shift',(a,e(r)[11]&15,e(r,1)[0]),((14694000,60000),2,12))
for a,b in ((146520,14652000),(462562,46256250),(446006,44600625),(121500,12150000)): r=run(['f','run 400']+list(str(a))+['run 1500','eepeek 0c80 224']); t('typed %d'%a,any(struct.unpack('<I',e(r)[i:i+4])[0]==b for i in range(0,224,32)),True)
r=run(item(10,1)+vfo+['down ptt','run 900','release ptt','run 500','eepeek 1bee 1']); t('auto shift off',(re.findall(r'AIR on f=(\d+)',r),e(r)[0]&63),(['14694000'],1))
r=run(item(14,5)+['eepeek 0d60 1']); t('zones of the channel: 1 and 3',e(r)[0]&0xf8,0x88)
r=run(item(15,1)+['eepeek 0f18 8']); t('zone 1',e(r)[0],1)
r=run(item(16,1)+['eepeek 0e95 1']); t('scan resumes after 5 s',e(r)[0],81)
r=run(item(17,2)+['eepeek 0e7a 3']); t('cross band',list(e(r)),[1,0,0])
r=run(item(17,1)+['eepeek 0e7a 3']); t('dual watch',list(e(r)),[0,0,1])
r=run(item(21,1)+['eepeek 0e72 1']); t('time limit: 5 min, up: 30 s',e(r)[0],5)
r=run(item(22,3)+['eepeek 0e75 2']); t('VOX 3',list(e(r)),[1,2])
r=run(item(25,1,'dn')+['eepeek 0e78 1']); t('brightness 4 of 5',e(r)[0],8)
r=run(item(26,1)+['eepeek 0e7d 1']); t('light: 5 min, up: always off',e(r)[0],0)
r=run(item(28,1)+['sig 14600000 200','run 1500','bk 1','sig','run 500','sig 14600000 200','run 1500']); t('receive lamp off',e(run(item(28,1)+['eepeek 1bee 1']))[0]&63,16)
def lamp(c,ms='2500'):
    w=[int(x,16)&1 for x in re.findall(r'BKW 33=(\w+)',run(c+['3 900' and H('1'),'run 1000','bk 1','run '+ms]).split('eepeek')[-1])]; return sum(a!=b for a,b in zip(w,w[1:]))
t('the lamp flashes while scanning',lamp([])>=20,True); t('and not when it is switched off',lamp(item(29,1)),0)
r=run(item(31,3)+['menu','run 25000','key 9','run 1500','eepeek 1bee 1','shot '+W+'/n1']); t('menu stays open',e(r)[0]&63,6)
r=run(item(32,1)+['eepeek 0e7b 1']); t('battery saver on',e(r)[0],4)
r=run(more(36,1)+['eepeek 000c 1']); t('TX lock off',e(r)[0]&0x80,0x80)
K=dict(STD,x1ff8=b'KITSUNE1',x1ff0=bytes([255]*4+[1,10,0,0]))
def beeps(mode,bits,c=[]):	# the tone at the start: a switch of its own since v2.12. Without one, as the start picture was before
    r=_run(c+['eepeek 1bee 1','eepeek 0e97 1','save k.bin'],image(**dict(K,x1be0=K['x1be0'][:14]+bytes([bits,76]),x0e97=bytes([mode])))); f=open(W+'/k.bin','rb').read()
    o=subprocess.run([E,B,W+'/k.bin'],input='bk 1\nrun 3500\n',capture_output=True,text=True).stdout; return ('BKW 71=' in o,f[0xe97])
t('start tone as before: everything, sound only, text, battery, nothing',[beeps(m,0)[0] for m in range(5)],[True,True,False,False,False])
t('switched off, the picture stays',beeps(0,0,more(48,1)),(False,0)); t('switched on with the picture Battery',beeps(3,0,more(48,1)),(True,3)); t('the picture changed, the tone stays',beeps(0,0,more(47,1)),(True,2))
r=run(more(61,1)+['eepeek 1be0 1']); t('another function for holding 0',e(r)[0]!=7,True)
r=run(['menu','run 200','1','3','run 200','menu','run 200','menu','run 200','menu','run 900','eepeek 0d60 1']); t('channel 1 deleted',e(r)[0]&7,7)
r=run(['3 900' and H('8'),'run 400']+item(3,1)+['eepeek 000c 1']); t('reverse is not kept',e(r)[0]&1,0)
r=run(['copy 14600000','sig 14600000 200','tone 1000','menu','run 200','0','6','run 200','menu','run 300','*','run 3000','shot '+W+'/tone']); 
r=run(vfo+['shot '+W+'/vfo']); r=run(['key *','run 600','shot '+W+'/scan'],image(x0e7a=bytes([0,0,1])))
print('BAD: %d'%bad if bad else 'ALL OK')
