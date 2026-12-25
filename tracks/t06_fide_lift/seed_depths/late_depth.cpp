#include<bits/stdc++.h>
using namespace std;
using B=uint64_t;
B bit(int i){return 1ULL<<i;}
int pop(B&z){int i=__builtin_ctzll(z);z&=z-1;return i;}
int h[]={56,63,0,7},rad[]={1,5,25,125};
B jump[64];
int dg(int m,int j){return m/rad[j]%5;}
int main(){
 for(int i=0;i<64;i++)for(int j=0;j<64;j++)if(abs(i/8-j/8)*abs(i%8-j%8)==2)jump[i]|=bit(j);
 map<pair<int,int>,vector<tuple<int,B,B>>> seeds;
 int jj,dd,mm;B up,lo;
 while(cin>>jj>>dd>>mm>>up>>lo)seeds[{jj,dd}].push_back({mm,up,lo});
 int gmax_t_pm0=0, gmax_t_pmnz=0; long long gtot=0, gtot_pm0=0, gmiss=0, gmiss_pm0=0;
 for(int j:{0,1})for(int d=16;d<48;d++){
    int cap=j?46:41,home=j?55:48,side=d<32,src=(side?8:48)+d%8;
    if(abs(src-d)==8&&(d%8==0||d%8==7))continue;
    if(src==home||src==cap+8)continue;
    B slots[625]={},ex[625]={}; bool init[625]={};
    int code[625]={},cnt=0,order[625][64];
    for(int m=0;m<625;m++)if(dg(m,j)==1){
        bool valid=true;
        for(int k=0;k<4;k++)if((h[k]^8)==src && dg(m,k)<2)valid=false;
        if(!valid)continue;
        code[m]=cnt++;
        B s=(0xffffffffULL<<16)^bit(cap)^bit(home)^bit(d)^bit(src);
        ex[m]=bit(src); if(abs(src-d)==16)ex[m]|=bit((src+d)/2);
        init[m]=true;
        for(int k=0;k<4;k++){
          int t=dg(m,k),r=h[k],p=r^8;
          if(t>=2 && p!=src){s^=bit(p)|bit(r^16);init[m]=false;}
          if(p==src){ex[m]=bit(r^16);if(t==4)init[m]=false;}
          s|=bit((t==1||t==3)?r:r^1);
          if(t==4)s^=bit(p)|bit(r);
        }
        slots[m]=s; int i=0;while(s)order[m][pop(s)]=i++;
    }
    // Layer-by-layer by pawn mask (pawn step resets clock to 0; pm==0 carries corner seed clock!)
    using S=tuple<int,int,B,B>;
    auto key=[&](int m,int t,B u,B v){int a=order[m][pop(u)],b=order[m][pop(u)],c=order[m][pop(v)];return ((((2*code[m]+t)*36+a)*36+b)*36+c);};
    auto pmask=[&](int m){int pm=0;for(int k=0;k<4;k++)if(dg(m,k)>=2&&(h[k]^8)!=src)pm|=1<<k;return pm;};
    vector<uint8_t> dist(2*cnt*36*36*36, 255);
    vector<S> buckets[16];
    auto seed_add=[&](int m,int t,B u,B v){int id=key(m,t,u,v);if(dist[id]==255){dist[id]=0;buckets[pmask(m)].push_back({m,t,u,v});}};
    for(int m=0;m<625;m++)if(slots[m]&&init[m]){
       B avail=slots[m]&~ex[m]&~bit(src); B f=avail&~jump[4];
       while(f){int a=pop(f);B g=f;while(g){int b=pop(g);B u=bit(a)|bit(b);B e=avail&~jump[60]&~u;
         while(e){B v=bit(pop(e));if(!((u|v)&bit(h[j])))continue;seed_add(m,1-side,u,v);}}}
    }
    for(auto [m,u,v]:seeds[{j,d}])seed_add(m,1,u,v);
    for(int pm=0;pm<16;pm++){
      auto &q=buckets[pm];
      for(size_t k=0;k<q.size();k++){
         auto [m,t,u,v]=q[k]; int c=dist[key(m,t,u,v)];
         B n=t?v:u;
         while(n){int i=pop(n);B a=jump[i]&slots[m]&~(u|v)&~jump[t?60:4];while(a){B sh=bit(i)|bit(pop(a));
           int id=key(m,1-t,t?u:u^sh,t?v^sh:v); if(dist[id]==255){dist[id]=c+1;q.push_back({m,1-t,t?u:u^sh,t?v^sh:v});}}}
         for(int i=t*2;i<t*2+2;i++)if(i!=j){
            int r=h[i],x=dg(m,i),l=rad[i];
            auto mv=[&](int z,int a,bool is_pawn){if(!(bit(a)&(u|v))){
              int nm=m+l*(z-x), id=key(nm,1-t,u,v);
              if(is_pawn){if(dist[id]==255){dist[id]=0;buckets[pmask(nm)].push_back({nm,1-t,u,v});}}
              else if(dist[id]==255){dist[id]=c+1;q.push_back({nm,1-t,u,v});}
            }};
            if(x<2)mv(x+2,r^16,true);
            if(x==0||x==2)mv(x+1,r^1,false);
            if(x==1||x==3)mv(x-1,r,false);
            if(x==2)mv(4,r^8,false);
            if(x==4)mv(2,r,false);
         }
      }
    }
    // Check ALL targets matching upstream late.cpp:59 (both init[m] and !init[m], covering 8,702,250 total!)
    for(int m=0;m<625;m++)if(slots[m]){
       int pm=pmask(m);
       B avail=slots[m]&~ex[m]; B f=avail&~jump[4];
       while(f){int a=pop(f);B g=f;while(g){int b=pop(g);B u=bit(a)|bit(b);B e=avail&~jump[60]&~u;
         while(e){B v=bit(pop(e));if(!((u|v)&bit(h[j])))continue;
           gtot++;
           bool is_corner_seed = init[m] && !((u|v)&bit(src));
           if(pm==0 && !is_corner_seed) gtot_pm0++;
           int dv=dist[key(m,1-side,u,v)];
           if(dv==255){gmiss++; if(pm==0)gmiss_pm0++;}
           else if(pm==0){if(!is_corner_seed)gmax_t_pm0=max(gmax_t_pm0,dv);}
           else gmax_t_pmnz=max(gmax_t_pmnz,dv);
         }}}
    }
 }
 cout<<"late DONE! tot="<<gtot<<" non_corner_pm0="<<gtot_pm0<<" miss="<<gmiss<<" miss_pm0="<<gmiss_pm0<<" max_t_pm0="<<gmax_t_pm0<<" max_t_pmnz="<<gmax_t_pmnz<<"\n";
}
