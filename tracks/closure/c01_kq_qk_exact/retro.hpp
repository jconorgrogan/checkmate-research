// S03 mixed-wing adaptation of Phase 3 A01, with both starter bits.
#pragma once
#include "frames.hpp"
#include <memory>
// Iterate true, irreversible incoming edges in the restricted envelope.
// Both kings and protected rooks are immobile. Home sliders do not move in this
// subgraph, so only a knight can give check. At most one pawn crosses the midline.
template<bool beforeShuttle=false,class F> void entries(const Position& p,F emit){
    Color c=!p.turn,o=p.turn;
    int d=c==WHITE?8:-8;
    U vacant=~p.occ_all,check=p.pieces(c,KNIGHT)&knight_attacks(home(o));
    if(popcount(check)>1) return;
    auto test=[&](int a,int b,PieceType cap){
        Position q=p; q.turn=beforeShuttle?o:c;
        q.put_piece(a,c,p.piece_type_at(b)); q.remove_piece(b);
        if(cap!=NONE) q.put_piece(b,o,cap);
        bool core=false;
        int reach=lookup(q,&core);
        return reach&&emit(q,Move(a,b),reach,core);
    };
    bool canN=popcount(p.pieces(o,KNIGHT))<2;
    if(!check){
        U own=side(p.pieces(c,PAWN),c);
        for(U t=side(own&(BB_RANK_3|BB_RANK_4|BB_RANK_5),c);t;){
            int b=pop(t);
            if(vacant&bit(b-d)){
                if(test(b-d,b,NONE)) return;
                if(sq_rank(b^flip(c))==3&&(vacant&bit(b-2*d))&&!(pawn_attacks(c,b-d)&p.pieces(o,PAWN))&&test(b-2*d,b,NONE)) return;
            }
            if(canN) for(U a=pawn_attacks(o,b)&vacant;a;) if(test(pop(a),b,KNIGHT)) return;
        }
        U r=mobile(p,c)&p.pieces(ROOK);
        if(r&&canN){
            int b=countr_zero(r);
            for(U t=rook_attacks(b,p.occ_all)&side(zone(c),c)&vacant;t;) if(test(pop(t),b,KNIGHT)) return;
        }
    }
    for(U t=check?check:p.pieces(c,KNIGHT);t;){
        int b=pop(t),s=b^flip(o);
        for(U a=knight_attacks(b)&vacant&~knight_attacks(home(o));a;){
            int from=pop(a);
            if(canN&&test(from,b,KNIGHT)) return;
            if((s==C1||s==F1)&&test(from,b,BISHOP)) return;
            if(s==D1&&test(from,b,QUEEN)) return;
            if((bit(s)&zone(o))&&test(from,b,ROOK)) return;
            if(s>=8&&s<32&&test(from,b,PAWN)) return;
        }
    }
}
// Conservative constructive paths. Test visibility in the union of the
// blockers at both endpoints. For checks, count only permanent blockers.
// In an envelope position all untouched home sliders and a-rooks are off
// such lines, so temporarily removing these blockers cannot uncover check.
U ray(PieceType pt,int s,U occ){
    return pt==BISHOP?bishop_attacks(s,occ):pt==ROOK?rook_attacks(s,occ):queen_attacks(s,occ);
}
struct Walk{
    string rule;
    Position from;
    vector<Move> path;
    Position to;
};
void sampleWalk(map<string,Walk>& out,const string& kind,Position p,vector<Move> path,Position y){
    if(out.contains(kind)) return;
    out.emplace(kind,Walk{kind,p,path,y});
    for(auto m:path){
        assert(p.is_legal(m)&&(kind=="entry"||!p.is_capture(m)));
        p=p.make_move_unchecked(m);
    }
    assert(p.state_key()==y.state_key()&&p.ep_square==NO_SQ);
}
// Reverse an irreversible middle ply between the two legs of a slider
// shuttle. The earlier-layer query is for the side about to depart.
// Recheck all three moves, including checks, captures and double pushes.
int entryBridge(Position target,int bits,map<string,Walk>& samples){
    Color c=!target.turn;
    U sliders=target.occ[c]&(target.pieces(BISHOP)|target.pieces(QUEEN)|target.pieces(ROOK))
              &~bit(locked(c));
    U open=0;
    for(U x=sliders;x;){
        int a=pop(x);
        if(ray(target.piece_type_at(a),a,target.occ_all)&~target.occ_all) open|=bit(a);
    }
    if(!open) return bits;
    Position flipped=target; flipped.turn=c;
    entries<true>(flipped,[&](const Position& p,Move mid,int mask,bool){
        if(!(mask&~bits)) return false;
        for(U x=open;x;){
            int a=pop(x);
            for(U dest=ray(p.piece_type_at(a),a,p.occ_all)&~(p.occ_all|target.occ_all);dest;){
                int b=pop(dest);
                Move first(a,b),last(b,a);
                if(!p.is_legal(first)) continue;
                Position q=p.make_move_unchecked(first);
                if(!q.is_legal(mid)) continue;
                Position r=q.make_move_unchecked(mid);
                if(!r.is_legal(last)) continue;
                if(r.make_move_unchecked(last).state_key()!=target.state_key()) continue;
                sampleWalk(samples,"entry",p,{first,mid,last},target);
                bits|=mask;
                return bits==3;
            }
        }
        return false;
    });
    return bits;
}
// Slider a-b-z-a or a-b-z-d-b-a. Opponent shuttles between two
// nonchecking squares once or twice. Test the full walk against both
// shuttle endpoints, so neither a rook line nor a bishop line can be cut.
bool triangle(const Position& p,map<string,Walk>& samples){
    Color c=p.turn;
    U sliders=p.pieces(QUEEN)|p.pieces(BISHOP)|p.pieces(ROOK);
    U freeSliders=p.occ[c]&sliders&~bit(locked(c));
    for(U x=freeSliders;x;){
        int a=pop(x); auto pt=p.piece_type_at(a);
        U fixed=p.occ_all^bit(a);
        U to=ray(pt,a,fixed)&~p.occ_all;
        if(!to) continue;
        for(U shuttle=p.occ[!c]&(sliders|p.pieces(KNIGHT))&~bit(locked(!c));shuttle;){
            int u=pop(shuttle);
            auto kind=p.piece_type_at(u);
            U stationary=fixed^bit(u);
            U safe=~(p.occ_all|ray(pt,home(!c),stationary));
            if(!(to&safe)) continue;
            U opts=kind==KNIGHT?knight_attacks(u)&~knight_attacks(home(c)):
                               ray(kind,u,p.occ_all)&~ray(kind,home(c),stationary);
            for(U t=opts&~p.occ_all;t;){
                int v=pop(t);
                U occ=fixed|bit(v);
                // a is empty during the shuttle. Its endpoints and its
                // entire path were clear with the slider still on a.
                U clear=kind==KNIGHT?~U(0):~(ray(kind,u,0)&ray(kind,v,0));
                // For a slider shuttle also forbid every intermediate
                // square on its line (the intersection is conservative).
                U dest=safe&~bit(v)&clear;
                U first=ray(pt,a,occ)&dest;
                for(U bset=first;bset;){
                    int b=pop(bset);
                    U next=ray(pt,b,occ)&dest;
                    int z=-1,d=-1;
                    if(U common=first&next) z=countr_zero(common);
                    else for(U choices=next;choices;){
                        int trial=pop(choices);
                        if(U both=ray(pt,trial,occ)&next){
                            z=trial; d=countr_zero(both); break;
                        }
                    }
                    if(z<0) continue;
                    const string label=d<0?"triangle":"excursion";
                    if(!samples.contains(label)){
                        vector<Move> path={{a,b},{u,v},{b,z},{v,u}};
                        if(d>=0) path.insert(path.end(),{Move(z,d),Move(u,v),Move(d,b),Move(v,u)});
                        path.emplace_back(d<0?z:b,a);
                        Position y=p; y.turn=!c;
                        sampleWalk(samples,label,p,path,y);
                    }
                    return true;
                }
            }
        }
    }
    return false;
}
// Necessary conditions for histories retaining the fixed mask. A survivor on its
// home pawn square never moved. A trapped bishop still in its box cannot
// be a replacement. Neither that bishop nor a similarly boxed queen can
// even be captured by a promoting pawn (both approach squares are full).
struct Budget{
    U paw=0;
    int need=0,dead=0,wall=0,left=0,used=0,same=0,landed=0;
};
// Assign each pawn to a distinct origin within its rank budget. For a
// straight promotion, a same-file opponent survivor from that file must
// have left and returned, spending >=2 captures. Count those detours
// optimistically. The two inequalities relax possible competition for
// the same captures, so passing is not a certificate of reachability.
bool assignPawns(Budget (&b)[2],int c,U paw){
    if(!paw){
        if(!c) return assignPawns(b,1,b[1].paw&~BB_RANK_2);
        for(int t:{0,1}){
            auto &x=b[t],&y=b[1-t];
            int free=255&~(x.used|y.wall);
            int straight=popcount(unsigned(free&~y.same))
                +min(y.left/2,popcount(unsigned(free&y.same)));
            if(x.need>straight+x.left) return false;
            // Exactly one missing pawn origin. To promote it must first
            // reach its seventh rank. Opposing home pawns never moved,
            // and a pawn on d7/f7 checks the fixed king and must die.
            // Without promotion it cannot replace a victim. If every
            // enemy capture is already spent on boxed officers and
            // monotone surviving pawns, one pawn must land within range
            // of this missing origin (also for an EP capture).
            if(popcount(unsigned(x.used))==7){
                int files=255&~x.used;
                for(int i=0;i<x.left&&files!=255;++i)
                    files=255&(files|(files>>1)|(files<<1));
                int barred=int((y.paw>>8)&255)|int(bit(D1)|bit(F1));
                if(!(files&~barred)&&(x.need||(!y.left&&!(files&y.landed))))
                    return false;
            }
            // With no spare capture the unassigned pawns never left
            // their files. A blocked one must have died as a pawn. With
            // <=1 spare capture for y, each surviving y pawn followed a
            // monotone file path (an excursion would cost two). Even EP
            // takes its victim on the destination FILE. Unmatched deaths
            // require distinct spare captures and cannot be boxed deaths.
            if(!x.left&&y.left<=1){
                int blocked=255&~x.used&(y.wall|y.same);
                if(popcount(unsigned(blocked&~y.landed))>y.left) return false;
            }
        }
        return true;
    }
    auto& x=b[c];
    int s=pop(paw),f=sq_file(s),lim=min(sq_rank(s)-1,x.left);
    for(int i=max(0,f-lim);i<=min(7,f+lim);++i){
        int m=1<<i;
        if(x.used&m) continue;
        int cost=abs(i-f);
        int prior=x.landed;
        for(int j=i;j!=f;){
            j+=(j<f?1:-1);
            x.landed|=1<<j;
        }
        x.used|=m; x.left-=cost;
        if(!cost) x.same|=m;
        if(assignPawns(b,c,paw)) return true;
        x.used^=m; x.left+=cost;
        x.landed=prior;
        if(!cost) x.same^=m;
    }
    return false;
}
// A02 hWall, specialized to the Kq direction. White retains K,
// White b..g are home, a2 or a3. Black retains at least 15 men and
// both g7 and the h-pawn barrier. White h cannot promote, can reach
// only g/h, and cannot be the victim of a forced d7xc6.
bool wallKq(const Position& p){
    // b2 never moved, so an a3 pawn must have advanced from a2.
    // As before, this fixes seven origins with zero captures.
    U wp=p.pieces(WHITE,PAWN);
    U homes=(BB_RANK_2^bit(H2)^bit(A2)) | (wp&bit(A2)?bit(A2):bit(A3));
    if(clan!=9||(wp&homes)!=homes)return true;
    U b=p.pieces(BLACK,PAWN);
    if(popcount(b)!=8||!(b&bit(G7))||!(b&(bit(H7)|bit(H6)))||
       popcount(p.occ[BLACK])<15||popcount(p.pieces(BLACK,ROOK))!=2||
       popcount(p.pieces(BLACK,BISHOP))!=2)return true;
    U last=p.pieces(WHITE,PAWN)&~homes;
    if(last&~((BB_FILE_A<<6)|BB_FILE_H))return false;
    if((last&bit(H7))&&(b&bit(H6)))return false;
    if(last&(BB_FILE_A<<6)&&(popcount(p.occ[BLACK])==16||(last&bit(G7))))return false;
    U bishops=p.pieces(WHITE,BISHOP);
    if((bishops&~(bit(C1)|bit(F1)))||popcount(p.pieces(WHITE,KNIGHT))>2||
       popcount(p.pieces(WHITE,ROOK))>2||popcount(p.pieces(WHITE,QUEEN))>1)return false;
    if(bishops&bit(C1)){
        if(p.pieces(WHITE,QUEEN)&~bit(D1))return false;
        U need=bit(B7)|bit(C7)|bit(C6);
        if((b&need)==need&&popcount(p.pieces(WHITE,ROOK))==2&&
            popcount(p.pieces(WHITE,KNIGHT))==2)return false;
    }
    return true;
}
bool feasible(const Position& p){
    if(!wallKq(p))return false;
    Budget b[2];
    bool partial=false;
    for(Color c:{WHITE,BLACK}){
        auto &x=b[c];
        U a=x.paw=side(p.pieces(c,PAWN),c);
        int np=popcount(a);
        if(np>8||popcount(p.occ[c])>16||(a&(BB_RANK_1|BB_RANK_8))) return false;
        partial|=np!=8;
        U bishops=side(p.pieces(c,BISHOP),c),q=side(p.pieces(c,QUEEN),c);
        U r=side(p.pieces(c,ROOK),c)&~bit(anchor(c));
        auto full=[&](U m){return (m&a)==m;};
        bool cage=full(bit(B2)|bit(D2));
        bool queenBox=cage&&(bishops&bit(C1))&&full(bit(C2)|bit(E2));
        // d7/f7 check e8. Under the fixed mask the pawn must be captured before
        // it can advance again. This also holds with a missing bishop.
        x.wall=int((a>>8)&255)|int(bit(D1)|bit(E1)|bit(F1)|bit(anchor(c)));
        auto officer=[&](bool boxed,U pieces,int sq){
            if(!boxed){x.need+=max(0,popcount(pieces)-1);return;}
            if(pieces&bit(sq)) x.wall|=1<<sq;
            else ++x.dead;
            x.need+=popcount(pieces&~bit(sq));
        };
        officer(cage,bishops&BB_DARK_SQUARES,C1);
        officer(full(bit(E2)|bit(G2)),bishops&BB_LIGHT_SQUARES,F1);
        officer(queenBox,q,D1);
        x.need+=max(0,popcount(p.pieces(c,KNIGHT))-2);
        // With b2 still home an a3 pawn can only have come from a2.
        // When c1 is permanently occupied the original rook never left
        // these two or three squares. All other non-protected rooks are promotions.
        bool confined=longSide(c)?(full(bit(E2)|bit(G2))&&(bishops&bit(F1))&&(a&(bit(H2)|bit(H3)))):
                                   (cage&&(bishops&bit(C1))&&(a&(bit(A2)|bit(A3))));
        if(confined){
            U cells=zone(c)&~a;
            x.need+=popcount(r)-int(bool(r&cells));
            // An absent confined rook died in the wing zone. Eight
            // surviving enemy pawns short of the seventh rank cannot
            // have taken it there (including when it stood on a2).
            U enemy=side(p.pieces(!c,PAWN),!c);
            if(!(r&cells)&&popcount(enemy)==8&&!(enemy&BB_RANK_7)) ++x.dead;
        }else x.need+=max(0,popcount(r)-1);
        if(np+x.need>8) return false;
    }
    for(Color c:{WHITE,BLACK}){
        auto& x=b[c];
        x.left=16-popcount(p.occ[!c])-b[!c].dead;
        if(x.left<0) return false;
        if(!partial){
            int balance=0;
            for(int i=0;i<7;i++){
                balance+=popcount(x.paw&(BB_FILE_A<<i))-1;
                x.left-=abs(balance);
            }
            if(x.left<0) return false;
        }
    }
    if(!partial) return true;
    for(auto& x:b) x.used=x.same=int((x.paw>>8)&255);
    return assignPawns(b,0,b[0].paw&~BB_RANK_2);
}
enum Mode { ANY, LEGAL, NONE_RAW, FORCED };
struct Arc{
    Position p;
    Move m,ep;
    bool two=false;
};
U drops[16]{};
// A predecessor queried at ANY may have any last EP field. Ordinary
// moves ignore that field. An EP capture is expanded with its forced
// double push, avoiding an invented EP right on a static board.
template<class F> bool reverseEdges(const Position& y,Mode mode,F emit,bool audit=false){
    Color c=!y.turn,o=y.turn;
    int d=c==WHITE?8:-8;
    if(y.in_check(c)) return false;
    U empty=~y.occ_all;
    bool canRestore=popcount(y.occ[o])<16;
    U checkN=y.pieces(c,KNIGHT)&knight_attacks(home(o));
    if(popcount(checkN)>1) return false;
    auto edge=[&](Position p,Move m,bool ep){
        if(p.in_check(o)) return false;
        // No king or protected rook moves. The inverse loops generate pseudo-legal
        // geometry including empty double-push transit. y already tests the
        // mover's king. Replay without regenerating every legal sibling.
        Position out=p.make_move_unchecked(m);
        if(out.mailbox!=y.mailbox||out.castling!=clan||out.turn!=y.turn) return false;
        if(mode==FORCED&&out.effective_ep_square()!=y.ep_square) return false;
        if(mode==LEGAL&&out.has_legal_en_passant()) return false;
        if(mode==NONE_RAW&&out.ep_square!=NO_SQ) return false;
        if(!feasible(p)) return false;
        if(audit){
            assert(p.is_legal(m));
            for(int cr=clan;cr<=15;cr++)if((cr&clan)==clan){
                Position h=p; h.castling=Byte(cr);
                if(h.clean_castling_rights()!=cr) continue;
                auto v=h.make_move_unchecked(m);
                if(v.castling==clan){assert(v.state_key()==out.state_key()); ++drops[cr];}
            }
        }
        if(!ep) return emit(Arc{p,m,Move(),false});
        int from=m.to+d,to=m.to-d;
        if(p.has_piece(from)) return false;
        Position prev=p; prev.turn=o; prev.ep_square=NO_SQ;
        prev.remove_piece(to); prev.put_piece(from,o,PAWN);
        Move dp(from,to);
        if(prev.in_check(c)||!feasible(prev)||!prev.is_legal(dp)||
           prev.make_move_unchecked(dp).state_key()!=p.state_key()) return false;
        return emit(Arc{prev,dp,m,true});
    };
    U movable=y.occ[c]&~(bit(home(c))|bit(locked(c)));
    if(checkN) movable&=checkN;
    if(mode==FORCED){
        if(y.ep_square==NO_SQ) return false;
        movable&=bit(y.ep_square+d)&y.pieces(c,PAWN);
    }
    while(movable){
        int b=pop(movable);
        PieceType finalType=y.piece_type_at(b);
        auto try_from=[&](int a,PieceType pt,int cap){
            if(cap&&!canRestore) return false;
            if(!(empty&bit(a))) return false;
            Position p=y; p.turn=c; p.ep_square=NO_SQ;
            p.remove_piece(b); p.put_piece(a,c,pt);
            if(cap==-1){
                if(p.has_piece(b-d)) return false;
                p.put_piece(b-d,o,PAWN); p.ep_square=b;
            }else if(cap) p.put_piece(b,o,PieceType(cap));
            return edge(p,Move(a,b,pt==finalType?NONE:finalType),cap==-1);
        };
        if(finalType!=PAWN){
            U src=finalType==KNIGHT?knight_attacks(b):finalType==BISHOP?bishop_attacks(b,y.occ_all):
                  finalType==ROOK?rook_attacks(b,y.occ_all):queen_attacks(b,y.occ_all);
            for(U a=src&empty;a;){
                int x=pop(a);
                for(int k=0;k<=(canRestore?int(QUEEN):0);k++) if(try_from(x,finalType,k)) return true;
            }
        }
        int rank=sq_rank(b^flip(c));
        if((finalType==PAWN&&rank>=2&&rank<=6)||(finalType!=PAWN&&rank==7)){
            if(try_from(b-d,PAWN,0)) return true;
            if(rank==3&&(empty&bit(b-d))&&try_from(b-2*d,PAWN,0)) return true;
            if(!canRestore) continue;
            for(U a=pawn_attacks(o,b)&empty;a;){
                int x=pop(a);
                for(int k=rank==5?-1:1;k<=QUEEN;k++) if(k&&try_from(x,PAWN,k)) return true;
            }
        }
    }
    return false;
}
// Exact ANY key. Piece type is encoded by three bit planes, colour by
// the fourth. e1 is always a white king, freeing that colour bit for turn.
struct Diagram{
    U a,b,c,w;
    Diagram()=default;
    explicit Diagram(const Position& p):
        a(p.pieces(PAWN)|p.pieces(BISHOP)|p.pieces(QUEEN)),
        b(p.pieces(KNIGHT)|p.pieces(BISHOP)|p.pieces(KING)),
        c(p.pieces(ROOK)|p.pieces(QUEEN)|p.pieces(KING)),
        w(p.occ[WHITE]^(U(p.turn)<<E1)){
        assert(p.castling==clan&&(p.pieces(WHITE,KING)==bit(E1)));
    }
    bool operator==(const Diagram&)const=default;
};
struct DiagramHash{
    size_t operator()(const Diagram& v)const noexcept{
        U h=v.a*0x9e3779b97f4a7c15ULL+v.b*0xbf58476d1ce4e5b9ULL;
        h=rotl(h,27)^(v.c*0x94d049bb133111ebULL+v.w*0xd6e8feb86659fd93ULL);
        h=(h^(h>>31))*0x9e3779b97f4a7c15ULL;
        return h^(h>>29);
    }
};
// Low two bits are proven ANY arrivals, next two proven exclusions.
// Bit 4 is local to the current search. Only serial post-sweep code
// accesses this map. Dense pages keep fact pointers stable across growth.
// Buckets store 1-based indices, never fingerprints. Chaining allows
// transaction rollback in reverse insertion order without tombstones.
class ProofTable{
    static constexpr unsigned shift=16, width=1u<<shift;
    struct Page{Diagram keys[width]; uint32_t next[width]; Byte facts[width];};
    vector<unique_ptr<Page>> pages;
    vector<uint32_t> heads=vector<uint32_t>(1u<<15);
    uint32_t used=0;
    Page& page(uint32_t i){return *pages[i>>shift];}
    static unsigned offset(uint32_t i){return i&(width-1);}
    Diagram& key(uint32_t i){return page(i).keys[offset(i)];}
    Byte& fact(uint32_t i){return page(i).facts[offset(i)];}
    uint32_t& next(uint32_t i){return page(i).next[offset(i)];}
    size_t bucket(const Diagram& k){return DiagramHash{}(k)&(heads.size()-1);}
    void link(uint32_t i){
        auto& h=heads[bucket(key(i))];
        next(i)=h; h=i+1;
    }
public:
    uint32_t size()const{return used;}
    Byte* find(const Diagram& k){
        for(uint32_t h=heads[bucket(k)];h;h=next(h-1))
            if(key(h-1)==k) return &fact(h-1);
        return nullptr;
    }
    Byte& operator[](const Diagram& k){
        if(auto* v=find(k)) return *v;
        assert(used<UINT32_MAX);
        if(used>=heads.size()&&heads.size()<(1u<<29)){
            heads.assign(2*heads.size(),0);
            for(uint32_t i=0;i<used;++i) link(i);
        }
        if((used>>shift)==pages.size()) pages.emplace_back(new Page);
        uint32_t i=used++;
        key(i)=k; fact(i)=0; link(i);
        return fact(i);
    }
    void discardScratch(uint32_t mark){
        // A successful path or a timeout may have queued a large frontier
        // without proving anything about it. Preserve all actual facts.
        vector<pair<Diagram,Byte>> keep;
        while(used>mark){
            uint32_t i=--used;
            auto& h=heads[bucket(key(i))];
            assert(h==i+1&&!(fact(i)&16));
            h=next(i);
            if(fact(i)) keep.emplace_back(key(i),fact(i));
        }
        for(auto& [k,v]:keep) (*this)[k]=v;
    }
};
thread_local ProofTable memo;
// Any active EP right must have the last mover's pawn next to an
// opposing pawn on its fourth rank. No wrap between ranks is possible.
U epPawns(const Position& p){
    Color c=!p.turn;
    U row=side(BB_RANK_4,c);
    U other=p.pieces(p.turn,PAWN)&row;
    return p.pieces(c,PAWN)&row&((other>>1)|(other<<1));
}
thread_local U memoHits=0,negativeProofs=0,positiveProofs=0;
struct Answer{int mask; U count; bool complete;};
#ifdef C1_EXTRA
int extra(const Position&);
#endif
Answer classify(Position y,int known,size_t limit,Mode mode=LEGAL,bool audit=false){
    if(mode==LEGAL&&y.effective_ep_square()!=NO_SQ) mode=FORCED;
    if(mode!=FORCED) y.ep_square=NO_SQ;
    if(mode==ANY||mode==LEGAL||inCore(y)) known|=lookup(y);
    if(known==3) return {3,1,true};
    auto saved=memo.find(Diagram(y));
    if(saved&&!audit){
        int facts=*saved;
        if(mode==ANY||(mode==LEGAL&&!epPawns(y))) known|=facts&3;
        // Every constrained history is also an ANY history.
        if((known|(facts>>2))==3){++memoHits; return {known,0,true};}
    }
    if(inCore(y)) return {known,1,true};
    struct Node{Position p; Byte* facts; size_t parent;};
    vector<Node> q;
    uint32_t mark=memo.size();
    Byte* rootSlot=nullptr;
    if(mode==ANY){
        rootSlot=&memo[Diagram(y)];
        *rootSlot|=16;
    }
    q.push_back({y,rootSlot,0});
    size_t i=0;
    for(;i<q.size()&&i<limit;++i){
        Position p=q[i].p;
        reverseEdges(p,i?ANY:mode,[&](const Arc& a){
            bool core=false;
            int reach=lookup(a.p,&core);
#ifdef C1_EXTRA
            if(!core&&!reach)reach=extra(a.p);
#endif
            Byte *slot=nullptr;
            if(!core&&(reach|known)!=3){
                slot=&memo[Diagram(a.p)];
                reach|=*slot&3;
            }
            int fresh=reach&~known;
            if(fresh){
                // The actual parent path proves just these starter bits
                // at each unrestricted descendant on this path.
                for(size_t j=i;q[j].facts;){
                    auto& v=*q[j].facts;
                    assert(!((v>>2)&fresh));
                    v|=fresh; ++positiveProofs;
                    if(!j) break;
                    j=q[j].parent;
                }
                known|=fresh;
            }
            if(known==3) return !(audit&&i==0);
            if(!slot||(*slot&16)) return false;
            if((known|(*slot>>2))==3){++memoHits; return false;}
            *slot|=16;
            q.push_back({a.p,slot,i});
            return false;
        },audit&&i==0);
        if(known==3){++i;break;}
    }
    bool complete=known==3||i==q.size();
    int absent=complete?(3^known):0;
    for(auto& n:q) if(n.facts){
        auto& v=*n.facts;
        assert((v&16)&&!(v&absent));
        v=Byte((v&15)|(absent<<2));
        if(absent) ++negativeProofs;
    }
    if(!absent&&memo.size()>mark) memo.discardScratch(mark);
    return {known,i,complete};
}
