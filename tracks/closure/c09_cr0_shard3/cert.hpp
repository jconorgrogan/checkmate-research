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
struct Proof{
 Position base;Line path;
 bool test(int start,const Position& z)const{
   auto p=base;
   return reached(p,start)&&play(p,path)&&p.state_key()==z.state_key();
 }
};
// All scans are normalized to White. File reflection supplies the
// other wing. Color/rank reflection also swaps the starter (see scan).
bool wing_pair(const Position& h,Move m,const Position& x,int want,Proof& out){
 auto accept=[&](const Position& p,Line path){
   Proof q{p,std::move(path)};
   if(!q.test(want,x))return false;
   out=std::move(q);return true;
 };
 const int flip=(m.to%8==6)?7:0;
 auto s=[flip](int i){return i^flip;};
 if(m==Move(s(C2),s(B3))&&h.piece_type_at(m.from)==PAWN&&h.piece_type_at(m.to)==KNIGHT){
   // A knight on a1 guards c2, blocking Kd1-c2. Defer its arrival
   // until after the king's odd walk. ...Nc2+ Kd1 Na1 Ke1 restores
   // everything. No assumption about empty squares or check escapes.
   if(!(h.pieces(BLACK,KNIGHT)&bit(s(A1)))||h.king_square(WHITE)!=s(E1)
         ||h.has_piece(s(D1)))return false;
   if(h.has_piece(s(C3))||h.has_piece(s(D3)))return false;
   for(int pivot:{D4,B4})for(U u=jump[s(pivot)]&~h.occ_all;u;){
     int a=take(u);
     if(jump[a]&(bit(s(E1))|bit(s(D1))|bit(s(C2))|bit(s(C3))|bit(s(D3))))continue;
     auto p=h;p.remove_piece(s(A1));p.put_piece(a,BLACK,KNIGHT);
     if(!reached(p,want))continue;
     for(U v=jump[a]&~h.occ_all;v;){
       int b=take(v);
       if(jump[b]&(bit(s(E1))|bit(s(D1))|bit(s(C2))|bit(s(C3))|bit(s(D3))))continue;
       int k[]={E1,D1,C2,D3,C3,C2,D1,E1,D1,E1};
       int n[]={a,b,a,b,a,b,a,s(pivot),s(C2),s(A1)};
       Line path{m};
       for(int i=1;i<=9;i++){
         path.emplace_back(n[i-1],n[i]);
         path.emplace_back(s(k[i-1]),s(k[i]));
       }
       if(accept(p,std::move(path)))return true;
     }
   }
 }
 if(m==Move(s(C6),s(B8))&&h.piece_type_at(m.from)==KNIGHT&&h.piece_type_at(m.to)==ROOK){
   // Take the rook on the other square color. The capturing knight
   // retraces to b6 and walks to b8. Black shuttles five plies.
   if(h.has_piece(s(A8))||h.has_piece(s(B6)))return false;
   auto u=h;u.remove_piece(m.to);u.remove_piece(m.from);
   u.put_piece(s(A8),BLACK,ROOK);u.put_piece(s(B6),WHITE,KNIGHT);u.turn=BLACK;
   for(int mid:{D5,A4,C4})for(U v=jump[s(mid)]&jump[m.from]&~u.occ_all;v;){
     int via=take(v);
     if(!(jump[s(B6)]&bit(s(mid)))||u.has_piece(s(mid)))continue;
     int knight[]={s(B6),s(A8),s(B6),s(mid),via,m.from,m.to};
     for(auto w:u.legal_moves()){
       if(u.is_capture(w)||u.piece_type_at(w.from)==PAWN||w.from==s(A8))continue;
       auto p=u.make_move_unchecked(w);
       Line path;
       for(int i=1;i<=6;i++){
         path.emplace_back(knight[i-1],knight[i]);
         if(i<6)path.push_back(i%2?Move(w.to,w.from):w);
       }
       if(accept(p,std::move(path)))return true;
     }
   }
 }
 return false;
}
bool direct(Position h,Move m,const Position& x,int want,Proof& out){
 auto ok=[&](Position p,Line q){
   Proof a{p,std::move(q)};
   if(!a.test(want,x))return false;
   out=std::move(a);return true;
 };
 if(auto it=archived.find(x.state_key());it!=archived.end())return ok(root(want),it->second[want]);
 if(wing_pair(h,m,x,want,out))return true;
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
// One bounded memo per OpenMP job. h and m determine x. C0 callers
// have no raw ep or rights. Exact key equality, not a hash, decides hits.
// A failed search is only a failure at this depth and entry fuel.
struct SearchKey{
 StateKey h;
 Move m;
 int want,depth,fuel;
 bool operator==(const SearchKey&)const=default;
};
struct SearchHash{
 size_t operator()(const SearchKey& k)const{
   return StateKeyHash{}(k.h)^(k.m.from+64*k.m.to+4096*k.want+8192*k.depth+65536*k.fuel);
 }
};
struct Result{
 int remaining;
 unique_ptr<Proof> proof;
};
struct Memo{
 unordered_map<SearchKey,Result,SearchHash> table;
 U hits=0,negative=0,calls=0;
};
bool commute(Memo&,const Position&,Move,const Position&,int,Proof&,int,int&);
bool search(Memo& memo,const Position& h,Move m,const Position& x,int want,Proof& out,int depth,int& fuel){
 if(!depth||fuel<=0)return false;
 for(auto& a:gen_C0_predecessors(h))for(auto& b:gen_C0_predecessors(a.prev)){
   if(fuel<=0)return false;
   if(!b.prev.is_legal(m)||!reached(b.prev,!want))continue;
   auto z=b.prev.push(m);
   if(in_C0_W1_body(z))continue;
   // Original order W(b), B(a), W(release). After W(release)
   // it must be B(a), W(b). Only accept if they actually commute.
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
bool commute(Memo& memo,const Position& h,Move m,const Position& x,int want,Proof& out,int depth,int& fuel){
 if(!depth||fuel<=0)return false;
 assert(h.ep_square==NO_SQ&&!h.castling);
 ++memo.calls;
 SearchKey key{h.state_key(),m,want,depth,fuel};
 if(auto it=memo.table.find(key);it!=memo.table.end()){
   ++memo.hits;
   fuel=it->second.remaining;
   if(!it->second.proof){++memo.negative;return false;}
   out=*it->second.proof;
   assert(out.test(want,x));
   return true;
 }
 bool found=search(memo,h,m,x,want,out,depth,fuel);
 if(memo.table.size()>=16384)memo.table.clear();
 memo.table.emplace(key,Result{fuel,found?make_unique<Proof>(out):nullptr});
 return found;
}
