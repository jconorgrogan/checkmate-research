#include "frames.hpp"
#include <memory>
#include <sstream>
#include <atomic>
#include <charconv>
#include <filesystem>
using namespace std;
#include "cover.hpp"
#include "cert.hpp"
static U forward1(U x,int c){return c?x>>8:x<<8;}
struct Pack {
    U n, a, b; // all N and separate attack sets (multiplicity matters)
    int parity;
};
static vector<Pack> placements(U avail,int f,U fixed){
    vector<Pack> r;
    auto add=[&](U m){
        U all=m|fixed;
        auto first=[](U x)->U{return x?knight_attacks(countr_zero(x)):0;};
        r.push_back({all,first(all),first(all&(all-1)),popcount(m&0x55aa55aa55aa55aaULL)&1});
    };
    if(!f) add(0);
    else for(U x=avail;x;x&=x-1){
        U i=x&-x;
        if(f==1) add(i);
        else for(U y=x-i;y;y&=y-1) add(i|(y&-y));
    }
    return r;
}
struct Side {
    U fixed,kingcheck,other,unsafe,rook,one,dp,left,right,seal[2],corner[2],merge,ret;
};
static Side setup(Position p,const Frame& f,int c){
    Side s{};
    Color col=Color(c);
    s.fixed=p.occ[col]&~p.pieces(col,QUEEN); // N x stationary Q stays inside
    int k=p.king_square(col),k2=(c?D8:D1)+(k==(c?D8:D1));
    s.kingcheck=knight_attacks(k);
    if(!p.pieces(col,QUEEN)){s.other=bit(k2); s.unsafe=knight_attacks(k2);}
    U pawns=p.pieces(col,PAWN), home=pawns&(c?BB_RANK_7:BB_RANK_2);
    U edge=0x8181818181818181ULL;
    s.one=forward1(pawns&~(home&edge),c);
    s.dp=forward1(home,c); // middle squares
    U dest=forward1(pawns,c);
    s.left=(dest&~0x0101010101010101ULL)>>1;
    s.right=(dest&~0x8080808080808080ULL)<<1;
    for(int i=0;i<2;++i){
        int j=2*c+i; auto g=WINGS[j];
        U r=p.pieces(col,ROOK);
        if(r&bit(g.corner)){
            s.rook|=bit(g.adj);
            if(f.p[j]==1)s.rook|=bit(g.ph);
        }else s.rook|=bit(g.corner);
        if(f.p[j]==0 && (r&bit(g.adj))){
            s.seal[i]=bit(g.psl); s.corner[i]=bit(g.corner);
        }
        if(f.p[j]==1)s.merge|=forward1(bit(g.pp),c);
        if(f.p[j]>=2)s.ret|=forward1(bit(g.pp),c);
    }
    return s;
}
static Position materialize(Position p,U w,U b,int turn){
    for(int c=0;c<2;c++)for(U n=(c?b:w)&~p.occ_all;n;n&=n-1)
        p.put_piece(countr_zero(n),Color(c),KNIGHT);
    p.turn=Color(turn);
    return p;
}
struct Count{
 U reached=0,edges=0,dp=0,merge=0,ret=0,split=0,pre=0,hits=0,seeds=0,goe=0,checked=0,open=0;
};
struct Row{Count t[2];U boards=0;};
struct Pending{Position h;Move m;int start,id;};
struct Job{
 vector<unique_ptr<Cover>> cache;
 vector<Pending> pending;
 unordered_map<int,CommuteMemo> memos;
 U locks=0;
 Job():cache(16384){}
};
vector<Row> rows;
vector<Frame> frames;
vector<int> reflected;
int firstFrame=0,lastFrame,scanCount=0;
double t0;
// Scans are normalized to White moving. For starter 1 the ledger
// owns the reflected frame. Keep proof positions in scan orientation.
int ledgerId(int id,int st){return st?reflected[id]:id;}
bool selected(int id){return firstFrame<=id&&id<=lastFrame;}
ofstream seeds,examples,gaps,returns;
bool saved[16][2]{};
atomic<int> done{0};
atomic<U> pxn=0,nxr=0,commuted=0,memoHits=0,memoMissHits=0;
ofstream rules;
void outputProof(ostream& o,int id,int st,const Position& h,Move m,const Position& z,const Proof& a){
 o<<ledgerId(id,st)<<'\t'<<st<<'\t'<<h.fen4()<<'\t'<<m.to_uci()<<'\t'<<z.fen4()<<'\t'<<a.base.fen4()<<'\t'<<fmt(a.path)<<'\n';
}
void example(int id,int st,const Position& h,Move m,int tag=-1){
 auto x=h.push(m);if(tag<0)tag=classify_C0_exit(h,m,x);
 assert(tag<16);
 #pragma omp critical(samples)
 {
   if(!saved[tag][st]){
     Proof a;Line q;int fuel=6;CommuteMemo memo;
     if(assemble_C0_state(st,h,q)&&(direct(h,m,x,!st,a)||commute(memo,h,m,x,!st,a,2,fuel))){
       auto z=root(st);assert(play(z,q)&&z.state_key()==h.state_key());
       examples<<tag<<'\t'<<fmt(q)<<'\t';outputProof(examples,id,st,h,m,x,a);
       saved[tag][st]=true;
     }
   }
 }
}
// A table is private to one pawn, king, queen, seal configuration.
// Index 0: ordinary knight loss including RxN, 1..64: N takes fixed
// man on destination, 100..: pawn releases, 5000: king toggle.
// Split out moving or captured corner knights.
int keyFor(int a,int b,int pt,int victim,U lock){
 if(pt==PAWN)return 100+64*a+b+((victim==KNIGHT)?2048:0);
 if(pt==KING)return 5000;
 if(pt==ROOK)return (bit(b)&lock)?5100+b:0;
 if(lock&bit(a))return 6000+64*a+b;
 if(lock&bit(b))return 11000+b;
 if(victim==KNIGHT)return 0;
 return 1+64*victim+b;
}
bool certify(Job& job,int id,int st,Position h,Move m,int k,bool retry){
 auto z=h.push(m);assert(reached(h,st)&&!in_C0_W1_body(z)&&z.effective_ep_square()==NO_SQ);
 auto& t=rows[id].t[st];
 if(!retry){
   static thread_local bool seen[16][2]{};
   int tag=classify_C0_exit(h,m,z);
   if(!seen[tag][st]){example(id,st,h,m,tag);seen[tag][st]=true;}
 }
 auto& tab=job.cache[k];
 U pins=job.locks&z.pieces(KNIGHT);
 if(h.piece_type_at(m.from)==KNIGHT&&h.piece_type_at(m.to)!=KNIGHT)pins|=bit(m.to);
 if(!tab)tab=make_unique<Cover>(z,pins);
 auto index=[&](Color c){return tab->s[c].idx(z.pieces(c,KNIGHT),z.pieces(c,ROOK));};
 int i=index(WHITE),j=index(BLACK);
 if(tab->has(i,j)){++t.hits;return true;}
 if(!retry&&z.in_check()){job.pending.push_back({h,m,st,id});return false;}
 Proof a;int fuel=retry?20:0;
 bool paired=direct(h,m,z,!st,a);
 if(!paired&&retry){
   auto& memo=job.memos[k];
   memo.sync(tab->version);
   paired=commute(memo,h,m,z,!st,a,3,fuel);
   if(paired){++commuted;a.rule=Rule::Other;}
 }
 if(paired){
   assert(a.test(!st,z));++t.seeds;
   #pragma omp critical(records)
   {
     outputProof(seeds,id,st,h,m,z,a);
     if(a.rule!=Rule::Other){
       bool pawn=a.rule==Rule::PawnKnight;
       if(pawn)++pxn;else ++nxr;
       rules<<(pawn?"PxN":"NxR")<<'\t';
       outputProof(rules,id,st,h,m,z,a);
     }
   }
   tab->fillFrom(z,i,j);return true;
 }
 if(!retry)job.pending.push_back({h,m,st,id});
 return false;
}
void scan(Job& job,int id){
 const auto& f=frames[id];auto& r=rows[id];
 auto p=build_frame_pos(f);
 auto w=setup(p,f,0),b=setup(p,f,1);
 int base=f.kW^f.kB^(f.p[0]>=2)^(f.p[3]>=2);
 for(int j=0;j<4;j++)base^=(f.p[j]==0?f.r[j]==1:f.p[j]==1&&f.r[j]==0);
 for(U n=p.pieces(KNIGHT);n;n&=n-1)base^=p2_03::sq_color(countr_zero(n));
 auto ws=placements(~p.occ_all,f.fW,p.pieces(WHITE,KNIGHT));
 auto bs=placements(~p.occ_all,f.fB,p.pieces(BLACK,KNIGHT));
 auto cmp=[](const Pack& a,const Pack& b1){return popcount(a.a|a.b)>popcount(b1.a|b1.b);};
 sort(ws.begin(),ws.end(),cmp);sort(bs.begin(),bs.end(),cmp);
 job.locks=p.pieces(KNIGHT);
 U wr=p.pieces(WHITE,ROOK),br=p.pieces(BLACK,ROOK);
 for(U q=p.pieces(WHITE,PAWN)&BB_RANK_2;q;){
   int from=take(q);assert(!(pawn_attacks(WHITE,from+8)&p.pieces(BLACK,PAWN)));
 }
 bool literal[2][2]{};
 for(const auto& W:ws){
   U wn=W.n;
   if(wn&b.kingcheck){for(auto& B:bs)r.boards+=!(wn&B.n);continue;}
   int wa=countr_zero(wn),wb=countr_zero(wn&(wn-1));
   for(const auto& B:bs){
     U bn=B.n;if(wn&bn)continue;
     ++r.boards;
     int st=base^W.parity^B.parity;
     if(!selected(ledgerId(id,st)))continue;
     auto& t=r.t[st];
     U chk=bn&w.kingcheck;if(chk&(chk-1))continue;
     U occ=p.occ_all|wn|bn;
     U wait=(b.rook|((B.a|B.b)&~w.kingcheck))&~occ;
     auto board=[&](){return materialize(p,wn,bn,0);};
     if(!(chk?(jump[countr_zero(chk)]&~(occ|w.kingcheck)):wait)){
       auto h=board();
       if(missing.count(h.state_key())){++t.goe;continue;}
     }
     ++t.reached;t.checked+=!!chk;
     U victims=chk?chk:(b.fixed|bn);
     U jumps[2]={W.a&victims,W.b&victims};
     U rook=w.rook&victims,left=w.left&victims,right=w.right&victims;
     if(!chk)for(int j=0;j<2;j++)if(w.corner[j]&occ){
       if(j==0)right&=~w.seal[j];else left&=~w.seal[j];
     }
     U king=(w.unsafe&bn)?0:(w.other&bn);
     U dp=chk?0:((w.dp&~occ)<<8)&~occ,one=chk?0:w.one&~occ;
     U ret=w.ret&bn&~(occ<<8)&~(occ<<16);
     U merge=w.merge&~occ&~(occ<<16);
     if(chk)ret=merge=0;
     t.merge+=popcount(merge);t.ret+=popcount(ret);t.dp+=popcount(dp);
     int n=popcount(dp)+popcount(one)+popcount(jumps[0])+popcount(jumps[1])+popcount(rook)
       +popcount(left)+popcount(right)+popcount(king);
     t.edges+=n;
     if(!literal[st][!!chk]){
       auto h=board();assert(reached(h,st));int num=0,nd=0;
       for(auto m:h.legal_moves()){
         auto x=h.push(m);if(in_C0_W1_body(x))continue;
         assert(x.effective_ep_square()==NO_SQ);
         ++num;nd+=x.ep_square!=NO_SQ;
         if(id%37==0||id<3)example(id,st,h,m);
       }
       assert(num==n&&nd==popcount(dp));literal[st][!!chk]=true;
     }
     if(ret){
       auto h=board();
       for(U q=ret;q;){
         int dst=take(q);Move m(dst==A4?B3:G3,dst);
         auto y=h.push(m);assert(!in_C0_W1_body(y));
         #pragma omp critical(records)
         returns<<st<<'\t'<<h.fen4()<<'\t'<<m.to_uci()<<'\t'<<y.fen4()<<'\n';
         if(t.ret==1)example(id,st,h,m,12);
       }
     }
     // A black nonchecking unit may be displaced and returned
     // between the two singles. Its reverse proves positive indegree.
     if(dp&&wait){
       U easy=popcount(wait)>2?dp:0;
       if(!easy)for(U v=dp;v;){
         int j=take(v);if(wait&~(bit(j)|bit(j-8)))easy|=bit(j);
       }
       dp^=easy;t.split+=popcount(easy);
     }
     auto edge=[&](int a,int d,int pt,int victim,U nw,U nb,U rw){
       int k=keyFor(a,d,pt,victim,job.locks);
       Cover* c=job.cache[k].get();
       if(c&&c->has(c->s[0].idx(nw,rw),c->s[1].idx(nb,victim==ROOK?br^bit(d):br))){
         ++t.hits;return;
       }
       certify(job,id,st,board(),Move(a,d),k,false);
     };
     while(dp){int d=take(dp);edge(d-16,d,PAWN,NONE,wn,bn,wr);}
     while(one){int d=take(one);edge(d-8,d,PAWN,NONE,wn,bn,wr);}
     while(left){int d=take(left);edge(d-7,d,PAWN,KNIGHT,wn,bn^bit(d),wr);}
     while(right){int d=take(right);edge(d-9,d,PAWN,KNIGHT,wn,bn^bit(d),wr);}
     if(king){int d=take(king);
       static thread_local bool onceK=false;
       if(!onceK){example(id,st,board(),Move(p.king_square(WHITE),d),13);onceK=true;}
       edge(p.king_square(WHITE),d,KING,KNIGHT,wn,bn^bit(d),wr);}
     while(rook){
       int d=take(rook);int a=countr_zero(wr&wings[(d%8)>3]);
       static thread_local bool onceR=false;
       if(!onceR){example(id,st,board(),Move(a,d),14);onceR=true;}
       edge(a,d,ROOK,KNIGHT,wn,bn^bit(d),wr^bit(a)^bit(d));
     }
     for(int j=0;j<2;j++){
       int a=j?wb:wa;
       U q=jumps[j],home=q&p.pieces(BLACK,PAWN)&BB_RANK_7;
       t.pre+=popcount(home);q^=home;
       if(home&b.kingcheck){
         static thread_local bool onceN=false;
         if(!onceN){example(id,st,board(),Move(a,countr_zero(home&b.kingcheck)));onceN=true;}
       }
       while(q){
         int d=take(q);int victim=(bn&bit(d))?KNIGHT:p.piece_type_at(d);
         edge(a,d,KNIGHT,victim,wn^bit(a)^bit(d),bn&~bit(d),wr);
       }
     }
   }
 }
}
void run(const vector<int>& list){
 Job j;
 for(int i:list)scan(j,i);
 vector<const Pending*> unresolved;
 for(auto& a:j.pending){
   Move m=a.m;
   int k=keyFor(m.from,m.to,a.h.piece_type_at(m.from),a.h.piece_type_at(m.to),j.locks);
   if(!certify(j,a.id,a.start,a.h,m,k,true))unresolved.push_back(&a);
 }
 // A later retry may have flooded a previous miss. Only report
 // gaps against the final table, without treating misses as proofs.
 for(auto ptr:unresolved){
   const auto& [h,m,st,id]=*ptr;
   auto z=h.push(m);
   int k=keyFor(m.from,m.to,h.piece_type_at(m.from),h.piece_type_at(m.to),j.locks);
   const auto& tab=*j.cache[k];
   auto idx=[&](Color c){return tab.s[c].idx(z.pieces(c,KNIGHT),z.pieces(c,ROOK));};
   auto& t=rows[id].t[st];
   if(tab.has(idx(WHITE),idx(BLACK))){++t.hits;continue;}
   ++t.open;
   #pragma omp critical(records)
   gaps<<ledgerId(id,st)<<'\t'<<st<<'\t'<<h.fen4()<<'\t'<<m.to_uci()<<'\t'<<z.fen4()<<'\n';
 }
 for(auto& [k,memo]:j.memos){memoHits+=memo.hits;memoMissHits+=memo.missHits;}
 int n=(done+=int(list.size()));
 if(n%500<int(list.size())||n==scanCount){
   #pragma omp critical(records)
   {cout<<"normalized scans "<<n<<" elapsed "<<omp_get_wtime()-t0<<endl;seeds.flush();gaps.flush();}
 }
}
int main(int argc,char** argv){
 t0=omp_get_wtime();
 frames=build_all_16875_frames();rows.resize(frames.size());
 lastFrame=int(frames.size())-1;
 string openPath="out/open.tsv";
 for(int i=1;i<argc;i+=2){
   string opt=argv[i];
   if(i+1==argc){cerr<<"missing value for "<<opt<<endl;return 2;}
   string val=argv[i+1];
   if(opt=="--open-out"){openPath=val;continue;}
   int n;
   auto [end,ec]=from_chars(val.data(),val.data()+val.size(),n);
   if(ec!=errc{}||end!=val.data()+val.size()||n<0){cerr<<"invalid integer "<<val<<endl;return 2;}
   if(opt=="--frame-start")firstFrame=n;
   else if(opt=="--frame-end")lastFrame=n;
   else if(opt=="--jobs"&&n>0)omp_set_num_threads(n);
   else{cerr<<"invalid option or value "<<opt<<" "<<val<<endl;return 2;}
 }
 if(firstFrame>lastFrame||lastFrame>=int(frames.size())){cerr<<"invalid frame range"<<endl;return 2;}
 filesystem::create_directories("out");
 gaps.open(openPath);
 if(!gaps){cerr<<"cannot write open file"<<endl;return 2;}
 for(int j=0;j<64;j++)jump[j]=knight_attacks(j);
 for(int i=0;i<4;i++)assert(wings[i]==(bit(WINGS[i].corner)|bit(WINGS[i].adj)|bit(WINGS[i].ph)));
 for(int j=0;j<64;j++){
   U a[64]={};for(int i=0;i<64;i++)a[i]=bit((i+j)%64);
   transpose<1>(a);for(int i=0;i<64;i++)assert(a[i]==bit((i+64-j)%64));
 }
 ifstream ed("eden.txt");string line;
 while(getline(ed,line)){
   auto x=Position::from_fen(line);assert(gen_C0_predecessors(x).empty());
   missing.insert(x.state_key());missing.insert(x.mirror().state_key());
 }
 assert(missing.size()==1860);
 regress();prefixes();
 map<string,int> ordinal;map<int,vector<int>> groups;
 for(int i=0;i<(int)frames.size();i++){
   auto& f=frames[i];auto x=build_frame_pos(f);ordinal[x.fen4()]=i;
 }
 reflected.resize(frames.size());
 for(int i=0;i<(int)frames.size();i++){
   auto& f=frames[i];auto z=build_frame_pos(f).mirror();z.turn=WHITE;
   reflected[i]=ordinal.at(z.fen4());
   if(!selected(i)&&!selected(reflected[i]))continue;
   ++scanCount;
   int k=0;for(int a:f.p)k=4*k+a;
   groups[9*k+3*(f.qW+f.kW)+f.qB+f.kB].push_back(i);
 }
 assert(ordinal.size()==frames.size());
 vector<vector<int>> jobs;
 for(auto& a:groups)jobs.push_back(std::move(a.second));
 sort(jobs.begin(),jobs.end(),[](auto& a,auto& b){return a.size()>b.size();});
 rules.open("out/rules.tsv");seeds.open("out/seeds.tsv");examples.open("out/examples.tsv");returns.open("out/returns.tsv");
 cout<<"jobs "<<jobs.size()<<" threads "<<omp_get_max_threads()<<" t0 "<<t0<<endl;
 #pragma omp parallel for schedule(dynamic,1)
 for(int i=0;i<(int)jobs.size();i++)run(jobs[i]);
 rules.close();assert(rules);seeds.close();examples.close();gaps.close();returns.close();assert(seeds&&examples&&gaps&&returns);
 ofstream out("out/frames.tsv");ifstream ref("reference.tsv");getline(ref,line);
 out<<"id\tseals\tboards\twtm\tbtm\texitW\texitB\tdpW\tdpB\tmerge\tret\tsplit\tprepay\tflood\tseeds\topen\n";
 U all=0,re=0,total=0,dp=0,ret=0,op=0,go=0,chk=0,anchors=0;
 U split=0,pre=0,hits=0;
 int count=0;
 for(int i,h;ref>>i>>h;){
   if(!selected(i)){getline(ref,line);continue;}
   ++count;
   int j=reflected.at(i);
   auto& a=rows[i].t[0];auto& b=rows[j].t[1];
   U n=rows[i].boards;
   out<<i<<'\t'<<h;
   for(U v:{n,a.reached,b.reached,a.edges,b.edges,a.dp,b.dp,a.merge+b.merge,a.ret+b.ret}){
     U u;ref>>u;if(u!=v){cerr<<"mismatch "<<i<<" expected "<<u<<" got "<<v<<endl;abort();}
     out<<'\t'<<v;
   }
   int residual;ref>>residual;assert(!residual);
   out<<'\t'<<a.split+b.split<<'\t'<<a.pre+b.pre<<'\t'<<a.hits+b.hits<<'\t'<<a.seeds+b.seeds<<'\t'<<a.open+b.open<<'\n';
   all+=n;
   for(auto d:{a,b}){
     assert(d.edges==d.split+d.pre+d.hits+d.seeds+d.open);
     split+=d.split;pre+=d.pre;hits+=d.hits;
     re+=d.reached;total+=d.edges;dp+=d.dp;ret+=d.ret;op+=d.open;go+=d.goe;chk+=d.checked;anchors+=d.seeds;
   }
 }
 assert(count==lastFrame-firstFrame+1&&done==scanCount);
 if(count==16875){
   assert(all==2327464500ULL&&re==2079173445ULL&&go==930&&chk==215664500);
   assert(total==28061184465ULL&&dp==10120119148ULL&&ret==70500);
 }
 out.close();assert(out);
 cout<<"frames="<<count<<" reached="<<re<<" exits="<<total<<" both="<<2*total<<" dp="<<dp<<" returns="<<ret
     <<" seeds="<<anchors<<" open="<<op<<" seconds="<<omp_get_wtime()-t0<<endl;
 ofstream status("out/status.json");
 status<<"{\"frames\":"<<count<<",\"reached\":"<<re<<",\"exits\":"<<total<<",\"both\":"<<2*total
  <<",\"dp\":"<<dp<<",\"returns\":"<<ret<<",\"seeds\":"<<anchors<<",\"open\":"<<op
  <<",\"frame_start\":"<<firstFrame<<",\"frame_end\":"<<lastFrame<<",\"boards\":"<<all
  <<",\"split\":"<<split<<",\"prepay\":"<<pre<<",\"propagated\":"<<hits<<",\"commuted\":"<<commuted
  <<",\"pxn\":"<<pxn<<",\"nxr\":"<<nxr<<",\"commute_hits\":"<<memoHits
  <<",\"commute_miss_hits\":"<<memoMissHits<<",\"goe\":"<<go<<",\"checked\":"<<chk<<"}\n";
 status.close();assert(status);
}
