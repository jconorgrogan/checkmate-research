#include "common.hpp"
#include "post.hpp"
#include "joins.hpp"
#include "extra.hpp"
using Key=StateKey;
using Keys=unordered_map<Key,int,StateKeyHash>;
vector<Event> ev;
Keys roots,sources;
ofstream touch;
map<tuple<int,string,int>,U> checked;
void offer(Position p,int s,string kind){
    assert(p.castling==9&&p.clean_castling_rights()==9&&!p.is_checkmate());
    ++checked[{s,kind,s^p.turn}];
    for(auto m:p.legal_moves())if(p.is_castling(m)){
        assert(m==(p.turn?Move(E8,C8):Move(E1,G1)));
        ev.push_back({p,m,s,kind});
    }
}
void neighbors(Position p,int s,string label,Keys& targets){
    for(auto m:p.legal_moves()){
        auto t=p.make_move_unchecked(m);if(t.castling!=9)continue;
        auto i=targets.find(t.state_key());
        if(i!=targets.end())touch<<label<<'\t'<<s<<'\t'<<p.fen4()<<'\t'<<m.to_uci()<<'\t'<<i->second<<'\t'<<t.fen4()<<'\n';
    }
}
void load(string path,bool delta){
    ifstream b(path,ios::binary);assert(b);U v[5];size_t n=0;
    while(b.read((char*)v,40)){
        Diagram d;d.a=v[0];d.b=v[1];d.c=v[2];d.w=v[3];
        auto p=unpack(d,int(v[4]&255)-1);int s=(v[4]>>8)&1;
        assert(Diagram(p)==d&&sources.emplace(p.state_key(),s).second);
        offer(p,s,delta?"delta":p.ep_square==NO_SQ?"exterior":"EP");
        neighbors(p,s,"parent",roots);
        ++n;
    }
    assert(b.eof()&&!b.gcount()&&(delta||n==638770));cout<<"ledger "<<n<<endl;
}
void frontier(string path,bool delta){
    ifstream op("input/checkpoint_open.tsv");string line;int id=0;
    vector<pair<Position,int>> rr;
    while(getline(op,line)){
        auto r=fields(line);auto p=Position::from_fen(r[3]);int s=stoi(r[1])-1;
        assert(roots.emplace(p.state_key(),++id).second);rr.emplace_back(p,s);
        if(!delta)offer(p,s,"frontier");
    }
    assert(id==33);
    load(path,delta);
    for(auto [p,s]:rr){
        neighbors(p,s,"child",sources);neighbors(p,s,"root",roots);
        if(sources.contains(p.state_key()))touch<<"same\t"<<s<<'\t'<<p.fen4()<<'\n';
    }
}
bool attempt(const Event& e,Proof& pr){
    auto y=e.p.make_move_unchecked(e.m);
    assert(y.turn!=e.p.turn&&y.castling==(e.p.turn?1:8)&&y.clean_castling_rights()==y.castling&&y.ep_square==NO_SQ&&!y.is_checkmate());
    if(afterHas(y)){pr={"direct",y,{},false};return true;}
    if(loopProof(e,pr,0))return true;
    Join j;
    if(!e.p.turn&&j.run(y,5,1200)){pr={"post",j.base,j.path,false};return true;}
    return false;
}
int main(int argc,char**argv){
    assert(argc>=2);
    string mode=argv[1];bool delta=mode=="delta";
    string prefix="out/"+mode;
    touch.open(prefix+".touch");
    if(mode=="ext"||delta){assert(argc==3);frontier(argv[2],delta);}
    if(delta&&ev.empty()){ofstream z(prefix+".tsv");assert(z);cout<<"delta no exits"<<endl;return 0;}
    if(mode=="dense"){
    root.castling=9;configs();build();sweep(true);
    seedOut.open("/dev/null");auto a=postPass();
        for(auto& [p,s]:a.rest)offer(p,s,"rest");
        assert(ev.size()==a.rest.size());
        for(auto& p:meetings){int b=lookup(p);if(b!=3)offer(p,b-1,"V5");}
    }else tables();
    for(auto& [k,n]:checked){auto [s,g,t]=k;cout<<"checked "<<s<<" "<<g<<" "<<t<<" "<<n<<endl;}
    cout<<"events "<<ev.size()<<endl;
    ofstream out(prefix+".tsv");vector<Proof> proofs(ev.size());
    #pragma omp parallel for num_threads(4) schedule(dynamic,32)
    for(size_t i=0;i<ev.size();++i)attempt(ev[i],proofs[i]);
    map<tuple<int,string,string,string>,int> counts;
    for(size_t i=0;i<ev.size();++i){
        auto& e=ev[i];auto& pr=proofs[i];auto y=e.p.make_move_unchecked(e.m);
        string rule=pr.rule.empty()?"open":pr.rule;
        ++counts[{e.s,e.kind,e.m.to_uci(),rule}];
        out<<e.kind<<'\t'<<e.s<<'\t'<<e.p.fen4()<<'\t'<<e.m.to_uci()<<'\t'<<y.fen4()<<'\t'<<rule<<'\t';
        if(rule!="open"){
            Position t=pr.base;
            if(rule=="loop")assert(lookup(t)&(2>>e.s));else assert(afterHas(t));
            out<<t.fen4()<<'\t';
            for(auto m:pr.path){assert(t.is_legal(m));t=t.make_move_unchecked(m);out<<m.to_uci()<<' ';}
            assert(t.state_key()==y.state_key());
        }else out<<'\t';
        out<<'\n';
    }
    out.close();touch.close();assert(out&&touch);
    for(auto& [k,n]:counts){auto [s,g,m,r]=k;cout<<s<<" "<<g<<" "<<m<<" "<<r<<" "<<n<<endl;}
}
