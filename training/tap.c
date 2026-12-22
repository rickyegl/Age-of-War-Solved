#include "pol.h"
#include <pthread.h>
typedef struct{int tj,pat[5],np,T,J,spn,buytap,wave;double cash;}A;
#define NA 20000
static double P[NP];static A as[NA];static double sc[NA],wr[NA],tm[NA];static int nx,NN,NS=8,MF=60000;static pthread_mutex_t m=PTHREAD_MUTEX_INITIALIZER;
static void run(A*a,int seed,G*o,int vb){G g;PS s;memset(&s,0,sizeof s);init(&g,seed,3);int ph=0,cd=0,ip=0,tc=0,tn=9,taps=0,f0=0,saving=0;
 while(!g.over&&g.fr<MF){
  if(!ph){if(g.xp>=EV[a->tj-1]&&g.cash>=a->cash&&g.fr%5==0){ph=1;cd=0;f0=g.fr;}
   else{ // once xp is enough, stop optional spending: only defend
    policy(&g,&s,P);}}
  if(ph){int q=0;for(int i=0;i<5;i++)if(g.tray[i])q++;int in=0,ne=0,me=0;double near=1e9,fx=0;for(int i=0;i<g.nu;i++)if(g.u[i].side==2){ne++;double x=g.u[i].x;if(x>190&&x<(g.tech==4?800:720))in++;if(x<near)near=x;}else{me++;if(g.u[i].x>fx)fx=g.u[i].x;}
   int contact=me&&((ne&&near-fx<230)||fx>640);
   if(contact){if(++tc>=tn){a_tap(&g,6+ri(&g,5));taps++;tc=0;tn=a->T-a->J+ri(&g,2*a->J+1);}}else tc=0;
   if(cd>0)cd--;else{
    if(g.tech<a->tj){a_evolve(&g);cd=20;}
    else if(g.sptimer==2000&&(g.tech==3?ne>1&&me>2:in>=a->spn)){a_special(&g);cd=15;}
    else{int u=(g.tech-1)*3+a->pat[ip%a->np];
     if(!contact&&(q==5||(q&&g.cash<U[u].cost))){a_pause(&g);cd=25;}
     else if((!contact||a->buytap)&&q<5){if(g.cash>=U[u].cost*(saving?a->wave:1)){saving=0;a_unit(&g,u);ip++;cd=contact?30:10;}else{saving=1;if(!me&&near<430)for(int k=2;k>=1;k--)if(g.cash>=U[(g.tech-1)*3+k].cost){a_unit(&g,(g.tech-1)*3+k);cd=10;break;}}}}}
   if(vb&&g.fr%250==0)printf("t%d T%d/E%d(%d) cash %.0f xp %.0f base %.0f/%.0f me%d front %.0f en%d near %.0f taps %d\n",g.fr,g.tech,g.etech,g.ttimer,g.cash,g.xp,g.bh[1],g.bh[2],me,fx,ne,near,taps);}
  step(&g);}
 if(vb)printf("attack from %d end %d over %d taps %d\n",f0,g.fr,g.over,taps);*o=g;}
static void ev(int j){double w=0,s=0,t=0;for(int q=0;q<NS;q++){G g;run(&as[j],50+q,&g,0);if(g.over==1){w++;t+=g.fr;s+=2-g.fr/60000.;}else s+=.5*(1-g.bh[2]/g.bm[2]);if(q==2&&s<.1&&NS<20){s=s*NS/3;break;}}sc[j]=s/NS;wr[j]=w/NS;tm[j]=w?t/w:0;}
static void*wk(void*z){for(;;){pthread_mutex_lock(&m);int j=nx++;pthread_mutex_unlock(&m);if(j>=NN)return 0;ev(j);}}
static void par(int n){NN=n;nx=0;pthread_t t[2];for(int i=0;i<2;i++)pthread_create(&t[i],0,wk,0);for(int i=0;i<2;i++)pthread_join(t[i],0);}
static void pr(A*a,int j){printf("sc %.2f win %.2f t %.0f | tj%d cash%.0f T%d J%d spn%d buytap%d wave%d pat ",sc[j],wr[j],tm[j],a->tj,a->cash,a->T,a->J,a->spn,a->buytap,a->wave);for(int i=0;i<a->np;i++)printf("%d",a->pat[i]);puts("");}
static int cmp(const void*x,const void*y){double d=sc[*(int*)y]-sc[*(int*)x];return d>0?1:d<0?-1:0;}
#ifndef LIB
int main(int c,char**v){FILE*f=fopen(v[1],"r");for(int i=0;i<NP;i++)fscanf(f,"%lf",&P[i]);int n=atoi(v[2]);G r;init(&r,atoi(v[3]),3);
 for(int j=0;j<n;j++){A*a=&as[j];a->tj=2+ri(&r,4);double b[6]={0,0,400,2500,12000,40000};a->cash=b[a->tj]*exp(3*rnd(&r)-1.5);a->np=1+ri(&r,4);for(int i=0;i<a->np;i++)a->pat[i]=1+ri(&r,3);if(ri(&r,3)==0){a->np=1;a->pat[0]=2;}a->T=a->tj>=4?7+ri(&r,5):8+ri(&r,14);a->J=ri(&r,3);a->spn=1+ri(&r,5);a->buytap=ri(&r,2);a->wave=1+ri(&r,8);}
 par(n);static int id[NA];for(int i=0;i<n;i++)id[i]=i;qsort(id,n,4,cmp);for(int i=0;i<16&&i<n;i++)pr(&as[id[i]],id[i]);
 for(int e=2;e<6;e++){int k=0;puts("");for(int i=0;i<n&&k<5;i++)if(as[id[i]].tj==e){k++;pr(&as[id[i]],id[i]);}}
 G g;run(&as[id[0]],50,&g,1);}
#endif
