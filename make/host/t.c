/* Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE). */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include <sys/mman.h>
#include "syms.h"
#define SF __attribute__((pcs("aapcs")))
typedef uint64_t D;
static D sw(double d){union{uint32_t w[2];double d;}u;u.d=d;return((D)u.w[0]<<32)|u.w[1];}
static double us(D a){union{uint32_t w[2];double d;}u;u.w[0]=a>>32;u.w[1]=a;return u.d;}
static float uf(uint32_t a){union{uint32_t w;float f;}u;u.w=a;return u.f;}
static uint32_t fu(float a){union{uint32_t w;float f;}u;u.f=a;return u.w;}
static char*ld(const char*n){char p[99];sprintf(p,"build/%s_0.elf.bin",n);FILE*f=fopen(p,"rb");char*m=mmap(0,1<<20,7,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);fread(m,1,1<<20,f);fclose(f);return m;}
static double rnd(void){double d;do{D r=((D)rand()<<42)^((D)rand()<<21)^rand();d=us(r);}while(d!=d);return d;}
static double sm(double s){return ((double)rand()/RAND_MAX-0.5)*2*s;}
static int64_t ord(double d){union{double d;int64_t i;}u;u.d=d;return u.i<0?INT64_MIN-u.i:u.i;}
static int32_t ordf(float d){union{float d;int32_t i;}u;u.d=d;return u.i<0?INT32_MIN-u.i:u.i;}
int bad;
static int64_t ud(double a,double b){if(a!=a||b!=b)return (a!=a)==(b!=b)?0:1ll<<60;int64_t x=ord(a)-ord(b);return x<0?-x:x;}
#define CK(name,cond,...) do{ if(!(cond)){ if(bad++<30){printf("BAD %s: ",name);printf(__VA_ARGS__);puts("");} } }while(0)
int main(){
 char*core=ld("core"),*misc=ld("misc"),*trig=ld("trig"),*ex=ld("exp"),*spec=ld("spec"),*dec=ld("dec");
 /* the errno hook: 'mov pc, lr' there (r0,r1 kept) */
 *(uint32_t*)(misc+misc_imp)=0xE1A0F00E;*(uint32_t*)(trig+trig_imp)=0xE1A0F00E;*(uint32_t*)(ex+exp_imp)=0xE1A0F00E;
 for(char*q[]={core,misc,trig,ex,spec,dec},**p=q;p<q+6;p++)__builtin___clear_cache(*p,*p+(1<<20));
 double v[]={0.0,-0.0,1,-1,INFINITY,-INFINITY,NAN,5e-324,1e308,-1e308,2147483648.0,4294967295.0,0.5,1.5,2.5,-2.5,9007199254740993.0,9.3e18,-9.3e18,1.9e19};int nv=sizeof v/8;
#define DD(n,op) {SF D(*f)(D,D)=(void*)(core+core_##n);double r=us(f(sw(a),sw(b))),w=op;CK(#n,ud(r,w)==0,"%a %a -> %a not %a",a,b,r,w);}
#define FF(n,op) {SF uint32_t(*f)(uint32_t,uint32_t)=(void*)(core+core_##n);float x=a,y=b,r=uf(f(fu(x),fu(y))),w=op;CK(#n,ud(r,w)==0,"%a %a -> %a not %a",x,y,r,w);}
#define CC(n,op) {SF int(*f)(D,D)=(void*)(core+core__d##n);SF int(*g)(uint32_t,uint32_t)=(void*)(core+core__f##n);CK("_d" #n,f(sw(a),sw(b))==(a op b),"%a %a",a,b);CK("_f" #n,g(fu(a),fu(b))==((float)a op (float)b),"%a %a",a,b);}
 for(int i=0;i<300000;i++){double a=i<nv*nv?v[i/nv]:i&1?rnd():sm(1e6),b=i<nv*nv?v[i%nv]:i&2?rnd():sm(1e6);
  DD(_dadd,a+b)DD(_dsub,a-b)DD(_drsb,b-a)DD(_dmul,a*b)DD(_ddiv,a/b)DD(_drdiv,b/a)
  FF(_fadd,x+y)FF(_fsub,x-y)FF(_frsb,y-x)FF(_fmul,x*y)FF(_fdiv,x/y)FF(_frdiv,y/x)
  CC(eq,==)CC(neq,!=)CC(gr,>)CC(geq,>=)CC(ls,<)CC(leq,<=)
  int64_t s=((int64_t)rand()<<40^(int64_t)rand()<<20^rand())>>(rand()%64);if(rand()&1)s=-s;if(i<64)s=1ll<<i;else if(i<128)s=~(1ll<<(i-64));uint64_t uu=s;
  {SF D(*f)(int64_t)=(void*)(core+core__ll_sto_d);CK("sto_d",us(f(s))==(double)s,"%lld",(long long)s);}
  {SF D(*f)(uint64_t)=(void*)(core+core__ll_uto_d);CK("uto_d",us(f(uu))==(double)uu,"%llu",(long long)uu);}
  {SF uint32_t(*f)(int64_t)=(void*)(core+core__ll_sto_f);CK("sto_f",uf(f(s))==(float)s,"%lld %a",(long long)s,uf(f(s)));}
  {SF uint32_t(*f)(uint64_t)=(void*)(core+core__ll_uto_f);CK("uto_f",uf(f(uu))==(float)uu,"%llu",(long long)uu);}
  double c=i<nv?v[i]:ldexp(sm(1),rand()%70);float cf=c;
  {SF int64_t(*f)(D)=(void*)(core+core__ll_sfrom_d);if(fabs(c)<9.2e18)CK("sfrom_d",f(sw(c))==(int64_t)c,"%a %llx",c,(long long)f(sw(c)));}
  {SF int64_t(*f)(uint32_t)=(void*)(core+core__ll_sfrom_f);if(fabs(c)<9.2e18)CK("sfrom_f",f(fu(cf))==(int64_t)cf,"%a",cf);}
  if(c>=0&&c<1.8e19){SF uint64_t(*f)(D)=(void*)(core+core__ll_ufrom_d);CK("ufrom_d",f(sw(c))==(uint64_t)c,"%a",c);}
  if(fabs(c)<2e9){SF int(*f)(D)=(void*)(core+core__dfix);CK("dfix",f(sw(c))==(int)c,"%a",c);}
  if(c>=0&&c<4e9){SF unsigned(*f)(D)=(void*)(core+core__dfixu);CK("dfixu",f(sw(c))==(unsigned)c,"%a",c);}
  {SF D(*f)(int)=(void*)(core+core__dflt);CK("dflt",us(f((int)s))==(int)s,"%d",(int)s);} {SF D(*f)(unsigned)=(void*)(core+core__dfltu);CK("dfltu",us(f(s))==(unsigned)s,"%u",(unsigned)s);}
  {SF uint32_t(*f)(D)=(void*)(core+core__d2f);CK("d2f",ud(uf(f(sw(a))),(float)a)==0,"%a",a);} {SF D(*f)(uint32_t)=(void*)(core+core__f2d);CK("f2d",ud(us(f(fu(a))),(float)a)==0,"%a",a);}
 }
 printf("core done, bad %d\n",bad);
#define M1(g,n,lim,gen) {SF D(*f)(D)=(void*)(g+g##_##n);int64_t mx=0;double wa=0;for(int i=0;i<100000;i++){double a=i<nv?v[i]:gen;double r=us(f(sw(a))),w=n(a);int64_t u=ud(r,w);if(u>mx){mx=u;wa=a;}}printf("%-10s max ulp from glibc %lld at %.17g\n",#n,(long long)mx,wa);if(mx>lim)bad++,puts("BAD");}
#define M1f(g,n,lim,gen) {SF uint32_t(*f)(D)=(void*)(g+g##_##n);int64_t mx=0;double wa=0;for(int i=0;i<100000;i++){float a=i<nv?v[i]:gen;float r=uf(f(sw(a))),w=n(a);int64_t u=(r!=r||w!=w)?((r!=r)==(w!=w)?0:1<<30):llabs((int64_t)ordf(r)-ordf(w));if(u>mx){mx=u;wa=a;}}printf("%-10s max ulp from glibc %lld at %.9g\n",#n,(long long)mx,wa);if(mx>lim)bad++,puts("BAD");}
#define M2(g,n,lim,ga,gb) {SF D(*f)(D,D)=(void*)(g+g##_##n);int64_t mx=0;double wa=0,wb=0;for(int i=0;i<100000;i++){double a=i<nv*nv?v[i/nv]:ga,b=i<nv*nv?v[i%nv]:gb;double r=us(f(sw(a),sw(b))),w=n(a,b);int64_t u=ud(r,w);if(u>mx){mx=u;wa=a;wb=b;}}printf("%-10s max ulp from glibc %lld at %.17g %.17g\n",#n,(long long)mx,wa,wb);if(mx>lim)bad++,puts("BAD");}
#define exp_ ex
 {char*exp=ex;(void)exp;
#undef M1x
#define M1x(n,lim,gen) {SF D(*f)(D)=(void*)(ex+exp_##n);int64_t mx=0;double wa=0;for(int i=0;i<100000;i++){double a=i<nv?v[i]:gen;double r=us(f(sw(a))),w=n(a);int64_t u=ud(r,w);if(u>mx){mx=u;wa=a;}}printf("%-10s max ulp from glibc %lld at %.17g\n",#n,(long long)mx,wa);if(mx>lim)bad++,puts("BAD");}
#define M1xf(n,lim,gen) {SF uint32_t(*f)(D)=(void*)(ex+exp_##n);int64_t mx=0;double wa=0;for(int i=0;i<100000;i++){float a=i<nv?v[i]:gen;float r=uf(f(sw(a))),w=n(a);int64_t u=(r!=r||w!=w)?((r!=r)==(w!=w)?0:1<<30):llabs((int64_t)ordf(r)-ordf(w));if(u>mx){mx=u;wa=a;}}printf("%-10s max ulp from glibc %lld at %.9g\n",#n,(long long)mx,wa);if(mx>lim)bad++,puts("BAD");}
 }
 M1(misc,sqrt,0,rnd()) M1(misc,floor,0,sm(1e5)) M1(misc,ceil,0,sm(1e5)) M1(misc,trunc,0,sm(1e5)) M1(misc,rint,0,sm(1e5)) M1(misc,round,0,sm(1e5)) M1(misc,fabs,0,rnd()) M1(misc,cbrt,4,rnd()) M1(misc,logb,0,rnd())
 M1f(misc,sqrtf,0,fabs(sm(1e9))) M1f(misc,floorf,0,sm(1e4)) M1f(misc,rintf,0,sm(1e4)) M1f(misc,roundf,0,sm(1e4)) M1f(misc,cbrtf,1,sm(1e9))
 M2(misc,fmod,0,rnd(),rnd()) M2(misc,remainder,0,rnd(),rnd()) M2(misc,fmax,0,rnd(),rnd()) M2(misc,fmin,0,rnd(),rnd()) M2(misc,fdim,0,sm(10),sm(10)) M2(misc,hypot,1,sm(1e3),sm(1e3)) M2(misc,nextafter,0,rnd(),rnd()) M2(misc,copysign,0,rnd(),rnd())
 M1(trig,sin,1,i&1?sm(100):rnd()) M1(trig,cos,1,i&1?sm(100):rnd()) M1(trig,tan,1,i&1?sm(100):rnd()) M1(trig,asin,1,sm(1)) M1(trig,acos,1,sm(1)) M1(trig,atan,1,sm(50)) M2(trig,atan2,1,sm(50),sm(50))
 M1f(trig,sinf,1,sm(100)) M1f(trig,cosf,1,sm(100)) M1f(trig,tanf,1,sm(100)) M1f(trig,atanf,1,sm(100)) M1f(trig,asinf,1,sm(1)) M1f(trig,acosf,1,sm(1))
 M1x(exp,1,sm(745)) M1x(exp2,1,sm(1070)) M1x(expm1,1,sm(5)) M1x(log,1,fabs(rnd())) M1x(log2,1,fabs(rnd())) M1x(log10,2,fabs(rnd())) M1x(log1p,1,sm(1)) M1x(sinh,2,sm(700)) M1x(cosh,2,sm(700)) M1x(tanh,3,sm(5)) M1x(asinh,2,sm(100)) M1x(acosh,2,1+fabs(sm(100))) M1x(atanh,2,sm(1))
 M1xf(expf,1,sm(88)) M1xf(logf,1,fabs(sm(1e6))) M1xf(log10f,2,fabs(sm(1e6))) M1xf(log2f,1,fabs(sm(1e6))) M1xf(sinhf,2,sm(80)) M1xf(coshf,2,sm(80)) M1xf(tanhf,2,sm(5)) M1xf(exp2f,1,sm(120))
 {
#define pow_(a,b) pow(a,b)
  SF D(*f)(D,D)=(void*)(ex+exp_pow);int64_t mx=0;double wa=0,wb=0;for(int i=0;i<100000;i++){double a=i<nv*nv?v[i/nv]:fabs(sm(100)),b=i<nv*nv?v[i%nv]:sm(150);int64_t u=ud(us(f(sw(a),sw(b))),pow(a,b));if(u>mx)mx=u,wa=a,wb=b;}printf("pow max ulp %lld at %.17g %.17g\n",(long long)mx,wa,wb);if(mx>1)bad++;}
 M1(spec,erf,1,sm(6)) M1(spec,erfc,3,sm(27)) M1(spec,tgamma,20,sm(170)) M1(spec,lgamma,1ll<<62,sm(100))
 {SF D(*f)(D,D,D)=(void*)(misc+misc_fma);for(int i=0;i<200000;i++){double a=i&1?rnd():sm(9),b=i&1?rnd():sm(9),c=i&2?rnd():-a*b;CK("fma",ud(us(f(sw(a),sw(b),sw(c))),fma(a,b,c))==0,"%a %a %a -> %a not %a",a,b,c,us(f(sw(a),sw(b),sw(c))),fma(a,b,c));}}
 {SF uint32_t(*f)(D,D,D)=(void*)(misc+misc_fmaf);for(int i=0;i<200000;i++){float a=sm(9),b=sm(9),c=i&1?-a*b:sm(1e-5);CK("fmaf",uf(f(sw(a),sw(b),sw(c)))==fmaf(a,b,c),"%a %a %a",a,b,c);}}
 {SF D(*f)(D,uint32_t*)=(void*)(misc+misc_modf);SF D(*g)(D,int*)=(void*)(misc+misc_frexp);SF D(*h)(D,int)=(void*)(misc+misc_ldexp);SF int(*l)(D)=(void*)(misc+misc_lrint);SF int64_t(*ll)(D)=(void*)(misc+misc_llrint);SF int(*lr)(D)=(void*)(misc+misc_lround);SF int(*fc)(D)=(void*)(misc+misc___fpclassifyd);
  for(int i=0;i<200000;i++){double a=i<nv?v[i]:i&1?rnd():sm(1e6),w;uint32_t p[2];double r=us(f(sw(a),p)),rr=modf(a,&w);union{uint32_t q[2];double d;}u;u.q[1]=p[0];u.q[0]=p[1];CK("modf",!ud(r,rr)&&!ud(u.d,w),"%a",a);
   int e=0,e2=0;r=us(g(sw(a),&e));rr=frexp(a,&e2);CK("frexp",!ud(r,rr)&&e==e2,"%a %d %d",a,e,e2);int n=rand()%2200-1100;CK("ldexp",!ud(us(h(sw(a),n)),ldexp(a,n)),"%a %d",a,n);
   if(fabs(a)<2e9){CK("lrint",l(sw(a))==lrint(a),"%a",a);CK("lround",lr(sw(a))==lround(a),"%a",a);} double z=ldexp(sm(1),rand()%63);CK("llrint",ll(sw(z))==llrint(z),"%a",z);
   int k=fpclassify(a),kk=fc(sw(a));CK("fpclassify",kk==(k==FP_ZERO?0:k==FP_SUBNORMAL?1:k==FP_NORMAL?2:k==FP_INFINITE?3:4),"%a",a);}}
 printf("maths done, bad %d\n",bad);
 printf("ALL done, bad %d\n",bad);return bad!=0;}
