// C++20, zlib. No chess or JSON library. a1=0, h8=63.
// Usage: ./astra --selftest | ./astra CERT_DIRECTORY OUTPUT_DIRECTORY
#include <algorithm>
#include <array>
#include <cctype>
#include <charconv>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <queue>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
#include <zlib.h>
using namespace std;
namespace fs=std::filesystem;
void need(bool ok,const string &msg){if(!ok) throw runtime_error(msg);}
string context;

// Narrow JSON grammar. Decode escapes before testing uniqueness.
struct Cert {
    map<string,string> meta,policy;
    set<string> white,seeds;
    string label;
};
struct Reader {
    string buf;
    size_t i=0;
    explicit Reader(const fs::path &path){
        gzFile f=gzopen(path.c_str(),"rb");
        need(f!=nullptr,"open "+path.string());
        char tmp[32768]; int n;
        while((n=gzread(f,tmp,sizeof(tmp)))>0){
            buf.append(tmp,n); need(buf.size()<=128*1024*1024,"oversized JSON");
        }
        int z=gzclose(f);
        need(n==0 && z==Z_OK,"corrupt gzip");
    }
    char peek(){return i<buf.size()?buf[i]:'\0';}
    char next(){if(i==buf.size())throw runtime_error("EOF"); return buf[i++];}
    void ws(){while(peek()==' '||peek()=='\t'||peek()=='\n'||peek()=='\r')++i;}
    bool take(char c){ws();if(peek()!=c)return false;++i;return true;}
    void expect(char c){need(take(c),"expected "+string(1,c)+" byte "+to_string(i));}
    unsigned unit(){
        unsigned v=0;
        for(int j=0;j<4;j++){
            char c=next(); need(isxdigit((unsigned char)c),"unicode escape");
            v=16*v+(c<='9'?c-'0':tolower(c)-'a'+10);
        }
        return v;
    }
    string str(){
        expect('"');string s;
        for(;;){
            unsigned char c=next();
            if(c=='"')return s;
            need(c>=32,"control");
            if(c!='\\'){s+=char(c);continue;}
            c=next();
            if(c=='u'){
                unsigned v=unit();
                if(v>=0xd800&&v<=0xdbff){
                    need(next()=='\\'&&next()=='u',"surrogate");
                    unsigned w=unit();need(w>=0xdc00&&w<=0xdfff,"surrogate");
                    v=65536+(v-0xd800)*1024+w-0xdc00;
                }
                need(v<0xd800||v>0xdfff,"unpaired surrogate");
                if(v<128)s+=char(v);
                else{
                    int k=v<2048?1:v<65536?2:3;
                    s+=char((k==1?192:k==2?224:240)|(v>>(6*k)));
                    while(k){--k;s+=char(128|((v>>(6*k))&63));}
                }
            }else{
                size_t j=string("\"\\/bfnrt").find(c);
                need(j!=string::npos,"escape");s+="\"\\/\b\f\n\r\t"[j];
            }
        }
    }
    void digits(){size_t a=i;while(peek()>='0'&&peek()<='9')i++;need(i>a,"number");}
    string number(bool real){
        ws();size_t a=i;
        if(peek()=='0')i++;else digits();
        if(real && peek()=='.'){i++;digits();}
        if(real && (peek()=='e'||peek()=='E')){
            i++;if(peek()=='+'||peek()=='-')i++;digits();
        }
        string v=buf.substr(a,i-a);
        if(real)need(isfinite(stod(v)),"nonfinite");else (void)stoll(v);
        return v;
    }
    Cert parse(){
        set<string> keys={"label","main_piece_count","gfp_iters","synth_seconds",
            "full_basin_safe_wtm","full_basin_main_wtm","full_basin_safe_btm",
            "cert_wtm_count","cert_btm_count","distinct_main_bk_br","seeds","S_WTM","S_BTM_policy"};
        Cert c;
        expect('{');
        do{
            string key=str();need(keys.erase(key)==1,"duplicate/extra "+key);expect(':');
            if(key=="S_BTM_policy"){
                expect('{');
                if(!take('}')){
                    do{
                        string fen=str();expect(':');string u=str();
                        need(c.policy.emplace(fen,u).second,"duplicate B "+fen);
                    }while(take(','));
                    expect('}');
                }
            }else if(key=="seeds"||key=="S_WTM"){
                auto &out=key=="seeds"?c.seeds:c.white;
                expect('[');
                if(!take(']')){
                    do{string x=str();need(out.insert(x).second,"duplicate "+key+" "+x);}while(take(','));
                    expect(']');
                }
            }else if(key=="label")c.label=str();
            else c.meta[key]=number(key=="synth_seconds");
        }while(take(','));
        expect('}');ws();
        need(i==buf.size()&&keys.empty()&&!c.label.empty()&&!c.seeds.empty(),"schema/incomplete");
        need(stoll(c.meta.at("cert_wtm_count"))==(long long)c.white.size()&&
             stoll(c.meta.at("cert_btm_count"))==(long long)c.policy.size(),"metadata sizes");
        return c;
    }
};

