#pragma once
// Work backwards from the exact landing. Only the released king and
// the surviving corner knight move. Reverse one white and one black
// move per layer. The king can have been in check before its move.
template<class Accept>
bool pawn_route(const Position& x, Move m, Accept ok){
 int corner=m.to==B3?A1:H1;
 if(!(x.pieces(BLACK,KNIGHT)&bit(corner))||x.pieces(WHITE,QUEEN))return false;
 struct Node {int k,n,parent;};
 vector<Node> q{{x.king_square(WHITE),corner,-1}};
 Position bare=x;bare.remove_piece(corner);bare.remove_piece(q[0].k);
 U seen[64]{};seen[corner]=bit(q[0].k);
 for(int i=0;i<int(q.size());++i){
   auto [k,n,parent]=q[i];
   if((k==D1||k==E1)&&n!=m.from&&parent>=0){
     auto p=bare;p.remove_piece(m.to);p.turn=WHITE;
     p.put_piece(m.from,WHITE,PAWN);p.put_piece(m.to,BLACK,KNIGHT);
     p.put_piece(k,WHITE,KING);p.put_piece(n,BLACK,KNIGHT);
     Line route{m};
     for(int j=i;q[j].parent>=0;j=q[j].parent){
       auto u=q[j],v=q[u.parent];
       route.emplace_back(u.n,v.n);route.emplace_back(u.k,v.k);
     }
     if(ok(p,route))return true;
   }
   for(U ks=king_attacks(k)&~(bare.occ_all|bit(n));ks;){
     int a=take(ks);
     if(bare.is_square_attacked(a,BLACK))continue;
     for(U ns=jump[n]&~(bare.occ_all|bit(a)|jump[a]);ns;){
       int b=take(ns);
       if(seen[b]&bit(a))continue;
       seen[b]|=bit(a);q.push_back({a,b,i});
     }
   }
 }
 return false;
}
// Take the wing rook on the other colour, walking the capturing
// knight to its destination while a black piece shuttles.
template<class Accept>
bool rook_route(const Position& x,Move m,Accept ok){
 int wing=m.to%8<4?2:3;
 auto g=WINGS[wing];
 Position bare=x;bare.remove_piece(m.to);
 for(auto w:bare.legal_moves()){
   if(bare.is_capture(w)||bare.piece_type_at(w.from)==PAWN||w.to==m.to)continue;
   auto moved=bare.make_move_unchecked(w);
   // Shortest quiet knight walks, avoiding checks throughout.
   int prev[64];fill_n(prev,64,-1);
   vector<int> q{m.to};prev[m.to]=m.to;
   for(size_t i=0;i<q.size();++i){
     int d=q[i];Line tail;
     for(int j=d;j!=m.to;j=prev[j])tail.emplace_back(j,prev[j]);
     if(tail.size()%2 && (d==g.adj||d==g.corner||d==g.ph)){
       for(U a=jump[d]&~(moved.occ_all|jump[moved.king_square(BLACK)]);a;){
         int src=take(a);Position p=moved;
         p.put_piece(d,BLACK,ROOK);p.put_piece(src,WHITE,KNIGHT);
         Line r{Move(src,d)};
         for(auto t:tail){r.push_back(r.size()%4==1?Move(w.to,w.from):w);r.push_back(t);}
         if(ok(p,r))return true;
       }
     }
     for(U a=jump[d]&~(bare.occ_all|moved.occ_all|jump[moved.king_square(BLACK)]);a;){
       int b=take(a);if(prev[b]<0){prev[b]=d;q.push_back(b);}
     }
   }
 }
 return false;
}
// If the remaining black knight is boxed on b1/g1, delay the
// white edge push that boxed it. When the rook occupies its home
// square, also delay the other wing's seal and the last rook step.
template<class Accept>
bool delay_box(Position h,Move m,Accept ok){
 auto x=h.make_move_unchecked(m);
 for(auto g:{WINGS[0],WINGS[1]}){
   if(!(x.pieces(BLACK,KNIGHT)&bit(g.adj))||!(x.pieces(WHITE,PAWN)&bit(g.pp)))continue;
   auto y=x;Line end;
   if(y.pieces(WHITE,ROOK)&bit(g.ph)){
     if(y.has_piece(g.corner))continue;
     y.remove_piece(g.ph);y.put_piece(g.corner,WHITE,ROOK);
     auto f=WINGS[m.to%8<4?3:2];
     if(!(y.pieces(BLACK,PAWN)&bit(f.psl))||y.has_piece(f.ph))continue;
     y.remove_piece(f.psl);y.put_piece(f.ph,BLACK,PAWN);y.put_piece(f.psl,WHITE,KNIGHT);
     end={{f.ph,f.psl},{g.corner,g.ph}};
   }
   if(y.has_piece(g.ph))continue;
   y.remove_piece(g.pp);y.put_piece(g.ph,WHITE,PAWN);
   y.remove_piece(g.adj);y.put_piece(g.pp,BLACK,KNIGHT);
   auto check=[&](Position p,Line q){
     q.emplace_back(g.pp,g.adj);q.emplace_back(g.ph,g.pp);
     q.insert(q.end(),end.begin(),end.end());return ok(p,q);
   };
   if(rook_route(y,m,check))return true;
   // The h6/a6 pawn may obstruct the only way out of g8/b8.
   auto f=WINGS[m.to%8<4?2:3];
   if((y.pieces(BLACK,PAWN)&bit(f.pp))&&!y.has_piece(f.ph)){
     y.remove_piece(f.pp);y.put_piece(f.ph,BLACK,PAWN);
     for(U a=jump[m.to]&~y.occ_all;a;){
       int src=take(a);auto z=y;z.remove_piece(m.to);z.put_piece(src,WHITE,KNIGHT);
       if(rook_route(z,m,[&](Position p,Line q){
         q.emplace_back(f.ph,f.pp);q.emplace_back(src,m.to);return check(p,q);
       }))return true;
     }
   }
 }
 return false;
}
