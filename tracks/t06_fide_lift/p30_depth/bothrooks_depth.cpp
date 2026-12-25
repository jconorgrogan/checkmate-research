#ifdef NDEBUG
#error Enable assertions
#endif
#include <bits/stdc++.h>
using namespace std;
using B=uint64_t;
B bit(int i){return 1ULL<<i;}
int pop(B&z){int i=__builtin_ctzll(z);z&=z-1;return i;}
const int K=703, V=K*K*2;
B pairmask[K],jump[64];
int a[K],b[K],id[38][38],tag[2],home[]={56,63,0,7},mult[]={1,5,25,125},indexof[2500],raw[2500],M;
int digit(int m,int j){return m/mult[j]%5;}
int pos(int m,int t,int u,int v){return m*V+t*K*K+u*K+v;}
int victim;
struct Config{
 int slot[38],n[2],next[2][8],mask;
 B adj[38],ok[2],block[2][8],land; bool fresh=true;
 void init(int r){
   auto edge=[&](int t,int rr,int x){
     int k=n[t]++;
     assert(k<8&&indexof[rr]>=0);
     next[t][k]=indexof[rr];block[t][k]=bit(x);
   };
   for(int i=0;i<32;i++)slot[i]=i+16;
   slot[36]=3+r/625;slot[37]=home[victim];
   

   
   for(int j=0;j<4;j++){
      int h=home[j],x=h^16,v=digit(r,j),k=mult[j],t=j/2;
      int f=x-16;
      slot[32+j]=h^1;
      if(v>=2){slot[f]=h^8;mask|=1<<j;}
      else edge(t,r+2*k,f);
      if(j==victim){
          land=bit(37)|bit(32+j);
          if(v>=2)land|=bit(f);
          continue;
      }
      if(v==0||v==2)edge(t,r+k,32+j);
      if(v==1||v==3){slot[32+j]=h;edge(t,r-k,32+j);}
      if(v==2)edge(t,r+2*k,f);
      if(v==4){slot[f]=h;edge(t,r-2*k,f);}
   }
   B distinct=0;
   for(int i=0;i<38;i++){
      distinct|=bit(slot[i]);
      for(int j=0;j<38;j++)if(jump[slot[i]]&bit(slot[j]))adj[i]|=bit(j);
      for(int t:{0,1})if(!(jump[t?60:4-r/625]&bit(slot[i])))ok[t]|=bit(i);
   }
   assert(__builtin_popcountll(distinct)==38);
 }
 B board(int u){return bit(slot[a[u]])|bit(slot[b[u]]);}
} w[2500];
int main(int argc,char**argv){
 assert(argc==2);
 victim=atoi(argv[1]);
 for(int i=0;i<64;i++)for(int j=0;j<64;j++)if(abs(i/8-j/8)*abs(i%8-j%8)==2)jump[i]|=bit(j);
 int z=0;
 for(int i=0;i<38;i++)for(int j=i+1;j<38;j++){
    id[i][j]=id[j][i]=z;pairmask[z]=bit(i)|bit(j);a[z]=i;b[z++]=j;
 }
 assert(z==K);
 fill(indexof,indexof+2500,-1);
 for(int r=0;r<1250;r++){
    bool ok=true;
    if(digit(r,victim)!=0 && digit(r,victim)!=2)ok=false;
    if(ok){indexof[r]=M;raw[M++]=r;}
 }
 for(int m=0;m<M;m++)w[m].init(raw[m]);
 vector<uint8_t> seen(M*V, 255); int max_d_m0=0, max_d_nz=0;
 auto mark=[&](int p, int val){if(seen[p]!=255)return false;seen[p]=val;return true;};
 auto has=[&](int p){return seen[p]!=255;};
 long long seeds=0,candidates=0,bad=0;
 auto scan=[&](){
    int attacker=1-victim/2;
    for(int m=0;m<M;m++){
       auto&o=w[m];
       for(int u=0;u<K;u++)if(!(pairmask[u]&~o.ok[0]))
       for(int v=0;v<K;v++)if(!(pairmask[v]&(pairmask[u]|~o.ok[1]))){
          B land=(attacker?pairmask[v]:pairmask[u])&o.land;
          B occupied=pairmask[u]|pairmask[v];
          bool has_origin=false;
          while(land){
             int x=pop(land);
             if(o.adj[x]&o.ok[attacker]&~occupied)has_origin=true;
          }
          if(!has_origin)continue;
          int p=pos(m,1-attacker,u,v);
          candidates++;
          if(!has(p)){
             bad++;
             if(bad<=100)cerr<<victim<<" "<<raw[m]<<" "<<o.board(u)<<" "<<o.board(v)<<"\n";
          }
       }
    }
 };
 for(int t:{0,1})mark(pos(0,t,id[32][33],id[34][35]), 0);
 long long total=0;
 for(int mask=0;mask<64;mask++){
   deque<int> q;
   for(int m=0;m<M;m++)if(w[m].mask==mask){
     for(int j=m*V;j<(m+1)*V;j++)if(seen[j]==0)q.push_back(j);
   }
   while(!q.empty()){
     int p=q.front(),dep=seen[p],m=p/V,t=p/(K*K)%2,u=p/K%K,v=p%K,y=t?v:u;
     q.pop_front();total++;auto &o=w[m]; if(mask==0)max_d_m0=max(max_d_m0,dep); else max_d_nz=max(max_d_nz,dep);
     B occ=pairmask[u]|pairmask[v];
     for(int x:{a[y],b[y]}){
       B dest=o.adj[x]&o.ok[t]&~occ;
       int other=x^a[y]^b[y];
       while(dest){
         int j=id[other][pop(dest)],k=t?pos(m,0,u,j):pos(m,1,j,v);
         if(mark(k,dep+1)){q.push_back(k);}
       }
     }
     if(t&&!(occ&bit(36))){
         int mm=raw[m]<625?m+M/2:m-M/2;
         if(!(pairmask[u]&~w[mm].ok[0])){
            int k=pos(mm,0,u,v);if(mark(k,dep+1))q.push_back(k);
         }
     }
     for(int j=0;j<o.n[t];j++)if(!(occ&o.block[t][j])){
       int mm=o.next[t][j],k=pos(mm,1-t,u,v);
       if(w[mm].mask==mask){if(mark(k,dep+1))q.push_back(k);}else{assert(w[mm].mask>mask);mark(k,0);}
     }
   }

 }
 scan();
 cout<<victim<<" "<<seeds<<" "<<total<<" "<<candidates<<" "<<bad<<" "<<max_d_m0<<" "<<max_d_nz<<endl;
}
