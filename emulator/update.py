#!/usr/bin/env python3
# Update mode from the menu (About, 34): its screens, EXIT, and that nothing transmits. The factory's loader isn't in the emulator
import subprocess,re,os,hashlib
os.chdir(os.path.dirname(os.path.abspath(__file__)))
src=open('test.py').read().split('C=[')[0]; exec(src.replace('os.chdir(os.path.dirname(os.path.abspath(__file__)))',''))
D=os.environ.get('SHOTS','/tmp'); bad=0
def ok(t,c):
    global bad; bad+=not c; print('ok ' if c else 'BAD',t)
def go(s):
    open('u.img','wb').write(image([(14652000,14652000,0,8)])); return subprocess.run(['./emu','../kitsune.bin','u.img'],input='\n'.join(s+['stat'])+'\n',capture_output=True,text=True).stdout
sh=lambda n:'shot %s/upd_%s.ppm'%(D,n); px=lambda n:hashlib.md5(open('%s/upd_%s.ppm'%(D,n),'rb').read()).hexdigest()
A=['adc 2350','run 6000','key menu','key 3','key 4','run 2500',sh('about'),'key menu','run 500',sh('wait')]
o=go(A+['key 5','key menu','run 300',sh('keys'),'key exit','run 1500',sh('back'),'key exit','run 500','key 5','run 500',sh('main')])
ok('a screen of its own',px('wait')!=px('about')); ok('other keys do nothing',px('keys')==px('wait')); ok('EXIT goes back to About',px('back')==px('about')); ok('no fault, no restart','FAULT' not in o and 'REBOOT' not in o and 'AIR' not in o)
o=go(A+['down ptt','run 150',sh('go'),'run 1500','release ptt','run 6000',sh('new')])
ok('PTT starts the radio anew',o.count('REBOOT')==1); ok('nothing transmitted','AIR' not in o and 'tx=0' in o); ok('no fault','FAULT' not in o); ok('without a loader the radio just starts',px('new') not in (px('go'),px('wait')))
o=go(A+['run 66000',sh('late')]); ok('left alone it goes back',px('late') not in (px('wait'),) and 'REBOOT' not in o)
print('ALL OK' if not bad else 'PROBLEMS'); os.remove('u.img')
