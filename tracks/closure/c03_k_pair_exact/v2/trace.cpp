#define main solver_main
#include "solve.cpp"
#undef main
#include <iomanip>
void trace(Position y,int missing,Mode mode,const Cert& proof){
    vector<Diagram> path{Diagram(proof.base)};
    Position q=proof.base;
    for(auto m:proof.moves){q=q.make_move_unchecked(m);path.emplace_back(q);}
    reverse(path.begin(),path.end());
    int reached=0,expanded=0,depth=0,unpromote=0,cut=INT_MIN;
    if(y.ep_square!=NO_SQ)mode=FORCED;
    struct Node{Position p;size_t parent;Move m,ep;bool two;int depth;};
    deque<Node> nodes{{y,0,{}, {},false,0}};
    multimap<int,size_t> work{{0,0}};
    unordered_set<Diagram,DiagramHash> seen;
    for(int fuel=0;fuel<2048&&!work.empty();++fuel){
        size_t idx=work.begin()->second;work.erase(work.begin());
        auto& n=nodes[idx];
        depth=max(depth,n.depth);
        for(int k=1;k<int(path.size());++k)if(path[k]==Diagram(n.p))expanded=max(expanded,k);
        
        bool hit=reverseEdges(n.p,idx?ANY:mode,[&](const Arc& a){
            unpromote+=a.m.promo!=NONE;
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
                for(int k=1;k<int(path.size());++k)if(path[k]==Diagram(a.p)&&k>reached){reached=k;cut=score;}
                work.emplace(score,nodes.size());
                nodes.push_back({a.p,idx,a.m,a.ep,a.two,n.depth+1});
            }
            return false;
        });
        assert(!hit);
    }
    cout<<"depth "<<depth<<" unpromotions "<<unpromote<<" proof_generated "<<reached<<" proof_expanded "<<expanded<<" score "<<cut<<" queued_at_or_better "<<distance(work.begin(),work.upper_bound(cut))<<endl;
}

vector<Task> cases;
bool needed(const Frame& f){
 for(auto& t:cases){auto& p=t.p;
 if((f.p[0] & (BB_RANK_2^bit(A2)))!=(BB_RANK_2^bit(A2)))continue;
 auto bp=p.pieces(BLACK,PAWN);
 if((bp&BB_RANK_7&~f.p[1])||(f.p[1]&~(BB_RANK_7|bp)))continue;
 if(f.flags[1]!=31||f.n[1]<popcount(p.pieces(BLACK,KNIGHT))||!(f.flags[0]&2))continue;
 if((p.pieces(WHITE,QUEEN)&&!(f.flags[0]&4))||((p.pieces(WHITE,BISHOP)&bit(F1))&&!(f.flags[0]&8)))continue;
 return true;
 }return false;
}
int main(int argc,char** argv){
 ifstream input("six.txt");int s;string fen;
 while(input>>s&&getline(input,fen)){auto p=Position::from_fen(fen.substr(1));assert(p.fen4()==fen.substr(1));cases.push_back({p,s,2,{}});}assert(cases.size()==6);
 configs();build();danger=knight_attacks(E1)|knight_attacks(F1)|knight_attacks(G1);cornerThreat=knight_attacks(H1);
 for(auto& [l,g]:jobs)erase_if(g,[](Job* j){return !needed(j->first);});
 if(argc>1&&string(argv[1])=="plan"){plan();return 0;}
 for(bool core:{true,false})for(auto& item:jobs){int l=item.first;auto& g=item.second;if(g.empty())continue;
 #pragma omp parallel for schedule(dynamic,1)
 for(int i=0;i<int(g.size());++i){auto& j=*g[i];if(!selected(j.second.core,core))continue;
 Stats st;if(core)solve<true>(j,st);else solve<false>(j,st);assert(st.cells==products(j.first));}
 cout<<"prep "<<core<<" layer "<<l<<" "<<g.size()<<" "<<elapsed()<<endl;
 }
 cout<<fixed<<setprecision(6);
 for(auto& t:cases){
    auto p=t.p;
    assert(!epPawns(p)&&!inCore(p)&&p.ep_square==NO_SQ);
    int i=int(&t-cases.data())+1;
    auto a=elapsed();
    assert(promotionRun(p,2-t.s));
    double us=(elapsed()-a)*1e6;
    Cert proof;
    assert(promotionRun(p,2-t.s,&proof)&&lookup(proof.base)==3);
    cout<<"case "<<i<<" ";trace(p,2-t.s,ANY,proof);(void)us;
 }
}
