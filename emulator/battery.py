#!/usr/bin/env python3
# The battery reading with a programming cable plugged in and out. Build first, as for test.py
import subprocess,re,os
os.chdir(os.path.dirname(os.path.abspath(__file__)))
src=open('test.py').read().split('C=[')[0]; exec(src.replace('os.chdir(os.path.dirname(os.path.abspath(__file__)))',''))
A=next(l.split()[0] for l in subprocess.run(['llvm-nm','../source/kitsune'],capture_output=True,text=True).stdout.splitlines() if l.endswith(' gBatteryVoltageAverage'))
raw=lambda v:'adc %d'%round(v*2200/7.6)
ramp=lambda a,b,n:[(round(a+(b-a)*(1-2.718**(-i/2)),3),1) for i in range(1,n)]
bad=0; TOL=.05
def go(s):
    s=[x.replace('run 12000','run 9000') for x in s]; open('b.img','wb').write(image([(14652000,14652000,0,8)]))
    return subprocess.run(['./emu','../kitsune.bin','b.img'],input='\n'.join(s)+'\n',capture_output=True,text=True).stdout
def t(name,steps,want):
    global bad; s=[]
    for x in steps: s+=(['charge %d'%x[2]] if len(x)>2 else [])+[raw(x[0]),'run %d'%(x[1]*1000)]+(['peek %s 2'%A] if x[1]>5 else [])
    o=go(s); got=[int(b+a,16)/100 for a,b in re.findall(r': (\w\w) (\w\w)$',o,re.M)]
    ok=len(got)==len(want) and all(abs(a-b)<=TOL for a,b in zip(got,want)) and 'FAULT' not in o and 'REBOOT' not in o; bad+=not ok; print('ok ' if ok else 'BAD',name,got)
C,N='charge 848','charge 0'
t('the numbers of the real radio',[(8.11,12,0),(8.98,30,848),(8.11,12,0),(8.98,12,848)],[8.11]*4)
t('the sensor just over 500',[(8.12,12,0),(9.0,30,520),(8.12,12,0)],[8.12]*3)
t('it rises over some seconds',[(8.12,12,0),(8.3,1,848)]+ramp(8.3,9.0,8)+[(9.0,30)]+[(8.8,1,0)]+ramp(8.8,8.12,8)+[(8.12,30)],[8.12]*3)
t('a battery half empty',[(7.4,12,0),(8.28,30,848),(8.23,30),(7.35,20,0)],[7.4,7.4,7.35,7.35])
t('charging over USB-C, then out',[(7.4,12,0),(7.7,20,848)]+[(7.7+i*.01,3) for i in range(60)]+[(8.3,12),(8.25,40,0)],[7.4,7.4,8.0,8.25])
t('switched on with the cable in, then out',[(9.0,12,848),(8.12,12,0)],[8.12,8.12])
t('a full battery',[(8.40,12,0)],[8.4])
t('used normally',[(8.2,12,0),(8.05,20),(8.2,20),(7.9,35)],[8.2,8.05,8.2,7.9])
def j(name,pre,want,tol):	# a minute and a half with jitter: it must not creep
    global bad; o=go(pre+['run 9000']+['run 10000','peek %s 2'%A]*8); got=[int(b+a,16)/100 for a,b in re.findall(r': (\w\w) (\w\w)$',o,re.M)]
    ok=len(got)==8 and all(abs(x-want)<=tol for x in got) and 'FAULT' not in o; bad+=not ok; print('ok ' if ok else 'BAD',name,got)
j('jitter, cable in',[N,'noise 25',raw(8.11),'run 9000',C,raw(8.98)],8.11,.05)
j('jitter, on with the cable in',[C,'noise 25',raw(8.98)],8.1,.12)
j('jitter, sensor below 500',['charge 300','noise 25',raw(8.98)],8.1,.12)
j('jitter, sensor around 500',['charge 500','noise 25',raw(8.98)],8.1,.12)
j('jitter, no sensor',[N,'noise 25',raw(8.98)],8.1,.12)
j('jitter, half empty, cable in',[N,'noise 25',raw(7.4),'run 9000',C,raw(8.28)],7.4,.08)
j('the voltage still rises at the start',[C,'noise 10',raw(7.0),'run 2500',raw(7.9),'run 1000',raw(8.98)],8.1,.08)
def r(name,s,reboots):
    global bad; o=go(s+['stat','peek %s 2'%A]); n=o.count('REBOOT'); lit=[int(x) for x in re.findall(r'light=(\d+)',o)]
    ok=n==reboots and 'FAULT' not in o; bad+=not ok; print('ok ' if ok else 'BAD',name,'restarts',n,'light',lit)
r('off with the cable in: dark',[raw(8.12),'run 8000',raw(1.5),'run 5000'],0)
r('and on again: starts anew',[raw(8.12),'run 8000',raw(1.5),'run 5000',raw(8.12),'run 6000'],1)
r('an empty battery is not "off"',[raw(6.0),'run 8000'],0)
r('the cable in and out, with jitter',[N,'noise 25',raw(8.11),'run 8000',C,raw(8.98),'run 5000',N,raw(8.11),'run 5000'],0)
r('a short dip',[raw(8.12),'run 8000',raw(1.5),'run 3',raw(8.12),'run 5000'],0)
print('ALL OK' if not bad else 'PROBLEMS'); os.remove('b.img')
