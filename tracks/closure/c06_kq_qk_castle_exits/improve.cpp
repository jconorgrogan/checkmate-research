#include "common.hpp"
#include "post.hpp"
#include "joins.hpp"
#include "extra.hpp"
#include "prior.hpp"
#include "repair.hpp"
bool findProof(const Event& e,Proof& pr,int level){
    auto y=e.p.make_move_unchecked(e.m);
    if(shuttle(y,pr,0)||prior(e,pr))return true;
    if(!e.p.turn){
        for(int fac:{2,16}){
            Repair r;r.factor=fac; Join fix;
            if(r.run(y,fix,level?5000:240)&&replay(fix.base,fix.path,y)){
                pr={"repair",fix.base,fix.path,false};return true;
            }
        }
    }
    Join j;
    if(!e.p.turn&&j.run(y,9,15000)){pr={"post",j.base,j.path,false};return true;}
    if(shuttle(y,pr,400))return true;
    if(level>1&&prove(e,pr))return true;
    return false;
}
int main(int argc,char**argv){
    assert(argc>=3);tables();if(argc==3&&string(argv[1])=="cache")return 0;
    ifstream in(argv[1]);ofstream out(argv[2]);assert(in&&out);
    vector<string> lines;string l;while(getline(in,l))lines.push_back(l);
    int level=argc>3?stoi(argv[3]):0;
    #pragma omp parallel for schedule(dynamic,8) num_threads(4)
    for(size_t i=0;i<lines.size();i++){
        auto r=fields(lines[i]);if(r[5]!="open")continue;
        Position p=Position::from_fen(r[2]);Event e{p,p.turn?Move(E8,C8):Move(E1,G1),stoi(r[1]),r[0]};
        assert(e.m.to_uci()==r[3]&&p.is_legal(e.m));auto y=p.make_move_unchecked(e.m);assert(y.fen4()==r[4]);
        Proof pr;if(!findProof(e,pr,level))continue;
        assert(!pr.reflect&&replay(pr.base,pr.path,y));
        if(pr.base.castling==9)assert(classify(pr.base,1<<e.s,200000,ANY).mask==3);
        else assert(afterHas(pr.base));
        ostringstream o;for(int j=0;j<5;j++)o<<r[j]<<'\t';
        o<<pr.rule<<'\t'<<pr.base.fen4()<<'\t';for(auto m:pr.path)o<<m.to_uci()<<' ';
        lines[i]=o.str();
    }
    map<string,int> n;
    for(auto& l:lines){++n[fields(l)[5]];out<<l<<'\n';}
    out.close();assert(out);for(auto& [k,x]:n)cout<<k<<' '<<x<<endl;
}
