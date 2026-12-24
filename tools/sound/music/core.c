// San Ferro radio engine: voices + time-varying / nonlinear effects. Everything writes into circular (looping) buffers.
#include <math.h>
#include <stdlib.h>
#include <string.h>
#define SR 64000.0
#define PI 3.14159265358979323846
#define CB 16
typedef unsigned int u32;
static inline double rnd(u32*s){*s=*s*1664525u+1013904223u;return ((*s>>8)&0xffffff)/8388608.0-1.0;}
static inline long wrap(long i,long N){i%=N;return i<0?i+N:i;}
static inline double blep(double t,double dt){
  if(t<dt){t/=dt;return t+t-t*t-1;} if(t>1-dt){t=(t-1)/dt;return t*t+t+t+1;} return 0;}
static inline double ftanh(double x){ if(x>4)return 1; if(x<-4)return -1; double x2=x*x; double y=x*(135135+x2*(17325+x2*(378+x2)))/(135135+x2*(62370+x2*(3150+x2*28))); return y>1?1:y<-1?-1:y;}
// ADSR; d,r are times to roughly -26 dB / silence
static double adsr(double t,double dur,double a,double d,double s,double r){
  double v,tt=t<dur?t:dur;
  if(tt<a) v=tt/a; else v=s+(1-s)*exp(-3.0*(tt-a)/d);
  if(t>dur){double q=(t-dur)/r; if(q>=1)return 0; v*=exp(-4*q)*(1-q);}
  return v;}
typedef struct {double start,dur,freq,from,glide,vel,pan,gain;
  double saw,pulse,pw,pwmd,pwmr,tri,sine,sub,noise;
  double uni,det,width;
  double ftype,cut,fenv,ktrk,res,drive,velcut,lfor,lfod;
  double fa,fd,fs,fr,a,d,s,r;
  double vibr,vibd,vibdel,penv,pdec,drift,seed,hp;} Sub;
