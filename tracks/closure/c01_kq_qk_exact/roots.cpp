// Fresh FIFO per former open occurrence. No envelope or cross-root cache.
#include "common.hpp"
struct Visit {Diagram key; uint32_t child; Move m,ep; bool two;};
int main(int argc,char**argv){
    size_t cap=argc>1?stoull(argv[1]):3000000;
    root.castling=clan;configs();build();sweep(true);
    ifstream f("input/checkpoint_open.tsv");string line;
    ofstream out("out/recheck.tsv");assert(f&&out);
    out<<"depth\tbit\tfen\tmask\tdequeued\tqueued\tbase\tline\n";
    int count=0,unknown=0;
    while(getline(f,line)){
        auto r=fields(line);auto p=Position::from_fen(r.at(3));assert(!epPawns(p));
        int bit=stoi(r[1]);assert(bit==1||bit==2);
        ProofTable seen;vector<Visit> q;
        q.push_back({Diagram(p),0,{}, {},false});seen[q[0].key]=1;
        string start,path;size_t h=0;
        while(h<q.size()&&h<cap&&start.empty()){
            auto y=unpack(q[h].key);
            reverseEdges(y,ANY,[&](const Arc& a){
                auto d=Diagram(a.p);if(seen.find(d))return false;
                seen[d]=1;bool core=false;int mask=lookup(a.p,&core);
                if(core&&!(mask&(3-bit)))return false;
                q.push_back({d,uint32_t(h),a.m,a.ep,a.two});
                if(!core)return false;
                auto t=a.p;start=t.fen4();
                for(size_t j=q.size()-1;j;j=q[j].child){
                    auto go=[&](Move m){assert(t.is_legal(m));t=t.make_move_unchecked(m);path+=m.to_uci()+" ";};
                    go(q[j].m);if(q[j].two)go(q[j].ep);
                }
                assert(t.state_key()==p.state_key());return true;
            },h==0);
            ++h;
        }
        int result=!start.empty()?3:h==q.size()?bit:0;
        unknown+=!result;
        out<<r[0]<<'\t'<<bit<<'\t'<<r[3]<<'\t'<<result<<'\t'<<h<<'\t'<<q.size()<<'\t'<<start<<'\t'<<path<<endl;
        cout<<"root "<<++count<<" result "<<result<<" popped "<<h<<" queued "<<q.size()<<" elapsed "<<elapsed()<<endl;
    }
    out.close();assert(out&&count==33);cout<<"roots open "<<unknown<<endl;return unknown?2:0;
}
