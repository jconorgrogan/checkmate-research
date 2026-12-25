#include <bits/stdc++.h>
using namespace std;
using U=uint64_t;
U bit(int square){return U(1)<<square;}
int pop(U &squares){int i=__builtin_ctzll(squares);squares&=squares-1;return i;}
constexpr int N=47,K=N*(N-1)/2,V=K*K;
int first[K],second[K],pair_id[N][N],index_of[64];
U pairs[K],adj[N],base_safe[2],castle_safe,h1_safe,h2_safe;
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
   if(!jump(square[i],4)&&!jump(square[i],5)&&!jump(square[i],6))castle_safe|=bit(i);
   if(!jump(square[i],7))h1_safe|=bit(i);
   if(!jump(square[i],15))h2_safe|=bit(i);
 }
}
struct Rooks{ U blocked=0; int next[3][3]; vector<uint8_t> d[2][4]; }; // d[start][2*spent+t]
struct Layer{ U blocked=0; array<Rooks,27> rooks; };
int main(int argc,char**argv){
 assert(argc==3);
 int reserve=atoi(argv[1]),allowed=atoi(argv[2]);
 int freeze=reserve?1<<(reserve-1):0;
 init();
 array<Layer,64> layers;
 const int bishop=index_of[5],g1=index_of[6];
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
       bool vertical=m&bit(rook_pawn[w]),frozen=freeze&bit(w);
       if((q==2&&!vertical)||(q&&frozen))valid=false;
       row.blocked|=bit(index_of[rook_square(w,q)]);
       for(int c=0;c<3;c++)row.next[w][c]=(c==q||(c&&q)||(c==2&&!vertical)||frozen)?-1:r+(c-q)*power[w];
     }
     if(valid)for(int st=0;st<2;st++)for(int g=0;g<4;g++)row.d[st][g].assign(V,255);
   }
 }
 // Seed m=0
 for(int st=0;st<2;st++)layers[0].rooks[0].d[st][st][pair_id[index_of[57]][index_of[62]]*K+pair_id[index_of[1]][index_of[6]]]=0;
 int global_max_pre_h0=0, global_max_pre_h1=0, global_max_castle=0;
 long long tot_castle=0;
 for(int m=0;m<64;m++)if(!(m&~allowed)){
   auto &layer=layers[m];
   for(int st=0;st<2;st++){
     // Phase 0: spent=0
     vector<int> q;
     for(int r=0;r<27;r++)if(!layer.rooks[r].d[st][0].empty())
       for(int t=0;t<2;t++)for(int i=0;i<V;i++)if(layer.rooks[r].d[st][t][i]==0)q.push_back((2*r+t)*V+i);
     for(size_t qi=0;qi<q.size();qi++){
       int key=q[qi],r=key/(2*V),t=key/V%2,u=key/K%K,v=key%K,y=t?v:u;
       auto &row=layer.rooks[r];
       int c=row.d[st][t][u*K+v];
       global_max_pre_h0=max(global_max_pre_h0,c);
       U occ=pairs[u]|pairs[v],free=~(occ|row.blocked|layer.blocked);
       for(int x:{first[y],second[y]}){
         U dest=adj[x]&base_safe[t]&free;
         while(dest){
           int d=pop(dest);
           if(d==bishop&&t)continue;
           int nn=pair_id[x^first[y]^second[y]][d];
           int nu=t?u:nn, nv=t?nn:v;
           if(d==bishop){
             // Capture resets clock to 0 in spent=1!
             row.d[st][2+(1-t)][nu*K+nv]=0;
           }else if(c+1<row.d[st][1-t][nu*K+nv]){
             row.d[st][1-t][nu*K+nv]=c+1;
             q.push_back((2*r+(1-t))*V+nu*K+nv);
           }
         }
       }
       for(int w=0;w<3;w++)if((w==2)==t)for(int cc=0;cc<3;cc++){
         int rr=row.next[w][cc];
         if(rr>=0&&(free&bit(index_of[rook_square(w,cc)]))){
           if(c+1<layer.rooks[rr].d[st][1-t][u*K+v]){
             layer.rooks[rr].d[st][1-t][u*K+v]=c+1;
             q.push_back((2*rr+(1-t))*V+u*K+v);
           }
         }
       }
       for(int p=t*3;p<t*3+3;p++)if((allowed&~m)&bit(p)){
         int next=m|bit(p),d=index_of[pawn_home[p]+(t?8:-8)];
         if(free&bit(d))layers[next].rooks[r].d[st][1-t][u*K+v]=0;
       }
     }
     // Phase 1: spent=1
     q.clear();
     for(int r=0;r<27;r++)if(!layer.rooks[r].d[st][2].empty())
       for(int t=0;t<2;t++)for(int i=0;i<V;i++)if(layer.rooks[r].d[st][2+t][i]==0)q.push_back((2*r+t)*V+i);
     for(size_t qi=0;qi<q.size();qi++){
       int key=q[qi],r=key/(2*V),t=key/V%2,u=key/K%K,v=key%K,y=t?v:u;
       auto &row=layer.rooks[r];
       int c=row.d[st][2+t][u*K+v];
       global_max_pre_h1=max(global_max_pre_h1,c);
       U occ=pairs[u]|pairs[v],free=~(occ|row.blocked|layer.blocked);
       for(int x:{first[y],second[y]}){
         U dest=adj[x]&base_safe[t]&free;
         while(dest){
           int d=pop(dest),nn=pair_id[x^first[y]^second[y]][d];
           int nu=t?u:nn, nv=t?nn:v;
           if(c+1<row.d[st][2+(1-t)][nu*K+nv]){
             row.d[st][2+(1-t)][nu*K+nv]=c+1;
             q.push_back((2*r+(1-t))*V+nu*K+nv);
           }
         }
       }
       for(int w=0;w<3;w++)if((w==2)==t)for(int cc=0;cc<3;cc++){
         int rr=row.next[w][cc];
         if(rr>=0&&(free&bit(index_of[rook_square(w,cc)]))){
           if(c+1<layer.rooks[rr].d[st][2+(1-t)][u*K+v]){
             layer.rooks[rr].d[st][2+(1-t)][u*K+v]=c+1;
             q.push_back((2*rr+(1-t))*V+u*K+v);
           }
         }
       }
       for(int p=t*3;p<t*3+3;p++)if((allowed&~m)&bit(p)){
         int next=m|bit(p),d=index_of[pawn_home[p]+(t?8:-8)];
         if(free&bit(d))layers[next].rooks[r].d[st][2+(1-t)][u*K+v]=0;
       }
     }
   }
   // Measure max clock on all castle endpoints (spent=1, t=1)
   for(int r=0;r<27;r++)if(!layer.rooks[r].d[0][3].empty()){
     const auto &row=layer.rooks[r];
     U open=~(row.blocked|layer.blocked|bit(bishop)|bit(g1));
     for(int u=0;u<K;u++)if(!(pairs[u]&~(open&castle_safe)))
     for(int v=0;v<K;v++)if(!(pairs[v]&~(open&~pairs[u]))){
       int d0=row.d[0][3][u*K+v], d1=row.d[1][3][u*K+v];
       if(d0<255||d1<255){
         tot_castle++;
         int mx=0;
         if(d0<255)mx=max(mx,d0);
         if(d1<255)mx=max(mx,d1);
         global_max_castle=max(global_max_castle,mx);
       }
     }
   }
   for(auto &row:layer.rooks)for(int st=0;st<2;st++)for(int g=0;g<4;g++)vector<uint8_t>().swap(row.d[st][g]);
 }
 cout<<"expandf res="<<reserve<<" allowed="<<allowed<<" tot_castle="<<tot_castle
     <<" max_pre_h0="<<global_max_pre_h0<<" max_pre_h1="<<global_max_pre_h1
     <<" max_castle_pre_clock="<<global_max_castle<<"\n";
}
