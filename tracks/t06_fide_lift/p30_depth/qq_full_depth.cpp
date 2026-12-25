#include <bits/stdc++.h>
using namespace std;
using U=uint64_t;
U bit(int x){return 1ULL<<x;}
int pop(U& x){int i=__builtin_ctzll(x); x&=x-1; return i;}
constexpr int K=703,S=K*K;
int ids[38][38],a[K],b[K],squares[38];
U jump[64],pairmask[K],adj[38],ok[2][4];
int home[]={56,63,0,7},mult[]={1,5,25,125};
int main(int argc,char**argv){
 for(int i=0;i<64;i++)for(int j=0;j<64;j++)if(abs(i/8-j/8)*abs(i%8-j%8)==2)jump[i]|=bit(j);
 int z=0;
 for(int i=0;i<38;i++)for(int j=i+1;j<38;j++){ids[i][j]=ids[j][i]=z;a[z]=i;b[z]=j;pairmask[z++]=bit(i)|bit(j);}
 int d=atoi(argv[1]),r=atoi(argv[2]),source=(d<32?8:48)+d%8,pusher=d<32;
 U fixed=0xffff00000000ffffULL;
 for(int i:{3,4,59,60,1,6,57,62,source})fixed&=~bit(i);
 fixed|=bit(d);
 for(int i=0;i<4;i++){
  int h=home[i],v=r/mult[i]%5;
  if(v>=2&&(h^8)!=source){fixed^=bit(h^8);fixed|=bit(h^16);}
  if(v==1||v==3)fixed^=bit(h)|bit(h^1);
  if(v==4)fixed^=bit(h)|bit(h^8);
 }
 U available=~fixed;
 assert(__builtin_popcountll(available)==40);
 auto idx=[&](int y){return find(squares,squares+38,y)-squares;};
 available&=~(bit(4)|bit(60));z=0;
 while(available)squares[z++]=pop(available);
 int dl=idx(3),du=idx(59);
 for(int i=0;i<38;i++)for(int j=0;j<38;j++)if(jump[squares[i]]&bit(squares[j]))adj[i]|=bit(j);
 int shift[2][4][38]={};
 U moves[2][4][38]={};
 for(int t=0;t<2;t++)for(int k=0;k<4;k++){
   int own=t?k&1:k>>1,opp=t?k>>1:k&1;
   int rem=t?dl:du,opprem=t?du:dl;
   int king=(t?4:60)-own, enemy=(t?60:4)-opp;
   for(int i=0;i<38;i++){
     int x=squares[i];
     if(x==(t?3:59)&&own)x=king+1;
     if(x==(t?59:3)&&opp)x=enemy+1;
     for(int j=0;j<38;j++){
       int y=squares[j];
       if(j==rem&&own)y=king+1;
       if(j==opprem&&opp)y=enemy+1;
       if(!(jump[enemy]&bit(y)))ok[t][k]|=bit(j);
       if(jump[x]&bit(y))moves[t][k][i]|=bit(j);
     }
   }
 }
 vector<unsigned char> seen(8*S, 255); int max_d=0, max_t=0;
 vector<int> queue; queue.reserve(3200000);
 auto add=[&](int t,int k,int u,int v,int dep){int x=(t*4+k)*S+u*K+v;if(seen[x]==255){seen[x]=dep;max_d=max(max_d,dep);queue.push_back(x);}};
 auto forbid=[&](int k){
   int mask=idx(source); U ban=(mask<38&&source%8!=0&&source%8!=7)?bit(mask):0;
   if(abs(d-source)==16) {mask=idx((d+source)/2);if(mask<38)ban|=bit(mask);}
   return ban;
 };
 U ban=forbid(0);
 // Use either missing queen. The ordinary advance was Upper's.
 assert(pusher==0);
 U waits=0;
 for(int i:{2,3}){
   int h=home[i],v=r/mult[i]%5;
   int y=(v==0||v==2?h^1:h);
   assert(idx(y)<38);waits|=bit(idx(y));
 }
 for(int who:{0,1}){
    // who is the knight army capturing the queen
    int dest=who?du:dl;
    for(int n=0;n<K;n++)if(pairmask[n]&bit(dest))
    for(int w=0;w<K;w++){
       U occ=pairmask[n]|pairmask[w];
       if((pairmask[n]&pairmask[w])||(occ&ban))continue;
       int u=who?w:n,v=who?n:w;
       for(int flag:{0,1}){
         int k=flag<<(who?0:1);
         if((pairmask[u]&~ok[0][k])||(pairmask[v]&~ok[1][k]))continue;
         U origins=moves[who][k][dest]&ok[who][k]&~occ&~ban;
         if(who){if(origins)add(0,k,u,v,0);continue;}
         // Lower returns a rook before Upper Nxd1.
         if(origins&&(waits&~occ))add(1,k,u,v,0);
       }
    }
 }
 size_t seeds=queue.size();
 for(size_t ix=0;ix<queue.size();ix++){
   int p=queue[ix],dep=seen[p],u=p/S%4,v=p%K,k=u,t=p/S/4;
   u=p/K%K;
   int y=t?v:u;
   U occ=pairmask[u]|pairmask[v];
   for(int x:{a[y],b[y]}){
     U dest=moves[t][k][x]&ok[t][k]&~occ;
     int other=x^a[y]^b[y];
     while(dest){int j=ids[other][pop(dest)];if(t)add(0,k,u,j,dep+1);else add(1,k,j,v,dep+1);}
   }
   if(!(occ&bit(t?dl:du))){
     int kk=k^(t?1:2);
     if(t ? !(pairmask[u]&~ok[0][kk]) : !(pairmask[v]&~ok[1][kk]))
          add(!t,kk,u,v,dep+1);
   }
 }
 long long total=0,miss=0;
 for(int k=0;k<4;k++)for(int u=0;u<K;u++)for(int v=0;v<K;v++){
   if((pairmask[u]&pairmask[v])||((pairmask[u]|pairmask[v])&ban)||(pairmask[u]&~ok[0][k])||(pairmask[v]&~ok[1][k]))continue;
   total++;int p=((!pusher)*4+k)*S+u*K+v; if(seen[p]!=255)max_t=max(max_t,(int)seen[p]);
   if(seen[p]==255){
      miss++;
      if(argc>3){
         auto board=[&](int j, int t){
           int mask=0; U result=0;
           for(int x:{a[j],b[j]}) {int q=squares[x];if(q==3&&(k&1))q=4;if(q==59&&(k&2))q=60;result|=bit(q);}
           return result;
         };
         fprintf(stderr,"%d %d %d %llu %llu\n", d,r,k,(unsigned long long)board(u,0),(unsigned long long)board(v,1));
      }
   }
 }
 cout<<d<<" "<<r<<" "<<seeds<<" "<<queue.size()<<" "<<total<<" "<<miss<<" max_d="<<max_d<<" max_t="<<max_t<<"\n";
}
