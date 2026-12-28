# Names of zones: what the radio shows, and a zone with all 200 channels. zones.py, after build.sh and gcc -O2 -w -o emu emuk5.c -lm
from keys import *
bad=0
def t(name,ok,got=''):
    global bad; bad+=not ok; print('ok ' if ok else 'BAD',name,'' if ok else got)
def pix(f): return open(W+'/'+f,'rb').read().split(b'255\n',1)[1]
def area(f,x0,y0,x1,y1): p=pix(f); n=round((len(p)/3/2)**.5)*2//1; w=512; s=4; return [[p[(y*s+1)*w*3+(x*s+1)*3]<100 for x in range(x0,x1)] for y in range(y0,y1)]
nm=lambda s:s.encode().ljust(15,b'\xff')+b'Z'
def radio(zone=1,names=('SHTF','LOCAL HAM',''),n=200,**k):
    d=dict(x1be0=bytes([7,4,10,11,22,24,2,5,25,26,4,30,10,29,0,76]),x0e90=bytes([43,2,14,24,3,1,0,0]),x0f18=bytes([zone]))
    d['x1dd0']=b''.join(nm(s) if s else b'\xff'*16 for s in names); d.update(k); im=image(n,{i:1 for i in range(n)},**d)
    for i in range(n): im[16*i:16*i+4]=struct.pack('<I',14400000+i*1000); im[0xd60+i]=im[0xd60+i]&0xf8|2
    return im
if __name__=='__main__':
    top=lambda f:area(f,0,0,128,8)
    a={}
    for k,(z,kw) in dict(shtf=(1,{}),long=(2,{}),none=(3,{}),all=(5,{}),vox=(1,dict(x0e75=b'\1')),voxl=(2,dict(x0e75=b'\1')),junk=(1,dict(x1dd0=b'\xff'*48)),old=(1,dict(x1dd0=b'CONTACT 1'.ljust(16,b'\0')*3))).items():
        # zone 1 has every channel: choose it, and let the others count as all channels
        r=run(['run 1500','shot z_%s.ppm'%k,'key menu 900','run 300','shot l_%s.ppm'%k,'exit','run 300','key * 900','run 400','shot m_%s.ppm'%k],radio(z,**kw)); a[k]=top('z_%s.ppm'%k)
    t('a name shows instead of Z1',a['shtf']!=a['junk'])
    t('without the mark it is Z1, whatever is there',a['old']==a['junk'])
    t('two names differ',a['long']!=a['shtf'])
    t('no zone, no name',a['all']!=a['junk'])
    t('the list of zones: a name, or its number',pix('m_shtf.ppm')!=pix('m_junk.ppm') and pix('m_old.ppm')==pix('m_junk.ppm'))
    # 200 channels in one zone: every one is reached
    im=radio(1); r=run(['key menu 900','run 300','9','run 200','key menu','run 500','eepeek 0e80 2'],im); t('channel 180 is in the zone',ee(r)[0][1]==179,list(ee(r)[0]))
    r=run(['key dn 80 250','run 1500','eepeek 0e80 2'],im); t('from 1 down to 200',ee(r)[0][1]==199,list(ee(r)[0]))
    print('PROBLEMS' if bad else 'ALL OK')
