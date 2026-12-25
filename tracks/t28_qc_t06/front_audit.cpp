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
int loss,rook=-1,base;
struct Config{
 int slot[37],n[2],next[2][8],mask;
 B adj[37],ok[2],block[2][8],land;
 void init(int r){
   auto edge=[&](int t,int rr,int x){
     int k=n[t]++;
     assert(k<8&&indexof[rr]>=0);
     next[t][k]=indexof[rr];block[t][k]=bit(x);
   };
   for(int i=0;i<32;i++)slot[i]=i+16;
   slot[36]=loss; land=bit(36);
   for(int t=0;t<2;t++){
      int x=t?21:45;
      if((r/625)>>t&1){slot[x-16]=t?13:53;mask|=16<<t;}
      else if(tag[t])edge(t,r+(625<<t),x-16);
   }
   for(int j=0;j<4;j++){
      int h=home[j],s=h^16,d=digit(r,j),k=mult[j],t=j/2;
      slot[32+j]=h^1;
      if(d>=2){slot[s-16]=h^8;mask|=1<<j;}
      else edge(t,r+2*k,s-16);
      if(j==rook){
         land|=bit(32+j);
         if(d==2)land|=bit(s-16);
         continue;
      }
      if(tag[t]==j%2+1)continue;
      if(d==0||d==2)edge(t,r+k,32+j);
      if(d==1||d==3){slot[32+j]=h;edge(t,r-k,32+j);}
      if(d==2)edge(t,r+2*k,s-16);
      if(d==4){slot[s-16]=h;edge(t,r-2*k,s-16);}
   }
   B distinct=0;
   for(int i=0;i<37;i++){
      distinct|=bit(slot[i]);
      for(int j=0;j<37;j++)if(jump[slot[i]]&bit(slot[j]))adj[i]|=bit(j);
      for(int t:{0,1})if(!(jump[t?60:4]&bit(slot[i])))ok[t]|=bit(i);
   }
   assert(__builtin_popcountll(distinct)==37);
 }
 B board(int u){return bit(slot[a[u]])|bit(slot[b[u]]);}
} w[2500];
int main(int argc,char**argv){
 assert(argc==3);
 tag[0]=argv[1][0]-48;tag[1]=argv[1][1]-48;
 loss=atoi(argv[2]);
 if(loss==0||loss==7){rook=loss?3:2;if(tag[1]==rook-1)return 0;}
 else if(loss==16||loss==23)base=2*mult[loss==16?2:3];
 else {assert(loss==21);if(!tag[1])return 0;base=1250;}
 for(int i=0;i<64;i++)for(int j=0;j<64;j++)if(abs(i/8-j/8)*abs(i%8-j%8)==2)jump[i]|=bit(j);
 int z=0;
 for(int i=0;i<37;i++)for(int j=i+1;j<37;j++){
    id[i][j]=id[j][i]=z;pairmask[z]=bit(i)|bit(j);a[z]=i;b[z++]=j;
 }
 assert(z==K);
 fill(indexof,indexof+2500,-1);
 for(int r=0;r<2500;r++){
    bool ok=true;
    for(int t:{0,1}){
      if(!tag[t]&&(r/625>>t&1))ok=false;
      if(tag[t]){int d=digit(r,2*t+tag[t]-1);if(d!=0&&d!=2)ok=false;}
    }
    if(rook>=0&&digit(r,rook)!=0&&digit(r,rook)!=2)ok=false;
    if(loss==16&&digit(r,2)<2)ok=false;
    if(loss==23&&digit(r,3)<2)ok=false;
    if(loss==21&&r<1250)ok=false;
    if(ok){indexof[r]=M;raw[M++]=r;}
 }
 for(int m=0;m<M;m++)w[m].init(raw[m]);
 assert(indexof[base]==0&&M<=625);
 vector<uint8_t> seen(M*V, 255); int max_d_m0=0, max_d_nz=0;
 for(int t:{0,1})seen[pos(0,t,id[32][33],id[34][35])]=0;
 long long total=0;
 for(int mask=0;mask<64;mask++){
   vector<int> q;
   for(int m=0;m<M;m++)if(w[m].mask==mask){
     for(int j=m*V;j<(m+1)*V;j++)if(seen[j]==0)q.push_back(j);
   }
   for(size_t i=0;i<q.size();i++){
     int p=q[i],dep=seen[p],m=p/V,t=p/(K*K)%2,u=p/K%K,v=p%K,y=t?v:u;
     auto &o=w[m];
     if(mask==0)max_d_m0=max(max_d_m0,dep); else max_d_nz=max(max_d_nz,dep); B occ=pairmask[u]|pairmask[v];
     for(int x:{a[y],b[y]}){
       B dest=o.adj[x]&o.ok[t]&~occ;
       int other=x^a[y]^b[y];
       while(dest){
         int j=id[other][pop(dest)],k=t?pos(m,0,u,j):pos(m,1,j,v);
         if(seen[k]==255){seen[k]=dep+1;q.push_back(k);}
       }
     }
     for(int j=0;j<o.n[t];j++)if(!(occ&o.block[t][j])){
       int mm=o.next[t][j],k=pos(mm,1-t,u,v);
       if(seen[k]==255){if(w[mm].mask==mask){seen[k]=dep+1;q.push_back(k);}else{assert(w[mm].mask>mask);seen[k]=0;}}
     }
   }
   total+=q.size();
 }
 long long candidates=0,bad=0,impossible=0,fallback_cnt=0; int max_fb_m0=0, max_fb_nz=0;
 for(int m=0;m<M;m++){
   auto&o=w[m];
   for(int u=0;u<K;u++)if((pairmask[u]&o.land)&&!(pairmask[u]&~o.ok[0]&~o.land)){
     for(int v=0;v<K;v++)if(!(pairmask[v]&(pairmask[u]|~o.ok[1]))){
        candidates++;
        if(seen[pos(m,1,u,v)]!=255)continue;
        bool got=false,legal=false; int best_fb=255;
        B z=pairmask[u]&o.land;
        while(z){
           int i=pop(z),other=a[u]^b[u]^i;
           if(!(o.ok[0]&bit(other)))continue;
           B h=o.adj[i]&o.ok[0]&~(pairmask[u]|pairmask[v]);
           if(h)legal=true;
           while(h){int qd=seen[pos(m,0,id[other][pop(h)],v)]; if(qd!=255){got=true; best_fb=min(best_fb,qd);}}
        }
        if(!legal)impossible++;
        else if(!got){bad++;} else {fallback_cnt++; int fbd=best_fb+1; if(o.mask==0)max_fb_m0=max(max_fb_m0,fbd); else max_fb_nz=max(max_fb_nz,fbd);}
     }
   }
 }
 cout<<argv[1]<<" "<<loss<<" "<<max_d_m0<<" "<<max_d_nz<<" fb_cnt="<<fallback_cnt<<" max_fb_m0="<<max_fb_m0<<" max_fb_nz="<<max_fb_nz<<endl;
}
