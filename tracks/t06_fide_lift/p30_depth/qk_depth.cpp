#ifdef NDEBUG
#error Enable assertions
#endif
#include <bits/stdc++.h>
using namespace std;
using B=uint64_t;
B bit(int i){return 1ULL<<i;}
int pop(B&z){int i=__builtin_ctzll(z);z&=z-1;return i;}
const int K=666, V=K*37*2;
B pairmask[K],jump[64];
int a[K],b[K],id[37][37],home[]={56,63,0,7},mult[]={1,5,25,125},indexof[2500],raw[2500],M;
int digit(int m,int j){return m/mult[j]%5;}
int pos(int m,int t,int u,int v){return m*V+t*K*37+u*37+v;}
int l;
struct Config{
 int slot[37],n[2],next[2][8],mask;
 B adj[37],ok[2],block[2][8];
 void init(int r){
   auto edge=[&](int t,int rr,int x){
     int k=n[t]++;
     assert(k<8&&indexof[rr]>=0);
     next[t][k]=indexof[rr];block[t][k]=bit(x);
   };
   for(int i=0;i<32;i++)slot[i]=i+16;
   slot[36]=3+r/625;

   for(int j=0;j<4;j++){
      int h=home[j],x=h^16,v=digit(r,j),k=mult[j],t=j/2;
      int f=x-16;
      slot[32+j]=h^1;
      if(v>=2){slot[f]=h^8;mask|=1<<j;}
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
 l=atoi(argv[1]);assert(l==0||l==1);
 for(int i=0;i<64;i++)for(int j=0;j<64;j++)if(abs(i/8-j/8)*abs(i%8-j%8)==2)jump[i]|=bit(j);
 int z=0;
 for(int i=0;i<37;i++)for(int j=i+1;j<37;j++){
    id[i][j]=id[j][i]=z;pairmask[z]=bit(i)|bit(j);a[z]=i;b[z++]=j;
 }
 assert(z==K);
 fill(indexof,indexof+2500,-1);
 // l is the color retaining two knights. The other color starts with its kingside knight.
 for(int r=0;r<1250;r++){indexof[r]=M;raw[M++]=r;}
 for(int m=0;m<M;m++)w[m].init(raw[m]);
 vector<uint8_t> seen(M*V, 255); int max_d_m0=0, max_d_nz=0;
 auto mark=[&](int p, int val){if(seen[p]!=255)return false;seen[p]=val;return true;};
 auto has=[&](int p){return seen[p]!=255;};
 long long candidates=0,bad=0;

 for(int t:{0,1})mark(pos(0,t,l?id[34][35]:id[32][33],l?33:35), 0);
 long long total=0;
 for(int mask=0;mask<16;mask++){
   deque<int> q;
   for(int m=0;m<M;m++)if(w[m].mask==mask){
     for(int j=m*V;j<(m+1)*V;j++)if(seen[j]==0)q.push_back(j);
   }
   while(!q.empty()){
     int p=q.front(),dep=seen[p],m=p/V,t=p/(K*37)%2,u=p/37%K,v=p%37,y=t==l?u:v;
     q.pop_front();total++;auto &o=w[m]; if(mask==0)max_d_m0=max(max_d_m0,dep); else max_d_nz=max(max_d_nz,dep);
     B occ=pairmask[u]|bit(v);
     if(t==l)for(int x:{a[y],b[y]}){
       B dest=o.adj[x]&o.ok[t]&~occ;
       int other=x^a[y]^b[y];
       while(dest){
         int j=id[other][pop(dest)],k=t?pos(m,0,j,v):pos(m,1,j,v);
         if(mark(k,dep+1)){q.push_back(k);}
       }
     }
     else{
        B dest=o.adj[v]&o.ok[t]&~occ;
        while(dest){int k=pos(m,1-t,u,pop(dest));if(mark(k,dep+1))q.push_back(k);}
     }
     if(t&&!(occ&bit(36))){
       int mm=m<625?m+625:m-625;
       if(!((l?bit(v):pairmask[u])&~w[mm].ok[0])){
         int k=pos(mm,0,u,v);if(mark(k,dep+1))q.push_back(k);
       }
     }
     for(int j=0;j<o.n[t];j++)if(!(occ&o.block[t][j])){
       int mm=o.next[t][j],k=pos(mm,1-t,u,v);
       if(w[mm].mask==mask){if(mark(k,dep+1))q.push_back(k);}else{assert(w[mm].mask>mask);mark(k,0);}
     }
   }

 }
 for(int m=0;m<M;m++){
   auto&o=w[m];int r=raw[m];
   for(int u=0;u<K;u++)for(int v=0;v<37;v++){
     B U=l?bit(v):pairmask[u],L=l?pairmask[u]:bit(v);
     if(U&L)continue;
     for(int t:{0,1}){
       B mover=t?L:U, enemy=t?U:L;
       if(mover&~o.ok[t])continue;
       candidates++;
       bool ok=has(pos(m,t,u,v));
       if(enemy&~o.ok[1-t]){
         // Test all possible quiet knight predecessors of a checking move.
         B checking=enemy&~o.ok[1-t];
         if(__builtin_popcountll(checking)!=1){candidates--;continue;}
         int x=pop(checking), their=1-t;
         B origins=o.adj[x]&o.ok[their]&~(U|L);
         if(!origins){candidates--;continue;}
         int other=their==l?(x^a[u]^b[u]):-1;
         while(origins){int y=pop(origins);
           if(has(their==l?pos(m,their,id[y][other],v):pos(m,their,u,y)))ok=true;
         }
       }
       if(!ok){
          bad++;if(bad<300000)cerr<<l<<" "<<t<<" "<<r<<" "<<(l?bit(o.slot[v]):o.board(u))<<" "<<(l?o.board(u):bit(o.slot[v]))<<" "<<((enemy&~o.ok[1-t])!=0)<<'\n';
       }
     }
   }
 }
 cout<<l<<" "<<2<<" "<<total<<" "<<candidates<<" "<<bad<<" "<<max_d_m0<<" "<<max_d_nz<<endl;
}
