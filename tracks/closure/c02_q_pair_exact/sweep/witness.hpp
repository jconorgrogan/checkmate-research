#pragma once
// Trace back through actual set bits. An irreversible arc strictly
// decreases frame order. Within a frame phi fixes the turn for each index.
Line path(Pos x,int s){
 assert(reached(x,s));
 Pos target=x;
 Line rev;
 while(x!=start(s)){
  Frame* f=inside(x);
  vector<int> q{f->idx(x)};
  unordered_map<int,int> next;
  next.emplace(q[0],-1);
  bool ok=false;
  for(size_t k=0;k<q.size();k++){
   int z=q[k];Pos y=f->make(z,0);y.turn=phi(y)^s;
   Pos earlier;Move edge{};
   if(y==start(s)||entries(y,[&](Pos u,Move m){earlier=u;edge=m;return true;})){
    Line tail;
    for(int j=z;next.at(j)!=-1;j=next.at(j)){
     Pos u=f->make(j,0),v=f->make(next.at(j),0);
     int i=lo(u.occ()&~v.occ()),b=lo(v.occ()&~u.occ());
     tail.push_back({i,b,u.type(phi(u)^s,i)});
    }
    rev.insert(rev.end(),tail.rbegin(),tail.rend());
    if(y==start(s))x=y;
    else{x=earlier;rev.push_back(edge);}
    ok=true;break;
   }
   int t=!y.turn,i=t?z%f->w:z/f->w;
   for(auto e:f->s[t].v[i].adj){
    int j=z+(e.id-i)*(t?1:f->w);
    if(f->bitAt(j/f->w,j%f->w,t)&&next.emplace(j,z).second)q.push_back(j);
   }
  }
  assert(ok);
 }
 reverse(rev.begin(),rev.end());assert(replay(s,rev)==target);
 return rev;
}
Line trace(Pos x,int s,const Ledger& a){
 Pos target=x;Line suffix;
 while(!inside(x)){
  auto& r=a.at(x);suffix.push_back(r.m);x=r.from;
 }
 auto line=path(x,s);line.insert(line.end(),suffix.rbegin(),suffix.rend());
 assert(replay(s,line)==target);return line;
}
bool applyOne(Pos& x,Move m){
 Pos dest;bool ok=false;
 moves(x,[&](Move h,const Pos& y){
  if(h.a==m.a&&h.b==m.b&&h.prom==m.prom){dest=y;ok=true;}
 });
 if(ok)x=dest;
 return ok;
}
void printLine(ostream& file,const Line& line){
 for(auto m:line)file<<m.str()<<' ';
}
// Exact shortest quiet join after O-O-O, including both kings and
// the formerly protected a-rook. No negative result from this search.
bool quietJoin(const Pos& root,const Pos& target,Line& line){
 if(root==target)return true;
 vector<Node> q{{root,-1,0,{}}};unordered_set<Pos,Hash> seen{root};
 priority_queue<Work> todo;todo.push({0,0});
 while(!todo.empty()&&q.size()<30000){
  int k=todo.top().id;todo.pop();auto n=q[k];
  if(n.depth>=14)continue;
  bool done=false;
  moves(n.x,[&](Move m,const Pos& v){
   if(done||m.cap!=Z||m.t==P||!seen.insert(v).second)return;
   if(v==target){
    Line r{m};for(int j=k;j;j=q[j].next)r.push_back(q[j].m);
    line.insert(line.end(),r.rbegin(),r.rend());done=true;return;
   }
   int diff=0;
   for(int c:{0,1})for(int t:{N,B,R,Q,K})diff+=popcount(v.p[c][t]&~target.p[c][t]);
   todo.push({n.depth+5*diff,int(q.size())});q.push_back({v,k,n.depth+1,m});
  },false);
  if(done)return true;
 }
 return false;
}
bool pairedCastle(const Pos& goal,int s,const Line& line,Line& other){
 vector<Pos> prefix{start(s)};
 for(auto m:line)prefix.push_back(prefix.back().play(m));
 for(int i=int(line.size());i>=0;i--){
  Pos base=prefix[i];if(!inside(base))continue;
  for(int c:{1,0}){
   if(shifts(base,c,[&](Pos z,Move){
    if(!reached(z,!s))return false;
    Pos y=z;
    for(int k=i;k<int(line.size());k++)if(!applyOne(y,line[k]))return false;
    Pos dest;if(!castle(y,dest))return false;
    Line finish;if(!quietJoin(dest,goal,finish))return false;
    other=path(z,!s);other.insert(other.end(),line.begin()+i,line.end());
    other.push_back({4,2,K});other.insert(other.end(),finish.begin(),finish.end());
    return true;
   }))return true;
  }
 }
 return false;
}
int witnesses(const Stats& a){
 ofstream games("results/games.tsv"),castles("results/castles.tsv");
 int open=0;
 for(int s:{0,1}){
  set<string> done;
  for(auto& [x,r]:a.leaks[s]){
   Pos goal;bool ready=castle(x,goal);
   if(!ready&&!done.insert(r.tag).second)continue;
   Line line=trace(x,s,a.leaks[s]);
   games<<s<<'\t'<<x.fen()<<'\t';printLine(games,line);games<<endl;
   if(!ready)continue;
   Line alt;bool paired=pairedCastle(goal,s,line,alt);open+=!paired;
   castles<<s<<'\t'<<x.fen()<<'\t'<<goal.fen()<<'\t';
   printLine(castles,line);castles<<"e1c1\t";printLine(castles,alt);castles<<endl;
  }
  if(a.leaks[s].empty()){
   games<<s<<'\t'<<start(s).fen()<<"\t"<<endl;
  }
 }
 assert(games&&castles);return open;
}
