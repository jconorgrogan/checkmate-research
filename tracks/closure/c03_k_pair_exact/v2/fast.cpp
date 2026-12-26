#define main solver_main
#include "solve.cpp"
#undef main
#include <iomanip>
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
 ofstream w("proofs.tsv");assert(w);
 for(auto& t:cases){
    auto p=t.p;
    assert(!epPawns(p)&&!inCore(p)&&p.ep_square==NO_SQ);
    int i=int(&t-cases.data())+1;
    auto a=elapsed();
    assert(promotionRun(p,2-t.s));
    double us=(elapsed()-a)*1e6;
    Cert proof;
    assert(promotionRun(p,2-t.s,&proof)&&lookup(proof.base)==3);
    w<<proof.base.fen4()<<'\t'<<lookup(proof.base)<<'\t'<<moves(proof.moves)<<'\t'<<p.fen4()<<endl;
    Position q=proof.base;
    for(auto m:proof.moves){assert(q.is_legal(m));q=q.make_move_unchecked(m);}
    assert(q.state_key()==p.state_key());
    auto blocked=p;
    blocked.put_piece(p.has_piece(A3)?A5:B5,BLACK,KNIGHT);
    assert(!promotionRun(blocked,2-t.s));
    auto wrong=p;wrong.turn=BLACK;assert(!promotionRun(wrong,2-t.s));
    wrong=p;wrong.ep_square=D6;assert(!promotionRun(wrong,2-t.s));
    a=elapsed();
    for(int k=0;k<10000;++k)assert(promotionRun(p,2-t.s));
    double avg=(elapsed()-a)*100;
    cout<<"case "<<i<<" first_us "<<us<<" mean_us "<<avg<<" plies "<<proof.moves.size()<<endl;
 }
 batch=cases;auto start=elapsed();drain();
 cout<<"drain_us "<<(elapsed()-start)*1e6<<" paired "<<paired<<" visits "<<visits<<" retries "<<retries<<endl;
 assert(queries==6&&paired==6&&visits==0&&retries==0&&leaks.empty()&&!total.opens);
 if(argc>1&&string(argv[1])=="budget")for(auto& t:cases){
    memo=ProofTable{};
    for(size_t budget:{100000,1000000}){
        auto a=elapsed();auto ans=search(t.p,1<<t.s,budget,ANY);
        cout<<"case "<<(&t-cases.data()+1)<<" budget "<<budget<<" visits "<<ans.count<<" sec "<<elapsed()-a<<endl;
        assert(!ans.complete);
    }
 }
}
