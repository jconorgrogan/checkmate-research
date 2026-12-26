#pragma once
#include "space.hpp"
#include "walls.hpp"
#include <stdexcept>
bool feasible(const Pos& x){
 for(int c:{0,1}){
  auto p=x.p[c];int m=8-popcount(p[P]);
  if(m<0||popcount(x.men(c))>16)return false;
  int extra=max(0,popcount(p[N])-2)+max(0,popcount(p[Q])-1)+max(0,popcount(p[R])-2)+
      max(0,popcount(p[B]&light)-1)+max(0,popcount(p[B]&~light)-1);
  if(extra>m)return false;
  if(popcount(p[N]&nn[lo(x.p[!c][K])])>1)return false;
 }
 return material::walls(x);
}
// Every plausible preceding effective EP field. The mandatory double
// push itself is checked on the next reverse step.
template<class F> void previousEp(Pos u,F fn){
 fn(u);
 int c=!u.turn,d=step(c);
 U a=u.p[c][P]&rel(c,0xff000000ULL);
 while(a){
  int j=take(a),e=j-d;
  if(!(u.occ()&(bit(e)|bit(j-2*d)))&&u.live(e)){u.ep=e;fn(u);}
 }
}
template<class F> void reverseEdges(const Pos& x,bool banDouble,F emit){
 int c=!x.turn,d=step(c);U occ=x.occ();
 auto test=[&](Move m){
  if(banDouble&&m.dp())return;
  Pos u=x;u.turn=c;u.ep=-1;
  u.p[c][m.prom==Z?m.t:m.prom]^=bit(m.b);
  u.p[c][m.t]|=bit(m.a);
  if(m.cap!=Z)u.p[!c][m.cap]|=bit(m.b-(m.ep?d:0));
  if(u.check(!c)||!feasible(u))return;
  if(m.ep){u.ep=m.b;emit(u,m);return;}
  if(m.dp()&&x.ep<0&&x.live(m.a+d))return;
  previousEp(u,[&](const Pos& v){emit(v,m);});
 };
 if(x.ep>=0){
  if((x.p[c][P]&bit(x.ep+d))&&!(occ&(bit(x.ep)|bit(x.ep-d))))
   test({x.ep-d,x.ep+d,P});
  return;
 }
 U a=x.p[c][P]&~rel(c,65280);
 while(a){
  int j=take(a),i=j-d;
  if(!(occ&bit(i))){
   test({i,j,P});
   if(home(c,j)/8==3&&!(occ&bit(i-d)))test({i-d,j,P});
  }
  U orig=pc[!c][j]&~occ;
  while(orig){
   i=take(orig);
   for(int y:{N,Q,B,R,P})test({i,j,P,y});
   if(home(c,j)/8==5&&!(occ&(bit(j-d)|bit(j+d))))test({i,j,P,P,Z,true});
  }
 }
 for(int t:{B,Q,R,N,K}){
  U q=x.p[c][t]&~corners;
  while(q){
   int j=take(q);
   U orig=(t==N?nn[j]:t==K?king[j]:slides(j,t,occ))&~occ;
   while(orig){
    int i=take(orig);
    test({i,j,t});
    if(popcount(x.men(!c))<16)
     for(int y:{N,Q,B,R,P})if(y!=P||(mid&bit(j)))test({i,j,t,y});
   }
   if(t!=K&&home(c,j)/8==7&&popcount(x.p[c][P])<8){
    if(!(occ&bit(j-d)))test({j-d,j,P,Z,t});
    orig=pc[!c][j]&~occ;
    while(orig){int i=take(orig);for(int y:{N,Q,B,R})test({i,j,P,y,t});}
   }
  }
 }
}
#include "doors.hpp"
#include "promotion.hpp"
// This priority orders work only. No negative conclusion depends on it.
// Avoid invented missing sliders on arbitrary squares and retro moves
// that pile extra defects onto an otherwise intact frame.
int penalty(const Pos& x){
 int score=0;
 for(int c:{0,1}){
  auto p=x.p[c];U a=rel(c,p[P]),b=rel(c,p[B]),r=rel(c,p[R]),q=rel(c,p[Q]);
  score+=5*popcount(inner&~a)+3*(8-popcount(a))+3*popcount(b&~36ULL)
   +3*popcount(q&~8ULL)+3*popcount(r&~(box|leftBox))+5*int(!(rel(c,p[K])&24))+4*popcount(36ULL&~b)+5*int(!r);
  if(!(a&bit(10))&&!q)score+=4;
  if((a&inner)==inner&&popcount(a)==8){
   // A diagonal displacement has to agree with the number of dead knights.
   int cost=0;
   U off=a&~inner;
   while(off){
    int j=take(off);
    int file=j%8;
    cost+=min({file,abs(file-5),7-file});
   }
   score+=2*abs(cost+popcount(x.p[!c][N])-2);
  }
 }
 return score;
}
struct Node{Pos x;int next,depth;Move m;int cost=0;};
struct Work{
 int score,id;
 bool operator<(Work y)const{return score==y.score?id>y.id:score>y.score;}
};
struct Proof{
 bool found=false;size_t nodes=0;Line line;
 int coreHits=0,ghosts=0;
 const char* method="exhausted";
};
// A terminal negative frontier may not silently ignore the Black castle
// from a parent mask. Flag a feasible uncastle as unresolved. Reinstating
// rights here is a necessary test only, never a positive certificate.
bool uncastle(const Pos& x){
 if(x.turn||x.ep>=0)return false;
 for(int k:{58,62}){
  int r=k==58?59:61,corner=k==58?56:63;
  if(!(x.p[1][K]&bit(k))||!(x.p[1][R]&bit(r))||
     (x.occ()&(bit(60)|bit(corner)|(k==58?bit(57):0))))continue;
  Pos y=x;y.p[1][K]=bit(60);y.p[1][R]^=bit(r)|bit(corner);y.turn=1;
  if(y.check(0)||y.check(1)||!feasible(y))continue;
  y.p[1][K]=bit(r);
  if(!y.check(1))return true;
 }
 return false;
}
struct Facts {
 unordered_map<Pos,unsigned char,Hash> memo;
 // Lower bits positive. Upper bits negative after complete exhaustion.
 int get(const Pos& x,int starter)const{
  auto i=memo.find(x);
  if(i==memo.end())return 0;
  return (i->second&(1<<starter))?1:(i->second&(4<<starter))?-1:0;
 }
 void add(const Pos& x,int s,bool yes){
  if(memo.size()>650000)memo.clear();
  auto& m=memo[x];assert(!(m&((yes?4:1)<<s)));m|=(yes?1:4)<<s;
 }
};
thread_local Facts facts;
thread_local size_t capNodes=180000;
struct Open:runtime_error {using runtime_error::runtime_error;};
struct Record{Pos from;Move m;string tag;int depth;};
using Ledger=unordered_map<Pos,Record,Hash>;
const Ledger* completeBoundary[2]{};
const Ledger* knownLeaks[2]{};
template<class Covered>
bool solve(const Pos& root,int starter,bool noDP,Covered covered,
           const Pos* hint=nullptr,Move exitMove={}){
 meters.calls++;
 if(!noDP){
  int code=facts.get(root,starter);
  if(code)return code>0;
 }
 Bridge bridge;
 if(hint&&offerPromotion(root,starter,exitMove,bridge)){facts.add(root,starter,true);return true;}
 if(hint&&door(root,starter,noDP,*hint,exitMove,bridge)){
  assert(validates(bridge,root,starter,noDP));
  facts.add(root,starter,true);return true;
 }
 if((!hint||exitMove.t==B)&&bishopArrival(root,starter,noDP,bridge)){
  facts.add(root,starter,true);return true;
 }
 vector<Node> nodes;
 nodes.reserve(64);
 unordered_set<Pos,Hash> seen;
 priority_queue<Work> todo;
 nodes.push_back({root,-1,0,{}});todo.push({0,0});
 if(!noDP)seen.insert(root);
 bool castleGap=false;
 while(!todo.empty()){
  int k=todo.top().id;todo.pop();
  auto n=nodes[k];meters.expanded++;
  bool found=false;
  castleGap|=uncastle(n.x);
  int waits=0;
  reverseEdges(n.x,k==0&&noDP,[&](const Pos& u,Move m){
   if(found)return;
   if(inside(u)){
    if(reached(u,starter)){found=true;return;}
    if(k&&completeBoundary[!starter]&&reached(u,!starter)&&
       !completeBoundary[!starter]->contains(n.x)){
     found=true;return;
    }
    if((k||!hint)&&k<72&&door(n.x,starter,k==0&&noDP,u,m,bridge,k==0)){
     assert(validates(bridge,n.x,starter,k==0&&noDP));found=true;
    }
    return;
   }
   if(knownLeaks[!starter]&&knownLeaks[!starter]->contains(u))return;
   if((knownLeaks[starter]&&knownLeaks[starter]->contains(u))||covered(u)){found=true;return;}
   int status=facts.get(u,starter);
   if(status){found=status>0;return;}
   if(!seen.insert(u).second)return;
   int cost=n.cost+3;
   if(m.cap==Z&&(m.t==N||m.t==R||m.t==K)&&waits++)cost+=4;
   if(m.cap!=Z){
    int sqr=home(!u.turn,m.b);
    if(m.cap==Q&&sqr!=3)cost+=12;
    if(m.cap==B&&sqr!=2&&sqr!=5)cost+=16;
    if(m.cap==R&&!((box|leftBox)&bit(sqr)))cost+=14;
    if(m.cap==P&&sqr/8>2)cost+=5;
    if(m.t==P&&m.cap!=N)cost+=6;
   }
   if(m.prom!=Z||m.ep||u.ep>=0)cost+=10;
   todo.push({penalty(u)+cost,int(nodes.size())});
   nodes.push_back({u,k,n.depth+1,m,cost});
  });
  if(found){
   for(int j=k;j>=0;j=nodes[j].next)facts.add(nodes[j].x,starter,true);
   return true;
  }
  if(nodes.size()>capNodes)throw Open("node_limit");
 }
 if(castleGap)throw Open("possible_parent_castle");
 for(auto& y:seen)facts.add(y,starter,false);
 return false;
}
