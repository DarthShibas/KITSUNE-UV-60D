#!/usr/bin/env python3
# Runs kitsune.bin in the emulator and checks when it transmits. Build first: ../build.sh, gcc -O2 -w -o emu emuk5.c -lm
import subprocess,re,os,struct
os.chdir(os.path.dirname(os.path.abspath(__file__)))
def image(chans,plan=0):
    e=bytearray(b'\xff'*8192)
    for i,(f,tx,mod,flags) in enumerate(chans):
        d=0 if tx==f else 1 if tx>f else 2; o=f if tx==0 else abs(tx-f); d=2 if tx==0 else d
        e[16*i:16*i+16]=struct.pack('<II',f,o)+bytes([0,0,0,mod<<4|d,flags,0,1,0]); e[0xd60+i]=5
        e[0xf50+16*i:0xf60+16*i]=(b'CH %d'%(i+1)).ljust(16,b'\0')
    e[0xe70:0xe78]=bytes([0,3,1,0,0,0,0,4]); e[0xe78:0xe80]=bytes([10,3,0,0,1,6,0,1]); e[0xe80:0xe88]=bytes([0,0,205,0,0,205,0,0]); e[0xf40]=plan
    for b in range(7): e[0x1ed0+16*b:0x1ed9+16*b]=bytes([50,50,50,100,100,100,140,140,140])
    e[0x1f40:0x1f4c]=struct.pack('<6H',1900,2000,2100,2200,2300,2300)
    return e
C=[(14652000,14652000,0,8),(44600000,44600000,0,8),(22350000,22350000,0,8),(46265000,46765000,0,8),(46060000,46560000,0,8),(46060000,46560000,0,0x88),(15534000,0,0,8),(12200000,12200000,0,0x88),(16255000,16255000,0,0x88),(14652000,14652000,1,8)]
bad=0
def t(name,keys,want,plan=0):
    global bad
    open('t.img','wb').write(image(C,plan))
    s=['run 4000']+[x for k in keys for x in ['key '+k]+['run 400']*(k=='3')]+['run 1500','down ptt','run 1200','release ptt','run 700','stat']
    o=subprocess.run(['./emu','../kitsune.bin','t.img'],input='\n'.join(s)+'\n',capture_output=True,text=True).stdout
    a=[int(x) for x in re.findall(r'AIR on f=(\d+)',o)]; ok=a==want and 'FAULT' not in o and 'CALIB' not in o and 'tx=0' in o; bad+=not ok; print('ok ' if ok else 'BAD',name,a)
ch=lambda n:list('%03d'%n); vfo=lambda f:ch(1)+['f','3']+list(f)
t('2 m',ch(1),[14652000]); t('70 cm',ch(2),[44600000]); t('1.25 m',ch(3),[22350000]); t('GMRS repeater',ch(4),[46765000]); t('another service',ch(5),[]); t('the same with TX lock off',ch(6),[46560000])
t('receive only',ch(7),[]); t('air band, TX lock off',ch(8),[]); t('weather, TX lock off',ch(9),[]); t('AM',ch(10),[]); t('TX plan: off',ch(1),[],6)
t('VFO 2 m, automatic shift',vfo('147000'),[14760000]); t('VFO 2 m simplex',vfo('146520'),[14652000]); t('VFO 70 cm, automatic shift',vfo('449000'),[44400000]); t('VFO 151.820',vfo('151820'),[]); t('VFO GMRS',vfo('462550'),[46255000]); t('VFO beside a GMRS channel',vfo('462570'),[]); t('weather stations',ch(1)+['f','5'],[])
print('ALL OK' if not bad else 'PROBLEMS'); os.remove('t.img')
