#ifdef NDEBUG
#error assertions required
#endif
#include<bits/stdc++.h>
using namespace std;
using U=uint64_t;
U bit(int v){return 1ULL<<v;}
int pop(U&u){int k=__builtin_ctzll(u);u&=u-1;return k;}
constexpr int K=666;
U pairs[K],adj[16][37],ok[16][2];
int a[K],b[K],id[37][37],corner[]={56,63,0,7};
bool jump(int i,int j){return abs(i/8-j/8)*abs(i%8-j%8)==2;}
int key(int m,int t,int u,int v){return ((m*2+t)*K+u)*K+v;}
int main(int argc,char**argv){
 assert(argc==4);
 int x=atoi(argv[1]),y=atoi(argv[2]),lost=atoi(argv[3]);
 int frozen=(x?1<<(x-1):0)|(y?1<<(y+1):0);
 assert((lost==2||lost==3)&&!(frozen>>lost&1));
 frozen|=1<<lost;
 int z=0;
 for(int i=0;i<37;i++)for(int j=i+1;j<37;j++){
   pairs[z]=bit(i)|bit(j);id[i][j]=id[j][i]=z;a[z]=i;b[z++]=j;
 }
 assert(z==K);
 for(int m=0;m<16;m++)if(!(m&frozen)){
    int s[37];for(int k=0;k<32;k++)s[k]=16+k;
    for(int j=0;j<4;j++)s[32+j]=corner[j]^1^((m>>j)&1);
    s[36]=corner[lost];
    for(int k=0;k<37;k++){
        for(int t:{0,1})if(!jump(s[k],t?60:4))ok[m][t]|=bit(k);
        for(int j=0;j<37;j++)if(jump(s[k],s[j]))adj[m][k]|=bit(j);
    }
 }
 vector<uint8_t> seen(16*2*K*K, 255); int maxd=0;vector<int> q;
 auto add=[&](int m,int t,int u,int v,int d){
    int k=key(m,t,u,v);
    if(seen[k]==255){seen[k]=d;q.push_back(k);}
 };
 for(int t:{0,1})add(0,t,id[32][33],id[34][35],0);
 for(size_t k=0;k<q.size();k++){
    int w=q[k],dep=seen[w],m=w/(K*K*2),t=w/(K*K)%2,u=w/K%K,v=w%K,n=t?v:u;
    maxd=max(maxd,dep); U occ=pairs[u]|pairs[v];
    for(int s:{a[n],b[n]}){
       U moves=adj[m][s]&ok[m][t]&~occ;
       while(moves){
          int nn=id[pop(moves)][a[n]^b[n]^s];
          add(m,1-t,t?u:nn,t?nn:v,dep+1);
       }
    }
    for(int i=2*t;i<2*t+2;i++)if(!(frozen&bit(i))&&!(occ&bit(32+i)))add(m^bit(i),1-t,u,v,dep+1);
 }
 long long count=0,miss=0,impossible=0;
 for(int m=0;m<16;m++)if(!(m&frozen))for(int u=0;u<K;u++)if((pairs[u]&(bit(36)|bit(32+lost)))&&!(pairs[u]&~ok[m][0]))
 for(int v=0;v<K;v++)if(!(pairs[v]&(~ok[m][1]|pairs[u]))){
    count++;
    if(seen[key(m,1,u,v)]==255){
        bool origin=false;
        for(int k:{a[u],b[u]})if(k==36||k==32+lost){
            if(adj[m][k]&ok[m][0]&~(pairs[u]|pairs[v]))origin=true;
        }
        if(origin)miss++;else impossible++;
    }
 }
 cout<<x<<y<<" "<<lost<<" "<<count<<" "<<impossible<<" "<<miss<<" maxd="<<maxd<<endl;
 assert(miss==0);
}
