#pragma once
// Local positive certificates only. Input and output are full legal states.
struct Metrics{
 uint64_t calls=0,expanded=0,discovered=0,peak=0,split=0,early=0,loop3=0,loop5=0,hunt=0,delay=0,joins=0;
 uint64_t huntTries=0,qTries=0,qWins=0,qSteps=0,qPeak=0,earlier=0;
 uint64_t knightPair=0,suffixTrials=0,suffixNodes=0,suffixWins=0,rook=0,bishop=0,pawn=0;
 uint64_t postponed=0,splitVictim=0;
};
thread_local Metrics meters;
thread_local ostream* hard=nullptr;
thread_local ostream* specials=nullptr;
thread_local set<string> saved;
struct Bridge{
 Pos base;
 Move seq[40];
 int len=0; const char* kind="direct";
 void add(Move m){assert(len<40);seq[len++]=m;}
};
Move undo(Move m){assert(m.cap==Z);swap(m.a,m.b);return m;}
// Check each constructed ply independently of the geometric proposal.
bool legalStep(Pos& x,Move m){
 int c=x.turn;
 U dest=bit(m.b),o=x.occ();
 if((bit(m.a)&corners)||m.cap==K||!(x.p[c][m.t]&bit(m.a))||(dest&(x.men(c)|corners))||
    x.type(!c,m.b)!=m.cap||m.ep||m.prom!=Z)return false;
 if(m.t==P){
  if(home(c,m.b)/8==7)return false;
  if(m.cap!=Z){if(!(dest&pc[c][m.a]))return false;}
  else if(m.b!=m.a+step(c)){
   if(home(c,m.a)/8!=1||m.b!=m.a+2*step(c)||(o&bit(m.a+step(c))))return false;
  }
 }else if(!((m.t==N?nn[m.a]:m.t==K?king[m.a]:slides(m.a,m.t,o))&dest))return false;
 x=x.play(m);
 return !x.check(c);
}
bool validates(const Bridge& a,const Pos& x,int starter,bool noDP){
 if(!a.len||(noDP&&a.seq[a.len-1].dp())||!inside(a.base)||!reached(a.base,starter))return false;
 Pos y=a.base;
 for(int i=0;i<a.len;i++)if(!legalStep(y,a.seq[i]))return false;
 return y==x;
}
// Candidate displacements. Generated in either direction. No result is
// accepted from this routine alone. The final bridge is replayed forward.
template<class F> bool shifts(const Pos& x,int c,F visit){
 U o=x.occ();
 for(int t:{R,N,K}){
  U q=x.p[c][t]&~corners;while(q){
   int i=take(q);U a=(t==N?nn[i]:t==K?king[i]:slides(i,t,o))&~o;
   while(a){
    int j=take(a);Pos y=x;y.p[c][t]^=bit(i)|bit(j);
    if(visit(y,Move{i,j,t}))return true;
   }
  }
 }
 return false;
}
// Find an actual odd cycle of a slider after the pawn release.
// occ contains both ends of the opponent's shuttle as obstacles.
template<class F> bool cycles(const Pos& x,int c,U occ,int len,F accept){
 for(int t:{B,Q,R}){
  U a=x.p[c][t]&~corners;while(a){
   int i=take(a);U walls=occ&~bit(i);
   U ends=slides(i,t,walls)&~walls;
   if(!ends)continue;
   Move loop[5];
   auto dfs=[&](auto&& rec,int at,U visited,int d)->bool{
    U dest=slides(at,t,walls)&~(bit(i)|walls);
    if(d==len-2)dest&=ends;
    else dest&=~visited;
    while(dest){
     int to=take(dest);loop[d]={at,to,t};
     if(d==len-2){
      loop[d+1]={to,i,t};
      if(accept(loop))return true;
     }else if(rec(rec,to,visited|bit(to),d+1))return true;
    }
    return false;
   };
   if(dfs(dfs,i,bit(i),0))return true;
  }
 }
 return false;
}
// When f7 opens, the free king may have to walk out to rank six,
// triangulate farther away, and retrace its steps. BFS in square x parity.
// Use a conservative union of the two waiter placements, then replay.
bool kingWalk(const Pos& x,int starter,bool noDP,const Pos& u,Move m,Bridge& out){
 int c=u.turn;
 if(!c||!inside(u)||x.ep>=0)return false;
 int orig=lo(x.p[c][K]);
 if(!(king[orig]&~x.occ()))return false;
 return shifts(u,0,[&](Pos base,Move w){
  if((x.occ()&bit(w.b))||!(x.p[0][w.t]&bit(w.a))||!reached(base,starter))return false;
  U walls=(x.occ()|bit(w.b))&~bit(orig);
  int prev[128],q[128],n=1;
  fill_n(prev,128,-1);q[0]=orig;prev[orig]=orig;
  for(int i=0;i<n;i++){
   int at=q[i],par=1-at/64;
   U dest=king[at%64]&~walls;
   while(dest){
    int j=take(dest),code=j+64*par;
    if(prev[code]>=0)continue;
    Pos t=x;t.p[c][K]=bit(j);
    if(!par)t.p[0][w.t]^=bit(w.a)|bit(w.b);
    if(t.check(c))continue;
    q[n++]=code;prev[code]=at;
    if(code==orig+64){
     Line line;
     for(int f=code;f!=orig;f=prev[f])line.push_back({prev[f]%64,f%64,K});
     if(line.size()>19)return false;
     out.len=0;out.base=base;out.add(m);
     int h=0;
     for(auto it=line.rbegin();it!=line.rend();it++){out.add(h++%2?w:undo(w));out.add(*it);}
     out.kind="king_walk";return validates(out,x,starter,noDP);
    }
   }
  }
  return false;
 });
}
// The last free knight may be boxed by its own third-rank pawn.
// Delay that pawn until the free king's odd walk is complete, then
// restore a black waiter. A failed proposal has no exclusion force.
bool delayedWalk(const Pos& x,int starter,bool noDP,const Pos& u,Move m,Bridge& out){
 if(!u.turn||m.t!=P||m.a!=53||!inside(u))return false;
 return shifts(u,1,[&](Pos p,Move w){
  if(w.b==m.b)return false;
  for(U paw=p.p[0][P]&0xff0000ULL;paw;){
   int j=take(paw),i=j-8;
   if(p.occ()&bit(i))continue;
   Pos a=p;a.p[0][P]^=bit(i)|bit(j);
   if(!inside(a)||!kingWalk(a.play(m),starter,false,a,m,out)||out.len>38)continue;
   out.add({i,j,P});out.add(undo(w));
   if(validates(out,x,starter,noDP))return true;
  }
  return false;
 });
}
#include "knight.hpp"
// On the capture itself, try a split or triangle, including schedules
// that delay the corner knight. Search backwards so every intervening
// wait is a legal edge, including a late h-pawn push. Only a validated
// reached base can certify a pair. A miss falls through to full retro.
bool bishopArrival(const Pos& x,int starter,bool noDP,Bridge& out){
 int c=!x.turn;
 if(rel(c,x.p[c][B])!=(bit(47)|bit(5))||
    rel(c,x.p[c][N])!=(bit(63)|bit(46))||
    rel(!c,x.p[!c][P])!=(65280^bit(15))||
    rel(c,x.p[!c][N])!=bit(6))return false;
 vector<Move> suffix;
 unordered_set<Pos,Hash> seen;
 auto visit=[&](auto&& self,const Pos& y)->bool{
  if(inside(y)){
   if(!reached(y,starter))return false;
   out.base=y;out.len=0;out.kind="bishop_arrival";
   for(auto i=suffix.rbegin();i!=suffix.rend();++i)out.add(*i);
   return validates(out,x,starter,noDP);
  }
  if(suffix.size()>=10||seen.size()>=4000||!seen.insert(y).second)return false;
  bool hit=false;
  reverseEdges(y,suffix.empty()&&noDP,[&](const Pos& p,Move m){
   if(hit||m.prom!=Z||m.ep)return;
   suffix.push_back(m);hit=self(self,p);suffix.pop_back();
  });
  return hit;
 };
 return visit(visit,x);
}
// After Bxh6 (or its reflection), a pawn release may let a slider
// shuttle while the attacking knight arrives late. Try only literal
// suffixes from a reached frame. Failure has no exclusion force.
bool bishopChild(const Pos& x,int starter,bool noDP,const Pos& u,Move m,Bridge& out){
 int v=u.turn,c=!v;
 auto s=[&](int j){return home(c,j);};
 if(m.cap!=Z||!(u.p[c][B]&bit(s(47)))||!(u.p[c][N]&bit(s(46)))||
    !(u.p[c][P]&bit(s(18)))||rel(v,u.p[v][P])!=(65280^bit(15)))return false;
 Pos a=u;a.turn=c;
 if(a.occ()&(bit(s(2))|bit(s(11))|bit(s(55))))return false;
 a.p[c][B]^=bit(s(47))|bit(s(2));a.p[c][P]^=bit(s(18))|bit(s(11));
 a.p[v][N]|=bit(s(18));a.p[v][P]|=bit(s(55));
 Move d{s(11),s(18),P,N},h{s(55),s(47),P},b{s(2),s(47),B,P};
 return shifts(a,c,[&](Pos base,Move n){
  if(n.a!=s(46)||!inside(base)||!reached(base,starter))return false;
  out.base=base;out.kind="bishop_child";
  if(m.dp()){
   int midSquare=m.a+step(v);
   out.len=0;
   out.add(d);out.add(h);out.add(undo(n));out.add({m.a,midSquare,P});
   out.add(b);out.add({midSquare,m.b,P});
   if(validates(out,x,starter,noDP))return true;
  }
  for(int t:{B,Q,R}){
   U sliders=x.p[v][t];
   while(sliders){
    int i=take(sliders);U dest=slides(i,t,x.occ())&~x.occ();
    while(dest){
     Move w{i,take(dest),t};
     out.len=0;out.add(d);out.add(m);out.add({s(2),s(11),B});out.add(w);
     out.add(undo(n));out.add(h);out.add({s(11),s(47),B,P});out.add(undo(w));
     if(validates(out,x,starter,noDP))return true;
    }
   }
  }
  return false;
 });
}
// A child of an exterior capture may release a slider. Reconstruct an
// alternative last edge of the parent after shifting an enemy waiter.
// The prefix and the entire closing suffix must pass the same replay.
bool childDoor(const Pos& x,int starter,bool noDP,const Pos& u,Move m,Bridge& out){
 if(bishopChild(x,starter,noDP,u,m,out))return true;
 int c=u.turn;
 auto anchor=[&](const Pos& p){
  bool ok=false;
  reverseEdges(p,false,[&](const Pos& a,Move edge){
   if(ok||edge.ep||edge.prom!=Z||!inside(a)||!reached(a,starter))return;
   out.base=a;out.len=0;out.add(edge);
   ok=validates(out,p,starter,false);
  });
  return ok;
 };
 return shifts(u,!c,[&](Pos y,Move wait){
  if((x.occ()&bit(wait.b))||!(x.p[!c][wait.t]&bit(wait.a))||!anchor(y))return false;
  if(m.dp()){
   int midSquare=m.a+step(c);
   out.add({m.a,midSquare,P});out.add(undo(wait));out.add({midSquare,m.b,P});
   if(validates(out,x,starter,noDP)){out.kind="child_split";return true;}
  }
  for(int len:{3,5}){
   if(cycles(x,c,x.occ()|bit(wait.b),len,[&](Move* cycle){
    out.len=1;out.add(m);
    for(int i=0;i<len;i++){out.add(i%2?wait:undo(wait));out.add(cycle[i]);}
    return validates(out,x,starter,noDP);
   })){out.kind="child_cycle";return true;}
  }
  return false;
 });
}
// An N x N exit can often be replayed with the capture one knight
// move earlier. The opponent must have a real intervening quiet move.
bool earlierKnight(const Pos& x,int starter,bool noDP,Move m,Bridge& out){
 int c=!x.turn;
 Pos fixed=x;fixed.turn=c;fixed.p[c][N]^=bit(m.b);
 return shifts(fixed,!c,[&](Pos a,Move w){
  if(w.b==m.b)return false;
  U victims=nn[m.b]&~(a.occ()|fixed.occ()|nn[home(!c,4)]);
  while(victims){
   int j=take(victims);
   U origins=nn[j]&~(a.occ()|nn[home(!c,4)]);
   while(origins){
    int i=take(origins);
    out.base=a;out.base.p[c][N]|=bit(i);out.base.p[!c][N]|=bit(j);
    out.len=0;out.add({i,j,N,N});out.add(undo(w));out.add({j,m.b,N});
    if(validates(out,x,starter,noDP))return true;
   }
  }
  return false;
 });
}
bool localDoor(const Pos& x,int starter,bool noDP,const Pos& u,Move m,Bridge& out){
 if(x.ep>=0||u.ep>=0||m.ep||m.prom!=Z)return false;
 int c=u.turn;
 if(m.t==N&&m.cap==N&&earlierKnight(x,starter,noDP,m,out)){
  out.kind="knight_pair";meters.knightPair++;return true;
 }
 if(hunt(x,starter,noDP,m,out)){meters.hunt++;return true;}
 // Recover the other representation of a fourth-rank push, and
 // delay the last move by one reversible move of each colour.
 if(m.t==P&&m.cap==Z&&home(c,m.b)/8==3){
  int orig=m.b-2*step(c),via=m.b-step(c);
  if(!(x.occ()&(bit(orig)|bit(via)))){
   Pos a=x;a.turn=c;a.p[c][P]^=bit(m.b)|bit(orig);
   if(!noDP&&inside(a)&&reached(a,starter)){
    out.len=0;out.base=a;out.add({orig,m.b,P});
    if(validates(out,x,starter,noDP)){out.kind="advance";meters.early++;return true;}
   }
   if(shifts(a,!c,[&](Pos y,Move w){
    if(!inside(y)||!reached(y,starter))return false;
    out.len=0;out.base=y;out.add({orig,via,P});out.add(undo(w));out.add({via,m.b,P});
    return validates(out,x,starter,noDP);
   })){out.kind="split";meters.split++;return true;}
   if(shifts(a,c,[&](Pos b,Move r){
    return shifts(b,!c,[&](Pos y,Move w){
     if(!inside(y)||!reached(y,starter))return false;
     out.len=0;out.base=y;out.add({orig,m.b,P});out.add(undo(w));out.add(undo(r));
     return validates(out,x,starter,noDP);
    });
   })){out.kind="advance";meters.early++;return true;}
  }
 }
 if(!inside(u)||phi(u)==starter)return false;
 // If the a-pawn blocks the b-pawn release, postpone a2-a3 until
 // the bishop returns. Four opponent waits restore the original rook.
 if(m.t==P&&home(c,m.a)==9&&m.cap==Z){
  int a=home(c,8),b=home(c,16);
  if((u.p[c][P]&bit(b))&&!(u.occ()&bit(a))){
   Pos y=u;y.p[c][P]^=bit(a)|bit(b);
   if(inside(y)&&reached(y,starter)&&shifts(y,!c,[&](Pos,Move w){
    if(w.b==m.b)return false;
    out.base=y;out.len=0;out.add(m);
    int from=home(c,2);
    out.add(w);out.add({from,m.a,B});
    out.add(undo(w));out.add({m.a,b,B});
    out.add(w);out.add({b,from,B});
    out.add(undo(w));out.add({a,b,P});
    return validates(out,x,starter,noDP);
   })){out.kind="delayed_a";meters.delay++;return true;}
  }
 }
 for(int len:{3,5}){
  if(shifts(u,!c,[&](Pos y,Move wait){
   if((x.occ()&bit(wait.b))||!(x.p[!c][wait.t]&bit(wait.a))||
      !inside(y)||!reached(y,starter))return false;
   return cycles(x,c,x.occ()|bit(wait.b),len,[&](Move* cycle){
    out.len=0;out.base=y;out.add(m);
    for(int i=0;i<len;i++){out.add(i%2?wait:undo(wait));out.add(cycle[i]);}
    return validates(out,x,starter,noDP);
   });
  })){
   out.kind=len==3?"triangle":"cycle5";
   if(len==3)meters.loop3++;else meters.loop5++;
   return true;
  }
 }
 return false;
}

