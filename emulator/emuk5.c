// UV60D / UV-K5 board (DP32G030, Cortex-M0, BK4819, ST7565, 8 KB EEPROM) for testing firmware images. emuk5 firmware.bin eeprom.bin < script
#define _GNU_SOURCE
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>
#include <fcntl.h>
#include <termios.h>
#include <time.h>
typedef uint32_t u32; typedef uint16_t u16; typedef uint8_t u8; typedef int32_t s32; typedef uint64_t u64; typedef int64_t s64;
static u8 fl[0x10000],ram[0x4000],ee[0x2000]; static u32 R[16]; static bool N,Z,C,V; static u8 itst; static int ipsr; static bool primask;
static u64 cyc; static double MHZ=48; static u32 vt; static int faults; static long ninst; static u32 minsp=0x20004000,curpc; static bool pendstk;
static double T(void){return cyc/(MHZ*1000);}
static void fault(const char*m,u32 a){if(faults++<25)printf("FAULT %s addr=%08x pc=%08x lr=%08x t=%.1fms\n",m,a,curpc,R[14],T());}
static bool wfi(void){return 0;}
static u32 regs[0xC0000/4]; // 0x40000000..0x400BFFFF
#define RG(a) regs[((a)-0x40000000)/4]
#define GA 0x40060000u
#define GB 0x40060800u
#define GC 0x40061000u
static int eelog,bklog,perlog; static long eew,lcdn;
/* keys: row 0 = side keys to ground, rows 1-4 = PA10..13; columns PA3..6 */
static u8 mat[5]; static bool ptt;
/* i2c */
static int ist,ibit,ibyte,isl; static u8 idat,iout; static u16 iadr; static bool isda=1,iscl=1,irdm; static u8 pg[64]; static int npg; static u16 pga; static u16 bk80[64]; static u8 br;
static void istop(void){if(ist==3&&isl==0xA0&&npg){for(int i=0;i<npg;i++)ee[(pga&~31)|((pga+i)&31)]=pg[i];eew++;if(eelog)printf("EE %04x n=%d t=%.1f\n",pga,npg,T());if(pga>=0x1e00&&!(pga>=0x1ff0))printf("CALIBRATION WRITE %04x t=%.1f pc=%05x\n",pga,T(),curpc);}npg=0;ist=0;isda=1;}
static int fst[8],nfst;	/* FM stations, in 0.1 MHz */
static u8 inext(void){if(isl==0xA1){return ee[iadr++&0x1fff];}u16 v=bk80[br&63];if((br&63)==7||(br&63)==10){int f=875+(bk80[3]&0x3ff),on=0;for(int i=0;i<nfst;i++)on|=fst[i]==f;v=(br&63)==7?(on?12:0):on?32:5;}u8 r=ibyte++&1?v:v>>8;return r;}
static void i2c(bool scl,bool sda,bool out){static bool os=1,od=1;
  if(scl&&os&&out&&od!=sda){if(!sda){if(ist!=0&&ist!=9&&npg==0){}ist=1;ibit=0;idat=0;irdm=0;isda=1;npg=0;}else istop();}
  else if(ist&&ist<9){
    if(scl&&!os){if(!irdm){if(ibit<8){idat=idat<<1|sda;ibit++;}else ibit++;}else{ibit++;if(ibit==9&&sda&&out){ist=9;}}}
    if(!scl&&os){
      if(!irdm){if(ibit==8){isda=0; /* ack */
          if(ist==1){isl=idat;ibyte=0;if((isl&0xFE)==0xA0)ist=isl&1?4:2;else if((isl&0xFE)==0x80)ist=5;else{ist=9;isda=1;}}
          else if(ist==2){if(ibyte++==0)iadr=idat<<8;else{iadr|=idat;pga=iadr;npg=0;ist=3;}}
          else if(ist==3){if(npg<64)pg[npg++]=idat;}
          else if(ist==5){br=idat>>1;ibyte=0;ist=idat&1?7:6;}
          else if(ist==6){if(ibyte++&1)bk80[br&63]|=idat;else bk80[br&63]=idat<<8;}}
        else if(ibit==9){isda=1;ibit=0;idat=0;if(ist==4||ist==7){irdm=1;iout=inext();isda=iout>>7;iout<<=1;}}}
      else{if(ibit<8){isda=iout>>7;iout<<=1;}else if(ibit==8)isda=1;else{ibit=0;iout=inext();isda=iout>>7;iout<<=1;}}}}
  os=scl;od=out?sda:od;}
