#pragma once
// Invert a Black move across a paired short-castle rook/king shuttle.
// Replay in full even though the original lift need not itself be legal.
template<class F> bool rewindBlack(const Position& y,F accept){
    for(U a=y.occ[BLACK]&~(bit(A8)|bit(E8));a;){
        int to=pop(a);PieceType t=y.piece_type_at(to);
        U src=t==KNIGHT?knight_attacks(to):t==PAWN?(pawn_attacks(WHITE,to)|bit(to+8)):ray(t,to,y.occ_all);
        if(t==PAWN&&sq_rank(to)==4&&!y.has_piece(to+8))src|=bit(to+16);
        for(U d=src&~y.occ_all;d;){
            int from=pop(d);
            if(t==PAWN&&sq_rank(from)==7)continue;
            for(auto cap:{NONE,KNIGHT,PAWN,ROOK,BISHOP,QUEEN}){
                if(cap&&popcount(y.occ[WHITE])>=16)continue;
                if(cap==KNIGHT&&popcount(y.pieces(WHITE,KNIGHT))>=2)continue;
                if(cap==PAWN&&(popcount(y.pieces(WHITE,PAWN))>=8||sq_rank(to)==0))continue;
                if(t==PAWN&&(sq_file(from)==sq_file(to))!=(!cap))continue;
                auto p=y;p.turn=BLACK;p.ep_square=NO_SQ;
                p.remove_piece(to);p.put_piece(from,BLACK,t);
                if(cap)p.put_piece(to,WHITE,cap);
                if(accept(p,Move(from,to)))return true;
            }
        }
    }
    return false;
}
bool replay(Position p,const vector<Move>& line,const Position& y){
    for(auto m:line){if(!p.is_legal(m))return false;p=p.make_move_unchecked(m);}
    return p.state_key()==y.state_key();
}
bool shuttle(const Position& y,Proof& pr,int cap){
    if(y.castling!=8)return false;
    for(auto step:{pair{F1,E1},pair{G1,H1}}){ int a=step.first,b=step.second;
        if(rewindBlack(y,[&](Position base,Move m){
            if(base.has_piece(b))return false;
            base.turn=WHITE;
            vector<Move> path={{a,b},m,{b,a}};
            if(afterHas(base)&&replay(base,path,y)){pr={"shuttle",base,path,false};return true;}
            if(!cap||base.in_check(BLACK)||!replay(base,path,y))return false;
            Join j;
            if(!j.run(base,6,cap))return false;
            j.path.insert(j.path.end(),path.begin(),path.end());
            pr={"lift",j.base,j.path,false};return true;
        }))return true;
    }
    return false;
}
// Local cache for repeated positive joins, built from asserted S3 passes.
void tables(){
    configs();root.castling=9;build();
    ifstream i("out/cache.bin",ios::binary);
    if(!i){
        sweep(true);seedOut.open("/dev/null");auto a=postPass();
        assert(a.n[0]==242138780&&a.n[1]==242139316);
        ofstream o("out/cache.tmp",ios::binary);
        auto save=[&](const auto& v){U n=v.size();o.write((char*)&n,8);if(n)o.write((const char*)v.data(),4*n);};
        for(auto& [f,r]:db)if(r.core.possible){
            o.write((const char*)&f,sizeof(f));save(r.bad[0]);save(r.bad[1]);
            if(!(f.flags[0]&8))save(post.at(f).gaps);
        }
        o.close();assert(o);assert(rename("out/cache.tmp","out/cache.bin")==0);
    }else{
        auto read=[&](auto& v){U n=0;i.read((char*)&n,8);assert(i&&n<10000000);v.resize(n);if(n)i.read((char*)v.data(),4*n);assert(i);};
        int n=0;Frame f;
        while(i.read((char*)&f,sizeof(f))){
            auto& r=db.at(f);assert(r.core.possible&&!r.done);r.done=true;
            read(r.bad[0]);read(r.bad[1]);
            if(!(f.flags[0]&8)){read(post[f].gaps);post[f].complete=true;}
            ++n;
        }
        assert(i.eof()&&!i.gcount()&&n==13728);loadMeet();
    }
}