void sub_note(float*L,float*R,long N,const Sub*p){
  u32 sd=(u32)(p->seed*7919+13); for(int i=0;i<5;i++)rnd(&sd);
  int nu=(int)p->uni; if(nu<1)nu=1; if(nu>9)nu=9;
  double ph[9],dr[9],gl[9],gr[9];
  for(int u=0;u<nu;u++){ph[u]=fabs(rnd(&sd)); double x=nu>1?2.0*u/(nu-1)-1:0;
    dr[u]=pow(2,(x*p->det+0.12*p->det*rnd(&sd))/1200.0);
    double pp=nu>1?x*p->width*((u&1)?1:-1):0; if(nu>1&&(nu&1)&&u==nu/2)pp=0;
    pp+=p->pan; if(pp>1)pp=1; if(pp<-1)pp=-1;
    double th=(pp+1)*PI/4; gl[u]=cos(th)*1.41421356/sqrt(nu); gr[u]=sin(th)*1.41421356/sqrt(nu);}
  double phs=0,php=fabs(rnd(&sd)),phl=0,drf=0,drt=rnd(&sd);
  int stereo=(nu>1&&p->width>0)||p->pan!=0;
  double sl[2][4]={{0}},hs[2]={0},hx[2]={0};
  long n=(long)((p->dur+p->r)*SR); long st=(long)(p->start*SR);
  double amp0=0,g0=0; int first=1;
  double oct=log2(p->freq/220.0);
  double fromoct=p->from>0?log2(p->from/p->freq):0;
  double hpg=exp(-2*PI*(p->hp>0?p->hp:12)/SR);
  double G=0,g=0;
  for(long i=0;i<n;i+=CB){
    double t=i/SR,t1=(i+CB)/SR;
    double am=adsr(t1,p->dur,p->a,p->d,p->s,p->r);
    double fe=adsr(t,p->dur,p->fa,p->fd,p->fs,p->fr);
    drf+=(drt-drf)*0.002; if((i/CB)%600==0)drt=rnd(&sd);
    double po=drf*p->drift/1200.0;
    if(fromoct!=0) po+=fromoct*exp(-4*t/(p->glide>0.001?p->glide:0.001));
    if(p->vibd>0&&t>p->vibdel){double q=(t-p->vibdel)/0.35; if(q>1)q=1; po+=q*p->vibd/1200.0*sin(2*PI*p->vibr*(t-p->vibdel));}
    if(p->penv!=0) po+=p->penv/12.0*exp(-3*t/p->pdec);
    double f=p->freq*pow(2,po),dt=f/SR;
    double co=p->fenv*fe+p->ktrk*oct+p->velcut*(p->vel-0.7)+p->lfod*sin(2*PI*p->lfor*(p->start+t));
    double fc=p->cut*pow(2,co); if(fc>20000)fc=20000; if(fc<30)fc=30;
    double g1=tan(PI*fc/SR); if(first){g=g1;first=0;}
    double pw=p->pw+p->pwmd*sin(2*PI*p->pwmr*t+php*6.28); if(pw<0.04)pw=0.04; if(pw>0.96)pw=0.96;
    double dg=(g1-g)/CB, da=(am-amp0)/CB; double k=p->res*4.0;
    for(int j=0;j<CB;j++){
      g+=dg; amp0+=da;
      double xl=0,xr=0;
      for(int u=0;u<nu;u++){
        double d=dt*dr[u],q=ph[u],o=0;
        if(p->saw>0) o+=p->saw*(2*q-1-blep(q,d));
        if(p->pulse>0){double q2=q+1-pw; if(q2>=1)q2-=1; o+=p->pulse*((q<pw?1:-1)+blep(q,d)-blep(q2,d)-(2*pw-1));}
        if(p->tri>0) o+=p->tri*(q<0.5?4*q-1:3-4*q);
        if(p->sine>0) o+=p->sine*sin(2*PI*q);
        q+=d; if(q>=1)q-=1; ph[u]=q;
        xl+=o*gl[u]; xr+=o*gr[u];}
      if(p->sub>0){double o=p->sub*sin(2*PI*phs); phs+=dt*0.5; if(phs>=1)phs-=1; xl+=o; xr+=o;}
      if(p->noise>0){double o=p->noise*rnd(&sd); xl+=o; xr+=stereo?p->noise*rnd(&sd):o;}
      double out[2];
      for(int c=0;c<(stereo?2:1);c++){
        double x=c?xr:xl; double*s=sl[c];
        if(p->ftype<0.5){ // ZDF ladder LP24
          double ig=1/(1+g); G=g*ig;
          double S=ig*(G*G*G*s[0]+G*G*s[1]+G*s[2]+s[3]);
          double in=x*(1+0.5*k)*p->drive-k*S; in=ftanh(in*0.8)*1.25;
          double u=in; // semi-implicit: feedback uses state estimate
          double y=u; for(int m=0;m<4;m++){double v=(y-s[m])*G; y=v+s[m]; s[m]=y+v;}
          x=y/p->drive*(p->drive>1?1.25:1);
        } else { double kk=2-1.9*p->res; double a1=1/(1+g*(g+kk));
          double in=ftanh(x*p->drive*0.7)/0.7;
          double v3=in-s[1],v1=a1*(s[0]+g*v3),v2=s[1]+g*v1; s[0]=2*v1-s[0]; s[1]=2*v2-s[1];
          if(p->ftype<1.5)x=v2; else if(p->ftype<2.5)x=kk*v1; else x=in-kk*v1-v2; }
        double y=x-hx[c]+hpg*hs[c]; hx[c]=x; hs[c]=y; out[c]=y*amp0*p->gain;}
      long w=wrap(st+i+j,N); L[w]+=out[0]; R[w]+=stereo?out[1]:out[0];
    }
  }
}
typedef struct {double start,dur,freq,from,glide,vel,pan,gain,a,r,det,vibr,vibd,vibdel;
  double cr[4],mr[4],ix[4],id[4],is[4],lv[4],dc[4],su[4],fb,velix;} Fm;
