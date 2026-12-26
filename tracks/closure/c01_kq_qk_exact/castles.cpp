#include "common.hpp"
#include "post.hpp"
#include "joins.hpp"
using Row=tuple<int,string,string>;
map<Row,array<U,3>> counts; // sources with castle, direct table joins, other validated joins
vector<Event> events;
Row row(const Event& e){
    Position p=e.s?e.p.mirror():e.p;
    return {p.castling,e.kind,(e.s?e.m.mirror():e.m).to_uci()};
}
void offer(const Position& p,int s,const string& kind){
    assert(p.castling==clan&&p.clean_castling_rights()==clan);
    int x=flip(p.turn);
    bool sh=!longSide(p.turn);
    U path=sh?bit(F1)|bit(G1):bit(B1)|bit(C1)|bit(D1);
    if(p.occ_all&side(path,p.turn))return;
    Move m(E1^x,(sh?G1:C1)^x);
    if(!p.is_legal(m))return;
    Event e{p,m,s,kind};
    ++counts[row(e)][0];events.push_back(e);
}
bool resumed=false;
Pair readLedger(){
    Pair n{};string line;
    if(clan==10){
        ifstream in("input/exterior.txt");assert(in);
        unordered_set<StateKey,StateKeyHash> seen;
        while(getline(in,line)){
            auto r=fields(line);Position p=Position::from_fen(r.at(2));
            assert(seen.insert(p.state_key()).second);
            ++n[p.turn];offer(p,0,p.ep_square==NO_SQ?"exterior":"EP");
        }
        assert((n==Pair{15840,15902}));
    }else if(clan==5){
        vector<string> names;
        ifstream d("input/classes.tsv");getline(d,line);
        while(getline(d,line)){auto r=fields(line);assert(stoul(r[0])==names.size());names.push_back(r[1]+".d"+r[2]);}
        map<string,Pair> got;
        FILE* fp=popen("gzip -dc input/leaks.bin.gz","r");assert(fp);
        unordered_set<Diagram,DiagramHash> seen;seen.reserve(3361230);
        U v[5];
        while(auto len=fread(v,1,sizeof v,fp)){
            assert(len==sizeof v&&!(v[4]&255));
            Diagram k;k.a=v[0];k.b=v[1];k.c=v[2];k.w=v[3];
            assert(seen.insert(k).second);
            auto p=unpack(k);assert(Diagram(p)==k);
            ++n[p.turn];++got[names.at(v[4]>>8)][p.turn];offer(p,0,"exterior");
        }
        assert(feof(fp)&&!ferror(fp)&&pclose(fp)==0);
        assert((n==Pair{1680747,1680367}));
        ifstream in("input/summary.tsv");getline(in,line);
        while(getline(in,line)){
            auto r=fields(line);
            if(got.contains(r[0])){assert((got.at(r[0])==Pair{stoull(r[1]),stoull(r[2])}));got.erase(r[0]);}
        }
        assert(got.empty());
        ifstream close("input/close_open_leaks.tsv");getline(close,line);
        while(getline(close,line)){
            auto p=Position::from_fen(fields(line).at(6));
            assert(seen.emplace(p).second);++n[p.turn];offer(p,0,"continuation");
        }
        assert((n==Pair{1680807,1680423}));
    }else{
        U v[5];Pair literal[2]{};
        for(int i=0;i<=int(resumed);++i){
        ifstream in(i?"out/add.bin":"out/mixed.bin",ios::binary);assert(in);
        while(in.read(reinterpret_cast<char*>(v),sizeof v)){
            Diagram k;k.a=v[0];k.b=v[1];k.c=v[2];k.w=v[3];
            auto p=unpack(k,int(v[4]&255)-1);int s=(v[4]>>8)&1;
            ++n[s];++literal[s][s^p.turn];
            offer(p,s,p.ep_square==NO_SQ?"exterior":"EP");
        }
        assert(in.eof()&&!in.gcount());
        }
        ifstream sum(resumed?"out/resumed.tsv":"out/summary.tsv");getline(sum,line);
        Pair want[2]{};
        while(getline(sum,line)){
            auto r=fields(line);if(!r[1].starts_with("depth"))continue;
            int s=r[0]=="6";want[s][0]+=stoull(r[2]);want[s][1]+=stoull(r[3]);
        }
        for(int s:{0,1})assert(n[s]&&literal[s]==want[s]);
    }
    return n;
}
U runClan(int mask){
    clan=mask;root.castling=clan;
    jobs.clear();db.clear();post.clear();meet.clear();meetings.clear();knightless.clear();
    events.clear();counts.clear();v5={};r1[0]={};r1[1]={};
    #pragma omp parallel num_threads(4)
    {memo=ProofTable{};}
    build();sweep(true);
    if(clan!=10){
        Audit a=postPass();
        for(int s:{0,1}){
            Event e{root,Move(E1,G1),s,"I"};
            counts[row(e)]={a.n[s],a.joined[s],0};
        }
        for(auto& [p,s]:a.rest)events.push_back({p,Move(E1,G1),s,"I"});
        for(auto& [p,s]:a.sample){
            auto q=p.make_move_unchecked(Move(E1,G1));
            walkOut<<"sample\t"<<s<<'\t'<<p.fen4()<<"\te1g1\t"<<q.fen4()<<"\t0\t"<<p.fen4()<<"\te1g1\n";
        }
    }
    for(auto& p:meetings){int m=lookup(p);if(m!=3)offer(p,m-1,"V5");}
    auto n=readLedger();
    cout<<"ledger "<<clan<<" counts "<<n[0]<<' '<<n[1]<<" events "<<events.size()<<" elapsed "<<elapsed()<<endl;
    vector<Proof> proofs(events.size());
    #pragma omp parallel for schedule(dynamic,16) num_threads(4)
    for(size_t i=0;i<events.size();++i)prove(events[i],proofs[i]);
    U failed=0;
    for(size_t i=0;i<events.size();++i){
        auto& e=events[i];auto& pr=proofs[i];auto y=e.p.make_move_unchecked(e.m);
        if(pr.rule.empty()){
            ++failed;failOut<<e.kind<<'\t'<<e.s<<'\t'<<e.p.fen4()<<'\t'<<e.m.to_uci()<<'\t'<<y.fen4()<<endl;
            continue;
        }
        ++counts[row(e)][2];
        walkOut<<pr.rule<<'\t'<<e.s<<'\t'<<e.p.fen4()<<'\t'<<e.m.to_uci()<<'\t'<<y.fen4()<<'\t'<<pr.reflect<<'\t'<<pr.base.fen4()<<'\t';
        Position t=pr.base;
        for(auto m:pr.path){assert(t.is_legal(m));t=t.make_move_unchecked(m);walkOut<<m.to_uci()<<' ';}
        assert(t.state_key()==(pr.reflect?y.mirror():y).state_key());walkOut<<'\n';
    }
    U gaps=0;
    for(auto& [k,v]:counts){
        auto [c,kind,m]=k;U joined=v[1]+v[2];assert(v[0]>=joined);
        gaps+=v[0]-joined;
        castleOut<<c<<'\t'<<kind<<'\t'<<m<<'\t'<<v[0]<<'\t'<<v[1]<<'\t'<<v[2]<<'\t'<<v[0]-joined<<endl;
    }
    seedOut.flush();walkOut.flush();assert(walkOut&&seedOut&&castleOut&&failOut&&gaps==failed);
    cout<<"clan "<<clan<<" open "<<failed<<" elapsed "<<elapsed()<<endl;
    return failed;
}
int main(int argc,char** argv){
    static_assert(endian::native==endian::little);
    string mode=argc>1?argv[1]:"all";
    resumed=mode=="joined";
    seedOut.open("out/seeds.tsv");walkOut.open("out/castle_paths.tsv");failOut.open("out/castle_open.tsv");
    castleOut.open("out/castles.tsv");castleOut<<"cr\tgroup\tuci\tlegal\ttable\tother\topen\n";
    configs();U failed=0;
    for(int c:{10,5,9})if(c!=9||mode!="prior")failed+=runClan(c);
    cout<<"CASTLES DONE open "<<failed<<" elapsed "<<elapsed()<<endl;
    return failed?3:0;
}
