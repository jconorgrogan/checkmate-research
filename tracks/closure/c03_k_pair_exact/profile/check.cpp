#define main c3_main
#include "../solve.cpp"
#undef main
int main(){
    games.open("out/games.tsv"); walks.open("out/walks.tsv");gaps.open("out/open.tsv");
    strippers();configs();build();
    danger=knight_attacks(E1)|knight_attacks(F1)|knight_attacks(G1);
    cornerThreat=knight_attacks(H1);
    pass(true,4);pass(false,4);direct();
    cout<<"partial: singles "<<singleN<<" direct "<<directN<<" retained "<<nLeaks<<" paired "<<paired<<" open "<<total.opens<<endl;
}
