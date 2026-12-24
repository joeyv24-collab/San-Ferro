#include <math.h>
/* time-varying TPT state variable filter. mode 0 lp 1 bp(unity peak) 2 hp */
void svf(const double*x,double*y,int n,const double*fc,const double*q,int mode,double sr){
 double a=0,b=0; for(int i=0;i<n;i++){ double f=fc[i]; if(f>sr*0.46)f=sr*0.46; double g=tan(M_PI*f/sr),k=1.0/q[i];
 double d=1.0/(1.0+g*(g+k)); double v3=x[i]-b; double v1=d*(a+g*v3); double v2=b+g*v1; a=2*v1-a; b=2*v2-b;
 y[i]= mode==0?v2: mode==1? k*v1 : x[i]-k*v1-v2; } }
