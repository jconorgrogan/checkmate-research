#pragma once
int historyPriority(const Position& p){
    static const auto dist=[](){
        array<array<int,64>,64> d{};
        for(int a=0;a<64;++a){
            U seen=0,layer=bit(a);
            for(int n=0;layer;++n){
                seen|=layer;
                U next=0;
                while(layer){
                    int s=pop(layer); d[a][s]=n; next|=knight_attacks(s);
                }
                layer=next&~seen;
            }
        }
        return d;
    }();
    int score=0,restore=8;
    for(Color c:{WHITE,BLACK}){
        U n=side(p.pieces(c,KNIGHT),c);
        if(!n) continue;
        int a=pop(n),b=n?pop(n):a;
        score+=min(dist[a][B1]+dist[b][G1],dist[b][B1]+dist[a][G1]);
        if(!(p.pieces(c,ROOK)&bit(A1^flip(c)))) ++score;
        for(int t:{D8,F8}) if(!(p.occ[!c]&bit(t^flip(c))))
            restore=min(restore,min(dist[a][t],dist[b][t]));
    }
    return 32*restore+score;
}
string history(Position v,int s){
    assert(inCore(v)&&lookup(v)==(1<<s));
    auto target=root;target.turn=Color(s);
    Line rev;
    while(v.state_key()!=target.state_key()){
        struct Node{Position p; int parent; Move move;};
        vector<Node> q{{v,-1,Move()}};
        unordered_set<StateKey,StateKeyHash> seen{v.state_key()};
        int hit=-1; Position next; Move entry;
        multimap<int,int> frontier{{0,0}};
        while(!frontier.empty()){
            int i=frontier.begin()->second; frontier.erase(frontier.begin());
            Position p=q[i].p;
            if(p.state_key()==target.state_key()){hit=i;next=p;break;}
            entries(p,[&](const Position& a,Move m,int mask,bool inside){
                if(!inside||mask!=(1<<s))return false;
                next=a;entry=m;hit=i;return true;
            });
            if(hit>=0)break;
            Color c=!p.turn;
            for(U t=mobile(p,c)|(c==BLACK?p.pieces(c,KING):0);t;){
                int b=pop(t);auto type=p.piece_type_at(b);
                U src=type==KNIGHT?knight_attacks(b):type==KING?(bit(E8)|bit(D8)):
                    rook_attacks(b,p.occ_all)&((bit(b)&rightWing)?rightWing:side(zone,c));
                for(U a=src&~p.occ_all;a;){
                    int x=pop(a);
                    Position u=p;u.turn=c;u.remove_piece(b);u.put_piece(x,c,type);
                    if(!inCore(u)||lookup(u)!=(1<<s)||!seen.insert(u.state_key()).second)continue;
                    q.push_back({u,i,Move(x,b)});frontier.emplace(historyPriority(u),int(q.size())-1);
                }
            }
        }
        assert(hit>=0);
        Line segment;
        for(int i=hit;i>0;i=q[i].parent)segment.push_back(q[i].move);
        rev.insert(rev.end(),segment.rbegin(),segment.rend());
        if(entry.from!=entry.to)rev.push_back(entry);
        v=next;
    }
    string g=prefix(1,s);
    for(auto i=rev.rbegin();i!=rev.rend();++i){g+=' ';g+=i->to_uci();}
    return g;
}
