#pragma once
#include "board.hpp"
#include <memory>
struct Edge{int id;};
struct Man{
 U n,r,k,used;
 int threats; // bits for the enemy king on e or d
 vector<Edge> adj;
};
int choose(int n){return n*(n-1)/2;}
struct Side {
 int color,count;
 struct Rank { int base=-1,ord[64]{}; } ranks[32];
 vector<Man> v;
 int code(U r,U k)const{
  U a=rel(color,r);
  return ((a&2)?1:(a&256)?2:0)+3*((a&64)?1:(a&32768)?2:0)+9*bool(k&bit(59));
 }
 int index(U n,U r,U k)const{
  auto &a=ranks[code(r,k)];
  int i=a.base;
  if(count)i+=a.ord[take(n)];
  if(count==2)i+=choose(a.ord[lo(n)]);
  return i;
 }
 int index(const U *p)const{return index(p[N],p[R],p[K]);}
 void init(int c,U empty,int num,int flags){
  color=c;count=num;
  // Fixed bits distinguish absent rooks from those on the corner.
  for(int l:{0,1,8}) for(int h:{7,6,15}) for(int d:{4,3}){
   if((!c&&(l||d==3))||(!(flags&1)&&l)||(!(flags&2)&&h!=7))continue;
   U r=rel(c,((flags&1)?bit(l):0)|((flags&2)?bit(h):0)),k=bit(home(c,d));
   if((r|k)&~empty)continue;
   U free=empty&~(r|k);
   auto& a=ranks[code(r,k)];assert(a.base<0);a.base=int(v.size());
   int len=0;for(U b=free;b;)a.ord[take(b)]=len++;
   auto add=[&](U n){
    assert(index(n,r,k)==int(v.size()));
    int threats=bool(n&nn[home(!c,4)])+2*bool(n&nn[home(!c,3)]);
    v.push_back({n,r,k,n|r|k,threats,{}});
   };
   if(!num)add(0);
   else for(U b=free;b;){
    int j=take(b);
    if(num==1)add(bit(j));
    else for(U f=free&(bit(j)-1);f;)add(bit(take(f))|bit(j));
   }
  }
  for(auto& m:v){
   auto add=[&](int i,U targets,int type){
    targets&=empty&~m.used;
    while(targets){
     U diff=bit(i)|bit(take(targets));
     int j=index(m.n^(type==N?diff:0),m.r^(type==R?diff:0),m.k^(type==K?diff:0));
     assert(j>=0&&j<int(v.size())&&v[j].used==(m.used^diff));
     m.adj.push_back({j});
    }
   };
   for(U n=m.n;n;){int i=take(n);add(i,nn[i],N);}
   for(U r=m.r&~corners;r;){
    int i=take(r),j=home(c,i);
    U z=j==0?258:j==1||j==8?1:j==7?bit(6)|bit(15):bit(7);
    add(i,rel(c,z),R);
   }
   if(c)add(lo(m.k),bit(59)|bit(60),K);
  }
 }
};
Pos shape(Pos x){
 x.turn=0;x.ep=-1;
 for(int c:{0,1}){
  auto p=x.p[c];U a=rel(c,p[R]);
  p[R]=bool(a&leftBox)+2*bool(a&box);p[N]=popcount(p[N]);p[K]=0;
 }
 return x;
}
bool supported(const Pos& x){
 if(x.ep>=0||x.p[0][K]!=16||!(x.p[0][R]&1)||!(x.p[1][K]&(bit(59)|bit(60))))return false;
 for(int c:{0,1}){
  auto p=x.p[c];U r=rel(c,p[R]);
  if(popcount(p[N])>2||(rel(c,p[B])&~36ULL)||(rel(c,p[Q])&~8ULL)||
     (r&~(leftBox|box))||popcount(r&leftBox)>1||popcount(r&box)>1)return false;
 }
 // d1-d8 must have a permanent obstruction if the white queen survives.
 return !x.p[0][Q]||((x.p[0][P]|x.p[1][P])&0x0008080808080800ULL);
}
int phi(const Pos& x){
 int parity=x.turn+bool(x.p[1][K]&bit(59));
 for(int c:{0,1}){
  auto p=x.p[c];
  parity+=popcount(p[N]&light)+popcount(rel(c,p[R])&~129ULL)+popcount(rel(c,p[P])&0x00ff00ff00ff00ffULL);
 }
 return (parity+bool(x.p[0][P]&bit(17))+bool(x.p[1][P]&bit(46)))&1;
}
struct Space {
 Pos fixed;Side s[2];int w,size;int danger[2]{};
 explicit Space(Pos key):fixed(key){
  for(int c:{0,1})fixed.p[c][N]=fixed.p[c][R]=fixed.p[c][K]=0;
  for(int c:{0,1}){
   U p=fixed.p[!c][P];
   danger[c]=bool(p&pc[c][home(c,4)])+2*bool(p&pc[c][home(c,3)]);
   s[c].init(c,~fixed.occ(),key.p[c][N],key.p[c][R]);
  }
  w=s[1].v.size();size=w*s[0].v.size();assert(size>0);
 }
 int idx(const Pos& x)const{return s[0].index(x.p[0])*w+s[1].index(x.p[1]);}
 Pos make(int z,int t)const{
  Pos x=fixed;x.turn=t;
  for(int c:{0,1}){
   auto& m=s[c].v[c?z%w:z/w];auto p=x.p[c];p[N]=m.n;p[R]=m.r;p[K]=m.k;
  }
  return x;
 }
 bool safe(int c,const Man& us,const Man& them)const{
  return !((them.threats|danger[c])&((us.k&bit(59))?2:1));
 }
 template<class F> void quiet(int z,int c,F fn)const{
  int i=c?z%w:z/w;
  auto& y=s[!c].v[c?z/w:z%w];
  for(auto e:s[c].v[i].adj){
   auto& x=s[c].v[e.id];
   if(!(x.used&y.used)&&safe(c,x,y))fn(z+(e.id-i)*(c?1:w),0);
  }
 }
};
#include "cover.hpp"
struct Frame:Cover{
 int order=0,fam;
 U seals=0;
 Count totals[2][2]{},seeds=0;
 Frame(Pos key,int h,U plugs):Cover(key),fam(h),seals(plugs){
  for(int c:{0,1}){
   U a=rel(c,fixed.p[c][P]);while(a)order+=take(a)/8-1;
   order+=!fixed.p[c][Q];assert(!(danger[c]&(c?3:1)));
  }
 }
 bool fits(const Pos& x)const{
  if((seals&(x.p[0][N]|x.p[1][N]))!=seals)return false;
  if((seals&bit(7))&&!(x.p[0][R]&bit(6)))return false;
  if((seals&bit(63))&&!(x.p[1][R]&bit(62)))return false;
  if((seals&bit(56))&&!(x.p[1][R]&bit(57)))return false;
  return true;
 }
 bool bitAt(int i,int j,int t)const{
  return flag[t][(t?j:i)*stride[t]+(t?i:j)/64]&bit((t?i:j)%64);
 }
};
vector<unique_ptr<Frame>> frames;
unordered_map<Pos,Frame*,Hash> dictionary;
Frame* inside(const Pos& x){
 if(x.ep>=0||x.p[0][K]!=16||!(x.p[0][R]&1)||!(x.p[1][K]&(bit(59)|bit(60))))return nullptr;
 for(int c:{0,1}){
  auto p=x.p[c];U r=rel(c,p[R]);
  if(p[B]!=rel(c,36)||popcount(r)!=2||(r&~(leftBox|box))||!(r&leftBox)||!(r&box))return nullptr;
 }
 if(x.men(0)&x.men(1))return nullptr;
 for(auto& p:x.p)
  if(((p[R]|p[K])&(p[N]|p[P]|p[B]|p[Q]))||(p[R]&p[K])||
    (p[N]&(p[P]|p[B]|p[Q])))return nullptr;
 auto it=dictionary.find(shape(x));
 return it!=dictionary.end()&&it->second->fits(x)?it->second:nullptr;
}
bool reached(const Pos& x,int starter){
 auto g=inside(x);return g&&phi(x)==starter&&g->has(x);
}
void catalogue(){
 struct Outer{U mask;int cost,h;U seal;};
 vector<Outer> opts[2];
 for(int c:{0,1}){
  set<U> uniq;
  for(int a:{8,16,17,26})for(int f:{13,21,20,22,27,31})for(int h:{15,23,22,29}){
   int n=a%8+abs(f%8-5)+abs(h%8-7);
   if(f==h||n>2)continue;
   U m=bit(a)|bit(f)|bit(h);assert(uniq.insert(m).second);
   if(c&&(a==26||f!=13))continue;
   if(h==29||(h==22&&f!=13))continue;
   U seal=(c&&a==17?bit(56):0)|(h==22?bit(home(c,7)):0);
   opts[c].push_back({rel(c,m|inner),n,f==31,seal});
  }
  assert(uniq.size()==48);
 }
 for(auto a:opts[0])for(auto b:opts[1]){
  U plugs=a.seal|b.seal;
  if(popcount(plugs)>4-a.cost-b.cost)continue;
  for(int q=0;q<4;q++){
   Pos x=shape(start());
   x.p[0][P]=a.mask;x.p[1][P]=b.mask;
   x.p[0][N]=2-b.cost;x.p[1][N]=2-a.cost;
   for(int c:{0,1})if(q&(1<<c))x.p[c][Q]=0;
   auto f=make_unique<Frame>(x,a.h,plugs);
   assert(dictionary.emplace(x,f.get()).second);
   frames.push_back(std::move(f));
  }
 }
 sort(frames.begin(),frames.end(),[](auto& a,auto& b){return a->order<b->order;});
}
// Complete incoming irreversible edge test for a core position. Only a
// unit pawn move, a pawn taking a knight, or a knight taking Q is possible.
template<class F> bool entries(const Pos& x,F visit){
 const int c=!x.turn;U occ=x.occ();
 auto test=[&](Move m){
  Pos y=x;y.turn=c;
  y.p[c][m.t]^=bit(m.a)|bit(m.b);
  if(m.cap!=Z)y.p[!c][m.cap]|=bit(m.b);
  auto f=inside(y);
  if(!f||!f->has(y))return false;
  assert(phi(y)==phi(x)&&y.play(m)==x);
  return visit(y,m);
 };
 U pawns=x.p[c][P]&~rel(c,65280);
 while(pawns){
  int j=take(pawns),i=j-step(c);
  if(!(occ&bit(i))&&test({i,j,P}))return true;
  if(popcount(x.p[!c][N])<2)
   for(U a=pc[!c][j]&~occ;a;)if(test({take(a),j,P,N}))return true;
 }
 int d=home(!c,3);
 if(x.p[c][N]&bit(d))
  for(U a=nn[d]&~occ;a;)if(test({take(a),d,N,Q}))return true;
 return false;
}
void saturate(Frame& f){
 if(!f.order)for(int s:{0,1})f.fill(start(s));
 for(int i=0;i<f.n[0];i++)for(int j=0;j<f.n[1];j++){
  auto& w=f.s[0].v[i];auto& b=f.s[1].v[j];
  if((w.used&b.used)||(f.seals&~(w.n|b.n)))continue;
  for(int t:{0,1}){
   if(f.bitAt(i,j,t))continue;
   if(!f.safe(!t,t?w:b,t?b:w))continue;
   if(popcount((t?w.n:b.n)&nn[t?lo(b.k):4])>1)continue;
   Pos x=f.make(i*f.w+j,t);
   if(f.fits(x)&&entries(x,[](const Pos&,Move){return true;})){
    f.fill(x);f.seeds++;
   }
  }
 }
}
void build(){
 catalogue();
 cerr<<"frames "<<frames.size()<<endl;
 for(int i=0,j;i<int(frames.size());i=j){
  j=i+1;while(j<int(frames.size())&&frames[j]->order==frames[i]->order)j++;
  #pragma omp parallel for schedule(dynamic,1)
  for(int k=i;k<j;k++)saturate(*frames[k]);
  cerr<<"built through "<<j<<" at "<<omp_get_wtime()<<endl;
 }
}
