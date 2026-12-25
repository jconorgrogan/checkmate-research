
#include <bits/stdc++.h>
using namespace std;
using B = uint64_t;
B bit(int i) { return 1ULL << i; }
int pop(B &z) { int i = __builtin_ctzll(z); z &= z - 1; return i; }
B jump[64];
string sqn(int s){return string(1,'a'+s%8)+char('1'+s/8);}
B rook_att_mask(int sq, B occ, B allowed) {
    B att = 0; int r = sq / 8, f = sq % 8;
    for (int rr = r + 1; rr < 8; rr++) { int s = rr * 8 + f; if (!(allowed & bit(s)) || (occ & bit(s))) break; att |= bit(s); }
    for (int rr = r - 1; rr >= 0; rr--) { int s = rr * 8 + f; if (!(allowed & bit(s)) || (occ & bit(s))) break; att |= bit(s); }
    for (int ff = f + 1; ff < 8; ff++) { int s = r * 8 + ff; if (!(allowed & bit(s)) || (occ & bit(s))) break; att |= bit(s); }
    for (int ff = f - 1; ff >= 0; ff--) { int s = r * 8 + ff; if (!(allowed & bit(s)) || (occ & bit(s))) break; att |= bit(s); }
    return att;
}
int main() {
    for (int i = 0; i < 64; i++) for (int j = 0; j < 64; j++) if (abs(i/8-j/8)*abs(i%8-j%8)==2) jump[i]|=bit(j);
    int printed = 0;
    for (int pm = 0; pm < 64; pm++) {
        B pawn_r36 = 0;
        if (pm&1) pawn_r36|=bit(24); if (pm&2) pawn_r36|=bit(40); if (pm&4) pawn_r36|=bit(47);
        if (pm&8) pawn_r36|=bit(23); if (pm&16) pawn_r36|=bit(45); if (pm&32) pawn_r36|=bit(21);
        int sq[36], ix[64]; fill(ix,ix+64,-1); int N=0;
        auto add_sq=[&](int s){ix[s]=N;sq[N++]=s;};
        add_sq(0); add_sq(8); B allowed_bb=bit(0)|bit(8);
        for(int s=16;s<48;s++) if(!(pawn_r36&bit(s))){add_sq(s);allowed_bb|=bit(s);}
        B adj[36]={},ok[2]={};
        for(int i=0;i<N;i++){for(int j=0;j<N;j++)if(jump[sq[i]]&bit(sq[j]))adj[i]|=bit(j);
            if(!(jump[sq[i]]&bit(4)))ok[0]|=bit(i); if(!(jump[sq[i]]&bit(60)))ok[1]|=bit(i);}
        int n_u[3], p_a[3][600], p_b[3][600], pid[36][36]; B pmask[3][600];
        n_u[0]=1; pmask[0][0]=0; n_u[1]=N; for(int i=0;i<N;i++){p_a[1][i]=i;pmask[1][i]=bit(i);}
        int c=0; for(int i=0;i<N;i++)for(int j=i+1;j<N;j++){p_a[2][c]=i;p_b[2][c]=j;pid[i][j]=pid[j][i]=c;pmask[2][c++]=bit(i)|bit(j);} n_u[2]=c;
        for (int kb=0;kb<=2;kb++) for(int kw=0;kw<=2;kw++){
            int NU=n_u[kb],NV=n_u[kw]; size_t TOT=(size_t)2*N*NU*NV;
            auto enc=[&](int t,int r,int u,int v)->size_t{return ((size_t)(t*N+r)*NU+u)*NV+v;};
            vector<uint8_t> dist(TOT,255); vector<size_t> q;
            for(int t:{0,1})for(int r:{0,1})for(int u=0;u<NU;u++){if(pmask[kb][u]&(bit(r)|~ok[0]))continue;
                for(int v=0;v<NV;v++){if(pmask[kw][v]&(bit(r)|pmask[kb][u]|~ok[1]))continue;size_t k=enc(t,r,u,v);dist[k]=0;q.push_back(k);}}
            for(size_t qi=0;qi<q.size();qi++){
                size_t k=q[qi]; int d=dist[k],v=k%NV,r1=k/NV,u=r1%NU,r2=r1/NU,r=r2%N,t=r2/N;
                B occ=bit(r)|pmask[kb][u]|pmask[kw][v];
                if(t==0){
                    size_t nk=enc(1,r,u,v); if(dist[nk]==255){dist[nk]=d+1;q.push_back(nk);}
                    if(kb==1){B ds=adj[p_a[1][u]]&ok[0]&~occ; while(ds){size_t n2=enc(1,r,pop(ds),v);if(dist[n2]==255){dist[n2]=d+1;q.push_back(n2);}}}
                    else if(kb==2)for(int x:{p_a[2][u],p_b[2][u]}){int oth=x^p_a[2][u]^p_b[2][u];B ds=adj[x]&ok[0]&~occ;while(ds){size_t n2=enc(1,r,pid[oth][pop(ds)],v);if(dist[n2]==255){dist[n2]=d+1;q.push_back(n2);}}}
                } else {
                    B occ_bb=0,ks=pmask[kb][u]|pmask[kw][v]; while(ks)occ_bb|=bit(sq[pop(ks)]);
                    B rdst=rook_att_mask(sq[r],occ_bb,allowed_bb); while(rdst){size_t n2=enc(0,ix[pop(rdst)],u,v);if(dist[n2]==255){dist[n2]=d+1;q.push_back(n2);}}
                    if(kw==1){B ds=adj[p_a[1][v]]&ok[1]&~occ; while(ds){size_t n2=enc(0,r,u,pop(ds));if(dist[n2]==255){dist[n2]=d+1;q.push_back(n2);}}}
                    else if(kw==2)for(int x:{p_a[2][v],p_b[2][v]}){int oth=x^p_a[2][v]^p_b[2][v];B ds=adj[x]&ok[1]&~occ;while(ds){size_t n2=enc(0,r,u,pid[oth][pop(ds)]);if(dist[n2]==255){dist[n2]=d+1;q.push_back(n2);}}}
                }
            }
            for(int t:{0,1})for(int r=2;r<N;r++)for(int u=0;u<NU;u++){if(pmask[kb][u]&(bit(r)|~ok[0]))continue;
                for(int v=0;v<NV;v++){if(pmask[kw][v]&(bit(r)|pmask[kb][u]|~ok[1]))continue;
                    if(dist[enc(t,r,u,v)]==255){
                        if(printed<15){
                            cout<<"UNR pm="<<pm<<" kb="<<kb<<" kw="<<kw<<" t="<<t<<" R="<<sqn(sq[r]);
                            cout<<" U={"; B bu=pmask[kb][u]; while(bu)cout<<sqn(sq[pop(bu)])<<",";
                            cout<<"} V={"; B bv=pmask[kw][v]; while(bv)cout<<sqn(sq[pop(bv)])<<",";
                            cout<<"}\n";
                            printed++;
                        }
                    }
                }
            }
            if(printed>=15) return 0;
        }
    }
}
