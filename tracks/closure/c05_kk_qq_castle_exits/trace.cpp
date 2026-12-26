// Regenerate the first transmitting edge of each post-table bit.
// Run with a list of normalized post FEN4s or all witness ledgers.
#define TRACE
#include "common.hpp"
#include "post.hpp"
#include "cache.hpp"
struct Task{Position p;string target;vector<Move> reversePath;};
unordered_map<Frame,vector<Task>,FH> tasks;
ofstream paths;
U complete=0;
void addTask(Task&& a){
    Frame f;assert(afterHas(a.p,&f));
    tasks.at(f).push_back(std::move(a));
}
void extractPaths(const Frame& f,const Position& fixed,const Axis& w,const Axis& b,const Parents& parents,const vector<Byte>& reached){
    vector<Task> local;
    {lock_guard lock(outputMutex);local.swap(tasks.at(f));}
    auto& x=w.v;auto& y=b.v;int m=y.size();
    array<int,16384> wi{},bi{};
    for(int i=0;i<int(x.size());i++)wi[enc(0,x[i].n)|(rid(x[i].r,WHITE)<<12)]=i;
    for(int i=0;i<m;i++)bi[enc(0,y[i].n)|(rid(y[i].r,BLACK)<<12)]=i;
    for(auto& a:local){
        auto& p=a.p;
        int k=wi[enc(0,p.pieces(WHITE,KNIGHT))|(rid(p.pieces(WHITE,ROOK)^bit(F1),WHITE)<<12)]*m+
              bi[enc(0,p.pieces(BLACK,KNIGHT))|(rid(p.pieces(BLACK,ROOK)^bit(H8),BLACK)<<12)];
        while(true){
            Color t=p.turn;auto& l=x[k/m];auto& h=y[k%m];
            assert(reached[k]&bit(t));
            assert(p.state_key()==board(fixed,l,h,t).state_key());
            int e=parents[k][t];
            if(!e){
                string line=a.target+"\t"+p.fen4()+"\t";
                for(auto it=a.reversePath.rbegin();it!=a.reversePath.rend();++it)line+=it->to_uci()+" ";
                lock_guard lock(outputMutex);paths<<line<<'\n';++complete;break;
            }
            Position q;Move move;
            if(e==1){
                assert(pawnEntry(p,&q,&move));
            }else{
                auto& u=t?l:h;
                k=t?u.pred[e-2]*m+k%m:k-k%m+u.pred[e-2];
                q=board(fixed,x[k/m],y[k%m],!t);
                move=Move(countr_zero(q.occ_all&~p.occ_all),countr_zero(p.occ_all&~q.occ_all));
            }
            assert(q.is_legal(move)&&q.make_move_unchecked(move).state_key()==p.state_key());
            a.reversePath.push_back(move);p=q;
            if(e==1){
                Frame prev;assert(afterHas(p,&prev)&&prev.layer()<f.layer());
                lock_guard lock(outputMutex);addTask(std::move(a));break;
            }
        }
    }
}
int main(int argc,char**argv){
    configs();clan=5;cachePost(false);build();
    for(auto& [f,p]:post)tasks.try_emplace(f);
    unordered_set<string> unique;
    auto add=[&](string fen){
        if(unique.insert(fen).second)addTask({Position::from_fen(fen),fen,{}});
    };
    if(argc>1){string line;while(getline(cin,line))add(line);paths.open(argv[1]);}
    else{
        for(string name:{"joins","joins2","joins3","joins4","joins5"}){
            ifstream in("out/"+name+".tsv");assert(in);string line;
            while(getline(in,line))add(fields(line).at(2));
        }
        paths.open("out/stems.tsv");
    }
    cout<<"unique "<<unique.size()<<endl;
    for(auto it=jobs.rbegin();it!=jobs.rend();++it){
        vector<Job*> todo;
        for(auto j:it->second)if(tasks.contains(j->first)&&!tasks.at(j->first).empty())todo.push_back(j);
        parallel(todo.size(),[&](int i,int){Audit a;proveFrame(*todo[i],a);});
        cout<<it->first<<" frames "<<todo.size()<<" completed "<<complete<<" seconds "<<elapsed()<<endl;
    }
    assert(paths&&complete==unique.size());
}