bool white(char c){return c>='A'&&c<='Z';}
char kind(char p){return char(toupper((unsigned char)p));}
char color(char k,bool w){return w?k:char(tolower(k));}
int x(int q){return q%8;}
int y(int q){return q/8;}
int offset(int q,int dx,int dy){
    int f=x(q)+dx,r=y(q)+dy;
    return f<0||r<0||f>=8||r>=8?-1:f+8*r;
}
string sq(int q){return q<0?"-":string{char('a'+x(q)),char('1'+y(q))};}
constexpr int dirs[][2]={{1,0},{0,1},{-1,0},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}};
constexpr int leaps[][2]={{1,2},{2,1},{1,-2},{2,-1},{-1,2},{-2,1},{-1,-2},{-2,-1}};
const string flags="KQkq";
struct Move {
    int a,b;char promo=0;
    string uci()const{return sq(a)+sq(b)+(promo?string(1,promo):"");}
};
struct Board{
    array<char,64> p{};
    bool w=true;
    int rights=0,ep=-1;
    int locate(char c)const{
        auto it=find(p.begin(),p.end(),c);return it==p.end()?-1:int(it-p.begin());
    }
    int num(char c)const{return count(p.begin(),p.end(),c);}
    bool has(int q,char c)const{return q>=0&&p[q]==c;}
    bool attacked(int q,bool by)const{
        for(int f:{-1,1})if(has(offset(q,f,by?-1:1),color('P',by)))return true;
        for(auto [u,v]:leaps)if(has(offset(q,u,v),color('N',by)))return true;
        for(auto [u,v]:dirs){
            int a=offset(q,u,v);
            if(has(a,color('K',by)))return true;
            while(a>=0&&!p[a])a=offset(a,u,v);
            if(has(a,color('Q',by))||has(a,color(u&&v?'B':'R',by)))return true;
        }
        return false;
    }
    bool check(bool side)const{return attacked(locate(color('K',side)),!side);}
    bool adjacent()const{
        if(ep<0)return false;
        for(int f:{-1,1})if(has(offset(ep,f,w?-1:1),color('P',w)))return true;
        return false;
    }
    bool isep(Move m)const{return kind(p[m.a])=='P'&&m.b==ep;}
    Board step(Move m)const{
        Board t=*this;t.w=!w;t.ep=-1;
        char k=kind(p[m.a]);
        t.p[m.a]=0;t.p[m.b]=m.promo?color(kind(m.promo),w):p[m.a];
        if(k=='P'){
            if(isep(m))t.p[ep+(w?-8:8)]=0;
            if(abs(m.a-m.b)==16)t.ep=(m.a+m.b)/2;
        }
        if(k=='K'){
            t.rights&=w?12:3;
            if(abs(m.a-m.b)==2){
                int sign=m.b>m.a?1:-1;
                t.p[m.a+sign]=color('R',w);t.p[m.a+(sign>0?3:-4)]=0;
            }
        }
        int homes[]={7,0,63,56};
        for(int j=0;j<4;j++)if(m.a==homes[j]||m.b==homes[j])t.rights&=~(1<<j);
        return t;
    }
    vector<Move> legal()const{
        vector<Move> out;out.reserve(32);
        auto add=[&](int a,int b,char promo=0){
            if(b<0||(p[b]&&(white(p[b])==w||kind(p[b])=='K')))return;
            Move m{a,b,promo};
            if(!step(m).check(w))out.push_back(m);
        };
        for(int a=0;a<64;a++)if(p[a]&&white(p[a])==w){
            char k=kind(p[a]);
            if(k=='P'){
                int d=w?1:-1;
                auto pawn=[&](int b){
                    if(y(b)==(w?7:0))for(char c:string("qrbn"))add(a,b,c);
                    else add(a,b);
                };
                int b=offset(a,0,d);
                if(b>=0&&!p[b]){
                    pawn(b);
                    if(y(a)==(w?1:6)&&!p[a+16*d])add(a,a+16*d);
                }
                for(int f:{-1,1}){
                    b=offset(a,f,d);
                    if(b>=0&&(b==ep||p[b]))pawn(b);
                }
            }else if(k=='N'){
                for(auto [u,v]:leaps)add(a,offset(a,u,v));
            }else if(k=='K'){
                for(auto [u,v]:dirs)add(a,offset(a,u,v));
                for(int sign:{1,-1}){
                    int mask=(sign==1?1:2)*(w?1:4);
                    if(!(rights&mask)||check(w))continue;
                    if(p[a+sign]||p[a+2*sign]||(sign<0&&p[a-3]))continue;
                    if(!step({a,a+sign}).check(w))add(a,a+2*sign);
                }
            }else{
                for(auto [u,v]:dirs){
                    if((k=='B'&&(!u||!v))||(k=='R'&&u&&v))continue;
                    for(int b=offset(a,u,v);b>=0;b=offset(b,u,v)){
                        add(a,b);if(p[b])break;
                    }
                }
            }
        }
        return out;
    }
    bool effective()const{
        if(!adjacent())return false;
        for(auto m:legal())if(isep(m))return true;
        return false;
    }
    string fen(bool raw=false)const{
        string s;
        for(int r=7;r>=0;r--){
            int gap=0;
            for(int f=0;f<8;f++){
                char c=p[r*8+f];
                if(!c){gap++;continue;}
                if(gap)s+=char('0'+gap);
                s+=c;gap=0;
            }
            if(gap)s+=char('0'+gap);
            if(r)s+='/';
        }
        s+=w?" w ":" b ";
        if(!rights)s+='-';
        for(int j=0;j<4;j++)if(rights&(1<<j))s+=flags[j];
        return s+" "+sq(raw||effective()?ep:-1);
    }
    void validate()const{
        need(num('K')==1&&num('k')==1,"king multiplicity");
        int a=locate('K'),b=locate('k');
        need(max(abs(x(a)-x(b)),abs(y(a)-y(b)))>1,"touching kings");
        need(!check(!w),"check on nonmover");
        for(int i=0;i<8;i++)need(kind(p[i])!='P'&&kind(p[56+i])!='P',"back-rank pawn");
        for(bool side:{true,false}){
            int h=side?0:56;
            for(int j:{0,1})if(rights&(1<<(j+(side?0:2))))
                need(p[h+4]==color('K',side)&&p[h+(j?0:7)]==color('R',side),"rights");
            int total=0;
            for(char c:p)total+=c&&white(c)==side;
            need(total<=16&&num(color('P',side))<=8,"material");
        }
        if(ep>=0){
            int dir=w?8:-8;
            need(y(ep)==(w?5:2)&&!p[ep]&&!p[ep+dir]&&p[ep-dir]==color('P',!w),"raw EP");
            Board prior=*this;prior.p[ep+dir]=p[ep-dir];prior.p[ep-dir]=0;
            need(!prior.check(w),"impossible pre-double check");
        }
    }
};
Board parse(const string &s,bool canonical=true){
    istringstream in(s);string layout,side,castle,target;
    need(bool(in>>layout>>side>>castle>>target),"four fields");
    Board t;int r=7,f=0;
    for(char c:layout){
        if(c=='/'){need(f==8&&r>0,"rank separator");--r;f=0;}
        else if(c>='1'&&c<='8')f+=c-'0';
        else{
            need(f<8&&string("KQRBNPkqrbnp").find(c)!=string::npos,"placement");
            t.p[8*r+f++]=c;
        }
        need(f<=8,"rank overflow");
    }
    need(!r&&f==8&&(side=="w"||side=="b"),"layout/turn");
    t.w=side=="w";
    if(castle!="-")for(char c:castle){
        auto j=flags.find(c);need(j<4,"castling field");t.rights|=1<<j;
    }
    if(target!="-"){
        need(target.size()==2&&target[0]>='a'&&target[0]<='h'&&
            (target[1]=='3'||target[1]=='6'),"EP field");
        t.ep=target[0]-'a'+8*(target[1]-'1');
    }
    t.validate();
    need(t.fen(!canonical)==s,"noncanonical, effective="+t.fen());
    return t;
}
long long perft(const Board &t,int depth){
    if(depth==0)return 1;
    long long n=0;
    for(auto m:t.legal())n+=perft(t.step(m),depth-1);
    return n;
}
void selftest(){
    auto test=[](string s,int d,int expected){
        auto n=perft(parse(s),d);
        cout<<"perft "<<s<<" depth="<<d<<" got="<<n<<" expected="<<expected<<endl;
        need(n==expected,"PERFT FAILED");
    };
    test("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq -",4,197281);
    test("r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq -",3,97862);
    test("8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - -",4,43238);
    test("r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq -",3,9467);
    auto pinned=parse("8/8/8/r4pPK/8/8/8/k7 w - f6",false);
    need(pinned.adjacent()&&!pinned.effective(),"EP rank discovery");
    need(parse("8/8/8/5pPK/8/8/8/k7 w - f6").effective(),"EP legal");
    cout<<"SELFTEST PASS"<<endl;
}

