// S03 mixed-wing adaptation of Phase 3 A01, with both starter bits.
#include "retro.hpp"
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
    return getrusage(RUSAGE_SELF,&usage)==0?usage.ru_maxrss:-1; // Linux
}
struct Count{
    U legal[2]{},dp[2]{},stat[2]{},doubles[2]{};
    void merge(const Count& o){
        for(int i:{0,1}){
            legal[i]+=o.legal[i]; dp[i]+=o.dp[i]; stat[i]+=o.stat[i]; doubles[i]+=o.doubles[i];
        }
    }
};
struct Stats{
    Count total[2][2]; U exits[2][2]{};
    vector<Position> bare;
    U frames=0,cells=0,holes=0,entries_tried=0,tri=0,bridges=0,full=0;
    map<string,Walk> paths;
    U singles=0;
    vector<string> rows;
    vector<pair<const Frame*,uint32_t>> rawRoots;
    vector<Position> samples;
};
int dpCount(const Position& fixed,U occ,Color c){
    U paw=fixed.pieces(c,PAWN)&side(BB_RANK_2,c);
    return popcount(step(step(paw,c)&~occ,c)&~occ);
}
string bucket(const Position& q,Move m){
    Position p=q.turn==BLACK?q.mirror():q;
    if(q.turn==BLACK) m=m.mirror();
    PieceType mover=p.piece_type_at(m.from),cap=p.piece_type_at(m.to);
    if(mover!=PAWN){
        if(cap==KNIGHT) return (knight_attacks(E8)&bit(m.to))&&mover==KNIGHT?"X10a+":"L4";
        if(cap==ROOK) return "X10b";
        if(cap==BISHOP) return "X9a";
        return bit(m.to)&side(inner,BLACK)?"X4a":"X10c";
    }
    if(abs(m.to-m.from)==16) return "double";
    if(bit(m.from)&inner){
        U paw=p.pieces(WHITE,PAWN)^bit(m.from);
        bool bcOpen=(paw&(bit(B2)|bit(D2)))!=(bit(B2)|bit(D2));
        bool bfOpen=(p.pieces(WHITE,BISHOP)&bit(F1))&&(paw&(bit(E2)|bit(G2)))!=(bit(E2)|bit(G2));
        bool qOpen=(p.pieces(WHITE,QUEEN)&bit(D1))&&(paw&(bit(C2)|bit(D2)|bit(E2)))!=(bit(C2)|bit(D2)|bit(E2));
        if(!cap) return bcOpen||bfOpen||qOpen?"L2":"X3a-dead";
        if(m.from==C2&&m.to==B3&&(p.pieces(BLACK,KNIGHT)&bit(A1))&&
           (p.pieces(WHITE,ROOK)&bit(B1))) return "Mech-E";
        return bcOpen||bfOpen||qOpen?"L3":"X3c-dead";
    }
    if(m.from==A2&&cap) return "L5";
    if(m.from==B3&&m.to==C4) return "X6d";
    if(m.from==A3||m.from==F3||m.from==H3) return cap?"X6a":"L1";
    return cap?"X6c":"X6b";
}
struct Cell{
    Byte goal[2]{},got[2]{};
    Byte tried=0,cycle=0;
};
Position root=Position::startpos();
template<bool corePass> void solve(Job& job,Stats& stats){
    auto &[f,rec]=job;
    const Core& core=rec.core;

    Position fixed=f.base();
    Axis a(f,fixed.occ_all,WHITE),b(f,fixed.occ_all,BLACK);
    auto &w=a.v,&z=b.v;
    int n=int(w.size()),m=int(z.size());
    assert(U(n)*m<bit(31));
    vector<Cell> table(n*m);
    vector<pair<int,Color>> usedDouble;

    ++stats.frames; stats.cells+=U(n)*m;
    const bool first=f.layer()==0;
    auto init=[&](const Unit& x,const Unit& y,Cell& cell){
        if((x.m&y.m)||core.contains(x.r|y.r,x.n|y.n)!=corePass) return;
        if(!corePass&&(x.doubleCheck||y.doubleCheck)) return;
        int goal=corePass?core.expected(x.r|y.r,x.n|y.n,WHITE):3;
        if(!x.check) cell.goal[0]=goal;
        if(!y.check) cell.goal[1]=corePass?3-goal:3;
        if(first&&x.n==root.pieces(WHITE,KNIGHT)&&y.n==root.pieces(BLACK,KNIGHT)
            &&x.r==bit(wing(WHITE))&&y.r==bit(wing(BLACK)^56)){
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
            U blocked=occ|prev.m;
            for(U pieces=sliders;pieces;){
                int from=pop(pieces);
                PieceType pt=(bit(from)&fixed.occ_all)?fixed.piece_type_at(from):ROOK;
                U stationary=occ&~(bit(from)|(prev.m^u.m));
                U dst=ray(pt,from,blocked)&~(blocked|ray(pt,home(t),stationary));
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
            entries(p,[&](const Position& prev,Move move,int mask,bool fromCore){
                if(!corePass&&(mask&~c.got[t])&&prev.piece_type_at(move.from)==PAWN&&
                   abs(move.to-move.from)==16) usedDouble.emplace_back(i*m+j,Color(t));
                if(!corePass||fromCore) c.got[t]|=mask;
                return c.got[t]==c.goal[t];
            });
        }
        if(!corePass&&probe&&c.goal[0]&&c.goal[1]&&c.got[0]!=c.got[1]){
            for(Color t:{WHITE,BLACK}) if(c.got[t]&~c.got[!t]){
                if(!(c.cycle&bit(t))){
                    c.cycle|=bit(t);
                    if(triangle(board(fixed,x,y,t),stats.paths)){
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
    struct Head{ U occupied; int parent; Byte want; };
    vector<Head> head;
    if(!corePass&&!core.possible&&n>2){
        head.reserve(m);
        for(const auto& y:z)
            head.push_back({y.doubleCheck?~U(0):y.m,y.count?int(y.pred[0]):-1,Byte(y.check?0:3)});
    }
    for(int i=0;i<n;i++){
        auto& x=w[i];
        if(i>=2&&!head.empty()&&x.count&&x.m){
            if(x.doubleCheck) continue;
            auto row=table.data()+i*m;
            auto prev=table.data()+int(x.pred[0])*m;
            Byte want=x.check?0:3;
            for(int j=0;j<m;++j){
                auto& h=head[j];
                if(x.m&h.occupied) continue;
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
        for(int i=0;i<n;i++) for(int j=0;j<m;j++){
            auto &c=table[i*m+j]; const Unit &x=w[i],&y=z[j];

            for(Color t:{WHITE,BLACK}) if(c.got[t]){
                int start=c.got[t]-1;
                auto &s=stats.total[start][core.extra];
                ++s.legal[t];
                if(!start && clan==5 && !(f.flags[t]&8) &&
                   !((x.m|y.m)&side(bit(G1)|bit(F1),t)) &&
                   !((t==WHITE?y.n:x.n)&side(knight_attacks(E1)|knight_attacks(F1)|knight_attacks(G1),t)))
                    ++stats.exits[core.extra][t];
                U checks=(t==WHITE?y.n:x.n)&knight_attacks(home(t));
                if(!checks)s.dp[!t]+=dpCount(fixed,fixed.occ_all|x.m|y.m,t);
                // A double check by knights is unreachable. The sole checker
                // on d3 or f3 can always be taken by the e-pawn.
                else assert(popcount(checks)==1);
                if(!f.n[0]&&!f.n[1])stats.bare.push_back(board(fixed,x,y,t));
            }
        }
    }
    if(holes.empty()) ++stats.full;
    if(!corePass){
        // A hybrid also has exact core misses. Each such cell had one
        // expected bit, so its actual mask was zero. Keep those keys.
        for(auto& key:rec.bad[0]) key<<=2;
        for(auto key:rec.bad[1]) rec.bad[0].push_back(key<<2);
        vector<uint32_t>().swap(rec.bad[1]);
        rec.packed=true;
        rec.bad[0].reserve(rec.bad[0].size()+holes.size());
    }
    for(int k:holes){
        auto &c=table[k]; auto &x=w[k/m],&y=z[k%m];
        for(Color t:{WHITE,BLACK}) if(c.goal[t]!=c.got[t]){
            auto id=code(x.r,x.n,y.r,y.n,t);
            assert(id<(1u<<30));
            if(corePass){
                assert(c.got[t]==0);
                rec.bad[c.goal[t]-1].push_back(id); ++stats.holes;
            }else{
                rec.bad[0].push_back((id<<2)|c.got[t]);
                stats.holes+=2-popcount(c.got[t]);
                if(c.got[t]==1||c.got[t]==2) ++stats.singles;
            }
        }
    }
    for(auto [k,t]:usedDouble){
        int i=k/m,j=k%m,available=(table[k].cycle>>(4+2*t))&3;
        const Unit &u=t==BLACK?w[i]:z[j];
        for(int l=0;l<u.count;l++){
            int idx=t==BLACK?int(u.pred[l])*m+j:i*m+int(u.pred[l]);
            available|=table[idx].got[!t];
            if(available==3) break;
        }
        if(available==3) continue;
        Position y=board(fixed,w[i],z[j],t);
        // A non-double irreversible entry also certifies a raw '-' arrival.
        entries(y,[&](const Position& q,Move move,int mask,bool){
            if(q.piece_type_at(move.from)!=PAWN||abs(move.to-move.from)!=16) available|=mask;
            return available==3;
        });
        if(available==3) continue;
        uint32_t key=code(w[i].r,w[i].n,z[j].r,z[j].n,t);
        stats.rawRoots.emplace_back(&f,key);
    }
    for(auto& v:rec.bad) sort(v.begin(),v.end());
    rec.fringe=!corePass;
    rec.done=true;
}
