#pragma once
#include <climits>
#include "clean_chess.hpp"
#include <omp.h>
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
constexpr U shifts=bit(B1)|bit(A2)|bit(B8)|bit(A7)|bit(G8)|bit(H7);
constexpr U centers=0x00003c3c3c3c0000ULL;
constexpr U zone=bit(A1)|bit(B1)|bit(A2);
constexpr U rightWing=bit(H8)|bit(G8)|bit(H7);
constexpr U leftWing=bit(A8)|bit(B8)|bit(A7);
constexpr int home(Color c){return c==WHITE?E1:E8;}
constexpr U side(U a,Color c){return c==WHITE?a:__builtin_bswap64(a);}
U step(U a,Color c){return c==WHITE?a<<8:a>>8;}
U mobile(const Position &p,Color c){
    return p.pieces(c,KNIGHT)|(p.pieces(c,ROOK)&~bit(H1));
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
    // bit 0=a-rook, 1=c-bishop, 2=queen, 3=f-bishop
    Byte flags[2]{}, n[2]{};
    bool operator==(const Frame&)const=default;
    int size()const{
        return 3+popcount(p[0])+popcount(p[1])+popcount(flags[0])+popcount(flags[1])+n[0]+n[1];
    }
    int layer()const{
        int h=0;
        for(Color c:{WHITE,BLACK}) for(U t=side(p[c],c);t;) h+=sq_rank(pop(t))-1;
        return 128*(32-size())+h;
    }
    Position base()const{
        Position q;
        q.castling=1;
        for(Color c:{WHITE,BLACK}){
            int x=flip(c);
            if(c==WHITE){q.put_piece(E1,c,KING); q.put_piece(H1,c,ROOK);}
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
    if(p.castling!=1||p.ep_square!=NO_SQ||p.king_square(WHITE)!=E1||
       !(p.pieces(BLACK,KING)&(bit(D8)|bit(E8)))) return false;
    for(Color c:{WHITE,BLACK}){
        U r=side(p.pieces(c,ROOK),c),b=side(p.pieces(c,BISHOP),c),q=side(p.pieces(c,QUEEN),c);
        U h=bit(H1)|bit(G1)|bit(H2);
        if((r&~(zone|h))||popcount(r&zone)>1||popcount(r&h)>1||
           (c==WHITE&&!(r&bit(H1)))||(b&~(bit(C1)|bit(F1)))||(q&~bit(D1))) return false;
        f.p[c]=p.pieces(c,PAWN);
        f.flags[c]=int(bool(r&zone))+2*int(bool(b&bit(C1)))+4*int(bool(q))+8*int(bool(b&bit(F1)));
        if(c==BLACK&&(r&h)) f.flags[c]|=16;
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
            if(i==cfg.end()||(f.flags[c]&3)!=3||f.n[!c]+i->second.k!=2||i->second.a==C4){
                possible=false; return;
            }
            if(c==BLACK){
                if((f.flags[c]&24)!=24||i->second.f!=F2||i->second.h==F4){possible=false;return;}
                if(i->second.h==G3) seal|=bit(H8);
            }
            if(i->second.a==B3) seal|=bit(A1^flip(c));
            extra|=i->second.extra;
            offset^=popcount(paw&BB_RANK_3)&1;
            // Correction is XOR, including occupied rank-3 squares.
            offset^=popcount(paw&(c==WHITE?bit(B3):bit(E3)|bit(G3)))&1;
        }
    }
    bool contains(U rooks,U knights)const{
        U lock=((seal&~bit(H8))<<1)|((seal&bit(H8))>>1);
        return possible&&(knights&seal)==seal&&(rooks&lock)==lock;
    }
    int expected(U r,U n,Color t,int king)const{
        return contains(r,n)?1<<(offset^(king==D8)^phase(n)^(popcount(r&shifts)&1)^int(t)):3;
    }
};
// Encode two independent unlabelled knight pairs, three wing indices,
// black king square and turn. Counts and rook presence belong to the frame.
int pairId(U n){int a=n?pop(n):0; return a|(n?pop(n)<<6:0);}
int rid(U r){return !r?0:(r&(bit(A2)|bit(A7)|bit(H7)))?2:
                         (r&(bit(B1)|bit(B8)|bit(G8)))?1:0;}
uint32_t code(U wr,U wn,U br,U bn,Color c,int k){
    return uint32_t(pairId(wn))|(uint32_t(pairId(bn))<<12)|
        (uint32_t(rid(wr))<<24)|(uint32_t(rid(br&leftWing))<<26)|
        (uint32_t(rid(br&rightWing))<<28)|(uint32_t(k==D8)<<30)|(uint32_t(c)<<31);
}
struct Record{
    Core core;
    bool done=false,fringe=false;
    vector<U> bad;
    explicit Record(const Frame& f):core(f){}
    int get(U wr,U wn,U br,U bn,Color t,int k)const{
        U id=code(wr,wn,br,bn,t,k);
        auto it=lower_bound(bad.begin(),bad.end(),id<<2);
        return it!=bad.end()&&(*it>>2)==id?int(*it&3):core.expected(wr|br,wn|bn,t,k);
    }
};
Position decode(const Frame& f,uint32_t key){
    Position p=f.base();p.turn=Color(key>>31);
    p.put_piece((key>>30)&1?D8:E8,BLACK,KING);
    for(Color c:{WHITE,BLACK}){
        if(f.flags[c]&1){
            int j=(key>>(24+2*c))&3;
            p.put_piece((j==2?8:j)^flip(c),c,ROOK);
        }
        for(int i=0;i<f.n[c];++i)p.put_piece((key>>(12*c+6*i))&63,c,KNIGHT);
    }
    if(f.flags[1]&16){
        int j=(key>>28)&3;
        p.put_piece(j==2?H7:j?G8:H8,BLACK,ROOK);
    }
    return p;
}
unordered_map<Frame,Record,FH> db;
using Job=pair<const Frame,Record>;
map<int,vector<Job*>> jobs;
bool checking=false;
int lookup(const Position& p,bool* inside=nullptr){
    Frame f;
    if(!extract(p,f)||p.in_check(!p.turn)) return 0;
    auto it=db.find(f);
    if(checking&&it!=db.end()&&!it->second.done){cerr<<"OMITTED "<<p.fen4()<<endl;abort();}
    if(it==db.end()||!it->second.done)return 0;
    const auto& v=it->second;
    U r=p.pieces(ROOK)&~bit(H1);
    bool core=v.core.contains(r,p.pieces(KNIGHT));
    if(!v.fringe&&!core)return 0;
    if(inside)*inside=core;
    if(popcount(p.pieces(!p.turn,KNIGHT)&knight_attacks(p.king_square(p.turn)))>1)return 0;
    return v.get(r&p.occ[0],p.pieces(WHITE,KNIGHT),r&p.occ[1],p.pieces(BLACK,KNIGHT),p.turn,p.king_square(BLACK));
}
bool inCore(const Position& p){
    Frame f;
    return extract(p,f)&&Core(f).contains(p.pieces(ROOK),p.pieces(KNIGHT));
}
void build(){
    auto add=[](Frame f){
        auto [it,ok]=db.try_emplace(f,f);
        if(ok) jobs[f.layer()].push_back(&*it);
    };
    for(auto [wp,w]:cfg) for(auto [bp,b]:cfg){
        if(w.a==C4||b.a==C4||b.f!=F2||b.h==F4) continue;
        U black=side(bp,BLACK);
        for(int i=3;i<=15;i+=4) for(int j:{27,31}){
            Frame f{{wp,black},{Byte(i),Byte(j)},{Byte(2-b.k),Byte(2-w.k)}};
            add(f);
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
                for(int mask:{1,2,4,8,16}){if(!(mask&f.flags[!c]))continue; Frame g=f; g.flags[!c]^=mask; add(g);}
                for(U a=f.p[!c];a;){Frame g=f; g.p[!c]^=bit(pop(a)); add(g);}
            }
        }
    }
}