struct Trace{
    gzFile f;
    uLong crc=0;
    explicit Trace(const fs::path &path):f(gzopen(path.c_str(),"wb1")){need(f!=nullptr,"trace open");}
    ~Trace(){if(f)gzclose(f);}
    void line(string s){
        s+='\n';
        need(gzwrite(f,s.data(),s.size())==int(s.size()),"trace write");
        crc=crc32(crc,reinterpret_cast<const Bytef*>(s.data()),s.size());
    }
    void finish(){int z=gzclose(f);f=nullptr;need(z==Z_OK,"trace close");}
};
using Stats=map<string,long long>;
string dump(const Stats &s){
    string out="{";
    for(auto &[k,v]:s){
        if(out.size()>1)out+=",";
        out+="\""+k+"\":"+to_string(v);
    }
    return out+"}";
}
void tally(Stats &a,const string &prefix,const Board &b,Move m){
    char pc=kind(b.p[m.a]);
    bool capture=b.p[m.b]||b.isep(m);
    ++a[prefix+"total"];++a[prefix+pc];
    if(capture)++a[prefix+pc+".capture"];
    if(pc=='P'){
        string type=b.isep(m)?"ep":capture?"ordinaryCapture":abs(m.b-m.a)==16?"double":"single";
        ++a[prefix+"P."+type];
        if(m.promo)++a[prefix+"promote."+m.promo];
    }
    if(pc=='K'&&abs(m.b-m.a)==2)++a[prefix+"castle"];
}
string terminal(const Board &t,bool empty){
    if(!empty)return "-";
    if(t.check(t.w))return t.w?"WhiteCheckmated":"BlackCheckmated";
    return t.w?"Stalemate_WTM":"Stalemate_BTM";
}
bool bare(const Board &b){
    int wc=0;
    for(char c:b.p)wc+=white(c);
    if(wc!=1)return false;
    need(b.num('K')==1&&b.num('Q')+b.num('B')+b.num('R')+b.num('N')+b.num('P')==0
         &&!b.check(false),"bare exit invalid");
    return true;
}
void statsBoard(Stats &a,const string &prefix,const Board &b,bool main){
    string shell=sq(b.locate('k'))+"/"+sq(b.locate('r'));
    ++a[prefix+"rank."+to_string(y(b.locate('K'))+1)];
    if(b.num('r')==1)++a[prefix+"shell."+shell];
    if(main){
        ++a[prefix+"main.rank."+to_string(y(b.locate('K'))+1)];
        ++a[prefix+"main.shell."+shell];
        ++a[prefix+"main.rook."+sq(b.locate('r'))];
    }
    for(int j=0;j<64;j++)if(b.p[j]=='P')++a[prefix+"pawnRank."+to_string(y(j)+1)];
}
const vector<string> ids={"5p_kq_krp_f7","5p_kq_krp_g7","8p_kqph5_kr3p","9p_kqph5_kr4p"};
void audit(const string &id, const fs::path &path,const fs::path &dst,bool single=false){
    context=id;
    Cert c=Reader(path).parse();
    long long declared=stoll(c.meta.at("main_piece_count"));
    need(declared>=2&&declared<=32,"main_piece_count out of range");
    int n=single?int(declared):stoi(id);
    need(stoll(c.meta.at("main_piece_count"))==n,"wrong signature");
    Stats a;
    a["seeds"]=c.seeds.size();
    for(const string &s:c.seeds){
        context="seed "+s;
        Board b=parse(s);
        need(b.w&&c.white.contains(s)&&64-b.num(0)==n,"seed missing or wrong material/turn");
    }
    for(string side:{"w.","b."}){
        for(string name:{"states","castleKeys","epKeys","WhiteCheckmated","BlackCheckmated",
            "Stalemate_WTM","Stalemate_BTM","pawnRank.7","pawnRank.8","reached","dead"})
            a[side+name]=0;
        for(string scope:{"legal.","used."})for(string name:{"total","P","P.capture","P.single",
            "P.double","P.ordinaryCapture","P.ep","promote.q","promote.r","promote.b","promote.n",
            "Q","Q.capture","K","K.capture","rawEP","adjacent","effectiveEP","rawHit","effectiveHit"})
            a[side+scope+name]=0;
    }
    for(string name:{"WhiteBareKing","Stalemate_BTM","Stalemate_WTM","WhiteCheckmated","BlackCheckmated"})
        a["exit."+name]=0;
    Trace tr(dst/(id+".trace.gz"));
    map<string,vector<string>> adj;
    set<string> shells;
    int shown=0;
    auto member=[&](const string &s,bool w){return w?c.white.contains(s):c.policy.contains(s);};
    auto node=[&](const string &s,bool w,string policy){
        context=s;
        Board b=parse(s);
        need(b.w==w,"wrong turn");
        int men=64-b.num(0);
        need(men<=n,"excess men");
        auto &edges=adj[s];
        string side=w?"w.":"b.";
        a[side+"states"]++;a[side+"castleKeys"]+=b.rights!=0;a[side+"epKeys"]+=b.ep!=-1;
        ++a[side+"pcs."+to_string(men)];
        statsBoard(a,side,b,men==n);
        if(w&&men==n)shells.insert(sq(b.locate('k'))+"/"+sq(b.locate('r')));
        auto moves=b.legal();
        sort(moves.begin(),moves.end(),[](Move l,Move r){return l.uci()<r.uci();});
        string end=terminal(b,moves.empty());
        if(end!="-")++a[side+end];
        need(end!="BlackCheckmated"&&end!="Stalemate_BTM","terminal policy "+end);
        if(bare(b))++a[side+"bare"];
        tr.line("S|"+s+"|"+policy+"|"+to_string(b.check(w))+"|"+end+"|"+to_string(moves.size()));
        int used=0;
        string prev;
        for(Move m:moves){
            string u=m.uci();
            context=s+" "+u;
            need(u!=prev,"duplicate move");prev=u;
            bool take=w||u==policy;
            used+=take;
            Board t=b.step(m);
            t.validate();
            string raw=t.fen(true),canon=t.fen();
            bool rh=member(raw,t.w),hit=member(canon,t.w);
            bool dbl=kind(b.p[m.a])=='P'&&abs(m.b-m.a)==16;
            need(dbl==(t.ep>=0),"raw target mismatch");
            bool near=t.adjacent(),eff=t.effective();
            for(string scope:{"legal.","used."}){
                if(scope=="used."&&!take)continue;
                string k=side+scope;
                tally(a,k,b,m);
                if(dbl){
                    a[k+"rawEP"]++;a[k+"adjacent"]+=near;
                    a[k+"effectiveEP"]+=eff;a[k+"rawHit"]+=rh;a[k+"effectiveHit"]+=hit;
                    ++a[k+"epSquare."+sq(t.ep)];
                }
            }
            if(dbl&&(take||shown++<2))cout<<"DOUBLE "<<id<<" "<<context<<" used="<<take
                <<" raw="<<sq(t.ep)<<" adjacent="<<near<<" legalEP="<<eff
                <<" rawHit="<<rh<<" legalKeyHit="<<hit<<'\n';
            string how="skip",term="-";
            if(take){
                term=terminal(t,t.legal().empty());
                need(term!="BlackCheckmated","BLACK MATE "+canon);
                if(term!="-")++a["terminal."+term];
                how=bare(t)?"WhiteBareKing":term!="-"?term:"member";
                if(how=="member")need(hit,"LEAK raw="+raw+" effective="+canon);
                else{
                    ++a["exit."+how];
                    if(hit)++a["exitAlsoMember"];
                    if(term!="-"&&how=="WhiteBareKing")++a["bareAlso."+term];
                }
                if(hit)edges.push_back(canon);
                if(take&&t.num('P')&&any_of(t.p.begin()+48,t.p.end(),[](char pc){return pc=='P';}))
                    ++a["whitePawnAdvancedChild"];
            }
            tr.line("M|"+u+"|"+raw+"|"+canon+"|"+to_string(near)+"|"+to_string(eff)+
                "|"+to_string(rh)+"|"+to_string(hit)+"|"+term+"|"+how);
        }
        need(w||used==1,"invalid UCI/policy "+policy+" for "+s);
    };
    for(auto &s:c.white)node(s,true,"-");
    for(auto &[s,m]:c.policy)node(s,false,m);
    tr.finish();a["crc32"]=tr.crc;
    a["mainShells"]=shells.size();
    set<string> seen=c.seeds;
    queue<string> q;
    for(const string &s:seen)q.push(s);
    while(!q.empty()){
        auto s=q.front();q.pop();
        ++a[c.white.contains(s)?"w.reached":"b.reached"];
        for(auto &next:adj.at(s))if(seen.insert(next).second)q.push(next);
    }
    for(string k:{"w.","b."})a[k+"dead"]=a[k+"states"]-a[k+"reached"];
    a["transitions"]=a["w.used.total"]+a["b.used.total"];
    ofstream file(dst/(id+".cpp.json"));
    file<<dump(a)<<'\n';file.close();need(bool(file),"summary write");
    Stats small;
    for(auto &[k,v]:a)if(k.find("shell.")==string::npos&&k.find(".rook.")==string::npos)small[k]=v;
    cout<<id<<" "<<dump(small)<<endl;
    context=id;
    need(a["w.dead"]+a["b.dead"]==0,"unreachable keys");
    need(stoll(c.meta.at("distinct_main_bk_br"))==a["mainShells"],"main shell metadata");
    cout<<id<<" C++ PASS"<<endl;
}
#ifndef ASTRA_CHESS_LIBRARY
int main(int argc,char **argv){
    try{
        selftest();
        if(argc==2&&string(argv[1])=="--selftest")return 0;
        if(argc==4&&string(argv[1])=="--single"){
            fs::path file=argv[2];
            string id=file.filename().string();
            need(id.ends_with(".json.gz"),"expected .json.gz");
            id.resize(id.size()-8);
            if(id.starts_with("cert_"))id.erase(0,5);
            need(!id.empty(),"empty certificate name");
            fs::create_directories(argv[3]);
            audit(id,file,argv[3],true);
            return 0;
        }
        need(argc==3,"usage: astra CERT_DIR OUT_DIR | --single CERT.json.gz OUT_DIR");
        fs::create_directories(argv[2]);
        int errors=0;
        for(auto &id:ids){
            try{audit(id,fs::path(argv[1])/("cert_"+id+".json.gz"),argv[2]);}
            catch(const exception &e){cerr<<"FAIL "<<id<<" "<<context<<" "<<e.what()<<endl;++errors;}
        }
        return errors!=0;
    }catch(const exception &e){cerr<<"ABORT "<<e.what()<<endl;return 2;}
}

#endif
