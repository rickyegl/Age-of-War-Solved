#include "sim.h"
#include <pthread.h>
// human-readable plan: Stone Age wall -> jump to Modern -> infantry + space tapping
typedef struct{int pat[4],np;int cap[5];int dist;int sp;int egg0;double r2,r3,r4;double jump;int wave;int T,J;int buytap;int spots;int dtap;int minarmy;int R,rc;double t5,tb;int Td;int fk,ft,tm;int late;}H;
typedef struct{int f0,taps,mx,nb;}I;
static int MF=46000;
static void run(const H*h,uint64_t seed,G*o,I*inf,int vb){G g;init(&g,seed,3);int ph=0,cd=0,ip=0,jp=0,tc=0,tn=8,saving=0;memset(inf,0,sizeof*inf);
 while(!g.over&&g.fr<MF){
  int q=0;for(int i=0;i<5;i++)if(g.tray[i])q++;int in=0,ne=0,me=0;double near=1e9,fx=0;int ntype=0;for(int i=0;i<g.nu;i++)if(g.u[i].side==2){ne++;double x=g.u[i].x;if(x>190&&x<(g.tech==4?800:g.tech==5?730:700))in++;if(x<near){near=x;ntype=g.u[i].id;}}else{me++;if(g.u[i].x>fx)fx=g.u[i].x;}
  if(me>inf->mx)inf->mx=me;
  if(!ph&&g.xp>=EV[3]&&(g.cash>=h->jump||(h->late&&g.etech>=4&&(g.etech>4||g.ttimer>=h->late)))&&cd==0){ph=1;inf->f0=g.fr;}
  if(!ph){if(h->dtap>=0&&ne&&near<240&&me+q<=h->dtap){if(++tc>=tn){a_tap(&g,6+ri(&g,5));inf->taps++;tc=0;tn=h->T-h->J+ri(&g,2*h->J+1);}}else tc=0;if(cd>0)cd--;else if(g.fr%5==0){
    int e=g.etech;
    if(g.sptimer==2000&&(in>=h->sp||(ne&&near<230&&in>=2))){a_special(&g);cd=15;}
    else if(h->egg0&&!g.tu[1][1].id&&g.cash>=200&&g.fr>40){a_turret(&g,1,2);cd=80;}
    else if(g.addons==0&&h->spots>1&&g.cash>=1200+h->r2){a_addon(&g);cd=20;}
    else if(g.addons==1&&h->spots>2&&g.cash>=3200+h->r3){a_addon(&g);cd=20;}
    else if(g.addons==2&&h->spots>3&&g.cash>=7700+h->r4){a_addon(&g);cd=20;}
    else{int d=0;for(int k=2;k<=g.addons+1;k++)if(!g.tu[1][k].id&&g.cash>=200){a_turret(&g,k,2);cd=80;d=1;break;}
     int u=h->pat[ip%h->np];if(!d&&ne&&(near<h->dist||me+q<h->minarmy)&&me+q<h->cap[e-1]&&q<5){if(g.cash>=U[u].cost&&(!h->egg0||g.tu[1][1].id||near<330||g.cash>=200+U[u].cost)){a_unit(&g,u);ip++;cd=10;}}}}
  }else{
   int contact=(me&&((ne&&near-fx<230)||fx>640))||(ne&&near<240);
   int uid=g.tech==5?14:(h->fk&&inf->nb%h->fk==0)?h->ft:11;int uc=U[uid].cost;int refill=me<=h->R&&(g.cash>=(double)uc*h->rc||(q&&q<5&&g.cash>=uc)||q==5);if(refill&&(q==5||g.cash<uc)&&cd==0){a_pause(&g);cd=12;}else if(contact&&!refill&&(!h->tm||ntype!=11||h->tm==2&&me<4)){if(++tc>=tn){a_tap(&g,6+ri(&g,5));inf->taps++;tc=0;tn=(h->Td&&near<240&&!(me>2))?h->Td+ri(&g,2):h->T-h->J+ri(&g,2*h->J+1);}}else tc=0;
   if(cd>0)cd--;else{int tid=g.tech==5?14:12,ws=0;if(g.tech>=4&&g.cash>=h->tb+T[tid].cost){for(int k=1;k<=g.addons+1;k++)if(g.tu[1][k].id<=3){ws=k;break;}if(!ws&&g.addons<3&&g.cash>=h->tb+T[tid].cost+7500){a_addon(&g);cd=20;ws=-1;}}
    if(ws>0){if(g.tu[1][ws].id)a_sell(&g,ws);a_turret(&g,ws,tid);cd=100;}else if(ws<0){}else if(g.tech<4||(g.tech==4&&g.etech==5&&g.xp>=EV[4]&&g.cash>=h->t5)){a_evolve(&g);cd=25;}
    else if(g.sptimer==2000&&in>=2){a_special(&g);cd=15;}
    else if(!contact&&(q==5||(q&&g.cash<uc))){a_pause(&g);cd=25;}
    else if((!contact||refill)&&q<5){if(g.cash>=uc*(saving?h->wave:1)){saving=0;a_unit(&g,uid);inf->nb++;cd=10;}else{saving=1;if(!me&&near<430){int z=g.tech==5?13:10;if(g.cash>=U[z].cost){a_unit(&g,z);cd=10;}}}}}}
  if(vb&&g.fr%1000==0)printf("t%d (%.1fmin) T%d/E%d cash %.0f xp %.0f base %.0f/%.0f me%d en%d tur %d %d %d %d ph%d taps %d\n",g.fr,g.fr/2400.,g.tech,g.etech,g.cash,g.xp,g.bh[1],g.bh[2],me,ne,g.tu[1][1].id,g.tu[1][2].id,g.tu[1][3].id,g.tu[1][4].id,ph,inf->taps);
  step(&g);}
 *o=g;}
