#define main original_main
#include "solve.cpp"
#undef main
// Stop at a first exit only when a real core edge exists and the
// complete depth-zero list has no single starter for this key.
unordered_set<Key,Hash> single0;
bool directPair(const Position& p){
    Frame f;if(!extract(p,f)||!db.contains(f)||inCore(p)||single0.contains(Key(p)))return false;
    bool yes=false;
    entries(p,[&](const Position& q,Move m,int mask,bool core){
        if(!core||!mask)return false;
        assert(q.is_legal(m)&&q.make_move_unchecked(m).state_key()==p.state_key());
        return yes=true;
    });
    return yes;
}
#include <queue>
struct Path {Diagram d;int next; Move m,e;bool two;int dep;};
int score(const Position& p){
    int c=0;
    for(Color t:{WHITE,BLACK}){
        U paw=side(p.pieces(t,PAWN),t);
        c+=5*(8-popcount(paw))+3*popcount(inner&~paw)+2*(!cfg.contains(paw));
        U b=side(p.pieces(t,BISHOP),t);
        c+=4*popcount(b&~(bit(C1)|bit(F1)))+3*!(b&bit(C1));
        c+=3*bool(side(p.pieces(t,QUEEN),t)&~bit(D1));
        c+=popcount(paw&~BB_RANK_2);
    }
    if(!(p.pieces(WHITE,PAWN)&bit(G2))){
        U n=p.pieces(BLACK,KNIGHT);
        if(n&bit(G4))c-=8;
        else if(n&knight_attacks(G4))c-=5;
        else if(n&(knight_attacks(E5)|knight_attacks(F6)|knight_attacks(E3)))c-=2;
        if(p.pieces(WHITE,PAWN)&bit(G4))c-=12;
        if(p.pieces(WHITE,PAWN)&bit(G3))c-=9;
    }
    if(!(p.pieces(WHITE,PAWN)&bit(H2))&&(p.pieces(WHITE,PAWN)&bit(G2))){
        U n=p.pieces(BLACK,KNIGHT);
        if(n&bit(H4))c-=6;
        else if(n&knight_attacks(H4))c-=4;
        else if(n&(knight_attacks(F5)|knight_attacks(G6)|knight_attacks(F3)))c-=2;
        if(p.pieces(WHITE,PAWN)&bit(H4))c-=10;
    }
    return c;
}
thread_local string base,lineOut;
Answer test(const Position& p,int bit,size_t cap){
    vector<Path> q{{Diagram(p),0,{}, {},false,0}};
    unordered_set<Diagram,DiagramHash> seen{q[0].d};
    priority_queue<pair<int,int>> visit;
    visit.push({0,0});
    size_t h=0;
    base.clear();lineOut.clear();
    while(!visit.empty()&&h<cap){
        int j=-visit.top().second;visit.pop();
        Position y=j?unpack(q[j].d):p;
        ++h;
        if((lookup(y)&(3-bit))||directPair(y)){
            base=y.fen4();
            for(int k=j;k;k=q[k].next){
                auto go=[&](Move m){assert(y.is_legal(m));y=y.make_move_unchecked(m);lineOut+=m.to_uci()+" ";};
                go(q[k].m);if(q[k].two)go(q[k].e);
            }
            assert(y.state_key()==p.state_key());
            return {3,h,true};
        }
        if(inCore(y))continue;
        reverseEdges(y,!j&&epPawns(y)?(p.ep_square>=0?FORCED:LEGAL):ANY,[&](const Arc& a){
            Diagram d(a.p);
            if(seen.insert(d).second){
                int dep=q[j].dep+1;
                visit.push({-dep,-int(q.size())});
                q.push_back({d,j,a.m,a.ep,a.two,dep});
            }
            return false;
        },!j);
    }
    return {bit,h,visit.empty()};
}
// Check the whole continuation of the original 32 exclusive keys outside
// the core with no envelope and no proof cache inherited from solve.
#ifndef C1_CERT
int main(int argc,char** argv){
    size_t cap=argc>1?stoull(argv[1]):200000;
    root.castling=clan;configs();build();sweep(true);
    ifstream db0(argc>2?argv[2]:"out/mixed.bin",ios::binary);U row[5];
    while(db0.read((char*)row,40)&&!(row[4]>>9)){
        Diagram d;d.a=row[0];d.b=row[1];d.c=row[2];d.w=row[3];
        single0.emplace(unpack(d,int(row[4]&255)-1));
    }
    assert(single0.size()==365366);
    if(argc>3){
        ifstream old(argv[3]);assert(old);string r;getline(old,r);
        vector<string> v;
        ofstream ans("out/refined.tsv");ans<<r<<endl;
        while(getline(old,r))v.push_back(r);
        int miss=0;
        #pragma omp parallel for num_threads(3) schedule(dynamic,1) reduction(+:miss)
        for(size_t i=0;i<v.size();++i){
            auto t=fields(v[i]);if(t[5]!="0")continue;
            auto y=Position::from_fen(t[4]);auto a=test(y,stoi(t[1]),cap);
            if(!a.complete){
                ++miss;
                #pragma omp critical
                cout<<"pending "<<i<<" "<<t[3]<<" "<<elapsed()<<endl;
                continue;
            }
            stringstream o;
            for(int j=0;j<5;j++)o<<t[j]<<'\t';
            o<<a.mask<<'\t'<<t[6]<<'\t'<<a.count<<'\t'<<base<<'\t'<<lineOut;
            v[i]=o.str();
            #pragma omp critical
            cout<<i<<" "<<t[3]<<" "<<a.mask<<" "<<a.count<<" "<<elapsed()<<endl;
        }
        for(auto& x:v)ans<<x<<'\n';
        ans.close();assert(ans);cout<<"refine open "<<miss<<endl;return miss?2:0;
    }
    ifstream f("out/recheck.tsv");assert(f);
    ofstream o("out/branches.tsv");o<<"depth\tbit\tsource\tuci\tchild\tmask\tcore\tvisits\tbase\tline\n";
    string line;getline(f,line);
    auto add=[&](Position p,int b,int d){
        assert(!inCore(p)&&!p.is_checkmate()&&(b==1||b==2));
        if(ids.emplace(Key(p),int(leaks.size())).second)leaks.push_back({Key(p),b-1,d,false});
        else assert(leaks.at(ids.at(Key(p))).s==b-1);
    };
    while(getline(f,line)){
        auto r=fields(line);if(stoi(r[3])==3)continue;
        assert(stoi(r[3])==stoi(r[1])&&stoi(r[0])==2);
        add(Position::from_fen(r[2]),stoi(r[1]),2);
    }
    assert(leaks.size()==32);
    map<string,string> prior;
    if(auto file=getenv("PROVED")){
        ifstream earlier(file);assert(earlier);getline(earlier,line);
        while(getline(earlier,line)){auto v=fields(line);assert(prior.emplace(v[2]+" "+v[3],line).second);}
    }
    size_t n=0,gapsN=0;
    for(size_t i=0;i<leaks.size();i++){
        auto l=leaks[i];auto p=l.key.pos();int b=1<<l.s;
        for(auto m:p.legal_moves()){
            auto y=p.make_move_unchecked(m);if(y.castling!=9)continue;
            y.ep_square=y.effective_ep_square();
            auto old=prior.find(p.fen4()+" "+m.to_uci());
            if(old!=prior.end()){
                auto r=fields(old->second);assert(r[4]==y.fen4());
                if(r[5]!="0"||m.to==G2||m.to==H3){
                    o<<old->second<<endl;
                    ++n;
                    if(stoi(r[5])==b)add(y,b,l.depth+1);
                    if(r[5]=="0")++gapsN;
                    continue;
                }
            }
            auto a=test(y,b,cap);
            ++n;
            o<<l.depth<<'\t'<<b<<'\t'<<p.fen4()<<'\t'<<m.to_uci()<<'\t'<<y.fen4()<<'\t'<<(a.complete?a.mask:0)<<'\t'<<inCore(y)<<'\t'<<a.count<<'\t'<<base<<'\t'<<lineOut<<endl;
            if(!a.complete){gapsN++;continue;}
            if(a.mask==b&&!inCore(y))add(y,b,l.depth+1);
        }
        if(i%10==0)cout<<"sources "<<i+1<<"/"<<leaks.size()<<" edges "<<n<<" open "<<gapsN<<" elapsed "<<elapsed()<<endl;
    }
    o.close();assert(o);
    cout<<"subtree sources "<<leaks.size()<<" edges "<<n<<" open "<<gapsN<<endl;
    return gapsN?2:0;
}
#endif
