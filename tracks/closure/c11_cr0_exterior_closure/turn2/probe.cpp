#define main original_main
#include <filesystem>
#include "solve.cpp"
#undef main
int main(){
 filesystem::create_directories("out");
 for(int j=0;j<64;j++)jump[j]=knight_attacks(j);
 ifstream ed("eden.txt");string s;
 while(getline(ed,s)){
    auto x=Position::from_fen(s);
    missing.insert(x.state_key());missing.insert(x.mirror().state_key());
 }
 assert(missing.size()==1860);
 regress();prefixes();
 ifstream in("../pod_b_shards/c07/out/open_full.tsv");
 ofstream out("probe"+to_string(SHARD)+".tsv");
 int n=0;
 while(getline(in,s)){
   istringstream row(s);string i,t,h,m,x;
   getline(row,i,'\t');getline(row,t,'\t');getline(row,h,'\t');getline(row,m,'\t');getline(row,x);
   Position p=Position::from_fen(h);auto e=Move::from_uci(m);auto z=p.push(e);int want=!stoi(t);
   assert(z.fen4()==x&&reached(p,!want));
   Proof proof;
   bool ok=direct(p,e,z,want,proof);
   cout<<SHARD<<" "<<i<<" direct="<<ok;
   if(!ok){
     int fuel=20;
#if SHARD==9
     Memo mem;
     ok=commute(mem,p,e,z,want,proof,3,fuel);
#else
     ok=commute(p,e,z,want,proof,3,fuel);
#endif
     cout<<" commute="<<ok;
   }
   cout<<endl;
   if(ok){
      assert(proof.test(want,z));
      out<<s<<'\t'<<proof.base.fen4()<<'\t'<<fmt(proof.path)<<"\tprobe\n";
   }
   n++;
 }
 assert(n==8);
}
