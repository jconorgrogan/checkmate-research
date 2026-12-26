// Last-ply raw test. Replace the envelope speedup by direct core edges
// plus the complete effective ledger. Use it only below the constrained root.
#define C1_EXTRA
#define main original_main
#include "solve.cpp"
#undef main
int extra(const Position& p){
    auto it=ids.find(Key(p));
    if(it!=ids.end())return 1<<leaks[it->second].s;
    Frame f;
    if(!extract(p,f)||!db.contains(f)||inCore(p))return 0;
    int b=0;
    entries(p,[&](const Position& q,Move m,int mask,bool core){
        if(!core||!mask)return false;
        assert(q.is_legal(m)&&q.make_move_unchecked(m).state_key()==p.state_key());
        b=3;return true;
    });
    return b;
}
int main(int argc,char **argv){assert(argc==5);
    root.castling=clan;configs();build();sweep(true);
    ifstream in(argv[1],ios::binary);assert(in);
    U row[5];
    while(in.read((char*)row,40)){
        Diagram d;d.a=row[0];d.b=row[1];d.c=row[2];d.w=row[3];
        Key k(unpack(d,int(row[4]&255)-1));int s=(row[4]>>8)&1;
        assert(ids.emplace(k,int(leaks.size())).second);leaks.push_back({k,s,int(row[4]>>9),false});
    }
    ifstream list(argv[2]);assert(list);string line;
    vector<Diagram> v;
    while(getline(list,line)){
        auto p=Position::from_fen(line);
        if(!ids.contains(Key(p))&&raw.emplace(p).second)v.emplace_back(p);
    }
    cout<<"raw unique candidates after ledger filter "<<v.size()<<endl;
    U cap=stoull(argv[3]);
    vector<Answer> ans(v.size());
    ofstream file(argv[4]);assert(file);
    int unknown=0,rare=0;U nodes=0;
    for(size_t from=0;from<v.size();from+=8192){
        size_t to=min(v.size(),from+8192);
        #pragma omp parallel for schedule(dynamic,32) num_threads(3)
        for(size_t i=from;i<to;++i)ans[i]=classify(unpack(v[i]),0,cap,NONE_RAW);
        for(size_t i=from;i<to;++i){
            auto a=ans[i];nodes+=a.count;
            if(!a.complete)++unknown;
            if(a.complete&&a.mask!=3)++rare;
            if(!a.complete||a.mask!=3)file<<(a.complete?a.mask:-1)<<'\t'<<unpack(v[i]).fen4()<<'\n';
        }
        file.flush();
        cout<<"tested "<<to<<" visits "<<nodes<<" exceptions "<<rare<<" open "<<unknown<<" elapsed "<<elapsed()<<endl;
    }
    file.close();assert(file);return unknown?2:0;
}
