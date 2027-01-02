// A throat: a pulse, five resonances that move, and a hiss. voice.py works out what it should be saying.
#include <math.h>
#include <stdlib.h>
#define SR 64000.0
#define PI 3.14159265358979323846
enum{F0,AV,AH,AF,F1,F2,F3,F4,F5,NZ,FC,FB,HF,OQ,NP};   // one row of these every hop: pitch, voice, breath, hiss, the resonances, nose, where the hiss sits and how wide, how much of it is up top, how open the throat is
typedef unsigned int u32; static inline double rnd(u32*s){*s=*s*1664525u+1013904223u;return ((*s>>8)&0xffffff)/8388608.0-1.0;}
typedef struct{double y1,y2;} R2;
static inline double res(R2*r,double x,double f,double bw){double c=-exp(-2*PI*bw/SR),b=2*exp(-PI*bw/SR)*cos(2*PI*f/SR),a=1-b-c,y=a*x+b*r->y1+c*r->y2;r->y2=r->y1;r->y1=y;return y;}
typedef struct{double x1,x2;} Z2;
static inline double anti(Z2*r,double x,double f,double bw){double c=-exp(-2*PI*bw/SR),b=2*exp(-PI*bw/SR)*cos(2*PI*f/SR),a=1-b-c,y=(x-b*r->x1-c*r->x2)/a;r->x2=r->x1;r->x1=x;return y;}
void voice(float*o,long n,const float*p,long nf,long hop,double seed,double tilt){
  u32 s=(u32)(seed*977+5); R2 r[5]={{0}},np={0},h1={0},h2={0}; Z2 nz={0}; double ph=0,lp=0,lp2=0,pr=0,hpx=0,hpy=0,dcx=0,dcy=0;
  double tk=exp(-2*PI*tilt/SR);
  for(long i=0;i<n;i++){ long k=i/hop; if(k>=nf-1)break; double q=(i%hop)/(double)hop,v[NP]; for(int j=0;j<NP;j++)v[j]=p[k*NP+j]*(1-q)+p[(k+1)*NP+j]*q;
    double dt=v[F0]/SR; ph+=dt; if(ph>=1)ph-=1; double oq=v[OQ],g=0; if(ph<oq){double u=ph/oq; g=u*u*(3-2*u)*(1-u)*4;}   // the flow: opens gently, shuts hard
    double d=(g-pr)/ (dt>1e-9?dt:1e-9)*0.16; pr=g; lp=d*(1-tk)+lp*tk; double w=rnd(&s), src=lp*v[AV]+w*(0.05*v[AV]*(ph<oq?1:0.25)+0.32*v[AH]);
    double x=src; if(v[NZ]>0.01){double a=res(&np,x,270,90); a=anti(&nz,a,270+v[NZ]*260,110); x=a;} else {res(&np,x,270,90);anti(&nz,x,270,110);}
    double b1=60+v[F1]*0.05+120*v[AH]+60*v[NZ]; x=res(&r[0],x,v[F1],b1); x=res(&r[1],x,v[F2],70+v[F2]*0.022+60*v[NZ]); x=res(&r[2],x,v[F3],110+v[F3]*0.02); x=res(&r[3],x,v[F4],230); x=res(&r[4],x,v[F5],320);
    double f=rnd(&s); double a=res(&h1,f,v[FC],v[FB])*sqrt(v[FC]/v[FB])*0.55; double hx=f-hpx; hpx=f; hpy=hpy*0.55+hx*0.45; a+=hpy*v[HF]; a*=v[AF];
    double y=x+a*0.9; dcy=y-dcx+0.9975*dcy; dcx=y; o[i]=(float)dcy; (void)lp2;(void)h2; }
}
