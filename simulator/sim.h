// Faithful port of the AVM1 game logic (frame-stepped, 40 fps)
#include <math.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>
typedef struct{int cost,train;double hp,dmg,rdmg,rm,rs,hw,h;}UT;
static const UT U[17]={{0},
{15,40,55,16,0,20,0,15.8,44.3},{25,40,42,10,8,20,100,15.8,44.3},{100,100,160,40,0,45,0,40.7,62.3},
{50,70,100,35,0,20,0,15.8,44.3},{75,50,80,20,9,20,130,15.8,44.3},{500,100,300,60,0,60,0,49.2,69},
{200,100,200,79,0,25,0,16.75,51.3},{400,100,160,40,20,25,130,16.75,51.3},{1000,200,600,120,0,25,0,16.75,51.3},
{1500,100,350,100,0,25,0,16.75,51.3},{2000,100,300,60,30,25,130,16.75,51.3},{7000,300,1200,300,0,100,0,86.75,57.3},
{5000,100,1000,250,0,40,0,22.25,69},{6000,100,800,130,80,40,130,22.25,69},{20000,300,3000,600,0,100,0,58.25,57},
{150000,100,4000,400,400,40,150,22.25,69}};
typedef struct{int cost;int speed,bul;double dmg,range;int N,shot,half;}TT;
static const TT T[16]={{0},{100,30,1,12,350,32,6},{200,11,2,5,300,10,6},{500,70,3,25,400,55,8},{500,70,3,40,400,99,20},{750,70,4,50,400,99,20},
{1000,100,5,4,300,77,21},{1500,70,6,30,500,45,2},{3000,70,6,70,500,80,2},{6000,70,7,100,500,80,2},{7000,40,8,70,500,45,3},{9000,50,9,100,500,40,2},
{14000,22,8,60,500,40,2,1},{24000,40,12,100,400,40,2},{40000,10,10,40,500,3,2},{100000,10,11,60,500,3,2}};
static const int EV[6]={0,4000,14000,45000,200000,1<<30};
// anims: attack{s1,h1,e1,s2,h2,e2}  (e = frame which jumps back immediately) ; ranged flag
typedef struct{int s1,h1,e1,s2,h2,e2,rng;}AN;
static const AN ATK[17]={{0},{1,20,41},{1,20,41},{1,21,46},{2,33,48,50,76,99},{2,38,48,50,79,99},{1,23,53},{2,19,37,39,62,84},{1,13,47,0,0,0,1},{1,27,79},
{1,14,31},{1,7,22},{1,30,64},{1,23,38},{2,21,32,33,44,56},{1,13,91},{0}};
static const AN SHO[17]={[2]={1,26,32,0,0,0,1},[5]={1,15,41,0,0,0,1},[8]={1,13,47,0,0,0,1},[11]={1,7,22,0,0,0,1},[14]={1,6,15,0,0,0,1}};
static const AN SHW[17]={[2]={1,30,43,0,0,0,1},[5]={1,16,41,0,0,0,1},[8]={1,1,49,0,0,0,1},[11]={1,3,49,0,0,0,1},[14]={1,21,39,0,0,0,1}};
enum{IDLE,WALK,ATTACK,SHOOT,SHOOTW};
typedef struct{int id,side,uid,c,edid,lab,f,h,e;double x,hp,rhp,dmg,rdmg,cd,ed,lim;int moving;}Un;
typedef struct{int id,side,c,st,f,tgt;double rx,ry,ed,tx,ty,rot;}Tu;
typedef struct{int kind,side,t,born;double x,y,xs,ys,g,dmg;}Bu; // kind: bullet ids; 20=part5,21=part11,22=part8, 31,32,34,35 specials
#define MU 700
#define MB 1500
typedef struct{
 uint64_t rs; int fr; double bh[3],bm[3]; double cash,xp; int tech,etech,addons,spot[5];
 Un u[MU];int nu,nuid; Bu b[MB];int nb; Tu tu[3][5];
 int tray[5],timer,cid; int sptimer,sheal,spk,spt,spcc;double spx;
 // comp
 int etimer,utimer,chk,action,uof,ttimer,ulevel,will; int diff; int over; double killed; int nkilled,nlost;
}G;
static inline double rnd(G*g){g->rs^=g->rs<<13;g->rs^=g->rs>>7;g->rs^=g->rs<<17;return (double)(g->rs>>11)/9007199254740992.0;}
static inline int ri(G*g,int n){return (int)(rnd(g)*n);}
static const double BX[3]={0,50,950},BHW[3]={0,93.42,100.6},BL[3]={0,-17.35,854.76},BR[3]={0,169.5,1055.97};
static void init(G*g,uint64_t seed,int diff){memset(g,0,sizeof*g);g->rs=seed*0x9E3779B97F4A7C15ULL+88172645463325252ULL;for(int i=0;i<8;i++)rnd(g);
 g->bh[1]=g->bh[2]=g->bm[1]=g->bm[2]=500;g->cash=175;g->tech=g->etech=1;g->nuid=1;g->timer=-1;g->sptimer=1999;g->utimer=-1;g->ulevel=1;g->diff=diff;}
