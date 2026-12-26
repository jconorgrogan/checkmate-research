#pragma once
#include "residual.hpp"
struct Key{
    Diagram d; int ep;
    explicit Key(const Position& p):d(p),ep(p.effective_ep_square()){}
    bool operator==(const Key&)const=default;
};
struct Hash{size_t operator()(const Key& k)const{return DiagramHash{}(k.d)^size_t(k.ep+1);}};
struct Task{Position p;int s,depth;Answer ans{};};
vector<Task> batch;
unordered_map<Key,int,Hash> known,pending;
deque<Task> leaks;
ofstream gaps,ledger,exits;
size_t setting(const char* name,size_t def){
    const char* v=getenv(name);
    if(!v)return def;
    size_t x=stoull(v);assert(x);return x;
}
const size_t initial=setting("S02_LIMIT",100000),cap=setting("C3_MAX_NODES",SIZE_MAX);
const size_t cache=setting("C3_MEMO_KEYS",2000000);
U visits=0,queries=0,retries=0,shortcuts=0,paired=0,nLeaks=0,expanded=0;
U directN=0,filtered=0,duplicateN=0,singleN=0,fringeN=0,productsN=0,layersN=0;
int maxDepth=-1;
Answer search(const Position& p,int mask,size_t n,Mode mode){
    if(memo.size()>cache)memo=ProofTable{};
    return classify(p,mask,n,mode);
}
void drain(){
    if(batch.empty())return;
    const int threads=min(omp_get_max_threads(),int(batch.size()));
    #pragma omp parallel for schedule(dynamic,8) num_threads(threads)
    for(size_t i=0;i<batch.size();i++){
        auto& a=batch[i];
        if(promotionRun(a.p,2-a.s)){
            a.ans={3,0,true};
        }else a.ans=search(a.p,1<<a.s,min(initial,cap),epPawns(a.p)?LEGAL:ANY);
    }
    // Retry with fewer concurrent large queues, then one exhaustive
    // queue. A user-set ceiling is always reported as open on exhaustion.
    vector<size_t> retry;
    for(size_t i=0;i<batch.size();i++){
        visits+=batch[i].ans.count;
        if(!batch[i].ans.complete)retry.push_back(i);
    }
    if(!retry.empty()){
        int width=min({threads,4,int(retry.size())});
        retries+=retry.size();
        U hits=0;
        #pragma omp parallel for schedule(dynamic,1) num_threads(width) reduction(+:hits)
        for(size_t j=0;j<retry.size();++j){
            auto& a=batch[retry[j]];
            Mode mode=epPawns(a.p)?LEGAL:ANY;
            if(replacement(a.p,2-a.s)||detour(a.p,2-a.s,mode)){
                a.ans={3,0,true};++hits;
            }else a.ans=search(a.p,1<<a.s,min(cap,max(initial,size_t(1000000))),mode);
        }
        shortcuts+=hits;
        for(auto j:retry){
            auto& a=batch[j];visits+=a.ans.count;
            if(a.ans.complete||cap<=max(initial,size_t(1000000)))continue;
            cout<<"deep "<<a.s<<" depth "<<a.depth<<" "<<a.p.fen4()<<" sec "<<elapsed()<<endl;
            a.ans=search(a.p,1<<a.s,cap,epPawns(a.p)?LEGAL:ANY);
            visits+=a.ans.count;
        }
    }
    for(auto& a:batch){
        if(!a.ans.complete){
            ++total.opens;gaps<<a.s<<'\t'<<a.depth<<'\t'<<a.p.fen4()<<endl;
            continue;
        }
        if(a.ans.mask==3){++paired;continue;}
        assert(a.ans.mask==(1<<a.s)&&!inCore(a.p));
        assert(known.emplace(Key(a.p),a.s).second);
        leaks.push_back(a);++nLeaks;
    }
    queries+=batch.size();batch.clear();pending.clear();
}
void enqueue(Position p,int s,int depth){
    p.ep_square=p.effective_ep_square();
    if(depth){
        auto it=known.find(Key(p));
        if(it!=known.end()){assert(it->second==s);++duplicateN;return;}
    }
    // The same target from opposite starters must still be paired.
    auto [it,fresh]=pending.emplace(Key(p),s);
    if(!fresh){
        if(it->second==s){++duplicateN;return;}
        // Flush before classifying the second starter independently.
        drain();assert(!known.contains(Key(p)));
        pending.emplace(Key(p),s);
    }
    batch.push_back({p,s,depth,{}});
    if(batch.size()>=32768)drain();
}
void direct(){
    bool sampled[2]{};
    U scanned=0;
    for(auto& item:jobs){
        auto& group=item.second;
        U before=scanned;
        // Bound temporary storage even for a highly asymmetric layer.
        for(auto ptr:group){
            const auto& f=ptr->first;
            auto& r=ptr->second;
            if(!r.fringe)continue;
            for(U k:r.bad){
                int bits=k&3;if(!bits)continue;
                ++scanned;
                Position p=decode(f,k>>2);assert(lookup(p)==bits&&!inCore(p));
                entries(p,[&](const Position& q,Move m,int mask,bool core){
                    if(!core)return false;
                    assert(mask==bits);
                    int s=bits-1;
                    if(!sampled[s]){
                        assert(q.is_legal(m)&&q.make_move_unchecked(m).state_key()==p.state_key());
                        games<<s<<'\t'<<p.fen4()<<'\t'<<history(q,s)<<' '<<m.to_uci()<<endl;
                        sampled[s]=true;
                    }
                    ++directN;enqueue(p,s,0);return true;
                });
            }
        }
        if(scanned==before)continue;
        drain();
        cout<<"direct "<<item.first<<" scanned "<<scanned<<" direct "<<directN<<" leaks "<<nLeaks<<" visits "<<visits<<" open "<<total.opens<<" sec "<<elapsed()<<" KiB "<<peakKiB()<<endl;
    }
    assert(scanned==singleN&&directN==queries);
}
void checkTwin(Position p,int s){
    if(p.ep_square!=NO_SQ){++total.ep;return;}
    int d=p.turn==WHITE?-8:8;
    for(U a=epPawns(p);a;){
        int b=pop(a);if(p.occ_all&(bit(b-d)|bit(b-2*d)))continue;
        p.ep_square=b-d;if(!p.has_legal_en_passant())continue;
        auto ans=search(p,0,cap,FORCED);
        if(!ans.complete||ans.mask){
            ++total.twins;gaps<<s<<"\ttwin\t"<<p.fen4()<<endl;
        }
    }
}
void writeState(ostream& bin,ostream& castles,U index,const Position& p,int s,int depth,bool castle,bool mate){
    static_assert(endian::native==endian::little&&sizeof(U)==8);
    Diagram k(p);
    U row[5]={k.a,k.b,k.c,k.w,U(p.ep_square+1)|(U(s)<<8)|(U(castle)<<9)|(U(mate)<<10)|(U(depth)<<11)};
    bin.write(reinterpret_cast<char*>(row),sizeof row);
    if(castle){
        auto actual=s?p.mirror():p;
        Move m=s?oo.mirror():oo;
        assert(actual.is_legal(m));
        castles<<index<<'\t'<<(s?4:1)<<'\t'<<m.to_uci()<<'\t'<<actual.fen4()<<'\t'<<actual.make_move_unchecked(m).fen4()<<'\n';
    }
}
// Parallel workers only read the saturated tables and the current queue.
// Merge in BFS order after the barrier to avoid locks on the exact-key
// index, file streams, and counters. Bound transient child memory by block.
struct Expansion{
    vector<Position> children;
    U skipped=0;
    bool mate=false,castle=false;
};
Expansion expand(const Task& a){
    Expansion out;
    const auto& p=a.p;
    auto moves=p.legal_moves();
    out.mate=moves.empty()&&p.in_check();
    for(auto m:moves){
        auto v=p.make_move_unchecked(m);
        if(v.castling==1){
            v.ep_square=v.effective_ep_square();
            bool core=false;
            int mask=lookup(v,&core);
            if(core)assert(mask==(1<<a.s));
            if(core||(mask&(2-a.s)))++out.skipped;
            else out.children.push_back(v);
        }else if(m==oo){assert(!out.castle);out.castle=true;}
    }
    assert(out.castle==ready(p));
    return out;
}
void closure(){
    while(!leaks.empty()){
        size_t todo=leaks.size();
        while(todo){
            const int count=int(min(todo,size_t(4096)));
            todo-=count;
            vector<Expansion> next(count);
            int threads=min(omp_get_max_threads(),(count+15)/16);
            #pragma omp parallel for schedule(dynamic,16) num_threads(threads)
            for(int i=0;i<count;++i)next[i]=expand(leaks[i]);
            for(auto& row:next){
                auto a=leaks.front();leaks.pop_front();
                auto& p=a.p;int s=a.s,depth=a.depth;
                assert(depth>=maxDepth&&depth<=maxDepth+1);maxDepth=depth;
                ++total.ext[s][int(p.turn)^s];total.extMate[s]+=row.mate;
                if(row.mate)dumpMate(p,s,depth);
                checkTwin(p,s);
                total.extOO[s]+=row.castle;
                filtered+=row.skipped;
                total.edges+=row.skipped+row.children.size();
                for(auto& v:row.children)enqueue(v,s,depth+1);
                writeState(ledger,exits,expanded,p,s,depth,row.castle,row.mate);
                if(++expanded%100000==0)cout<<"expanded "<<expanded<<" depth "<<depth<<" queue "<<leaks.size()<<" edges "<<total.edges<<" open "<<total.opens<<" visits "<<visits<<" sec "<<elapsed()<<" KiB "<<peakKiB()<<endl;
            }
        }
        drain();
    }
    assert(batch.empty()&&pending.empty()&&expanded==known.size()&&expanded==nLeaks);
    assert(queries==paired+total.opens+nLeaks);
    assert(directN+total.edges==queries+filtered+duplicateN);
}
