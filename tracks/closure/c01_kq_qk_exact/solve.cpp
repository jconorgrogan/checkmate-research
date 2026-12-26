// Normalize Qk by rank reflection and starter exchange. No within-clan
// symmetry assumption is made. All searches run on the literal Kq board.
#include "common.hpp"
size_t limit=500000;
struct Key{
    Diagram d;int ep;
    explicit Key(const Position& p):d(p),ep(p.effective_ep_square()){}
    Position pos()const{return unpack(d,ep);}
    bool operator==(const Key&)const=default;
};
struct Hash{size_t operator()(const Key& k)const{return DiagramHash{}(k.d)^size_t(k.ep+1);}};
struct Leak{Key key;int s,depth;bool dpOnly;};
struct Query{Position p;int bits;bool dpOnly;Answer answer{};};
vector<Leak> leaks;
unordered_map<Key,int,Hash> ids;
unordered_set<Diagram,DiagramHash> raw;
vector<Query> batch;
Counts active,ext,mates,minusRaw,plusRaw;
map<int,Counts> levels;
ofstream gaps,ledger,summary;
U unresolved=0,checkedN=0,visits=0,edges=0;
bool doublePossible(const Position& p){
    Color c=!p.turn;int d=c==WHITE?8:-8;
    for(U a=p.pieces(c,PAWN)&side(BB_RANK_4,c);a;){
        int i=pop(a);if(!(p.occ_all&(bit(i-d)|bit(i-2*d))))return true;
    }
    return false;
}
void flushBatch(int depth){
    #pragma omp parallel for schedule(dynamic,64) num_threads(4)
    for(size_t k=0;k<batch.size();++k){
        auto& q=batch[k];auto& p=q.p;
        q.answer=classify(p,q.bits,limit,epPawns(p)?LEGAL:ANY);
    }
    for(auto& q:batch){
        auto& p=q.p;auto a=q.answer;visits+=a.count;++checkedN;
        if(!a.complete){
            gaps<<depth<<'\t'<<a.mask<<'\t'<<a.count<<'\t'<<p.fen4()<<endl;
            ++unresolved;continue;
        }
        if(a.mask==3){
            if(!q.dpOnly&&p.ep_square==NO_SQ&&doublePossible(p))raw.emplace(p);
            continue;
        }
        assert(a.mask==q.bits&&!inCore(p));
        Key key(p);int s=a.mask-1;
        auto [it,added]=ids.emplace(key,int(leaks.size()));
        if(!added){
            auto& l=leaks.at(it->second);assert(l.s==s);
            l.dpOnly&=q.dpOnly;continue;
        }
        leaks.push_back({key,s,depth,q.dpOnly});
        ext.add(s,p.turn);levels[depth].add(s,p.turn);
        if(key.ep!=NO_SQ)active.add(s,p.turn);
        if(p.is_checkmate()){mates.add(s,p.turn);cout<<"MATE "<<s<<" "<<p.fen4()<<endl;}
        U row[5]={key.d.a,key.d.b,key.d.c,key.d.w,(U(depth)<<9)|(U(s)<<8)|U(key.ep+1)};
        ledger.write(reinterpret_cast<char*>(row),sizeof row);
    }
    if(checkedN/250000!=(checkedN-batch.size())/250000)
        cout<<"depth "<<depth<<" queries "<<checkedN<<" visits "<<visits<<" certified "<<leaks.size()
            <<" open "<<unresolved<<" rss "<<peakKiB()<<" elapsed "<<elapsed()<<endl;
    batch.clear();
}
void enqueue(Position p,int bits,bool only,int depth){
    p.ep_square=p.effective_ep_square();
    if(depth){
        bits|=lookup(p);
        if(bits==3)return; // raw seeds from saturation are logged independently
        auto it=ids.find(Key(p));
        if(it!=ids.end()){
            auto& e=leaks[it->second];assert(e.s==bits-1);
            e.dpOnly&=only;return;
        }
    }
    batch.push_back({p,bits,only});
    if(batch.size()==65536)flushBatch(depth);
}
void expand(const Position& p,int s,int depth,bool countDP){
    vector<Move> moves=p.legal_moves();
    for(auto m:moves){
        auto v=p.make_move_unchecked(m);if(v.castling!=9)continue;
        ++edges;
        bool dbl=v.ep_square!=NO_SQ;
        if(dbl&&countDP){assert(!v.is_checkmate());dp.add(s,v.turn);}
        if(v.has_legal_en_passant()&&depth==0){
            assert(dbl&&meet.at(p.state_key())==(1<<s));
            fam1.add(s,v.turn);
        }
        if(inCore(v)){assert(lookup(v)&(1<<s));continue;}
        enqueue(v,1<<s,dbl,depth);
    }
}
void closeAll(){
    for(auto& [layer,g]:jobs){
        for(auto j:g){
            auto& [f,r]=*j;if(!r.packed)continue;
            for(uint32_t k:r.bad[0]){
                int bits=k&3;if(!bits)continue;
                auto p=decode(f,k>>2);
                assert(!inCore(p)&&lookup(p)==bits);
                bool direct=false,only=true;
                entries(p,[&](const Position& q,Move m,int mask,bool core){
                    if(core&&(mask&bits)){
                        direct=true;
                        if(q.piece_type_at(m.from)!=PAWN||abs(m.to-m.from)!=16)only=false;
                    }
                    return direct&&!only;
                });
                if(direct)enqueue(p,bits,only,0);
            }
        }
    }
    for(auto& p:meetings){
        int b=lookup(p);if(b==3)continue;
        assert(!p.is_checkmate());
        expand(p,b-1,0,true);
    }
    flushBatch(0);
    for(auto& v:fam1.v)assert(v[0]==320&&v[1]==320);
    size_t from=0;
    for(int depth=1;from<leaks.size();++depth){
        size_t end=leaks.size();
        cout<<"expand "<<depth<<" "<<end-from<<" sources, cumulative "<<end<<" elapsed "<<elapsed()<<endl;
        for(;from<end;++from){
            auto l=leaks[from];Position p=l.key.pos();
            bool count=true;
            if(epPawns(p)){
                auto a=classify(p,1<<l.s,limit,ANY);
                if(!a.complete||a.mask==3)count=false;
                if(!a.complete){gaps<<"ANY\t"<<a.mask<<'\t'<<a.count<<'\t'<<p.fen4()<<endl;++unresolved;}
                if(count){
                    static unordered_set<Diagram,DiagramHash> uniqueDP;
                    count=uniqueDP.insert(l.key.d).second;
                }
            }
            expand(p,l.s,depth,count);
        }
        flushBatch(depth);
    }
    ledger.close();assert(ledger);
    cout<<"forward edges "<<edges<<" open "<<unresolved<<" elapsed "<<elapsed()<<endl;
}
void rawAudit(Counts base){
    // Sources with either starter in the same EP-erased fibre cannot
    // produce raw double-push vampires. Count those fibres once in expand.
    for(auto& l:leaks)if(l.dpOnly&&l.key.ep==NO_SQ)minusRaw.add(l.s,l.key.pos().turn);
    ifstream in("out/raw-seeds.txt");assert(in);
    string line;
    while(getline(in,line))raw.emplace(Position::from_fen(line));
    vector<Diagram> v(raw.begin(),raw.end());vector<Answer> a(v.size());
    cout<<"raw possible corrections "<<v.size()<<endl;
    #pragma omp parallel for schedule(dynamic,64) num_threads(4)
    for(size_t i=0;i<v.size();++i){
        auto p=unpack(v[i]);
        if(!ids.contains(Key(p)))a[i]=classify(p,0,limit,NONE_RAW);
        else a[i]={3,0,true};
    }
    ofstream edits("out/raw-edits.tsv");U unknown=0;
    for(size_t i=0;i<v.size();++i){
        if(!a[i].complete){++unknown;gaps<<"RAW\t"<<a[i].mask<<'\t'<<a[i].count<<'\t'<<unpack(v[i]).fen4()<<endl;continue;}
        if(a[i].mask==1||a[i].mask==2){
            auto p=unpack(v[i]);assert(!p.is_checkmate());plusRaw.add(a[i].mask-1,p.turn);
            edits<<a[i].mask<<'\t'<<p.fen4()<<'\n';
        }
    }
    dp.dump(summary,"D");plusRaw.dump(summary,"A+");minusRaw.dump(summary,"A-");
    if(!unknown){
        for(int s:{0,1})for(int t:{0,1})
            base.v[s][t]+=dp.v[s][t]+plusRaw.v[s][t]-active.v[s][t]-minusRaw.v[s][t];
        base.dump(summary,"RAW");
    }
    unresolved+=unknown;
}
int main(int argc,char** argv){
    if(argc>1)limit=stoull(argv[1]);
    static_assert(endian::native==endian::little);
    root.castling=clan;configs();build();coverTemplates();sweep(true);
    summary.open("out/summary.tsv");summary<<"cr\tgroup\tW\tB\tT\tparity\n";
    r1[0].dump(summary,"v4");r1[1].dump(summary,"patch");v5.dump(summary,"v5");
    sweep(false);
    ledger.open("out/mixed.bin",ios::binary);gaps.open("out/open.tsv");
    assert(ledger&&gaps&&summary);
    closeAll();
    fam1.dump(summary,"historical_s0");active.dump(summary,"active");mates.dump(summary,"mates");
    for(auto& [d,n]:levels)n.dump(summary,"depth"+to_string(d));
    Counts base,common;
    for(int s:{0,1})for(int t:{0,1}){
        U v=r1[0].v[s][t]+r1[1].v[s][t]+v5.v[s][t];
        common.v[s][t]=v+fam1.v[s][t];
        base.v[s][t]=v+ext.v[s][t];
    }
    common.dump(summary,"core");base.dump(summary,unresolved?"BOUND":"LEGAL");
    ofstream save("out/paired-candidates.txt");
    for(auto& d:raw)save<<unpack(d).fen4()<<'\n';
    save.close();assert(save);
    if(!unresolved)rawAudit(base);
    summary.close();gaps.close();assert(summary&&gaps);
    cout<<"DONE open "<<unresolved<<" peakKiB "<<peakKiB()<<" elapsed "<<elapsed()<<endl;
    return unresolved?2:0;
}
