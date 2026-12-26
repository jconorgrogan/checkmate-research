#pragma once
// All positive templates start at a reached opposite-starter position.
// For the common case the BTM source is the parent with turn reversed.
const Move oo(E1,G1);
const array<Move,6> cycle={oo,Move(G1,H1),Move(F1,E1),Move(E1,G1),Move(G1,F1),Move(H1,G1)};
using Line=vector<Move>;
struct Cert {Position base;Line moves;};
bool ready(const Position& p){
    return p.turn==WHITE&&p.castling==1&&!(p.occ_all&corridor)&&
        !p.is_square_attacked(E1,BLACK)&&!p.is_square_attacked(F1,BLACK)&&!p.is_square_attacked(G1,BLACK);
}
void validate(const Position& x,int s,const Cert& c){
    assert(ready(x)&&x.is_legal(oo));
    auto z=x.make_move_unchecked(oo);assert(!z.castling);
    Position p=c.base;
    assert(lookup(p)&(2-s));
    for(Move m:c.moves){
        assert(p.is_legal(m));p=p.make_move_unchecked(m);
    }
    assert(p.state_key()==z.state_key());
}
// Select one safe wait on the home wings or a nonattacking knight jump.
// All shield pawns needed for the rook circuit stay in place in Core.
Move waitMove(const Position& p){
    U free=~p.occ_all;
    for(U a=p.pieces(BLACK,ROOK);a;){
        int i=pop(a);U b=rook_attacks(i,p.occ_all)&free&((bit(i)&leftWing)?leftWing:rightWing);
        if(b)return Move(i,countr_zero(b));
    }
    for(U a=p.pieces(BLACK,KNIGHT);a;){
        int i=pop(a);U b=knight_attacks(i)&free&~(danger|cornerThreat|bit(E1)|corridor|bit(H1));
        if(b)return Move(i,countr_zero(b));
    }
    return Move();
}
Move back(Move m){return Move(m.to,m.from);}
Cert easyCert(Position x,Move wait){
    x.turn=BLACK;Cert c{x,{}};
    for(int i=0;i<6;++i){c.moves.push_back(i%2?back(wait):wait);c.moves.push_back(cycle[i]);}
    return c;
}
// Undo an attacking knight first. The alternative WTM source has that
// knight at a safe square. It returns with check immediately before Kg1.
bool displaced(const Position& x,int s,Cert* proof){
    U threat=x.pieces(BLACK,KNIGHT)&cornerThreat;
    if(popcount(threat)>1)return false;
    for(U a=threat?threat:x.pieces(BLACK,KNIGHT);a;){
        int b=pop(a);
        for(U d=knight_attacks(b)&~(x.occ_all|danger|cornerThreat|corridor);d;){
            int u=pop(d);Position q=x;q.remove_piece(b);q.put_piece(u,BLACK,KNIGHT);
            if(!(lookup(q)&(2-s)))continue;
            Move m=waitMove(q);if(m.from==m.to)continue;
            if(proof){
                *proof={q,{oo}};
                for(int i=1;i<=5;++i){
                    proof->moves.push_back(i==5?Move(u,b):i%2?m:back(m));
                    proof->moves.push_back(cycle[i]);
                }
            }
            return true;
        }
    }
    return false;
}
// Reverse a supplied white circuit, allowing all black replies in the
// reverse generator. A budget miss is explicitly unresolved.
bool recover(const Position& x,int s,Cert& out,int limit){
    const Position z=x.make_move_unchecked(oo);
    Line rev;
    for(int extra:{0,2}){
        Line path(cycle.begin(),cycle.end());
        if(extra){path.emplace_back(F1,E1);path.emplace_back(E1,F1);}
        int fuel=limit;
        auto dfs=[&](auto&& self,Position p,int i)->bool{
            if(--fuel<0)return false;
            if(!i){
                if(p.has_piece(E1)||p.has_piece(H1)||p.king_square(WHITE)!=G1||
                    !(p.pieces(WHITE,ROOK)&bit(F1)))return false;
                p.remove_piece(G1);p.remove_piece(F1);p.put_piece(E1,WHITE,KING);p.put_piece(H1,WHITE,ROOK);
                p.castling=1;p.turn=WHITE;
                if(!ready(p)||!(lookup(p)&(2-s)))return false;
                out={p,{oo}};out.moves.insert(out.moves.end(),rev.rbegin(),rev.rend());
                return true;
            }
            Move w=path[i];
            if(p.has_piece(w.from)||!(p.occ[WHITE]&bit(w.to)))return false;
            auto type=p.piece_type_at(w.to);
            if(type==ROOK&&!(rook_attacks(w.to,p.occ_all)&bit(w.from)))return false;
            p.remove_piece(w.to);p.put_piece(w.from,WHITE,type);p.turn=WHITE;
            if(p.in_check(BLACK))return false;
            rev.push_back(w);
            bool success=false;
            reverseEdges(p,ANY,[&](const Arc& a){
                if(a.two)return false;
                rev.push_back(a.m);
                success=self(self,a.p,i-1);
                rev.pop_back();return success||fuel<0;
            });
            rev.pop_back();return success;
        };
        if(dfs(dfs,z,int(path.size())-1)){validate(x,s,out);return true;}
    }
    return false;
}
