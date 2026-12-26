#pragma once
// A last Rxa3 can take the very rook born on a8. Vacate a8 with
// the b-rook, promote, and bring both rooks back down the a-file.
// Check every ply with the general move generator, including promotion.
bool offerPromotion(const Pos& x,int s,Move edge,Bridge& b){
 if(x.turn||edge.t!=R||edge.a!=56||edge.b!=16||edge.cap!=P||
    !(x.p[1][P]&bit(41))||!(x.p[1][R]&bit(16))||!(x.p[1][R]&bit(55))||
    popcount(x.p[0][N])!=1||x.ep>=0||(x.occ()&(bit(8)|bit(48)|bit(57))))return false;
 b.base=x;b.base.turn=1;
 b.base.p[1][R]^=bit(16)|bit(57);b.base.p[1][P]^=bit(41)|bit(48);
 b.base.p[0][N]|=bit(41);b.base.p[0][P]|=bit(8);
 if(!reached(b.base,s))return false;
 b.kind="promotion_return";b.len=0;
 b.add({48,41,P,N});b.add({8,16,P});b.add({57,56,R});b.add({16,24,P});
 b.add({56,57,R});b.add({24,32,P});b.add({57,56,R});b.add({32,40,P});
 b.add({56,57,R});b.add({40,48,P});b.add({55,63,R});b.add({48,56,P,Z,R});
 b.add({63,55,R});b.add({56,24,R});b.add({57,56,R});b.add({24,16,R});
 b.add({56,16,R,R});
 Pos y=b.base;
 for(int i=0;i<b.len;i++){
  bool ok=false;Pos next;
  moves(y,[&](Move m,const Pos& dst){
   if(m.a==b.seq[i].a&&m.b==b.seq[i].b&&m.prom==b.seq[i].prom){next=dst;ok=true;}
  });
  if(!ok)return false;
  y=next;
 }
 return y==x;
}
