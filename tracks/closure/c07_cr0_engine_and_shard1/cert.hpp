#pragma once
using Line=vector<Move>;
string fmt(const Line& a){
 string r;
 for(auto m:a){if(!r.empty())r+=' ';r+=m.to_uci();}
 return r;
}
Line parseLine(string s){
 istringstream in(s);Line q;
 while(in>>s)q.push_back(Move::from_uci(s));
 return q;
}
Position root(int t,bool full=false){
 Position p=Position::startpos();p.turn=Color(t);if(!full)p.castling=0;return p;
}
bool play(Position& p,const Line& line){
 for(auto m:line){
   if(!p.is_legal(m))return false;
   p=p.make_move_unchecked(m);
 }
 return true;
}
unordered_set<StateKey,StateKeyHash> missing;
bool reached(const Position& p,int start){
 C0Info i;
 return in_C0_W1_body(p,&i)&&i.phi==start&&popcount(p.checkers_mask())<2&&!missing.count(p.state_key());
}
unordered_map<StateKey,array<Line,2>,StateKeyHash> archived;
void regress(){
 ifstream in("cases.tsv");int a=0,b=0;string s;
 ofstream o(outputDir/"regression.tsv");
 while(getline(in,s)){
   istringstream row(s);string id,u,m,x,w,g;
   getline(row,id,'\t');getline(row,u,'\t');getline(row,m,'\t');getline(row,x,'\t');getline(row,w,'\t');getline(row,g);
   bool full=id.at(0)=='G';array<Line,2> games{parseLine(w),parseLine(g)};
   Position z=Position::from_fen(x);
   for(int t:{0,1}){
     auto p=root(t,full);assert(play(p,games[t])&&p.state_key()==z.state_key());
   }
   if(!full){
     Position h=Position::from_fen(u);Move e=Move::from_uci(m);
     assert(reached(h,0)&&h.is_legal(e)&&h.push(e).state_key()==z.state_key()&&!in_C0_W1_body(z));
     auto p=root(0);Line q=games[0];assert(q.back()==e);q.pop_back();assert(play(p,q)&&p.state_key()==h.state_key());
     archived[z.state_key()]=games;
     array<Line,2> r;
     for(int t:{0,1})for(auto v:games[t])r[!t].push_back(v.mirror());
     archived[z.mirror().state_key()]=r;++a;
   }else ++b;
   o<<id<<'\t'<<(full?"full":"pure")<<'\t'<<z.fen4()<<'\n';
 }
 o.close();assert(a==84&&b==10&&o);cout<<"regressions pure="<<a<<" standard="<<b<<endl;
}
// Prepay a missing BLACK home pawn. Out-and-back white knight,
// a black pawn move, then reversible waits. If the capture gives
// check the black king steps onto the vacated file and returns.
Line prepay[8][2];
void prefixes(){
 ofstream o(outputDir/"prefixes.tsv");
 for(int f=0;f<8;f++)for(int t:{0,1}){
   auto& path=prepay[f][t];
   Position goal=root(!t);goal.remove_piece(48+f);
   static const vector<int> routes[8]={{1,18,24,34,40},{1,16,26,41},{1,16,26,32,42},
     {1,16,26,43},{6,21,27,44},{6,21,36,30,45},{6,21,31,46},{6,21,27,37,47}};
   auto route=routes[f];
   for(int i=int(route.size())-2;i>=0;i--)route.push_back(route[i]);
   auto cur=root(t);size_t j=1;bool pushed=false;
   while(cur.state_key()!=goal.state_key()){
     Move m;
     if(cur.turn==WHITE){
       assert(j<route.size());m=Move(route[j-1],route[j]);++j;
     }else if(!pushed){m=Move(48+f,40+f);pushed=true;}
     else if(cur.in_check())m=Move(E8,48+f);
     else if(cur.king_square(BLACK)!=E8)m=Move(48+f,E8);
     else{
       int a=f<4?G8:B8,b=f<4?H6:A6;
       m=cur.has_piece(a)?Move(a,b):Move(b,a);
     }
     path.push_back(m);cur=cur.push(m);
   }
   auto p=root(t);assert(play(p,path)&&p.state_key()==goal.state_key());
   o<<f<<'\t'<<t<<'\t'<<fmt(path)<<'\n';
 }
 o.close();assert(o);cout<<"prefixes=16"<<endl;
}
struct Proof{
 Position base;Line path;
 bool test(int start,const Position& z)const{
   auto p=base;
   return reached(p,start)&&play(p,path)&&p.state_key()==z.state_key();
 }
};
// White-normalized. Every proposed witness still has to pass Proof::test.
bool captureRule(const Position& h,Move m,const Position& x,int want,Proof& out){
 if(m.from>=64||m.to>=64)return false;
 if(h.turn==BLACK){
   Proof q;
   if(!captureRule(h.mirror(),m.mirror(),x.mirror(),!want,q))return false;
   q.base=q.base.mirror();
   for(auto& v:q.path)v=v.mirror();
   if(!q.test(want,x))return false;
   out=std::move(q);return true;
 }
 bool pawn=(m==Move(C2,B3)||m==Move(F2,G3))&&h.piece_type_at(m.from)==PAWN&&h.piece_type_at(m.to)==KNIGHT;
 bool rook=(m==Move(C6,B8)||m==Move(F6,G8))&&h.piece_type_at(m.from)==KNIGHT&&h.piece_type_at(m.to)==ROOK;
 if(!(pawn||rook)||!reached(h,!want)||!h.is_legal(m)||!h.is_capture(m)||
    h.make_move_unchecked(m).state_key()!=x.state_key()||in_C0_W1_body(x)||x.in_check())return false;
 auto accept=[&](const Position& base,Line line){
   Proof q{base,std::move(line)};
   if(!q.test(want,x))return false;
   out=std::move(q);return true;
 };
 auto rev=[](Move w){return Move(w.to,w.from);};
 if(pawn){
   // A corner knight can deny the king access to the released square.
   // Temporarily park it beyond that square, with reversible White waits.
   int corner=m.to==B3?A1:H1;
   bool trap=h.pieces(BLACK,KNIGHT)&bit(corner);
   Position u=h;u.turn=BLACK;
   if(u.in_check(WHITE))return false;
   if(trap){
     // On the far king square the first hop would give check. Step
     // across first. A third hop frees the gate from the knight's attack.
     int gate=m.from,near=corner==A1?D1:E1,king=h.king_square(WHITE);
     bool cross=king!=near&&!h.has_piece(near);
     for(auto w:u.legal_moves()){
       if(u.piece_type_at(w.from)!=ROOK||u.is_capture(w))continue;
       auto base=u.make_move_unchecked(w);
       if(!reached(base,want)||!base.is_legal(m))continue;
       auto tmp=base.make_move_unchecked(m);
       Line head{m,rev(w)};
       if(!play(tmp,{rev(w)}))continue;
       for(auto v:tmp.legal_moves()){
         if(tmp.is_capture(v)||tmp.piece_type_at(v.from)!=KNIGHT)continue;
         Line begin=head;
         if(cross)begin.push_back({king,near});
         else begin.push_back(v);
         // In the non-crossing case undo the outstanding wait on
         // the first hop, and repeat the wait before the third hop.
         for(U q=jump[gate]&~x.occ_all;q;){
           int j=take(q);
           for(U r=jump[j]&~(x.occ_all|jump[gate]|bit(gate)|bit(w.to));r;){
             int k=take(r);
             Position p=x;p.remove_piece(corner);p.put_piece(k,BLACK,KNIGHT);
             if(cross){p.remove_piece(king);p.put_piece(near,WHITE,KING);}
             auto cycle=build_explicit_odd_cycle(p,WHITE,classify_C0_exit(h,m,x),m);
             if(cycle.empty())continue;
             Line line=begin;
             line.insert(line.end(),{{corner,gate},cross?v:rev(v),{gate,j},cross?rev(v):v,{j,k}});
             for(size_t i=0;i<cycle.size();++i){
               if(i)line.push_back(i%2?w:rev(w));
               line.push_back(cycle[i]);
             }
             line.insert(line.end(),{{k,j},cross?v:rev(v),{j,gate},cross?rev(v):v,{gate,corner},cross?Move(near,king):rev(v)});
             if(accept(base,std::move(line)))return true;
           }
         }
       }
     }
   }

   for(auto w:u.legal_moves()){
     if(u.is_capture(w)||u.piece_type_at(w.from)==PAWN||w.from==m.to||w.from==corner)continue;
     auto base=u.make_move_unchecked(w);
     if(!reached(base,want)||!base.is_legal(m))continue;
     auto cycle=build_explicit_odd_cycle(x,WHITE,classify_C0_exit(h,m,x),m);
     if(cycle.empty())break;
     Line line{m};
     for(size_t i=0;i<cycle.size();++i){
       line.push_back(i%2?w:rev(w));
       line.push_back(cycle[i]);
     }
     if(accept(base,std::move(line)))return true;
   }
   return false;
 }
 // Capture the rook on the opposite-colour corner, then route the
 // knight to the landing through unoccupied, nonchecking squares.
 int a=m.to==B8?A8:H8,b=m.to==B8?B6:G6;
 if(x.has_piece(b))return false;
 Position u=x;u.remove_piece(m.to);
 bool own=x.pieces(WHITE,KNIGHT)&bit(a),enemy=x.pieces(BLACK,KNIGHT)&bit(a);
 if(own){
   Position p=x;p.remove_piece(a);p.put_piece(a,BLACK,ROOK);p.put_piece(b,WHITE,KNIGHT);p.turn=WHITE;
   return accept(p,{{b,a}});
 }
 if(enemy)u.remove_piece(a);
 for(auto w:u.legal_moves()){
   if(u.is_capture(w)||u.piece_type_at(w.from)==PAWN||w.to==a||w.to==b||w.to==m.to)continue;
   auto p=u.make_move_unchecked(w);
   U free=~(u.occ_all|p.occ_all|jump[u.king_square(BLACK)]|bit(a));
   if(!(free&bit(m.to)))continue;
   int parent[64]={},fifo[64]={a},end=1;
   for(int k=0;k<end&&(free&bit(m.to));++k)for(U q=jump[fifo[k]]&free;q;){
     int j=take(q);free^=bit(j);parent[j]=fifo[k];fifo[end++]=j;
   }
   if(free&bit(m.to))continue;
   Line path;
   for(int j=m.to;j!=a;j=parent[j])path.push_back({parent[j],j});
   reverse(path.begin(),path.end());
   p.put_piece(a,BLACK,ROOK);p.put_piece(b,WHITE,KNIGHT);
   Line line{{b,a}};
   for(size_t i=0;i<path.size();++i){
     line.push_back(i%2?w:rev(w));line.push_back(path[i]);
   }
   if(!enemy){if(accept(p,line))return true;}
   else if(path.size()>=5){
     // Restore the displaced corner occupant during the last two waits.
     for(U q=jump[b]&~(p.occ_all|u.occ_all|bit(m.to));q;){
       int i=take(q);auto t=p;t.put_piece(i,BLACK,KNIGHT);
       line[line.size()-4]={i,b};line[line.size()-2]={b,a};
       if(accept(t,line))return true;
     }
   }
 }
 return false;
}
atomic<U> pawnRules{0},rookRules{0};
bool direct(Position h,Move m,const Position& x,int want,Proof& out){
 if(captureRule(h,m,x,want,out)){
   if(h.piece_type_at(m.from)==PAWN)++pawnRules;else ++rookRules;
   return true;
 }
 auto ok=[&](Position p,Line q){
   Proof a{p,std::move(q)};
   if(!a.test(want,x))return false;
   out=std::move(a);return true;
 };
 if(auto it=archived.find(x.state_key());it!=archived.end())return ok(root(want),it->second[want]);
 auto piece=h.piece_type_at(m.from);
 if(piece==KNIGHT&&h.piece_type_at(m.to)==PAWN&&m.to/8==6){
   Line r=prepay[m.to%8][want],q;
   if(assemble_C0_state(!want,h,q)){
     r.insert(r.end(),q.begin(),q.end());r.push_back(m);
     if(ok(root(want),r))return true;
   }
 }
 if(piece==PAWN&&m.to/8==3&&m.to%8==m.from%8){
   int a=m.to-16,b=m.to-8;
   if(!x.has_piece(a)&&!x.has_piece(b)){
     Position u=x;u.remove_piece(m.to);u.put_piece(a,WHITE,PAWN);u.turn=WHITE;u.ep_square=NO_SQ;
     if(ok(u,{{a,m.to}}))return true;
     u.turn=BLACK;
     for(auto w:u.legal_moves()){
       if(u.is_capture(w)||u.piece_type_at(w.from)==PAWN)continue;
       if(ok(u.push(w),{{a,b},{w.to,w.from},{b,m.to}}))return true;
     }
   }
 }
 // Change the victim's square colour. The intervening black move
 // and both white moves are replayed on the actual board.
 if(piece==KNIGHT&&h.piece_type_at(m.to)==KNIGHT){
   Position u=x;u.remove_piece(m.to);
   for(auto w:u.legal_moves()){
     if(u.is_capture(w)||u.piece_type_at(w.from)==PAWN||w.to==m.to)continue;
     auto v=u.push(w);
     for(U q=jump[m.to]&~(u.occ_all|v.occ_all|jump[v.king_square(BLACK)]);q;){
       int j=take(q);
       for(U a=jump[j]&~(v.occ_all|jump[v.king_square(BLACK)]);a;){
         int i=take(a);auto p=v;p.put_piece(i,WHITE,KNIGHT);p.put_piece(j,BLACK,KNIGHT);
         if(ok(p,{{i,j},{w.to,w.from},{j,m.to}}))return true;
       }
     }
   }
 }
 // Slider/king triangle or longer odd walk after release.
 if(!x.in_check()){
   Position u=h;u.turn=BLACK;
   if(!u.in_check(WHITE)){
     for(auto w:u.legal_moves()){
       if(u.is_capture(w)||u.piece_type_at(w.from)==PAWN||w.to==m.to)continue;
       Position a=u.push(w);if(!reached(a,want))continue;
       if(!a.is_legal(m))continue;
       Position b=a.push(m);
       Move back(w.to,w.from);
       if(!b.is_legal(back))continue;
       auto y=b.push(back);if(y.bb!=x.bb)continue;
       auto cycle=build_explicit_odd_cycle(y,WHITE,classify_C0_exit(h,m,x),m);
       if(!cycle.empty()){
         Line line{m};
         for(size_t i=0;i<cycle.size();i++){line.push_back(i%2?w:back);line.push_back(cycle[i]);}
         if(ok(a,line))return true;
       }
       break;
     }
   }
 }
 Line l;
 if(pair_C0_exit_opposite_starter(h,m,x,want,l)&&ok(root(want),l))return true;
 return false;
}
// Commute the release earlier across actual internal predecessor moves.
// Search cutoffs have no negative force.
CommuteCache<Proof> memo;
bool commute(const Position& h,Move m,const Position& x,int want,Proof& out,int depth,int& fuel){
 if(!depth||fuel<=0)return false;
 return memo.lookup({h.state_key(),x.state_key(),m,want,depth,fuel},out,fuel,[&](){
 for(auto& a:gen_C0_predecessors(h))for(auto& b:gen_C0_predecessors(a.prev)){
   if(fuel<=0)return false;
   if(!b.prev.is_legal(m)||!reached(b.prev,!want))continue;
   auto z=b.prev.push(m);
   if(in_C0_W1_body(z))continue;
   // The exit has already consumed the mover's turn. The opponent
   // goes first, then the mover restores its displaced piece.
   Line tail{a.move,b.move};auto k=z;
   if(!play(k,tail)||k.state_key()!=x.state_key())continue;
   --fuel;
   Proof q;
   if(direct(b.prev,m,z,want,q)||commute(b.prev,m,z,want,q,depth-1,fuel)){
     q.path.insert(q.path.end(),tail.begin(),tail.end());
     assert(q.test(want,x));out=std::move(q);return true;
   }
 }
 return false;
 });
}
