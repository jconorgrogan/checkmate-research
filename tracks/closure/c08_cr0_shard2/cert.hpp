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
 ofstream o("out/regression.tsv");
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
 assert(a==84&&b==10&&o);cout<<"regressions pure="<<a<<" standard="<<b<<endl;
}
// Prepay a missing BLACK home pawn. Out-and-back white knight,
// a black pawn move, then reversible waits. If the capture gives
// check the black king steps onto the vacated file and returns.
Line prepay[8][2];
void prefixes(){
 ofstream o("out/prefixes.tsv");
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
}
enum class Rule { Other, PawnKnight, KnightRook };
struct Proof{
 Position base;Line path;
 Rule rule=Rule::Other;
 bool test(int start,const Position& z)const{
   auto p=base;
   return reached(p,start)&&play(p,path)&&p.state_key()==z.state_key();
 }
};

// White's plan has an even number of moves. Start one black
// displacement away and undo it on every odd reply. A proposed
// plan (including any restoration tail) has no force until replay.
template<class Accept>
bool interleave(Position h,const Line& plan,const Line& tail,Accept& accept){
 assert(!plan.empty()&&plan.size()%2==0);
 h.turn=BLACK;
 for(auto w:h.legal_moves()){
   if(h.is_capture(w)||h.piece_type_at(w.from)==PAWN||w.to==plan[0].to)continue;
   Line q{plan[0]};
   for(size_t i=1;i<plan.size();++i){
     q.push_back(i%2?Move(w.to,w.from):w);
     q.push_back(plan[i]);
   }
   q.insert(q.end(),tail.begin(),tail.end());
   if(accept(h.make_move_unchecked(w),std::move(q)))return true;
 }
 return false;
}

// The capture opens c2/f2. Take the king (or queen) through that
// square to a triangle, then retrace the approach. A corner knight
// may attack the entry square forever under Cover's restricted moves.
// Start it outside, then let it return THROUGH the newly empty square
// after the walk, interleaving a reversible white wait.
template<class Accept>
bool pawnKnight(const Position& h,Move m,Accept& accept){
 bool left=m.from==C2;
 int gate=m.from,corner=left?A1:H1,door=left?D1:E1;
 int start=left&&h.piece_type_at(D1)==QUEEN?D1:h.king_square(WHITE);
 bool queen=h.piece_type_at(start)==QUEEN;
 auto attempt=[&](const Position& base,const Line& tail){
   Line plan{m};
   if(start!=door)plan.emplace_back(start,door);
   plan.emplace_back(door,gate);
   int a=left?C3:F3,b=left?D3:E3;
   for(auto triangle:{array<int,3>{gate,a,queen?C4:b},
                      array<int,3>{b,left?E3:D3,left?E4:D4},
                      array<int,3>{a,left?B4:G4,left?C4:F4}}){
     auto [via,i,j]=triangle;
     if((base.occ_all&~bit(gate))&(bit(via)|bit(i)|bit(j)))continue;
     Line walk=plan;
     if(gate!=via)walk.emplace_back(gate,via);
     walk.insert(walk.end(),{{via,i},{i,j},{j,via}});
     for(int k=int(walk.size())-4;k>=1;--k)walk.emplace_back(walk[k].to,walk[k].from);
     if(interleave(base,walk,tail,accept))return true;
   }
   return false;
 };
 if(queen||!(h.pieces(BLACK,KNIGHT)&bit(corner)))return attempt(h,{});
 // Four hops keep the knight away from the walk (a knight one
 // jump from the gate would itself guard the gate). The third hop
 // can give check, so allow the king to shuttle on d1/e1.
 if(!h.is_legal(m)||(h.has_piece(door)&&start!=door))return false;
 auto y=h.make_move_unchecked(m);y.turn=WHITE;
 auto waits=y.legal_moves();
 for(U src=jump[gate]&~h.occ_all;src;){
   int from=take(src);
   for(U q=jump[from]&~(h.occ_all|jump[start]);q;){
     int park=take(q);
     for(U r=jump[park]&~(h.occ_all|jump[gate]|jump[start]);r;){
       int home=take(r);
       auto p=h;p.remove_piece(corner);p.put_piece(home,BLACK,KNIGHT);
       for(auto w:waits){
         if(y.is_capture(w)||y.piece_type_at(w.from)==PAWN||w.to==from||w.to==park)continue;
         Move v=(jump[gate]&bit(start))?Move(start,door):w;
         Line tail{{home,park},w,{park,from},{w.to,w.from},
                   {from,gate},v,{gate,corner},{v.to,v.from}};
         auto z=p.make_move_unchecked(m);
         if(!play(z,tail))continue;
         if(attempt(p,tail))return true;
         break;
       }
     }
   }
 }
 return false;
}

