#include "../simulator/sim.h"
// parametric policy: 5 ages x K params, all roughly N(0,1)-scaled in normalised space
#define K 16
#define NP (5*K)
static inline double sg(double x){return 1/(1+exp(-x));}
typedef struct{int cd;int push;int bought[4];int log;} PS;
static int turval(int id){return id;}
static void policy(G*g,PS*s,const double*P){
 if(s->cd>0){s->cd--;return;} if(g->fr%5)return;
 const double*p=P+(g->tech-1)*K;int t=g->tech,b0=(t-1)*3;
 int inwin=0,ne=0,me=0;double near=999,val=0;for(int i=0;i<g->nu;i++){Un*u=&g->u[i];if(u->side==2){ne++;if(u->x<near)near=u->x;if(u->x>200&&u->x<690){inwin++;val+=U[u->id].cost;}}else me++;}
 int q=0;for(int i=0;i<5;i++)if(g->tray[i])q++;
 // special
 if(g->sptimer==2000){double need=1+3.2*sg(p[9]);if(t==3?(me>=2&&ne>=1):(inwin>=need||(near<60+400*sg(p[10])&&inwin>=1))){if(a_special(g)){s->cd=15;return;}}}
 // evolve
 static const double NC[6]={0,1000,5000,12000,60000,0};int el=t+(int)(4.99*sg(p[13]))-1;if(el>5)el=5;double c0=sg(p[11]);if(t<5&&g->xp>=EV[t]&&g->etech>=el&&g->cash>=(c0<.1?0:12*c0*c0*c0*NC[t])){if(a_evolve(g)){s->cd=20;s->push=0;return;}}
 // defence
 int du=b0+1+(int)(2.999*sg(p[4]));double dx=150+700*sg(p[5]);int dn=(int)(8*sg(p[6]));
 if(ne&&near<dx&&me+q<dn&&q<5){ if(g->cash>=U[du].cost){a_unit(g,du);s->cd=10;return;} for(int k=du-1;k>b0;k--)if(near<350&&me+q<1&&g->cash>=U[k].cost){a_unit(g,k);s->cd=10;return;}}
 // turrets
 double tw=p[7];int tt=tw<-1?0:b0+1+(int)(2.999*sg(tw));int slots=(int)(4.99*sg(p[8]));
 if(tt&&slots){int worst=0;for(int k=1;k<=slots&&k<=g->addons+1;k++){int id=g->tu[1][k].id;if(!id){worst=k;break;}if(id<tt&&(!worst||id<g->tu[1][worst].id))worst=k;}
  double f=1+3*sg(p[12]);
  if(worst){int id=g->tu[1][worst].id;double net=T[tt].cost-(id?T[id].cost/2.:0);if(g->cash>=net*f&&g->cash>=net){if(id){a_sell(g,worst);}a_turret(g,worst,tt);s->cd=id?120:80;return;}}
  else if(g->addons+1<slots){static const int c[3]={1000,3000,7500};if(g->cash>=(c[g->addons]+T[tt].cost)*f){a_addon(g);s->cd=20;return;}}
 }
 // push
 double w[3],sw=0;for(int i=0;i<3;i++){w[i]=exp(1.5*p[i]);sw+=w[i];}double av=0;for(int i=0;i<3;i++)av+=w[i]/sw*U[b0+1+i].cost;
 double thr=av*(1+14*sg(p[3]));thr=av*exp(4*sg(p[3]));if(g->cash>=thr&&(p[15]<0||g->sptimer>=1800||g->sptimer<400))s->push=1;if((t<3||p[14]<0)&&me+q>=3+(int)(17*sg(p[14]-1)))return;
 int cheapest=0;if(s->push){int bi=0;double bd=1e9;for(int i=0;i<3;i++)if(w[i]/sw>.08){double d=(s->bought[i]+1)/w[i];if(d<bd){bd=d;bi=i;}}
  if(q<5){if(g->cash>=U[b0+1+bi].cost){a_unit(g,b0+1+bi);s->bought[bi]++;s->cd=10;return;}else {s->push=0;double m=bd;(void)m;for(int i=0;i<3;i++)s->bought[i]*=.5;}}}
 (void)cheapest;
}
static double econ(const double*P,uint64_t seed,G*out){G g;PS s;memset(&s,0,sizeof s);init(&g,seed,3);double f=0;
 while(!g.over&&g.fr<30000){policy(&g,&s,P);step(&g);if(g.fr==6000||g.fr==12000||g.fr==18000||g.fr==24000||g.fr==30000){double v=0;for(int k=1;k<5;k++)v+=T[g.tu[1][k].id].cost/2.;f+=log(1+g.xp)+.25*log(1+g.cash+v)-7;}}
 if(out)*out=g;return f/10+(g.over==1?1:0);}
static double play(const double*P,uint64_t seed,int diff,int maxf,G*out){G g;PS s;memset(&s,0,sizeof s);init(&g,seed,diff);
 while(!g.over&&g.fr<maxf){policy(&g,&s,P);step(&g);}
 if(out)*out=g; if(g.over==1)return 2+1.0*(1-(double)g.fr/maxf);
 double pr=.6*g.fr/maxf*(g.over?1:1.0)+.05*g.tech+.1*(g.xp>=200000)+.3*(1-g.bh[2]/4700.)*(g.etech/5.)*0; return pr+ 1.0*(1-g.bh[2]/g.bm[2])+.03*log(1+g.xp)/12*0+.02*log(1+g.cash);}