/* radio chip */
static u16 bk[128]; static u32 bsh; static int bn; static bool bcs=1,bcl; static u16 bout; static bool bsda;
static u32 sigs[8][2]; static int nsig,spikes; static u32 cpf; static u16 cpt=0x8000,cpd=0x8000,cpd2,irqf; static bool wason; static u16 cttone; static bool txon; static u32 txf;
static int level(void){static u32 x;x=x*1103515245+12345;u32 f=bk[0x38]|(u32)bk[0x39]<<16;int l=0;for(int i=0;i<nsig;i++){u32 d=f>sigs[i][0]?f-sigs[i][0]:sigs[i][0]-f;if(d<900){int v=sigs[i][1]-d/12;if(v>l)l=v;}}int n=58+(x>>28);if(spikes&&(x>>8)%spikes==0)n+=60;return l>n?l:n;}
/* the meter starts high after tuning and comes down with this time constant, in ms */
static double settau,mv=60,mt;static double T(void);
static int meter(void){int l=level();if(settau>0){double t=T();mv+=(l-mv)*(1-exp(-(t-mt)/settau));mt=t;return (int)(mv+.5);}return l;}
static bool sigon(void){return level()>130&&(bk[0x30]&0x8000)&&(bk[0x30]&1);}
static void radio(void){bool o=sigon();if(o!=wason){wason=o;irqf|=o?4:8;if(cttone&&(bk[0x51]&0x9000)==0x9000){bool m=o&&(bk[7]&0x1fff)>=cttone-3u&&(bk[7]&0x1fff)<=cttone+3u;irqf|=m?0x80:0x40;}else if(!o)irqf|=0x140;}irqf&=bk[0x3f];}
static u16 bkread(int r){static u32 x;x=x*69069+5;switch(r){case 0:return bk[0];case 2:{u16 v=irqf;return v;}case 0x0c:radio();return (irqf?1:0)|(wason?2:0)|(cttone&&wason?0x400:0);case 0x67:return meter();case 0x65:return level()>130?20:90;case 0x63:return level()>130?5:70;case 0x64:return 0;case 0x0d:return !(bk[0x32]&1)?0x8000:cpf?cpf>>16:0x8000;case 0x0e:return cpf;case 0x68:return cpt;case 0x69:return cpd;case 0x6a:return cpd2;case 0x7e:return bk[0x7e];}return bk[r];}
static void bkwrite(int r,u16 v){static int rd2;(void)rd2;if(r==2){bk[2]=irqf;irqf=0;return;}if(r==0x30&&!v){mv=170;mt=T();}bk[r]=v;if(bklog)printf("BKW %02x=%04x t=%.2f\n",r,v,T());if(r==0x30){bool t=(v&2)&&(v&8)&&(v&0x40?1:1)&&!(v&1)&&(v>>7&1);t=(v&0x0a)==0x0a&&!(v&1);if(t!=txon){txon=t;txf=bk[0x38]|(u32)bk[0x39]<<16;printf("AIR %s f=%u pa=%04x tone=%04x/%04x t=%.1f\n",t?"on":"off",txf,bk[0x36],bk[0x51],bk[7],T());}}}
static u16 bk2; 
static void bkpin(bool cs,bool cl,bool da,bool out){if(cs){bn=0;bsh=0;bcs=1;bcl=cl;return;}if(bcs){bcs=0;bn=0;bsh=0;bcl=cl;return;}
  if(cl&&!bcl){if(bn<8||!(bsh>>(bn<24?bn-8:0)&0x80&&0)){bsh=bsh<<1|(out?da:0);bn++;}if(bn==24){u8 r=bsh>>16;if(!(r&0x80)){bk2=0;bkwrite(r,bsh);}}}
  if(!cl&&bcl){if(bn==8&&(bsh&0x80)){int r=bsh&127;bout=r==2?bk[2]:bkread(r);bsda=bout>>15;bout<<=1;}else if(bn>8){bsda=bout>>15;bout<<=1;}}bcl=cl;}
