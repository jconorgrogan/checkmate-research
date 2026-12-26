#pragma once
// A missing f7 pawn can open a route for the Black king while every
// slider remains boxed. Seek an odd return walk in the king graph, with
// an even number of alternating White waits. Replay every ply before use.
bool kingWalk(const Position& src,map<string,Walk>& samples){
    const int homeK=src.king_square(BLACK);
    Position w=src;w.turn=WHITE;
    for(Move wait:w.legal_moves()){
        auto type=w.piece_type_at(wait.from);
        if(type==KING||wait.from==H1||w.is_capture(wait)||type==PAWN)continue;
        auto away=w.make_move_unchecked(wait);
        U free=~(w.occ_all|away.occ_all)|bit(homeK);
        Position left=w,right=away;
        left.remove_piece(homeK);right.remove_piece(homeK);
        int parent[128],q[128],tail=1;
        fill_n(parent,128,-1);
        parent[homeK]=q[0]=homeK;
        for(int i=0;i<tail&&parent[homeK+64]<0;i++){
            const int cur=q[i];
            for(U next=king_attacks(cur&63)&free;next;){
                const int b=pop(next),id=b+(cur<64?64:0);
                if(parent[id]>=0)continue;
                if(left.is_square_attacked(b,WHITE)||right.is_square_attacked(b,WHITE)){
                    free&=~bit(b);continue;
                }
                parent[id]=cur;q[tail++]=id;
            }
        }
        if(parent[homeK+64]<0)continue;
        vector<Move> path;
        int steps=0;
        auto shuttle=[&](){path.push_back(steps++%2?Move(wait.to,wait.from):wait);};
        if(src.turn==WHITE)shuttle();
        for(int at=homeK+64;at!=homeK;){
            int prev=parent[at];
            path.emplace_back(at&63,prev&63);
            at=prev;
            if(at!=homeK||src.turn==WHITE)shuttle();
        }
        Position p=src,target=src;target.turn=!src.turn;
        bool ok=true;
        for(auto m:path){
            if(!p.is_legal(m)){ok=false;break;}
            p=p.make_move_unchecked(m);
        }
        if(!ok||!(p.state_key()==target.state_key()))continue;
        sampleWalk(samples,"king",src,path,target);
        return true;
    }
    return false;
}
