#define LIB
#include "hum.c"
int main(){H b={.pat={2,1},.np=2,.cap={6,12,16,19,22},.dist=734,.sp=4,.egg0=1,.r2=0,.r3=881,.r4=2400,.jump=19235,.wave=3,.T=9,.J=2,.buytap=0,.spots=2,.dtap=1,.minarmy=0,.R=12,.rc=3,.t5=13400,.tb=1e9,.Td=0,.fk=0,.ft=10,.tm=2};int n=0;MF=80000;NS=1000;SB=77000000;
 #define V hs[n++]
 H s=b,t;s.r3=0;s.r4=0;s.cap[3]=20;s.cap[4]=20;s.dist=750;s.jump=25000;s.t5=15000;
 s.sp=5;s.dtap=3;s.late=3000;V=s;t=s;t.tm=0;V=t;t=s;t.J=4;V=t;t=s;t.np=1;t.pat[0]=1;V=t;t=s;t.T=9999;V=t;
 for(int i=0;i<n;i++)lst[i]=i;par(n);for(int i=0;i<n;i++){printf("#%d ",i);pr(i);}}
