#pragma once
// Generate candidates by unplaying only quiet, reversible non-pawn moves.
// A proposal (including a reused template) is NEVER evidence until Proof::test.
U motion(int pt,int sq,U occ){
 switch(pt){
 case KNIGHT:return jump[sq];
 case ROOK:return rook_attacks(sq,occ);
 case BISHOP:return bishop_attacks(sq,occ);
 case QUEEN:return queen_attacks(sq,occ);
 case KING:return king_attacks(sq);
 default:return 0;
 }
}
Position backstep(Position p,int dst,int src){
 auto pt=p.piece_type_at(dst);
 p.turn=!p.turn;p.ep_square=NO_SQ;
 p.remove_piece(dst);p.put_piece(src,p.turn,pt);
 return p;
}
struct Repairs {
 map<pair<int,int>,vector<Line>> patterns;
 bool repair(const Position& h,Move m,const Position& x,int want,Proof& out,string& rule){
   auto pt=h.piece_type_at(m.from),lost=h.piece_type_at(m.to);
   bool pawn=pt==PAWN&&lost==KNIGHT;
   if(!pawn && !(pt==KNIGHT&&lost==ROOK))return false;
   auto& templates=patterns[{m.to,x.king_square(WHITE)}];
   auto accept=[&](Position p,Line q){
     Proof a{p,move(q)};
     if(!a.test(want,x))return false;
     out=move(a);return true;
   };
   auto reuse=[&](const Line& q){
     auto p=x;
     for(int i=int(q.size())-1;i>=0;--i){
       auto v=q[i];
       if(!p.has_piece(v.to)||p.color_at(v.to)==p.turn||p.has_piece(v.from))return false;
       p=backstep(p,v.to,v.from);
     }
     p.put_piece(q.front().to,BLACK,lost);
     return accept(p,q);
   };
   for(auto& q:templates)if(reuse(q)){rule=pawn?"pawn-template":"rook-template";return true;}
   // Reverse BFS on one white and one black mobile piece. Each node
   // is just after a white move. An edge retracts White then Black.
   // Within a search the ordered square pair uniquely determines the board.
   struct Node{Position p;int a,b,parent;Move white,black;};
   auto walk=[&](Position end,int w,int b,Line tail){
     vector<Node> q{{end,w,b,-1,{},{}}};
     bool seen[64][64]{};seen[w][b]=true;
     for(size_t i=0;i<q.size();++i){
       auto [p,a,d,parent,mw,mb]=q[i];
       // Try reattaching the pawn release, or capturing the same
       // wing's rook on another square, before this quiet suffix.
       if(pawn ? ((a==D1||a==E1)&&!p.has_piece(m.from)) :
                 !!(bit(a)&wings[2+(m.to%8>3)])){
         U src=pawn?bit(m.from):jump[a]&~p.occ_all;
         while(src){
           Move release(take(src),pawn?m.to:a);
           auto u=backstep(p,release.to,release.from);u.put_piece(release.to,BLACK,lost);
           if(!reached(u,want))continue;
           Line l{release};
           for(int j=int(i);j>0;j=q[j].parent){
             l.push_back(q[j].black);l.push_back(q[j].white);
           }
           l.insert(l.end(),tail.begin(),tail.end());
           if(accept(u,l))return true;
         }
       }
       for(U f=motion(p.piece_type_at(a),a,p.occ_all)&~p.occ_all;f;){
         int s=take(f);auto y=backstep(p,a,s);
         if(y.in_check(BLACK))continue;
         for(U g=motion(y.piece_type_at(d),d,y.occ_all)&~y.occ_all;g;){
           int t=take(g);if(seen[s][t])continue;
           auto z=backstep(y,d,t);if(z.in_check(WHITE))continue;
           seen[s][t]=true;
           q.push_back({z,s,t,int(i),Move(s,a),Move(t,d)});
         }
       }
     }
     return false;
   };
   auto attempt=[&](){
     int w=pawn?x.king_square(WHITE):m.to;
     for(U men=x.occ[BLACK]&~x.pieces(BLACK,PAWN);men;){
       int b=take(men);
       if(walk(x,w,b,{}))return true;
     }
     if(!pawn)return false;
     // Retract a spectator blocking the king's route, with a
     // different black unit supplying the intervening tempo.
     for(U wm=x.pieces(WHITE,KNIGHT);wm;){
       int d=take(wm);
       for(U f=jump[d]&~x.occ_all;f;){
         int s=take(f);auto y=backstep(x,d,s);if(y.in_check(BLACK))continue;
         for(U bm=x.pieces(BLACK,ROOK)|x.pieces(BLACK,KING);bm;){
           int e=take(bm);
           for(U g=motion(y.piece_type_at(e),e,y.occ_all)&~y.occ_all;g;){
             int t=take(g);auto z=backstep(y,e,t);if(z.in_check(WHITE))continue;
             for(U kn=z.pieces(BLACK,KNIGHT);kn;)
               if(walk(z,w,take(kn),{{t,e},{s,d}}))return true;
           }
         }
       }
     }
     // A corner knight may only enter across the vacated pawn square.
     // Let another white unit make the final wait, possibly out and back.
     for(U men=x.pieces(BLACK,KNIGHT);men;){
       int b=take(men);
       for(U wm=x.occ[WHITE]&~x.pieces(WHITE,PAWN);wm;){
         int d=take(wm);
         for(U f=motion(x.piece_type_at(d),d,x.occ_all)&~x.occ_all;f;){
           int s=take(f);auto y=backstep(x,d,s);if(y.in_check(BLACK))continue;
           for(U g=jump[b]&~y.occ_all;g;){
             int t=take(g);auto z=backstep(y,b,t);if(z.in_check(WHITE))continue;
             if(walk(z,z.king_square(WHITE),t,{{t,b},{s,d}}))return true;
             if(z.has_piece(d))continue;
             auto v=backstep(z,s,d);if(v.in_check(BLACK))continue;
             for(U e=jump[t]&~v.occ_all;e;){
               int r=take(e);auto u=backstep(v,t,r);if(u.in_check(WHITE))continue;
               if(walk(u,w,r,{{r,t},{d,s},{t,b},{s,d}}))return true;
             }
           }
         }
       }
     }
     return false;
   };
   if(!attempt())return false;
   if(templates.size()<128)templates.push_back(out.path);
   rule=pawn?"pawn-walk":"rook-walk";return true;
 }
};