#define NA 60000
static H hs[NA];static double sc[NA],wr[NA],tm[NA],tp[NA];static int nx,NN,NS=8;static uint64_t SB=100;static pthread_mutex_t m=PTHREAD_MUTEX_INITIALIZER;static int lst[NA];
static void ev(int j){double w=0,s=0,t=0,tt=0;for(int q=0;q<NS;q++){G g;I i;run(&hs[j],SB+q,&g,&i,0);if(g.over==1){w++;t+=g.fr;tt+=i.taps;s+=2-g.fr/150000.-i.taps/10000.;}else s+=.2*fmin(1,g.xp/45000);if(q==3&&s<1.2&&NS<=12){s=s*NS/4;break;}}sc[j]=s/NS;wr[j]=w/NS;tm[j]=w?t/w:0;tp[j]=w?tt/w:0;}
static void*wk(void*z){for(;;){pthread_mutex_lock(&m);int j=nx++;pthread_mutex_unlock(&m);if(j>=NN)return 0;ev(lst[j]);}}
static void par(int n){NN=n;nx=0;pthread_t t[2];for(int i=0;i<2;i++)pthread_create(&t[i],0,wk,0);for(int i=0;i<2;i++)pthread_join(t[i],0);}
static void pr(int j){H*h=&hs[j];printf("sc %.3f win %.3f t %.0f taps %.0f | pat ",sc[j],wr[j],tm[j],tp[j]);for(int i=0;i<h->np;i++)printf("%d",h->pat[i]);printf(" cap %d/%d/%d/%d/%d dist %d min %d sp %d egg %d r2 %.0f r3 %.0f r4 %.0f spots %d jump %.0f wave %d T%d J%d dtap %d R%d rc%d t5 %.0f tb %.0f fk%d ft%d tm%d\n",h->cap[0],h->cap[1],h->cap[2],h->cap[3],h->cap[4],h->dist,h->minarmy,h->sp,h->egg0,h->r2,h->r3,h->r4,h->spots,h->jump,h->wave,h->T,h->J,h->dtap,h->R,h->rc,h->t5,h->tb,h->fk,h->ft,h->tm);}
static void rh(G*r,H*h){h->np=1+ri(r,4);for(int i=0;i<4;i++)h->pat[i]=1+(ri(r,8)==0?2:ri(r,2));int c=2+ri(r,7);for(int i=0;i<5;i++){h->cap[i]=c;c+=ri(r,6);}h->dist=250+ri(r,600);h->minarmy=ri(r,6);h->sp=2+ri(r,5);h->egg0=ri(r,8)!=0;h->r2=ri(r,2)?0:ri(r,600);h->r3=ri(r,2)?0:ri(r,1500);h->r4=ri(r,2)?0:ri(r,3000);h->spots=1+ri(r,4);h->jump=ri(r,2)?0:ri(r,20000);h->wave=1+ri(r,6);h->T=8;h->J=2;h->buytap=0;h->dtap=ri(r,3)-1;h->R=ri(r,14);h->rc=1+ri(r,5);h->t5=ri(r,5)?ri(r,30000):1e9;h->tb=ri(r,4)?ri(r,40000):1e9;h->Td=0;h->tb=1e9;h->T=9;h->J=2;h->fk=ri(r,2)?0:3+ri(r,5);h->ft=ri(r,2)?10:12;h->tm=ri(r,3);}
static void mut(G*r,const H*a,H*b){*b=*a;H z;rh(r,&z);int n=1+ri(r,3);while(n--)switch(ri(r,20)){case 0:memcpy(b->pat,z.pat,sizeof z.pat);b->np=z.np;break;case 1:case 2:{int i=ri(r,5);b->cap[i]+=ri(r,5)-2;if(b->cap[i]<1)b->cap[i]=1;}break;case 3:b->dist=ri(r,2)?z.dist:b->dist+ri(r,100)-50;break;case 4:b->minarmy=z.minarmy;break;case 5:b->sp=z.sp;break;case 6:b->r2=z.r2;break;case 7:b->r3=z.r3;break;case 8:b->r4=z.r4;break;case 9:b->spots=z.spots;break;case 10:b->jump=z.jump;break;case 11:b->wave=z.wave;break;case 12:b->dtap=z.dtap;break;case 13:case 14:b->R=z.R;break;case 15:b->rc=z.rc;break;case 16:b->t5=z.t5;break;case 17:b->fk=z.fk;b->ft=z.ft;break;case 18:b->tm=z.tm;break;case 19:b->t5=z.t5;b->jump=z.jump;break;}}
static int cmp(const void*x,const void*y){double d=sc[*(int*)y]-sc[*(int*)x];return d>0?1:d<0?-1:0;}
#ifndef LIB
int main(int c,char**v){G r;init(&r,atoi(v[1]),3);int n0=atoi(v[2]),gens=atoi(v[3]);static int id[NA];int n=n0;for(int i=0;i<n;i++){rh(&r,&hs[i]);lst[i]=id[i]=i;}par(n);qsort(id,n,4,cmp);for(int i=0;i<5;i++)pr(id[i]);
 for(int g=0;g<gens;g++){int E=20;H el[64];for(int i=0;i<E;i++)el[i]=hs[id[i]];NS=12;SB=1000+g*64;n=260;for(int i=0;i<n;i++){if(i<E)hs[i]=el[i];else mut(&r,&el[ri(&r,E)],&hs[i]);lst[i]=id[i]=i;}par(n);qsort(id,n,4,cmp);
  if(1){ // confirm top 50 with more seeds
   NS=100;SB=500000+g*200;for(int i=0;i<36;i++)lst[i]=id[i];par(36);qsort(id,36,4,cmp);}
  printf("-- gen %d\n",g);for(int i=0;i<2;i++)pr(id[i]);fflush(stdout);}
 for(int i=0;i<8;i++)lst[i]=id[i];NS=300;SB=9000000;par(8);puts("== fresh 300 seeds");for(int i=0;i<8;i++)pr(id[i]);FILE*f=fopen("best.bin","wb");qsort(id,8,4,cmp);fwrite(&hs[id[0]],sizeof(H),1,f);fclose(f);G g;I q;run(&hs[id[0]],123,&g,&q,1);}
#endif
