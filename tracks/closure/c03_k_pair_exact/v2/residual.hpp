#pragma once
// A01's replacement-knight path, in either orientation. We only accept
// a proof from this run's table and replay the full suffix in K coordinates.
bool replacement(const Position& y,int missing){
    const bool flipBoard=y.turn==WHITE;
    Position p=flipBoard?y.mirror():y;
    if(!(p.pieces(WHITE,PAWN)&bit(F3))||!(p.pieces(BLACK,PAWN)&bit(B6)))return false;
    Line rev;
    auto undo=[&](int from,int to,PieceType pt,PieceType victim=NONE){
        if(p.has_piece(from)||!(p.pieces(!p.turn,pt)&bit(to)))return false;
        Position a=p;a.turn=!p.turn;a.ep_square=NO_SQ;
        a.remove_piece(to);a.put_piece(from,a.turn,pt);
        if(victim!=NONE)a.put_piece(to,p.turn,victim);
        Move m(from,to);
        if(a.in_check(p.turn)||!a.is_legal(m)||!(a.make_move_unchecked(m).state_key()==p.state_key()))return false;
        p=a;rev.push_back(flipBoard?m.mirror():m);return true;
    };
    int s=(p.pieces(BLACK,KNIGHT)&bit(A1))?A1:B1;
    int z=s==A1?B3:A3;
    if(!undo(F2,F3,PAWN)||!undo(C7,B6,PAWN,KNIGHT)||
       !undo(D5,B6,KNIGHT)||!undo(z,s,KNIGHT)||
       !undo(F4,D5,KNIGHT)||!undo(s,z,KNIGHT))return false;
    auto base=p;
    for(int hole:{E2,G2}){
        p=base;rev.resize(6);
        if(!undo(hole,F4,KNIGHT)||!undo(z,s,KNIGHT)||!undo(F4,hole,KNIGHT,KNIGHT))continue;
        for(U a=knight_attacks(hole)&~p.occ_all;a;){
            auto save=p;
            if(!undo(pop(a),hole,KNIGHT,PAWN))continue;
            Position q=flipBoard?p.mirror():p;
            if(lookup(q)&missing){
                for(auto i=rev.rbegin();i!=rev.rend();++i){
                    assert(q.is_legal(*i));q=q.make_move_unchecked(*i);
                }
                assert(q.state_key()==y.state_key());return true;
            }
            rev.pop_back();p=save;
        }
    }
    return false;
}
// A best-first probe only supplies positive evidence. A failed probe
// leaves the exhaustive reverse BFS responsible for every exclusion.
bool detour(Position y,int missing,Mode mode){
    if(y.ep_square!=NO_SQ)mode=FORCED;
    struct Node{Position p;size_t parent;Move m,ep;bool two;int depth;};
    deque<Node> nodes{{y,0,{}, {},false,0}};
    multimap<int,size_t> work{{0,0}};
    unordered_set<Diagram,DiagramHash> seen;
    for(int fuel=0;fuel<2048&&!work.empty();++fuel){
        size_t idx=work.begin()->second;work.erase(work.begin());
        auto& n=nodes[idx];
        bool hit=reverseEdges(n.p,idx?ANY:mode,[&](const Arc& a){
            bool core=false;
            if(lookup(a.p,&core)&missing){
                auto p=a.p;
                auto play=[&](Move m){assert(p.is_legal(m));p=p.make_move_unchecked(m);};
                play(a.m);if(a.two)play(a.ep);
                for(size_t j=idx;j;j=nodes[j].parent){
                    play(nodes[j].m);if(nodes[j].two)play(nodes[j].ep);
                }
                assert(p.state_key()==y.state_key());return true;
            }
            if(!core&&n.depth<20&&seen.insert(Diagram(a.p)).second){
                int score=historyPriority(a.p)+n.depth*3-24*popcount(a.p.occ_all);
                work.emplace(score,nodes.size());
                nodes.push_back({a.p,idx,a.m,a.ep,a.two,n.depth+1});
            }
            return false;
        });
        if(hit)return true;
    }
    return false;
}
// A White pawn runs up the open file while the h-rook waits. The
// promoted queen steps down to let the other rook take over the file.
// This is only a candidate suffix. Require a proven source and replay
// every ply, including promotion and capture, before crediting a bit.
bool promotionRun(const Position& y,int missing,Cert* proof=nullptr){
    U r=y.pieces(BLACK,ROOK);
    if(y.turn!=WHITE||y.ep_square!=NO_SQ||!(r&bit(H7))||
       !(r&(bit(A3)|bit(B3)))||!(y.pieces(WHITE,KNIGHT)&bit(G8)))return false;
    bool b=r&bit(B3);
    int start=b?B3:A4,homeR=b?A8:B8;
    if(y.occ_all&(bit(H8)|bit(A8)|bit(B8)|(b?0:bit(A4))))return false;
    Position p=y;
    p.remove_piece(b?B3:A3);p.put_piece(homeR,BLACK,ROOK);
    if(b){p.remove_piece(H7);p.put_piece(H8,BLACK,ROOK);}
    p.put_piece(start,WHITE,PAWN);
    if(!(lookup(p)&missing))return false;
    static const Line aFile={{A4,A5},{H7,H8},{A5,A6},{H8,H7},{A6,A7},{H7,H8},
                             {A7,A8,QUEEN},{H8,H7},{A8,A7},{B8,A8},{A7,A3},{A8,A3}};
    static const Line bFile={{B3,B4},{H8,H7},{B4,B5},{H7,H8},{B5,B6},{H8,H7},
                             {B6,B7},{H7,H8},{B7,B8,QUEEN},{H8,H7},{B8,B7},{A8,B8},
                             {B7,B3},{B8,B3}};
    const auto& line=b?bFile:aFile;
    Position q=p;
    for(auto m:line){
        if(!q.is_legal(m))return false;
        q=q.make_move_unchecked(m);
    }
    assert(q.state_key()==y.state_key());
    if(proof)*proof={p,line};
    return true;
}
