#pragma once
// S03 paired-destination traversal. Work in White-castler orientation.
// Both roots are certified at both turns. Never use a missed entry as
// evidence against reachability. This table proves positive joins only.
struct Post{vector<uint32_t> gaps; bool complete=false;};
unordered_map<Frame,Post,FH> post;
ofstream seedOut,walkOut,failOut,castleOut;
struct Audit{
    U n[2]{},joined[2]{};
    vector<pair<Position,int>> rest;
    vector<pair<Position,int>> sample;
};
bool afterHas(const Position& p, Frame* frame=nullptr){
    if(p.castling!=clan-1||p.ep_square!=NO_SQ||
       p.pieces(WHITE,KING)!=bit(G1)||!(p.pieces(WHITE,ROOK)&bit(F1))||
       p.pieces(BLACK,KING)!=bit(E8)||p.in_check(WHITE)||p.in_check(BLACK))return false;
    Frame f;U r[2],n[2];
    for(Color c:{WHITE,BLACK}){
        int fix=c==WHITE?F1:locked(BLACK);
        r[c]=p.pieces(c,ROOK)^bit(fix);n[c]=p.pieces(c,KNIGHT);
        if(popcount(r[c])!=1||!(r[c]&side(zone(c),c))||popcount(n[c])>2)return false;
        U b=side(p.pieces(c,BISHOP),c),q=side(p.pieces(c,QUEEN),c);
        if((b&~(bit(C1)|bit(F1)))||(q&~bit(D1)))return false;
        f.flags[c]=1+2*int(bool(b&bit(C1)))+4*int(bool(q))+8*int(bool(b&bit(F1)));
        f.n[c]=popcount(n[c]);f.p[c]=p.pieces(c,PAWN);
    }
    if(frame)*frame=f;
    auto it=post.find(f);if(it==post.end()||!it->second.complete)return false;
    auto& v=it->second.gaps;
    return !binary_search(v.begin(),v.end(),code(r[0],n[0],r[1],n[1],p.turn));
}
bool pawnEntry(const Position& p,Position* parent=nullptr,Move* move=nullptr){
    Color c=!p.turn;int d=c==WHITE?8:-8;
    for(U a=p.pieces(c,PAWN)&~side(BB_RANK_2,c);a;){
        int to=pop(a);
        for(U t=(pawn_attacks(!c,to)|bit(to-d))&~p.occ_all;t;){
            int from=pop(t);Position q=p;q.turn=c;
            q.remove_piece(to);q.put_piece(from,c,PAWN);
            if(from!=to-d)q.put_piece(to,!c,KNIGHT);
            if(!afterHas(q))continue;
            Move m(from,to);
            if(parent){*parent=q;*move=m;}
            assert(q.is_legal(m)&&q.make_move_unchecked(m).state_key()==p.state_key());
            return true;
        }
    }
    return false;
}
void seeds(Position a,Position target){
    for(Color t:{WHITE,BLACK})for(Color startTurn:{WHITE,BLACK}){
        a.turn=startTurn;target.turn=t;
        int b=lookup(a);assert(b==1||b==2);
        Position q=a;string line;
        auto play=[&](int i,int j){
            Move m(i,j);assert(q.is_legal(m));line+=m.to_uci()+" ";q=q.make_move_unchecked(m);
        };
        auto wait=[&](){if(q.has_piece(G8))play(G8,H6);else play(H6,G8);};
        if(startTurn==BLACK)wait();
        play(E1,G1);
        if(t==startTurn){
            for(auto [i,j]:{pair{G1,H1},pair{F1,E1},pair{E1,G1},pair{G1,F1},pair{H1,G1}}){
                wait();play(i,j);
            }
        }
        if(t==WHITE)wait();
        assert(q.state_key()==target.state_key());
        std::lock_guard guard(outputMutex);
        seedOut<<b<<'\t'<<a.fen4()<<'\t'<<line<<'\t'<<target.fen4()<<'\n';
    }
    a.turn=WHITE;int x=lookup(a);a.turn=BLACK;assert((x|lookup(a))==3);
}
using Parents=vector<array<Byte,2>>;
#ifdef TRACE
void extractPaths(const Frame&,const Position&,const Axis&,const Axis&,const Parents&,const vector<Byte>&);
#endif
void proveFrame(Job& j,Audit& a){
    auto& [f,r]=j;auto& result=post.at(f);
    Position pre=f.base(),fixed=pre;fixed.castling=clan-1;
    fixed.remove_piece(E1);fixed.remove_piece(H1);
    fixed.put_piece(G1,WHITE,KING);fixed.put_piece(F1,WHITE,ROOK);
    Axis w(f,fixed.occ_all,WHITE,true),b(f,fixed.occ_all,BLACK,true);
    int n=w.v.size(),m=b.v.size();
    vector<Byte> reached(n*m),tried(n*m);
    vector<int> holes;
#ifdef TRACE
    Parents parents(n*m);
#endif
    bool homePawns=pre.pieces(PAWN)==(BB_RANK_2|BB_RANK_7);
    auto stepCell=[&](int k,bool probe){
        auto& l=w.v[k/m];auto& h=b.v[k%m];
        int mask=reached[k];
        for(int t=0;t<2;++t)if(!(mask&(1<<t))){
            auto& u=t?l:h;
            for(int e=0;e<u.count;e++){
                int id=t?u.pred[e]*m+k%m:k-k%m+u.pred[e];
                if(reached[id]&(2>>t)){
#ifdef TRACE
                    parents[k][t]=e+2;
#endif
                    mask|=1<<t;break;}
            }
            if(probe&&!(mask&(1<<t))&&!(tried[k]&(1<<t))){
                tried[k]|=1<<t;
                if(pawnEntry(board(fixed,l,h,Color(t)))){
#ifdef TRACE
                    parents[k][t]=1;
#endif
                    mask|=1<<t;
                }
            }
        }
        reached[k]=mask;
    };
    for(int i=0;i<n;++i)for(int z=0;z<m;++z){
        auto& l=w.v[i];auto& h=b.v[z];
        if(l.check||h.check||(l.m&h.m))continue;
        int k=i*m+z;
        if(homePawns&&l.n==(bit(B1)|bit(F3))&&h.n==(bit(B8)|bit(G8))
           &&l.r==bit(A1)&&h.r==bit(wing(BLACK)^56)){
#ifndef TRACE
            seeds(board(pre,l,h,WHITE),board(fixed,l,h,BLACK));
#endif
            reached[k]=3;
        }
        stepCell(k,i<2||z<2||!(k%127));
        if(reached[k]!=3)holes.push_back(k);
    }
    bool changed=true;
    while(changed){
        changed=false;size_t head=0;
        for(int k:holes){
            int old=reached[k];stepCell(k,true);changed|=old!=reached[k];
            if(reached[k]!=3)holes[head++]=k;
        }
        holes.resize(head);
    }
#ifdef TRACE
    extractPaths(f,fixed,w,b,parents,reached);
    return;
#endif
    for(int k:holes)for(Color t:{WHITE,BLACK})if(!(reached[k]&(1<<t))){
        auto& x=w.v[k/m];auto& y=b.v[k%m];
        result.gaps.push_back(code(x.r,x.n,y.r,y.n,t));
    }
    sort(result.gaps.begin(),result.gaps.end());result.complete=true;
    // The destination axes already reserve f1/g1. Vacant e1/h1 makes
    // the inverse placement unique. No stationary slider or pawn can
    // hit e1/f1/g1 (Rg8 is behind g7). Test all three knight attacks.
    const U no=knight_attacks(E1)|knight_attacks(F1)|knight_attacks(G1);
    for(int i=0;i<n;++i)for(int z=0;z<m;++z){
        auto& x=w.v[i];auto& y=b.v[z];
        if(x.check||(y.n&no)||(x.m&y.m)||((x.n|y.n)&(bit(E1)|bit(H1)))||
           !r.core.contains(x.r|y.r,x.n|y.n))continue;
        int bits=r.get(x.r,x.n,y.r,y.n,WHITE);
        if(!bits)continue;
        assert(bits<3);
        int s=bits-1;
        ++a.n[s];
        if(reached[i*m+z]&2)++a.joined[s];
        else a.rest.emplace_back(board(pre,x,y,WHITE),s);
        if(a.n[s]%1000000==1){
            Position q=board(pre,x,y,WHITE);
            assert(q.is_legal(Move(E1,G1))&&lookup(q)==bits);
            a.sample.emplace_back(q,s);
        }
    }
}
Audit postPass(){
    for(auto& [f,r]:db)if(r.core.possible&&!(f.flags[0]&8))post.try_emplace(f);
    Audit all;
    for(auto& [layer,g]:jobs){
        vector<Job*> work;
        for(auto j:g)if(post.contains(j->first))work.push_back(j);
        if(work.empty())continue;
        Audit audit[NT];
        parallel(work.size(),[&](int i,int id){proveFrame(*work[i],audit[id]);});
        for(auto& a:audit){
            for(int s:{0,1}){all.n[s]+=a.n[s];all.joined[s]+=a.joined[s];}
            all.rest.insert(all.rest.end(),a.rest.begin(),a.rest.end());
            all.sample.insert(all.sample.end(),a.sample.begin(),a.sample.end());
        }
        cout<<"post "<<clan<<" layer "<<layer<<" castles "<<all.n[0]<<" "<<all.n[1]<<" residual "<<all.rest.size()<<" elapsed "<<elapsed()<<endl;
    }
    return all;
}
