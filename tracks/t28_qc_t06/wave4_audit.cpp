#include <bits/stdc++.h>
using namespace std;
using U=uint64_t;
U bit(int square){return U(1)<<square;}
int pop(U &squares){int i=__builtin_ctzll(squares);squares&=squares-1;return i;}
constexpr int N=47,K=N*(N-1)/2,V=K*K;
int first[K],second[K],pair_id[N][N],index_of[64];
U pairs[K],adj[N],base_safe[2];
int square[N];
int pawn_home[]={48,55,53,8,15,13};
int rook_home[]={56,63,0};
int rook_horizontal[]={57,62,1};
int rook_pawn[]={0,1,3};
bool jump(int s,int t){return abs(s/8-t/8)*abs(s%8-t%8)==2;}
int rook_state(int code,int rook){while(rook--)code/=3;return code%3;}
int rook_square(int rook,int state){
 if(state==0)return rook_home[rook];
 if(state==1)return rook_horizontal[rook];
 return pawn_home[rook_pawn[rook]];
}
void init(){
 fill(index_of,index_of+64,-1);
 int n=0;
 auto include=[&](int s){square[n]=s;index_of[s]=n++;};
 for(int s=16;s<48;s++)include(s);
 for(int s:{57,62,1,6,5,48,55,53,8,15,13,56,63,0,7})include(s);
 assert(n==N);
 int k=0;
 for(int i=0;i<N;i++)for(int j=i+1;j<N;j++){
   first[k]=i;second[k]=j;pairs[k]=bit(i)|bit(j);pair_id[i][j]=pair_id[j][i]=k++;
 }
 for(int i=0;i<N;i++){
   for(int j=0;j<N;j++)if(jump(square[i],square[j]))adj[i]|=bit(j);
   for(int t=0;t<2;t++)if(!jump(square[i],t?60:4))base_safe[t]|=bit(i);
 }
}
struct Rooks{ U blocked=0; int next[3][3]; vector<uint8_t> seen; };
struct Layer{ U blocked=0; array<Rooks,27> rooks; };
int main(){
 int allowed=59;
 init();
 array<Layer,64> layers;
 const int bishop=index_of[5];
 const int power[]={1,3,9};
 for(int m=0;m<64;m++)if(!(m&~allowed)){
   auto &layer=layers[m];
   layer.blocked=bit(index_of[7]);
   for(int p=0;p<6;p++){
     int s=pawn_home[p];
     if(m&bit(p))s+=p>=3?8:-8;
     layer.blocked|=bit(index_of[s]);
   }
   for(int r=0;r<27;r++){
     auto &row=layer.rooks[r];
     bool valid=true;
     for(int w=0;w<3;w++){
       int q=rook_state(r,w);
       bool vertical=m&bit(rook_pawn[w]);
       if(q==2&&!vertical)valid=false;
       row.blocked|=bit(index_of[rook_square(w,q)]);
       for(int c=0;c<3;c++)row.next[w][c]=(c==q||(c&&q)||(c==2&&!vertical))?-1:r+(c-q)*power[w];
     }
     if(valid)row.seen.resize(V);
   }
 }
 auto get=[](const Rooks &row,int spent,int t,int u,int v){return (row.seen[u*K+v]>>(4*spent+2*t))&3;};
 vector<int> queue;
 auto insert=[&](int m,int r,int spent,int t,int u,int v,int start,bool enqueue){
   auto &cell=layers[m].rooks[r].seen[u*K+v];
   int flag=1<<(4*spent+2*t+start);
   if(cell&flag)return;
   cell|=flag;
   if(enqueue)queue.push_back(((r*2+spent)*2+t)*V+u*K+v);
 };
 for(int start=0;start<2;start++)insert(0,0,0,start,pair_id[index_of[57]][index_of[62]],pair_id[index_of[1]][index_of[6]],start,false);
 U area=0, king_adj[N]{};
 for(int i=0;i<N;i++)if(square[i]>=32)area|=bit(i);
 for(int i=0;i<N;i++)for(int j=0;j<N;j++)
    if(i!=j && max(abs(square[i]/8-square[j]/8),abs(square[i]%8-square[j]%8))==1)king_adj[i]|=bit(j);
 U f7=bit(index_of[53]),f6=bit(index_of[45]);
 auto king_odd_len=[&](U occupied,int v1,int v2)->int{
    U unsafe=0;
    for(int x:{first[v1],second[v1],first[v2],second[v2]})unsafe|=adj[x];
    U valid=area&~(occupied|unsafe);
    if(!(valid&f7))return -1;
    U vis[2]={f7, 0}, frontier=f7;
    for(int d=1;d<=20;d++){
       U nxt=0, cur=frontier;
       while(cur){int sq=pop(cur); nxt|=king_adj[sq]&valid;}
       nxt&=~vis[d&1];
       if((d&1)&&(nxt&f7))return d+2;
       vis[d&1]|=nxt; frontier=nxt;
       if(!frontier)break;
    }
    return -1;
 };
 int max_king_steps=0, max_post_h0=0, max_post_h1=0, max_all_h0_t0=0, max_all_h1_t0=0, max_stage_h0_t0=0, max_stage_h0_t1=0, max_stage_h1_t0=0, max_stage_h1_t1=0;
 long long tot_paired[2]={0,0}, tot_miss[2]={0,0};
 vector<vector<uint8_t>> previous[2];
 for(int m=0;m<64;m++)if(!(m&~allowed)){
   auto &layer=layers[m];
   for(int start=0;start<2;start++){
     queue.clear();
     for(int r=0;r<27;r++)if(!layer.rooks[r].seen.empty()){
       const auto &seen=layer.rooks[r].seen;
       for(int i=0;i<V;i++)if(seen[i]&(0x55<<start))
         for(int group=0;group<4;group++)if(seen[i]&(1<<(2*group+start)))queue.push_back((4*r+group)*V+i);
     }
     for(size_t i=0;i<queue.size();i++){
       int key=queue[i],r=key/(4*V),spent=key/(2*V)%2,t=key/V%2,u=key/K%K,v=key%K,y=t?v:u;
       auto &row=layer.rooks[r];
       U occ=pairs[u]|pairs[v],free=~(occ|row.blocked|layer.blocked);
       for(int x:{first[y],second[y]}){
         U dest=adj[x]&base_safe[t]&free;
         while(dest){
           int d=pop(dest);
           if(!spent&&d==bishop&&t)continue;
           int nn=pair_id[x^first[y]^second[y]][d];
           insert(m,r,spent||d==bishop,1-t,t?u:nn,t?nn:v,start,true);
         }
       }
       for(int w=0;w<3;w++)if((w==2)==t)for(int c=0;c<3;c++){
         int rr=row.next[w][c];
         if(rr>=0&&(free&bit(index_of[rook_square(w,c)])))insert(m,rr,spent,1-t,u,v,start,true);
       }
       for(int p=t*3;p<t*3+3;p++)if((allowed&~m)&bit(p)){
         int next=m|bit(p),d=index_of[pawn_home[p]+(t?8:-8)];
         if(free&bit(d))insert(next,r,spent,1-t,u,v,start,false);
       }
     }
   }
   // Exact same seeding logic as export.cpp, tracking exact BFS depth from each seed!
   // Since seeds are added per component, each BFS only visits its own unvisited component (linear total time!).
   vector<vector<array<uint8_t,4>>> dist(27);
   vector<vector<uint8_t>> both(27);
   for(int r=0;r<27;r++)if(!layer.rooks[r].seen.empty()){
     dist[r].assign(V,{255,255,255,255});
     both[r].resize(V);
   }
   // Queue of (key, clock) for component BFS (at most 1 capture reset inside component, handled via second queue!)
   queue.clear();
   vector<int> cap_seeds;
   auto put_both=[&](int r,int spent,int t,int u,int v,int c){
     int g=2*spent+t;
     if(c<dist[r][u*K+v][g]){
       dist[r][u*K+v][g]=c;
       both[r][u*K+v]|=(1<<g);
       if(c==0 && spent==1)cap_seeds.push_back((4*r+g)*V+u*K+v);
       else queue.push_back((4*r+g)*V+u*K+v);
     }
   };
   auto propagate=[&](){
     // First drain queue (preserving exact BFS order for fixed seed clock!)
     for(size_t i=0;i<queue.size();i++){
       int key=queue[i],r=key/(4*V),g=key/V%4,spent=g/2,t=g%2,u=key/K%K,v=key%K,y=t?v:u;
       int c=dist[r][u*K+v][g];
       auto &row=layer.rooks[r];
       U occ=pairs[u]|pairs[v],free=~(occ|row.blocked|((layer.blocked&~f7)|f6));
       for(int x:{first[y],second[y]}){
         U dest=adj[x]&base_safe[t]&free;
         while(dest){
           int d=pop(dest);
           if(!spent&&d==bishop&&t)continue;
           int nn=pair_id[x^first[y]^second[y]][d];
           bool cap=(!spent && d==bishop);
           put_both(r,spent||cap,1-t,t?u:nn,t?nn:v,cap?0:c+1);
         }
       }
       for(int w=0;w<3;w++)if((w==2)==t)for(int cc=0;cc<3;cc++){
         int rr=row.next[w][cc];
         if(rr>=0&&(free&bit(index_of[rook_square(w,cc)])))put_both(rr,spent,1-t,u,v,c+1);
       }
     }
     queue.clear();
     // Then drain cap_seeds (clock=0 after Nxf1!)
     for(size_t i=0;i<cap_seeds.size();i++){
       int key=cap_seeds[i],r=key/(4*V),g=key/V%4,t=g%2,u=key/K%K,v=key%K,y=t?v:u;
       int c=dist[r][u*K+v][g];
       auto &row=layer.rooks[r];
       U occ=pairs[u]|pairs[v],free=~(occ|row.blocked|((layer.blocked&~f7)|f6));
       for(int x:{first[y],second[y]}){
         U dest=adj[x]&base_safe[t]&free;
         while(dest){
           int d=pop(dest);
           int nn=pair_id[x^first[y]^second[y]][d];
           int ng=2+(1-t), nu=t?u:nn, nv=t?nn:v;
           if(c+1<dist[r][nu*K+nv][ng]){
             dist[r][nu*K+nv][ng]=c+1;
             both[r][nu*K+nv]|=(1<<ng);
             cap_seeds.push_back((4*r+ng)*V+nu*K+nv);
           }
         }
       }
       for(int w=0;w<3;w++)if((w==2)==t)for(int cc=0;cc<3;cc++){
         int rr=row.next[w][cc];
         if(rr>=0&&(free&bit(index_of[rook_square(w,cc)]))){
           int ng=2+(1-t);
           if(c+1<dist[rr][u*K+v][ng]){
             dist[rr][u*K+v][ng]=c+1;
             both[rr][u*K+v]|=(1<<ng);
             cap_seeds.push_back((4*rr+ng)*V+u*K+v);
           }
         }
       }
     }
     cap_seeds.clear();
   };
   if((m&50)==50){
     auto &prior=previous[m&1];
     for(int r=0;r<27;r++)if(!prior[r].empty()){
       for(int u=0;u<K;u++)if(!(pairs[u]&bit(index_of[47])))
       for(int v=0;v<K;v++)if(!(pairs[v]&bit(index_of[47]))){
         int flag=prior[r][u*K+v];
         if(flag&1)put_both(r,0,1,u,v,0);
         if(flag&4)put_both(r,1,1,u,v,0);
       }
     }
     prior.clear();
     propagate();
   }
   for(int r=0;r<27;r++)if(!layer.rooks[r].seen.empty()){
     const auto &row=layer.rooks[r];
     U open=~(row.blocked|layer.blocked);
     for(int spent:{0,1}){
       U legal=open&~f6&(spent?~U(0):~bit(bishop));
       for(int u=0;u<K;u++)if(!(pairs[u]&~(legal&base_safe[0])))
       for(int v=0;v<K;v++)if(!(pairs[v]&~(legal&base_safe[1]&~pairs[u]))){
         int state=get(row,spent,0,u,v);
         if(!state || (both[r][u*K+v]&(1<<(2*spent+1))))continue;
         U fixed=(~open&~f7)|pairs[u]|f6;
         U free=legal&~(pairs[u]|pairs[v]);
         for(int x:{first[v],second[v]}){
           if(both[r][u*K+v]&(1<<(2*spent+1)))break;
           U dest=adj[x]&base_safe[1]&free;
           while(dest){
             int d=pop(dest),y=pair_id[x^first[v]^second[v]][d];
             if(!(get(row,spent,0,u,y)&(state^3)))continue;
             int ks=king_odd_len(fixed|pairs[v]|pairs[y],v,y);
             if(ks>0){
               max_king_steps=max(max_king_steps,ks);
               put_both(r,spent,1,u,v,2*ks);
               put_both(r,spent,0,u,v,2*ks+1);
               propagate();
               break;
             }
           }
         }
       }
     }
   }
   for(int r=0;r<27;r++)if(!layer.rooks[r].seen.empty()){
     const auto &row=layer.rooks[r];
     U open=~(row.blocked|layer.blocked);
     for(int spent:{0,1}){
       U legal=open&~f6&(spent?~U(0):~bit(bishop));
       for(int u=0;u<K;u++)if(!(pairs[u]&~(legal&base_safe[0])))
       for(int v=0;v<K;v++)if(!(pairs[v]&~(legal&base_safe[1]&~pairs[u]))){
         int state=get(row,spent,0,u,v);
         if(!state)continue;
         int c0=dist[r][u*K+v][2*spent+0];
         if(c0<255){ if(spent==0)max_all_h0_t0=max(max_all_h0_t0,c0); else max_all_h1_t0=max(max_all_h1_t0,c0); }
         int c=dist[r][u*K+v][2*spent+1];
         if(c<255){
           tot_paired[spent]++;
           if(spent==0)max_post_h0=max(max_post_h0,c);
           else max_post_h1=max(max_post_h1,c);
         }else{
           tot_miss[spent]++;
           for(int x:{first[v],second[v]}){
             U postfree=~(row.blocked|((layer.blocked&~f7)|f6)|pairs[u]|pairs[v]|(spent?0:bit(bishop)));
             U dst=postfree&base_safe[1];
             while(dst){
               int d=pop(dst),y=pair_id[x^first[v]^second[v]][d];
               int d_t0=dist[r][u*K+y][2*spent+0], d_t1=dist[r][u*K+y][2*spent+1];
               if(d_t0<255){ if(spent==0)max_stage_h0_t0=max(max_stage_h0_t0,d_t0); else max_stage_h1_t0=max(max_stage_h1_t0,d_t0); }
               if(d_t1<255){ if(spent==0)max_stage_h0_t1=max(max_stage_h0_t1,d_t1); else max_stage_h1_t1=max(max_stage_h1_t1,d_t1); }
             }
           }
         }
       }
     }
   }
   if((m&50)==48)previous[m&1]=std::move(both);
   for(auto &row:layer.rooks)vector<uint8_t>().swap(row.seen);
 }
 cout<<"wave4_bishop DONE! paired=("<<tot_paired[0]<<","<<tot_paired[1]<<") miss=("<<tot_miss[0]<<","<<tot_miss[1]<<")"
     <<" max_king_steps="<<max_king_steps<<" max_post_h0="<<max_post_h0<<" max_post_h1="<<max_post_h1<<" max_all_h0_t0="<<max_all_h0_t0<<" max_all_h1_t0="<<max_all_h1_t0<<" stage_h0=(t0:"<<max_stage_h0_t0<<",t1:"<<max_stage_h0_t1<<") stage_h1=(t0:"<<max_stage_h1_t0<<",t1:"<<max_stage_h1_t1<<")\n";
}