static void spawn(G*g,int id,int side){if(g->nu>=MU)return;Un*u=&g->u[g->nu++];memset(u,0,sizeof*u);const UT*t=&U[id];u->id=id;u->side=side;u->uid=g->nuid++;
 u->x=(side==1?150:860)+rnd(g);u->c=3;u->lim=100;double m=side==2?(g->diff==3?2:g->diff==2?1.3:1):1;u->hp=u->rhp=t->hp*m;u->dmg=t->dmg*m;u->rdmg=t->rdmg*m;
 u->cd=u->ed=300;u->edid=0;u->lab=-1;}
static void mkt(G*g,int side,int spot,int id){static const double Y[5]={0,-80,-125,-172,-220};Tu*t=&g->tu[side][spot];if(t->id)return;memset(t,0,sizeof*t);t->id=id;t->side=side;t->rx=side==1?52:948;t->ry=425+Y[spot];t->ed=1e5;t->f=1;t->rot=side==1?0:180;}
static void bul(G*g,double x,double y,double rot,double dmg,int k,int side){if(g->nb>=MB)return;Bu*b=&g->b[g->nb++];memset(b,0,sizeof*b);b->kind=k;b->side=side;b->dmg=dmg;b->x=x;b->y=y;b->born=1;
 double a=rot*0.017453292519943295,s=sin(a),c=cos(a);
 switch(k){case 1:case 6:case 7:case 8:b->ys=7*s;b->xs=7*c;b->x+=b->xs*5;b->y+=b->ys*5;break;
 case 2:b->ys=7*s;b->xs=7*c;b->x+=b->xs*4;b->y+=b->ys*4;break;
 case 3:case 4:b->ys=7*s;b->xs=7*c;b->y+=side==1?-b->xs*5:b->xs*5;break;
 case 5:b->x+=side==1?116:-116;b->y+=7;b->t=40;break;
 case 9:b->ys=.2*s;b->xs=.2*c;b->x+=b->xs*200;b->y+=b->ys*200;break;
 case 10:case 11:b->ys=.2*s;b->xs=.2*c;b->x+=b->xs*42;b->y+=b->ys*42;break;
 case 12:b->ys=.2*s;b->xs=.2*c;b->x+=b->xs*100;b->y+=b->ys*100;break;
 case 31:case 32:{double r=(80+ri(g,20))*0.017453292519943295;b->ys=10*sin(r);b->xs=10*cos(r);b->x=ri(g,500)+200;b->y=-100;}break;
 case 34:case 35:b->ys=1;b->xs=4;break;
 case 20:case 21:{double r=(-90+ri(g,60)-30)*0.017453292519943295;b->ys=7*sin(r)+rnd(g);b->xs=7*cos(r);b->dmg=k==20?10:30;}break;
 case 22:b->x+=rnd(g)*2-1;b->y+=rnd(g)*2-1;b->g=1;break;}}
