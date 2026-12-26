#define main solver_main
#include "../solve.cpp"
#undef main
#include "../plan.hpp"
int main(){
 configs();build();plan();
 danger=knight_attacks(E1)|knight_attacks(F1)|knight_attacks(G1);
 cornerThreat=knight_attacks(H1);
 for(bool core:{true,false}) for(auto& it:jobs){int layer=it.first;auto& group=it.second;
    if(layer>1)break;
    #pragma omp parallel for schedule(dynamic)
    for(int ii=0;ii<int(group.size());++ii){auto j=group[ii];
        if(!selected(j->second.core,core))continue;
        Stats st;
        if(core)solve<true>(*j,st);else solve<false>(*j,st);
        assert(st.cells==products(j->first));
        #pragma omp critical
        cerr<<j->first.base().fen4()<<" "<<st.singles<<" holes "<<st.holes<<" cells "<<st.cells<<" sec "<<elapsed()<<endl;
    }
 }
}
