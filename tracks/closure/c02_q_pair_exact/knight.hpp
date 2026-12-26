#pragma once
// Positive shortcuts only. The terminal knight can arrive via a different
// capture square. Every intermediate check and the final EP field are tested.
bool transit(const Pos& x,int starter,bool noDP,int end,int type,int src,int at,Bridge& out,
             bool diagonal=false,bool split=false){
 int v=x.turn,c=!v; // v lost the piece
 if(!(x.p[c][N]&bit(end)))return false;
 Pos fixed=x;fixed.p[c][N]^=bit(end);
 U need=bit(src)|bit(at);
 if(split){
  assert(type==P&&!diagonal&&at==src+2*step(v));
  need|=bit(src+step(v));
 }
 if((fixed.occ()&need)||(end!=at&&(nn[home(v,4)]&bit(at))))return false;
 Pos material=x;material.p[v][type]|=bit(src);
 auto key=shape(material);
 if(diagonal)key.p[c][N]++;
 if(!dictionary.contains(key))return false;
 auto attempt=[&](const Pos& shifted,Move wait){
  U walls=fixed.occ()|shifted.occ();
  if(walls&need)return false;
  U frontier=bit(end),seen=frontier|walls|nn[home(v,4)];
  int next[64]={};
  for(int d=0;d<=8&&frontier;d++){
   if(frontier&bit(at)){
    Pos base=(d%2?shifted:fixed);
    base.turn=src==at?c:v;
    base.p[v][type]|=bit(src);
    U from=nn[at]&~(base.occ()|nn[home(v,4)]);
    while(from){
     int i=take(from);
     auto tryLine=[&](int second,int initial){
      out.base=base;out.base.p[c][N]|=bit(initial);
      if(second>=0)out.base.p[c][N]|=bit(second);
      if(phi(out.base)!=starter||!inside(out.base)||!reached(out.base,starter))return false;
      out.len=0;
      if(second>=0){
       int far=src+2*step(v);
       out.add({src,far,P});out.add({second,at,N});out.add({far,at,P,N});
      }else if(split){
       int via=src+step(v);
       out.add({src,via,P});out.add({initial,i,N});out.add({via,at,P});
      }else if(src!=at)out.add({src,at,type});
      out.add({i,at,N,type});
      int left=d;
      for(int k=at;k!=end;k=next[k]){
       out.add(left%2?undo(wait):wait);
       out.add({k,next[k],N});left--;
      }
      if(!validates(out,x,starter,noDP))return false;
      out.kind=type==R?"rook":type==N?"knight_pair":diagonal?"pawn_diagonal":split?"pawn_split":
               src==at?"pawn":abs(src-at)==16?"pawn_double":"pawn_single";
      if(split)meters.splitVictim++;
      return true;
     };
     if(split){
      U initial=nn[i]&~(base.occ()|need|nn[home(v,4)]);
      while(initial)if(tryLine(-1,take(initial)))return true;
     }else if(!diagonal){if(tryLine(-1,i))return true;}
     else{
      U other=from;
      while(other)if(tryLine(take(other),i))return true;
     }
    }
    return false;
   }
   U more=0;
   while(frontier){
    int cur=take(frontier);U a=nn[cur]&~seen;
    more|=a;seen|=a;
    while(a)next[take(a)]=cur;
   }
   frontier=more;
  }
  return false;
 };
 if(end==at)return attempt(fixed,{});
 return shifts(fixed,v,[&](Pos shifted,Move w){
  // A trapped defender (notably Ng1 with h3 blocked) may vacate the
  // endpoint immediately before the last hop. It is not an interior
  // route square. Overlap with a pawn push is still rejected by need.
  return attempt(shifted,w);
 });
}

// A bishop on c/f never had to leave home. After its death the knight
// clears the square temporarily. The defender can now use a queen or
// rook triangle, or offer its missing queen on the vacated c-square.
bool afterCapture(const Pos& x,int starter,bool noDP,int t,int cap,Bridge& out){
 int v=x.turn,c=!v;
 if(!(x.p[c][N]&bit(t))||x.check(v))return false;
 Pos fixed=x;fixed.p[c][N]^=bit(t);
 int q=home(v,3);
 bool offer=cap==B&&home(v,t)==2&&!x.p[v][Q]&&!(x.occ()&bit(q));
 return shifts(x,v,[&](Pos y,Move w){
  Pos base=y;base.turn=c;base.p[c][N]^=bit(t);base.p[v][cap]|=bit(t);
  if(offer){
   if(base.occ()&bit(q))return false;
   base.p[v][Q]=bit(q);
  }
  U orig=nn[t]&~(base.occ()|nn[home(v,4)]);
  while(orig){
   int i=take(orig);out.base=base;out.base.p[c][N]|=bit(i);
   if(phi(out.base)!=starter||!inside(out.base)||!reached(out.base,starter))continue;
   U away=nn[t]&~(fixed.occ()|nn[home(v,4)]);
   while(away){
    int a=take(away);
    auto beginLine=[&](){
     out.len=0;out.add({i,t,N,cap});out.add(undo(w));out.add({t,a,N});
    };
    if(offer){
     beginLine();out.add({q,t,Q});out.add({a,t,N,Q});
     if(validates(out,x,starter,noDP)){out.kind="bishop_queen";return true;}
     continue;
    }
    U bounce=nn[a]&~(fixed.occ()|bit(t)|nn[home(v,4)]);
    while(bounce){
     int b=take(bounce);
     if(cycles(fixed,v,fixed.occ()|bit(a)|bit(b),3,[&](Move* loop){
      beginLine();
      out.add(loop[0]);out.add({a,b,N});
      out.add(loop[1]);out.add({b,a,N});
      out.add(loop[2]);out.add({a,t,N});
      return validates(out,x,starter,noDP);
     })){out.kind=cap==B?"bishop_cycle":"pawn_cycle";return true;}
    }
   }
   // A different origin can also avoid an initial check.
  }
  return false;
 });
}

