#include<bits/stdc++.h>
using namespace std;
using U=uint64_t;
using Row=bitset<666>;
struct Step {int from, empty;};
struct Board{
  int raw,flags=0;int cell[37],king[2]={60,4};int ix[64];
  int bridge=-1;
  vector<Step> moves[2];
  Row pairs[2], reach[2][666],valid[666];
  U physical[666];vector<int> adj[666];
};
U bit(int s){assert(0<=s&&s<64);return U(1)<<s;}
bool knight(int a,int b){return abs(a/8-b/8)*abs(a%8-b%8)==2;}
int main(int argc,char **argv){
 string tag=argv[1];int d=atoi(argv[2]),t=d<32,s=(t?8:48)+d%8,fl=s%8;
 int keep[]={tag[1]-48,tag[2]-48},home[]={56,63,0,7},base[]={1,5,25,125};
 bool q=tag[0]=='Q';
 auto val=[&](int n,int j){return n/base[j]%5;};
 int bridge=fl==1?2*t:fl==6?2*t+1:-1;
 if(bridge>=0&&keep[t]==bridge%2+1)bridge=-1;
 int slide=-1;
 if(fl==1||fl==3)slide=t?2:58;
 if(fl==2&&(!t||!q))slide=t?3:59;
 if(fl==4)slide=t?(q?5:3):59;
 if(fl==6&&(!t||q))slide=t?5:61;
 int one[666],two[666],index[37][37],z=0;Row hits[37];
 for(int i=0;i<37;i++)for(int j=0;j<i;j++){
    one[z]=i;two[z]=j;index[i][j]=index[j][i]=z;hits[i][z]=hits[j][z]=1;z++;
 }
 map<int,Board> all;
 map<int,vector<Board*>> buckets;
 for(int n=0;n<5000;n++){
    bool ok=n<2500||(q&&!keep[1]);
    for(int j=0;j<4;j++){
        int a=val(n,j);
        if((keep[j/2]==j%2+1&&a!=0&&a!=2)||((home[j]^8)==s&&a<2))ok=false;
    }
    for(int k:{0,1})if((n/625>>k&1)&&(!keep[k]||(fl==5&&k==t)))ok=false;
    if(!ok)continue;
    for(int extra:{0,5000,10000}){
       if(extra==5000&&(bridge<0||val(n,bridge)%2==0))continue;
       if(extra==10000&&slide<0)continue;
       auto &b=all[n+extra];b.raw=n+extra;
       b.king[1]=n<2500?4:3;
       b.cell[4]=q?7-b.king[1]:5;
       for(int i=16;i<=47;i++)b.cell[i-11]=i;
       b.cell[d-11]=s;
       for(int j=0;j<4;j++){
          int h=home[j],v=val(n,j);b.cell[j]=(v%2)?h:h^1;
          if(v>=2){
             int slot=(h^8)==s?d-11:(h^16)-11;
             b.cell[slot]=v==4?h:h^8;
             if((h^8)!=s)b.flags+=1<<j;
          }
       }
       if(n/625&1){b.cell[45-11]=53;b.flags+=16;}
       if(n/1250%2){b.cell[21-11]=13;b.flags+=32;}
       if(extra==5000)b.cell[d-11]=home[bridge]^1;
       if(extra==10000)b.cell[d-11]=slide;
       buckets[b.flags].push_back(&b);
       U cells=0;fill(begin(b.ix),end(b.ix),-1);
       for(int i=0;i<37;i++){cells|=bit(b.cell[i]);b.ix[b.cell[i]]=i;}
       assert(__builtin_popcountll(cells)==37);
       for(int r=0;r<666;r++){
          int u=one[r],v=two[r],a=b.cell[u],a2=b.cell[v];
          b.physical[r]=bit(a)|bit(a2);
          for(int side:{0,1})b.pairs[side][r]=!knight(a,b.king[1-side])&&!knight(a2,b.king[1-side]);
          for(int h=0;h<37;h++)if(h!=u&&h!=v){
              if(knight(b.cell[h],a))b.adj[r].push_back(index[h][v]);
              if(knight(b.cell[h],a2))b.adj[r].push_back(index[h][u]);
          }
       }
       for(int r=0;r<666;r++)if(b.pairs[0][r])b.valid[r]=b.pairs[1]&~(hits[one[r]]|hits[two[r]]);
    }
 }
 // Derive frame edges by actual changes of piece locations. A turn belongs to the source.
 auto edge=[&](int src,int dst,int side,int a,int b){
    auto &p=all.at(src),&r=all.at(dst);assert((p.flags&r.flags)==p.flags);
    int k=p.ix[b];assert(k!=-1&&r.ix[a]!=-1&&p.ix[a]==-1&&r.ix[b]==-1);
    bool simple=true;
    for(int h=0;h<37;h++)if(h!=k&&p.cell[h]!=r.cell[h])simple=false;
    if(simple)r.moves[side].push_back({src,k});
    else{assert(r.bridge==-1&&side==t);r.bridge=src;}
 };
 for(auto &[id,p]:all){
   int n=id%5000,extra=id-n;
   for(int j=0;j<4;j++){
      int h=home[j],power=base[j],v=val(n,j);
      if(v<2&&(h^8)!=s)edge(id,id+2*power,j/2,h^8,h^16);
      if(keep[j/2]==j%2+1)continue;
      if(extra==5000&&j==bridge){
         edge(id,n,t,s,h^1);
         if(v==3)edge(id,n+power,t,s,h^8);
         continue;
      }
      if(v==0||v==2)edge(id,id+power,j/2,h,h^1);
      if(v==1||v==3)edge(id,id-power,j/2,h^1,h);
      if(v==2)edge(id,id+2*power,j/2,h,h^8);
      if(v==4)edge(id,id-2*power,j/2,h^8,h);
      if(!extra&&j==bridge){
          if(v==1||v==3)edge(id,id+5000,t,h^1,s);
          if(v==4)edge(id,id+5000-power,t,h^8,s);
      }
   }
   for(int k:{0,1})if(keep[k]&&!(n/625>>k&1)&&!(fl==5&&k==t))edge(id,id+(625<<k),k,k?13:53,k?21:45);
   if(q&&!keep[1])edge(id,extra+(n+2500)%5000,1,p.king[1],7-p.king[1]);
   if(!extra&&slide>=0)edge(id,id+10000,t,slide,s);
   if(extra==10000)edge(id,n,t,s,slide);
 }
 U mid=abs(d-s)==16?bit((d+s)/2):0;
 U orig=bit(s)|mid,finish=mid&&(fl==0||fl==7||(fl==5&&keep[t]))?mid:orig;
 ifstream old(q?"replay3/prior/old/queen-left.txt":"s5/g"+to_string(keep[0])+"."+to_string(d));
 set<tuple<int,U,U>> holes;
 if(q){string a,f;int dd,j;U u,v;while(old>>a>>dd>>j>>u>>v>>f)if(tag.substr(1)==a&&dd==d)holes.emplace(j,u,v);}
 else if(d==22||d==30){int j,a,b,x,y;while(old>>j>>a>>b>>x>>y)holes.emplace(j,bit(a)|bit(b),bit(x)|bit(y));}
 for(auto p:buckets[0]){
    int m=p->raw;if(m>=5000)continue;
    int r=(m>=2500)*16;bool allowed=true;
    for(int j=0;j<4;j++){if(val(m,j)==4)allowed=false;if(val(m,j)%2)r|=1<<j;}
    if(!allowed)continue;
    Row ban;
    for(int j=0;j<37;j++)if(orig&bit(p->cell[j]))ban|=hits[j];
    for(int u=0;u<666;u++)if(!ban[u])p->reach[1-t][u]=p->valid[u]&~ban;
    for(auto [a,x,y]:holes)if(a==r){
       int u=find(p->physical,p->physical+666,x)-p->physical,v=find(p->physical,p->physical+666,y)-p->physical;
       assert(u<666&&v<666&&p->reach[1-t][u][v]);
       p->reach[1-t][u][v]=false;
    }
 }
 ifstream leftovers("s5/"+tag+"."+to_string(d)+".out");
 string line;map<int,set<pair<U,U>>> lost;int dd,k;U a,b;
 while(leftovers>>line>>dd>>k>>a>>b)lost[k].emplace(a,b);
 long long total=0,missing=0,left=0;
 for(auto &[mask,bucket]:buckets){
    bool changed;
    do{
     changed=false;
     for(int side:{1-t,t})for(auto p:bucket)for(int i=0;i<666;i++){
       auto &dst=p->reach[1-side][i];const Row &ok=p->valid[i];
       if(dst==ok)continue;
       Row work=dst;
       for(auto [src,k]:p->moves[side])if(k!=one[i]&&k!=two[i])work|=all.at(src).reach[side][i]&~hits[k];
       if(!side)for(int j:p->adj[i])work|=p->reach[0][j];
       work&=ok;
       if(work!=ok){
          auto rem=ok&~work;
          for(size_t v=0;v<666;v++)if(rem[v]){
             if(side)for(int j:p->adj[v])if(p->reach[1][i][j]){work[v]=1;break;}
             if(!work[v]&&p->bridge>=0&&side==t){
               auto &src=all.at(p->bridge);
               auto enc=[&](int j){int u=src.ix[p->cell[one[j]]],v=src.ix[p->cell[two[j]]];return u<0||v<0?-1:index[u][v];};
               int r=enc(i),s=enc(v);if(r>=0&&s>=0&&src.reach[t][r][s])work[v]=1;
             }
          }
       }
       if(dst!=work){dst=work;changed=true;}
     }
    }while(changed);
    for(auto p:bucket)if(p->raw<5000){
       Row ban;
       for(int i=0;i<37;i++)if(bit(p->cell[i])&finish)ban|=hits[i];
       for(int u=0;u<666;u++)if(!ban[u]){
          Row r=p->valid[u]&~ban;total+=r.count();r&=~p->reach[1-t][u];
          for(size_t v=0;v<666;v++)if(r[v]){
             left++;if(!lost[p->raw].count({p->physical[u],p->physical[v]}))missing++;
          }
       }
    }
 }
 cout<<tag<<" "<<d<<" "<<total<<" "<<left<<" "<<missing<<endl;
}