static int hittest(G*g,Bu*b){ // returns 1 if hit (applies dmg). list order: from last to first; bases idx 0,1
 int en=3-b->side; for(int i=g->nu-1;i>=0;i--){Un*u=&g->u[i];if(u->side==en&&fabs(b->x-u->x)<=U[u->id].hw&&b->y>=425.5-U[u->id].h&&b->y<=425.5){u->hp-=b->dmg;return 1;}}
 if(b->x>=BL[en]&&b->x<=BR[en]&&b->y>=349.5&&b->y<=426){g->bh[en]-=b->dmg;return 1;} return 0;}
static void frag(G*g,Bu*b,int k,int n){double x=b->x,y=b->y;int s=b->side;for(int i=0;i<n;i++)bul(g,x,y,0,0,k,s);}
static void bullets(G*g){int n=g->nb;for(int i=0;i<n;i++){Bu*b=&g->b[i];if(b->born){b->born=0;}
  int dead=0;int k=b->kind;
  switch(k){
  case 1:case 2:case 3:case 4:case 31:case 32:case 34:
   if(k==34){if(b->g<15)b->g+=.2;b->xs/=1.02;}else b->g+=.05;
   b->x+=b->xs;b->y+=b->ys+b->g;
   if(b->y>425){if(k==4)frag(g,b,20,3);dead=1;}
   else if(hittest(g,b)){if(k==4)frag(g,b,20,3);dead=1;}break;
  case 35:b->g+=.2;b->xs/=1.02;b->x+=b->xs;b->y+=b->ys+b->g;if(b->y<=425)hittest(g,b);dead=1;break;
  case 5:b->t--;if(++b->born,1){b->born=0;} if((b->t&1)==0)bul(g,b->x,b->y,0,b->dmg,22,b->side);if(b->t<=0)dead=1;break;
  case 22:b->g+=.2;b->y+=b->g;if(hittest(g,b))dead=1;else if(b->y>425)dead=1;break;
  case 20:case 21:b->g+=.2;b->x+=b->xs;b->y+=b->ys+b->g;if(b->ys+b->g>0){if(b->y>425)dead=1;else if(hittest(g,b))dead=1;}break;
  case 6:case 7:case 8:for(int q=0;q<4&&!dead;q++){b->g+=.02;b->x+=b->xs;b->y+=b->ys+b->g;if(b->y>425){if(k==7)frag(g,b,21,4);dead=1;}else if(hittest(g,b)){if(k==7)frag(g,b,21,3);dead=1;}}break;
  case 9:case 10:case 11:case 12:for(int q=0;q<8&&!dead;q++){if(k==9||b->xs<15){b->x+=b->xs;b->y+=b->ys;b->xs*=1.01;b->ys*=1.01;}if(b->y>425)dead=1;else if(hittest(g,b))dead=1;}break;
  }
  if(b->x<-300||b->x>1500||b->y<-900)dead=1;
  if(dead)b->kind=0;}
 int j=0;for(int i=0;i<g->nb;i++)if(g->b[i].kind)g->b[j++]=g->b[i];g->nb=j;}
static Un*byid(G*g,int uid){for(int i=0;i<g->nu;i++)if(g->u[i].uid==uid)return &g->u[i];return 0;}
static void strike(G*g,Un*u,int r){double d=(r?u->rdmg:u->dmg)-rnd(g)*2;if(u->edid==-1)g->bh[1]-=d;else if(u->edid==-2)g->bh[2]-=d;else if(u->edid){Un*e=byid(g,u->edid);if(e)e->hp-=d;}}
static void setlab(G*g,Un*u,int l){if(u->lab==l)return;u->lab=l;const AN*a=l==ATTACK?&ATK[u->id]:l==SHOOT?&SHO[u->id]:l==SHOOTW?&SHW[u->id]:0;if(!a||!a->e1){u->h=0;u->e=0;return;}
 if(a->s2&&ri(g,2)){u->f=a->s2;u->h=a->h2;u->e=a->e2;}else{u->f=a->s1;u->h=a->h1;u->e=a->e1;}
 if(u->f==u->h)strike(g,u,a->rng);u->f=-u->f;}