// A c-pawn has already left home in p. Restore it (and its possible
// victim) in before. To arrive at p with c to move, play the pawn,
// then interleave d queen moves with d+1 moves by the same enemy
// knight. The last move takes the queen on t. No square is privileged.
bool sacrifice(const Pos& p,Pos before,Move pawn,int starter,Bridge& out){
 const int c=p.turn,h=home(c,3);
 assert(before.turn==c&&!before.p[c][Q]);
 U possible=p.p[!c][N];
 if(p.occ()&bit(h))possible&=bit(h);
 while(possible){
  int t=take(possible);
  U walls=p.occ()&~bit(t);
  if(walls&bit(h))continue;
  Pos startQ=before;
  startQ.p[!c][N]^=bit(t);startQ.p[c][Q]=bit(h);
  if(startQ.check(!c))continue;
  // Other enemy knights remain stationary after the pawn move.
  if((p.p[!c][N]&~bit(t))&nn[home(c,4)])continue;
  constexpr int D=6;
  int prev[D+1][64],q[D+1],next[D+1][64];
  U layer=bit(h);
  for(int d=0;d<=D&&layer;d++){
   if(layer&bit(t)){
    q[d]=t;
    for(int j=d;j>0;j--)q[j-1]=prev[j][q[j]];
    // For each intermediate knight square remember a continuation
    // to t. The knight must not obstruct the simultaneous queen ray.
    U options=bit(t);
    for(int j=d;j>=0&&options;j--){
     U allow=~(walls|nn[home(c,4)]);
     if(j==0)allow&=~startQ.occ();
     else{
      allow&=~(bit(q[j-1])|bit(q[j]));
      int delta=q[j]-q[j-1];
      int dx=abs(q[j]%8-q[j-1]%8),dy=abs(q[j]/8-q[j-1]/8);
      int inc=delta/max(dx,dy);
      for(int i=q[j-1]+inc;i!=q[j];i+=inc)allow&=~bit(i);
     }
     U more=0;
     while(options){
      int at=take(options);U from=nn[at]&allow&~more;
      more|=from;
      while(from)next[j][take(from)]=at;
     }
     options=more;
    }
    while(options){
     int i=take(options);
     out.base=startQ;out.base.p[!c][N]|=bit(i);
     if(phi(out.base)!=starter||!inside(out.base)||!reached(out.base,starter))continue;
     out.len=0;out.add(pawn);
     for(int j=0;j<=d;j++){
      if(j)out.add({q[j-1],q[j],Q});
      int dest=next[j][i];
      out.add({i,dest,N,j==d?Q:Z});i=dest;
     }
     if(validates(out,p,starter,false)){
      out.kind="queen";return true;
     }
    }
   }
   if(d==D)break;
   U more=0;
   while(layer){
    int i=take(layer);U dest=slides(i,Q,walls)&~walls&~more;
    // Intermediate checking queen moves could require a deflection.
    // Leave those to ordinary retro. A final check is met by N x Q.
    dest&=(~slides(home(!c,4),Q,walls)|bit(t));
    more|=dest;
    while(dest)prev[d+1][take(dest)]=i;
   }
   layer=more;
  }
 }
 return false;
}

