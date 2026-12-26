// Constructive search only. No census or nonreachability claims.
#include "retro.hpp"
#include <queue>
constexpr U corridor=bit(F1)|bit(G1);
U danger,cornerThreat;
#include "castles.hpp"
Position root=Position::startpos();
string prefix(int mask,int s){
    assert(mask==1);
    string seq;
    for(int k:{2,4,8}){
        int d=k==2?0:56;
        Move n((k==4?G1:B1)^d,(k==4?F3:C3)^d),r((k==4?H1:A1)^d,(k==4?G1:B1)^d);
        Move a(B8^d,C6^d);
        Line l{n,r,back(r),back(n)},v{a,back(a),a,back(a)};
        if(s!=(k>=4))swap(l,v);
        for(int i=0;i<4;i++)seq+=l[i].to_uci()+" "+v[i].to_uci()+" ";
    }
    return seq;
}
#include "history.hpp"
string moves(const Line& l){
    string out;
    for(auto m:l)out+=(out.empty()?"":" ")+m.to_uci();
    return out;
}
bool replay(Position p,const Line& line,const Position& goal){
    for(auto m:line){
        if(!p.is_legal(m))return false;
        p=p.make_move_unchecked(m);
    }
    return p.state_key()==goal.state_key();
}
// S2 lookup here returns a necessary parity filter only. No table is
// taken on faith. All hits must link to an explicit start history.
template<class F> void parents(const Position& p,int s,F fn){
    Color c=!p.turn;
    entries(p,[&](const Position& q,Move m,int mask,bool core){
        if(core&&mask==(1<<s))fn(q,m);
        return false;
    });
    for(U t=mobile(p,c)|(c==BLACK?p.pieces(c,KING):0);t;){
        int b=pop(t);auto pt=p.piece_type_at(b);
        U src=pt==KNIGHT?knight_attacks(b):pt==KING?(bit(E8)|bit(D8)):
            rook_attacks(b,p.occ_all)&((bit(b)&rightWing)?rightWing:side(zone,c));
        for(U a=src&~p.occ_all;a;){
            int x=pop(a);
            Position q=p;q.turn=c;q.remove_piece(b);q.put_piece(x,c,pt);
            if(lookup(q)==(1<<s))fn(q,Move(x,b));
        }
    }
}
struct Node{Position p;int prev;Move m;int depth;};
using Cache=unordered_map<Diagram,Line,DiagramHash>;
Cache cache[2];
int cost(const Position& p){
    int h=historyPriority(p);
    int paw=popcount(p.pieces(PAWN)&~(BB_RANK_2|BB_RANK_7));
    int off=popcount(p.pieces(ROOK)&shifts)+(p.king_square(BLACK)==D8);
    int loss=32-popcount(p.occ_all);
    int dist=h%32;
    // Approach any missing home officer before trying to put both knights home.
    return 150*loss+25*paw+5*off+4*dist+(loss?20*(h/32):0);
}
bool trace(const Position& target,int s,Line& line,int budget){
    auto& memoized=cache[s];
    vector<Node> v{{target,-1,{},0}};
    unordered_set<Diagram,DiagramHash> seen{Diagram(target)};
    priority_queue<pair<int,int>> q;
    q.emplace(0,0);
    while(!q.empty()&&budget-->0){
        int i=q.top().second;q.pop();
        auto [p,prev,m,depth]=v[i];
        auto it=memoized.find(Diagram(p));
        if(it!=memoized.end()){
            line=it->second;
            while(i){
                line.push_back(v[i].m);
                i=v[i].prev;
                if(memoized.size()<300000)memoized.emplace(Diagram(v[i].p),line);
            }
            return true;
        }
        if(depth>=100)continue;
        parents(p,s,[&](const Position& a,Move mv){
            if(!seen.emplace(a).second)return;
            int score=memoized.contains(Diagram(a))?-10000:cost(a)+depth*2;
            q.emplace(-score,int(v.size()));
            v.push_back({a,i,mv,depth+1});
        });
    }
    return false;
}
struct Result{Line game[2];string method="open";int suffix=-1;};
bool join(Position base,Position goal,int s,Line tail,Result& res,int budget){
    Position other=base;other.turn=BLACK;
    if(!ready(base)||lookup(other)!=(2-s)||(base.pieces(BLACK,KNIGHT)&cornerThreat))return false;
    Move m=waitMove(base);
    if(m.from==m.to)return false;
    auto c=easyCert(base,m);
    c.moves.insert(c.moves.end(),tail.begin(),tail.end());
    if(!replay(other,c.moves,goal))return false;
    Line l;
    if(!trace(other,1-s,l,budget))return false;
    l.insert(l.end(),c.moves.begin(),c.moves.end());
    res.game[1-s]=l;
    res.suffix=int(tail.size());
    res.method=tail.empty()?"wait":"early";
    return true;
}
Result solveCore(Position p,int s,int budget){
    Result r;
    if(!trace(p,s,r.game[s],budget)){r.method="no-parent";return r;}
    r.game[s].push_back(oo);
    Position z=p.make_move_unchecked(oo);
    p.turn=BLACK;
    vector<Node> v{{p,-1,{},0}};
    unordered_set<Diagram,DiagramHash> seen{Diagram(p)};
    int tries=0;
    for(int i=0;i<int(v.size())&&i<budget;i++){
        auto [a,prev,m,d]=v[i];
        if(a.turn==BLACK){
            a.turn=WHITE;
            Line tail;
            for(int j=i;j;j=v[j].prev)tail.push_back(v[j].m);
            if(join(a,z,s,tail,r,min(budget,tries++<8?3000:300)))return r;
            a.turn=BLACK;
        }
        parents(a,1-s,[&](const Position& b,Move mv){
            if((b.occ_all&corridor)||!seen.emplace(b).second)return;
            v.push_back({b,i,mv,d+1});
        });
    }
    return r;
}

