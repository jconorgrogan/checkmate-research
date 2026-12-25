#ifdef NDEBUG
#error Enable assertions
#endif
#include <bits/stdc++.h>
using namespace std;
using B=uint64_t;
B bit(int i){return 1ULL<<i;}
int pop(B&z){int i=__builtin_ctzll(z);z&=z-1;return i;}
const int K=666, V=K*K*2;
B pairmask[K],jump[64];
int a[K],b[K],id[37][37],tag[2],home[]={56,63,0,7},mult[]={1,5,25,125},indexof[2500],raw[2500],M;
int digit(int m,int j){return m/mult[j]%5;}
int pos(int m,int t,int u,int v){return m*V+t*K*K+u*K+v;}
int d,s,l;
struct Config{
 int slot[37],n[2],next[2][8],mask;
 B adj[37],ok[2],block[2][8],land; bool fresh=true;
 void init(int r){
   auto edge=[&](int t,int rr,int x){
     int k=n[t]++;
     assert(k<8&&indexof[rr]>=0);
     next[t][k]=indexof[rr];block[t][k]=bit(x);
   };
   for(int i=0;i<32;i++)slot[i]=i+16;
   slot[36]=3+r/625;
   slot[d-16]=s;
   land=bit(d-16);
   if(abs(d-s)==16)land|=bit((d+s)/2-16);
   for(int j=0;j<4;j++){
      int h=home[j],x=h^16,v=digit(r,j),k=mult[j],t=j/2;
      int f= (h^8)==s ? d-16 : x-16;
      slot[32+j]=h^1;
      if((h^8)==s){
         assert(v>=2);land=bit(x-16);if(v==4)fresh=false;
      } else if(v>=2){slot[f]=h^8;mask|=1<<j;fresh=false;}
      else edge(t,r+2*k,f);
      if(v==0||v==2)edge(t,r+k,32+j);
      if(v==1||v==3){slot[32+j]=h;edge(t,r-k,32+j);}
      if(v==2)edge(t,r+2*k,f);
      if(v==4){slot[f]=h;edge(t,r-2*k,f);}
   }
   B distinct=0;
   for(int i=0;i<37;i++){
      distinct|=bit(slot[i]);
      for(int j=0;j<37;j++)if(jump[slot[i]]&bit(slot[j]))adj[i]|=bit(j);
      for(int t:{0,1})if(!(jump[t?60:4-r/625]&bit(slot[i])))ok[t]|=bit(i);
   }
   assert(__builtin_popcountll(distinct)==37);
 }
 B board(int u){return bit(slot[a[u]])|bit(slot[b[u]]);}
} w[2500];
int main(int argc,char**argv){
 assert(argc==2);
 d=atoi(argv[1]);l=d<32;s=(l?8:48)+d%8;
 for(int i=0;i<64;i++)for(int j=0;j<64;j++)if(abs(i/8-j/8)*abs(i%8-j%8)==2)jump[i]|=bit(j);
 int z=0;
 for(int i=0;i<37;i++)for(int j=i+1;j<37;j++){
    id[i][j]=id[j][i]=z;pairmask[z]=bit(i)|bit(j);a[z]=i;b[z++]=j;
 }
 assert(z==K);
 fill(indexof,indexof+2500,-1);
 for(int r=0;r<1250;r++){
    bool ok=true;
    for(int j=0;j<4;j++)if((home[j]^8)==s && digit(r,j)<2)ok=false;
    if(ok){indexof[r]=M;raw[M++]=r;}
 }
 for(int m=0;m<M;m++)w[m].init(raw[m]);
 vector<uint8_t> seen(M*V, 255); int max_d_m0=0, max_d_nz=0;
 auto mark=[&](int p, int val){if(seen[p]!=255)return false;seen[p]=val;return true;};
 auto has=[&](int p){return seen[p]!=255;};
 long long seeds=0,candidates=0,bad=0;
 auto scan=[&](bool seed){
    for(int m=0;m<M;m++){
       auto&o=w[m];
       if(seed&&!o.fresh)continue;
       B ban=o.land|(seed?bit(d-16):0);
       for(int u=0;u<K;u++)if(!(pairmask[u]&(ban|~o.ok[0])))
       for(int v=0;v<K;v++)if(!(pairmask[v]&(ban|pairmask[u]|~o.ok[1]))){
          int p=pos(m,1-l,u,v);
          if(seed){mark(p, 0);seeds++;continue;}
          candidates++;
          if(!has(p)){
             bad++;
             if(bad<=200000)cerr<<d<<" "<<raw[m]<<" "<<o.board(u)<<" "<<o.board(v)<<"\n";
          }
       }
    }
 };
 scan(true);
 int dd,r;B up,lo;
 while(cin>>dd>>r>>up>>lo)if(d==dd){
    int m=indexof[r];assert(m>=0);
    auto&o=w[m];
    auto idx=[&](B x){
       int a=-1,b=-1;
       for(int i=0;i<37;i++)if(bit(o.slot[i])&x){b=a;a=i;}
       assert(b>=0&&o.board(id[a][b])==x);return id[a][b];
    };
    int u=idx(up),v=idx(lo);assert(!(up&lo)&&!(pairmask[u]&~o.ok[0])&&!(pairmask[v]&~o.ok[1]));
    mark(pos(m,1,u,v), 0);
 }
 long long total=0;
 for(int mask=0;mask<64;mask++){
   deque<int> q;
   for(int m=0;m<M;m++)if(w[m].mask==mask){
     for(int j=m*V;j<(m+1)*V;j++)if(seen[j]==0)q.push_back(j);
   }
   while(!q.empty()){
     int p=q.front(),dep=seen[p],m=p/V,t=p/(K*K)%2,u=p/K%K,v=p%K,y=t?v:u;
     q.pop_front();total++;auto &o=w[m];
     if(mask==0)max_d_m0=max(max_d_m0,dep); else max_d_nz=max(max_d_nz,dep); B occ=pairmask[u]|pairmask[v];
     for(int x:{a[y],b[y]}){
       B dest=o.adj[x]&o.ok[t]&~occ;
       int other=x^a[y]^b[y];
       while(dest){
         int j=id[other][pop(dest)],k=t?pos(m,0,u,j):pos(m,1,j,v);
         if(mark(k, dep+1)){q.push_back(k);}
       }
     }
     if(t&&!(occ&bit(36))){
         int mm=raw[m]<625?m+M/2:m-M/2;
         if(!(pairmask[u]&~w[mm].ok[0])){
            int k=pos(mm,0,u,v);if(mark(k, dep+1))q.push_back(k);
         }
     }
     for(int j=0;j<o.n[t];j++)if(!(occ&o.block[t][j])){
       int mm=o.next[t][j],k=pos(mm,1-t,u,v);
       if(w[mm].mask==mask){if(mark(k,dep+1))q.push_back(k);}else{assert(w[mm].mask>mask);mark(k,0);}
     }
   }

 }
 scan(false);
 cout<<d<<" "<<seeds<<" "<<total<<" "<<candidates<<" "<<bad<<" "<<max_d_m0<<" "<<max_d_nz<<endl;
}
