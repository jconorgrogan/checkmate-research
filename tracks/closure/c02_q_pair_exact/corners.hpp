#pragma once
// After b6xc5, g6xf5 or g3xf4, the corner knight can leave.
// Its rook steps onto the corner, makes a triangle and steps back.
bool releaseRook(const Pos& x,int s,bool noDP,const Pos& u,Move m,Bridge& b){
 if(m.t!=P||m.cap!=N||!inside(u))return false;
 int c=u.turn,i=home(c,m.a);
 if(i!=17&&i!=22)return false;
 int edge=home(c,i==17?0:7),near=home(c,i==17?1:6);
 if(!(u.p[c][N]&bit(edge))||!(u.p[c][R]&bit(near)))return false;
 return shifts(u,!c,[&](Pos base,Move wait){
  if(!reached(base,s))return false;
  for(int dist=2;dist<=5;dist++){
   int a=edge+step(c),d=edge+dist*step(c);
   b.len=0;b.base=base;
   auto add=[&](int from,int to,int t){
    b.add((b.len/2)%2?wait:undo(wait));b.add({from,to,t});
   };
   b.add(m);add(edge,m.a,N);add(near,edge,R);add(edge,a,R);add(a,d,R);
   add(d,edge,R);add(edge,near,R);add(m.a,edge,N);
   if(validates(b,x,s,noDP)){b.kind="rook_release";return true;}
  }
  return false;
 });
}
// Take the rook on its corner before the enemy knight plugs that
// corner. The final pawn capture seals it only after the surviving
// knight has left. Replay both the transit and the closing suffix.
bool cornerTake(const Pos& x,int s,bool noDP,Move m,Bridge& b){
 if(m.t!=N||(m.cap!=R&&m.cap!=B))return false;
 int v=x.turn,c=!v,k=home(v,m.b);
 if(m.cap==B){if(k!=2)return false;k=1;}
 else if(k!=1&&k!=6)return false;
 int edge=home(v,k==1?0:7),pawn=edge+step(v),gate=home(v,k==1?17:22);
 if(!(x.p[v][N]&bit(edge))||!(x.p[v][P]&bit(gate))||(x.occ()&bit(pawn))||
    popcount(x.p[c][N])>=2)return false;
 Pos a=x;a.p[v][N]^=bit(edge);a.p[v][P]^=bit(pawn)|bit(gate);
 a.p[c][N]^=bit(m.b);
 U staging=nn[m.b]&~a.occ();
 while(staging){
  int end=take(staging);
  U origins=nn[gate]&~(a.occ()|bit(end));
  while(origins){
   int victim=take(origins);
   U from=nn[gate]&~(a.occ()|bit(end)|bit(victim));
   while(from){
    int rider=take(from);
    U before=nn[end]&~(a.occ()|bit(victim)|bit(rider)|bit(gate));
    if(m.cap==B)before&=bit(m.b);
    while(before){
     int j=take(before);
     Pos z=a;z.p[v][N]|=bit(rider);z.p[c][N]|=bit(victim)|bit(j);
     bool hit=m.cap==B?afterCapture(z,s,false,j,B,b):transit(z,s,false,j,R,edge,edge,b);
     if(!hit||b.len>34)continue;
     b.add({rider,gate,N});b.add({j,end,N});b.add({gate,edge,N});
     b.add({victim,gate,N});b.add({pawn,gate,P,N});b.add({end,m.b,N});
     if(validates(b,x,s,noDP)){b.kind="late_plug";return true;}
    }
   }
  }
 }
 return false;
}
// If the knight blocking the released corner is the opponent's,
// interleave four waits with the rook triangle. Restore the mover's
// shifted piece only after the knight has plugged the corner again.
bool foreignPlug(const Pos& x,int s,bool noDP,const Pos& u,Move m,Bridge& b){
 if(m.t!=P||!inside(u))return false;
 int c=u.turn,v=!c;
 for(int k:{0,7}){
  int edge=home(c,k),near=home(c,k?6:1),a=edge+step(c),d=edge+2*step(c);
  if(!(u.p[v][N]&bit(edge))||!(u.p[c][R]&bit(near))||!(nn[edge]&bit(m.a)))continue;
  if(shifts(u,c,[&](Pos base,Move w){
   if(!reached(base,s))return false;
   Pos y=base;
   if(!legalStep(y,m)||!legalStep(y,{edge,m.a,N})||!legalStep(y,{near,edge,R}))return false;
   return shifts(y,v,[&](Pos,Move wait){
    b.base=base;b.len=0;b.add(m);b.add({edge,m.a,N});b.add({near,edge,R});
    b.add(wait);b.add({edge,a,R});b.add(undo(wait));b.add({a,d,R});
    b.add(wait);b.add({d,edge,R});b.add(undo(wait));b.add({edge,near,R});
    b.add({m.a,edge,N});b.add(undo(w));
    if(validates(b,x,s,noDP)){b.kind="foreign_plug";return true;}
    return false;
   });
  }))return true;
 }
 return false;
}
// Before h2xg3 closes the last waiting knight, perform Black's exit
// and restore the plug with Ng3-h1, ...N-g3, hxg3 and a black wait.
bool lateWhiteSeal(const Pos& x,int s,bool noDP,const Pos& u,Move m,Bridge& b){
 if(!u.turn||m.t!=P||!(x.p[0][N]&bit(7))||!(x.p[0][P]&bit(22))||
    (x.occ()&bit(15))||popcount(x.p[1][N])>=2||!inside(u))return false;
 return shifts(u,1,[&](Pos a,Move w){
  if(w.b==m.b||w.b==15)return false;
  a.p[0][P]^=bit(15)|bit(22);a.p[0][N]^=bit(7)|bit(22);
  U choices=nn[22]&~(a.occ()|bit(m.b)|bit(7));
  while(choices){
   int j=take(choices);
   Pos p=a;p.p[1][N]|=bit(j);
   if(!inside(p))continue;
   Pos z=p.play(m);
   bool ok=kingWalk(z,s,false,p,m,b)||localDoor(z,s,false,p,m,b);
   if(!ok&&m.a==50&&!p.p[1][Q]&&!m.dp())ok=earlierDoor(z,s,false,m,true,b);
   if(!ok||b.len>36)continue;
   b.add({22,7,N});b.add({j,22,N});b.add({15,22,P,N});b.add(undo(w));
   if(validates(b,x,s,noDP)){b.kind="late_white_seal";return true;}
  }
  return false;
 });
}
// The c8 bishop can fall before a7xb6. Evacuate the capturing
// knight while the unsealed rook triangulates on the back rank.
bool earlyBishop(const Pos& x,int s,bool noDP,Move m,Bridge& b){
 if(m.t!=N||m.cap!=B||m.b!=58||!x.turn||!(x.p[1][N]&bit(56))||
    !(x.p[1][R]&bit(57))||!(x.p[1][P]&bit(41))||(x.occ()&bit(48))||
    popcount(x.p[0][N])!=1)return false;
 return shifts(x,1,[&](Pos p,Move w){
  if(w.a==56||w.a==57||w.b==48)return false;
  for(int victim:{24,35})for(int rider:{35,24}){
   if(victim==rider||((bit(victim)|bit(rider))&p.occ()))continue;
   p.turn=0;
   b.base=p;b.base.p[0][N]=bit(41)|bit(victim);
   b.base.p[1][P]^=bit(41)|bit(48);
   b.base.p[1][N]^=bit(56)|bit(rider);b.base.p[1][B]|=bit(58);
   b.len=0;
   b.add({41,58,N,B});b.add({57,56,R});b.add({58,41,N});b.add({56,58,R});
   b.add({41,26,N});b.add({58,57,R});b.add({26,32,N});b.add({rider,41,N});
   b.add({32,42,N});b.add({41,56,N});b.add({victim,41,N});b.add({48,41,P,N});
   b.add({42,48,N});b.add(undo(w));b.add({48,58,N});
   if(validates(b,x,s,noDP)){b.kind="early_bishop";return true;}
  }
  return false;
 });
}
