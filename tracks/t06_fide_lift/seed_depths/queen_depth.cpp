#ifdef NDEBUG
#error Keep assertions
#endif
#include<bits/stdc++.h>
using namespace std;
using U=uint64_t;
U bit(int v){return 1ULL<<v;}
int pop(U&u){int k=__builtin_ctzll(u);u&=u-1;return k;}
constexpr int K=666;
U pairs[K],adj[32][37],ok[32][2];
int a[K],b[K],id[37][37],corner[]={56,63,0,7},sq[32][37],slot[32][64];
bool jump(int i,int j){return abs(i/8-j/8)*abs(i%8-j%8)==2;}
int key(int m,int t,int u,int v){return ((m*2+t)*K+u)*K+v;}
int idx(int m,U mask){int i=slot[m][pop(mask)],j=slot[m][pop(mask)];assert(i>=0&&j>=0&&!mask);return id[i][j];}
int main(int argc,char**argv){
 assert(argc==3);
 int d=atoi(argv[1]),l=d<32,s=(l?8:48)+d%8;
 int x=argv[2][0]-48,y=argv[2][1]-48;
 int frozen=(x?1<<(x-1):0)|(y?1<<(y+1):0)|(y?16:0);
 int z=0;
 for(int i=0;i<37;i++)for(int j=i+1;j<37;j++){
   pairs[z]=bit(i)|bit(j);id[i][j]=id[j][i]=z;a[z]=i;b[z++]=j;
 }
 assert(z==K);
 for(int m=0;m<32;m++)if(!(m&frozen)){
    auto q=sq[m];for(int k=0;k<32;k++)q[k]=16+k;
    q[d-16]=s;
    for(int j=0;j<4;j++)q[32+j]=corner[j]^1^((m>>j)&1);
    q[36]=(m&16)?4:3;
    fill(slot[m],slot[m]+64,-1);
    for(int k=0;k<37;k++){
        assert(slot[m][q[k]]<0);slot[m][q[k]]=k;
        for(int t:{0,1})if(!jump(q[k],t?60:((m&16)?3:4)))ok[m][t]|=bit(k);
        for(int j=0;j<37;j++)if(jump(q[k],q[j]))adj[m][k]|=bit(j);
    }
 }
 vector<uint8_t> dist(32*2*K*K, 255);vector<int> q;q.reserve(24000000);
 auto add=[&](int m,int t,int u,int v,int c){
    int k=key(m,t,u,v);
    if(dist[k]==255){dist[k]=c;q.push_back(k);}
 };
 int m,dd;string tag;U up,lo;
 while(cin>>tag>>dd>>m>>up>>lo)if(tag==argv[2]&&dd==d){
    assert(!(m&frozen)&&!(up&lo));
    int u=idx(m,up),v=idx(m,lo);
    assert(!(pairs[u]&~ok[m][0])&&!(pairs[v]&~ok[m][1]));
    add(m,1,u,v,0);
 }
 assert(q.size());
 int max_all=0;
 for(size_t k=0;k<q.size();k++){
    int w=q[k],c=dist[w],m=w/(K*K*2),t=w/(K*K)%2,u=w/K%K,v=w%K,n=t?v:u;
    max_all=max(max_all,c);
    U occ=pairs[u]|pairs[v];
    for(int j:{a[n],b[n]}){
       U moves=adj[m][j]&ok[m][t]&~occ;
       while(moves){
          int nn=id[pop(moves)][a[n]^b[n]^j];
          add(m,1-t,t?u:nn,t?nn:v,c+1);
       }
    }
    for(int i=2*t;i<2*t+2;i++)if(!(frozen&bit(i))&&!(occ&bit(32+i)))add(m^bit(i),1-t,u,v,c+1);
    if(t&&!y&&!(occ&bit(36))&&!(pairs[u]&~ok[m^16][0]))add(m^16,0,u,v,c+1);
 }
 long long count=0,miss=0;
 int max_target=0;
 U exclude=bit(d-16);
 if(abs(d-s)==16)exclude|=bit((s+d)/2-16);
 for(m=0;m<32;m++)if(!(m&frozen))for(int u=0;u<K;u++)if(!(pairs[u]&(exclude|~ok[m][0])))
 for(int v=0;v<K;v++)if(!(pairs[v]&(exclude|~ok[m][1]|pairs[u]))){
    count++;
    uint8_t dv=dist[key(m,1-l,u,v)];
    if(dv==255)miss++;
    else max_target=max(max_target,(int)dv);
 }
 cout<<argv[2]<<" "<<d<<" "<<q.size()<<" "<<count<<" "<<miss<<" "<<max_all<<" "<<max_target<<"\n";
}
