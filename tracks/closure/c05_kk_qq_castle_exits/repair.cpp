#include "common.hpp"
#include "post.hpp"
#include "joins.hpp"
#include "cache.hpp"
#include <queue>
struct Repair{
    struct Node{Position p;int parent,depth;Move move;};
    vector<Node> nodes;
    using Item=tuple<int,int,int>;
    priority_queue<Item,vector<Item>,greater<Item>> queue;
    unordered_set<StateKey,StateKeyHash> seen;
    int cost(const Position& p){
        int s=0;
        for(Color c:{WHITE,BLACK}){
            U paw=side(p.pieces(c,PAWN),c);
            s+=12*(8-popcount(paw))+10*(2-popcount(p.pieces(c,ROOK)))+6*popcount(inner&~paw);
            s+=popcount(paw&~BB_RANK_2)+popcount(paw&~(BB_RANK_2|BB_RANK_3));
            s+=2*(2-popcount(p.pieces(c,KNIGHT)));
            s+=3*popcount(p.pieces(c,BISHOP)&~side(bit(C1)|bit(F1),c));
        }
        s+=(!(p.pieces(WHITE,ROOK)&bit(F1)))+(!(p.pieces(WHITE,KING)&bit(G1)));
        return s;
    }
    bool run(Position y,Join& j,int cap){
        nodes.push_back({y,-1,0,{}});queue.emplace(0,0,0);
        while(!queue.empty()&&cap-->0){
            int id=get<2>(queue.top());queue.pop();
            auto [p,parent,depth,move]=nodes[id];
            if(depth>=17)continue;
            Color c=!p.turn,o=p.turn;
            auto tryMove=[&](int a,int b,PieceType take=NONE){
                Position q=p; q.turn=c;auto pt=p.piece_type_at(b);
                q.remove_piece(b);q.put_piece(a,c,pt);
                if(take)q.put_piece(b,o,take);
                if(q.in_check(o)||q.clean_castling_rights()!=4)return false;
                Move m(a,b);
                if(afterHas(q)){
                    j.base=q;j.path={m};
                    for(int k=id;k;k=nodes[k].parent)j.path.push_back(nodes[k].move);
                    return true;
                }
                if(!seen.insert(q.state_key()).second)return false;
                queue.emplace(cost(q)*2+depth*3,depth,nodes.size());
                nodes.push_back({q,id,depth+1,m});
                return false;
            };
            U empty=~p.occ_all;int d=c==WHITE?8:-8;
            bool N=popcount(p.pieces(o,KNIGHT))<2,P=popcount(p.pieces(o,PAWN))<8,R=popcount(p.pieces(o,ROOK))<2;
            for(U u=p.pieces(c,PAWN)&~side(BB_RANK_2,c);u;){
                int b=pop(u);
                if(empty&bit(b-d)){
                    if(tryMove(b-d,b))return true;
                    if(sq_rank(b^flip(c))==3&&(empty&bit(b-2*d))&&tryMove(b-2*d,b))return true;
                }
                for(U v=pawn_attacks(o,b)&empty;v;){
                    int a=pop(v);
                    if(N&&tryMove(a,b,KNIGHT))return true;
                    if(P&&tryMove(a,b,PAWN))return true;
                }
            }
            if(c==WHITE){
                int b=countr_zero(p.pieces(c,KING));
                for(U u=king_attacks(b)&(bit(H1)|bit(G1)|bit(F1))&empty;u;)if(tryMove(pop(u),b))return true;
            }
            for(U u=p.occ[c]&~(p.pieces(PAWN)|p.pieces(KING)|p.pieces(KNIGHT)|bit(H8));u;){
                int b=pop(u);auto pt=p.piece_type_at(b);
                U dst=side(pt==BISHOP?bit(C1)|bit(F1):pt==QUEEN?bit(D1):zone(c),c);
                if(pt==ROOK&&c==WHITE)dst|=bit(F1)|bit(E1)|bit(G1);
                for(U v=ray(pt,b,p.occ_all)&dst&empty;v;){
                    int a=pop(v);
                    if(tryMove(a,b)||(N&&tryMove(a,b,KNIGHT)))return true;
                }
            }
            for(U u=p.pieces(c,KNIGHT);u;){
                int b=pop(u);
                for(U v=knight_attacks(b)&empty;v;){
                    int a=pop(v);
                    if(R&&(bit(b)&side(zone(o),o))&&tryMove(a,b,ROOK))return true;
                    if(P&&sq_rank(b^flip(o))>=1&&sq_rank(b^flip(o))<=3&&tryMove(a,b,PAWN))return true;
                    if((N&&tryMove(a,b,KNIGHT))||tryMove(a,b))return true;
                }
            }
        }
        return false;
    }
};
int main(int argc,char**argv){
    configs();clan=5;cachePost(false);
    string suffix=argv[1],next=argv[2];int cap=stoi(argv[3]);
    ifstream in("out/miss"+suffix+".tsv");assert(in);
    ofstream good("out/joins"+next+".tsv"),bad("out/miss"+next+".tsv");
    vector<string> lines;string line;while(getline(in,line))lines.push_back(line);
    int miss=0,done=0;
    parallel(lines.size(),[&](int i,int){
        auto p=Position::from_fen(fields(lines[i])[1]);if(p.turn==BLACK)p=p.mirror();
        Position y=p.make_move_unchecked(Move(E1,G1));
        Join j;bool ok=Repair().run(y,j,cap);
        string result=lines[i];
        if(ok){
            Position q=j.base;result+="\t"+q.fen4()+"\t";
            for(auto m:j.path){assert(q.is_legal(m));q=q.make_move_unchecked(m);result+=m.to_uci()+" ";}
            assert(q.state_key()==y.state_key());
        }
        lock_guard lock(outputMutex);(ok?good:bad)<<result<<'\n';miss+=!ok;
        if(++done%5000==0)cout<<done<<" miss "<<miss<<" time "<<elapsed()<<endl;
    });
    cout<<done<<" miss "<<miss<<" elapsed "<<elapsed()<<endl;
}