/* display */
static u8 lcd[9][132]; static int lp,lc; static bool lon,linv; static int lctr;
static void spi(u8 v){lcdn++;bool a0=RG(GB)>>9&1;if(perlog&&!a0)printf("LCD %02x\n",v);if(a0){if(lc<132)lcd[lp&7][lc]=v;lc++;return;}static bool ev;if(ev){ev=0;lctr=v;return;}if(v==0x81)ev=1;else if((v&0xf0)==0xb0)lp=v&15;else if((v&0xf0)==0x10)lc=(lc&15)|(v&15)<<4;else if(v<16)lc=(lc&0xf0)|v;else if((v&0xfe)==0xae)lon=v&1;else if((v&0xfe)==0xa6)linv=v&1;}
static void shot(const char*f){FILE*o=fopen(f,"wb");int S=4;fprintf(o,"P6\n%d %d\n255\n",128*S,64*S);bool lit=RG(0x400B4020)>10;for(int y=0;y<64*S;y++)for(int x=0;x<128*S;x++){bool p=lcd[y/S/8][x/S+4]>>(y/S%8)&1;if(linv)p=!p;if(!lon)p=0;u8 c=p?20:lit?205:120;fputc(p?20:c-30,o);fputc(c,o);fputc(p?20:c-60,o);}fclose(o);}
/* uart */
static u8 rxq[1<<16]; static int rxh,rxt; static u64 nextrx; static u32 dst; static int ptyfd=-1; static u64 ptyact;
static int adcv4=2080,adcv9=100,adcn; static int jit(void){static u32 x=7;x=x*1103515245+12345;return adcn?(int)((x>>16)%(2*adcn+1))-adcn:0;}
static u32 stkc,stkl; static u64 stk0;
static u32 gin(u32 p){u32 d=RG(p),dir=RG(p+4),in=0xffff;if(p==GA){u32 low=0;for(int i=0;i<4;i++)if(!(d>>(10+i)&1))low|=mat[i+1];low|=mat[0];in&=~(low<<3);if(!isda)in&=~(1u<<11);u32 v=(d&dir)|(in&~dir);return v&0xffff;}
  if(p==GC){if(ptt)in&=~(1u<<5);if(!bsda)in&=~4u;return ((d&dir)|(in&~dir))&0xffff;}return ((d&dir)|(in&~dir))&0xffff;}
static u16 crcv;
static u32 pr(u32 a){
  if(a>=0x40000000&&a<0x400C0000){u32 v=RG(a);switch(a){case GA:case GB:case GC:return gin(a);
    case 0x400B8018:return 8;case 0x400B8014:return 0;case 0x4000300C:return crcv;
    case 0x4006B814:return 0;case 0x4006B80C:return 0;case 0x40001110:return dst;case 0x400BA004:return v&~1u;
    case 0x400BA0B4:break;}
    if(a>=0x400BA010&&a<0x400BA090){int c=(a-0x400BA010)/8;return a&4?(c==4?adcv4+jit():c==9?(adcv9?adcv9+jit():0):0):1;}
    if(a==0x4006F014)return 0;return v;}
  if(a==0xE000E010)return stkc;if(a==0xE000E014)return stkl;if(a==0xE000E018)return stkc&1?stkl-(cyc-stk0)%(stkl+1):0;if(a>=0xE0000000)return 0;fault("read",a);return 0;}
void reset(void);

