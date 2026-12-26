// Independent parent-forest check of the regenerated compressed construction.
// The gap cache is a conjecture here. Require exact reconstruction and
// validate every root, pawn edge, axis edge, and chain termination.
#define TRACE
#include "common.hpp"
#include "post.hpp"
#include "cache.hpp"
map<string,int> games;
U total[3]{},numGaps=0,validFrames=0;
void axisCheck(const Axis& a,Color c,const Position& fixed){
    int target=c==WHITE?E8:G1;
    set<int> unique;
    for(auto& u:a.v){
        assert(unique.insert(enc(0,u.n)+(rid(u.r,c)<<12)).second);
        assert(!(u.m&fixed.occ_all)&&u.m==(u.r|u.n)&&!(u.r&u.n));
        assert(popcount(u.r)==1&&!(u.r&~side(zone(c),c)));
        assert(!(rook_attacks(target,0)&u.r));
        bool check=false;
        for(U v=u.n;v;){
            int s=pop(v);
            check|=abs(s/8-target/8)*abs(s%8-target%8)==2;
        }
        assert(check==u.check);
        for(int i=0;i<u.count;i++){
            auto& v=a.v.at(u.pred[i]);
            assert(popcount(u.m^v.m)==2);
            int from=countr_zero(v.m&~u.m),to=countr_zero(u.m&~v.m);
            int dx=abs(from%8-to%8),dy=abs(from/8-to/8);
            if(u.n==v.n)assert(dx+dy==1);
            else assert(u.r==v.r&&dx*dy==2);
        }
    }
}
void extractPaths(const Frame& f,const Position& fixed,const Axis& w,const Axis& b,const Parents& parents,const vector<Byte>& reached){
    assert(fixed.castling==4&&fixed.ep_square==NO_SQ);
    assert(!fixed.in_check(WHITE)&&!fixed.in_check(BLACK));
    axisCheck(w,WHITE,fixed);axisCheck(b,BLACK,fixed);
    int m=b.v.size();auto& x=w.v;auto& y=b.v;
    vector<Byte> done(reached.size());vector<int> path;vector<uint32_t> missing;
    U count[3]{};
    for(int i=0;i<int(reached.size());i++){
        auto& l=x[i/m];auto& h=y[i%m];
        if(l.check||h.check||(l.m&h.m)){assert(!reached[i]);continue;}
        for(Color t:{WHITE,BLACK}){
            if(!(reached[i]&bit(t))){
                missing.push_back(code(l.r,l.n,h.r,h.n,t));continue;
            }
            int k=i;Color turn=t;
            path.clear();
            while(!(done[k]&bit(turn))){
                assert((reached[k]&bit(turn))&&!(done[k]&bit(2+turn)));
                done[k]|=bit(2+turn);path.push_back(2*k+turn);
                int e=parents[k][turn];
                auto &a=x[k/m],&d=y[k%m];
                if(e<2){
                    Position p=board(fixed,a,d,turn);
                    if(!e)assert(games.at(p.fen4())==3);
                    else{
                        Position q;Frame prev;Move mv;
                        assert(pawnEntry(p,&q,&mv)&&afterHas(q,&prev)&&prev.layer()<f.layer());
                        assert(q.piece_type_at(mv.from)==PAWN&&q.is_legal(mv));
                        assert(q.make_move_unchecked(mv).state_key()==p.state_key());
                    }
                    ++count[e];break;
                }
                auto& u=turn==WHITE?d:a;
                assert(e-2<u.count);
                int j=u.pred[e-2];
                k=turn==WHITE?k-k%m+j:j*m+k%m;
                turn=!turn;++count[2];
            }
            for(int v:path)done[v/2]|=bit(v%2);
        }
        assert((done[i]&3)==reached[i]);
    }
    sort(missing.begin(),missing.end());assert(missing==post.at(f).gaps);
    lock_guard lock(outputMutex);
    for(int i=0;i<3;i++)total[i]+=count[i];
    numGaps+=missing.size();++validFrames;
}
int main(){
    configs();clan=5;cachePost(false);build();
    ifstream in("out/kgames.tsv");string line;
    while(getline(in,line)){
        auto r=fields(line);int bit=stoi(r[0]);
        auto p=Position::startpos();p.turn=Color(bit-1);
        istringstream moves(r[2]);string m;
        while(moves>>m){auto mv=Move::from_uci(m);assert(p.is_legal(mv));p=p.make_move_unchecked(mv);}
        assert(p.fen4()==r[1]);games[r[1]]|=bit;
    }
    assert(games.size()==16);
    for(auto& [layer,g]:jobs){
        vector<Job*> work;
        for(auto j:g)if(!(j->first.flags[0]&8))work.push_back(j);
        parallel(work.size(),[&](int i,int){Audit a;proveFrame(*work[i],a);});
        cout<<layer<<" frames "<<validFrames<<" seeds "<<total[0]<<" pawns "<<total[1]<<" quiet "<<total[2]<<" gaps "<<numGaps<<" elapsed "<<elapsed()<<endl;
    }
    assert(validFrames==post.size()&&total[0]==16);
    cout<<"PASS "<<total[0]+total[1]+total[2]<<" positive nodes"<<endl;
}
