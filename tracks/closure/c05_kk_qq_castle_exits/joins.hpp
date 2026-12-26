#pragma once
// Positive-only short-castle continuations from the paired table.
// A trial is never a proof. Replay every accepted suffix with full
// legal move generation, including check and exact rights.
struct Join {
    Position base;
    vector<Move> path;
    int budget=0;
    unordered_set<StateKey,StateKeyHash> seen;
    bool visit(const Position& y,int slack,int depth){
        if(--budget<0||depth>21)return false;
        if(afterHas(y)){base=y;return true;}
        if(!seen.insert(y.state_key()).second)return false;
        Color c=!y.turn,o=y.turn;
        U empty=~y.occ_all;
        int d=c==WHITE?8:-8;
        bool restore=popcount(y.pieces(o,KNIGHT))<2;
        auto undo=[&](int a,int b,PieceType cap,int price){
            if(slack<price||budget<=0||!(empty&bit(a)))return false;
            Position p=y;p.turn=c;p.ep_square=NO_SQ;
            p.remove_piece(b);p.put_piece(a,c,y.piece_type_at(b));
            if(cap)p.put_piece(b,o,cap);
            if(p.in_check(o)||p.clean_castling_rights()!=p.castling)return false;
            if(abs(a-b)==16&&p.piece_type_at(a)==PAWN&&p.make_move_unchecked(Move(a,b)).has_legal_en_passant())return false;
            if(!visit(p,slack-price,depth+1))return false;
            Move m(a,b);
            assert(p.is_legal(m)&&p.make_move_unchecked(m).state_key()==y.state_key());
            path.push_back(m);return true;
        };
        // Prefer repairs of the ten permanent walls, then the outer paths.
        U paw=y.pieces(c,PAWN)&~side(BB_RANK_2,c);
        for(int pass:{0,1})for(U a=paw;a&&budget>0;){
            int b=pop(a);
            for(U t=(pawn_attacks(o,b)|bit(b-d))&empty;t;){
                int i=pop(t);
                if(bool(bit(i)&side(inner,c))!=(!pass))continue;
                if(i==b-d){
                    if(undo(i,b,NONE,0))return true;
                    if(sq_rank(b^flip(c))==3&&undo(b-2*d,b,NONE,0))return true;
                }else{
                    if(restore&&undo(i,b,KNIGHT,0))return true;
                    if(popcount(y.pieces(o,PAWN))<8&&undo(i,b,PAWN,0))return true;
                }
            }
        }
        for(U a=y.occ[c]&~(y.pieces(PAWN)|y.pieces(KING)|y.pieces(KNIGHT)|bit(locked(BLACK)));a&&budget>0;){
            int b=pop(a);auto pt=y.piece_type_at(b);
            U homeSquares=pt==BISHOP?bit(C1)|bit(F1):pt==QUEEN?bit(D1):zone(c);
            if(c==WHITE&&pt==ROOK)homeSquares|=bit(F1)|bit(E1);
            for(U m=ray(pt,b,y.occ_all)&side(homeSquares,c)&empty;m;){
                int i=pop(m);
                if(restore&&undo(i,b,KNIGHT,1))return true;
                if(undo(i,b,NONE,1))return true;
            }
        }
        if(slack<=0)return false;
        for(U a=y.pieces(c,KNIGHT);a&&budget>0;){
            int b=pop(a);
            for(U m=knight_attacks(b)&empty;m;){
                int i=pop(m);
                if(restore&&undo(i,b,KNIGHT,1))return true;
                if((bit(b)&side(zone(o),o))&&popcount(y.pieces(o,ROOK))<2&&undo(i,b,ROOK,1))return true;
                if(sq_rank(b^flip(o))>=1&&sq_rank(b^flip(o))<=3&&popcount(y.pieces(o,PAWN))<8&&undo(i,b,PAWN,1))return true;
                if(undo(i,b,NONE,1))return true;
            }
        }
        return false;
    }
    bool run(const Position& y,int cost,int cap){
        budget=cap;seen.clear();path.clear();return visit(y,cost,0);
    }
};
struct Event{Position p;Move m;int s;string kind;};
struct Proof{
    string rule;Position base;vector<Move> path;bool reflect=false;
};
// Try an actual opposite-starter arrival at the same placement with
// defender on move, then alternate waits with a five-move king/rook loop.
// For a long castle b1 must be safe for this particular loop. The loop
// is accepted only by full forward replay and final key comparison.
bool loopProof(const Event& e,Proof& proof,int cap){
    Position q=e.p;q.turn=!q.turn;q.ep_square=NO_SQ;
    if(q.in_check(!q.turn))return false;
    int wanted=2>>e.s;
    bool known=(lookup(q)&wanted);
    if(!known&&cap==0)return false;
    bool tested=false;
    bool sh=sq_file(e.m.to)==6;
    int x=flip(e.p.turn);
    for(auto m:q.legal_moves()){
        if(q.is_capture(m)||q.piece_type_at(m.from)==PAWN)continue;
        Position p=q;vector<Move> path;
        auto go=[&](Move t){
            if(!p.is_legal(t))return false;
            path.push_back(t);p=p.make_move_unchecked(t);return true;
        };
        if(!go(m)||p.castling!=clan||!go(e.m))continue;
        auto other=Move(m.to,m.from);
        auto own=[&](int a,int b){return go(Move(a^x,b^x));};
        if(!go(other))continue;
        bool good=sh?(own(G1,H1)&&go(m)&&own(F1,E1)&&go(other)&&own(E1,G1)&&go(m)&&own(G1,F1)&&go(other)&&own(H1,G1)):
            (own(C1,B1)&&go(m)&&own(D1,E1)&&go(other)&&own(E1,C1)&&go(m)&&own(C1,D1)&&go(other)&&own(B1,C1));
        if(!good||p.state_key()!=e.p.make_move_unchecked(e.m).state_key())continue;
        if(!known&&!tested){
            tested=true;
            auto a=classify(q,1<<e.s,cap,ANY);
            if(!(a.mask&wanted))return false;
        }
        proof={"loop",q,path,false};return true;
    }
    return false;
}
// Move the defender's last reversible step across the castle. Retract
// a quiet castle-side move as well, or an odd king/rook loop. Every
// proposed pre-castle join is checked by a positive starter search.
bool uncastle(const Event& e,Proof& proof,int cap){
    Position y=e.p.make_move_unchecked(e.m);
    Color c=e.p.turn;int x=flip(c);
    bool sh=sq_file(e.m.to)==6;
    int k=sh?G1:C1,r=sh?F1:D1,u=sh?H1:B1;
    vector<vector<Move>> loops={{},{{k^x,u^x},{r^x,E1^x},{E1^x,k^x},{k^x,r^x},{u^x,k^x}}};
    Position t=y;t.turn=c;
    for(auto m:t.legal_moves())if(!t.is_capture(m)&&t.piece_type_at(m.from)!=PAWN&&
        m.from!=(k^x)&&m.from!=(r^x)&&m.to!=(E1^x)&&m.to!=((sh?H1:A1)^x))
        loops.push_back({Move(m.to,m.from)});
    int trials=0;
    for(auto loop:loops){
        Position alt=y;
        if(loop.size()==1){
            auto m=loop[0];alt.put_piece(m.from,c,alt.piece_type_at(m.to));alt.remove_piece(m.to);
        }
        // For L own moves, there are L defender moves after castling.
        // Odd L uses one displaced defender and then reversible waits.
        if(loop.empty())continue;
        for(auto m:alt.legal_moves()){
            if(alt.is_capture(m)||alt.piece_type_at(m.from)==PAWN)continue;
            auto p=alt.make_move_unchecked(m);p.turn=c;
            p.remove_piece(k^x);p.remove_piece(r^x);p.put_piece(E1^x,c,KING);p.put_piece((sh?H1:A1)^x,c,ROOK);
            p.castling=clan;
            if(p.clean_castling_rights()!=clan||p.in_check(!c)||!p.is_legal(e.m))continue;
            vector<Move> path{e.m};
            for(size_t i=0;i<loop.size();++i){path.push_back(i%2?m:Move(m.to,m.from));path.push_back(loop[i]);}
            Position q=p;bool ok=true;
            for(auto a:path){if(!q.is_legal(a)){ok=false;break;}q=q.make_move_unchecked(a);}
            if(!ok||q.state_key()!=y.state_key())continue;
            if(++trials>60)return false;
            if(!(classify(p,1<<e.s,cap,ANY).mask&(2>>e.s)))continue;
            proof={"uncastle",p,path,false};return true;
        }
    }
    return false;
}
bool prove(const Event& e,Proof& proof){
    assert(e.p.castling==clan&&e.p.is_legal(e.m)&&e.p.is_castling(e.m));
    auto v=e.p.make_move_unchecked(e.m);
    assert(popcount(v.castling)==1&&v.castling==(clan&(e.p.turn==WHITE?12:3)));
    bool sh=sq_file(e.m.to)==6;
    bool reflect=e.p.turn==BLACK;
    auto y=reflect?v.mirror():v;
    Join search;
    auto attempt=[&](int cost,int cap){
        if(!sh||!search.run(y,cost,cap))return false;
        proof={"post",search.base,search.path,reflect};return true;
    };
    return attempt(2,60)||loopProof(e,proof,0)||attempt(5,800)||
           loopProof(e,proof,1500)||attempt(9,15000)||uncastle(e,proof,200)||
           loopProof(e,proof,50000)||attempt(15,150000)||uncastle(e,proof,10000);
}