// The second knight on g1 can belong to either side. Keep h3 open
// until the rook has traversed the newly opened f1. Reflect for Black.
bool bishopRelay(const Pos& x,int starter,bool noDP,Bridge& out){
 int v=x.turn,c=!v;
 int f=home(v,5),g=home(v,6),h=home(v,7),p=home(v,15),q=home(v,23);
 int rider=(x.p[v][N]&bit(g))?v:c;
 if(!(x.p[c][N]&bit(f))||!(x.p[rider][N]&bit(g))||!(x.p[v][R]&bit(p))||!(x.p[v][P]&bit(q))||
    (x.occ()&bit(h)))return false;
 Pos y=x;y.turn=c;y.p[v][P]^=bit(p)|bit(q);y.p[v][R]^=bit(h)|bit(p);
 y.p[v][B]|=bit(f);y.p[c][N]^=bit(f);y.p[rider][N]^=bit(g)|bit(q);
 U origins=nn[f]&~y.occ();
 while(origins){
  int a=take(origins);out.base=y;out.base.p[c][N]|=bit(a);
  if(!inside(out.base)||!reached(out.base,starter))continue;
  U away=nn[a]&~(x.occ()|nn[home(v,4)]|bit(p)|bit(h));
  while(away){
   int z=take(away);
   out.len=0;
   out.add({a,f,N,B});out.add({h,g,R});out.add({f,a,N});out.add({g,f,R});
   out.add({a,z,N});out.add({f,h,R});
   if(rider==v)out.add({z,a,N});
   out.add({q,g,N});
   if(rider==v)out.add({a,z,N});
   out.add({p,q,P});
   out.add({z,a,N});out.add({h,p,R});out.add({a,f,N});
   if(validates(out,x,starter,noDP)){out.kind=rider==v?"defender_relay":"bishop_relay";return true;}
  }
 }
 return false;
}

bool hunt(const Pos& x,int starter,bool noDP,Move m,Bridge& out){
 if(m.t!=N||m.ep||x.ep>=0)return false;
 int v=x.turn,c=!v;
 if(!(x.p[c][N]&bit(m.b)))return false;
 meters.huntTries++;
 if(m.cap==R){
  int h=home(v,7),g=home(v,6),p=home(v,15);
  if(v)for(int dest:{57,48,56}){
   if(dest==m.b)continue;
   int src=dest==56?57:56;
   if(transit(x,starter,noDP,m.b,R,src,dest,out)||
      transit(x,starter,noDP,m.b,R,dest,dest,out))return true;
  }
  for(int dest:{g,p,h}){
   if(dest==m.b)continue;
   int src=dest==h?g:h;
   if(transit(x,starter,noDP,m.b,R,src,dest,out)||
      transit(x,starter,noDP,m.b,R,dest,dest,out))return true;
  }
  return false;
 }
 if(m.cap==B)return afterCapture(x,starter,noDP,m.b,B,out)||
   (home(v,m.b)==5&&bishopRelay(x,starter,noDP,out));
 if(m.cap!=P)return false;
 int j=home(v,m.b);
 // If the pawn died on b3/e3/g3 after taking a knight, it could have
 // advanced twice in one move before taking the same knight two ranks
 // farther up. The surviving knight must still return to the endpoint.
 if(j==17||j==20||j==22){
  for(int file:{0,5,7})if(abs(file-j%8)==1){
   int a=home(v,8+file);
   if(transit(x,starter,noDP,m.b,P,a,m.b+2*step(v),out,true))return true;
  }
 }
 if(j/8==1||j/8==2){
  int a=home(v,8+j%8),b=a+step(v);
  if(j/8==2&&transit(x,starter,noDP,m.b,P,a,a,out))return true;
  if(j/8==2&&transit(x,starter,noDP,m.b,P,a,b+step(v),out,false,true))return true;
  if(j/8==1&&transit(x,starter,noDP,m.b,P,a,b,out))return true;
  if(transit(x,starter,noDP,m.b,P,a,b+step(v),out))return true;
 }
 if(j/8==1&&afterCapture(x,starter,noDP,m.b,P,out))return true;
 return false;
}