static void units(G*g){int n=g->nu;float X[2][MU+8] __attribute__((aligned(32))),H[2][MU+8] __attribute__((aligned(32)));int ix[2][MU],pos[MU],cn[2]={0,0};
 for(int i=0;i<n;i++){Un*u=&g->u[i];int s=u->side-1,k=cn[s]++;X[s][k]=u->x;H[s][k]=U[u->id].hw;ix[s][k]=i;pos[i]=k;}
 for(int s=0;s<2;s++){int k=cn[s]++;X[s][k]=BX[s+1];H[s][k]=BHW[s+1];ix[s][k]=-(s+1);}
 for(int i=0;i<n;i++){Un*u=&g->u[i];const UT*t=&U[u->id];int s0=u->side-1;
  if(u->hp<=0){u->edid=-99;X[s0][pos[i]]=s0?1e6f:-1e6f;continue;}
  if(g->sheal&&s0==0&&u->hp<u->rhp)u->hp+=1;
  if(u->cd>u->lim){u->x+=s0==0?.7:-.7;X[s0][pos[i]]=u->x;u->moving=1;}else u->moving=0;
  int am=u->ed<t->rm,ar=!am&&u->ed<t->rs;
  int want=am?(u->moving?-1:ATTACK):ar?(u->moving?SHOOTW:SHOOT):(u->moving?WALK:IDLE);
  if(want>=0&&u->lab!=want)setlab(g,u,want);
  if(--u->c==0){u->c=5;u->edid=0;float sg_=s0==0?1.f:-1.f,x0=u->x;float bd=300.f,be=300.f;
   for(int s=0;s<2;s++){int m=cn[s];float b=1e9f;for(int k=0;k<m;k++){float d=(X[s][k]-x0)*sg_;d=d>0?d:1e9f;b=d<b?d:b;}
    if(b<bd){bd=b;for(int k=0;k<m;k++)if((X[s][k]-x0)*sg_==b){u->lim=t->hw+H[s][k]+2;break;}}}
   {int s=1-s0,m=cn[s];float b=1e9f;for(int k=0;k<m;k++){float d=(X[s][k]-x0)*sg_;float e=d>0?d-H[s][k]:1e9f;b=e<b?e:b;}
    if(b<be){be=b;for(int k=m-1;k>=0;k--){float d=(X[s][k]-x0)*sg_;if(d>0&&d-H[s][k]==b){int q=ix[s][k];u->edid=q<0?q:g->u[q].uid;break;}}}}
   u->cd=bd;u->ed=be;}
 }
 int j=0;for(int i=0;i<g->nu;i++){Un*u=&g->u[i];if(u->edid==-99&&u->hp<=0){int r=(int)floor(U[u->id].cost*1.3+.5);if(u->side==2){g->uof--;g->cash+=r;g->xp+=r*2;g->killed+=r;g->nkilled++;}else{g->xp+=floor(r/2.+.5);g->nlost++;}continue;}if(j!=i)g->u[j]=*u;j++;}g->nu=j;
 for(int i=0;i<g->nu;i++){Un*u=&g->u[i];if(!u->e)continue;if(u->f<0){u->f=-u->f;continue;}
  const AN*a=u->lab==ATTACK?&ATK[u->id]:u->lab==SHOOT?&SHO[u->id]:&SHW[u->id];
  if(++u->f>=u->e){if(a->s2&&ri(g,2)){u->f=a->s2;u->h=a->h2;u->e=a->e2;}else{u->f=a->s1;u->h=a->h1;u->e=a->e1;}}
  if(u->f==u->h)strike(g,u,a->rng);}
}
static void turrets(G*g){for(int s=1;s<3;s++)for(int k=1;k<5;k++){Tu*t=&g->tu[s][k];if(!t->id)continue;const TT*q=&T[t->id];
  if(t->f>1){t->f++;int sh=q->half?(t->f==2||t->f==21):t->f==q->shot;if(sh)bul(g,t->rx,t->ry,t->rot,q->dmg,q->bul,s);if(q->half&&t->f==20)t->f=-20;else if(t->f>q->N)t->f=1;}
  if(++t->c==10){t->ed=1e5;t->tgt=0;t->c=0;for(int a=g->nu-1;a>=-2;a--){double x;int sd;double h;int id;if(a>=0){x=g->u[a].x;sd=g->u[a].side;h=U[g->u[a].id].h;id=g->u[a].uid;}else{int z=a==-1?2:1;x=BX[z];sd=z;h=76.5;id=-z;}
    if(sd==s)continue;double dx=x-t->rx,dy=425-t->ry,d=sqrt(dx*dx+dy*dy);if(t->ed>d){t->ed=d;t->tgt=id;t->tx=x;t->ty=425-h/1.3;}}}
  if(t->ed<q->range){if(t->id!=6){if(t->tgt>0){Un*u=byid(g,t->tgt);if(u)t->tx=u->x;}t->rot=floor(atan2(t->ty-t->ry,t->tx-t->rx)*180/M_PI+.5);}
   if(++t->st>=q->speed){t->st=0;if(t->f==1||t->f==-20){int n=t->f==1?2:21;t->f=n;if(q->half||q->shot==2){bul(g,t->rx,t->ry,t->rot,q->dmg,q->bul,s);}}}}
 }}
