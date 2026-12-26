// Rebuild the core, then recover one legal parent at minimum depth per record.
// The original mixed.bin remains unchanged. Literal exports use White-start keys.
#define main original_main
#include "solve.cpp"
#undef main
struct Parent {string fen,m;};
int main(){
    root.castling=clan;configs();build();sweep(true);
    ifstream in("out/mixed.bin",ios::binary);assert(in);
    U row[5];int prev=0;
    while(in.read((char*)row,40)){
        Diagram d;d.a=row[0];d.b=row[1];d.c=row[2];d.w=row[3];
        int depth=row[4]>>9,s=(row[4]>>8)&1,ep=int(row[4]&255)-1;
        auto p=unpack(d,ep);
        assert(Diagram(p)==d&&!inCore(p)&&!p.in_check(!p.turn)&&!p.is_checkmate());
        assert(depth>=prev&&depth<=prev+1);prev=depth;
        assert(ids.emplace(Key(p),int(leaks.size())).second);
        leaks.push_back({Key(p),s,depth,true});
    }
    assert(in.eof()&&!in.gcount()&&leaks.size()>=638770);
    vector<Parent> parent(leaks.size());
    ofstream bin[2],ts[2],castle("out/castle_sources.tsv"),minusFile("out/raw-minus.tsv");
    for(int s:{0,1}){
        string base=s?"out/Qk":"out/Kq";
        bin[s].open(base+".bin",ios::binary);ts[s].open(base+".tsv");
        ts[s]<<"depth\tfen\tparent\tuci\n";
    }
    castle<<"cr\tdepth\tfen\tuci\tchild\n";
    auto arrival=[&](int i,const Position& p,Move m){
        auto &l=leaks[i];auto &r=parent[i];
        if(p.piece_type_at(m.from)!=PAWN||abs(m.from-m.to)!=16)l.dpOnly=false;
        if(!r.m.empty())return;
        assert(p.is_legal(m)&&Key(p.make_move_unchecked(m))==l.key);
        r={(l.s?p.mirror():p).fen4(),(l.s?m.mirror():m).to_uci()};
    };
    for(size_t i=0;i<leaks.size()&&!leaks[i].depth;++i){
        auto &l=leaks[i];Position p=l.key.pos();
        if(l.key.ep<0)entries(p,[&](const Position& q,Move m,int mask,bool core){
            if(core&&(mask&(1<<l.s)))arrival(i,q,m);
            return !l.dpOnly;
        });
    }
    U edges2=0,rawD=0,rawMates=0;
    unordered_set<Diagram,DiagramHash> fibres;
    auto visit=[&](const Position& q,int s,int d){
        bool count=true;
        if(epPawns(q)){
            auto a=classify(q,1<<s,3000000,ANY);assert(a.complete);
            count=a.mask!=3&&fibres.emplace(q).second;
        }
        for(auto m:q.legal_moves()){
            auto y=q.make_move_unchecked(m);
            if(y.castling!=9)continue;
            ++edges2;
            if(count&&y.ep_square>=0){
                ++rawD;dp.add(s,y.turn);rawMates+=y.is_checkmate();
            }
            auto it=ids.find(Key(y));if(it==ids.end())continue;
            auto &l=leaks[it->second];assert(l.s==s&&l.depth<=d);
            if(l.depth==d)arrival(it->second,q,m);
            else if(y.ep_square<0)l.dpOnly=false;
        }
    };
    for(auto &p:meetings)if(lookup(p)!=3)visit(p,lookup(p)-1,0);
    for(size_t i=0;i<leaks.size();++i){
        auto &l=leaks[i];int s=l.s;
        assert(!parent[i].m.empty());
        Position p=l.key.pos();visit(p,s,l.depth+1);
        if(s)p=p.mirror();
        auto q=s?p.mirror():p;
        assert(Key(q)==l.key);
        // Plane encoding is mask-independent. E1 is a White king in both clans.
        p.castling=9;Diagram d(p);p.castling=s?6:9;
        U v[]={d.a,d.b,d.c,d.w,(U(l.depth)<<9)|U(p.ep_square+1)};
        bin[s].write((char*)v,40);
        ts[s]<<l.depth<<'\t'<<p.fen4()<<'\t'<<parent[i].fen<<'\t'<<parent[i].m<<'\n';
        for(auto m:p.legal_moves())if(p.is_castling(m)){
            castle<<int(p.castling)<<'\t'<<l.depth<<'\t'<<p.fen4()<<'\t'<<m.to_uci()<<'\t'<<p.make_move_unchecked(m).fen4()<<'\n';
        }
    }
    for(auto &l:leaks)if(l.dpOnly&&l.key.ep<0){
        auto p=l.key.pos();minusRaw.add(l.s,p.turn);minusFile<< (l.s?p.mirror():p).fen4()<<'\n';
    }
    for(int s:{0,1}){bin[s].close();ts[s].close();assert(bin[s]&&ts[s]);}
    castle.close();minusFile.close();assert(castle&&minusFile);
    cout<<"records "<<leaks.size()<<" edges "<<edges2<<" sparse and meeting doubles "<<rawD<<" double mates "<<rawMates<<endl;
    assert(!rawMates);
    ofstream audit("out/recount.tsv");audit<<"cr\tgroup\tW\tB\tT\tparity\n";
    dp.dump(audit,"D");minusRaw.dump(audit,"A-");audit.close();assert(audit);
}
