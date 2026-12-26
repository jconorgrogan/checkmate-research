// Replay every supplemental child from a certified base or exhaust it again.
#define C1_CERT
#include "branches.cpp"
#undef main
int main(){
    root.castling=clan;configs();build();sweep(true);
    ifstream db0("clean/out/mixed.bin",ios::binary);U row[5];
    while(db0.read((char*)row,40)&&!(row[4]>>9)){
        Diagram d;d.a=row[0];d.b=row[1];d.c=row[2];d.w=row[3];
        single0.emplace(unpack(d,int(row[4]&255)-1));
    }
    assert(single0.size()==365366);
    string line;
    ifstream paths("out/routes.tsv");map<string,vector<pair<string,string>>> by;
    while(getline(paths,line)){
        auto r=fields(line);by[r[2]].emplace_back(r[0],r[1]);
    }
    assert(by.size()==136);
    auto replay=[](string f,string line,string target){
        auto p=Position::from_fen(f);
        istringstream in(line);string u;
        while(in>>u){
            auto m=Move::from_uci(u);
            assert(p.is_legal(m));p=p.make_move_unchecked(m);
        }
        assert(p.fen4()==target);
    };
    for(auto& [f,g]:by){
        int mask=0;
        for(auto& [a,s]:g){
            auto p=Position::from_fen(a);
            assert(inCore(p));mask|=lookup(p);replay(a,s,f);
        }
        if(mask!=3)cout<<"FAILED "<<mask<<" "<<f<<endl;
        assert(mask==3);
    }
    cout<<"272 alternative continuations from complementary core bases OK"<<endl;
    ifstream z("trial/last138.tsv");ofstream o("out/branches.tsv");getline(z,line);o<<line<<endl;
    int singles=0,paired=0,coreHits=0,dirHits=0;
    while(getline(z,line)){
        auto r=fields(line);r.resize(10);auto y=Position::from_fen(r[4]);int bit=stoi(r[1]);
        replay(r[2],r[3],r[4]);
        if(by.contains(r[4])){
            for(auto &[a,s]:by.at(r[4]))if(lookup(Position::from_fen(a))&(3-bit)){
                r.resize(10);r[8]=a;r[9]=s;r[5]="3";r[7]="0";
            }
        }else if(r[5]=="0"){
            assert(r[3]=="h3g4");
            auto p=y;p.remove_piece(G4);p.remove_piece(B3);p.remove_piece(G8);p.remove_piece(H6);p.remove_piece(H7);
            p.put_piece(C8,BLACK,BISHOP);p.put_piece(D8,BLACK,QUEEN);p.put_piece(H8,BLACK,ROOK);
            p.put_piece(H7,BLACK,PAWN);p.put_piece(B3,BLACK,KNIGHT);p.put_piece(G4,WHITE,KNIGHT);
            p.put_piece(C2,WHITE,PAWN);p.put_piece(H2,WHITE,PAWN);
            r[8]=p.fen4();r[9]="g4h6 d8d3 h6g8 d3g3 h2g3 h7h6 c2b3 h8h7 g3g4 c8g4";r[7]="0";r[5]="3";
        }
        if(r[5]=="3"){
            auto a=Position::from_fen(r.at(8));
            if(lookup(a)&(3-bit))++coreHits;
            else {if(!directPair(a))cout<<"anchor failure "<<r[8]<<" "<<r[4]<<endl;assert(directPair(a));++dirHits;}
            replay(r[8],r[9],r[4]);++paired;
        }else{
            auto a=test(y,bit,100000);
            assert(a.complete&&a.mask==bit&&stoi(r[5])==bit);++singles;
            r[7]=to_string(a.count);
        }
        r.resize(10);
        for(int i=0;i<10;++i)o<<(i?"\t":"")<<r[i];o<<'\n';
    }
    o.close();assert(o&&paired+singles==2944);
    cout<<"paired "<<paired<<" direct-pair bases "<<dirHits<<" core bases "<<coreHits<<" exhausted single "<<singles<<" open 0"<<endl;
}
