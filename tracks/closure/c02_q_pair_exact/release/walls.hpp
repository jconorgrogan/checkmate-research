#pragma once
// Adapted A7 rank-constrained file assignments. All walls are tested
// in the owner's coordinates. Only White has an immobile king here.
namespace material {
constexpr int A1=0,B1=1,C1=2,D1=3,E1=4,F1=5,G1=6,H1=7,A2=8,H2=15;
constexpr U BB_DARK_SQUARES=~light,BB_LIGHT_SQUARES=light,BB_RANK_1=255;
int make_sq(int f,int r){return r*8+f;}
int sq_rank(int i){return i/8;}
int sq_file(int i){return i%8;}
constexpr bool reproduce4=false;
// File assignments with the rank bound, keeping the missing origin and
// the set of files on which a minimum-cost path makes captures.
struct Routes {
    int cost[9],land[9];
    // Union of possible victim squares on minimum 8-pawn assignments.
    U hits=0;
    Routes(){fill_n(cost,9,100);fill_n(land,9,0);}
    void walk(U p,unsigned free,int used,int files,U squares=0){
        if(!p){
            int h=free?countr_zero(free):8;
            if(used<cost[h]){cost[h]=used;land[h]=0;if(h==8)hits=0;}
            if(used==cost[h]){land[h]|=files;if(h==8)hits|=squares;}
            return;
        }
        int z=take(p),f=sq_file(z);
        for(unsigned a=free;a;a&=a-1){
            int j=countr_zero(a),d=abs(f-j);
            if(d>sq_rank(z)-1)continue;
            int mask=files;
            U possible=squares;
            int k=j;
            for(int i=1;i<=d;i++){
                k+=(k<f?1:-1);mask|=1<<k;
                for(int rank=1+i;rank<=sq_rank(z)-(d-i);++rank)
                    possible|=bit(make_sq(k,rank));
            }
            walk(p,free^(1u<<j),used+d,mask,possible);
        }
    }
};
inline const Routes& routes(U y){
    struct Slot{U y=0; Routes r;};
    static thread_local vector<Slot> memo(32768);
    auto& m=memo[(y*0x9e3779b97f4a7c15ULL)>>49];
    if(m.y!=y){
        m.y=y;m.r=Routes{};
        m.r.walk(y,255,0,0);
    }
    return m.r;
}
inline U orient(U x,int c){return c==0?x:__builtin_bswap64(x);}
// Called only with >=15 pawns. All blocked original officers counted in
// dead[] have both possible pawn capture origins occupied permanently.
// In particular they cannot be victims even of a capture-promotion.
inline bool walls(const Pos& p){
    int n[2],dead[2]{},loss[2],minc[2],needPromo[2]{};
    U y[2],b[2],q[2],r[2]; int cr[2],king[2];
    for(int c:{0,1}){
        y[c]=orient(p.p[c][P],c);n[c]=popcount(y[c]);
        if(n[c]>8)return false;
        if(n[c]<7)return true; // general material() handles this case
        b[c]=orient(p.p[c][B],c);q[c]=orient(p.p[c][Q],c);
        r[c]=orient(p.p[c][R],c);
        cr[c]=c?0:2;
        king[c]=lo(p.p[c][K])^(c==0?0:56);
        loss[c]=16-popcount(p.men(c));
        if(loss[c]<0)return false;
        auto& a=routes(y[c]);
        minc[c]=n[c]==8?a.cost[8]:*min_element(a.cost,a.cost+8);
    }
    if(n[0]+n[1]<15)return true;
    auto original=[&](int c){
        U a=y[c],bb=b[c];
        bool left=(a&0xa00)==0xa00,right=(a&0x5000)==0x5000;
        if(left){
            if(bb&BB_DARK_SQUARES&~bit(C1))return false;
            dead[c]+=!(bb&bit(C1));
        }
        if(right){
            if(bb&BB_LIGHT_SQUARES&~bit(F1))return false;
            dead[c]+=!(bb&bit(F1));
        }
        bool cl=left&&(bb&bit(C1)),fr=right&&(bb&bit(F1));
        // Without rights the K/Q cannot be the first piece to escape the
        // d/e box. Both castles are permanently blocked by the bishops.
        bool shell=cl&&fr&&(a&0x3e00)==0x3e00;
        if(cl&&(a&0x1e00)==0x1e00&&(cr[c]||shell)){
            if(q[c]&~bit(D1))return false;
            dead[c]+=!q[c];
            if(shell&&king[c]!=E1&&(king[c]!=D1||q[c]))return false;
        }
        // A3 with B2 home is necessarily the original a-pawn. It
        // always blocked the a-file on a2 or a3. Likewise on the h-side.
        auto wing=[&](bool wall,int edge,int near,int pawn){
            if(!wall||!(a&(bit(pawn)|bit(pawn+8))))return true;
            U room=bit(edge)|bit(near)|bit(pawn);
            // A rook may be absent. If both survive the native one
            // must still occupy this room.
            if(r[c]&room)return true;
            // Trapped and absent. Opposing surviving pawns cannot
            // have taken it if none reached the seventh rank.
            if(n[!c]==8 && !(y[!c]>>48))dead[c]++;
            return popcount(r[c])<2;
        };
        return wing(cl,A1,B1,A2)&&wing(fr,H1,G1,H2);
    };
    for(int c:{0,1})if(n[c]==8&&!original(c))return false;
    if(n[0]+n[1]==16)for(int c:{0,1}){
        int d=!c;
        // A foreign bishop cannot have entered a back-rank square
        // whose diagonal neighbors are all permanent home pawns.
        for(U x=orient(p.p[c][B],d)&BB_RANK_1;x;){
            U gate=slides(take(x),B,~U(0));
            if(!(gate&~y[d]))return false;
        }
        if(!minc[c]||minc[c]!=loss[d]-dead[d])continue;
        // Every non-boxed loss must be a pawn victim, with no EP or
        // promotion possible. Missing free bishops retain their color.
        U hit=orient(routes(y[c]).hits,c);
        for(int home:{int(C1),int(F1)}){
            U wall=home==C1?0xa00:0x5000;
            if((y[d]&wall)==wall)continue;
            U color=orient(home==C1?BB_DARK_SQUARES:BB_LIGHT_SQUARES,d);
            if(!(color&(p.p[d][B]|hit)))return false;
        }
    }
    for(int c:{0,1})if(n[c]==7){
        int d=!c;
        int budget=loss[d]-dead[d];
        if(minc[c]>budget)return false;
        // Union of possible files visited by the absent pawn. Before a
        // promotion the penultimate square cannot be permanently occupied
        // or attack an unmoved king (the pawn would have to be taken).
        U victims=0;int files=0;bool canPromote=false;
        auto& a=routes(y[c]);
        for(int h=0;h<8;h++)for(int j=0;j<8;j++){
            int spent=a.cost[h]+abs(j-h);
            if(spent>budget)continue;
            files|=1<<j;
            // Victim squares in the capturing side's orientation.
            // The missing pawn started on relative rank 6. EP can
            // only occur on file h with destination rank 5.
            for(int r=2;r<=min(6,6-abs(j-h));r++)victims|=bit(make_sq(j,r));
            if(y[d]&bit(8+j))continue;
            // A corner pawn on rank three with its neighbor home
            // blocked one of ranks two and three throughout. Entry on
            // rank two therefore requires the final diagonal step.
            if(!reproduce4&&(j==0||j==7)&&(y[d]&bit(16+j))&&(y[d]&bit(8+(j^1)))){
                spent=a.cost[h]+abs((j^1)-h)+1;
                if(spent>budget)continue;
            }
            if(cr[d]&&abs(j-4)==1)continue;
            if(spent<budget){canPromote=true;continue;}
            if((j==0&&(cr[d]&2))||(j==7&&(cr[d]&1))||(j==4&&cr[d]))continue;
            if((j==2||j==5)&&(b[d]&bit(j))&&
               (slides(j,B,~U(0))&y[d])==slides(j,B,~U(0)))continue;
            canPromote=true;
        }
        if(!canPromote){
            needPromo[c]=max(0,popcount(p.p[c][N])-2)+max(0,popcount(r[c])-2)
                +max(0,popcount(q[c])-1)+max(0,popcount(b[c]&BB_LIGHT_SQUARES)-1)
                +max(0,popcount(b[c]&BB_DARK_SQUARES)-1);
            if(needPromo[c]||!original(c))return false;
            if(minc[d]==loss[c]-dead[c]){
                auto& hits=routes(y[d]);
                if(reproduce4?!(hits.land[8]&files):!(hits.hits&victims))return false;
            }
        }
    }
    for(int c:{0,1})if(minc[c]>loss[!c]-dead[!c])return false;
    return true;
}
}