static void comp(G*g){if(g->bh[2]<-.5){g->over=1;return;}
 int t=++g->ttimer;if(g->ulevel==1){if(t==1500)g->ulevel=2;}else if(g->ulevel==2&&t==5000)g->ulevel=3;
 if(t==8000&&g->etech!=5){g->etech++;g->bh[2]+=300*g->etech;g->bm[2]+=300*g->etech;g->ulevel=1;g->ttimer=t=0;}
 #define SELL(k) g->tu[2][k].id=0
 #define MK(k,i) mkt(g,2,k,i)
 switch(g->etech){case 1:if(t==1000)MK(1,1);else if(t==4000){SELL(1);MK(1,2);}else if(t==6000){SELL(1);MK(1,3);}break;
 case 2:if(t==1000){SELL(1);MK(1,4);}else if(t==4000){SELL(1);MK(1,6);}else if(t==6000)MK(2,5);break;
 case 3:if(t==1000){SELL(1);MK(1,7);}else if(t==4000){SELL(2);MK(2,7);}else if(t==6000){SELL(1);SELL(2);MK(3,9);}break;
 case 4:if(t==5000)MK(1,10);else if(t==7000){SELL(3);SELL(1);MK(2,11);}break;
 case 5:if(t==5000)MK(1,13);else if(t==12000){SELL(1);SELL(2);SELL(3);MK(2,14);}else if(t==20000){SELL(1);SELL(2);SELL(3);MK(4,15);}break;}
 if(++g->etimer==40){g->action=rnd(g)<.3?1:3;g->etimer=0;g->chk=1;}
 if(g->chk&&g->action==1&&g->utimer<-5&&g->uof<6){g->will=ri(g,g->ulevel)+1+(g->etech-1)*3;g->utimer=U[g->will].train;g->uof++;g->chk=0;}
 if(g->utimer==0)spawn(g,g->will,2);g->utimer--;}
static void menu(G*g){if(g->timer>0)g->timer--;if(g->timer==0){spawn(g,g->cid,1);g->cid=0;g->timer=-1;for(int i=0;i<4;i++)g->tray[i]=g->tray[i+1];g->tray[4]=0;if(g->tray[0]){g->cid=g->tray[0];g->timer=U[g->cid].train;}}
 if(g->sptimer<2000)g->sptimer++;}
