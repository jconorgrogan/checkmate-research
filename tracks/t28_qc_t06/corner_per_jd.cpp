#include<bits/stdc++.h>
using namespace std;
using B=uint64_t;
B bit(int i){return 1ULL<<i;}
int pop(B&z){int i=__builtin_ctzll(z);z&=z-1;return i;}
int h[]={56,63,0,7};
B jump[64];
int main(){
 for(int i=0;i<64;i++)for(int j=0;j<64;j++)if(abs(i/8-j/8)*abs(i%8-j%8)==2)jump[i]|=bit(j);
 map<pair<int,int>,vector<tuple<int,B,B>>> seeds;
 int j,d,m;B u,v;
 while(cin>>j>>d>>m>>u>>v)seeds[{j,d}].push_back({m,u,v});
 int gmax=0, gmax_t=0;
 long long gtot=0, gmiss=0;
 for(int j:{0,1})for(int d=16;d<48;d++){
    int cap=j?46:41,home=j?55:48,side=d<32,src=(side?8:48)+d%8;
    if(abs(src-d)==8&&(d%8==0||d%8==7))continue;
    if(src==home||src==cap+8)continue;
    auto &in=seeds[{j,d}];assert(!in.empty());
    B slots[16]={};
    for(int m=0;m<16;m++)if(m&bit(j)){
        slots[m]=(0xffffffffULL<<16)^bit(cap)^bit(home)^bit(d)^bit(src);
        for(int k=0;k<4;k++)slots[m]|=bit(h[k]^1^((m>>k)&1));
    }
    using S=tuple<int,int,B,B>;
    vector<S> q;
    auto key=[](int m,int t,B u,B v){int a=pop(u),b=pop(u),c=pop(v);return ((((2*m+t)*64+a)*64+b)*64+c);};
    vector<uint8_t> dist(32*64*64*64, 255);
    auto add=[&](int m,int t,B u,B v,int c){int id=key(m,t,u,v);if(dist[id]==255){dist[id]=c;q.push_back({m,t,u,v});}};
    for(auto [m,u,v]:in)add(m,1,u,v,0);
    for(size_t k=0;k<q.size();k++){
       auto [m,t,u,v]=q[k];
       int c=dist[key(m,t,u,v)]; gmax=max(gmax,c);
       B n=t?v:u;
       while(n){int i=pop(n);B a=jump[i]&slots[m]&~(u|v)&~jump[t?60:4];while(a){B sh=bit(i)|bit(pop(a));add(m,1-t,t?u:u^sh,t?v^sh:v,c+1);}}
       for(int i=t*2;i<t*2+2;i++)if(i!=j&&!(bit(h[i]^1^((m>>i)&1))&(u|v)))add(m^int(bit(i)),1-t,u,v,c+1);
    }
    int dmax_t=0, dmiss=0;
    for(int m=0;m<16;m++)if(m&bit(j)){
       B avail=slots[m]&~bit(src); if(abs(src-d)==16)avail&=~bit((src+d)/2);
       B f=avail&~jump[4];
       while(f){int a=pop(f);B g=f;while(g){int b=pop(g);B u=bit(a)|bit(b);B e=avail&~jump[60]&~u;
         while(e){B v=bit(pop(e));if(!((u|v)&bit(h[j])))continue;gtot++;int dv=dist[key(m,1-side,u,v)];if(dv==255){gmiss++;dmiss++;}else{gmax_t=max(gmax_t,dv);dmax_t=max(dmax_t,dv);}}}}
    }
    if(d==24||d==31||d==32||d==39||dmax_t>=24)cout<<"  corner j="<<j<<" d="<<d<<" miss="<<dmiss<<" max_t="<<dmax_t<<"\n";
 }
 cout<<"corner DONE! tot="<<gtot<<" miss="<<gmiss<<" max_all="<<gmax<<" max_target="<<gmax_t<<"\n";
}