// Capture the rook on the other colour of its wing. Route the knight
// back to the original landing by shortest path on empty safe squares.
// Black's intervening moves, checks and the C0 base are checked by replay.
template<class Accept>
bool knightRook(const Position& h,Move m,Accept& accept){
 const auto& wing=WINGS[m.to%8<4?2:3];
 int kill=m.to==wing.corner?wing.adj:wing.corner;
 if(h.has_piece(kill))return false;
 Position p=h;p.remove_piece(m.from);p.remove_piece(m.to);
 U free=~(p.occ_all|jump[p.king_square(BLACK)]);
 int next[64]{};
 U frontier=bit(m.to),seen=frontier;
 while(frontier&&!(seen&bit(kill))){
   U more=0;
   while(frontier){
     int to=take(frontier);
     for(U q=jump[to]&free&~seen;q;){
       int i=take(q);next[i]=to;seen|=bit(i);more|=bit(i);
     }
   }
   frontier=more;
 }
 if(!(seen&bit(kill)))return false;
 // The first step back from the capture is also a legal approach.
 p.put_piece(next[kill],WHITE,KNIGHT);p.put_piece(kill,BLACK,ROOK);
 Line plan{{next[kill],kill}};
 for(int i=kill;i!=m.to;i=next[i])plan.emplace_back(i,next[i]);
 if(interleave(p,plan,{},accept))return true;
 // If Black has no usable shuttle after the capture, delay the other
 // wing's seal. The black knight shuttles from the seal square, then
 // enters the corner. A second white knight feeds the sealing capture
 // immediately before the last step of the route.
 const auto& g=WINGS[m.to%8<4?3:2];
 if(!(p.pieces(BLACK,KNIGHT)&bit(g.corner))||
    !(p.pieces(BLACK,PAWN)&bit(g.psl))||p.has_piece(g.ph))return false;
 p.remove_piece(g.corner);p.remove_piece(g.psl);
 p.put_piece(g.ph,BLACK,PAWN);p.put_piece(g.psl,BLACK,KNIGHT);
 Move last=plan.back();plan.pop_back();
 for(U q=jump[g.psl]&~(p.occ_all|jump[p.king_square(BLACK)]);q;){
   int feed=take(q);
   auto base=p;base.put_piece(feed,WHITE,KNIGHT);
   for(U r=jump[g.psl]&~(base.occ_all|jump[base.king_square(WHITE)]);r;){
     int park=take(r);
     Line path{plan.front()};
     for(size_t i=1;i<plan.size();++i){
       path.push_back(i%2?Move(g.psl,park):Move(park,g.psl));
       path.push_back(plan[i]);
     }
     path.insert(path.end(),{{g.psl,g.corner},{feed,g.psl},{g.ph,g.psl},last});
     if(accept(base,std::move(path)))return true;
   }
 }
 return false;
}
bool direct(Position h,Move m,const Position& x,int want,Proof& out){
 if(h.turn==BLACK){
   Proof a;
   if(!direct(h.mirror(),m.mirror(),x.mirror(),!want,a))return false;
   a.base=a.base.mirror();
   for(auto& v:a.path)v=v.mirror();
   if(!a.test(want,x))return false;
   out=std::move(a);return true;
 }
 auto ok=[&](Position p,Line q){
   Proof a{p,std::move(q)};
   if(!a.test(want,x))return false;
   out=std::move(a);return true;
 };
 if(auto it=archived.find(x.state_key());it!=archived.end())return ok(root(want),it->second[want]);
 auto piece=h.piece_type_at(m.from);
 if(piece==PAWN&&h.piece_type_at(m.to)==KNIGHT&&(m==Move(C2,B3)||m==Move(F2,G3))
    &&pawnKnight(h,m,ok)){out.rule=Rule::PawnKnight;return true;}
 if(piece==KNIGHT&&h.piece_type_at(m.to)==ROOK&&(m.to==B8||m.to==G8||m.to==A8||m.to==H8)
    &&knightRook(h,m,ok)){out.rule=Rule::KnightRook;return true;}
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
// One memo per Cover instance. A fill changes its generation, so older
// entries can be discarded. Cache the fuel debit as well as the answer:
// a recursive hit must leave exactly the same budget for sibling paths.
struct CommuteKey{
 StateKey src,dst;
 Move m;
 int want,depth,fuel;
 bool operator==(const CommuteKey&)const=default;
};
struct CommuteHash{
 size_t operator()(const CommuteKey& k)const{
   return StateKeyHash{}(k.src)^(StateKeyHash{}(k.dst)<<1)
     ^(k.m.from*64+k.m.to)^(k.m.promo<<12)^(k.want<<16)^(k.depth<<17)^(size_t(k.fuel)<<24);
 }
};
struct CommuteEntry{int remaining;unique_ptr<Proof> proof;};
struct CommuteMemo{
 U version=0,hits=0,missHits=0;
 unordered_map<CommuteKey,CommuteEntry,CommuteHash> entries;
 void sync(U v){
   if(version!=v){entries.clear();version=v;}
 }
};
bool commute(CommuteMemo&,const Position&,Move,const Position&,int,Proof&,int,int&);
// Commute the release earlier across actual internal predecessor moves.
// Search cutoffs have no negative force.
bool searchCommute(CommuteMemo& memo,const Position& h,Move m,const Position& x,int want,Proof& out,int depth,int& fuel){
 if(!depth||fuel<=0)return false;
 for(auto& a:gen_C0_predecessors(h))for(auto& b:gen_C0_predecessors(a.prev)){
   if(fuel<=0)return false;
   if(!b.prev.is_legal(m)||!reached(b.prev,!want))continue;
   auto z=b.prev.push(m);
   if(in_C0_W1_body(z))continue;
   // b and m have the same mover. After moving m first, the
   // opponent's a must precede b. Replay rejects any dependency.
   Line tail{a.move,b.move};auto k=z;
   if(!play(k,tail)||k.state_key()!=x.state_key())continue;
   --fuel;
   Proof q;
   if(direct(b.prev,m,z,want,q)||commute(memo,b.prev,m,z,want,q,depth-1,fuel)){
     q.path.insert(q.path.end(),tail.begin(),tail.end());
     assert(q.test(want,x));out=std::move(q);return true;
   }
 }
 return false;
}
bool commute(CommuteMemo& memo,const Position& h,Move m,const Position& x,int want,Proof& out,int depth,int& fuel){
 if(!depth||fuel<=0)return false;
 CommuteKey key{h.state_key(),x.state_key(),m,want,depth,fuel};
 if(auto it=memo.entries.find(key);it!=memo.entries.end()){
   auto& e=it->second;
   fuel=e.remaining;
   if(!e.proof){++memo.missHits;return false;}
   ++memo.hits;
   assert(e.proof->test(want,x));
   out=*e.proof;return true;
 }
 bool success=searchCommute(memo,h,m,x,want,out,depth,fuel);
 memo.entries.emplace(key,CommuteEntry{fuel,success?make_unique<Proof>(out):nullptr});
 return success;
}