void fm_note(float*L,float*R,long N,const Fm*p){
  double pc[2][4]={{0}},pm[2][4]={{0}},fbm[2]={0}; long n=(long)((p->dur+p->r)*SR),st=(long)(p->start*SR);
  double e[4]={0},x[4]={0},am=0; double vx=pow(p->vel/0.7,p->velix);
  double fo=p->from>0?log2(p->from/p->freq):0;
  double pl=cos((p->pan+1)*PI/4)*1.4142*p->gain,pr=sin((p->pan+1)*PI/4)*1.4142*p->gain;
  double dd[2]={pow(2,-p->det/2400),pow(2,p->det/2400)};
  int ns=p->det>0?2:1;
  for(long i=0;i<n;i+=CB){ double t=(i+CB)/SR,de[4],dx[4];
    double rel=1; if(t>p->dur){double q=(t-p->dur)/p->r; rel=q<1?exp(-4*q)*(1-q):0;}
    double a1=(t<p->a?t/p->a:1)*rel,da=(a1-am)/CB;
    double po=fo*exp(-4*t/(p->glide+1e-4)); if(p->vibd>0&&t>p->vibdel){double q=(t-p->vibdel)/.35;if(q>1)q=1;po+=q*p->vibd/1200*sin(2*PI*p->vibr*t);}
    double f=p->freq*pow(2,po)/SR;
    for(int k=0;k<4;k++){double E=p->lv[k]*(p->su[k]+(1-p->su[k])*exp(-3*t/p->dc[k])),X=vx*p->ix[k]*(p->is[k]+(1-p->is[k])*exp(-3*t/p->id[k]));
      if(i==0){e[k]=p->lv[k];x[k]=vx*p->ix[k];} de[k]=(E-e[k])/CB;dx[k]=(X-x[k])/CB;}
    for(int j=0;j<CB;j++){ am+=da; double o[2]={0,0};
      for(int k=0;k<4;k++){e[k]+=de[k];x[k]+=dx[k]; if(p->lv[k]<=0)continue;
        for(int c=0;c<ns;c++){ double m=sin(2*PI*pm[c][k]+(k==0?p->fb*fbm[c]:0)); if(k==0)fbm[c]=0.5*(fbm[c]+m);
          o[c]+=e[k]*sin(2*PI*pc[c][k]+x[k]*m);
          pc[c][k]+=f*dd[c]*p->cr[k]; if(pc[c][k]>=1)pc[c][k]-=floor(pc[c][k]);
          pm[c][k]+=f*dd[c]*p->mr[k]; if(pm[c][k]>=1)pm[c][k]-=floor(pm[c][k]);}}
      if(ns==1)o[1]=o[0]; long w=wrap(st+i+j,N); L[w]+=o[0]*am*pl; R[w]+=o[1]*am*pr;}
  }
}
typedef struct {double start,dur,freq,from,glide,vel,pan,gain,t60,bright,pick,hard,relt,vibr,vibd,vibdel,seed,body;} Ks;
void ks_note(float*L,float*R,long N,const Ks*p){
  u32 sd=(u32)(p->seed*6007+77); for(int i=0;i<4;i++)rnd(&sd);
  enum{M=8192}; double*b=calloc(M,sizeof(double)); long n=(long)((p->dur+p->relt*1.2)*SR),st=(long)(p->start*SR);
  double c=1-p->bright; double y1=0,xx=0,hz=0,hx=0; long wp=0;
  double D0=SR/p->freq; long nex=(long)D0; double*ex=calloc(nex+1,sizeof(double));
  double hc=p->hard*(0.6+0.57*p->vel); if(hc>1)hc=1; double z=0,mean=0;
  for(long i=0;i<nex;i++){z+=hc*(rnd(&sd)-z);ex[i]=z;mean+=z;} mean/=nex; double rms=0;
  for(long i=0;i<nex;i++){ex[i]-=mean;} long pp=(long)(p->pick*D0); double*e2=calloc(nex+1,sizeof(double));
  for(long i=0;i<nex;i++){e2[i]=ex[i]-0.9*ex[(i-pp+nex)%nex];rms+=e2[i]*e2[i];} rms=sqrt(rms/nex)+1e-9;
  double fo=p->from>0?log2(p->from/p->freq):0,D=D0,cor;
  double w0=2*PI*p->freq/SR; cor=atan2(c*sin(w0),1-c*cos(w0))/w0;
  double gg=0,D1=D0; double pl=cos((p->pan+1)*PI/4)*1.4142*p->gain*p->vel,pr=sin((p->pan+1)*PI/4)*1.4142*p->gain*p->vel;
  for(long i=0;i<n;i++){
    if(i%CB==0){double t=i/SR,po=0; if(fo!=0)po+=fo*exp(-4*t/(p->glide+1e-4));
      if(p->vibd>0&&t>p->vibdel){double q=(t-p->vibdel)/.3;if(q>1)q=1;po+=q*p->vibd/1200*sin(2*PI*p->vibr*(t-p->vibdel));}
      po+=0.004*exp(-t*18)*p->vel; // pluck sharpens the string for a moment
      D1=D0*pow(2,-po); double T=t<p->dur?p->t60:p->relt; gg=pow(10,-3*D1/(SR*T));}
    D+=(D1-D)*0.05; double dl=D-cor; long di=(long)dl; double fr=dl-di;
    // 4-point Lagrange between di-1..di+2
    double a0=b[(wp-di+1+M)&(M-1)],a1=b[(wp-di+M)&(M-1)],a2=b[(wp-di-1+M)&(M-1)],a3=b[(wp-di-2+M)&(M-1)];
    double x=a0*(-fr*(fr-1)*(fr-2)/6)+a1*((fr+1)*(fr-1)*(fr-2)/2)+a2*(-(fr+1)*fr*(fr-2)/2)+a3*((fr+1)*fr*(fr-1)/6);
    y1=(1-c)*x+c*y1; double v=y1*gg; if(i<nex)v+=e2[i]/rms*0.35;
    b[wp&(M-1)]=v; wp++;
    double o=v-hx+0.9985*hz; hx=v; hz=o; xx+=p->body*(o-xx);
    double fade=1; if(i<48)fade=i/48.0; if(n-i<320)fade=(n-i)/320.0;
    long w=wrap(st+i,N); L[w]+=xx*fade*pl; R[w]+=xx*fade*pr;}
  free(b);free(ex);free(e2);
}
// circular variable delay, d in samples
void vdelay(const float*x,float*y,long N,const float*d){
  for(long i=0;i<N;i++){double q=i-d[i]; long k=(long)floor(q); double f=q-k;
    double a=x[wrap(k-1,N)],b=x[wrap(k,N)],c=x[wrap(k+1,N)],e=x[wrap(k+2,N)];
    y[i]=b+0.5*f*(c-a+f*(2*a-5*b+4*c-e+f*(3*(b-c)+e-a)));}}
