#include <math.h>
#include <string.h>
// TPT state variable filter with per-sample cutoff and Q. mode 0 lp 1 bp(unity peak) 2 hp
void svf(const double*x,double*y,int n,const double*fc,const double*q,int mode,double sr){
  double a=0,b=0;for(int i=0;i<n;i++){double f=fc[i];if(f>sr*0.45)f=sr*0.45;if(f<10)f=10;
  double g=tan(M_PI*f/sr),k=1/q[i],d=1/(1+g*(g+k));double hp=(x[i]-(g+k)*a-b)*d;double v1=g*hp,bp=v1+a;a=bp+v1;double v2=g*bp,lp=v2+b;b=lp+v2;
  y[i]=mode==0?lp:mode==1?bp*k:hp;}}
// add damped sine modes at an offset
void modes(double*y,int n,int st,int m,const double*f,const double*tau,const double*amp,const double*ph,double bend,double bendt,double sr){
  for(int k=0;k<m;k++){double w=2*M_PI*f[k]/sr,d=exp(-1/(tau[k]*sr)),e=amp[k],p=ph[k];int len=(int)(tau[k]*sr*7.5);double b=bend,bd=exp(-1/(bendt*sr));
  if(bend==0){double c=cos(w),s=sin(w),re=cos(p)*e,im=sin(p)*e;c*=d;s*=d;for(int i=st<0?0:st;i<n&&i-st<len;i++){y[i]+=im;double r=re*c-im*s;im=re*s+im*c;re=r;}}
  else for(int i=st<0?0:st;i<n&&i-st<len;i++){y[i]+=e*sin(p);p+=w*(1+b);b*=bd;e*=d;}}}
static double blep(double t,double dt){if(t<dt){t/=dt;return t+t-t*t-1;}if(t>1-dt){t=(t-1)/dt;return t*t+t+t+1;}return 0;}
// polyblep saw / pulse, per-sample frequency
void osc(double*y,int n,const double*f,double ph,double pw,int kind,double sr){double p=ph-floor(ph);
  for(int i=0;i<n;i++){double dt=f[i]/sr;if(kind==0)y[i]=2*p-1-blep(p,dt);
   else{double q=p+1-pw;q-=floor(q);y[i]=(2*p-1-blep(p,dt))-(2*q-1-blep(q,dt));}
   p+=dt;if(p>=1)p-=1;}}
// Karplus-Strong string with fractional delay, one-pole damping
void ks(const double*x,double*y,int n,double del,double fb,double damp){static double b[1<<14];memset(b,0,sizeof b);int M=(1<<14)-1;double z=0;
  int D=(int)del;double fr=del-D;for(int i=0;i<n;i++){double o=b[(i-D)&M]*(1-fr)+b[(i-D-1)&M]*fr;z=o*(1-damp)+z*damp;y[i]=x[i]+fb*z;b[i&M]=y[i];}}
