#pragma once
// Choose rook squares first. Their wings and the black king area
// are disjoint, so the number of free knight squares is constant.
U products(const Frame& f){
    auto fixed=f.base().occ_all;
    U count=1;
    for(Color c:{WHITE,BLACK}){
        int free=64-popcount(fixed);
        auto choose=[&](U m){int n=popcount(m&~fixed);assert(n);count*=n;--free;};
        if(c==BLACK)choose(bit(D8)|bit(E8));
        if(f.flags[c]&1)choose(side(zone,c));
        if(f.flags[c]&16)choose(rightWing);
        if(f.n[c])count*=free;
        if(f.n[c]==2)count=count*(free-1)/2;
    }
    return count;
}
bool selected(const Core& c,bool core){return core?c.possible:(!c.possible||c.seal);}
void plan(){
    for(bool core:{true,false}){
        U n=0,cells=0,peak=0,layers=0;
        for(auto& [layer,group]:jobs){
            U w=0,k=0;
            for(auto j:group)if(selected(j->second.core,core)){
                U a=products(j->first);peak=max(peak,a);w+=a;++k;
            }
            if(!k)continue;
            cells+=w;n+=k;++layers;
            cout<<(core?"core ":"fringe ")<<layer<<" jobs "<<n<<" products "<<cells<<" delta "<<w<<'\n';
        }
        cout<<"plan layers "<<layers<<" jobs "<<n<<" products "<<cells<<" max "<<peak<<" cell "<<sizeof(Cell)<<" position "<<sizeof(Position)<<endl;
    }
}
