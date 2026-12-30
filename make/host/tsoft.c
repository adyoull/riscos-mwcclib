/* Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE). */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include <sys/mman.h>
#include "syms_soft.h"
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
 char*core=ld("soft"),*misc=ld("misc"),*trig=ld("trig"),*ex=ld("exp"),*spec=ld("spec"),*dec=ld("dec");
 /* the errno hook: 'mov pc, lr' there (r0,r1 kept) */
 *(uint32_t*)(misc+misc_imp)=0xE1A0F00E;*(uint32_t*)(trig+trig_imp)=0xE1A0F00E;*(uint32_t*)(ex+exp_imp)=0xE1A0F00E;
 for(char*q[]={core,misc,trig,ex,spec,dec},**p=q;p<q+6;p++)__builtin___clear_cache(*p,*p+(1<<20));
 double v[]={0.0,-0.0,1,-1,INFINITY,-INFINITY,NAN,5e-324,1e308,-1e308,2147483648.0,4294967295.0,0.5,1.5,2.5,-2.5,9007199254740993.0,9.3e18,-9.3e18,1.9e19};int nv=sizeof v/8;
#define DD(n,op) {SF D(*f)(D,D)=(void*)(core+core_##n);double r=us(f(sw(a),sw(b))),w=op;CK(#n,ud(r,w)==0,"%a %a -> %a not %a",a,b,r,w);}
#define FF(n,op) {SF uint32_t(*f)(uint32_t,uint32_t)=(void*)(core+core_##n);float x=a,y=b,r=uf(f(fu(x),fu(y))),w=op;CK(#n,ud(r,w)==0,"%a %a -> %a not %a",x,y,r,w);}
#define CC(n,op) {SF int(*f)(D,D)=(void*)(core+core__d##n);SF int(*g)(uint32_t,uint32_t)=(void*)(core+core__f##n);CK("_d" #n,f(sw(a),sw(b))==(a op b),"%a %a",a,b);CK("_f" #n,g(fu(a),fu(b))==((float)a op (float)b),"%a %a",a,b);}
 for(int i=0;i<3000000;i++){double a=i<nv*nv?v[i/nv]:i&1?rnd():sm(1e6),b=i<nv*nv?v[i%nv]:i&2?rnd():sm(1e6);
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
return bad!=0;}
