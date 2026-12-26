// Move the last black step between castle and finishing Kg1.
// Four waits leave the Black placement unchanged before that step.
bool prior(const Event& e,Proof& pr){
    if(e.p.turn)return false;
    auto y=e.p.make_move_unchecked(e.m);
    return rewindBlack(e.p,[&](Position p,Move last){
        p.turn=WHITE;
        if(!(lookup(p)&(2>>e.s))||!p.is_legal(e.m))return false;
        auto z=p.make_move_unchecked(e.m);
        for(auto m:z.legal_moves()){
            if(z.is_capture(m)||z.piece_type_at(m.from)==PAWN)continue;
            Move r(m.to,m.from);
            vector<Move> line={e.m,m,{G1,H1},r,{F1,E1},m,{E1,G1},r,{G1,F1},last,{H1,G1}};
            if(replay(p,line,y)){pr={"prior",p,line,false};return true;}
        }
        return false;
    });
}
