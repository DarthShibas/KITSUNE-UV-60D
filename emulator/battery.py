#!/usr/bin/env python3
# The battery reading with a programming cable plugged in and out, and switching off and on with the cable in. Build first, as for test.py
import subprocess,re,os
os.chdir(os.path.dirname(os.path.abspath(__file__)))
src=open('test.py').read().split('C=[')[0]; exec(src.replace('os.chdir(os.path.dirname(os.path.abspath(__file__)))',''))
A=next(l.split()[0] for l in subprocess.run(['llvm-nm','../source/f4hwn'],capture_output=True,text=True).stdout.splitlines() if l.endswith(' gBatteryVoltageAverage'))
raw=lambda v:'adc %d'%round(v*2200/7.6)
ramp=lambda a,b,n:[(round(a+(b-a)*(1-2.718**(-i/2)),3),1) for i in range(1,n)]
bad=0
def go(s):
    s=[x.replace('run 12000','run 9000') for x in s]; open('b.img','wb').write(image([(14652000,14652000,0,8)]))
    return subprocess.run(['./emu','../kitsune.bin','b.img'],input='\n'.join(s)+'\n',capture_output=True,text=True).stdout
def t(name,steps,want):
    global bad; s=[]
    for x in steps: s+=(['charge %d'%x[2]] if len(x)>2 else [])+[raw(x[0]),'run %d'%(x[1]*1000)]+(['peek %s 2'%A] if x[1]>5 else [])
    o=go(s); got=[int(b+a,16)/100 for a,b in re.findall(r': (\w\w) (\w\w)$',o,re.M)]
    ok=len(got)==len(want) and all(abs(a-b)<=.04 for a,b in zip(got,want)) and 'FAULT' not in o and 'REBOOT' not in o; bad+=not ok; print('ok ' if ok else 'BAD',name,got)
t('cable in, out, in, out',[(8.12,12),(8.61,12),(8.12,12),(8.61,12),(8.12,12)],[8.12]*5)
t('the cable looks like a charger',[(8.12,12,100),(8.61,12,900),(8.61,60),(8.12,12,100),(8.61,12,900)],[8.12]*5)
t('the rise takes some seconds',[(8.12,20)]+ramp(8.12,8.61,14)+[(8.61,30)]+ramp(8.61,8.12,14)+[(8.12,12)]+ramp(8.12,8.61,14)+[(8.61,20)],[8.12]*4)
t('slow and like a charger',[(7.7,20,100),(7.8,1,900)]+ramp(7.7,8.19,14)+[(8.19,30),(7.7,12,100)],[7.7]*3)
t('charging over USB-C, then full and out',[(7.4,12,100),(7.7,12,900)]+[(7.7+i*.01,3) for i in range(60)]+[(8.3,12),(8.25,12,100)],[7.4,7.4,8.0,8.25])
t('9 V, and the charging comes and goes',[(8.12,12,100),(9.0,12,900),(9.0,12,400),(9.0,12,900),(9.0,12,400)],[8.12]*5)
t('cable in for a minute, battery goes down',[(7.60,12),(8.09,12),(7.99,30),(7.50,12)],[7.6,7.6,7.5,7.5])
t('a low battery with the cable',[(6.9,12),(7.39,12),(6.9,12)],[6.9]*3)
t('switched on with the cable in, then out',[(9.0,12),(8.12,12)],[8.12,8.12])
t('as on the real radio',[(8.12,12),(8.61,2),(9.0,60),(8.12,12),(9.0,12),(8.12,12)],[8.12]*5)
t('9 V and like a charger',[(8.12,12,100),(8.61,2,900),(9.0,60),(8.12,12,100),(9.0,12,900)],[8.12]*4)
t('a full battery',[(8.40,12)],[8.4])
t('used normally',[(8.2,12),(8.05,12),(8.2,12),(7.9,12),(7.6,12)],[8.2,8.05,8.2,7.9,7.6])
def r(name,s,reboots):
    global bad; o=go(s+['stat']); n=o.count('REBOOT'); lit=[int(x) for x in re.findall(r'light=(\d+)',o)]
    ok=n==reboots and 'FAULT' not in o; bad+=not ok; print('ok ' if ok else 'BAD',name,'restarts',n,'light',lit)
r('off with the cable in: dark',[raw(8.12),'run 8000',raw(1.5),'run 5000'],0)
r('and on again: starts anew',[raw(8.12),'run 8000',raw(1.5),'run 5000',raw(8.12),'run 6000'],1)
r('cable in first, then on',[raw(1.5),'run 5000',raw(8.12),'run 6000'],1)
r('an empty battery is not "off"',[raw(6.0),'run 8000'],0)
r('the switch, at voltages nobody knows: off, and on',[raw(8.12),'run 9000',raw(6.0),'run 9000',raw(8.12),'run 6000'],2)
r('a short dip',[raw(8.12),'run 8000',raw(1.5),'run 3',raw(8.12),'run 5000'],0)
print('ALL OK' if not bad else 'PROBLEMS'); os.remove('b.img')
