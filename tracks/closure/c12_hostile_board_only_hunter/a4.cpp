#include "fast_choreo.hpp"
using namespace std;
using namespace clean_chess;
using f2::FastChoreo;
using Line=vector<Move>;
Line parse(const string& s){
    istringstream in(s); Line a;
    for(string t;in>>t;){a.push_back(Move::from_uci(t));}
    return a;
}
string show(const Line& l){
    string s;
    for(Move m:l){if(!s.empty())s+=' ';s+=m.to_uci();}
    return s;
}
Line line(const f2::MoveSeq& s){return Line(s.data.begin(),s.data.begin()+s.len);}
Line flipped(Line g){for(auto& m:g)m=m.mirror();return g;}
// Project A04's actual positive games. Normalize the mating side to White.
// A lost defending right permits a rook wait after c2xb3. The queen's
// five moves reverse the turn discrepancy of the lifted prefix.
bool a04gate(const Position& before,const Position& goal,Line& tail){
    static const Line cycles[]={parse("d1c2 c2d3 d3e4 e4c2 c2d1"),
                                parse("d1c2 c2c3 c3c4 c4c2 c2d1")};
    auto tryPlan=[&](const Line& out){
        for(const auto& cycle:cycles){
            FastChoreo ch(BLACK);ch.p=before;
            bool ok=true;
            auto play=[&](Move m){
                if(ok)ok=ch.play_with_lift(WHITE,m);
            };
            for(Move m:out)play(m);
            play(Move(C2,B3));
            for(Move m:cycle)play(m);
            for(auto it=out.rbegin();it!=out.rend();++it)play(Move(it->to,it->from));
            if(ok&&ch.p.state_key()==goal.state_key()){
                tail=line(ch.history);return true;
            }
        }
        return false;
    };
    if(tryPlan({}))return true;
    // Temporarily free the rook's file/rank or the queen's diagonal.
    auto p=before;p.turn=WHITE;
    for(auto m:p.legal_moves()){
        if(p.piece_type_at(m.from)!=KNIGHT||p.is_capture(m))continue;
        auto q=p.make_move_unchecked(m);
        if(q.in_check())continue;
        if(tryPlan({m}))return true;
        q.turn=WHITE;
        for(auto n:q.legal_moves()){
            if(q.piece_type_at(n.from)==KNIGHT&&!q.is_capture(n)&&tryPlan({m,n}))return true;
        }
    }
    return false;
}
bool a04opposite(const Line& g,Color starter,int mask,Line& out){
    Position p=f2::startpos_for(starter);p.castling=mask;
    FastChoreo ch(!starter);ch.p.castling=mask;
    for(size_t i=0;i<g.size();++i){
        Move m=g[i];
        if(m==Move(C2,B3)){
            Line tail;
            if(p.turn!=WHITE||ch.p.turn!=BLACK||
               !a04gate(ch.p,p.make_move_unchecked(m),tail))return false;
            out=line(ch.history);out.insert(out.end(),tail.begin(),tail.end());
            out.insert(out.end(),g.begin()+i+1,g.end());
            return true;
        }
        if(!ch.play_with_lift(p.turn,m))return false;
        p=p.make_move_unchecked(m);
        if(p.bb!=ch.p.bb||p.turn==ch.p.turn||ch.p.castling!=mask)return false;
    }
    return false;
}
int main(){
 string tag,s,f,g;
 while(getline(cin,tag,'\t')&&getline(cin,s,'\t')&&getline(cin,f,'\t')&&getline(cin,g)){
 auto a=parse(g);auto p=Position::startpos();
 for(auto m:a)p=p.push(m);
 assert(p.fen4()==f&&p.is_checkmate());
 bool b=s=="B";if(b){p=p.mirror();a=flipped(a);}
 Line alt;
 if(!a04opposite(a,b?BLACK:WHITE,5,alt)){cerr<<tag<<" fail\n";continue;}
 cout<<tag<<"\t"<<p.fen4()<<"\t"<<show(b?alt:a)<<"\t"<<show(b?a:alt)<<"\n";
 }
}
