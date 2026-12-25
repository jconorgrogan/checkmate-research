#include <bits/stdc++.h>
using namespace std;
using U=uint64_t;
constexpr int N=41,K=N*(N-1)/2,V=K*K;
int sq[N],ix[64],a[K],b[K],pi[N][N];
U pairmask[K],adj[N],safe[2],rookmask[8];
U bit(int n){return U(1)<<n;}
int pop(U &n){auto q=__builtin_ctzll(n);n&=n-1;return q;}
bool jump(int x,int y){return abs(x/8-y/8)*abs(x%8-y%8)==2;}
int main(int argc,char**argv){
 assert(argc==3);
 int g=atoi(argv[1]),reserve=atoi(argv[2]),fr=reserve?1<<(reserve-1):0;
 assert(g==22||g==30);
 fill(ix,ix+64,-1);int n=0;
 for(int s=16;s<48;s++)sq[n]=s,ix[s]=n++;
 for(int s:{57,62,1,6,5,56,63,0,14})sq[n]=s,ix[s]=n++;
 assert(n==N);
 for(int x=0;x<N;x++){
   for(int y=0;y<N;y++)if(jump(sq[x],sq[y]))adj[x]|=bit(y);
   for(int t=0;t<2;t++)if(!jump(sq[x],t?60:4))safe[t]|=bit(x);
 }
 int p=0;
 for(int x=0;x<N;x++)for(int y=x+1;y<N;y++){
  a[p]=x;b[p]=y;pairmask[p]=bit(x)|bit(y);pi[x][y]=pi[y][x]=p++;
 }
 int corner[]={56,63,0},home[]={57,62,1};
 for(int r=0;r<8;r++)for(int k=0;k<3;k++)rookmask[r]|=bit(ix[(r>>k)&1?home[k]:corner[k]]);
 int bishop[]={ix[5],ix[14],ix[23]};
 // Track min quiet clock since last reset (pawn push or capture) for each starter!
 // In pre: start at clock 0; capture resets to 0. We only need reachability to seed post (because g2-g3/g2-g4 RESETS clock to 0!).
 vector<uint8_t> pre(32*V);
 vector<uint8_t> post_d[2];
 post_d[0].assign(64*V, 255);
 post_d[1].assign(64*V, 255);
 deque<int> dq;
 vector<int> q;
 auto put_pre=[&](int r,int h,int t,int u,int v,int st){
   int k=((r*2+h)*2+t)*V+u*K+v;
   if(pre[k]&st)return;
   pre[k]|=st;
   q.push_back(k);
 };
 for(int st:{1,2}){
  int si=st-1;
  put_pre(0,0,st==2,pi[ix[57]][ix[62]],pi[ix[1]][ix[6]],st);
  for(size_t qi=0;qi<q.size();qi++){
   int key=q[qi],u=key/K%K,v=key%K,t=key/V%2,h=key/(2*V)%2,r=key/(4*V);
   U occ=pairmask[u]|pairmask[v]|rookmask[r]|bit(ix[14]);
   U free=~(occ|(!h?bit(ix[5]):0));
   int z=t?v:u;
   for(int x:{a[z],b[z]}){
    U dst=adj[x]&safe[t]&(free|(!t&&!h?bit(ix[5]):0));
    while(dst){int d=pop(dst),j=pi[a[z]^b[z]^x][d];put_pre(r,h||d==ix[5],1-t,t?u:j,t?j:v,st);}
   }
   for(int k=0;k<3;k++)if(((k==2)==t)&&!((1<<k)&fr)){
    int d=ix[(r>>k)&1?corner[k]:home[k]];
    if(free&bit(d))put_pre(r^(1<<k),h,1-t,u,v,st);
   }
   if(t&&(free&bit(ix[g]))&&(g==22||(free&bit(ix[22])))){
     // Pawn move g2-g3/g2-g4 resets clock to 0!
     int pk=((r*4+(h?3:0))*2+0)*V+u*K+v;
     post_d[si][pk]=0;
   }
  }
  q.clear();
 }
 pre.clear();pre.shrink_to_fit();
 // Phase 1: BFS over h < 3 (before bishop capture) to compute exact clocks & seed h==3 at clock 0 on capture!
 // Phase 2: BFS over h == 3 (after bishop capture) from all clock==0 seeds (both pre-captured and post-captured)!
 for(int si:{0,1}){
  vector<int> bq;
  // Phase 1: h < 3
  for(int r=0;r<8;r++)for(int h=0;h<3;h++)for(int t=0;t<2;t++)
    for(int uv=0;uv<V;uv++){
      int k=((r*4+h)*2+t)*V+uv;
      if(post_d[si][k]==0)bq.push_back(k);
    }
  for(size_t bi=0;bi<bq.size();bi++){
    int key=bq[bi], c=post_d[si][key];
    int u=key/K%K,v=key%K,t=key/V%2,h=key/(2*V)%4,r=key/(8*V);
    assert(h<3);
    U occ=pairmask[u]|pairmask[v]|rookmask[r]|bit(ix[g]),bish=bit(bishop[h]);
    U free=~(occ|bish);
    int z=t?v:u;
    auto relax=[&](int nr,int nh,int nt,int nu,int nv,int nc){
      int nk=((nr*4+nh)*2+nt)*V+nu*K+nv;
      if(nc<post_d[si][nk]){
        post_d[si][nk]=nc;
        if(nh<3)bq.push_back(nk);
      }
    };
    for(int x:{a[z],b[z]}){
     U dst=adj[x]&safe[t]&(free|(t?0:bish));
     while(dst){
       int d=pop(dst),j=pi[a[z]^b[z]^x][d];
       bool cap=(bit(d)&bish)!=0;
       relax(r,cap?3:h,1-t,t?u:j,t?j:v,cap?0:c+1);
     }
    }
    for(int k=0;k<3;k++)if(((k==2)==t)&&!((1<<k)&fr)){
     int d=ix[(r>>k)&1?corner[k]:home[k]];
     if(free&bit(d))relax(r^(1<<k),h,1-t,u,v,c+1);
    }
    if(t)for(int j=0;j<3;j++)if(j!=h&&(free&bit(bishop[j]))&&(h==1||j==1||(free&bit(bishop[1]))))
      relax(r,j,0,u,v,c+1);
  }
  // Phase 2: h == 3 (capture already spent! Every move here is quiet: +1 clock!)
  bq.clear();
  for(int r=0;r<8;r++)for(int t=0;t<2;t++)
    for(int uv=0;uv<V;uv++){
      int k=((r*4+3)*2+t)*V+uv;
      if(post_d[si][k]==0)bq.push_back(k);
    }
  for(size_t bi=0;bi<bq.size();bi++){
    int key=bq[bi], c=post_d[si][key];
    int u=key/K%K,v=key%K,t=key/V%2,r=key/(8*V);
    U occ=pairmask[u]|pairmask[v]|rookmask[r]|bit(ix[g]);
    U free=~occ;
    int z=t?v:u;
    auto relax=[&](int nr,int nt,int nu,int nv){
      int nk=((nr*4+3)*2+nt)*V+nu*K+nv;
      if(c+1<post_d[si][nk]){post_d[si][nk]=c+1;bq.push_back(nk);}
    };
    for(int x:{a[z],b[z]}){
     U dst=adj[x]&safe[t]&free;
     while(dst){
       int d=pop(dst),j=pi[a[z]^b[z]^x][d];
       relax(r,1-t,t?u:j,t?j:v);
     }
    }
    for(int k=0;k<3;k++)if(((k==2)==t)&&!((1<<k)&fr)){
     int d=ix[(r>>k)&1?corner[k]:home[k]];
     if(free&bit(d))relax(r^(1<<k),1-t,u,v);
    }
  }
 }
 int max_c_paired=0, max_c_cast=0;
 long long paired_cnt=0, one_cnt=0;
 for(int r=0;r<8;r++)if(!(r&fr)){
  U block=rookmask[r]|bit(ix[14])|bit(ix[22])|bit(ix[g]);
  for(int u=0;u<K;u++)if(!(pairmask[u]&(block|~safe[0])))
  for(int v=0;v<K;v++)if(!(pairmask[v]&(block|pairmask[u]|~safe[1]))){
   int k=((r*4+3)*2)*V+u*K+v;
   int d0=post_d[0][k], d1=post_d[1][k];
   if(d0<255 && d1<255){paired_cnt++; max_c_paired=max(max_c_paired,max(d0,d1));}
   else if(d0<255 || d1<255) one_cnt++;
  }
 }
 for(int r=0;r<8;r++)if(!(r&fr)){
  U block=rookmask[r]|bit(ix[g])|bit(ix[5])|bit(ix[6]);
  U attacked=0;
  for(int k=0;k<N;k++)if(jump(sq[k],4)||jump(sq[k],5)||jump(sq[k],6))attacked|=bit(k);
  for(int u=0;u<K;u++)if(!(pairmask[u]&(block|attacked)))
    for(int v=0;v<K;v++)if(!(pairmask[v]&(block|pairmask[u]|~safe[1]))){
      int k=((r*4+3)*2+1)*V+u*K+v;
      int d0=post_d[0][k], d1=post_d[1][k];
      if(d0<255 && d1<255) max_c_cast=max(max_c_cast,max(d0,d1));
    }
 }
 cout<<"br2 g="<<g<<" res="<<reserve<<" paired="<<paired_cnt<<" one="<<one_cnt
     <<" max_clock_push="<<max_c_paired<<" max_clock_castle="<<max_c_cast<<"\n";
}
