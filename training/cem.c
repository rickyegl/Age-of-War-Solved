#include "pol.h"
#include <pthread.h>
#include <time.h>
#define POP 240
static double X[POP][NP],F[POP],W[POP];static int S=8,nextj;static uint64_t base;static int EC=0;static pthread_mutex_t m=PTHREAD_MUTEX_INITIALIZER;static int MAXF=48000;
static void*wk(void*a){for(;;){pthread_mutex_lock(&m);int j=nextj++;pthread_mutex_unlock(&m);if(j>=POP)return 0;double f=0,w=0;for(int s=0;s<S;s++){double r=EC?econ(X[j],base+s,0):play(X[j],base+s,3,MAXF,0);f+=r;w+=r>=2;}F[j]=f/S;W[j]=w/S;}}
int main(int c,char**v){uint64_t sd=atoi(v[1]);int gens=atoi(v[2]);S=atoi(v[3]);const char*out=v[4];G r;init(&r,sd+999,3);double mu[NP]={0},sig[NP];for(int i=0;i<NP;i++)sig[i]=1.5;
 if(c>5){FILE*f=fopen(v[5],"r");for(int i=0;i<NP;i++)fscanf(f,"%lf",&mu[i]);fclose(f);for(int i=0;i<NP;i++)sig[i]=atof(v[6]);}
 EC=c>7;for(int g=0;g<gens;g++){base=1000+g*1000+sd*10000000;for(int j=0;j<POP;j++)for(int i=0;i<NP;i++){double u=sqrt(-2*log(1-rnd(&r)))*cos(2*M_PI*rnd(&r));X[j][i]=j==0?mu[i]:mu[i]+sig[i]*u;if(X[j][i]>5)X[j][i]=5;if(X[j][i]<-5)X[j][i]=-5;}
  nextj=0;pthread_t t[2];for(int i=0;i<2;i++)pthread_create(&t[i],0,wk,0);for(int i=0;i<2;i++)pthread_join(t[i],0);
  int id[POP];for(int i=0;i<POP;i++)id[i]=i;for(int i=0;i<POP;i++)for(int j=i+1;j<POP;j++)if(F[id[j]]>F[id[i]]){int q=id[i];id[i]=id[j];id[j]=q;}
  int E=30;for(int i=0;i<NP;i++){double a=0,b=0;for(int e=0;e<E;e++)a+=X[id[e]][i];a/=E;for(int e=0;e<E;e++)b+=(X[id[e]][i]-a)*(X[id[e]][i]-a);b=sqrt(b/E);mu[i]=.3*mu[i]+.7*a;sig[i]=.3*sig[i]+.7*b+.03;}
  if(g%5==0||g==gens-1){double aw=0;for(int e=0;e<E;e++)aw+=W[id[e]]/E;printf("gen %d best %.3f (w %.2f) elite win %.2f mean-policy f %.3f w %.2f\n",g,F[id[0]],W[id[0]],aw,F[0],W[0]);fflush(stdout);
   FILE*f=fopen(out,"w");for(int i=0;i<NP;i++)fprintf(f,"%.5f\n",mu[i]);fclose(f);}
 }}
