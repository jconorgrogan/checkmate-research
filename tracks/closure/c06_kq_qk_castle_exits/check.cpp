#include "common.hpp"
#include "post.hpp"
#include "joins.hpp"
#include "extra.hpp"
Position forward(Position p,string moves){
    istringstream in(moves);string u;
    while(in>>u){
        bool ok=false;
        for(auto m:p.legal_moves())if(m.to_uci()==u){p=p.make_move_unchecked(m);ok=true;break;}
        assert(ok);
    }
    return p;
}
int main(int argc,char** argv){
    tables();
    map<string,int> certified;ifstream f("out/long.candidates");assert(f);
    ofstream o("out/long.tsv");string l;
    while(getline(f,l)){
        auto r=fields(l);auto p=Position::from_fen(r.at(5));bool inside=false;
        int bits=lookup(p,&inside);assert(inside);
        auto y=forward(p,r.at(6));assert(y.castling==1&&y.fen4()==r[4]&&!y.is_checkmate());
        certified[r[4]]|=bits;o<<bits<<'\t'<<l<<'\n';
    }
    map<int,int> n;for(auto& [y,b]:certified)++n[b];
    for(auto [b,k]:n)cout<<"long mask "<<b<<" targets "<<k<<endl;
    ifstream extra("out/six.tsv");
    if(extra)while(getline(extra,l)){
        auto r=fields(l);auto p=Position::from_fen(r[1]);
        assert(lookup(p)==3-stoi(r[0])&&forward(p,r[2]).fen4()==r[3]);
    }
    for(int i=1;i<argc;i++){
        ifstream in(argv[i]);assert(in);U rows=0,open=0;
        while(getline(in,l)){
            auto r=fields(l);int s=stoi(r[1]);auto x=Position::from_fen(r[2]);
            auto y=forward(x,r[3]);++rows;
            assert(x.castling==9&&y.castling==(x.turn?1:8)&&y.fen4()==r[4]&&!y.is_checkmate());
            if(r[5]=="open"){open++;continue;}
            auto base=Position::from_fen(r[6]);
            if(base.castling==9)assert(lookup(base)&(2>>s));else assert(afterHas(base));
            assert(forward(base,r.size()>7?r[7]:"").state_key()==y.state_key());
        }
        cout<<argv[i]<<" rows "<<rows<<" open "<<open<<endl;
        assert(!open);
    }
}