// Leave the last defender knight alive through the transit. It then
// jumps to the pawn's destination and dies there. The prior pawn square
// must be empty in the endpoint, including of the other attacking knight.
bool postponeKill(const Pos& x,int starter,bool noDP,Move m,Bridge& out){
 int v=x.turn,c=!v;
 U pawns=x.p[c][P]&~rel(c,65280);
 while(pawns){
  int j=take(pawns);U prev=pc[v][j]&~x.occ();
  while(prev){
   int i=take(prev);
   Pos a=x;a.p[c][P]^=bit(i)|bit(j);
   U origins=nn[j]&~(a.occ()|nn[home(c,4)]);
   while(origins){
    int k=take(origins);Pos p=a;p.p[v][N]|=bit(k);
    if(!hunt(p,starter,false,m,out))continue;
    out.add({k,j,N});out.add({i,j,P,N});
    if(validates(out,x,starter,noDP)){meters.postponed++;return true;}
   }
  }
 }
 return false;
}

// Back up through short suffixes to find a time when a waiting piece
// still existed, a transit square was open, or the victim could be
// taken before advancing. Never infer exclusion from this search.
bool knightSuffix(const Pos& x,int starter,bool noDP,Move m,Bridge& out){
 int v=x.turn,c=!v;
 struct Item{Pos p;Move move;int parent,depth;};
 vector<Item> q{{x,{},-1,0}};
 unordered_set<Pos,Hash> seen{x};
 constexpr int limit=512;
 meters.suffixTrials++;
 for(int k=0;k<int(q.size());k++){
  Pos p=q[k].p;int d=q[k].depth;
  meters.suffixNodes++;
  if(d&&p.turn==v){
   auto finish=[&](){
    for(int z=k;z;z=q[z].parent)out.add(q[z].move);
    if(!validates(out,x,starter,noDP))return false;
    meters.suffixWins++;return true;
   };
   U knights=p.p[c][N];
   while(knights){
    int end=take(knights);
    if(end==m.b&&hunt(p,starter,false,m,out)&&finish())return true;
    if(d==2&&end==m.b&&!p.p[v][N]&&(m.cap==R||m.cap==P)&&
       postponeKill(p,starter,false,m,out)&&finish())return true;
    if(m.cap==R&&end!=m.b){
     for(int a:{6,7,15}){
      int sqr=home(v,a);
      if(transit(p,starter,false,end,R,sqr,sqr,out)&&finish())return true;
     }
    }
    if(m.cap==P){
     // Restore a home pawn on a missing file, including the case of
     // an earlier N x N instead of a pawn taking that same knight.
     U homeP=rel(v,65280)&~p.p[v][P];
     while(homeP){
      int a=take(homeP);
      if((rel(v,inner)&bit(m.b))&&a!=m.b)continue;
      if((p.occ()&~bit(end))&bit(a))continue;
      for(int n:{0,1,2}){
       if(transit(p,starter,false,end,P,a,a+n*step(v),out)&&finish())return true;
      }
      if(transit(p,starter,false,end,P,a,a+2*step(v),out,false,true)&&finish())return true;
     }
    }
    if(m.cap==N){
     U options=nn[end]&~p.occ();
     while(options){
      int j=take(options);
      if(transit(p,starter,false,end,N,j,j,out)&&finish())return true;
     }
    }
   }
  }
  if(d>=8||q.size()>=limit)continue;
  // Prefer returning a captured knight over arbitrary quiet detours.
  auto add=[&](const Pos& y,Move move){
   if(q.size()<limit&&seen.insert(y).second)q.push_back({y,move,k,d+1});
  };
  int side=!p.turn;
  auto test=[&](Move a){
   Pos y=p;y.turn=side;
   y.p[side][a.t]^=bit(a.a)|bit(a.b);
   if(a.cap==N)y.p[!side][N]|=bit(a.b);
   if(!x.p[v][N]&&(a.cap==N||a.t==P)&&!feasible(y))return;
   if(!y.check(!side))add(y,a);
  };
  U occ=p.occ();
  bool restore=popcount(p.p[!side][N])<2&&popcount(p.men(!side))<16;
  U pawns=p.p[side][P]&~rel(side,65280);
  while(pawns){
   int j=take(pawns),i=j-step(side);
   if(restore){
    U orig=pc[!side][j]&~occ;
    while(orig)test({take(orig),j,P,N});
   }
   if(!(occ&bit(i)))test({i,j,P});
  }
  for(int t:{R,N}){
   U moving=p.p[side][t]&~corners;
   while(moving){
    int j=take(moving);
    U orig=(t==N?nn[j]:slides(j,R,occ)&rel(side,box))&~occ;
    while(orig){
     int i=take(orig);test({i,j,t});
     if(restore&&side==v&&m.cap==P)test({i,j,t,N});
    }
   }
  }
 }
 return false;
}
