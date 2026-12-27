#!/usr/bin/env python3
# The screen PC LINK while a computer reads and writes, and what the keys do then. Build first, as for test.py. SHOTS=folder keeps pictures
import subprocess,re,os,struct,hashlib
os.chdir(os.path.dirname(os.path.abspath(__file__)))
src=open('test.py').read().split('C=[')[0]; exec(src.replace('os.chdir(os.path.dirname(os.path.abspath(__file__)))',''))
XO=bytes.fromhex('166c14e62e910d402135d5401303e980'); D=os.environ.get('SHOTS','/tmp'); bad=0
def crc(b):
    c=0
    for x in b:
        c^=x<<8
        for _ in range(8): c=(c<<1^0x1021 if c&0x8000 else c<<1)&0xffff
    return c
def pk(i,body):
    b=struct.pack('<HH',i,len(body))+body; p=b+struct.pack('<H',crc(b)); return 'send '+(b'\xab\xcd'+struct.pack('<H',len(b))+bytes(v^XO[k%16] for k,v in enumerate(p))+b'\xdc\xba').hex()
ST=bytes([0x6a,0x39,0x57,0x64]); hello=pk(0x514,ST); read=lambda a:pk(0x51b,struct.pack('<HBB',a,128,0)+ST)
wr=lambda a,d:pk(0x51d,struct.pack('<HBB',a,len(d),1)+ST+d); bye=pk(0x5dd,b'')
def go(name,s):
    open('l.img','wb').write(image([(14652000,14652000,0,8)])); o=subprocess.run(['./emu','../kitsune.bin','l.img'],input='\n'.join(s+['stat'])+'\n',capture_output=True,text=True).stdout
    if 'FAULT' in o: ok(name+': no fault',False)
    return o
def ok(t,c):
    global bad; bad+=not c; print('ok ' if c else 'BAD',t)
def sh(n): return 'shot %s/link_%s.ppm'%(D,n)
px=lambda n:hashlib.md5(open('%s/link_%s.ppm'%(D,n),'rb').read()).hexdigest()
o=go('all',['run 6000',sh('main'),hello,'run 300',sh('hello')]+[x for a in range(0,1024,128) for x in (read(a),'run 80')]+[sh('read'),'run 1500',sh('read2'),
    'key 5','key menu','run 500',sh('keys'),read(0),'run 100','sig 14652000 200','run 1200',sh('signal'),'sig',wr(0x0f50,b'NEW NAME'),'run 200',sh('write'),'eepeek f50 8','run 9000',sh('after'),'run 500'])
ok('hello, reading and writing have their own screen',len({px(n) for n in('main','hello','read','write')})==4)
ok('nothing else draws meanwhile',px('read')==px('read2')); ok('keys do nothing',px('keys')==px('read')); ok('a signal doesn\'t draw over it',px('signal')==px('read'))
ok('the writing arrives','4e 45 57 20 4e 41 4d 45' in o)
ok('back by itself',px('after') not in (px('write'),px('read')))
o=go('ptt',['run 6000','down ptt','run 1000',hello,'run 600',sh('ptt'),'run 300','release ptt','run 8000',sh('ptt2')]); ok('transmitting ends','AIR on' in o and 'tx=0' in o); ok('and the screen comes',px('ptt')==px('hello'))
o=go('bye',['run 6000',hello,'run 200',read(0),'run 100',bye,'run 6000',sh('bye')]); ok('at the end the radio starts anew',o.count('REBOOT')==1 and px('bye')!=px('read'))
o=go('menu',['run 6000','key menu','run 300',sh('m1'),read(0),hello,'run 200',read(0),'run 200','run 8000',sh('m2')]); ok('back in the menu, or on the main screen',px('m2')!=px('read'))
print('ALL OK' if not bad else 'PROBLEMS'); os.remove('l.img')
