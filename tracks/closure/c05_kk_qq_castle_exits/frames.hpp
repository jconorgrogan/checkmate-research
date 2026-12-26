// S03 mixed-wing adaptation of Phase 3 A01, with both starter bits.
#pragma once
#include "clean_chess.hpp"
#include "parallel.hpp"
#include <iostream>
#include <map>
#include <set>
#include <deque>
#include <unordered_set>
#include <numeric>
#include <tuple>
#include <cstdlib>
using namespace clean_chess;
using namespace std;
using U=uint64_t;
using Byte=uint8_t;
constexpr U bit(int s){return U(1)<<s;}
int pop(U &m){int s=countr_zero(m); m&=m-1; return s;}
constexpr int flip(Color c){return c==WHITE?0:56;}
constexpr U inner=bit(B2)|bit(C2)|bit(D2)|bit(E2)|bit(G2);
constexpr U shifts=bit(B1)|bit(A2)|bit(G1)|bit(H2)|bit(B8)|bit(A7)|bit(G8)|bit(H7);
int clan=9;
bool longSide(Color c){return clan&(2<<(2*c));}
int anchor(Color c){return longSide(c)?A1:H1;}
int wing(Color c){return longSide(c)?H1:A1;}
int locked(Color c){return anchor(c)^flip(c);}
int rid(U r, Color c){if(!r)return 0; int s=countr_zero(r)^flip(c);return s>=8?2:s^wing(c);}
U guard(U seal){return ((seal&~(bit(H8)|bit(H1)))<<1)|((seal&(bit(H8)|bit(H1)))>>1);}
constexpr U centers=0x00003c3c3c3c0000ULL;
U zone(Color c){return longSide(c)?bit(H1)|bit(G1)|bit(H2):bit(A1)|bit(B1)|bit(A2);}
constexpr int home(Color c){return c==WHITE?E1:E8;}
constexpr U side(U a,Color c){return c==WHITE?a:__builtin_bswap64(a);}
U step(U a,Color c){return c==WHITE?a<<8:a>>8;}
U mobile(const Position &p,Color c){
    return p.pieces(c,KNIGHT)|(p.pieces(c,ROOK)&~bit(locked(c)));
}
int phase(U m){return popcount(m&BB_LIGHT_SQUARES)&1;}
struct PawnCfg {int a,f,h,k; bool extra;};
map<U,PawnCfg> cfg;
void configs(){
    // Generate pure diagonal paths by displacement, never a return to origin.
    for(int a:{int(A2),int(A3),int(B3),int(C4)})
    for(int f:{int(F2),int(F3),int(E3),int(G3),int(D4),int(H4)})
    for(int h:{int(H2),int(H3),int(G3),int(F4)}){
        int k=sq_file(a)+abs(sq_file(f)-5)+7-sq_file(h);
        if(k>2||f==h) continue;
        auto it=cfg.emplace(inner|bit(a)|bit(f)|bit(h),PawnCfg{a,f,h,k,f==H4});
        assert(it.second);
    }
    assert(cfg.size()==48);
}
struct Frame {
    U p[2]{};
    // bit 0=mobile rook, 1=c-bishop, 2=queen, 3=f-bishop
    Byte flags[2]{}, n[2]{};
    bool operator==(const Frame&)const=default;
    int size()const{
        return 4+popcount(p[0])+popcount(p[1])+popcount(flags[0])+popcount(flags[1])+n[0]+n[1];
    }
    int layer()const{
        int h=0;
        for(Color c:{WHITE,BLACK}) for(U t=side(p[c],c);t;) h+=sq_rank(pop(t))-1;
        return 128*(32-size())+h;
    }
    Position base()const{
        Position q;
        q.castling=clan;
        for(Color c:{WHITE,BLACK}){
            int x=flip(c);
            q.put_piece(E1^x,c,KING); q.put_piece(locked(c),c,ROOK);
            for(U t=p[c];t;) q.put_piece(pop(t),c,PAWN);
            if(flags[c]&2) q.put_piece(C1^x,c,BISHOP);
            if(flags[c]&4) q.put_piece(D1^x,c,QUEEN);
            if(flags[c]&8) q.put_piece(F1^x,c,BISHOP);
        }
        return q;
    }
};
struct FH {
    size_t operator()(const Frame& f)const{
        U a=f.p[0]*0xd6e8feb86659fd93ULL+f.p[1]*0x9e3779b97f4a7c15ULL;
        a^=U(f.flags[0]+16*f.flags[1]+256*f.n[0]+1024*f.n[1])*0x94d049bb133111ebULL;
        return a^(a>>31);
    }
};
bool extract(const Position& p,Frame& f){
    if(p.castling!=clan||p.ep_square!=NO_SQ) return false;
    for(Color c:{WHITE,BLACK}){
        int x=flip(c);
        U r=side(p.pieces(c,ROOK),c),b=side(p.pieces(c,BISHOP),c),q=side(p.pieces(c,QUEEN),c);
        if(p.pieces(c,KING)!=bit(E1^x)||!(r&bit(anchor(c)))||(r&~(zone(c)|bit(anchor(c))))||
           popcount(r)>2||(b&~(bit(C1)|bit(F1)))||(q&~bit(D1))) return false;
        f.p[c]=p.pieces(c,PAWN);
        f.flags[c]=int(bool(r&zone(c)))+2*int(bool(b&bit(C1)))+4*int(bool(q))+8*int(bool(b&bit(F1)));
        f.n[c]=popcount(p.pieces(c,KNIGHT));
        if(f.n[c]>2) return false;
    }
    return true;
}
struct Core {
    bool possible=true,extra=false;
    U seal=0;
    int offset=0;
    explicit Core(const Frame& f){
        for(Color c:{WHITE,BLACK}){
            U paw=side(f.p[c],c);
            auto i=cfg.find(paw);
            if(i==cfg.end()||(f.flags[c]&3)!=3||f.n[!c]+i->second.k!=2){
                possible=false; return;
            }
            auto v=i->second;
            if(longSide(c)){
                if(!(f.flags[c]&8)||(v.h!=H2&&v.h!=H3&&!(v.h==G3&&v.f==F2))){
                    possible=false;return;
                }
                if(v.h==G3) seal|=bit(H1^flip(c));
            }else{
                if(v.a==C4){possible=false;return;}
                if(v.a==B3) seal|=bit(A1^flip(c));
            }
            extra|=i->second.extra;
            offset^=popcount(paw&BB_RANK_3)&1;
            // Correction is XOR, including occupied rank-3 squares.
            offset^=popcount(paw&(c==WHITE?bit(B3):bit(E3)|bit(G3)))&1;
        }
    }
    bool contains(U rooks,U knights)const{
        return possible&&(knights&seal)==seal&&(rooks&guard(seal))==guard(seal);
    }
    int expected(U r,U n,Color t)const{
        return contains(r,n)?1<<(offset^phase(n)^(popcount(r&shifts)&1)^int(t)):3;
    }
};
void put(Position& p,Color c,U r,U n){
    if(r) p.put_piece(countr_zero(r),c,ROOK);
    while(n) p.put_piece(pop(n),c,KNIGHT);
}
// Non-pawn material is bounded in the envelope. A key has the two
// unordered pairs of knights and each wing rook, plus side to move.
int enc(U r,U n){
    int a=n?pop(n):0,b=n?pop(n):0;
    return a|(b<<6)|((r?countr_zero(r):0)<<12);
}
uint32_t code(U wr,U wn,U br,U bn,Color c){
    // Rook squares encoded by file or rank (A,B,A2 / A8,B8,A7).
    auto id=[](U r,U n,Color s){
        return (enc(0,n)&4095)|(rid(r,s)<<12);
    };
    return uint32_t(id(wr,wn,WHITE))|(uint32_t(id(br,bn,BLACK))<<16)|(uint32_t(c)<<15);
}
struct Record {
    Core core;
    bool done=false, fringe=false;
    Byte direct=0;
    bool packed=false;
    vector<uint32_t> bad[2]; // missing expected starter bit
    explicit Record(const Frame& f):core(f){}
    int get(U wr,U wn,U br,U bn,Color t)const{
        int m=core.expected(wr|br,wn|bn,t);
        auto k=code(wr,wn,br,bn,t);
        if(packed){
            const auto& a=bad[0];
            auto it=lower_bound(a.begin(),a.end(),k<<2);
            return it!=a.end()&&(*it>>2)==k?int(*it&3):m;
        }
        for(int i=0;i<2;i++) if((m&(1<<i))&&binary_search(bad[i].begin(),bad[i].end(),k)) m^=1<<i;
        return m;
    }
};
// Invert code() with counts from the frame. A zero square is not a
// sentinel when a knight stands on a1. The turn bit lies below bit 16.
Position decode(const Frame& f,uint32_t key){
    Position p=f.base();
    p.turn=Color((key>>15)&1);
    for(Color c:{WHITE,BLACK}){
        uint32_t part=(key>>(16*c))&16383;
        int r=part>>12;
        assert(r<3);
        if(f.flags[c]&1) p.put_piece((r==2?8:r)^wing(c)^flip(c),c,ROOK);
        for(int i=0;i<f.n[c];++i) p.put_piece((part>>(6*i))&63,c,KNIGHT);
    }
    return p;
}
unordered_map<Frame,Record,FH> db;
using Job=pair<const Frame,Record>;
map<int,vector<Job*>> jobs;
unordered_map<StateKey,int,StateKeyHash> meet;
int lookup(const Position& p,bool* inside=nullptr){
    if(!p.pieces(KNIGHT)&&popcount(p.pieces(PAWN))==15){
        auto it=meet.find(p.state_key());if(it!=meet.end()){if(inside)*inside=true;return it->second;}
    }
    Frame f;
    if(!extract(p,f)||p.in_check(!p.turn)) return 0;
    auto it=db.find(f);
    if(it==db.end()||!it->second.done) return 0;
    auto &v=it->second;
    U r=p.pieces(ROOK)&~(bit(locked(WHITE))|bit(locked(BLACK)));
    bool core=v.core.contains(r,p.pieces(KNIGHT));
    if(!v.fringe&&!core) return 0;
    if(inside) *inside=core;
    if(!core){
        // Two checking knights cannot both have given check on the last ply.
        if(popcount(p.pieces(!p.turn,KNIGHT)&knight_attacks(home(p.turn)))>1) return 0;
    }
    return v.get(r&p.occ[0],p.pieces(WHITE,KNIGHT),r&p.occ[1],p.pieces(BLACK,KNIGHT),p.turn);
}
bool inCore(const Position& p){
    if(!p.pieces(KNIGHT)&&meet.contains(p.state_key()))return true;
    Frame f;
    return extract(p,f)&&Core(f).contains(p.pieces(ROOK),p.pieces(KNIGHT));
}
void build(){
    auto add=[](Frame f){
        auto [it,ok]=db.try_emplace(f,f);
        if(ok) jobs[f.layer()].push_back(&*it);
    };
    for(auto [wp,w]:cfg) for(auto [bp,b]:cfg){
        if(!longSide(WHITE)&&w.a==C4) continue;
        U black=side(bp,BLACK);
        for(int i=3;i<=15;i+=4) for(int j=3;j<=15;j+=4){
            Frame f{{wp,black},{Byte(i),Byte(j)},{Byte(2-b.k),Byte(2-w.k)}};
            if(!Core(f).possible) continue;
            add(f);continue;
            for(Color c:{WHITE,BLACK}){
                // All possible pawn moves, using a superset of destinations.
                for(U a=f.p[c];a;){
                    int s=pop(a),d=c==WHITE?8:-8;
                    U to=pawn_attacks(c,s)|bit(s+d);
                    if((s^flip(c))/8==1) to|=bit(s+2*d);
                    while(to){
                        int v=pop(to);
                        if((wp|black)&bit(v)) continue;
                        Frame g=f;
                        g.p[c]^=bit(s)|bit(v);
                        if(sq_file(v)!=sq_file(s)){
                            if(!g.n[!c]) continue;
                            --g.n[!c];
                        }
                        add(g);
                    }
                }
                // R or N takes N. N may take the unprotected rook, c bishop or pawn.
                if(f.n[!c]){Frame g=f; --g.n[!c]; add(g);}
                // Auxiliary entrances to two-capture returns to the original
                // file. Both opposing knights may have died off the pawn path.
                if(f.n[!c]==2){Frame g=f; g.n[!c]=0; add(g);}
                if(!f.n[c]) continue;
                for(int mask:{1,2,8}){Frame g=f; if(g.flags[!c]&mask){g.flags[!c]^=mask; add(g);}}
                for(U a=f.p[!c];a;){Frame g=f; g.p[!c]^=bit(pop(a)); add(g);}
            }
        }
    }
}
struct Unit{
    U r=0,n=0,m=0;
    bool check=false;
    int count=0;
    uint16_t pred[20]{};
    bool doubleCheck=false;
};
struct Axis {
    vector<Unit> v;
    Axis(const Frame& f,U occ,Color c,bool post=false){
        // Read only keys written by this invocation. Every neighbour below
        // is generated in add(), and link() checks the full unit.
        static thread_local array<uint16_t,65536> index{};
        U choices=(f.flags[c]&1)?side(zone(c),c)&~occ:0;
        do{
            U r=choices?bit(pop(choices)):0;
            auto add=[&](U n){
                assert(v.size()<65535);
                int key=enc(0,n)|(rid(r,c)<<12);
                index[key]=int(v.size());
                v.push_back({r,n,r|n,bool(n&knight_attacks(post&&c==BLACK?G1:home(!c)))});
                v.back().doubleCheck=popcount(n&knight_attacks(post&&c==BLACK?G1:home(!c)))>1;
            };
            if(!f.n[c]) add(0);
            else for(U t=~(occ|r);t;){
                int a=pop(t);
                if(f.n[c]==1) add(bit(a));
                else for(U l=t;l;) add(bit(a)|bit(pop(l)));
            }
        }while(choices);
        int start=0,best=-1000;
        for(int i=0;i<int(v.size());++i){
            auto &u=v[i];
            auto link=[&](U r,U n){
                int j=index[enc(0,n)|(rid(r,c)<<12)];
                assert(j<int(v.size())&&v[j].r==r&&v[j].n==n);
                if(!v[j].check){
                    assert(u.count<20);
                    u.pred[u.count++]=uint16_t(j);
                }
            };
            U empty=~(occ|u.m);
            for(U a=u.n;a;){
                int s=pop(a);
                for(U t=knight_attacks(s)&empty;t;) link(u.r,u.n^bit(s)^bit(pop(t)));
            }
            if(u.r) for(U t=rook_attacks(countr_zero(u.r),occ|u.m)&empty&side(zone(c),c);t;) link(bit(pop(t)),u.n);
            int score=100*popcount(u.n&side(bit(C4)|bit(F4),c))+20*popcount(u.n&centers)+u.count+int(bool(u.r&bit(wing(c)^flip(c))))-500*int(u.check);
            if(score>best){start=i;best=score;}
        }
        // BFS order makes most predecessors available on the first sweep.
        vector<int> order,rank(v.size(),-1);
        auto visit=[&](int i){if(rank[i]<0){rank[i]=int(order.size());order.push_back(i);}};
        visit(start);
        for(size_t h=0;h<order.size();++h){
            auto &u=v[order[h]];
            for(int j=0;j<u.count;j++) if(v[u.pred[j]].n==u.n) visit(u.pred[j]);
            for(int j=0;j<u.count;j++) visit(u.pred[j]);
        }
        for(int i=0;i<int(v.size());++i) visit(i);
        auto old=std::move(v);
        v.clear(); v.reserve(old.size());
        for(int i:order){
            Unit u=old[i];
            for(int j=0;j<u.count;j++) u.pred[j]=uint16_t(rank[u.pred[j]]);
            sort(u.pred,u.pred+u.count);
            v.push_back(u);
        }
    }
};
Position board(const Position& fixed,const Unit& w,const Unit& b,Color c){
    Position p=fixed;
    put(p,WHITE,w.r,w.n); put(p,BLACK,b.r,b.n);
    p.turn=c; return p;
}
