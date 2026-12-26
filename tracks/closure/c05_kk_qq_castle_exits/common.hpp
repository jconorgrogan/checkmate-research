#pragma once
#include "sweep.hpp"
#include "coverage.hpp"
using Pair=array<U,2>;
vector<string> fields(const string& line){
    vector<string> v; istringstream in(line);
    for(string t;getline(in,t,'\t');)v.push_back(t);
    return v;
}
struct Counts{
    Pair v[2]{};
    void add(int s,int t,U n=1){v[s][s^t]+=n;}
    void dump(ostream& o,string name)const{
        for(int s:{0,1}){
            U w=v[s][0],b=v[s][1];
            o<<(clan)<<'\t'<<name<<'\t'<<w<<'\t'<<b<<'\t'<<w+b<<'\t'<<((w+b)&1)<<endl;
        }
    }
};
Counts r1[2],v5,dp,fam1;
vector<Position> meetings,knightless;
void loadMeet(){
    ifstream in("input/r2_full.tsv");assert(in);
    string line;getline(in,line);
    while(getline(in,line)){
        if(!line.starts_with(to_string(clan)+"\t"))continue;
        auto r=fields(line);
        auto p=Position::from_fen(r.at(6));int m=stoi(r[4]);
        assert(p.castling==clan&&m==(stoi(r[5])?3:1<<stoi(r[2])));
        assert(meet.emplace(p.state_key(),m).second);
        meetings.push_back(p);
        if(m!=3)v5.add(m-1,p.turn);
    }
    if(clan==10)return;
    assert(meet.size()==6400);
    for(auto& v:v5.v)assert(v[0]==640&&v[1]==640);
}
U forwardCount[2][2]{};
void sweep(bool core){
    ofstream walks,raw;
    if(!core){walks.open("out/walks.tsv");raw.open("out/raw-seeds.txt");}
    U frames=0,cells=0,bad=0,single=0;
    for(auto &[layer,g]:jobs){
        vector<Job*> work;
        for(auto j:g){
            auto& h=j->second.core;
            if(core?h.possible:(!h.possible||h.seal))work.push_back(j);
        }
        if(work.empty())continue;
        Stats stats[NT];
        parallel(work.size(),[&](int k,int id){
            auto& s=stats[id];
            if(core)solve<true>(*work[k],s);else solve<false>(*work[k],s);
        });
        for(auto& s:stats){
            for(int g:{0,1})for(int t:{0,1})forwardCount[g][t]+=s.exits[g][t];
            frames+=s.frames;cells+=s.cells;bad+=s.holes;single+=s.singles;
            for(int a:{0,1})for(int b:{0,1})for(int t:{0,1}){
                r1[b].add(a,t,s.total[a][b].legal[t]);dp.add(a,t,s.total[a][b].dp[t]);
            }
            knightless.insert(knightless.end(),s.bare.begin(),s.bare.end());
            for(auto [f,k]:s.rawRoots)raw<<decode(*f,k).fen4()<<'\n';
            for(auto& [name,p]:s.paths){
                walks<<name<<'\t'<<p.from.fen4()<<'\t';
                for(auto m:p.path)walks<<m.to_uci()<<' ';
                walks<<'\t'<<p.to.fen4()<<'\n';
            }
        }
        cout<<(core?"Core ":"Envelope ")<<layer<<" frames "<<frames<<" products "<<cells<<" misses "<<bad<<" singles "<<single<<" elapsed "<<elapsed()<<endl;
    }
    if(!core){walks.close();raw.close();assert(walks&&raw);return;}
    r1[0].dump(cout,"V4");r1[1].dump(cout,"patch");
    if(clan==9){
        assert((r1[0].v[0]==Pair{737245460,737236536}&&r1[0].v[1]==Pair{737234320,737247632}));
        for(auto& v:r1[1].v)assert((v==Pair{1137732,1137748}));
        /* groups audited separately */
    }else if(clan==10){
        for(int s:{0,1}){
            assert((r1[0].v[s]==Pair{348649022,348647918}));
            assert((r1[1].v[s]==Pair{553864,553856}));
        }
        /* groups audited separately */
    }else for(int s:{0,1}){
        assert((r1[0].v[s]==Pair{1557713536,1557709040}));
        assert((r1[1].v[s]==Pair{2336336,2336304}));
    }
    for(auto& p:knightless)for(auto m:p.legal_moves())if(p.piece_type_at(m.from)==PAWN&&p.piece_type_at(m.to)==PAWN){
        auto q=p.make_move_unchecked(m);
        assert(q.castling==clan&&(meet.at(q.state_key())&lookup(p)));
    }
}
Position unpack(Diagram d,int ep=NO_SQ){
    Position p;
    p.turn=d.w&bit(E1)?WHITE:BLACK;p.castling=clan;p.ep_square=ep;
    d.w|=bit(E1);
    for(U a=d.a|d.b|d.c;a;){
        int i=pop(a);
        int t=((d.a>>i)&1)+2*((d.b>>i)&1)+4*((d.c>>i)&1);
        p.put_piece(i,(d.w&bit(i))?WHITE:BLACK,PieceType(t));
    }
    assert(p.clean_castling_rights()==clan&&p.effective_ep_square()==ep);
    return p;
}
