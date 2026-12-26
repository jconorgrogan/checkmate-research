// S03 mixed-wing adaptation of Phase 3 A01, with both starter bits.
#pragma once
// Universal geometry check independent of sampling. Remove optional
// blockers, retain both fixed armies and each mandatory seal. Every
// source occupancy is a refinement of one of these cases. A quiet N
// move cannot vacate a sealed corner because both destinations are full.
void coverTemplates(){
    U frames=0,pushes=0,takes=0,jumps=0,rooks=0;
    auto has=[](const Frame& g){assert(db.contains(g));};
    for(auto& [f,r]:db){
        if(!r.core.possible) continue;
        ++frames;
        Position p=f.base();
        U fixed=p.occ_all,seal=r.core.seal;
        U immobile=fixed|seal|guard(seal);
        assert(!(fixed&(seal|guard(seal))));
        for(Color c:{WHITE,BLACK}){
            int d=c==WHITE?8:-8;
            for(U a=p.pieces(c,BISHOP)|p.pieces(c,QUEEN);a;){
                int s=pop(a);
                assert(!(ray(p.piece_type_at(s),s,fixed)&~p.occ[c]));
            }
            U wing=side(zone(c),c);
            U rr=(seal&wing)?(guard(seal)&wing):(wing&~immobile);
            assert(rr);
            for(U a=rr;a;){
                int s=pop(a);
                U dest=rook_attacks(s,immobile)&~p.occ[c];
                assert(!(dest&~wing)&&!(dest&fixed));
                assert(!(seal&wing)||!(dest&~seal));
                if(dest&&f.n[!c]){
                    Frame g=f; --g.n[!c]; has(g); ++rooks;
                }
            }
            for(U a=f.p[c];a;){
                int s=pop(a);
                assert(sq_rank(s^flip(c))<=3);
                for(int k=1;k<=(sq_rank(s^flip(c))==1?2:1);++k){
                    int b=s+k*d;
                    if(immobile&bit(b)) break;
                    Frame g=f; g.p[c]^=bit(s)|bit(b); has(g); ++pushes;
                    if(k==2) assert(!(pawn_attacks(c,b-d)&f.p[!c]));
                }
                U diag=pawn_attacks(c,s);
                if(diag&p.occ[!c]) assert(!f.n[0]&&!f.n[1]);
                if(f.n[!c]) for(U a2=diag&~immobile;a2;){
                    int b=pop(a2);
                    Frame g=f; --g.n[!c]; g.p[c]^=bit(s)|bit(b); has(g); ++takes;
                }
            }
            if(!f.n[c]) continue;
            for(U a=~immobile|seal;a;){
                int s=pop(a);
                U dest=knight_attacks(s);
                if(seal&bit(s)) assert(!(dest&~fixed));
                for(U b=dest&~p.occ[c];b;){
                    int t=pop(b);
                    if(t==home(!c)||t==locked(!c)) continue;
                    ++jumps;
                    Frame g=f;
                    if(f.p[!c]&bit(t)){
                        g.p[!c]^=bit(t); has(g);
                    }else if(fixed&bit(t)){
                        int u=t^flip(!c);
                        assert(u==C1||u==D1||u==F1);
                        g.flags[!c]^=u==C1?2:u==D1?4:8;
                        has(g);
                    }else{
                        if(bit(t)&side(zone(!c),!c)){
                            Frame h=f; h.flags[!c]^=1; has(h);
                        }
                        if(f.n[!c]){--g.n[!c]; has(g);}
                    }
                }
            }
        }
    }
    cout<<"universal templates "<<frames<<" pushes "<<pushes<<" pawn captures "
        <<takes<<" knight destinations "<<jumps<<" rook captures "<<rooks<<endl;
}
