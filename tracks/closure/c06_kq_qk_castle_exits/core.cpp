#include "common.hpp"
#include "post.hpp"
#include "joins.hpp"
// Independent source traversal of the saturated S3 V4 and patch tables.
// Inspect every occupied turn cell, explicitly generate and play all short exits.
// The S3 inverse pass is used only for a separate reconciliation.
struct Tot { U n[2][2][2]{}, legal[2][2]{}, table[2][2]{}; vector<pair<Position,int>> rest; };
void audit(Job& job, Tot& a){
    auto &[f,r]=job;
    Position fixed=f.base();
    assert(fixed.pieces(BLACK,BISHOP)&bit(C8)); // long castle impossible
    Axis w(f,fixed.occ_all,WHITE), b(f,fixed.occ_all,BLACK);
    int g=r.core.extra;
    for(auto &x:w.v)for(auto &y:b.v){
        if((x.m&y.m)||!r.core.contains(x.r|y.r,x.n|y.n))continue;
        for(Color t:{WHITE,BLACK}){
            if(t?y.check:x.check)continue;
            int bits=r.get(x.r,x.n,y.r,y.n,t);
            if(!bits)continue;
            assert(bits==1||bits==2);
            int s=bits-1;
            ++a.n[g][s][t];
            if(t||((fixed.occ_all|x.m|y.m)&(bit(F1)|bit(G1))))continue;
            auto p=board(fixed,x,y,t);
            if(p.is_square_attacked(E1,BLACK)||p.is_square_attacked(F1,BLACK)||p.is_square_attacked(G1,BLACK))continue;
            auto z=p.make_move_unchecked(Move(E1,G1));
            assert(z.castling==8&&z.turn==BLACK&&z.ep_square==NO_SQ&&z.clean_castling_rights()==8);
            assert(!z.in_check(WHITE)&&!z.in_check(BLACK));
            ++a.legal[g][s];
            if(afterHas(z))++a.table[g][s];else a.rest.emplace_back(p,s);
        }
    }
}
int main(){
    configs();root.castling=clan;build();sweep(true);
    seedOut.open("out/seeds.tsv");
    auto inv=postPass();
    seedOut.close();assert(seedOut);
    vector<Job*> v;for(auto& [layer,g]:jobs)for(auto j:g)if(j->second.core.possible)v.push_back(j);
    Tot total[4];
    #pragma omp parallel for num_threads(4) schedule(dynamic)
    for(size_t i=0;i<v.size();++i)audit(*v[i],total[omp_get_thread_num()]);
    ofstream o("out/core.tsv"),sample("out/sample.tsv"),res("out/rest.tsv");
    o<<"cr\tgroup\tW\tB\tuci\tlegal\ttable\trest\n";
    for(int s:{0,1}){
        U count=0,good=0;
        for(int g:{0,1}){
            Pair turn{};U n=0,t=0;
            for(auto& a:total){
                turn[s]+=a.n[g][s][0];turn[1-s]+=a.n[g][s][1];
                n+=a.legal[g][s];t+=a.table[g][s];
            }
            assert(turn==r1[g].v[s]);count+=n;good+=t;
            o<<(s?6:9)<<'\t'<<(g?"patch":"V4")<<'\t'<<turn[0]<<'\t'<<turn[1]<<'\t'<<(s?"e8g8":"e1g1")<<'\t'<<n<<'\t'<<t<<'\t'<<n-t<<endl;
        }
        assert(count==inv.n[s]&&good==inv.joined[s]);
    }
    set<pair<int,string>> check;
    for(auto& [p,s]:inv.rest)assert(check.emplace(s,p.fen4()).second);
    for(auto& a:total)for(auto& [p,s]:a.rest)assert(check.erase({s,p.fen4()}));
    assert(check.empty());
    for(auto& [p,s]:inv.rest)res<<s<<'\t'<<p.fen4()<<'\n';
    for(auto& [p,s]:inv.sample)sample<<s<<'\t'<<p.fen4()<<'\t'<<p.make_move_unchecked(Move(E1,G1)).fen4()<<'\t'<<afterHas(p.make_move_unchecked(Move(E1,G1)))<<'\n';
    res.close();sample.close();o.close();assert(res&&sample&&o);
    cout<<"forward and inverse agree "<<inv.rest.size()<<" residuals "<<elapsed()<<endl;
}
