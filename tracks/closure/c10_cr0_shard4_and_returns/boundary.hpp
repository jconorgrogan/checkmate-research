#pragma once
// Each scan is normalized to White moving. st=1 records represent
// the colour/rank mirror of Black moves in the White-start census.
struct Audit {
 U dp=0,merge=0,ret=0,fast=0,cycles=0,delay=0,listed=0,leaks=0;
 void add(const Audit& a){
   dp+=a.dp;merge+=a.merge;ret+=a.ret;fast+=a.fast;cycles+=a.cycles;
   delay+=a.delay;listed+=a.listed;leaks+=a.leaks;
 }
};
vector<array<Audit,2>> audit;
unordered_set<string> plusSet;
set<string> foundPlus;
ofstream returnFile,rawFile,dpFile;
bool returnOnly=false;
void recordReturn(int id,int st,const Position& h,Move m,const Position& y,const Line& clear){
 assert(reached(h,st)&&classify_C0_exit(h,m,y)==EX_IV_SEAL_BREAKER&&!in_C0_W1_body(y));
 auto g=WINGS[m.to==A4?0:1];
 // Both paths begin before the first capture. On the opposite
 // path move the corner knight out and run the rook triangle.
 Line walk={{g.corner,g.psl},{g.adj,g.corner},{g.corner,g.ph},
            {g.ph,g.pp},{g.pp,g.corner},{g.corner,g.adj},{g.psl,g.corner}};
 Position p=h;p.remove_piece(g.psl);p.put_piece(g.ph,WHITE,PAWN);
 p.put_piece(g.psl,BLACK,KNIGHT);
 Proof a,b;
 auto u=h;u.turn=BLACK;
 for(auto w:u.legal_moves()){
   if(u.piece_type_at(w.from)!=ROOK||u.is_capture(w))continue;
   Move back(w.to,w.from);
   auto q=p;q.turn=BLACK;q=q.make_move_unchecked(w);
   a={q,{{g.ph,g.psl},back,m}};
   b={p,{{g.ph,g.psl},w,m}};
   for(size_t i=0;i<walk.size();i++){b.path.push_back(i%2?w:back);b.path.push_back(walk[i]);}
   if(a.test(st,y)&&b.test(!st,y)){
     lock_guard guard(records);
     returnFile<<realId(id,st)<<'\t'<<st<<'\t'<<h.fen4()<<'\t'<<m.to_uci()<<'\t'<<y.fen4()
       <<'\t'<<a.base.fen4()<<'\t'<<fmt(a.path)<<'\t'<<b.base.fen4()<<'\t'<<fmt(b.path)<<'\t'<<fmt(clear)<<'\n';
     return;
   }
 }
 throw runtime_error("return witness "+h.fen4());
}
// For a hypothetical raw tag try a four-ply cycle. Otherwise move
// the push back two plies in an actual opposite-starter cage history.
string residual(const Position& y,int d,int st,Proof& a){
 auto tag=y;tag.ep_square=d-8;
 assert(tag.effective_ep_square()==NO_SQ);
 for(auto w:tag.legal_moves()){
   if(tag.is_capture(w)||tag.piece_type_at(w.from)==PAWN)continue;
   auto p=tag.make_move_unchecked(w);
   for(auto v:p.legal_moves()){
     if(p.is_capture(v)||p.piece_type_at(v.from)==PAWN)continue;
     auto q=p.make_move_unchecked(v);
     Move r(w.to,w.from),s(v.to,v.from);
     if(play(q,{r,s})&&q.state_key()==y.state_key()&&q.ep_square==NO_SQ){
       a={tag,{w,v,r,s}};return "cycle";
     }
   }
 }
 auto home=y;home.remove_piece(d);home.put_piece(d-16,WHITE,PAWN);home.turn=BLACK;
 for(auto& last:gen_C0_predecessors(home))
 for(auto& prior:gen_C0_predecessors(last.prev)){
   a={prior.prev,{{d-16,d},prior.move,last.move}};
   a.base.turn=WHITE;
   auto p=a.base;
   if(a.test(!st,y)&&play(p,a.path)&&p.ep_square==NO_SQ)return "delay";
 }
 home.turn=WHITE;
 a={home,{{d-16,d}}};
 return "unresolved";
}
void scanBoundary(int id){
 auto f=frames[id];if(returnOnly&&f.p[0]<2&&f.p[1]<2)return;
 auto p=build_frame_pos(f);auto w=setup(p,f,0),b=setup(p,f,1);
 // No enemy pawn on rank four. Every geometrically clear double
 // push out of check is legal, raw-tagged and ineffective.
 assert(!(p.pieces(BLACK,PAWN)&BB_RANK_4));
 C0Info info;
 int base=f.kW^f.kB^(f.p[0]>=2)^(f.p[3]>=2);
 for(int j=0;j<4;j++)base^=(f.p[j]==0?f.r[j]==1:f.p[j]==1&&f.r[j]==0);
 for(U n=p.pieces(KNIGHT);n;n&=n-1)base^=sq_color(countr_zero(n));
 auto ws=placements(~p.occ_all,f.fW,p.pieces(WHITE,KNIGHT));
 auto bs=placements(~p.occ_all,f.fB,p.pieces(BLACK,KNIGHT));
 bool spot[2]{};
 for(auto& W:ws){
   if(W.n&b.kingcheck)continue;
   U mine=w.rook|((W.a|W.b)&~b.kingcheck);
   for(auto& B:bs){
     if(B.n&(W.n|w.kingcheck))continue;
     U occ=p.occ_all|W.n|B.n;
     U bb=(b.rook|((B.a|B.b)&~w.kingcheck))&~occ;
     int st=base^W.parity^B.parity;
     auto board=[&]{return materialize(p,W.n,B.n,0);};
     if(!bb&&missing.count(board().state_key()))continue;
     auto& t=audit[id][st];
     U dp=((w.dp&~occ)<<8)&~occ;
     U ret=w.ret&B.n&~(occ<<8)&~(occ<<16);
     U merge=returnOnly?0:w.merge&~occ&~(occ<<16);
     if(!returnOnly){
       t.dp+=popcount(dp);
       if(dp&&!spot[st]){
         auto h=board();assert(in_C0_W1_body(h,&info)&&info.phi==st);
         U actual=0;
         for(auto m:h.legal_moves()){
           auto z=h.make_move_unchecked(m);
           if(z.ep_square!=NO_SQ){
             assert(z.effective_ep_square()==NO_SQ&&!in_C0_W1_body(z));
             actual|=bit(m.to);
           }
         }
         assert(actual==dp);spot[st]=true;
         int d=countr_zero(dp);Move mv(d-16,d);auto y=h.push(mv);
         lock_guard guard(records);
         dpFile<<realId(id,st)<<'\t'<<st<<'\t'<<h.fen4()<<'\t'<<mv.to_uci()<<'\t'<<y.fen4(false)<<'\t'<<y.fen4()<<'\n';
       }
     }
     if(!(merge|ret))continue;
     t.merge+=popcount(merge);t.ret+=popcount(ret);
     U aa=mine&~occ;
     for(U q=merge|ret;q;){
       int d=take(q);U dst=bit(d);
       bool seal=ret&dst;
       // Two distinct nonchecking N/R destinations, both empty
       // before and after the single push. Reverse both hops.
       U r=aa&~dst,s=bb&~dst;
       if(!seal&&r&&s&&popcount(r|s)>=2){++t.fast;continue;}
       auto h=board();Move m(seal?(d==A4?B3:G3):d-8,d);
       auto y=h.push(m);Proof a;
       assert(reached(h,st)&&y.ep_square==NO_SQ&&!in_C0_W1_body(y));
       string kind=residual(y,d,st,a);
       if(kind=="cycle")++t.cycles;
       else if(kind=="delay")++t.delay;
       else {
         string key=(st?y.mirror():y).fen4();
         if(plusSet.count(key)){
           assert(!seal&&a.test(!st,y));kind="A+";++t.listed;
           lock_guard guard(records);assert(foundPlus.insert(key).second);
         }else ++t.leaks;
       }
       if(seal){assert(kind=="cycle");recordReturn(id,st,h,m,y,a.path);}
       else{
         lock_guard guard(records);
         rawFile<<kind<<'\t'<<realId(id,st)<<'\t'<<st<<'\t'<<h.fen4()<<'\t'<<m.to_uci()<<'\t'
           <<y.fen4()<<'\t'<<a.base.fen4(false)<<'\t'<<fmt(a.path)<<'\n';
       }
     }
   }
 }
}
int boundary(bool only,double t0){
 returnOnly=only;audit.resize(frames.size());
 ifstream in("a_plus_r3_cleanroom.tsv");string line;getline(in,line);
 while(getline(in,line))plusSet.insert(line.substr(0,line.find('\t')));
 assert(plusSet.size()==780);
 returnFile.open("out/returns.tsv");
 if(!only){rawFile.open("out/raw.tsv");dpFile.open("out/dp.tsv");}
 parallel(frames.size(),nt,scanBoundary);
 returnFile.close();assert(returnFile);
 if(!only){rawFile.close();dpFile.close();assert(rawFile&&dpFile);}
 ofstream f(only?"out/return_frames.tsv":"out/boundary_frames.tsv");
 f<<"frame\tdpW\tdpB\tmerge\treturns\tfast\tcycles\tdelay\tlisted\tleaks\n";
 ifstream ref("reference.tsv");getline(ref,line);Audit total;U white=0,black=0;
 set<int> ids;
 while(getline(ref,line)){
   istringstream row(line);U v[12];for(auto& k:v)row>>k;assert(row&&v[0]<frames.size());
   int i=v[0];assert(ids.insert(i).second);
   auto a=audit[i][0],b=audit[mirrorId[i]][1];Audit t=a;t.add(b);total.add(t);
   white+=a.dp;black+=b.dp;
   assert(t.ret==v[10]&&(only||(a.dp==v[7]&&b.dp==v[8]&&t.merge==v[9])));
   assert(t.ret+t.merge==t.fast+t.cycles+t.delay+t.listed+t.leaks);
   f<<i<<'\t'<<a.dp<<'\t'<<b.dp<<'\t'<<t.merge<<'\t'<<t.ret<<'\t'<<t.fast<<'\t'<<t.cycles<<'\t'<<t.delay<<'\t'<<t.listed<<'\t'<<t.leaks<<'\n';
 }
 f.close();assert(f&&ids.size()==frames.size());
 ostringstream o;
 o<<"{\"returns\":"<<total.ret<<",\"cycles\":"<<total.cycles;
 if(!only)o<<",\"dp\":"<<total.dp<<",\"dpW\":"<<white<<",\"dpB\":"<<black
   <<",\"merge\":"<<total.merge<<",\"fast\":"<<total.fast<<",\"delay\":"<<total.delay
   <<",\"Aplus\":"<<foundPlus.size()<<",\"effective_ep\":0";
 o<<",\"leaks\":"<<total.leaks<<",\"seconds\":"<<seconds()-t0<<"}\n";
 cout<<o.str()<<flush;ofstream(only?"out/returns.json":"out/boundary.json")<<o.str();
 assert(total.ret==70500);
 if(!only)assert(total.dp==10120119148ULL&&foundPlus.size()==780);
 return total.leaks?1:0;
}
