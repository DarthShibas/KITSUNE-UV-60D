# The spectrum: one scan of the whole band, peaks, level. spectrum.py [which], after build.sh and gcc -O2 -w -o emu emuk5.c -lm
from keys import *
bad=0
def tuned(r):  # after MARK: every frequency in 10 Hz that was measured or played, and whether it was played (for more than 20 ms)
    L=[];lo=hi=0;au=None
    for m in re.finditer(r'BKW (38|39|30|47)=(\w+) t=([\d.]+)',r.split('MARK')[-1]+'BKW 47=0000 t=99999999'):
        v=int(m[2],16)
        if m[1]=='38': lo=v
        elif m[1]=='39': hi=v
        elif m[1]=='47':
            if v>>8&15: au=au or (hi<<16|lo,float(m[3]))
            else:
                if au and float(m[3])-au[1]>20: L.append((au[0],True))
                au=None
        elif v&0x8000: L.append((hi<<16|lo,False))
    return L
def stops(r):
    L=[f for f,a in tuned(r) if a]; return [f for i,f in enumerate(L) if not i or L[i-1]!=f]
def scans(r,a,b,st):
    w=list(range(a,b+1,st)); L=[f for f,p in tuned(r)]; return sum(L[i:i+len(w)]==w for i in range(len(L)))
def t(name,cmds,f,im=None):
    global bad
    if len(sys.argv)>1 and not re.search(sys.argv[1],name): return
    r=run(cmds,im); r=r.replace('?? MARK','MARK'); ok=f(r); bad+=not ok; print('ok ' if ok else 'BAD',name,'' if ok else (stops(r),len(tuned(r))),flush=True)
sig=lambda *a:['sig %d %d'%x for x in a]
M=['bk 1','MARK now']; A=[15200000,15400000,15540000]; S3=sig(*((f,170) for f in A)); UP='key up 80 1200'; DN='key dn 80 1200'
def E1(*s,wait=6000): return ['settle 2']+list(s)+[H('s1'),'run 6000']+M+['key 2 80 100','run %d'%wait]   # 2 m, then EMERGENCY1
one=lambda r:scans(r,15080000,15600000,1250)
if __name__=='__main__':
    t('opened: once to the end, in spite of a signal',['settle 2']+sig((14600000,170))+M+['key s1 900 12000'],lambda r:scans(r,14400000,14800000,1250)==1 and stops(r)[1:]==[])  # the first is the main screen
    t('another band: the same',E1(*S3,wait=15000),lambda r:one(r)==1 and stops(r)==[] and tuned(r)[-1][0]==15600000)
    t('Up: from peak to peak, from the lower end on',E1(*S3)+[UP]*4,lambda r:one(r)==1 and stops(r)==A+A[:1])
    t('Down: from the upper end on',E1(*S3)+[DN]*4,lambda r:stops(r)==A[::-1]+A[-1:])
    t('Up during the scan: to the end first',E1(*S3,wait=800)+['key up 80 7000'],lambda r:one(r)==1 and stops(r)==A[:1])
    t('Up held: the band is scanned again',E1(*S3)+[UP,'key up 1000 7000',DN],lambda r:one(r)==2 and stops(r)==[A[0],A[2]])
    t('Down held: the same',E1(*S3)+[DN,DN,'key dn 1000 7000',UP],lambda r:one(r)==2 and stops(r)==[A[2],A[1],A[0]])
    t('a new scan finds what is new',E1(*sig((A[0],170)))+['sig ']+sig((A[1],170))+['key up 1000 7000',UP,UP],lambda r:stops(r)==[A[1]])
    t('crackling noise: nothing is played',['spikes 40']+E1()+[UP]*3,lambda r:one(r)==1 and stops(r)==[])
    t('a signal that is gone: it waits, and plays when it comes back',E1(*sig((A[0],170)))+['sig ',UP,'HERE now']+sig((A[0],170))+['run 1500'],lambda r:stops(r)==[A[0]] and stops(r.split('?? HERE')[0])==[])
    t('MENU before a peak is chosen: nothing is played',E1(*sig((A[0],140),(A[1],190)))+['key menu 80 1200'],lambda r:one(r)==1 and stops(r)==[])
    t('a weak signal is no peak at first',E1(*sig((A[1],78)))+[UP],lambda r:stops(r)==[])
    t('9 lowers the level, down to 0 dB',E1(*sig((A[1],78)))+['key 9 60 60']*12+[UP]*70,lambda r:A[1] in stops(r) and len(set(stops(r)))>20)
    t('6 raises it: not a peak any more',E1(*sig((A[1],100)))+['key 6 60 60']*12+[UP],lambda r:stops(r)==[])
    t('and 9 brings it back',E1(*sig((A[1],100)))+['key 6 60 60']*12+['key 9 60 60']*12+[UP],lambda r:stops(r)==[A[1]])
    t('6 stops at 40 dB: a strong one is still a peak',E1(*sig((A[1],170)))+['key 6 60 60']*40+[UP],lambda r:stops(r)==[A[1]])
    t('6 held goes on by itself',E1(*sig((A[1],100)))+['key 6 2700 100',UP],lambda r:stops(r)==[])
    t('MENU takes the peak along',E1(*S3)+[UP,'key menu 80 1500','shot take.ppm'],lambda r:tuned(r)[-1][0]==A[0])
    t('EXIT during the scan',E1(*S3,wait=500)+['key exit 80 1500','shot exit.ppm'],lambda r:one(r)==0 and not any(f in A for f in stops(r)))
    print('PROBLEMS' if bad else 'ALL OK')