// time-varying SVF; type 0 lp 1 bp 2 hp 3 lp24; runs one lap of pre-roll tail so the loop is seamless
void svfsweep(const float*x,float*y,long N,const float*fc,double res,int type,double drive){
  double s[4]={0}; long P=(long)(SR*2); double kk=2-1.9*res;
  for(long i=-P;i<N;i++){long w=wrap(i,N); double g=tan(PI*fmin(fc[w],22000)/SR),a1=1/(1+g*(g+kk));
    double in=drive>0?ftanh(x[w]*drive)/drive:x[w];
    double v3=in-s[1],v1=a1*(s[0]+g*v3),v2=s[1]+g*v1; s[0]=2*v1-s[0]; s[1]=2*v2-s[1];
    double o=type==0||type==3?v2:type==1?kk*v1:in-kk*v1-v2;
    if(type==3){double k2=1.4; a1=1/(1+g*(g+k2)); v3=o-s[3];v1=a1*(s[2]+g*v3);v2=s[3]+g*v1;s[2]=2*v1-s[2];s[3]=2*v2-s[3];o=v2;}
    if(i>=0)y[i]=o;}}
void phaser(const float*x,float*y,long N,const float*fc,double fb,double mix){
  double z[6]={0},l=0; long P=(long)SR;
  for(long i=-P;i<N;i++){long w=wrap(i,N); double t=tan(PI*fc[w]/SR),a=(t-1)/(t+1); double v=x[w]+fb*ftanh(l);
    for(int k=0;k<6;k++){double o=a*v+z[k]; z[k]=v-a*o; v=o;} l=v; if(i>=0)y[i]=x[w]*(1-0.5*mix)+v*0.5*mix+0*l;}}