static void special(G*g){if(!g->spk)return;g->spcc++;g->spt--;int k=g->spk;
 if(k==1){if(g->spcc==9){bul(g,0,0,0,200,31,1);g->spcc=0;}if(g->spt==0)g->spk=0;}
 else if(k==2){if(g->spcc==5){bul(g,0,0,0,200,32,1);g->spcc=0;}if(g->spt==0)g->spk=0;}
 else if(k==3){if(g->spt==0){g->spk=0;g->sheal=0;}}
 else if(k==4){if(g->spcc==15&&g->spx<700){bul(g,g->spx,200,0,400,34,1);g->spcc=0;}g->spx+=4;if(g->spx>1000)g->spk=0;}
 else {if(g->spcc==5&&g->spx<700){bul(g,g->spx+30,420,0,1000,35,1);g->spx+=50;g->spcc=0;}if(g->spt==0)g->spk=0;}}
static void step(G*g){g->fr++;if(g->bh[1]<-.5){g->over=-1;return;}units(g);bullets(g);turrets(g);special(g);comp(g);menu(g);}
// player actions
static int a_unit(G*g,int id){if((id-1)/3+1!=g->tech&&id!=16)return 0;if(g->cash<U[id].cost)return 0;for(int i=0;i<5;i++)if(!g->tray[i]){g->tray[i]=id;g->cash-=U[id].cost;if(i==0){g->cid=id;g->timer=U[id].train;}return 1;}return 0;}
static int a_turret(G*g,int spot,int id){if((id-1)/3+1!=g->tech||spot>g->addons+1||g->tu[1][spot].id||g->cash<T[id].cost)return 0;g->cash-=T[id].cost;mkt(g,1,spot,id);return 1;}
static void a_sell(G*g,int s){if(g->tu[1][s].id){g->cash+=floor(T[g->tu[1][s].id].cost/2.+.5);g->tu[1][s].id=0;}}
static int a_addon(G*g){static const int c[3]={1000,3000,7500};if(g->addons<3&&g->cash>=c[g->addons]){g->cash-=c[g->addons++];return 1;}return 0;}
static int a_evolve(G*g){if(g->tech<5&&g->xp>=EV[g->tech]){g->tech++;g->bm[1]+=300*g->tech;g->bh[1]+=300*g->tech;return 1;}return 0;}
static int a_special(G*g){if(g->sptimer!=2000)return 0;g->sptimer=0;g->spk=g->tech;g->spcc=0;g->spt=g->tech==3?600:g->tech==5?56:200;g->spx=g->tech==4?-100:150;if(g->tech==3)g->sheal=1;return 1;}
// player pauses until the training queue is empty (menu clip keeps ticking while PAUSED; verified in emulator)
static void a_pause(G*g){int guard=0;while(g->timer>=0&&guard++<20){int id=g->cid;(void)id;g->timer=0;int sp=g->sptimer;
  spawn(g,g->cid,1);g->cid=0;g->timer=-1;for(int i=0;i<4;i++)g->tray[i]=g->tray[i+1];g->tray[4]=0;if(g->tray[0]){g->cid=g->tray[0];g->timer=U[g->cid].train;}g->sptimer=sp;}
 for(int i=0;i<g->nu;i++){Un*u=&g->u[i];if(u->hp>0&&u->lab>=0){u->lab=IDLE;u->e=0;u->h=0;}}}
// one pause/unpause tap: attack animations of every unit reset, training advances tp frames, game frozen
static void a_tap(G*g,int tp){for(int i=0;i<tp;i++){int sp=g->sptimer;menu(g);g->sptimer=sp;}for(int i=0;i<g->nu;i++){Un*u=&g->u[i];if(u->hp>0&&u->lab>=0){u->lab=IDLE;u->e=0;u->h=0;}}}
