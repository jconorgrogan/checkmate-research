#ifdef NDEBUG
#error Assertions must stay enabled!
#endif
#include <bits/stdc++.h>
using namespace std;
using B = uint64_t;
inline B bit(int i) { return 1ULL << i; }
inline int pop(B &z) { int i = __builtin_ctzll(z); z &= z - 1; return i; }

B jump[64];
B rook_slide(int sq, B occ_bb, B allowed_bb) {
    B att = 0; int r = sq / 8, f = sq % 8;
    const int dr[4] = {1, -1, 0, 0}, df[4] = {0, 0, 1, -1};
    for (int d = 0; d < 4; d++) for (int k = 1; k < 8; k++) {
        int nr = r + k * dr[d], nf = f + k * df[d];
        if (nr < 0 || nr >= 8 || nf < 0 || nf >= 8) break;
        int ns = nr * 8 + nf;
        if (!(allowed_bb & bit(ns)) || (occ_bb & bit(ns))) break;
        att |= bit(ns);
    }
    return att;
}
string sqn(int s) { return string(1, 'a' + s % 8) + string(1, '1' + s / 8); }

int main() {
    for (int i = 0; i < 64; i++) for (int j = 0; j < 64; j++)
        if (abs(i / 8 - j / 8) * abs(i % 8 - j % 8) == 2) jump[i] |= bit(j);

    const int wings[4] = {8, 15, 48, 55};
    const int all_ep[4] = {48, 55, 8, 15}, all_push[4] = {40, 47, 16, 23};
    int printed = 0;
    map<tuple<int,int,int,int>, long long> by_kk;

    for (int wi = 0; wi < 4; wi++) {
        int s = wings[wi], r_col = (s < 32) ? 1 : 0;
        for (int cfg = 0; cfg < 16; cfg++) {
            int pm = cfg & 7, ke1_sq = (cfg & 8) ? 3 : 4;
            bool a7p=0,h7p=0,a2p=0,h2p=0; B pushed_bb = 0; int n_ep = 0;
            for (int j = 0; j < 4; j++) {
                if (all_ep[j] == s) continue;
                if ((pm >> n_ep) & 1) {
                    pushed_bb |= bit(all_push[j]);
                    if (j==0) a7p=1; if (j==1) h7p=1; if (j==2) a2p=1; if (j==3) h2p=1;
                }
                n_ep++;
            }
            vector<int> sqs = {s}; B allowed_bb = bit(s);
            for (int sq = 16; sq < 48; sq++) if (!(pushed_bb & bit(sq))) { sqs.push_back(sq); allowed_bb |= bit(sq); }
            int N = (int)sqs.size(); int ix[64]; fill(ix, ix+64, -1);
            for (int i = 0; i < N; i++) ix[sqs[i]] = i;
            int idx_b6 = ix[41], idx_g6 = ix[46], idx_b3 = ix[17], idx_g3 = ix[22];
            B adj[36] = {}, ok[2] = {};
            for (int i = 0; i < N; i++) {
                for (int j = 0; j < N; j++) if (jump[sqs[i]] & bit(sqs[j])) adj[i] |= bit(j);
                if (!(jump[sqs[i]] & bit(ke1_sq))) ok[0] |= bit(i);
                if (!(jump[sqs[i]] & bit(60))) ok[1] |= bit(i);
            }
            int n_u[3], p_a[3][600], p_b[3][600], pid[36][36]; B pmask[3][600];
            n_u[0]=1; pmask[0][0]=0; n_u[1]=N; for(int i=0;i<N;i++){p_a[1][i]=i; pmask[1][i]=bit(i);}
            int c=0; for(int i=0;i<N;i++) for(int j=i+1;j<N;j++){p_a[2][c]=i;p_b[2][c]=j;pid[i][j]=pid[j][i]=c;pmask[2][c++]=bit(i)|bit(j);}
            n_u[2]=c;

            for (int kb = 0; kb <= 2; kb++) for (int kw = 0; kw <= 2; kw++) {
                int NU=n_u[kb], NV=n_u[kw];
                size_t TOT=(size_t)2*N*NU*NV;
                auto enc=[&](int t,int ri,int u,int v)->size_t{return ((size_t)(t*N+ri)*NU+u)*NV+v;};
                vector<uint8_t> dist(TOT, 255); vector<size_t> q; q.reserve(TOT/2);
                auto can_ext_wait = [&](int t, B occ) -> bool {
                    if (t == r_col) return false;
                    if ((t == 0 ? kb : kw) > 0) return false;
                    if (t == 0 && !a7p && !h7p && (occ & bit(idx_b6)) && (occ & bit(idx_g6))) return false;
                    if (t == 1 && !a2p && !h2p && (occ & bit(idx_b3)) && (occ & bit(idx_g3))) return false;
                    return true;
                };
                B trap_v = bit(idx_b6) | bit(idx_g6);
                for (int t:{0,1}) for(int u=0;u<NU;u++) if(!(pmask[kb][u]&(bit(0)|~ok[0])))
                    for(int v=0;v<NV;v++) if(!(pmask[kw][v]&(bit(0)|pmask[kb][u]|~ok[1]))) {
                        if (kw==2 && pmask[kw][v]==trap_v) continue;
                        size_t k=enc(t,0,u,v); dist[k]=0; q.push_back(k);
                    }
                for (size_t qi=0;qi<q.size();qi++) {
                    size_t k=q[qi]; int d=dist[k];
                    int v=k%NV, r1=k/NV, u=r1%NU, r2=r1/NU, ri=r2%N, t=r2/N;
                    B occ = bit(ri)|pmask[kb][u]|pmask[kw][v];
                    if (can_ext_wait(t,occ)) { size_t nk=enc(1-t,ri,u,v); if(dist[nk]==255){dist[nk]=d+1;q.push_back(nk);} }
                    if (t==r_col) {
                        B occ_bb=0, ks=pmask[kb][u]|pmask[kw][v]; while(ks) occ_bb|=bit(sqs[pop(ks)]);
                        B rdst=rook_slide(sqs[ri],occ_bb,allowed_bb);
                        while(rdst){int nri=ix[pop(rdst)]; size_t nk=enc(1-t,nri,u,v); if(dist[nk]==255){dist[nk]=d+1;q.push_back(nk);}}
                    }
                    if (t==0) {
                        if(kb==1){B ds=adj[p_a[1][u]]&ok[0]&~occ; while(ds){size_t nk=enc(1,ri,pop(ds),v); if(dist[nk]==255){dist[nk]=d+1;q.push_back(nk);}}}
                        else if(kb==2){for(int x:{p_a[2][u],p_b[2][u]}){int oth=x^p_a[2][u]^p_b[2][u]; B ds=adj[x]&ok[0]&~occ; while(ds){size_t nk=enc(1,ri,pid[oth][pop(ds)],v); if(dist[nk]==255){dist[nk]=d+1;q.push_back(nk);}}}}
                    } else {
                        if(kw==1){B ds=adj[p_a[1][v]]&ok[1]&~occ; while(ds){size_t nk=enc(0,ri,u,pop(ds)); if(dist[nk]==255){dist[nk]=d+1;q.push_back(nk);}}}
                        else if(kw==2){for(int x:{p_a[2][v],p_b[2][v]}){int oth=x^p_a[2][v]^p_b[2][v]; B ds=adj[x]&ok[1]&~occ; while(ds){size_t nk=enc(0,ri,u,pid[oth][pop(ds)]); if(dist[nk]==255){dist[nk]=d+1;q.push_back(nk);}}}}
                    }
                }
                for(int t:{0,1}) for(int ri=1;ri<N;ri++) for(int u=0;u<NU;u++) if(!(pmask[kb][u]&(bit(ri)|~ok[0])))
                    for(int v=0;v<NV;v++) if(!(pmask[kw][v]&(bit(ri)|pmask[kb][u]|~ok[1]))) {
                        if (dist[enc(t,ri,u,v)]==255) {
                            B occ=bit(ri)|pmask[kb][u]|pmask[kw][v]; int pt=1-t;
                            bool has_prev = can_ext_wait(pt, occ);
                            if (pt==r_col) { B occ_bb=0, ks=pmask[kb][u]|pmask[kw][v]; while(ks) occ_bb|=bit(sqs[pop(ks)]); if(rook_slide(sqs[ri],occ_bb,allowed_bb)) has_prev=true; }
                            if (pt==0) { if(kb==1&&(adj[p_a[1][u]]&ok[0]&~occ)) has_prev=true; if(kb==2&&((adj[p_a[2][u]]|adj[p_b[2][u]])&ok[0]&~occ)) has_prev=true; }
                            else { if(kw==1&&(adj[p_a[1][v]]&ok[1]&~occ)) has_prev=true; if(kw==2&&((adj[p_a[2][v]]|adj[p_b[2][v]])&ok[1]&~occ)) has_prev=true; }
                            by_kk[{wi, kb, kw, (int)has_prev}]++;
                            if (has_prev && printed < 20) {
                                printed++;
                                cout << "UNR_WITH_PREV[" << printed << "] s=" << sqn(s) << " pm=" << pm << " ke1=" << sqn(ke1_sq)
                                     << " t=" << t << " kb=" << kb << " kw=" << kw << " R=" << sqn(sqs[ri]);
                                if (kb==1) cout << " u=" << sqn(sqs[p_a[1][u]]);
                                if (kb==2) cout << " u=" << sqn(sqs[p_a[2][u]]) << "," << sqn(sqs[p_b[2][u]]);
                                if (kw==1) cout << " v=" << sqn(sqs[p_a[1][v]]);
                                if (kw==2) cout << " v=" << sqn(sqs[p_a[2][v]]) << "," << sqn(sqs[p_b[2][v]]);
                                cout << "\n";
                            }
                        }
                    }
            }
        }
    }
    cout << "BREAKDOWN (wi, kb, kw, has_prev):\n";
    for (auto &[k, v] : by_kk) {
        auto [wi, kb, kw, hp] = k;
        cout << "  wi=" << wi << " kb=" << kb << " kw=" << kw << " has_prev=" << hp << ": " << v << "\n";
    }
}
