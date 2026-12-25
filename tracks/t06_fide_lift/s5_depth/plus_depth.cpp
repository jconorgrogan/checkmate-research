#include<sys/mman.h>
#include<fcntl.h>
#include<unistd.h>
#ifdef NDEBUG
#error keep assertions
#endif
#include<bits/stdc++.h>
using namespace std;
using B=uint64_t;
B bit(int i){return 1ULL<<i;}
int pop(B &z){int i=__builtin_ctzll(z);z&=z-1;return i;}
const int N=37,K=666,W=11;
int a[K],b[K],id[N][N],H[]={56,63,0,7},P[]={1,5,25,125},idx[15000];
B pm[K],jump[64];
int dig(int r,int j){return r/P[j]%5;}
struct Row{
 B z[W]={};
 void set(int x){z[x/64]|=bit(x%64);}
 bool has(int x)const{return z[x/64]&bit(x%64);}
 void add(const Row&o){for(int i=0;i<W;i++)z[i]|=o.z[i];}
 void cut(const Row&o){for(int i=0;i<W;i++)z[i]&=~o.z[i];}
 void keep(const Row&o){for(int i=0;i<W;i++)z[i]&=o.z[i];}
};
Row touch[N];
struct Frame{
 int other=-1,block=-1;int raw,mask=0,sq[N],ix[64]={},rook=0;
 B safe[2]={},adj[N]={};
 vector<pair<int,int>> undo_same[2], undo_pawn[2];
 Row full[2],live[K],good[2][K],nxt[2][K];
 B board(int u){return bit(sq[a[u]])|bit(sq[b[u]]);}
};
int main(int ac,char**av){
 // Args: group d base_dir s5_dir queen_left excludes
 string grp=av[1];
 bool Q=grp[0]=='Q';int tag[]={grp[1]-48,grp[2]-48},d=atoi(av[2]),t=d<32,s=(t?8:48)+d%8;
 string base_dir=av[3], s5_dir=av[4], queen_left_path=av[5], excludes_path=av[6];
 bool split=abs(d-s)==16&&(s%8==0||s%8==7||(s%8==5&&tag[t]));
 assert((d>=16&&d<48)&&!((s%8==0||s%8==7||(s%8==5&&tag[t]))&&abs(d-s)==8));
 for(int i=0;i<64;i++)for(int j=0;j<64;j++)if(abs(i%8-j%8)*abs(i/8-j/8)==2)jump[i]|=bit(j);
 int n=0;for(int i=0;i<N;i++)for(int j=i+1;j<N;j++){a[n]=i;b[n]=j;pm[n]=bit(i)|bit(j);touch[i].set(n);touch[j].set(n);id[i][j]=id[j][i]=n++;}
 assert(n==K);
 int wng=(s%8==1||s%8==6)?2*t+(s%8==6):-1;
 if(wng>=0&&tag[t]==wng%2+1)wng=-1;
 int slider=-1;
 if(s%8==1||s%8==3)slider=t?2:58;
 if(s%8==6&&(!t||Q))slider=t?5:61;
 if(s%8==2&&(!t||!Q))slider=t?3:59;
 if(s%8==4)slider=t?(Q?5:3):59;
 fill(idx,idx+15000,-1);deque<Frame> F;
 map<int,vector<int>> groups;
 for(int g=0;g<15000;g++){
    int m=g%5000;
    if(g>=10000&&slider<0)continue;
    if(g>=5000&&g<10000&&(wng<0||(dig(m,wng)!=1&&dig(m,wng)!=3)))continue;
    bool ok=m<2500||(Q&&!tag[1]);
    for(int j=0;j<4;j++){
       int r=dig(m,j);
       if(tag[j/2]==j%2+1&&r!=0&&r!=2)ok=false;
       if((H[j]^8)==s&&r<2)ok=false;
    }
    for(int j:{0,1})if((m/625>>j&1)&&(!tag[j]||s==(j?13:53)))ok=false;
    if(ok){idx[g]=F.size();F.emplace_back();F.back().raw=g;}
 }
 for(int j=0;j<int(F.size());j++){
    auto &f=F[j];int m=f.raw%5000,ext=f.raw-m;
    auto back_same=[&](int p,int r,int x){assert(idx[ext+r]>=0);f.undo_same[p].emplace_back(idx[ext+r],x);};
    auto back_pawn=[&](int p,int r,int x){assert(idx[ext+r]>=0);f.undo_pawn[p].emplace_back(idx[ext+r],x);};
    for(int i=0;i<32;i++)f.sq[i]=16+i;
    f.sq[d-16]=s;int king=m/2500;f.sq[36]=Q?3+king:5;if(Q&&!tag[1])back_same(1,(m+2500)%5000,36);
    for(int i=0;i<4;i++){
       int h=H[i],r=dig(m,i),p=i/2,l=P[i];
       int k=(h^8)==s?d-16:(h^16)-16;
       f.sq[32+i]=h^1;
       if((h^8)!=s&&r>=2){
         f.mask|=1<<i;f.sq[k]=h^8;
         if(r<4)back_pawn(p,m-2*l,k);
       }
       if(r==1||r==3){f.sq[32+i]=h;f.rook|=1<<i;}
       if(r==4)f.sq[k]=h;
       if(tag[p]==i%2+1)continue;
       if(r==0||r==2)back_same(p,m+l,32+i);
       if(r==1||r==3){
          if(ext==5000&&i==wng){
             f.sq[d-16]=h^1;
             f.undo_same[p].emplace_back(idx[m],d-16);
             if(r==3){f.other=idx[m+l];f.block=k;}
          }else{
             back_same(p,m-l,32+i);
             if(!ext&&i==wng)f.undo_same[p].emplace_back(idx[5000+m],d-16);
          }
       }
       if(!ext&&r==4&&i==wng){f.other=idx[m-l+5000];f.block=d-16;}
       if(r==2)back_same(p,m+2*l,k);
       if(r==4)back_same(p,m-2*l,k);
    }
    for(int p:{0,1})if(m/625>>p&1){
       int h=p?21:45;
       f.mask|=16<<p;f.sq[h-16]=h^24;back_pawn(p,m-(625<<p),h-16);
    }
    if(ext==10000){
       f.sq[d-16]=slider;f.undo_same[t].emplace_back(idx[m],d-16);
    }else if(slider>=0&&!ext)f.undo_same[t].emplace_back(idx[m+10000],d-16);
    groups[f.mask].push_back(j);
    B all=0;
    for(int i=0;i<N;i++){
      int h=f.sq[i];f.ix[h]=i;all|=bit(h);
      for(int k=0;k<N;k++)if(jump[h]&bit(f.sq[k]))f.adj[i]|=bit(k);
      for(int k:{0,1})if(!(jump[h]&bit(k?60:4-king)))f.safe[k]|=bit(i);
    }
    assert(__builtin_popcountll(all)==N);
    for(int u=0;u<K;u++)for(int k:{0,1})if(!(pm[u]&~f.safe[k]))f.full[k].set(u);
    for(int u=0;u<K;u++)if(f.full[0].has(u)){
       f.live[u]=f.full[1];f.live[u].cut(touch[a[u]]);f.live[u].cut(touch[b[u]]);
    }
 }
 B ban=bit(d-16);if(abs(s-d)==16)ban|=bit((s+d)/2-16);
 B req=split?ban^bit(d-16):ban;
 vector<array<int,5>> ex;int r,x,y,h,k;
 if(Q){
    ifstream q(queen_left_path);assert(q);
    string nm,fen;int dd;B u,v;
    while(q>>nm>>dd>>r>>u>>v>>fen)if(nm==grp.substr(1)&&dd==d){
       int x=pop(u),y=pop(u),z=pop(v),a=pop(v);
       ex.push_back({r,x,y,z,a});
    }
 }else if(d==22||d==30){
    ifstream q(s5_dir+"/g"+to_string(tag[0])+"."+to_string(d));assert(q);
    while(q>>r>>x>>y>>h>>k)ex.push_back({r,x,y,h,k});
 }
 assert((Q?(d==18&&tag[1]):(d==22||d==30))==!ex.empty());
 for(int j:groups[0]){
    auto&f=F[j];
    if(f.raw>=5000)continue;
    if((s%8==0||s%8==7)&&dig(f.raw,2*t+(s%8==7))==4)continue;
    for(int u=0;u<K;u++)if(!(pm[u]&ban)){
       Row z=f.live[u];B w=ban;while(w)z.cut(touch[pop(w)]);
       f.good[1-t][u]=z;
    }
    for(auto [r,x,y,h,k]:ex)if(f.rook+16*(f.raw/2500)==r){
       int u=id[f.ix[x]][f.ix[y]],v=id[f.ix[h]][f.ix[k]];
       assert(f.good[1-t][u].has(v)&&f.board(u)==(bit(x)|bit(y))&&f.board(v)==(bit(h)|bit(k)));
       f.good[1-t][u].z[v/64]^=bit(v%64);
    }
 }
 // Seed #2: D before capture (ends with Nxd1/Nxf1 capture -> clock=0 for both t=0 and t=1!)
 int code[2500],codes=0;
 for(int m=0;m<2500;m++){
    bool good=true;
    for(int j:{0,1})if(!tag[j]){if(m/625>>j&1)good=false;}
    else{int r=dig(m,2*j+tag[j]-1);if(r!=0&&r!=2)good=false;}
    code[m]=good?codes++:-1;
 }
 set<pair<B,B>> exceptions;
 ifstream excl(excludes_path);assert(excl);B hi,lo;int aa,dd;
 while(excl>>aa>>dd>>hi>>lo)if(aa==atoi(grp.c_str()+1)&&dd==d)exceptions.emplace(hi,lo);
 int qid[36][36];int n32=0;
 for(int i=0;i<36;i++)for(int j=i+1;j<36;j++)qid[i][j]=qid[j][i]=n32++;
 assert(n32==630);
 string filename=base_dir+"/"+grp.substr(1)+"/pre.bin";
 int fd=open(filename.c_str(),O_RDONLY);assert(fd>=0);
 size_t size=size_t(codes)*2*630*630;
 const unsigned char* pre=(const unsigned char*)mmap(nullptr,size,PROT_READ,MAP_PRIVATE,fd,0);assert(pre!=MAP_FAILED);close(fd);
 for(auto&f:F){
    if(f.raw>=2500||(!(s%8==1||s%8==6)))continue;
    int raw=f.raw;bool edge=s%8==0||s%8==7;
    int wing=2*t+(s%8==7);
    if(edge&&dig(raw,wing)==4)continue;
    if(edge)raw-=2*P[wing];
    assert(code[raw]>=0);
    int off=(code[raw]*2+t)*630*630;
    for(int p=0;p<36;p++){
       int u=id[p][36];if((pm[u]&ban)||!f.full[0].has(u))continue;
       B src=f.adj[36]&~(pm[u]|ban)&f.safe[0];
       if(!src)continue;
       Row good;
       while(src){
          int q=pop(src);
          int pu=qid[p][q];
          B up=bit(f.sq[p])|bit(f.sq[q]);
          for(int v=0;v<K;v++){
             if((pm[v]&(ban|bit(36)|bit(q)))||!f.live[u].has(v)||good.has(v))continue;
             if(pre[off+630*pu+qid[a[v]][b[v]]]==255)continue;
             if(!exceptions.empty()&&exceptions.count({up,f.board(v)}))continue;
             good.set(v);
          }
       }
       if(t)f.good[1][u].add(good);
       else {
          for(int w=0;w<W;w++){
             B z=good.z[w];
             while(z){
                int v=64*w+pop(z);
                B sources=f.adj[36]&~(pm[u]|pm[v]|ban)&f.safe[0];
                int source=-1;
                while(sources){
                  int q=pop(sources);
                  if(pre[off+630*qid[p][q]+qid[a[v]][b[v]]]==255)continue;
                  if(!exceptions.empty()&&exceptions.count({bit(f.sq[p])|bit(f.sq[q]),f.board(v)}))continue;
                  source=q;break;
                }
                assert(source>=0);
                for(int x:{a[v],b[v]}){
                  B ds=f.adj[x]&~(pm[u]|pm[v]|bit(source))&f.safe[1];
                  while(ds)f.good[1][u].set(id[x^a[v]^b[v]][pop(ds)]);
                }
             }
          }
       }
    }
 }
 munmap((void*)pre,size);

 long long tot=0,left=0;
 int max_ply_mask0=0, max_ply_nonzero=0;
 int max_target_ply_mask0=0, max_target_ply_nonzero=0;
 for(auto &[mask,group]:groups){
   // First, apply all incoming PAWN transitions from smaller masks! These reset clock to 0!
   if(mask>0){
     for(int j:group){
       auto &f=F[j];
       for(int p:{0,1}){
         for(auto [jj,i]:f.undo_pawn[p]){
           for(int u=0;u<K;u++)if(f.full[0].has(u)&&!(pm[u]&bit(i))){
             Row r=F[jj].good[p][u];r.cut(touch[i]);r.keep(f.live[u]);
             f.good[1-p][u].add(r);
           }
         }
       }
     }
   }
   // Now run EXACT synchronous 1-ply BFS rounds inside this mask!
   int ply=0;
   // Track max ply at which ANY actual target state (f.raw < 5000, turn 1-t, outside req) is FIRST reached!
   int last_target_ply=0;
   // Copy initial good to nxt
   while(true){
     bool changed=false;
     bool target_changed=false;
     for(int j:group){
       auto &f=F[j];
       for(int p:{0,1})for(int u=0;u<K;u++)f.nxt[1-p][u]=f.good[1-p][u];
     }
     for(int j:group){
       auto &f=F[j];
       for(int p:{0,1}){
         for(int u=0;u<K;u++)if(f.full[0].has(u)){
           auto &g=f.good[1-p][u];
           if(!memcmp(&g,&f.live[u],sizeof(Row)))continue;
           Row z=g;
           for(auto [jj,i]:f.undo_same[p])if(!(pm[u]&bit(i))){
             Row r=F[jj].good[p][u];r.cut(touch[i]);z.add(r);
           }
           z.keep(f.live[u]);
           if(f.other>=0&&p==t&&!(pm[u]&bit(f.block))&&memcmp(&z,&f.live[u],sizeof(Row))){
             auto &h=F[f.other];auto conv=[&](int v){
               int x=h.ix[f.sq[a[v]]],y=h.ix[f.sq[b[v]]];
               return id[x][y];
             };
             int pu=conv(u);
             for(int w=0;w<W;w++){
               B rest=f.live[u].z[w]&~z.z[w]&~touch[f.block].z[w];
               while(rest){
                 int v=64*w+pop(rest);if(h.good[p][pu].has(conv(v)))z.set(v);
               }
             }
           }
           if(!p){
             for(int x:{a[u],b[u]}){
               B m=f.adj[x]&~pm[u]&f.safe[p];
               int y=x^a[u]^b[u];
               while(m)z.add(f.good[p][id[pop(m)][y]]);
             }
             z.keep(f.live[u]);
           }else if(memcmp(&z,&f.live[u],sizeof(Row))){
             const Row &pred=f.good[p][u];
             for(int w=0;w<W;w++){
               B rest=f.live[u].z[w]&~z.z[w];
               while(rest){
                 int v=w*64+pop(rest);
                 for(int x:{a[v],b[v]}){
                   int y=a[v]^b[v]^x;
                   B m=f.adj[x]&~pm[v]&~pm[u]&f.safe[1];
                   while(m)if(pred.has(id[y][pop(m)])){z.set(v);goto found;}
                 }
                 found:;
               }
             }
           }
           if(memcmp(&z,&g,sizeof(Row))){
             f.nxt[1-p][u]=z;
             changed=true;
             if(1-p==1-t && f.raw<5000 && !(pm[u]&req)){
               Row diff;
               for(int w=0;w<W;w++)diff.z[w]=z.z[w]&~g.z[w];
               B bw=req;while(bw)diff.cut(touch[pop(bw)]);
               for(int w=0;w<W;w++)if(diff.z[w]){target_changed=true;break;}
             }
           }
         }
       }
     }
     if(!changed)break;
     ply++;
     if(target_changed)last_target_ply=ply;
     for(int j:group){
       auto &f=F[j];
       for(int p:{0,1})for(int u=0;u<K;u++)f.good[1-p][u]=f.nxt[1-p][u];
     }
   }
   if(mask==0){max_ply_mask0=max(max_ply_mask0,ply);max_target_ply_mask0=max(max_target_ply_mask0,last_target_ply);}
   else{max_ply_nonzero=max(max_ply_nonzero,ply);max_target_ply_nonzero=max(max_target_ply_nonzero,last_target_ply);}
   for(int j:group){
      auto&f=F[j];if(f.raw>=5000)continue;
      for(int u=0;u<K;u++)if(!(pm[u]&req)){
         Row r=f.live[u];B w=req;while(w)r.cut(touch[pop(w)]);
         for(B z:r.z)tot+=__builtin_popcountll(z);
         r.cut(f.good[1-t][u]);
         for(int w=0;w<W;w++)left+=__builtin_popcountll(r.z[w]);
      }
   }
 }
 cout<<grp<<" "<<d<<" "<<F.size()<<" "<<tot<<" "<<left
     <<" "<<max_ply_mask0<<" "<<max_target_ply_mask0
     <<" "<<max_ply_nonzero<<" "<<max_target_ply_nonzero<<"\n";
}