static void pw(u32 a,u32 v){
  if(a>=0x40000000&&a<0x400C0000){RG(a)=v;if(perlog&&a!=GA&&a!=GB&&a!=GC&&a!=GA+4&&a!=GC+4&&(a&~15)!=0x400B8000&&(a&~31)!=0x40003000&&a!=0x4006B808&&a!=0x400B0000+0x80)printf("PER %08x=%x\n",a,v);
    if(a==GA||a==GA+4){u32 d=RG(GA),dir=RG(GA+4);bool out=dir>>11&1;i2c(d>>10&1,out?d>>11&1:1,out);return;}
    if(a==GC||a==GC+4){u32 d=RG(GC),dir=RG(GC+4);bkpin(d&1,d>>1&1,d>>2&1,dir>>2&1);return;}
    if(a==0x400B8004){spi(v);return;} if(a==0x40003000&&(v&1))crcv=RG(0x40003004);if(a==0x40003008){crcv^=(v&255)<<8;for(int i=0;i<8;i++)crcv=crcv&0x8000?crcv<<1^0x1021:crcv<<1;return;}
    if(a==0x40001100)dst=0;
    if(a==0x4006B808&&ptyfd>=0){u8 b=v;if(write(ptyfd,&b,1)){}ptyact=cyc;}
    if(a>=0x4006F000&&a<0x40070000)printf("FLASH CONTROLLER %08x=%x pc=%05x\n",a,v,curpc);
    return;}
  if(a==0xE000E010){if((v&1)&&!(stkc&1))stk0=cyc;stkc=v&7;return;}if(a==0xE000E014){stkl=v&0xffffff;return;}if(a==0xE000E018){stk0=cyc;return;}
  if(a==0xE000ED0C&&(v&4)){printf("REBOOT pc=%08x t=%.1f\n",curpc,T());reset();return;}if(a>=0xE0000000)return;fault("write",a);}
static inline u32 rd(u32 a,int n){u8*p;if(a&(n-1))fault("unaligned read",a);if(a-0x20000000<0x4000)p=ram+(a-0x20000000);else if(a<0xF000)p=fl+a;
  else{u32 v=pr(a&~3);v>>=8*(a&3);return n==1?v&0xff:n==2?v&0xffff:v;}return n==1?p[0]:n==2?p[0]|p[1]<<8:(u32)p[0]|p[1]<<8|p[2]<<16|(u32)p[3]<<24;}
static u32 watch[8];static int nwatch;
static inline void wr(u32 a,u32 v,int n){if(a&(n-1))fault("unaligned write",a);for(int i=0;i<nwatch;i++)if(a<=watch[i]&&a+n>watch[i])printf("WATCH %08x=%x pc=%05x lr=%05x t=%.1f\n",a,v,curpc,R[14],T());
  if(a-0x20000000<0x4000){u8*p=ram+(a-0x20000000);p[0]=v;if(n>1)p[1]=v>>8;if(n>2){p[2]=v>>16;p[3]=v>>24;}return;}
  if(a<0x10000){fault("write to flash",a);return;}if(n<4){u32 o=pr(a&~3),m=(n==1?0xffu:0xffffu)<<(8*(a&3));v=(o&~m)|((v<<(8*(a&3)))&m);}pw(a&~3,v);}
#include "cpu.inc"
static void t32(u32 h,u32 l){if((h>>11)==0x1e&&(l&0xD000)==0xD000){u32 S=h>>10&1,j1=l>>13&1,j2=l>>11&1,i1=!(j1^S),i2=!(j2^S);u32 o=(S?0xff000000:0)|i1<<23|i2<<22|(h&0x3ff)<<12|(l&0x7ff)<<1;R[14]=R[15]|1;R[15]+=o;return;}
  if((h&0xfff0)==0xF3B0)return;if(h==0xF3EF){R[l>>8&15]=(l&255)==16?primask:(l&255)==5?ipsr:(l&255)==8?R[13]:0;return;}if((h&0xffe0)==0xF380){if((l&255)==16)primask=R[h&15]&1;return;}undef(h<<16|l);}
