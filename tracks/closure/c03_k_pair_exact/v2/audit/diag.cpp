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
 checking=true;cout<<fixed<<setprecision(6);
 for(auto& t:cases){auto p=t.p;memo=ProofTable{};auto a=elapsed();bool hit=replacement(p,2-t.s)||detour(p,2-t.s,ANY);auto b=elapsed();
 cout<<"case "<<(&t-cases.data()+1)<<" hit "<<hit<<" ms "<<(b-a)*1000<<endl;
 auto ans=search(p,1<<t.s,cap,ANY);cout<<"mask "<<ans.mask<<" count "<<ans.count<<" complete "<<ans.complete<<" sec "<<elapsed()-b<<" KiB "<<peakKiB()<<endl;}
}