// stereo-linked feed-forward compressor, key = detector signal
void comp(float*L,float*R,const float*key,long N,double thr,double ratio,double att,double rel,double knee,float*gr){
  double e=0; long P=(long)(SR*3); double ca=exp(-1/(att*SR)),cr=exp(-1/(rel*SR)),q=0; // e: smoothed gain reduction dB
  for(long i=-P;i<N;i++){long w=wrap(i,N); double k=fabs(key[w]); q=k>q?k:q*0.9992+0*k; double db=20*log10(q+1e-7),o=db-thr,g;
    if(o<-knee/2)g=0; else if(o>knee/2)g=o*(1-1/ratio); else {double z=o+knee/2; g=(1-1/ratio)*z*z/(2*knee);}
    e=g>e?g+(e-g)*ca:g+(e-g)*cr; if(i>=0)gr[i]=pow(10,-e/20);}
  for(long i=0;i<N;i++){L[i]*=gr[i];R[i]*=gr[i];}}
// look-ahead limiter, circular; returns max reduction dB
double limiter(float*L,float*R,long N,double ceil_,double look,double rel){
  long W=(long)(look*SR); float*g=malloc(sizeof(float)*N),*h=malloc(sizeof(float)*N); double mn=1;
  for(long i=0;i<N;i++){double a=fmax(fabs(L[i]),fabs(R[i])); g[i]=a>ceil_?ceil_/a:1; if(g[i]<mn)mn=g[i];}
  long*dq=malloc(sizeof(long)*(W*2+8)); long hd=0,tl=0,cap=W*2+8; // sliding minimum over [i,i+W]
  for(long i=0;i<N+W;i++){double v=g[wrap(i,N)]; while(tl>hd&&g[wrap(dq[(tl-1)%cap],N)]>=v)tl--; dq[(tl++)%cap]=i;
    if(i>=W){while(dq[hd%cap]<i-W)hd++; h[i-W]=g[wrap(dq[hd%cap],N)];}}
  double c=exp(-1/(rel*SR)),e=1; // release smoothing (instant fall), then box average over W for the attack
  for(long i=-(long)SR;i<N;i++){long w=wrap(i,N); double v=h[w]; e=v<e?v:v+(e-v)*c; if(i>=0)g[i]=e;}
  double acc=0; for(long i=-W;i<0;i++)acc+=g[wrap(i,N)];
  // average over [i-W, i): h already looks W ahead, so by the peak every averaged value has come down
  for(long i=0;i<N;i++){acc+=g[i]-g[wrap(i-W,N)]; double q=acc/W; h[i]=q;}
  for(long i=0;i<N;i++){L[i]*=h[i];R[i]*=h[i];}
  free(g);free(h);free(dq); return 20*log10(mn);}
void place(float*L,float*R,long N,const float*s,long n,long st,double gl,double gr){
  for(long i=0;i<n;i++){long w=wrap(st+i,N);L[w]+=s[i]*gl;R[w]+=s[i]*gr;}}