void reset(void){memset(ram,0xA5,sizeof ram);memset(regs,0,sizeof regs);vt=0;primask=0;ipsr=0;stkc=0;pendstk=0;txon=0;memset(bk,0,sizeof bk);R[13]=rd(0,4);R[15]=rd(4,4)&~1u;}
static u32 bps[16];static int nbp; static u64 prof[0x8000]; static bool profon;
static void step(void){if(!(ninst&7)){if((stkc&1)&&cyc-stk0>stkl){stk0+=stkl+1;if(stkc&2)pendstk=1;}
    if(rxh!=rxt&&cyc>=nextrx){u32 md=RG(0x4000110c);if(md-0x20000000<0x4000)ram[(md-0x20000000+dst)&0x3fff]=rxq[rxh];rxh=(rxh+1)&0xffff;dst=(dst+1)&255;nextrx=cyc+(u64)(MHZ*260);}
    if(pendstk&&!ipsr&&!primask){pendstk=0;enter(15);}}
  u32 pc=R[15];curpc=pc;if(pc>=0xF000){printf("PC out of image %08x lr=%08x t=%.1f\n",pc,R[14],T());faults++;exit(4);}
  for(int i=0;i<nbp;i++)if(pc==bps[i])printf("BP %05x r0=%x r1=%x r2=%x r3=%x lr=%05x t=%.1f\n",pc,R[0],R[1],R[2],R[3],R[14],T());
  u32 h=fl[pc]|fl[pc+1]<<8;if(profon)prof[pc/2]++;cyc++;ninst++;if((h>>12)>=5&&(h>>12)<=9)cyc++;
  if((h>>11)>=0x1d){u32 l=fl[pc+2]|fl[pc+3]<<8;R[15]=pc+4;cyc+=2;t32(h,l);}else{R[15]=pc+2;t16(h);if(R[15]!=pc+2)cyc++;}if(R[13]<minsp)minsp=R[13];}