// Search earlier opportunities for this exit. The projected core shape
// is only a proposal filter. Full forward replay is the acceptance test.
// A failure here never excludes a position from complete retro search.
bool earlierDoor(const Pos& x,int starter,bool noDP,Move m,bool dead,Bridge& out){
 int c=!x.turn;
 struct Step{Pos p;int parent,depth;Move move;};
 vector<Step> nodes{{x,-1,0,{}}};
 unordered_set<Pos,Hash> seen{x};
 const size_t limit=dead?2048:48;
 if(dead)meters.qTries++;
 for(size_t k=0;k<nodes.size()&&k<limit;k++){
  Pos p=nodes[k].p;int depth=nodes[k].depth;
  if(dead){meters.qSteps++;meters.qPeak=max<uint64_t>(meters.qPeak,k+1);}
  if(!(p.p[c][P]&bit(m.b))||(p.occ()&bit(m.a))||p.ep>=0)continue;
  Pos a=p;a.turn=c;a.p[c][P]^=bit(m.a)|bit(m.b);
  if(m.cap!=Z)a.p[!c][m.cap]|=bit(m.b);
  if(!inside(a))continue;
  bool found=false;
  if(dead&&p.turn==c&&p.p[!c][N])found=sacrifice(p,a,m,starter,out);
  if(!dead&&depth&&p.turn!=c){
   if(reached(a,starter)){
    out.base=a;out.len=0;out.add(m);out.kind="earlier";
    found=validates(out,p,starter,false);
   }
   if(!found)found=localDoor(p,starter,false,a,m,out);
  }
  if(found){
   for(int j=int(k);j;j=nodes[j].parent)out.add(nodes[j].move);
   if(validates(out,x,starter,noDP)){
    if(dead)meters.qWins++;else meters.earlier++;
    return true;
   }
  }
  if(depth>=14||nodes.size()>=limit)continue;
  reverseEdges(p,!depth&&noDP,[&](const Pos& v,Move b){
   if(v.ep>=0||b.ep||b.prom!=Z||b.dp()||nodes.size()>=limit)return;
   if(b.t==P){
    if(b.cap!=Z&&b.cap!=P&&b.cap!=N)return;
   }else if((b.t!=N&&b.t!=R)||b.cap!=Z)return;
   if(!(v.p[c][P]&bit(m.b))||(v.occ()&bit(m.a)))return;
   if(seen.insert(v).second)nodes.push_back({v,int(k),depth+1,b});
  });
 }
 return false;
}
// Delay the sealing h-pawn capture. The knight destined for h8 is
// still available to wait and to take the temporarily restored queen.
bool sealRelay(const Pos& x,int starter,bool noDP,const Pos& u,Move m,Bridge& out){
 int c=u.turn,v=!c;
 auto s=[&](int i){return home(c,i);};
 int file=home(c,m.a);
 if(m.t!=P||m.cap!=N||(file!=9&&file!=11)||u.p[c][Q]||
    u.p[v][N]!=(bit(s(63))|bit(m.b))||popcount(u.p[c][N])!=1||
    !(u.p[v][P]&bit(s(46)))||!(u.p[v][R]&bit(s(62)))||!(u.p[c][R]&rel(c,box)))return false;
 // Restore d1, unplay h7xg6 and stage both attacking knights.
 int end=lo(u.p[c][N]),r=lo(u.p[c][R]&rel(c,box)),w=r==s(7)?s(6):s(7);
 if(u.occ()&bit(w))return false;
 Pos base=u;base.p[c][R]^=bit(r)|bit(w);swap(r,w);base.p[c][N]=0;base.p[v][N]^=bit(s(63));
 base.p[v][P]^=bit(s(46));
 U need=bit(s(3))|bit(s(55))|bit(s(37))|bit(s(29));
 if(need&base.occ())return false;
 base.p[c][Q]=bit(s(3));base.p[v][P]|=bit(s(55));
 base.p[v][N]|=bit(s(37));base.p[c][N]=bit(s(29));
 U starts=nn[end]&~base.occ();
 while(starts){
  int i=take(starts);out.base=base;out.base.p[c][N]|=bit(i);
  if(!inside(out.base)||!reached(out.base,starter))continue;
  out.len=0;out.add(m);
  int k=s(37);
  auto play=[&](int a,int b,int type){
   int dest=k==s(37)?s(20):s(37);
   out.add({k,dest,N});k=dest;out.add({s(a),s(b),type});
  };
  if(file==9){
   play(2,9,B);play(3,2,Q);play(2,1,Q);play(1,3,Q);play(9,2,B);
  }else{
   play(3,11,Q);play(11,19,Q);play(19,3,Q);
  }
  out.add({k,s(3),N,Q});
  int a=s(3);
  for(int j:{20,37,31,46}){
   out.add({r,w,R});swap(r,w);
   out.add({a,s(j),N});a=s(j);
  }
  out.add({i,end,N});out.add({s(46),s(63),N});
  out.add({s(29),s(46),N});
  out.add({s(55),s(46),P,N});out.add({r,w,R});
  if(validates(out,x,starter,noDP)){out.kind="seal_relay";return true;}
 }
 return false;
}
#include "corners.hpp"
bool door(const Pos& x,int starter,bool noDP,const Pos& u,Move m,Bridge& out,bool deep=true){
 if(deep&&(releaseRook(x,starter,noDP,u,m,out)||earlyBishop(x,starter,noDP,m,out)||cornerTake(x,starter,noDP,m,out)||foreignPlug(x,starter,noDP,u,m,out)))return true;
 if(x.ep>=0||u.ep>=0||m.ep||m.prom!=Z)return false;
 int c=u.turn;
 if(m.t==N&&(m.cap==P||m.cap==R||m.cap==B||m.cap==N)){
  bool ok=localDoor(x,starter,noDP,u,m,out);
  if(!ok&&deep&&inside(u)&&reached(u,!starter)){
   if((m.cap==R||m.cap==P)&&!x.p[x.turn][N])
    ok=postponeKill(x,starter,noDP,m,out);
   if(!ok)ok=knightSuffix(x,starter,noDP,m,out);
  }
  if(ok){
   if(m.cap==R)meters.rook++;
   if(m.cap==B)meters.bishop++;
   if(m.cap==P)meters.pawn++;
  }
  return ok;
 }
 bool dead=m.t==P&&home(c,m.a)==10&&!u.p[c][Q]&&!m.dp();
 if(!dead&&localDoor(x,starter,noDP,u,m,out))return true;
 if(kingWalk(x,starter,noDP,u,m,out)||delayedWalk(x,starter,noDP,u,m,out))return true;
 if(m.t!=P)return false;
 if(!inside(u))return childDoor(x,starter,noDP,u,m,out);
 if(m.cap!=Z&&m.cap!=N)return false;
 if(deep&&lateWhiteSeal(x,starter,noDP,u,m,out))return true;
 if(!dead&&sealRelay(x,starter,noDP,u,m,out))return true;
 if(dead&&earlierDoor(x,starter,noDP,m,true,out))return true;
 if(dead)return localDoor(x,starter,noDP,u,m,out);
 if(m.dp()||(rel(c,inner)&bit(m.a)))return earlierDoor(x,starter,noDP,m,false,out);
 return false;
}
