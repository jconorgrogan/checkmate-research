// Resume the exact legal-EP checkpoint only, without importing proof-cache facts.
#define main unusedFullMain
#include "solve.cpp"
#undef main
int main(){
    root.castling=clan;configs();build();sweep(true);
    ifstream in("out/mixed.bin",ios::binary);assert(in);
    U v[5];
    while(in.read(reinterpret_cast<char*>(v),sizeof v)){
        Diagram d;d.a=v[0];d.b=v[1];d.c=v[2];d.w=v[3];
        int dep=v[4]>>9,s=(v[4]>>8)&1;
        Position p=unpack(d,int(v[4]&255)-1);
        assert(ids.emplace(Key(p),int(leaks.size())).second);
        leaks.push_back({Key(p),s,dep,false});
        levels[dep].add(s,p.turn);ext.add(s,p.turn);
        if(p.ep_square!=NO_SQ)active.add(s,p.turn);
        if(p.is_checkmate())mates.add(s,p.turn);
    }
    assert(in.eof()&&in.gcount()==0&&leaks.size()==638770);
    in.close();
    ledger.open("out/add.bin",ios::binary);gaps.open("out/residual.tsv");
    assert(ledger&&gaps);
    ifstream old("input/checkpoint_open.tsv");string line;
    map<int,vector<Query>> roots;int count=0;
    while(getline(old,line)){
        auto r=fields(line);Position p=Position::from_fen(r[3]);int bits=stoi(r[1]);
        roots[stoi(r[0])].push_back({p,bits,false});++count;
    }
    assert(count==33);
    limit=3000000;
    for(auto& [d,g]:roots){
        size_t start=leaks.size();batch=g;flushBatch(d);
        cout<<"roots "<<d<<" new "<<leaks.size()-start<<" visits "<<visits<<" open "<<unresolved<<" elapsed "<<elapsed()<<endl;
        for(int dep=d+1;start<leaks.size();++dep){
            size_t end=leaks.size();
            for(;start<end;++start){auto e=leaks[start];expand(e.key.pos(),e.s,dep,false);}
            flushBatch(dep);
            cout<<"children "<<dep<<" new "<<leaks.size()-end<<" open "<<unresolved<<" elapsed "<<elapsed()<<endl;
        }
    }
    ledger.close();gaps.close();assert(ledger&&gaps);
    ofstream o("out/resumed.tsv");o<<"cr\tgroup\tW\tB\tT\tparity\n";
    r1[0].dump(o,"v4");r1[1].dump(o,"patch");v5.dump(o,"v5");
    for(auto& p:meetings)if(lookup(p)!=3)for(auto m:p.legal_moves()){
        auto q=p.make_move_unchecked(m);if(q.castling==9&&q.has_legal_en_passant())fam1.add(lookup(p)-1,q.turn);
    }
    fam1.dump(o,"historical_s0");active.dump(o,"active");mates.dump(o,"mates");
    for(auto& [d,n]:levels)n.dump(o,"depth"+to_string(d));
    Counts base,common;
    for(int s:{0,1})for(int t:{0,1}){
        U n=r1[0].v[s][t]+r1[1].v[s][t]+v5.v[s][t];
        base.v[s][t]=n+ext.v[s][t];common.v[s][t]=n+fam1.v[s][t];
    }
    common.dump(o,"core");base.dump(o,unresolved?"BOUND":"LEGAL");
    base.dump(cout,unresolved?"BOUND":"LEGAL");cout<<"open "<<unresolved<<endl;
    return unresolved?2:0;
}
