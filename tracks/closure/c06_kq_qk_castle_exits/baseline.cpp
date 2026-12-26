// Restrict any complete or partially resumed S3 ledger to the old frontier.
// Depth 0 is unchanged. BFS visits precisely the descendants with a known
// single-starter path bypassing all 33 omitted occurrences.
#include "common.hpp"
using Row=array<U,5>;
int main(int argc,char**argv){
    assert(argc==2);ifstream f(argv[1],ios::binary);assert(f);
    vector<Row> rows;unordered_map<StateKey,int,StateKeyHash> index;
    auto pos=[](const Row& r){Diagram d;d.a=r[0];d.b=r[1];d.c=r[2];d.w=r[3];return unpack(d,int(r[4]&255)-1);};
    set<int> skip;map<string,int> old;string line;
    ifstream g("input/checkpoint_open.tsv");while(getline(g,line)){auto r=fields(line);old.emplace(r[3],stoi(r[1])-1);}
    assert(old.size()==33);
    vector<int> q;
    for(Row r;f.read((char*)r.data(),40);){
        auto p=pos(r);
        int i=rows.size();assert(index.emplace(p.state_key(),i).second);
        if((r[4]>>9)==0)q.push_back(i);
        if(old.contains(p.fen4())){assert(old.at(p.fen4())==int((r[4]>>8)&1));skip.insert(i);}
        rows.push_back(r);
    }
    assert(f.eof()&&!f.gcount()&&q.size()==365366);
    vector<int> depth(rows.size(),-1);for(int i:q)depth[i]=0;
    map<int,Counts> seen;
    for(size_t j=0;j<q.size();j++){
        int i=q[j];auto p=pos(rows[i]);int s=(rows[i][4]>>8)&1;
        seen[depth[i]].add(s,p.turn);
        for(auto m:p.legal_moves()){
            auto y=p.make_move_unchecked(m);if(y.castling!=9)continue;
            auto it=index.find(y.state_key());if(it==index.end())continue;
            int k=it->second;assert(((rows[k][4]>>8)&1)==s);
            if(!skip.contains(k)&&depth[k]<0){depth[k]=depth[i]+1;q.push_back(k);}
        }
    }
    for(auto& [d,c]:seen)c.dump(cout,"depth"+to_string(d));
    cout<<"read "<<rows.size()<<" withheld roots "<<skip.size()<<" recovered "<<q.size()<<endl;
    assert(q.size()==638770);
    ifstream summary("input/checkpoint_summary.tsv");int n=0;
    while(getline(summary,line)){
        auto r=fields(line);if(!r[1].starts_with("depth"))continue;
        auto& v=seen.at(stoi(r[1].substr(5))).v[r[0]=="6"];
        assert(v[0]==stoull(r[2])&&v[1]==stoull(r[3]));++n;
    }
    assert(n==16);
    ofstream o("out/baseline.bin",ios::binary);
    for(int i:q){auto r=rows[i];r[4]=(r[4]&511)|(U(depth[i])<<9);o.write((char*)r.data(),40);}
    o.close();assert(o);
}