struct Unit{
    U r=0,n=0,m=0;
    int king=E1;
    Byte check=0,doubleCheck=0;
    int count=0;
    uint16_t pred[24]{};
};
struct Axis {
    vector<Unit> v;
    Axis(const Frame& f,U occ,Color c){
        static thread_local array<uint16_t,131072> index{};
        auto id=[&](U r,U n,int k){
            return pairId(n)|(rid(r&~rightWing)<<12)|(rid(r&rightWing)<<14)|((k==D8)<<16);
        };
        for(int k:{int(E8),int(D8)}){
            if(c==WHITE&&k==D8)continue;
            if(c==BLACK&&(occ&bit(k)))continue;
            U king=c==BLACK?bit(k):0;
            U L=(f.flags[c]&1)?side(zone,c)&~occ:0;
            do{
                U l=L?bit(pop(L)):0;
                U H=(f.flags[c]&16)?rightWing&~occ:0;
                do{
                    U r=l|(H?bit(pop(H)):0);
                    auto add=[&](U n){
                        assert(v.size()<65535);
                        index[id(r,n,k)]=v.size();
                        Unit u;u.r=r;u.n=n;u.m=r|n|king;u.king=k;
                        for(int j:{0,1}){
                            int cnt=popcount(n&knight_attacks(c==BLACK?E1:j?D8:E8));
                            u.check|=(cnt>0)<<j;u.doubleCheck|=(cnt>1)<<j;
                        }
                        v.push_back(u);
                    };
                    if(!f.n[c])add(0);
                    else for(U t=~(occ|r|king);t;){
                        int a=pop(t);
                        if(f.n[c]==1)add(bit(a));
                        else for(U x=t;x;)add(bit(a)|bit(pop(x)));
                    }
                }while(H);
            }while(L);
        }
        int start=0,best=-1000;
        for(int i=0;i<int(v.size());++i){
            auto &u=v[i];
            auto link=[&](U r,U n,int k){
                int j=index[id(r,n,k)];
                assert(j<int(v.size())&&v[j].r==r&&v[j].n==n&&v[j].king==k);
                assert(u.count<24);
                u.pred[u.count++]=uint16_t(j);
            };
            U empty=~(occ|u.m);
            for(U a=u.n;a;){
                int s=pop(a);
                for(U t=knight_attacks(s)&empty;t;)link(u.r,u.n^bit(s)^bit(pop(t)),u.king);
            }
            for(U a=u.r;a;){
                int s=pop(a);
                U wing=bit(s)&rightWing?rightWing:side(zone,c);
                for(U t=rook_attacks(s,occ|u.m)&empty&wing;t;)link(u.r^bit(s)^bit(pop(t)),u.n,u.king);
            }
            if(c==BLACK&&(empty&bit(u.king==D8?E8:D8)))link(u.r,u.n,u.king==D8?E8:D8);
            int score=100*popcount(u.n&side(bit(C4)|bit(F4),c))+20*popcount(u.n&centers)+u.count+int(bool(u.r&bit(A1^flip(c))))-500*int(bool(u.check));
            if(c==WHITE&&!(f.p[BLACK]&bit(F7)))score+=300*popcount(u.n&(bit(C3)|bit(F3)));
            if(score>best){start=i;best=score;}
        }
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
    Position p=fixed;p.turn=c;p.put_piece(b.king,BLACK,KING);
    for(Color s:{WHITE,BLACK}){
        auto& u=s==WHITE?w:b;
        for(U a=u.r;a;)p.put_piece(pop(a),s,ROOK);
        for(U a=u.n;a;)p.put_piece(pop(a),s,KNIGHT);
    }
    return p;
}