static void run(double ms){u64 e=cyc+(u64)(ms*MHZ*1000);while(cyc<e)step();}
static double wall(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1000.+t.tv_nsec/1e6;}
static void ptyrun(int idle){double q=MHZ*1000;ptyact=cyc+(u64)(q*20000);u64 nx=0,c0=cyc;double w0=wall();while((s64)(cyc-ptyact)<(s64)(q*1000)*idle){if(cyc>=nx){nx=cyc+(u64)(q/2);u8 t[256];int k=read(ptyfd,t,256);if(k>0){for(int i=0;i<k;i++){rxq[rxt]=t[i];rxt=(rxt+1)&0xffff;}ptyact=cyc;}else if(rxh==rxt){double d=(cyc-c0)/q-(wall()-w0);if(d>1)usleep(500);else if(d<-50){c0=cyc;w0=wall();}}}step();}}
static int key(const char*k,int*r,int*c){static const char*n[]={"s1","s2","-","-","menu","1","4","7","up","2","5","8","dn","3","6","9","exit","*","0","f"};for(int i=0;i<20;i++)if(!strcmp(k,n[i])){*r=i/4;*c=i%4;return 1;}return 0;}
int main(int c,char**v){FILE*f=fopen(v[1],"rb");memset(fl,0xff,sizeof fl);if(!fread(fl,1,sizeof fl,f))return 1;fclose(f);f=fopen(v[2],"rb");if(!fread(ee,1,sizeof ee,f))return 1;fclose(f);setvbuf(stdout,0,_IOLBF,0);reset();char ln[512];
  while(fgets(ln,sizeof ln,stdin)){char a[8][64];int n=sscanf(ln,"%63s %63s %63s %63s %63s %63s",a[0],a[1],a[2],a[3],a[4],a[5]);if(n<1||a[0][0]=='/')continue;int r,k;
    if(!strcmp(a[0],"run"))run(atof(a[1]));else if(!strcmp(a[0],"shot"))shot(a[1]);
    else if(!strcmp(a[0],"key")){double d=n>2?atof(a[2]):80,g=n>3?atof(a[3]):250;if(!strcmp(a[1],"ptt")){ptt=1;run(d);ptt=0;run(g);}else if(key(a[1],&r,&k)){mat[r]|=1<<k;run(d);mat[r]&=~(1<<k);run(g);}else printf("?? %s",ln);}
    else if(!strcmp(a[0],"down")||!strcmp(a[0],"release")){bool d=a[0][0]=='d';if(!strcmp(a[1],"ptt"))ptt=d;else if(key(a[1],&r,&k)){if(d)mat[r]|=1<<k;else mat[r]&=~(1<<k);}}
    else if(!strcmp(a[0],"sig")){if(n<2)nsig=0;else if(nsig<8){sigs[nsig][0]=strtoul(a[1],0,0);sigs[nsig++][1]=atoi(a[2]);}}
    else if(!strcmp(a[0],"station")){if(n<2)nfst=0;else fst[nfst++&7]=atoi(a[1]);}else if(!strcmp(a[0],"settle"))settau=atof(a[1]);
    else if(!strcmp(a[0],"tone"))cttone=atoi(a[1]);else if(!strcmp(a[0],"spikes"))spikes=atoi(a[1]);
    else if(!strcmp(a[0],"copy")){cpf=strtoul(a[1],0,0);cpt=n>2?strtoul(a[2],0,0):0x8000;cpd=n>3?strtoul(a[3],0,0):0x8000;cpd2=n>4?strtoul(a[4],0,0):0;}
    else if(!strcmp(a[0],"adc"))adcv4=atoi(a[1]);else if(!strcmp(a[0],"noise"))adcn=atoi(a[1]);else if(!strcmp(a[0],"charge"))adcv9=atoi(a[1]);else if(!strcmp(a[0],"ee"))eelog=atoi(a[1]);else if(!strcmp(a[0],"per"))perlog=atoi(a[1]);else if(!strcmp(a[0],"bk"))bklog=atoi(a[1]);
    else if(!strcmp(a[0],"bkreg"))printf("bk %s=%04x\n",a[1],bk[strtoul(a[1],0,16)&127]);else if(!strcmp(a[0],"fmreg"))printf("fm %s=%04x\n",a[1],bk80[strtoul(a[1],0,16)&63]);
    else if(!strcmp(a[0],"irq")){irqf|=strtoul(a[1],0,16);}
    else if(!strcmp(a[0],"pty")){ptyfd=posix_openpt(O_RDWR|O_NOCTTY|O_NONBLOCK);grantpt(ptyfd);unlockpt(ptyfd);int q=open(ptsname(ptyfd),O_RDWR|O_NOCTTY);struct termios t;tcgetattr(q,&t);cfmakeraw(&t);tcsetattr(q,TCSANOW,&t);FILE*z=fopen("pty.name","w");fputs(ptsname(ptyfd),z);fclose(z);ptyrun(n>1?atoi(a[1]):8);close(ptyfd);ptyfd=-1;}
    else if(!strcmp(a[0],"send")){char*q=ln+5;unsigned v;int u;while(sscanf(q,"%2x%n",&v,&u)==1){rxq[rxt]=v;rxt=(rxt+1)&0xffff;q+=u;}}
    else if(!strcmp(a[0],"save")){FILE*t=fopen(a[1],"wb");fwrite(ee,1,sizeof ee,t);fclose(t);}
    else if(!strcmp(a[0],"eepeek")){u32 p=strtoul(a[1],0,16);printf("ee %04x:",p);for(int i=0;i<atoi(a[2]);i++)printf(" %02x",ee[p+i]);puts("");}
    else if(!strcmp(a[0],"peek")){u32 p=strtoul(a[1],0,16);printf("%08x:",p);for(int i=0;i<atoi(a[2]);i++)printf(" %02x",rd(p+i,1));puts("");}
    else if(!strcmp(a[0],"bp"))bps[nbp++]=strtoul(a[1],0,16);else if(!strcmp(a[0],"nobp"))nbp=0;else if(!strcmp(a[0],"watch"))watch[nwatch++]=strtoul(a[1],0,16);
    else if(!strcmp(a[0],"where"))printf("pc=%05x lr=%05x sp=%08x\n",R[15],R[14],R[13]);
    else if(!strcmp(a[0],"crash")){R[15]=rd(12,4)&~1u;}
    else if(!strcmp(a[0],"stat"))printf("t=%.1f inst=%ld faults=%d minsp=%08x pc=%05x ee=%ld lcd=%ld light=%u tx=%d\n",T(),ninst,faults,minsp,R[15],eew,lcdn,RG(0x400B4020),txon);
    else printf("?? %s",ln);}
  return faults?2:0;}
