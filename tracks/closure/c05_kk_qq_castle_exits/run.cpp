#include "common.hpp"
#include "post.hpp"
#include "joins.hpp"
#include "cache.hpp"
const string A="../../phase3/a01_kk_clan/out/", B="../../phase3/a02_qq_clan/results_final/";
vector<Event> events;
map<string,Pair> legal,totals;
void offer(Position p,string g){
    assert(p.castling==clan&&p.clean_castling_rights()==clan);
    ++totals[g][p.turn];
    int x=flip(p.turn);Move m(E1^x,(clan==5?G1:C1)^x);
    if(!p.is_legal(m))return;
    assert(p.is_castling(m));++legal[g][p.turn];
    events.push_back({p,m,0,g});
}
void ledger(){
    ifstream d(A+"classes.tsv");string line;getline(d,line);
    vector<string> names;
    while(getline(d,line)){auto r=fields(line);assert(stoul(r[0])==names.size());names.push_back(r[1]+".d"+r[2]);}
    FILE* fp=popen(("gzip -dc "+A+"leaks.bin.gz").c_str(),"r");assert(fp);
    unordered_set<Diagram,DiagramHash> seen;seen.reserve(3361230);
    U v[5];
    while(auto len=fread(v,1,sizeof v,fp)){
        assert(len==sizeof v&&!(v[4]&255));
        Diagram k;k.a=v[0];k.b=v[1];k.c=v[2];k.w=v[3];
        assert(seen.insert(k).second);
        auto p=unpack(k);assert(Diagram(p)==k);
        offer(p,names.at(v[4]>>8));
    }
    assert(feof(fp)&&!ferror(fp)&&pclose(fp)==0&&seen.size()==3361114);
    ifstream in(A+"close_open_leaks.tsv");getline(in,line);
    while(getline(in,line)){
        auto p=Position::from_fen(fields(line).at(6));assert(seen.emplace(p).second);
        offer(p,"continuation");
    }
    assert(seen.size()==3361230);
}
int main(){
    configs();clan=10;
    string line;ifstream qq(B+"exterior.txt");ofstream qout("out/qq.tsv");
    while(getline(qq,line)){auto r=fields(line);offer(Position::from_fen(r.at(2)),"Qq."+r[0]+".d"+r[1]);}
    assert(events.size()==20);
    for(auto& e:events)qout<<e.p.fen4()<<'\t'<<e.m.to_uci()<<'\t'<<e.p.make_move_unchecked(e.m).fen4()<<endl;
    events.clear();clan=5;root.castling=5;
    seedOut.open("out/seeds.tsv");
    build();sweep(true);
    auto a=postPass();seedOut.close();cout<<"post frames "<<post.size()<<endl;cachePost(true);
    for(int t:{0,1}){
        assert(a.n[t]==forwardCount[0][t]+forwardCount[1][t]);
        cout<<"forward "<<t<<" V4 "<<forwardCount[0][t]<<" H "<<forwardCount[1][t]<<" joined "<<a.joined[t]<<endl;
    }
    for(auto& [p,s]:a.rest){
        auto q=s?p.mirror():p;Frame f;assert(extract(q,f)&&lookup(q)==1);
        offer(q,Core(f).extra?"coreH":"coreV");
    }
    assert(events.size()==61508);
    ledger();cout<<"combined "<<events.size()<<" elapsed "<<elapsed()<<endl;
    ofstream sum("out/counts.tsv");
    for(auto &[g,z]:totals)sum<<g<<'\t'<<z[0]<<'\t'<<z[1]<<'\t'<<legal[g][0]<<'\t'<<legal[g][1]<<endl;
    ofstream good("out/joins.tsv"),bad("out/miss.tsv");atomic<int> hits{},miss{};
    parallel(events.size(),[&](int i,int){
        auto& e=events[i];auto p=e.p;assert(p.is_legal(e.m));auto y=p.make_move_unchecked(e.m);
        if(p.turn==BLACK)y=y.mirror();
        assert(y.castling==4&&y.ep_square==NO_SQ);
        Join j;bool ok=j.run(y,2,60)||j.run(y,5,800);
        string line=e.kind+"\t"+p.fen4();
        if(ok){
            Position q=j.base;line+="\t"+q.fen4()+"\t";
            for(auto m:j.path){q=q.make_move_unchecked(m);line+=m.to_uci()+" ";}
            assert(q.state_key()==y.state_key());++hits;
        }else ++miss;
        lock_guard lock(outputMutex);(ok?good:bad)<<line<<'\n';
        if(i%100000==0)cout<<i<<" hits "<<hits<<" miss "<<miss<<" time "<<elapsed()<<endl;
    });
    cout<<"hits "<<hits<<" miss "<<miss<<" time "<<elapsed()<<endl;
}
