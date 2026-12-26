#pragma once
struct Tot:Counts{
    U displacedN[2]{},recoverN[2]{},failed[2]{},ext[2][2]{},extOO[2]{},extMate[2]{};
    U edges=0,opens=0,ep=0,twins=0;
} total;
ofstream certs,openCastle,games,walks;
string moves(const Line& l){string r;for(auto m:l){if(!r.empty())r+=' ';r+=m.to_uci();}return r;}
string prefix(int mask,int s){
    string out;
    for(int k:{1,2,4,8})if(!(mask&k)){
        bool h=k==1||k==4;
        int d=k>=4?56:0;
        Move n((h?G1:B1)^d,(h?F3:C3)^d),r((h?H1:A1)^d,(h?G1:B1)^d);
        Move a(B8^d,C6^d);
        Line own{n,r,back(r),back(n)},other{a,back(a),a,back(a)};
        if(s!=(k>=4))swap(own,other);
        for(int i=0;i<4;i++){
            out+=' ';out+=own[i].to_uci();out+=' ';out+=other[i].to_uci();
        }
    }
    return out.empty()?out:out.substr(1);
}
void strippers(){
    for(int mask=0;mask<16;++mask)for(int s:{0,1}){
        auto p=Position::startpos();p.turn=Color(s);auto r=p;r.castling=mask;
        auto g=prefix(mask,s);istringstream in(g);
        for(string u;in>>u;)p=p.push_uci(u);
        assert(p.state_key()==r.state_key());
        games<<s<<'\t'<<p.fen4()<<'\t'<<g<<'\n';
    }
}
#include "history.hpp"
map<pair<int,string>,int> saved;
void example(const Position& x,int s,const string& tag,const Cert& c){
    if(saved[{s,tag}]++>=3)return;
    validate(x,s,c);
    auto z=x.make_move_unchecked(oo);
    certs<<s<<'\t'<<tag<<'\t'<<x.fen4()<<'\t'<<z.fen4()<<'\t'<<c.base.fen4()<<'\t'<<moves(c.moves)<<endl;
    for(auto [p,t]:{make_pair(x,s),make_pair(c.base,1-s)}){
        if(!inCore(p))continue;
        auto g=history(p,t);
        auto v=Position::startpos();v.turn=Color(t);
        istringstream in(g);for(string u;in>>u;)v=v.push_uci(u);
        assert(v.state_key()==p.state_key());
        games<<t<<'\t'<<p.fen4()<<'\t'<<g<<endl;
    }
}
#include "frontier.hpp"
vector<CastleCase> hardCases;
void pass(bool core,int last=INT_MAX){
    U count=0,cells=0,singles=0;
    for(auto& [layer,group]:jobs){
        if(layer>last)break;
        vector<Job*> work;
        for(auto j:group){
            auto& c=j->second.core;
            if(selected(c,core))work.push_back(j);
        }
        if(work.empty())continue;
        // Process larger products first, retaining barriers between layers.
        vector<pair<U,Job*>> costs;
        for(auto j:work)costs.emplace_back(products(j->first),j);
        stable_sort(costs.begin(),costs.end(),[](auto a,auto b){return a.first>b.first;});
        for(size_t i=0;i<costs.size();++i)work[i]=costs[i].second;
        int threads=min(omp_get_max_threads(),int(work.size()));
        vector<Stats> stats(threads);
        #pragma omp parallel for schedule(dynamic,1) num_threads(threads)
        for(int i=0;i<int(work.size());i++){
            auto& st=stats[omp_get_thread_num()];
            if(core)solve<true>(*work[i],st);else solve<false>(*work[i],st);
        }
        U predicted=cells;
        for(auto& item:costs)predicted+=item.first;
        for(auto& a:stats){
            count+=a.frames;cells+=a.cells;singles+=a.singles;
            for(auto& [label,w]:a.paths)
                walks<<label<<'\t'<<w.from.fen4()<<'\t'<<moves(w.path)<<'\t'<<w.to.fen4()<<'\n';
            for(int s:{0,1}){
                for(int t:{0,1}){
                    total.dp[s][t]+=a.dp[s][t];
                    for(int h:{0,1})total.core[s][h][t]+=a.core[s][h][t];
                }
                total.castles[s]+=a.castles[s];total.easy[s]+=a.easy[s];total.mates[s]+=a.mates[s];
                if(a.sample[s].castling)example(a.sample[s],s,"wait",easyCert(a.sample[s],waitMove(a.sample[s])));
            }
            hardCases.insert(hardCases.end(),a.hard.begin(),a.hard.end());
        }
        assert(cells==predicted);
        if(!core){singleN=singles;fringeN=count;productsN=cells;++layersN;}
        cout<<(core?"core ":"fringe ")<<layer<<" jobs "<<count<<" products "<<cells<<" single "<<singles<<" core_castle_pending "<<hardCases.size()<<" sec "<<elapsed()<<" KiB "<<peakKiB()<<endl;
    }
}
void coreResults(){
    ofstream o("out/core.tsv");
    o<<"cr\tv4_W\tv4_B\tv4_T\tpatch_W\tpatch_B\tpatch_T\tcore_W\tcore_B\tcore_T\tcastles\teasy\tmates\tdouble_W\tdouble_B\n";
    const U expected[2][2][2]={{{1255017814,1293615115},{928311,1035483}},{{1293610983,1255022867},{1035467,928279}}};
    for(int s:{0,1}){
        o<<(s?4:1);
        auto row=[&](U w,U b){o<<'\t'<<w<<'\t'<<b<<'\t'<<w+b;};
        auto& a=total.core[s];
        for(auto& h:a)row(h[0],h[1]);
        row(a[0][0]+a[1][0],a[0][1]+a[1][1]);
        o<<'\t'<<total.castles[s]<<'\t'<<total.easy[s]<<'\t'<<total.mates[s]<<'\t'<<total.dp[s][0]<<'\t'<<total.dp[s][1]<<endl;
    }
    for(int s:{0,1})for(int h:{0,1})for(int t:{0,1})assert(total.core[s][h][t]==expected[s][h][t]);
    o.close();assert(o.good());
    cout<<"A7 Core matched all four strata"<<endl;
}
void assessCastles(){
    #pragma omp parallel
    {
        U simple[2]{},found[2]{},failed[2]{};
        #pragma omp for schedule(dynamic,128)
        for(size_t i=0;i<hardCases.size();++i){
            auto item=hardCases[i];
            Position x=decode(*item.frame,item.key);int s=item.s;Cert proof;
            assert(ready(x)&&lookup(x)==(1<<s));
            if(displaced(x,s,&proof)){
                if(++simple[s]<=2){
                    #pragma omp critical
                    {example(x,s,"knight",proof);}
                }
            }else if(recover(x,s,proof,256)){
                if(++found[s]<=2){
                    #pragma omp critical
                    {example(x,s,"retro",proof);}
                }
            }else{
                ++failed[s];
                #pragma omp critical
                {openCastle<<s<<"\tcore\t"<<x.fen4()<<'\n';}
            }
        }
        #pragma omp critical
        {
            for(int s:{0,1}){total.displacedN[s]+=simple[s];total.recoverN[s]+=found[s];total.failed[s]+=failed[s];}
        }
    }
    for(int s:{0,1}){
        assert(total.castles[s]==total.easy[s]+total.displacedN[s]+total.recoverN[s]+total.failed[s]);
        cout<<"castle core "<<s<<" eligible "<<total.castles[s]<<" open "<<total.failed[s]<<" sec "<<elapsed()<<endl;
    }
    openCastle.flush();decltype(hardCases)().swap(hardCases);
}
void results(const string& mode){
    if(mode=="full"){
        assert(layersN==66&&fringeN==178736&&productsN==190576070340ULL);
        ofstream f("out/summary.tsv");
        f<<"cr\tcore_W\tcore_B\text_W\text_B\tW\tB\tT\tcore_castles\text_castles\tcore_paired\tcore_castle_open\tmates\topen\thard\tactive_ep_both\ttwin_flags_both\n";
        for(int s:{0,1}){
            auto& a=total.core[s];auto& e=total.ext[s];
            U w=a[0][0]+a[1][0],b=a[0][1]+a[1][1];
            f<<(s?4:1)<<'\t'<<w<<'\t'<<b<<'\t'<<e[0]<<'\t'<<e[1]<<'\t'<<w+e[0]<<'\t'<<b+e[1]<<'\t'<<w+b+e[0]+e[1]
             <<'\t'<<total.castles[s]<<'\t'<<total.extOO[s]<<'\t'<<total.castles[s]-total.failed[s]<<'\t'<<total.failed[s]
             <<'\t'<<total.mates[s]+total.extMate[s]<<'\t'<<total.opens<<'\t'<<hardCases.size()+batch.size()+leaks.size()+total.opens
             <<'\t'<<total.ep<<'\t'<<total.twins<<endl;
        }
        f.close();assert(f.good());
    }
    for(auto f:{&games,&walks,&certs,&vampires,&openCastle,&gaps,&ledger,&exits}){
        f->close();assert(f->good());
    }
    U mates=total.mates[0]+total.mates[1]+total.extMate[0]+total.extMate[1];
    U hard=hardCases.size()+batch.size()+leaks.size()+total.opens;
    ofstream status("out/status.tsv");
    status<<"mode\tlayers\tjobs\tproducts\tsingles\tdirect\tedges\tfiltered\tduplicates\tqueries\tpaired\tretries\tdetours\tvisits\texpanded\tdepth\topen\thard\tmates\ttwins\tpeak_KiB\n"
          <<mode<<'\t'<<layersN<<'\t'<<fringeN<<'\t'<<productsN<<'\t'<<singleN<<'\t'<<directN<<'\t'<<total.edges<<'\t'<<filtered<<'\t'<<duplicateN
          <<'\t'<<queries<<'\t'<<paired<<'\t'<<retries<<'\t'<<shortcuts<<'\t'<<visits<<'\t'<<expanded<<'\t'<<maxDepth<<'\t'<<total.opens<<'\t'<<hard<<'\t'<<mates<<'\t'<<total.twins<<'\t'<<peakKiB()<<endl;
    status.close();assert(status.good());
    cout<<"mode "<<mode<<" open "<<total.opens<<" hard "<<hard<<" mates "<<mates<<" expanded "<<expanded<<" sec "<<elapsed()<<" KiB "<<peakKiB()<<endl;
}
void controls(){
    assert(root.perft(3)==8902);
    ofstream bin("out/controls.bin",ios::binary),ooRows("out/controls.tsv");
    U idx=0;
    for(auto fen:{"4k3/8/8/8/8/8/8/4K2R w K -","4k3/8/8/3pP3/8/8/8/4K2R w K d6",
                  "4k3/8/8/8/8/8/8/4K1NR w K -","k6R/8/1Q6/8/8/8/8/4K2R b K -"}){
        auto p=Position::from_fen(fen);
        assert(p.fen4()==fen);
        for(int s:{0,1}){
            auto row=expand({p,s,0,{}});
            assert(row.mate==p.is_checkmate()&&row.castle==p.is_legal(oo));
            writeState(bin,ooRows,idx++,p,s,0,row.castle,row.mate);
        }
    }
    bin.close();ooRows.close();assert(bin.good()&&ooRows.good());
}
int main(int argc,char** argv){
    string mode=argc>1?argv[1]:"full";
    if(mode=="plan"){configs();build();plan();return 0;}
    assert(mode=="full"||mode=="core"||mode=="smoke");
    vampires.open("out/mates.tsv");
    cout<<"mode "<<mode<<" threads "<<omp_get_max_threads()<<" initial "<<initial<<" cap "<<cap<<" memo "<<cache<<endl;
    games.open("out/games.tsv");certs.open("out/certificates.tsv");walks.open("out/walks.tsv");
    gaps.open("out/open.tsv");openCastle.open("out/castle_open.tsv");ledger.open("out/exterior.bin",ios::binary);
    exits.open("out/exterior_castles.tsv");
    for(auto f:{&games,&walks,&certs,&vampires,&openCastle,&gaps,&ledger,&exits})f->exceptions(ios::badbit|ios::failbit);
    controls();strippers();configs();build();
    danger=knight_attacks(E1)|knight_attacks(F1)|knight_attacks(G1);
    cornerThreat=knight_attacks(H1);
    if(mode=="smoke"){
        pass(true,1);pass(false,1);direct();
        assert(singleN==2&&directN==2&&leaks.empty());closure();
    }else{
        hardCases.reserve(25634268);
        pass(true);coreResults();assessCastles();
        games.flush();certs.flush();
        if(mode=="full"){pass(false);walks.flush();direct();closure();}
    }
    results(mode);
    return 0;
}
