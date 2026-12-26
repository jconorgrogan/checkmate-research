#include "retro.hpp"
#include "king.hpp"
#ifdef NDEBUG
#error This audit needs active assertions
#endif
#include <chrono>
#include <cstdio>
#include <sys/resource.h>
using Clock=chrono::steady_clock;
auto epoch=Clock::now();
double elapsed(){return chrono::duration<double>(Clock::now()-epoch).count();}
long peakKiB(){
    struct rusage usage{};
    if(getrusage(RUSAGE_SELF,&usage))return -1;
#ifdef __APPLE__
    return usage.ru_maxrss/1024;
#else
    return usage.ru_maxrss;
#endif
}
struct Counts{
    U core[2][2][2]{},castles[2]{},easy[2]{},mates[2]{},dp[2][2]{};
};
struct CastleCase{const Frame* frame;uint32_t key;int s;};
ofstream vampires;
void dumpMate(const Position& p,int s,int depth){
    #pragma omp critical(mates)
    {
        auto actual=s?p.mirror():p;
        cerr<<"MATE cr "<<(s?4:1)<<" depth "<<depth<<" "<<actual.fen4()<<endl;
        vampires<<(s?4:1)<<'\t'<<depth<<'\t'<<actual.fen4()<<endl;
    }
}
struct Stats:Counts{
    Position sample[2];
    map<string,Walk> paths;
    vector<CastleCase> hard;
    U frames=0,cells=0,holes=0,entries_tried=0,tri=0,bridges=0,full=0,singles=0;
};
constexpr U corridor=bit(F1)|bit(G1);
U danger,cornerThreat;
struct Cell{
    Byte goal[2]{},got[2]{};
    Byte tried=0,cycle=0;
};
static Position root=[](){auto p=Position::startpos();p.castling=1;return p;}();
template<bool corePass> void solve(Job& job,Stats& stats){
    const auto& f=job.first;auto& rec=job.second;
    const Core& core=rec.core;
    Position fixed=f.base();
    Axis a(f,fixed.occ_all,WHITE),b(f,fixed.occ_all,BLACK);
    auto &w=a.v,&z=b.v;
    int n=int(w.size()),m=int(z.size());
    assert(U(n)*m<bit(31));
    vector<Cell> table(n*m);

    ++stats.frames; stats.cells+=U(n)*m;
    const bool first=f.layer()==0;
    auto init=[&](const Unit& x,const Unit& y,Cell& cell){
        if((x.m&y.m)||core.contains(x.r|y.r,x.n|y.n)!=corePass) return;
        int k=1<<(y.king==D8);
        if((x.doubleCheck&k)||y.doubleCheck)return;
        int goal=corePass?core.expected(x.r|y.r,x.n|y.n,WHITE,y.king):3;
        if(!(x.check&k)) cell.goal[0]=goal;
        if(!y.check) cell.goal[1]=corePass?3-goal:3;
        if(first&&x.n==root.pieces(WHITE,KNIGHT)&&y.n==root.pieces(BLACK,KNIGHT)
            &&x.r==bit(A1)&&y.r==(bit(A8)|bit(H8))&&y.king==E8){
            cell.got[0]=1; cell.got[1]=2;
        }
    };
    // For an unchecked placement with t to move, reverse a slider of
    // !t out, unmove a quiet t-unit, then put the slider back. Forward
    // path from that table cell is slider, t-unit, slider. The intervening
    // unit moves one rook step or one knight jump. Both slider legs are
    // tested against the union of its two endpoints.
    auto bridge=[&](int i,int j,Cell& c,Color t){
        const auto &x=w[i],&y=z[j],&u=t==WHITE?x:y;
        Color s=!t;
        U occ=fixed.occ_all|x.m|y.m;
        U sliders=(fixed.pieces(s,BISHOP)|fixed.pieces(s,QUEEN))|(s==WHITE?x.r:y.r);
        if(!u.count||!sliders) return;
        for(int k=0;k<u.count;++k){
            int a=t==WHITE?u.pred[k]:i,b=t==BLACK?u.pred[k]:j;
            int fresh=table[a*m+b].got[s]&~c.got[t];
            if(!fresh) continue;
            const auto& prev=t==WHITE?w[a]:z[b];
            if(prev.n&knight_attacks(s==WHITE?E1:y.king))continue;
            if(t==BLACK&&prev.king!=y.king)continue;
            U blocked=occ|prev.m;
            for(U pieces=sliders;pieces;){
                int from=pop(pieces);
                PieceType pt=(bit(from)&fixed.occ_all)?fixed.piece_type_at(from):ROOK;
                U stationary=occ&~(bit(from)|(prev.m^u.m));
                U dst=ray(pt,from,blocked)&~(blocked|ray(pt,t==WHITE?E1:y.king,stationary));
                if(!dst) continue;
                if(!stats.paths.contains("bridge")){
                    int to=countr_zero(dst);
                    Move middle(countr_zero(prev.m&~u.m),countr_zero(u.m&~prev.m));
                    sampleWalk(stats.paths,"bridge",board(fixed,w[a],z[b],s),
                               {{from,to},middle,{to,from}},board(fixed,x,y,t));
                }
                c.got[t]|=fresh;
                c.cycle|=fresh<<(4+2*t); // non-double arrival
                ++stats.bridges;
                break;
            }
            if(c.got[t]==3) return;
        }
    };
    // Monotone closure. Empty or incompatible configurations have no goals
    // and never transmit reach. Only a non-checking origin is a quiet parent.
    int kingRow=-1;
    auto improve=[&](int i,int j,Cell& c,bool probe,bool detour=false){
        const Unit &x=w[i],&y=z[j];
        for(int t:{0,1}){
            if(c.got[t]==c.goal[t]) continue;
            const Unit &u=t?x:y;
            for(int k=0;k<u.count;++k){
                int idx=t?int(u.pred[k])*m+j:i*m+int(u.pred[k]);
                c.got[t]|=table[idx].got[1-t];
                if(c.got[t]==c.goal[t]) break;
            }
            if(detour&&c.got[t]!=c.goal[t]&&c.goal[!t]) bridge(i,j,c,Color(t));
            if(!probe||c.got[t]==c.goal[t]||(c.tried&bit(t))) continue;
            c.tried|=bit(t); ++stats.entries_tried;
            Position p=board(fixed,x,y,Color(t));
            entries(p,[&](const Position&,Move,int mask,bool fromCore){
                if(!corePass||fromCore) c.got[t]|=mask;
                return c.got[t]==c.goal[t];
            });
        }
        if(!corePass&&probe&&c.goal[0]&&c.goal[1]&&c.got[0]!=c.got[1]){
            for(Color t:{WHITE,BLACK}) if(c.got[t]&~c.got[!t]){
                if(!(c.cycle&bit(t))){
                    c.cycle|=bit(t);
                    auto p=board(fixed,x,y,t);
                    bool ok=triangle(p,stats.paths);
                    if(!ok&&!(f.p[BLACK]&bit(F7))&&kingRow!=i){
                        kingRow=i;
                        ok=kingWalk(p,stats.paths);
                    }
                    if(ok){
                        c.cycle|=bit(2+t); ++stats.tri;
                    }
                }
                if(c.cycle&bit(2+t)){
                    c.got[!t]|=c.got[t];
                    c.cycle|=c.got[t]<<(4+2*int(!t));
                }
            }
        }
        assert(!(c.got[0]&~c.goal[0])&&!(c.got[1]&~c.goal[1]));
    };
    auto missing=[](const Cell& c){return c.got[0]!=c.goal[0]||c.got[1]!=c.goal[1];};
    // Warm the first two rows together to let either side shuttle while
    // the other reaches successive vertices of its one-colour BFS tree.
    auto sweep=[&](int i,int j,bool probe){
        Cell& c=table[i*m+j];
        if(missing(c)) improve(i,j,c,probe);
    };
    for(int i=0;i<min(n,2);++i) for(int j=0;j<m;++j) init(w[i],z[j],table[i*m+j]);
    for(int j=0;j<m;j++) for(int rep=0;rep<2;rep++) for(int i=0;i<min(n,2);i++)
        sweep(i,j,true);
    vector<int> holes;
    // The hot exterior sweep only needs occupancy, check state and the
    // first predecessor. Keep the full adjacency lists off this path.
    struct Head{ U occupied; int parent; Byte want,k; };
    vector<Head> head;
    if(!corePass&&!core.possible&&n>2){
        head.reserve(m);
        for(const auto& y:z)
            head.push_back({y.doubleCheck?~U(0):y.m,y.count?int(y.pred[0]):-1,Byte(y.check?0:3),Byte(1<<(y.king==D8))});
    }
    for(int i=0;i<n;i++){
        auto& x=w[i];
        if(i>=2&&!head.empty()&&x.count&&x.m){

            auto row=table.data()+i*m;
            auto prev=table.data()+int(x.pred[0])*m;

            for(int j=0;j<m;++j){
                auto& h=head[j];
                if((x.m&h.occupied)||(x.doubleCheck&h.k))continue;
                Byte want=(x.check&h.k)?0:3;
                auto& c=row[j];
                c.goal[0]=want; c.goal[1]=h.want;
                c.got[0]=(h.parent<0?0:row[h.parent].got[1])&want;
                c.got[1]=prev[j].got[0]&h.want;
                if(!missing(c)) continue;
                improve(i,j,c,j<2||((i+j)&63)==0);
                if(missing(c)) holes.push_back(i*m+j);
            }
            continue;
        }
        for(int j=0;j<m;j++){
            Cell &c=table[i*m+j];
            if(i>=2) init(w[i],z[j],c);
            if(!missing(c)) continue;
            if(w[i].count&&z[j].count&&
               table[i*m+z[j].pred[0]].got[1]==c.goal[0]&&
               table[int(w[i].pred[0])*m+j].got[0]==c.goal[1]){
                c.got[0]=c.goal[0]; c.got[1]=c.goal[1]; continue;
            }
            improve(i,j,c,i<2||j<2||((i+j)&63)==0);
            if(missing(c)) holes.push_back(i*m+j);
        }
    }
    for(auto it=holes.rbegin();it!=holes.rend();++it){
        int k=*it; improve(k/m,k%m,table[k],false);
    }
    // First pass over the residue tests every remaining irreversible
    // entrance. Iterate the quiet graph until no new starter bit appears.
    bool changed=true;
    while(changed){
        changed=false; size_t h=0;
        for(int k:holes){
            auto &c=table[k];
            int before=c.got[0]+c.got[1];
            improve(k/m,k%m,c,true,!corePass);
            if(c.got[0]+c.got[1]!=before) changed=true;
            if(missing(c)) holes[h++]=k;
        }
        holes.resize(h);
        if(!corePass&&!changed) for(int k:holes){
            auto& c=table[k];
            if(!c.goal[0]||!c.goal[1]) continue;
            for(Color t:{WHITE,BLACK}){
                if(!c.got[t]||c.got[t]==3||(c.tried&bit(2+t))) continue;
                c.tried|=bit(2+t);
                int old=c.got[t];
                c.got[t]=entryBridge(board(fixed,w[k/m],z[k%m],t),old,stats.paths);
                if(c.got[t]==3){
                    c.cycle|=(3^old)<<(4+2*t);
                    changed=true; ++stats.bridges;
                }
            }
        }
    }
    if(corePass){
        U homeP[2]={f.p[0]&BB_RANK_2,f.p[1]&BB_RANK_7};
        for(int i=0;i<n;i++)for(int j=0;j<m;j++){
            const Cell& c=table[i*m+j];const Unit& x=w[i];const Unit& y=z[j];
            U occ=fixed.occ_all|x.m|y.m;
            for(Color t:{WHITE,BLACK})if(c.got[t]){
                int s=c.got[t]-1; assert(s<2);
                ++stats.core[s][core.extra][int(t)^s];
                bool check=t==WHITE?bool(y.check):bool(x.check&(1<<(y.king==D8)));
                if(check){
                    // A king check from a knight is escapable whenever a quiet
                    // king step exists, or the checker can be captured.
                    int checker=countr_zero((t==WHITE?y.n:x.n)&knight_attacks(t==WHITE?E1:y.king));
                    if((pawn_attacks(!t,checker)&f.p[t])||(knight_attacks(checker)&(t==WHITE?x.n:y.n)))continue;
                    Position p=board(fixed,x,y,t);
                    if(p.is_checkmate()){
                        ++stats.mates[s];
                        dumpMate(p,s,-1);
                    }
                }else{
                    stats.dp[s][int(!t)^s]+=popcount(step(step(homeP[t],t)&~occ,t)&~occ);
                    if(t==WHITE&&!(occ&corridor)&&!(y.n&danger)){
                        ++stats.castles[s];
                        // A BTM opposite-starter source can play six black
                        // waits around castling and a five-step K/R circuit.
                        bool cheap=false;
                        if(c.got[BLACK]==2-s&&!(y.n&cornerThreat)){
                            U free=~occ;
                            cheap=((y.r&bit(A8))?(free&(bit(B8)|bit(A7))):(free&bit(A8)))||
                                  ((y.r&bit(H8))?(free&(bit(G8)|bit(H7))):(free&bit(H8)));
                            if(!cheap)for(U q=y.n;q;){
                                if(knight_attacks(pop(q))&free&~(danger|cornerThreat|bit(E1)|corridor|bit(H1))){
                                    cheap=true;break;
                                }
                            }
                        }
                        if(cheap){++stats.easy[s];if(!stats.sample[s].castling)stats.sample[s]=board(fixed,x,y,t);}
                        else stats.hard.push_back({&f,code(x.r,x.n,y.r,y.n,t,y.king),s});
                    }
                }
            }
        }
    }
    if(holes.empty()) ++stats.full;
    size_t needed=rec.bad.size();
    for(int k:holes)for(int t:{0,1})needed+=table[k].goal[t]!=table[k].got[t];
    rec.bad.reserve(needed);
    for(int k:holes){
        auto &c=table[k]; auto &x=w[k/m],&y=z[k%m];
        for(Color t:{WHITE,BLACK}) if(c.goal[t]!=c.got[t]){
            U id=code(x.r,x.n,y.r,y.n,t,y.king);
            if(corePass)assert(!c.got[t]);
            rec.bad.push_back((id<<2)|c.got[t]);
            ++stats.holes;if(c.got[t])++stats.singles;
        }
    }
    sort(rec.bad.begin(),rec.bad.end());
    rec.fringe=!corePass;rec.done=true;
}
#include "castles.hpp"
#include "plan.hpp"
#include "driver.hpp"
