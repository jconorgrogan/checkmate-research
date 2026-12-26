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
#include "routes.hpp"
bool construct(Position h,Move m,const Position& x,int want,Proof& out){
 auto ok=[&](Position p,Line q){
   Proof a{p,std::move(q)};
   if(!a.test(want,x))return false;
   out=std::move(a);return true;
 };
 if(auto it=archived.find(x.state_key());it!=archived.end())return ok(root(want),it->second[want]);
 auto piece=h.piece_type_at(m.from);
 if(piece==PAWN&&(m.from==C2||m.from==F2)&&(m.to==B3||m.to==G3)
    &&h.piece_type_at(m.to)==KNIGHT&&pawn_route(x,m,ok))return true;
 if(piece==KNIGHT&&h.piece_type_at(m.to)==ROOK&&rook_route(x,m,ok))return true;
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
 if(piece==KNIGHT&&h.piece_type_at(m.to)==ROOK&&delay_box(h,m,ok))return true;
 Line l;
 if(pair_C0_exit_opposite_starter(h,m,x,want,l)&&ok(root(want),l))return true;
 return false;
}
thread_local Cover::Memo<Proof> memo;
bool direct(const Position& h,Move m,const Position& x,int want,Proof& out){
 Cover::Attempt key{h.state_key(),m.from,m.to,want,0,0};
 auto [it,fresh]=memo.try_emplace(key);
 auto& r=it->second;
 if(fresh)r.success=construct(h,m,x,want,r.proof);
 if(r.success)out=r.proof;
 return r.success;
}
bool commute(const Position&,Move,const Position&,int,Proof&,int,int&);
// Commute the release earlier across actual internal predecessor moves.
// Search cutoffs have no negative force.
bool searchCommute(const Position& h,Move m,const Position& x,int want,Proof& out,int depth,int& fuel){
 if(!depth||fuel<=0)return false;
 for(auto& a:gen_C0_predecessors(h))for(auto& b:gen_C0_predecessors(a.prev)){
   if(fuel<=0)return false;
   if(!b.prev.is_legal(m)||!reached(b.prev,!want))continue;
   auto z=b.prev.push(m);
   if(in_C0_W1_body(z))continue;
   Line tail{b.move,a.move};auto k=z;
   if(!play(k,tail)||k.state_key()!=x.state_key())continue;
   --fuel;
   Proof q;
   if(direct(b.prev,m,z,want,q)||commute(b.prev,m,z,want,q,depth-1,fuel)){
     q.path.insert(q.path.end(),tail.begin(),tail.end());
     assert(q.test(want,x));out=std::move(q);return true;
   }
 }
 return false;
}

bool commute(const Position& h,Move m,const Position& x,int want,Proof& out,int depth,int& fuel){
 if(!depth||fuel<=0)return false;
 Cover::Attempt key{h.state_key(),m.from,m.to,want,depth,fuel};
 auto [it,fresh]=memo.try_emplace(key);
 auto& r=it->second;
 if(fresh){
   r.success=searchCommute(h,m,x,want,r.proof,depth,fuel);
   r.cost=key.budget-fuel;
 }else fuel-=r.cost;
 if(r.success)out=r.proof;
 return r.success;
}
