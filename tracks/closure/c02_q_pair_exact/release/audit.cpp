#include "retro.hpp"
#include <chrono>
#include <cstdlib>
#include <tuple>
#include <atomic>
using namespace std;
double epoch;
thread_local double ts,tf,tc;
thread_local U floods,filled;
int limit=0;
bool rawMode=true;
struct Cell{
 U n[2][2]{};
 void add(int starter,int turn,U k=1){n[starter][turn]+=k;}
 void merge(const Cell& y){for(int s:{0,1})for(int t:{0,1})n[s][t]+=y.n[s][t];}
};
struct Pending {int starter;Pos from;Move m;string tag;int depth;string reason;};
struct Stats{
 map<string,Cell> counts;
 Ledger leaks[2],plus[2],minus[2];
 vector<Pending> gaps;
 map<string,Pos> examples;
 void merge(const Stats& y){
  for(auto& [k,v]:y.counts)counts[k].merge(v);
  for(int s:{0,1})for(auto [a,b]:{pair{&leaks[s],&y.leaks[s]},pair{&plus[s],&y.plus[s]},pair{&minus[s],&y.minus[s]}})
   for(auto& [x,r]:*b){
    auto [it,fresh]=a->emplace(x,r);
    if(!fresh&&r.tag<it->second.tag)it->second=r;
   }
  gaps.insert(gaps.end(),y.gaps.begin(),y.gaps.end());
  examples.insert(y.examples.begin(),y.examples.end());
 }
};
struct Cache{
 unordered_map<Pos,unique_ptr<Cover>,Hash> pool;
 Cover* get(const Pos& x,bool create){
  if(!supported(x))return nullptr;
  auto k=shape(x);
  auto it=pool.find(k);if(it!=pool.end())return it->second.get();
  if(!create)return nullptr;
  return pool.emplace(k,make_unique<Cover>(k)).first->second.get();
 }
 bool operator()(const Pos& x){
  auto h=get(x,false);return h&&h->has(x);
 }
};
enum Cat{XA,XD,XE,XC,DA,DC,NA,PA,OD,COMP,MIX,ADV,RET,GUARD,UNSEAL,BC,BF,NX,NPLUS,RX,PX,NUM};
const string cats[NUM]={"X3a_live","X3b","X3b_EP","X3c_live","X3a_dead","X3c_dead","X4a","X4b","X5a","X5b","X6a","X6b","X6c","X6d","X8c","X9a","X9b","X10a","X10a_check","X10b","X10c"};
Cat bucket(const Pos& x,Move m,const Pos& v){
 int c=x.turn,i=home(c,m.a),j=home(c,m.b);
 if(m.t==P&&(inner&bit(i))){
  if(m.dp())return v.ep<0?XD:XE;
  bool dead=i==10&&!x.p[c][Q]; // b,d open Bc, e,g open Bf, c opens Q only
  return m.cap==Z?(dead?DA:XA):(dead?DC:XC);
 }
 if(m.cap==P&&(rel(!c,inner)&bit(m.b)))return m.t==P?PA:NA;
 if(m.t==P){
  if(m.dp())return OD;
  if(i==13&&(rel(c,x.p[c][P])&bit(22))&&!(rel(c,x.p[c][P])&(bit(15)|bit(23))))return UNSEAL;
  if(m.cap==Z)return (i==16||i==21||i==23)?COMP:ADV;
  if(i==16||i==21||i==23)return MIX;
  if(j==24||(j==29&&!(rel(c,x.p[c][P])&(bit(13)|bit(21))))||
    (j==31&&!(rel(c,x.p[c][P])&(bit(15)|bit(23)))))return RET;
  return GUARD;
 }
 if(m.cap==B)return m.b%8==2?BC:BF;
 if(m.cap==R)return RX;
 if(m.cap==P)return PX;
 assert(m.cap==N);
 return v.check(!c)?NPLUS:NX;
}
string label(Cat k,int fam){
 if(k==XE)return "V7_EP";
 if(k==COMP&&fam<4)return "L1";
 if(k==XA)return "L2";
 if(k==XC)return "L3";
 return "unexpected_"+cats[k];
}
// A cached hit starts with two empty-raw histories, or two ordinary
// effective ones in legal-only mode. Every subsequent quiet ply clears EP.
void audit(Stats& out,Cache& cache,Cover* h,int s,const Pos& u,Move m,
           const Pos& v,const string& tag,int depth){
 if(h&&h->has(v))return;
 auto joined=[&](const Pos& y){return cache(y);};
 bool dp=m.dp()&&v.ep<0;
 int c=!v.turn;
 U occupied=rel(c,v.occ());
 bool split=rawMode&&v.ep<0&&(rel(c,v.p[c][P])&0xff000000ULL&~(occupied<<8)&~(occupied<<16));
 try{
  double t=omp_get_wtime();
  bool opp=solve(v,!s,split,joined,&u,m);
  bool mine=!split||!dp||solve(v,s,true,joined,&u,m);
  ts+=omp_get_wtime()-t;
  if(opp&&mine){
   if(h){assert(supported(v)&&shape(v)==shape(h->make(h->idx(v),v.turn)));t=omp_get_wtime();filled+=h->fill(v);tf+=omp_get_wtime()-t;floods++;}
   return;
  }
  Record record{u,m,tag,depth};
  if(opp){
   // The opposite starter alone has a raw-empty history. Its
   // non-double edge must be audited from its own U as well.
   return;
  }
  bool both=split&&solve(v,!s,false,joined,&u,m);
  if(!both){
   out.leaks[s].try_emplace(v,record);
   if(!mine)out.minus[s].try_emplace(v,record);
  }else if(!dp)out.plus[s].try_emplace(v,record);
 }catch(const Open& err){
  out.gaps.push_back({s,u,m,tag,depth,err.what()});
 }
}
// A checking Nxc2/Nxg2 often has no quiet successor. Instead first
// prove two histories to a mobile vertex in the same cover. The victim
// may have advanced before being taken. Each transit is replayed in full.
void seedCheck(Cover& h,const Pos& x,Move m){
 if(m.t!=N||m.cap!=P||!x.check(x.turn)||h.attempts)return;
 h.attempts=1;
 int v=x.turn,c=!v,src=home(v,8+m.b%8);
 if(home(v,m.b)/8>2|| (src!=m.b&&(x.p[v][P]&bit(src))))return;
 // Choose open knight squares to avoid initially boxed pieces. Neither
 // colour, occupancy nor parity is assumed reachable by this proposal.
 Pos z=x;
 for(int t:{0,1}){
  z.p[t][N]=0;
  z.p[t][K]=bit(home(t,4));
  z.p[t][R]=rel(t,129);
 }
 if(popcount(z.occ())!=popcount(x.occ())-popcount(x.p[0][N]|x.p[1][N]))return;
 U vacant=0x0000007e7e000000ULL&~z.occ()&~(bit(src)|bit(src+step(v))|bit(src+2*step(v)));
 for(int t:{0,1})for(int n=popcount(x.p[t][N])-(t==c);n>0;n--){
  if(!vacant)return;
  z.p[t][N]|=bit(take(vacant));
 }
 int wins=0;
 while(vacant&&wins<2){
  int j=take(vacant);z.p[c][N]|=bit(j);
  Bridge b;
  auto certify=[&](int s){
   for(int d:{1,2,0,3})if(transit(z,s,true,j,P,src,src+min(d,2)*step(v),b,false,d==3)){
    assert(validates(b,z,s,true));return true;
   }
   return false;
  };
  if(!h.has(z)&&certify(0)&&certify(1)){
   double t=omp_get_wtime();filled+=h.fill(z);tf+=omp_get_wtime()-t;floods++;wins++;
  }
  z.p[c][N]^=bit(j);
 }
}
// A small first search budget is only a scheduling decision. After all
// fills, recheck every pending row, retaining all still unresolved rows.
void revisit(Stats& out,Cache& cache,size_t first){
 vector<Pending> retry(out.gaps.begin()+first,out.gaps.end());
 out.gaps.resize(first);
 for(auto& g:retry){
  auto x=g.from.play(g.m);
  auto h=cache.get(x,false);
  if(h&&h->has(x))continue;
  if(out.leaks[g.starter].contains(x)||out.plus[g.starter].contains(x))continue;
  audit(out,cache,h,g.starter,g.from,g.m,x,g.tag,g.depth);
 }
}
bool castle(const Pos& x,Pos& y){
 if(x.turn||(x.occ()&14)||x.check(0))return false;
 y=x;y.p[0][K]=8;if(y.check(0))return false;
 y.p[0][K]=4;y.p[0][R]^=9;y.turn=1;y.ep=-1;
 return !y.check(0);
}
void mateTest(Stats& out,const Pos& x,int s,bool core){
 if(!x.check(x.turn))return;
 bool evasion=false;
 moves(x,[&](Move,const Pos&){evasion=true;},false);
 if(!evasion){
  out.counts["mate"].add(s,x.turn);
  out.examples.emplace("mate_"+to_string(s)+"_"+to_string(core),x);
 }
}
// Emit all legal captures. No home bishop or queen can move.
// Only K may evade N check without taking the checker.
template<class F> inline void captures(const Pos& u,U checkers,F emit){
 int c=u.turn;U occ=u.occ(),enemy=u.men(!c)&~(corners|u.p[!c][K]);
 U targets=checkers?checkers:enemy;
 for(int type:{P,N,R}){
  U men=u.p[c][type]&~corners;
  while(men){
   int i=take(men);
   U dest=targets&(type==P?pc[c][i]:type==N?nn[i]:slides(i,R,occ));
   while(dest){
    int j=take(dest);Move m{i,j,type,u.type(!c,j)};emit(m,u.play(m));
   }
  }
 }
 if(c){
  int i=lo(u.p[c][K]);
  for(U a=king[i]&enemy;a;){
   int j=take(a);Move m{i,j,K,u.type(0,j)};Pos v=u.play(m);
   if(!v.check(c))emit(m,v);
  }
 }
}
void compare(const Pos& x,Frame& a,int z){
 map<string,Pos> fast,slow;int c=x.turn;
 U checks=x.p[!c][N]&nn[lo(x.p[c][K])];
 captures(x,checks,[&](Move m,Pos y){assert(fast.emplace(m.str(),y).second);});
 if(!checks)for(U p=x.p[c][P];p;){
  int i=take(p);for(int b=1;b<=(home(c,i)/8==1?2:1);b++){
   int j=i+b*step(c);if(x.occ()&bit(j))break;
   Move m{i,j,P};assert(fast.emplace(m.str(),x.play(m)).second);
  }
 }
 a.quiet(z,c,[&](int j,int){
  Pos y=a.make(j,!c);
  assert(a.has(y)&&phi(y)==phi(x));
  string name=sq(lo(x.occ()&~y.occ()))+sq(lo(y.occ()&~x.occ()));
  assert(fast.emplace(name,y).second);
 });
 moves(x,[&](Move m,Pos y){assert(slow.emplace(m.str(),y).second);});
 assert(fast==slow);
 for(auto& item:fast){auto& name=item.first;auto& y=item.second;
  bool back=false;
  reverseEdges(y,false,[&](const Pos& p,Move m){if(p==x&&m.str()==name)back=true;});
  assert(back);
 }
}
// Project quiet pawn arcs onto the target product. Only the fixed
// occupancy changes, so each side's row index can be mapped separately.
void pushes(Frame& a,int c,Stats& out,Cell* by,Cell& raw){
 int d=step(c);
 auto& us=a.s[c].v;auto& them=a.s[!c].v;
 // Transpose once, discarding all sources in check. No straight
 // pawn move can evade a knight attack. Whole words then share the
 // same target row, with exact per-axis reindexing of the column.
 int pitch=a.stride[!c];
 vector<U> source(pitch*them.size()),odd(pitch),kingD(pitch);
 auto parity=[](const Man& u){
  return (popcount(u.n&light)+popcount(u.r&~(129ULL|flip(129ULL)))+bool(u.k&bit(59)))&1;
 };
 for(int l=0;l<a.n[c];l++){
  if(parity(us[l]))odd[l/64]|=bit(l%64);
  if(us[l].k&bit(59))kingD[l/64]|=bit(l%64);
 }
 for(int l=0;l<pitch;l++)for(int r=0;r<a.stride[c];r++){
  U tile[64]{};
  for(int j=0;j<64&&l*64+j<a.n[c];j++)tile[j]=a.flag[c][(l*64+j)*a.stride[c]+r];
  swapBits<1>(tile);
  for(int j=0;j<64&&r*64+j<a.n[!c];j++){
   int h=them[r*64+j].threats;
   U forbidden=((h&1)?~kingD[l]:0)|((h&2)?kingD[l]:0);
   source[(r*64+j)*pitch+l]=tile[j]&~forbidden;
  }
 }
 int basePhase=phi(a.fixed)^c;
 for(U pawns=a.fixed.p[c][P];pawns;){
  int i=take(pawns);
  for(int advance=1;advance<=(home(c,i)/8==1?2:1);advance++){
   int j=i+d*advance;
   if(a.fixed.occ()&bit(j))break;
   Move m{i,j,P};
   Pos key=a.fixed;key.p[c][P]^=bit(i)|bit(j);
   for(int t:{0,1}){key.p[t][R]=3;key.p[t][N]=a.s[t].count;}
   // A straight step never creates a new plug. Core source plugs
   // remain occupied. Any double is necessarily outside.
   if(dictionary.contains(key)){assert(advance==1);continue;}
   Cache cache;
   Cover* h=cache.pool.emplace(key,make_unique<Cover>(key)).first->second.get();
   Cat k=bucket(a.fixed.turn==c?a.fixed:a.make(0,c),m,key);
   string tag=label(k,a.fam);
   U mask=bit(j)|bit(i+d);
   vector<int> to(us.size(),-1);vector<U> allow(pitch);
   for(int l=0;l<int(us.size());l++){
    auto& u=us[l];if(!(u.used&mask)){to[l]=h->s[c].index(u.n,u.r,u.k);allow[l/64]|=bit(l%64);}
   }
   size_t pending=out.gaps.size();
   U hits[2]{};
   for(int r=0;r<int(them.size());r++){
    auto& v=them[r];if((v.used&mask)||(!c&&(v.threats&1)))continue;
    int row=h->s[!c].index(v.n,v.r,v.k);
    const U* block=h->flag[!c].data()+row*h->stride[!c];
    int st=basePhase^parity(v);
    for(int p=0;p<pitch;p++){
     U active=source[r*pitch+p]&allow[p];
     if(!active)continue;
     hits[st]+=popcount(active&~odd[p]);hits[!st]+=popcount(active&odd[p]);
     while(active){
      int l=p*64+take(active),col=to[l];
      if(block[col/64]&bit(col%64))continue;
      int z=c?r*a.w+l:l*a.w+r;
      Pos x=a.make(z,c),y=x.play(m);
      int s=phi(x);
      assert(s==(st^parity(us[l]))&&y.ep==-1&&!inside(y)&&h->make(h->idx(y),!c)==y);
      audit(out,cache,h,s,x,m,y,tag,0);
     }
    }
   }
   revisit(out,cache,pending);
   for(int s:{0,1}){
    by[k].add(s,!c,hits[s]);
    if(m.dp())raw.add(s,!c,hits[s]);
   }
  }
 }
}
void scan(Frame& a,Stats& out){
 assert(a.fixed.p[0][B]&bit(2)); // c1 is occupied in every row and column
 Cell by[NUM],raw,core,seal[4],checked,kd,corner[3];
 Cache cache;
 // Capture signatures depend on the victim square and sometimes
 // on the pawn origin. The destination determines the lost rook wing.
 struct Link{Cover* cover=nullptr;Frame* frame=nullptr;bool init=false;};
 vector<Link> links(2*7*6*64*3);
 bool sampled[2][2]{};
 string tags[NUM];for(int k=0;k<NUM;k++)tags[k]=label(Cat(k),a.fam);
 for(int c:{0,1}){
  auto& us=a.s[c].v;auto& them=a.s[!c].v;
  for(int l=0;l<int(us.size());l++)for(int p=0;p<a.stride[c];p++){
   U word=a.flag[c][l*a.stride[c]+p];
   while(word){
    int r=64*p+take(word),z=c?r*a.w+l:l*a.w+r;
    auto& u=us[l];auto& v=them[r];
    Pos x=a.make(z,c);int s=phi(x);
    assert(a.fits(x)&&a.safe(!c,v,u));
    core.add(s,c);seal[popcount(a.seals)].add(s,c);
    if(x.p[1][K]==bit(59))kd.add(s,c);
    U knights=u.n|v.n;
    if(knights&bit(7))corner[0].add(s,c);
    if(knights&bit(56))corner[1].add(s,c);
    if(knights&bit(63))corner[2].add(s,c);
    if(!sampled[s][c]||z%2000003==0){
     compare(x,a,z);sampled[s][c]=true;
     out.examples.emplace("core_"+to_string(s)+"_"+to_string(c)+"_"+to_string(a.fam)+"_"+to_string(a.seals),x);
    }
    U checks=v.n&nn[lo(u.k)];bool evasion=false;
    if(checks)checked.add(s,c);
    captures(x,checks,[&](Move m,const Pos& y){
     evasion=true;
     if(m.cap==Q){assert(m.t==N);return;}
     int dir=m.t==P?1+m.b%8-m.a%8:0;
     auto& entry=links[((c*7+m.t)*6+m.cap)*192+3*m.b+dir];
     if(!entry.init){
      entry.init=true;auto key=shape(y);auto it=dictionary.find(key);
      if(it!=dictionary.end())entry.frame=it->second;
     }
     if(entry.frame&&entry.frame->fits(y)){assert(entry.frame->has(y));return;}
     // Every capture stays in the box representation (also KxN).
     if(!entry.cover){entry.cover=cache.get(y,true);assert(entry.cover);}
     Cat k=bucket(x,m,y);by[k].add(s,!c);
     if(!entry.cover->has(y)){
      assert(!inside(y)&&entry.cover->make(entry.cover->idx(y),!c)==y);
      seedCheck(*entry.cover,y,m);
      audit(out,cache,entry.cover,s,x,m,y,tags[k],0);
     }
    });
    if(checks&&!evasion)mateTest(out,x,s,true);
   }
  }
 }
 revisit(out,cache,0);tc=omp_get_wtime();cache.pool.clear();
 for(int c:{0,1})pushes(a,c,out,by,raw);
 string family=a.fam?"H4":"I";
 out.counts["core/"+family].merge(core);
 out.counts["blocked_by_c_bishop"].merge(core);
 out.counts["checked"].merge(checked);out.counts["king_d8"].merge(kd);
 for(int i=0;i<4;i++)out.counts["seals/"+to_string(i)].merge(seal[i]);
 for(int i=0;i<3;i++)out.counts["plug/"+sq(i==0?7:i==1?56:63)].merge(corner[i]);
 out.counts["raw_double"].merge(raw);
 for(int i=0;i<NUM;i++)out.counts["exit/"+cats[i]].merge(by[i]);
}
void writeLedger(const string& name,const Ledger* ledgers){
 ofstream file("results/"+name+".tsv");
 for(int s:{0,1})for(auto& [x,r]:ledgers[s])
  file<<s<<'\t'<<r.depth<<'\t'<<r.tag<<'\t'<<x.fen()<<'\t'<<r.from.fen()<<'\t'<<r.m.str()<<'\n';
 file.flush();assert(file);
}
void dump(const Stats& a,string name){
 ofstream f("results/"+name+".tsv");
 for(auto& [cat,v]:a.counts)
  f<<cat<<'\t'<<v.n[0][0]<<'\t'<<v.n[0][1]<<'\t'<<v.n[1][1]<<'\t'<<v.n[1][0]<<'\n';
 f.flush();assert(f);
}
void gaps(const Stats& a,string name){
 ofstream f("results/"+name+".tsv");
 for(auto& g:a.gaps)
  f<<g.reason<<'\t'<<g.starter<<'\t'<<g.depth<<'\t'<<g.tag<<'\t'<<g.from.fen()<<'\t'<<g.m.str()<<'\t'<<g.from.play(g.m).fen()<<'\n';
 f.flush();assert(f);
}
#include "retry.hpp"
void retry(Stats& all,string name){
 if(all.gaps.empty())return;
 gaps(all,name+"_initial");
 vector<Pending> queue=std::move(all.gaps);all.gaps.clear();
 cerr<<"retrying "<<queue.size()<<" at "<<omp_get_wtime()-epoch<<endl;
 #pragma omp parallel
 {
  capNodes=1600000;Stats extra;Cache empty;
  #pragma omp for schedule(dynamic,1)
  for(size_t i=0;i<queue.size();i++){
   auto& g=queue[i];Pos y=g.from.play(g.m);
   if(all.leaks[g.starter].contains(y)||all.plus[g.starter].contains(y))continue;
   audit(extra,empty,nullptr,g.starter,g.from,g.m,y,g.tag,g.depth);
  }
  capNodes=180000;
  #pragma omp barrier
  #pragma omp critical
  all.merge(extra);
 }
}
using Item=pair<int,Pos>;
void closure(Stats& a){
 Ledger direct[2];
 vector<Item> todo;
 for(int s:{0,1}){
  direct[s]=a.leaks[s];completeBoundary[s]=direct+s;knownLeaks[s]=a.leaks+s;
  for(auto& [x,r]:direct[s])todo.emplace_back(s,x);
 }
 for(int depth=0;!todo.empty();depth++){
  cerr<<"closure "<<depth<<" frontier "<<todo.size()<<" elapsed "<<omp_get_wtime()-epoch<<endl;
  Stats next;
  #pragma omp parallel
  {
   Stats local;Cache empty;
   #pragma omp for schedule(dynamic,32)
   for(size_t i=0;i<todo.size();i++){
    int s=todo[i].first;auto x=todo[i].second;auto& r=a.leaks[s].at(x);
    assert(!inside(x)&&r.depth==depth&&!a.leaks[!s].contains(x));
    string tag="outside/"+r.tag+"/"+to_string(depth);
    local.counts[tag].add(s,x.turn);mateTest(local,x,s,false);
    // Effective and raw source keys coincide when there is no
    // possible alternative live EP field. Abort raw if this fails.
    bool unique=x.ep<0;
    previousEp(x,[&](const Pos& y){if(y!=x)unique=false;});
    if(rawMode&&!unique)local.counts["raw_source_review"].add(s,x.turn);
    Pos dest;
    if(castle(x,dest))local.counts["castle"].add(s,x.turn);
    moves(x,[&](Move m,const Pos& y){
     assert(!inside(y));
     local.counts["children"].add(s,y.turn);
     if(m.dp()){local.counts["raw_double"].add(s,y.turn);if(y.ep>=0)local.counts["live_double"].add(s,y.turn);}
     if(a.leaks[s].contains(y)||local.leaks[s].contains(y))return;
     audit(local,empty,nullptr,s,x,m,y,r.tag,depth+1);
    });
   }
   #pragma omp critical
   next.merge(local);
  }
  retry(next,"open_depth"+to_string(depth+1));
  todo.clear();
  for(int s:{0,1})for(auto& [x,r]:next.leaks[s])if(!a.leaks[s].contains(x))todo.emplace_back(s,x);
  a.merge(next);gaps(a,"open");
  writeLedger("exterior",a.leaks);
 }
 for(int s:{0,1})completeBoundary[s]=knownLeaks[s]=nullptr;
}
#include "witness.hpp"
void coreCheck(){
 U n[2][2][2]{};
 for(auto& f:frames)for(int c:{0,1}){
  // Separate starter counts via the two axes' parity, before the
  // expensive boundary sweep. Target totals are checked again in Python.
  vector<int> phase[2];
  for(int t:{0,1})for(auto& m:f->s[t].v)
   phase[t].push_back((popcount(m.n&light)+popcount(m.r&~rel(t,129))+bool(m.k&bit(59)))&1);
  int offset=phi(f->fixed)^c;
  vector<U> odd(f->stride[c]);
  for(int j=0;j<f->n[!c];j++)if(phase[!c][j])odd[j/64]|=bit(j%64);
  for(int i=0;i<f->n[c];i++){
   int s=offset^phase[c][i];
   for(int j=0;j<f->stride[c];j++){
    U z=f->flag[c][i*f->stride[c]+j];
    n[f->fam][s][c]+=popcount(z&~odd[j]);n[f->fam][!s][c]+=popcount(z&odd[j]);
   }
  }
 }
 constexpr U expected[2][2][2]={{{592626757,611153286},{592624264,611155528}},{{450949,503799},{450971,503801}}};
 for(int h:{0,1})for(int s:{0,1})for(int c:{0,1}){
  cerr<<"core "<<h<<" "<<s<<" "<<c<<" "<<n[h][s][c]<<endl;
  assert(n[h][s][c]==expected[h][s][c]);
 }
}
int main(int argc,char** argv){
 epoch=omp_get_wtime();rawMode=argc<2||string(argv[1])!="--legal-only";
 tables();transposeTest();build();coreCheck();
 cerr<<"core complete "<<omp_get_wtime()-epoch<<" raw "<<rawMode<<endl;
 if(argc>1&&string(argv[1])=="--core")return 0;
 Stats all;
 int done=0;
 cerr<<"threads "<<omp_get_max_threads()<<endl;
 vector<Frame*> order;for(auto& p:frames)order.push_back(p.get());
 sort(order.begin(),order.end(),[](Frame* a,Frame* b){return a->size>b->size;});
 if(argc>2&&string(argv[1])=="--limit")limit=stoi(argv[2]);
 assert(order.size()==1264&&limit>=0&&limit<=1264);
 // S1 logged only completion order. These geometry keys match all
 // twelve cumulative root-count pairs and all 44 archived deferrals.
 if(argc==2&&string(argv[1])=="--s1"){
  for(string fen:{
   "2b2b2/1pppppp1/p6p/8/8/P6P/1PPPPPP1/2B2B2 w - -",
   "2b2b2/1pppppp1/p6p/8/8/7P/PPPPPPP1/2B2B2 w - -",
   "2b2b2/1pppppp1/p6p/8/8/5P1P/PPPPP1P1/2B2B2 w - -",
   "2b2b2/1pppppp1/p6p/8/8/P4P1P/1PPPP1P1/2B2B2 w - -",
   "2b2b2/1pppppp1/p6p/8/8/7P/PPPPPPP1/2BQ1B2 w - -",
   "2b2b2/1pppppp1/p6p/8/8/5P1P/PPPPP1P1/2BQ1B2 w - -",
   "2b2b2/1pppppp1/p6p/8/8/P6P/1PPPPPP1/2BQ1B2 w - -",
   "2b2b2/ppppppp1/7p/8/8/P4P1P/1PPPP1P1/2B2B2 w - -",
   "2b2b2/1pppppp1/p6p/8/8/5P2/PPPPP1PP/2B2B2 w - -",
   "2b2b2/1pppppp1/p6p/8/8/P4P1P/1PPPP1P1/2BQ1B2 w - -",
   "2b2b2/1ppppppp/p7/8/8/P6P/1PPPPPP1/2B2B2 w - -",
   "2b2b2/ppppppp1/7p/8/8/P6P/1PPPPPP1/2B2B2 w - -",
  }){
   auto match=[&](Frame* f){return f->fixed.fen()==fen;};
   assert(count_if(order.begin(),order.end(),match)==1);
   auto it=find_if(order.begin()+limit,order.end(),match);assert(it!=order.end());
   iter_swap(order.begin()+limit,it);limit++;
  }
 }
 ofstream prof("results/profile.tsv");
 prof<<"i\tsize\tstates\tQ\tq\tgaps\ttotal\tcapt\tsolve\tfill\tfloods\tfilled\tcalls\texpanded\tfen"<<endl;
 // Atomic index ensures largest-first also on LLVM runtimes that
 // distribute dynamic iterations in chunks before the first steal.
 atomic<int> ticket{0};
 #pragma omp parallel for schedule(dynamic,1)
 for(int job=0;job<(limit?limit:1264);job++){
  int i=ticket++;
  ts=tf=0;floods=filled=0;meters={};double t=omp_get_wtime();
  capNodes=2048;Stats local;scan(*order[i],local);capNodes=180000;
  #pragma omp critical
  {
   U count=0;for(auto &row:local.counts[order[i]->fam?"core/H4":"core/I"].n)for(auto x:row)count+=x;
   prof<<i<<'\t'<<order[i]->size<<'\t'<<count<<'\t'<<local.leaks[0].size()<<'\t'<<local.leaks[1].size()<<'\t'<<local.gaps.size()<<'\t'<<omp_get_wtime()-t<<'\t'<<tc-t<<'\t'<<ts<<'\t'<<tf<<'\t'<<floods<<'\t'<<filled<<'\t'<<meters.calls<<'\t'<<meters.expanded<<'\t'<<order[i]->fixed.fen()<<endl;
   all.merge(local);
   ++done;
   if(done<=12||done%20==0||done==int(order.size())){
    cerr<<done<<"/"<<order.size()<<" roots "<<all.leaks[0].size()<<" "<<all.leaks[1].size()
        <<" deferred "<<all.gaps.size()<<" elapsed "<<omp_get_wtime()-epoch<<endl;
    if(!all.gaps.empty())gaps(all,"deferred");
   }
  }
 }
 if(limit){
  if(string(argv[1])=="--s1")assert(all.leaks[0].size()==567&&all.leaks[1].size()==567&&all.gaps.empty());
  gaps(all,"sample_deferred");writeLedger("sample_roots",all.leaks);dump(all,"sample_counts");cerr<<"sample only "<<done<<" elapsed "<<omp_get_wtime()-epoch<<endl;return 0;}
 cerr<<"scan complete "<<omp_get_wtime()-epoch<<endl;
 gaps(all,"first_review");regroup(all);checkpoint(all);
 retry(all,"boundary_review");
 writeLedger("boundary",all.leaks);dump(all,"boundary_counts");gaps(all,"open");
 if(all.gaps.empty())closure(all);
 writeLedger("exterior",all.leaks);writeLedger("plus",all.plus);writeLedger("minus",all.minus);
 dump(all,"counts");gaps(all,"open");
 ofstream seeds("results/controls.tsv");
 for(auto& [label,x]:all.examples)seeds<<label<<'\t'<<x.fen()<<'\n';
 seeds.close();
 if(!all.gaps.empty()){cerr<<"unresolved "<<all.gaps.size()<<endl;return 2;}
 int unmatched=witnesses(all);
 ofstream status("results/status.txt");
 status<<rawMode<<' '<<done<<' '<<order.size()<<' '<<unmatched<<' '<<omp_get_wtime()-epoch<<endl;
 assert(status);
 cerr<<"done "<<omp_get_wtime()-epoch<<endl;
 return unmatched||all.counts.contains("mate")||(rawMode&&all.counts.contains("raw_source_review"))?3:0;
}
