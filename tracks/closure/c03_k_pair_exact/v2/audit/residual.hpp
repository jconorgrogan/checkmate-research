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
    int promo=0,home=0,pawn=0,queens=0,maxd=0;int file=y.has_piece(A3)?0:1;
    for(int fuel=0;fuel<2048&&!work.empty();++fuel){
        size_t idx=work.begin()->second;work.erase(work.begin());
        auto& n=nodes[idx];
        maxd=max(maxd,n.depth);
        home+=bool(n.p.pieces(BLACK,ROOK)&leftWing);
        pawn+=bool(n.p.pieces(WHITE,PAWN)&((BB_FILE_A<<file)&~BB_RANK_2));
        queens+=bool(n.p.pieces(WHITE,QUEEN)&~BB_RANK_1);
        bool hit=reverseEdges(n.p,idx?ANY:mode,[&](const Arc& a){
            promo+=a.m.promo!=NONE;bool core=false;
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
        if(fuel==2047)cout<<"detour home "<<home<<" pawn "<<pawn<<" queens "<<queens<<" unpromotions generated "<<promo<<" maxd "<<maxd<<endl;
    }
    return false;
}