// Bounded search from an exterior position for a complete fixed-K path.
// Reverse S2 legal edges until a Core predecessor can be traced to the array.
// An EP capture, when generated, carries the double push with it.
bool exteriorPath(Position goal,int& s,Line& line,int budget){
    struct Item{Position p;int prev; Move a,b;int depth;};
    vector<Item> q{{goal,-1,{},{},0}};
    unordered_set<Diagram,DiagramHash> seen{Diagram(goal)};
    priority_queue<pair<int,int>> frontier;
    frontier.emplace(0,0);
    int attempts=0;
    while(!frontier.empty() && budget-->0){
        int i=frontier.top().second;frontier.pop();
        Position here=q[i].p;
        int depth=q[i].depth;
        if(depth>=32)continue;
        auto mode=i?ANY:(goal.ep_square==NO_SQ?LEGAL:FORCED);
        bool hit=reverseEdges(here,mode,[&](const Arc& a){
            if(!seen.emplace(a.p).second)return false;
            if(inCore(a.p)){
                int starter=lookup(a.p)-1;
                if(starter<0||(s!=2&&s!=starter))return false;
                Line l;
                if(!trace(a.p,starter,l,attempts++<4?3000:150))return false;
                l.push_back(a.m);
                if(a.two)l.push_back(a.ep);
                for(int j=i;j;j=q[j].prev){
                    l.push_back(q[j].a);
                    if(q[j].b.from!=q[j].b.to)l.push_back(q[j].b);
                }
                root.turn=Color(starter);
                if(!replay(root,l,goal))return false;
                line=std::move(l);s=starter;return true;
            }
            // Prefer undoing captures and pawn moves. Bound branching memory.
            if(q.size()<150000){
                int score=8*popcount(a.p.occ_all)+2*popcount(a.p.pieces(PAWN)&(BB_RANK_2|BB_RANK_7))-3*depth;
                frontier.emplace(score,int(q.size()));
                q.push_back({a.p,i,a.m,a.ep,depth+1});
            }
            return false;
        });
        if(hit)return true;
    }
    return false;
}
Result solveExterior(Position p,int& s,int budget){
    Result r;
    Line first;
    if(!exteriorPath(p,s,first,budget)){r.method="no-parent";return r;}
    r.game[s]=first;r.game[s].push_back(oo);
    Position z=p.make_move_unchecked(oo),flipped=p;
    flipped.turn=BLACK;flipped.ep_square=NO_SQ;
    int other=1-s;Line alt;
    if(exteriorPath(flipped,other,alt,budget)){
        Position a=root;a.turn=Color(other);
        vector<Position> states{a};
        for(auto m:alt){a=a.make_move_unchecked(m);states.push_back(a);}
        for(int i=int(alt.size());i>=0;i-=2){
            a=states[i];
            if(a.occ_all&corridor)continue;
            for(auto m:a.legal_moves()){
                if(a.is_capture(m)||a.piece_type_at(m.from)==PAWN)continue;
                auto c=easyCert(a,m);
                c.moves.insert(c.moves.end(),alt.begin()+i,alt.end());
                if(!replay(a,c.moves,z))continue;
                auto& l=r.game[other];
                l.assign(alt.begin(),alt.begin()+i);
                l.insert(l.end(),c.moves.begin(),c.moves.end());
                r.method="exterior-loop";r.suffix=int(alt.size())-i;
                return r;
            }
        }
    }
    if(exteriorPath(p,other,alt,budget)){
        alt.push_back(oo);r.game[other]=alt;
        r.method="paired-parent";r.suffix=0;
    }
    return r;
}
int main(int argc,char**argv){
    int budget=argc>1?stoi(argv[1]):3000;
    configs();build();
    for(auto& [f,r]:db)r.done=r.core.possible;
    danger=knight_attacks(E1)|knight_attacks(F1)|knight_attacks(G1);
    cornerThreat=knight_attacks(H1);
    root.castling=1;
    for(int s:{0,1}){root.turn=Color(s);cache[s].emplace(Diagram(root),Line{});}
    string row;
    while(getline(cin,row)){
        int s=row[0]-'0';
        auto p=Position::from_fen(row.substr(row.find_last_of('\t')+1));
        assert(p.castling==1&&p.turn==WHITE&&p.is_legal(oo));
        bool core=false;
        int mask=lookup(p,&core);
        Result r;
        if(core&&mask)r=solveCore(p,mask-1,budget);
        else r=solveExterior(p,s,budget);
        cout<<r.method<<"\t"<<r.suffix<<"\t"<<(core&&mask?mask-1:s);
        for(int j:{0,1}){
            cout<<"\t";
            if(r.game[j].empty())continue;
            root.turn=Color(j);
            assert(replay(root,r.game[j],p.make_move_unchecked(oo)));
            cout<<prefix(1,j)<<moves(r.game[j]);
        }
        cout<<endl;
    }
}
