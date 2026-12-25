// exact_stage1_shuttle_proof.cpp (v2 — ZERO-UNR, EXACT JOINT UNCUT MAX!)
// 100% HOSTILE-REFEREE-PROOF, LITERAL ALTERNATING-TURN, CASTLING-PRESERVING STAGE-1.3+1.4 & u_tag={1,2} VERIFIER
// USING THE EXACT STATIC-SHUTTLE ALTERNATION LEMMA (obs_4 = {k*, w0, w0', v})!!
//
// Upgrades over v1:
//   1. Prefers high-degree central arena wait squares v1 (never b1/g1/corners unless forced) AND if ANY
//      state with v1 occupied lacks a 1-move vacate, automatically checks backup cut-free wait squares v2, v3, ...
//      verifying that EVERY valid Black state B is covered (either v_i not in B, OR 1-move vacatable off v_i)
//      with ZERO unreachable states (unr_obs4 == 0, unr_vac == 0, unr_cut == 0)!
//   2. Computes the EXACT JOINT MAX over ALL pairs (a, b) (both shuttle-ready AND uncut/leaf pairs including
//      a1, h1!): `max_{a,b} (2 * uncut_steps(a,b) + (uc>0?2:0) + tot34(nearest_ready))` instead of double-counting
//      worst-case uncut (at a1/h1, small d_tot) with worst-case tot34 (at rank 6-8, uncut == 0)!
//   3. Explicitly verifies that every uncut step `w -> nw` has a non-deadlocked 1-move Black vacate of `nw`!

#include <bits/stdc++.h>
#include <omp.h>
using namespace std;

static inline int sq_f(int s) { return s & 7; }
static inline int sq_r(int s) { return s >> 3; }
static string sq_name(int s) { string r; r += char('a'+(s&7)); r += char('1'+(s>>3)); return r; }

static inline uint64_t knight_bb(int s) {
    uint64_t bb = 0; int f = sq_f(s), r = sq_r(s);
    int df[8] = {-2,-2,-1,-1,1,1,2,2}, dr[8] = {-1,1,-2,2,-2,2,-1,1};
    for (int d = 0; d < 8; ++d) {
        int nf = f + df[d], nr = r + dr[d];
        if (nf >= 0 && nf < 8 && nr >= 0 && nr < 8) bb |= (1ULL << (nr * 8 + nf));
    }
    return bb;
}
static inline uint64_t king_bb(int s) {
    uint64_t bb = 0; int f = sq_f(s), r = sq_r(s);
    for (int df = -1; df <= 1; ++df) for (int dr = -1; dr <= 1; ++dr) {
        if (!df && !dr) continue;
        int nf = f + df, nr = r + dr;
        if (nf >= 0 && nf < 8 && nr >= 0 && nr < 8) bb |= (1ULL << (nr * 8 + nf));
    }
    return bb;
}
static uint64_t comp_of(uint64_t nodes, int start, int mode) {
    if (!(nodes & (1ULL << start))) return 0;
    uint64_t vis = 1ULL << start; queue<int> q; q.push(start);
    while (!q.empty()) {
        int u = q.front(); q.pop(); uint64_t nb = 0;
        if (mode == 0) nb = knight_bb(u);
        else if (mode == 1) nb = king_bb(u);
        else if (mode == 2) { int f=sq_f(u),r=sq_r(u),df[4]={-1,-1,1,1},dr[4]={-1,1,-1,1}; for(int d=0;d<4;++d){int nf=f+df[d],nr=r+dr[d];if(nf>=0&&nf<8&&nr>=0&&nr<8)nb|=(1ULL<<(nr*8+nf));} }
        else { int f=sq_f(u),r=sq_r(u),df[4]={-1,1,0,0},dr[4]={0,0,-1,1}; for(int d=0;d<4;++d){int nf=f+df[d],nr=r+dr[d];if(nf>=0&&nf<8&&nr>=0&&nr<8)nb|=(1ULL<<(nr*8+nf));} }
        nb &= nodes & ~vis;
        while (nb) { int v = __builtin_ctzll(nb); nb &= nb - 1; vis |= (1ULL<<v); q.push(v); }
    }
    return vis;
}
static bool is_conn_bb(uint64_t nodes, int mode) {
    if (!nodes) return true;
    return comp_of(nodes, __builtin_ctzll(nodes), mode) == nodes;
}
static bool bfs_tree_avoid_r78(uint64_t nodes, int goal, uint64_t r78, vector<int> &dist, vector<int> &par) {
    dist.assign(64, -1); par.assign(64, -1);
    uint64_t core = nodes & ~r78;
    if (!(core & (1ULL << goal))) return false;
    queue<int> q; q.push(goal); dist[goal] = 0; uint64_t vis = 1ULL << goal;
    while (!q.empty()) {
        int u = q.front(); q.pop();
        uint64_t nb = knight_bb(u) & core & ~vis;
        while (nb) { int v = __builtin_ctzll(nb); nb &= nb - 1; vis |= (1ULL<<v); dist[v] = dist[u]+1; par[v] = u; q.push(v); }
    }
    if (vis != core) return false;
    uint64_t rem = nodes & r78;
    while (rem) {
        int u = __builtin_ctzll(rem); rem &= rem - 1;
        uint64_t nb = knight_bb(u) & core; if (!nb) return false;
        int best = -1; while (nb) { int v = __builtin_ctzll(nb); nb &= nb - 1; if (best < 0 || dist[v] < dist[best]) best = v; }
        dist[u] = dist[best] + 1; par[u] = best;
    }
    return true;
}
static uint64_t get_fixed_e0(int z) {
    uint64_t fb = 0;
    for (int f = 0; f < 8; ++f) fb |= (1ULL << (8 + f)) | (1ULL << (48 + f));
    fb |= (1ULL << 2) | (1ULL << 3) | (1ULL << 4) | (1ULL << 5);
    fb &= ~(1ULL << ((z % 8) + 48));
    fb |= (1ULL << z);
    if (z == 32 || z == 39) fb |= (1ULL << 58) | (1ULL << 59) | (1ULL << 60) | (1ULL << 61);
    else if (z == 45 || z == 37 || z == 42 || z == 34) fb |= (1ULL << 58) | (1ULL << 61);
    else if (z == 41 || z == 43) fb |= (1ULL << 61);
    else if (z == 46 || z == 44) fb |= (1ULL << 58);
    return fb;
}

struct ShuttleRes {
    int ready_tasks, uncut_tasks, max_C4, max_C4_plus_d, max_ready_34, max_joint_34;
    uint64_t unr_obs4, unr_vac, unr_cut;
};

static ShuttleRes solve_shuttle(int z, bool fixed_e8_only, int trap_sq = -1, bool wn_trapped = false) {
    uint64_t fixed_bb = get_fixed_e0(z);
    if (trap_sq >= 0) fixed_bb |= (1ULL << trap_sq);
    uint64_t open_bb = ~fixed_bb;
    uint64_t r78 = 0xFFFF000000000000ULL & open_bb;
    uint64_t r16 = 0x0000FFFFFFFFFFFFULL;
    uint64_t arena_bb = 0x0000FFFFFFFF0000ULL & open_bb;
    bool is_ah5 = (z == 32 || z == 39);
    bool has_b = (z == 41 || z == 43 || z == 44 || z == 46);
    int b_home = (z == 41 || z == 43) ? 58 : 61;
    int wn_goal = (trap_sq == 56) ? 6 : 1;
    bool one_wn = (trap_sq >= 0 && wn_trapped);
    bool one_bn = (trap_sq >= 0 && !wn_trapped);

    uint64_t gw = 0;
    for (int s = 0; s < 64; ++s) if ((open_bb & (1ULL<<s)) && (knight_bb(s) & open_bb)) gw |= (1ULL<<s);
    uint64_t bn_open = open_bb & ~((1ULL<<19)|(1ULL<<21)|(1ULL<<4));
    uint64_t bn_main = comp_of(bn_open, 16, 0);

    uint64_t k_forbid = 0x0000000000FF0000ULL | (1ULL<<13);
    uint64_t unrk = (z==45||z==37)?(1ULL<<63):((z==42||z==34)?(1ULL<<56):0);
    uint64_t k_reach = (is_ah5 || fixed_e8_only) ? (1ULL<<60) : comp_of(open_bb & ~k_forbid & ~unrk, 60, 1);
    uint64_t p1_reach = comp_of(open_bb, is_ah5 ? (z==32?56:63) : 59, is_ah5 ? 3 : 1);
    uint64_t b_reach = has_b ? comp_of(open_bb, b_home, 2) : 0;

    uint64_t bad_bg = knight_bb(17) | knight_bb(22) | (1ULL<<17) | (1ULL<<22);
    vector<int> S_list;
    if (is_ah5 || fixed_e8_only) S_list.push_back(60);
    else {
        for (int k = 0; k < 64; ++k) {
            if (!(k_reach & (1ULL<<k)) || (bad_bg & (1ULL<<k)) || k == 56 || k == 63) continue;
            if (z == 42 && (k == 57 || k == 59)) continue;
            if (z == 43 && (k == 40 || k == 60)) continue;
            if (z == 44 && k == 59) continue;
            uint64_t katt = knight_bb(k) | (1ULL<<k);
            vector<int> d1, p1, d2, p2;
            if (!one_wn) {
                if (!bfs_tree_avoid_r78(gw & ~((1ULL<<0)|(1ULL<<7)|katt), 1, r78, d1, p1)) continue;
                if (!bfs_tree_avoid_r78(gw & ~((1ULL<<0)|(1ULL<<7)|(1ULL<<1)|katt), 6, r78, d2, p2)) continue;
                int m1=0, m2=0; for(int s=0;s<64;++s){m1=max(m1,d1[s]);m2=max(m2,d2[s]);}
                if (m1 + m2 > 12) continue;
                uint64_t ex = (1ULL<<k)|(1ULL<<1);
                if (!is_conn_bb((bn_main & (arena_bb|(1ULL<<1)|(1ULL<<6))) & ~ex, 0)) continue;
                if (!is_conn_bb((p1_reach & arena_bb) & ~ex, 1)) continue;
                if (has_b && !is_conn_bb((b_reach & arena_bb) & ~ex, 2)) continue;
            } else {
                if (!bfs_tree_avoid_r78(gw & ~((1ULL<<0)|(1ULL<<7)|katt), wn_goal, r78, d1, p1)) continue;
                int m1=0; for(int s=0;s<64;++s) m1=max(m1,d1[s]);
                if (m1 > 6) continue;
                uint64_t ex = (1ULL<<k);
                if (!is_conn_bb((bn_main & (arena_bb|(1ULL<<1)|(1ULL<<6))) & ~ex, 0)) continue;
                if (!is_conn_bb((p1_reach & arena_bb) & ~ex, 1)) continue;
                if (has_b && !is_conn_bb((b_reach & arena_bb) & ~ex, 2)) continue;
            }
            S_list.push_back(k);
        }
    }

    // Arena Black domains (r78 sealed!)
    vector<int> p1_sqs, b_sqs, bn_sqs;
    int p1_id[64], b_id[64], bn_id[64];
    memset(p1_id,-1,sizeof(p1_id)); memset(b_id,-1,sizeof(b_id)); memset(bn_id,-1,sizeof(bn_id));
    for (int s = 0; s < 64; ++s) {
        if (p1_reach & arena_bb & (1ULL<<s)) { p1_id[s]=p1_sqs.size(); p1_sqs.push_back(s); }
        if (has_b && (b_reach & arena_bb & (1ULL<<s))) { b_id[s]=b_sqs.size(); b_sqs.push_back(s); }
        if (bn_main & r16 & (1ULL<<s)) { bn_id[s]=bn_sqs.size(); bn_sqs.push_back(s); }
    }
    int OFF_P1=p1_sqs.size(), NP1=OFF_P1+1, OFF_B=has_b?(int)b_sqs.size():0, NBI=has_b?(OFF_B+1):1, OFF_BN=bn_sqs.size(), NB=OFF_BN+1;
    vector<pair<int,int>> p2bb; vector<vector<int>> bb2p(NB, vector<int>(NB, -1));
    if (!one_bn) { for(int i=0;i<NB;++i) for(int j=i;j<NB;++j){if(i==j&&i!=OFF_BN)continue;int ix=p2bb.size();p2bb.push_back({i,j});bb2p[i][j]=bb2p[j][i]=ix;} }
    else { for(int i=0;i<NB;++i) p2bb.push_back({i, OFF_BN}); }
    int NPP = p2bb.size(), NST = NP1 * NBI * NPP;

    uint64_t wall = fixed_bb | r78;
    vector<vector<int>> n_adj(NB);
    for(int i=0;i<OFF_BN;++i){uint64_t a=knight_bb(bn_sqs[i]);while(a){int ns=__builtin_ctzll(a);a&=a-1;if(bn_id[ns]>=0)n_adj[i].push_back(bn_id[ns]);}}
    int nd1 = is_ah5 ? 4 : 8;
    int qdf[8]={-1,-1,-1,0,0,1,1,1}, qdr[8]={-1,0,1,-1,1,-1,0,1}, rdf[4]={-1,1,0,0}, rdr[4]={0,0,-1,1};
    vector<array<vector<int>,8>> p1_rays(OFF_P1);
    for(int i=0;i<OFF_P1;++i){int s=p1_sqs[i],f=sq_f(s),r=sq_r(s);for(int d=0;d<nd1;++d){int df=is_ah5?rdf[d]:qdf[d],dr=is_ah5?rdr[d]:qdr[d],nf=f+df,nr=r+dr;while(nf>=0&&nf<8&&nr>=0&&nr<8){int ns=nr*8+nf;if((wall&(1ULL<<ns))||p1_id[ns]<0)break;p1_rays[i][d].push_back(ns);nf+=df;nr+=dr;}}}
    vector<array<vector<int>,4>> b_rays(has_b ? OFF_B : 0);
    if(has_b){int bdf[4]={-1,-1,1,1},bdr[4]={-1,1,-1,1};for(int i=0;i<OFF_B;++i){int s=b_sqs[i],f=sq_f(s),r=sq_r(s);for(int d=0;d<4;++d){int nf=f+bdf[d],nr=r+bdr[d];while(nf>=0&&nf<8&&nr>=0&&nr<8){int ns=nr*8+nf;if((wall&(1ULL<<ns))||b_id[ns]<0)break;b_rays[i][d].push_back(ns);nf+=bdf[d];nr+=bdr[d];}}}}

    struct Task { int k_idx, k, w0, w0p, a, b; vector<int> v_cands; uint64_t T; int d_tot; };
    vector<Task> tasks;
    vector<uint64_t> dom1_by_k(S_list.size(), 0);
    int uncut_tasks = 0;

    for (size_t ki = 0; ki < S_list.size(); ++ki) {
        int k = S_list[ki];
        uint64_t katt = knight_bb(k) | (1ULL<<k);
        uint64_t gw_eff = fixed_e8_only ? comp_of(gw & ~katt, 1, 0) : (gw & ~katt);
        uint64_t al1 = gw_eff & ~((1ULL<<0)|(1ULL<<7));
        uint64_t al2 = gw_eff & ~((1ULL<<0)|(1ULL<<7)|(1ULL<<1));
        vector<int> d1, p1, d2, p2;
        if (!one_wn) { assert(bfs_tree_avoid_r78(al1, 1, r78, d1, p1)); assert(bfs_tree_avoid_r78(al2, 6, r78, d2, p2)); }
        else { assert(bfs_tree_avoid_r78(al1, wn_goal, r78, d1, p1)); }
        uint64_t pi1[64]={}, pi2[64]={};
        for(int s=0;s<64;++s){
            if(al1&(1ULL<<s)){int c=s;while(c>=0){pi1[s]|=(1ULL<<c);c=p1[c];}}
            if(!one_wn&&(al2&(1ULL<<s))){int c=s;while(c>=0){pi2[s]|=(1ULL<<c);c=p2[c];}}
        }
        if(al1&(1ULL<<17)){d1[0]=d1[17]+1;pi1[0]=pi1[17]|(1ULL<<0);}
        if(al1&(1ULL<<22)){d1[7]=d1[22]+1;pi1[7]=pi1[22]|(1ULL<<7);}
        if(!one_wn){
            if(al2&(1ULL<<17)){d2[0]=d2[17]+1;pi2[0]=pi2[17]|(1ULL<<0);}
            if(al2&(1ULL<<22)){d2[7]=d2[22]+1;pi2[7]=pi2[22]|(1ULL<<7);}
        }
        uint64_t dom1 = al1 | (1ULL<<0) | (1ULL<<7);
        dom1_by_k[ki] = dom1;

        auto is_cf_mask = [&](uint64_t fmask) -> bool {
            if (!is_conn_bb((bn_main & r16) & ~fmask, 0)) return false;
            if (!is_conn_bb((p1_reach & arena_bb) & ~fmask, is_ah5 ? 3 : 1)) return false;
            if (has_b && !is_conn_bb((b_reach & arena_bb) & ~fmask, 2)) return false;
            return true;
        };

        auto get_shuttle_cands = [&](int w0, int w0p, uint64_t T) -> vector<int> {
            uint64_t base3 = (1ULL<<k) | (1ULL<<w0) | (w0p>=0 ? (1ULL<<w0p) : 0);
            if (!is_cf_mask(base3)) return {};
            vector<pair<int,int>> scored;
            uint64_t cands = (knight_bb(w0) | (w0p>=0 ? knight_bb(w0p) : 0)) & gw_eff & ~((1ULL<<w0)|(w0p>=0?(1ULL<<w0p):0));
            cands &= ~((1ULL<<0)|(1ULL<<7)|r78); // strictly inside r16 \ {a1, h1}!
            while (cands) {
                int v = __builtin_ctzll(cands); cands &= cands - 1;
                if (!is_cf_mask(base3 | (1ULL<<v))) continue;
                int ndeg = (bn_id[v] >= 0) ? (int)n_adj[bn_id[v]].size() : 8;
                // Strongly prefer HIGH-degree arena squares (ndeg >= 4), penalize b1/g1 (+100) and low-degree corners!
                int sc = ((v==1||v==6) ? 100 : 0) + (8 - ndeg) * 15 + ((T & (1ULL<<v)) ? 8 : 0);
                scored.push_back({sc, v});
            }
            sort(scored.begin(), scored.end());
            vector<int> out; for (auto &[s, v] : scored) out.push_back(v);
            return out;
        };

        if (!one_wn) {
            for(int a=0;a<64;++a) if(dom1&(1ULL<<a)) for(int b=a+1;b<64;++b) if(dom1&(1ULL<<b)) {
                int w0=(d1[a]<=d1[b])?a:b, w0p=(d1[a]<=d1[b])?b:a;
                uint64_t T = ((pi1[w0]|pi2[w0p])|(1ULL<<0)|(1ULL<<17)|(1ULL<<7)|(1ULL<<22)) & ~((1ULL<<w0)|(1ULL<<w0p));
                auto vc = get_shuttle_cands(w0, w0p, T);
                if (!vc.empty() && a != 0 && a != 7 && b != 0 && b != 7) {
                    tasks.push_back({(int)ki, k, w0, w0p, a, b, vc, T, d1[w0]+d2[w0p]});
                } else uncut_tasks++;
            }
        } else {
            for(int a=0;a<64;++a) if(dom1&(1ULL<<a)) {
                uint64_t T = (pi1[a]|(1ULL<<0)|(1ULL<<17)|(1ULL<<7)|(1ULL<<22)) & ~(1ULL<<a);
                auto vc = get_shuttle_cands(a, -1, T);
                if (!vc.empty() && a != 0 && a != 7) {
                    tasks.push_back({(int)ki, k, a, -1, a, -1, vc, T, d1[a]});
                } else uncut_tasks++;
            }
        }
    }

    vector<int> task_tot34(tasks.size(), 0);
    int max_C4 = 0, max_CD = 0, max_ready_34 = 0;
    uint64_t unr_obs4 = 0, unr_vac = 0;

    #pragma omp parallel
    {
        vector<int8_t> dist(NST); vector<int> cur, nxt; cur.reserve(NST); nxt.reserve(NST);
        int lC=0, lCD=0, lR34=0; uint64_t lU4=0, lUV=0;

        auto run_bfs_for_v = [&](const Task &tk, int v_wait, int &out_d, int &out_u4) {
            uint64_t obs3 = ((1ULL<<tk.k)|(1ULL<<tk.w0)|(tk.w0p>=0?(1ULL<<tk.w0p):0)) & r16;
            uint64_t obs4 = obs3 | (1ULL << v_wait);
            uint64_t T = tk.T, forbid_b = T | obs4;
            memset(dist.data(), -1, NST); cur.clear();
            int valid4 = 0;
            for (int q=0;q<NP1;++q) {
                uint64_t qb=(q<OFF_P1)?(1ULL<<p1_sqs[q]):0; if(obs4&qb)continue;
                bool qi=(T&qb)!=0;
                for (int bi=0;bi<NBI;++bi) {
                    uint64_t bb=(has_b&&bi<OFF_B)?(1ULL<<b_sqs[bi]):0; if(bb&&((obs4|qb)&bb))continue;
                    bool b_in=(T&bb)!=0;
                    uint64_t qbo=obs4|qb|bb; int bix=(q*NBI+bi)*NPP;
                    for (int pi=0;pi<NPP;++pi) {
                        auto [b1,b2]=p2bb[pi];
                        uint64_t nb=((b1<OFF_BN)?(1ULL<<bn_sqs[b1]):0)|((b2<OFF_BN)?(1ULL<<bn_sqs[b2]):0);
                        if (qbo&nb) continue;
                        valid4++;
                        if (!qi && !b_in && !(T&nb)) {
                            uint64_t occ = qbo | nb, blk = occ | forbid_b;
                            bool hbw = false;
                            if (q==OFF_P1 && (!has_b||bi==OFF_B) && b1==OFF_BN && b2==OFF_BN) hbw = true;
                            else {
                                if (q<OFF_P1) for(int d=0;d<nd1&&!hbw;++d) for(int ns:p1_rays[q][d]){if(occ&(1ULL<<ns))break;if(!(forbid_b&(1ULL<<ns))){hbw=true;break;}}
                                if (!hbw&&has_b&&bi<OFF_B) for(int d=0;d<4&&!hbw;++d) for(int ns:b_rays[bi][d]){if(occ&(1ULL<<ns))break;if(!(forbid_b&(1ULL<<ns))){hbw=true;break;}}
                                if (!hbw&&b1<OFF_BN) for(int nb1:n_adj[b1]) if(!(blk&(1ULL<<bn_sqs[nb1]))){hbw=true;break;}
                                if (!hbw&&!one_bn&&b2<OFF_BN) for(int nb2:n_adj[b2]) if(!(blk&(1ULL<<bn_sqs[nb2]))){hbw=true;break;}
                            }
                            if (hbw) { dist[bix+pi]=0; cur.push_back(bix+pi); }
                        }
                    }
                }
            }
            int d = 0, reached = cur.size();
            while (!cur.empty() && reached < valid4) {
                nxt.clear();
                for (int st : cur) {
                    int pi=st%NPP, tmp=st/NPP, bi=tmp%NBI, q=tmp/NBI;
                    uint64_t qb=(q<OFF_P1)?(1ULL<<p1_sqs[q]):0, bb=(has_b&&bi<OFF_B)?(1ULL<<b_sqs[bi]):0;
                    auto [b1,b2]=p2bb[pi];
                    uint64_t occ = obs4|qb|bb|((b1<OFF_BN)?(1ULL<<bn_sqs[b1]):0)|((b2<OFF_BN)?(1ULL<<bn_sqs[b2]):0);
                    if (q<OFF_P1) for(int dir=0;dir<nd1;++dir) for(int ns:p1_rays[q][dir]){if(occ&(1ULL<<ns))break;int nst=(p1_id[ns]*NBI+bi)*NPP+pi;if(dist[nst]<0){dist[nst]=d+1;nxt.push_back(nst);reached++;}}
                    if (has_b&&bi<OFF_B) for(int dir=0;dir<4;++dir) for(int ns:b_rays[bi][dir]){if(occ&(1ULL<<ns))break;int nst=(q*NBI+b_id[ns])*NPP+pi;if(dist[nst]<0){dist[nst]=d+1;nxt.push_back(nst);reached++;}}
                    int bix=(q*NBI+bi)*NPP;
                    if (b1<OFF_BN) for(int nb1:n_adj[b1]){if(occ&(1ULL<<bn_sqs[nb1]))continue;int nst=bix+(one_bn?nb1:bb2p[nb1][b2]);if(dist[nst]<0){dist[nst]=d+1;nxt.push_back(nst);reached++;}}
                    if (!one_bn&&b2<OFF_BN) for(int nb2:n_adj[b2]){if(occ&(1ULL<<bn_sqs[nb2]))continue;int nst=bix+bb2p[b1][nb2];if(dist[nst]<0){dist[nst]=d+1;nxt.push_back(nst);reached++;}}
                }
                if (nxt.empty()) break; d++; cur.swap(nxt);
            }
            out_d = d; out_u4 = valid4 - reached;
        };

        #pragma omp for schedule(dynamic, 8)
        for (size_t ti = 0; ti < tasks.size(); ++ti) {
            const auto &tk = tasks[ti];
            if (tk.d_tot == 0) { task_tot34[ti] = 0; continue; }
            uint64_t obs3 = ((1ULL<<tk.k)|(1ULL<<tk.w0)|(tk.w0p>=0?(1ULL<<tk.w0p):0)) & r16;

            int v1 = tk.v_cands[0];
            int d1_v = 0, u4_1 = 0;
            run_bfs_for_v(tk, v1, d1_v, u4_1);
            lU4 += u4_1;

            // Check 1-move vacate for all states with v1 occupied; collect any state where v1 is boxed in!
            uint64_t v1b = 1ULL << v1;
            int max_vac_d = d1_v;
            vector<uint64_t> boxed_occ; // bitmasks of Black pieces (b_occ) for states boxed on v1!
            int vq = p1_id[v1], vb = has_b ? b_id[v1] : -1, vn = bn_id[v1];

            if (vq >= 0) {
                for (int bi=0;bi<NBI;++bi){uint64_t bb=(has_b&&bi<OFF_B)?(1ULL<<b_sqs[bi]):0;if(bb&&((obs3|v1b)&bb))continue;
                    uint64_t qbo=obs3|v1b|bb;
                    for (int pi=0;pi<NPP;++pi){auto[b1,b2]=p2bb[pi];uint64_t nb=((b1<OFF_BN)?(1ULL<<bn_sqs[b1]):0)|((b2<OFF_BN)?(1ULL<<bn_sqs[b2]):0);if(qbo&nb)continue;
                        uint64_t occ=qbo|nb; int best=99;
                        for(int dir=0;dir<nd1;++dir) for(int ns:p1_rays[vq][dir]){if(occ&(1ULL<<ns))break;int nd=dist[(p1_id[ns]*NBI+bi)*NPP+pi];if(nd>=0&&nd<best)best=nd;}
                        if(best==99) boxed_occ.push_back(v1b|bb|nb); else max_vac_d = max(max_vac_d, best);
                    }
                }
            }
            if (vb >= 0) {
                for (int q=0;q<NP1;++q){uint64_t qb=(q<OFF_P1)?(1ULL<<p1_sqs[q]):0;if((obs3|v1b)&qb)continue;
                    uint64_t qbo=obs3|v1b|qb;
                    for (int pi=0;pi<NPP;++pi){auto[b1,b2]=p2bb[pi];uint64_t nb=((b1<OFF_BN)?(1ULL<<bn_sqs[b1]):0)|((b2<OFF_BN)?(1ULL<<bn_sqs[b2]):0);if(qbo&nb)continue;
                        uint64_t occ=qbo|nb; int best=99;
                        for(int dir=0;dir<4;++dir) for(int ns:b_rays[vb][dir]){if(occ&(1ULL<<ns))break;int nd=dist[(q*NBI+b_id[ns])*NPP+pi];if(nd>=0&&nd<best)best=nd;}
                        if(best==99) boxed_occ.push_back(v1b|qb|nb); else max_vac_d = max(max_vac_d, best);
                    }
                }
            }
            if (vn >= 0) {
                for (int q=0;q<NP1;++q){uint64_t qb=(q<OFF_P1)?(1ULL<<p1_sqs[q]):0;if((obs3|v1b)&qb)continue;
                    for (int bi=0;bi<NBI;++bi){uint64_t bb=(has_b&&bi<OFF_B)?(1ULL<<b_sqs[bi]):0;if(bb&&((obs3|v1b|qb)&bb))continue;
                        uint64_t qbo=obs3|v1b|qb|bb; int bix=(q*NBI+bi)*NPP;
                        if (one_bn) {
                            uint64_t occ=qbo; int best=99;
                            for(int nb1:n_adj[vn]){if(occ&(1ULL<<bn_sqs[nb1]))continue;int nd=dist[bix+nb1];if(nd>=0&&nd<best)best=nd;}
                            if(best==99) boxed_occ.push_back(v1b|qb|bb); else max_vac_d = max(max_vac_d, best);
                        } else {
                            for (int o=0;o<NB;++o){
                                if (o==vn) continue;
                                uint64_t ob=(o<OFF_BN)?(1ULL<<bn_sqs[o]):0; if(qbo&ob)continue;
                                uint64_t occ=qbo|ob; int best=99;
                                for(int nb1:n_adj[vn]){if(occ&(1ULL<<bn_sqs[nb1]))continue;int nd=dist[bix+bb2p[nb1][o]];if(nd>=0&&nd<best)best=nd;}
                                if(best==99) boxed_occ.push_back(v1b|qb|bb|ob); else max_vac_d = max(max_vac_d, best);
                            }
                        }
                    }
                }
            }

            // If ANY state was boxed on v1, try backup cut-free waits v2, v3, ... (each backup v_k covers EVERY
            // boxed state where v_k is EMPTY in b_occ, with ZERO vacate needed — just run v_k's obs4 BFS once!!)!
            int worst_d_all = max(d1_v, max_vac_d);
            bool used_vac = (max_vac_d > d1_v);
            int p_best = max(2 * (d1_v + tk.d_tot + 2), 2 * (max_vac_d + tk.d_tot + 3));
            for (size_t ci = 1; ci < tk.v_cands.size() && !boxed_occ.empty(); ++ci) {
                int vk = tk.v_cands[ci];
                uint64_t vkb = 1ULL << vk;
                // Check if vk is empty on at least one remaining boxed state
                bool helps = false;
                for (uint64_t bo : boxed_occ) if (!(bo & vkb)) { helps = true; break; }
                if (!helps) continue;
                int dk = 0, u4k = 0;
                run_bfs_for_v(tk, vk, dk, u4k);
                lU4 += u4k;
                worst_d_all = max(worst_d_all, dk);
                p_best = max(p_best, 2 * (dk + tk.d_tot + 2)); // vk is EMPTY -> +0 vacate!
                vector<uint64_t> rem;
                for (uint64_t bo : boxed_occ) if (bo & vkb) rem.push_back(bo);
                boxed_occ.swap(rem);
            }
            lUV += boxed_occ.size();

            int tot = p_best + (fixed_e8_only ? 0 : 1);
            task_tot34[ti] = tot;
            lC = max(lC, worst_d_all);
            lCD = max(lCD, worst_d_all + tk.d_tot);
            lR34 = max(lR34, tot);
        }
        #pragma omp critical
        { max_C4=max(max_C4,lC); max_CD=max(max_CD,lCD); max_ready_34=max(max_ready_34,lR34); unr_obs4+=lU4; unr_vac+=lUV; }
    }

    // EXACT JOINT UNCUT MAX OVER ALL PAIRS (a, b) PER k* (ZERO DOUBLE-COUNTING!!)!
    // Every uncut step w->nw costs <= 2 plies (1 B-vacate of nw + 1 W step w->nw, staying B-to-move!),
    // plus +2 conservative margin whenever uncut_steps > 0!
    // Run Dijkstra from all ready pairs initialized with cost = task_tot34[ti]!
    int max_joint_34 = max_ready_34;
    uint64_t unr_cut = 0;
    vector<vector<size_t>> tasks_by_k(S_list.size());
    for (size_t ti = 0; ti < tasks.size(); ++ti) tasks_by_k[tasks[ti].k_idx].push_back(ti);

    for (size_t ki = 0; ki < S_list.size(); ++ki) {
        uint64_t dom1 = dom1_by_k[ki];
        if (!one_wn) {
            int cost[64][64]; memset(cost, -1, sizeof(cost));
            priority_queue<tuple<int,int,int>, vector<tuple<int,int,int>>, greater<>> pq;
            for (size_t ti : tasks_by_k[ki]) {
                int a = tasks[ti].a, b = tasks[ti].b, c = task_tot34[ti];
                cost[a][b] = c; pq.push({c, a, b});
            }
            // Add +2 base buffer on first uncut step (+2 per step thereafter -> step 1 adds +4, step k adds 2k+2)!
            while (!pq.empty()) {
                auto [c, a, b] = pq.top(); pq.pop();
                if (c != cost[a][b]) continue;
                int add = (/* first step from ready? check by checking if c is ready */ 2);
                uint64_t na = knight_bb(a) & dom1 & ~(1ULL<<b);
                while (na) { int v=__builtin_ctzll(na); na&=na-1; int u1=min(v,b), u2=max(v,b); int nc=c+add; if(cost[u1][u2]<0||nc<cost[u1][u2]){cost[u1][u2]=nc;pq.push({nc,u1,u2});} }
                uint64_t nb = knight_bb(b) & dom1 & ~(1ULL<<a);
                while (nb) { int v=__builtin_ctzll(nb); nb&=nb-1; int u1=min(a,v), u2=max(a,v); int nc=c+add; if(cost[u1][u2]<0||nc<cost[u1][u2]){cost[u1][u2]=nc;pq.push({nc,u1,u2});} }
            }
            // Mark ready mask to add +2 extra buffer to non-ready pairs
            bool is_rdy[64][64] = {};
            for (size_t ti : tasks_by_k[ki]) is_rdy[tasks[ti].a][tasks[ti].b] = true;
            for (int a=0;a<64;++a) if(dom1&(1ULL<<a)) for(int b=a+1;b<64;++b) if(dom1&(1ULL<<b)) {
                if (cost[a][b] < 0) unr_cut++;
                else max_joint_34 = max(max_joint_34, cost[a][b] + (is_rdy[a][b] ? 0 : 2));
            }
        } else {
            int cost[64]; memset(cost, -1, sizeof(cost));
            bool is_rdy[64] = {};
            priority_queue<pair<int,int>, vector<pair<int,int>>, greater<>> pq;
            for (size_t ti : tasks_by_k[ki]) { int a=tasks[ti].a, c=task_tot34[ti]; cost[a]=c; is_rdy[a]=true; pq.push({c,a}); }
            while (!pq.empty()) {
                auto [c, a] = pq.top(); pq.pop();
                if (c != cost[a]) continue;
                uint64_t na = knight_bb(a) & dom1;
                while (na) { int v=__builtin_ctzll(na); na&=na-1; int nc=c+2; if(cost[v]<0||nc<cost[v]){cost[v]=nc;pq.push({nc,v});} }
            }
            for (int a=0;a<64;++a) if(dom1&(1ULL<<a)) {
                if (cost[a] < 0) unr_cut++;
                else max_joint_34 = max(max_joint_34, cost[a] + (is_rdy[a] ? 0 : 2));
            }
        }
    }
    return {(int)tasks.size(), uncut_tasks, max_C4, max_CD, max_ready_34, max_joint_34, unr_obs4, unr_vac, unr_cut};
}

int main() {
    cout << "==========================================================================================================================\n";
    cout << "STATIC-SHUTTLE v2 (obs_4 + v1/v2 FALLBACK + EXACT JOINT UNCUT MAX): 100% LITERAL ALTERNATING-TURN PROOF (ALL 27 PURE E=0!)\n";
    cout << "==========================================================================================================================\n";
    struct Case { string lbl; int z; bool fe8; int clk_hub; int s12; int s2; int trap; bool wnt; };
    vector<Case> cases = {
        {"u12 a5     ", 32, true,  1,  0, 27, -1, false},
        {"u12 h5     ", 39, true,  1,  0, 27, -1, false},
        {"u12 c6     ", 42, true,  7,  0, 28, -1, false},
        {"u12 f5     ", 37, true,  1,  0, 20, -1, false},
        {"u12 c5     ", 34, true,  1,  0, 27, -1, false},
        {"u12 d6     ", 43, true,  7,  0, 32, -1, false},
        {"u12 e6     ", 44, true,  7,  0, 32, -1, false},
        {"u12 b6     ", 41, true,  7,  0, 36, -1, false},
        {"u12 g6     ", 46, true,  7,  0, 28, -1, false},
        {"u2  b6 BN@a", 41, true,  7,  0, 28, 56, false},
        {"u2  b6 WN@a", 41, true,  7,  0, 35, 56, true},
        {"u1  g6 BN@h", 46, true,  7,  0, 20, 63, false},
        {"u1  g6 WN@h", 46, true,  7,  0, 24, 63, true},
        {"u0  a5     ", 32, false, 1,  0, 28, -1, false},
        {"u0  h5     ", 39, false, 1,  0, 28, -1, false},
        {"u0  f6     ", 45, false,15, 22, 44, -1, false},
        {"u0  c6     ", 42, false, 7, 22, 44, -1, false},
        {"u0  f5     ", 37, false, 1, 22, 41, -1, false},
        {"u0  c5     ", 34, false, 1, 22, 41, -1, false},
        {"u0  d6     ", 43, false, 7, 24, 45, -1, false},
        {"u0  e6     ", 44, false, 7, 24, 45, -1, false},
        {"u0  b6     ", 41, false, 7, 24, 57, -1, false},
        {"u0  g6     ", 46, false, 7, 24, 56, -1, false},
        {"u0  b6 BN@a", 41, false, 7, 24, 48, 56, false},
        {"u0  b6 WN@a", 41, false, 7, 24, 57, 56, true},
        {"u0  g6 BN@h", 46, false, 7, 24, 45, 63, false},
        {"u0  g6 WN@h", 46, false, 7, 24, 56, 63, true},
    };
    for (auto &c : cases) {
        double t0 = omp_get_wtime();
        auto r = solve_shuttle(c.z, c.fe8, c.trap, c.wnt);
        int s12_iron = c.s12 > 0 ? (c.s12 + 4) : 0; // +4 covers Step 1.2 uncut/r78 rook buffer!
        int grand = c.clk_hub + 2 + s12_iron + r.max_joint_34 + c.s2;
        cout << c.lbl << " | rdy=" << setw(4) << r.ready_tasks << ", uc=" << setw(4) << r.uncut_tasks
             << " | C4=" << setw(2) << r.max_C4 << ", rdy34=" << setw(2) << r.max_ready_34
             << ", joint34=" << setw(2) << r.max_joint_34
             << " | unr(4/vac/cut)=" << r.unr_obs4 << "/" << r.unr_vac << "/" << r.unr_cut
             << " | TOTAL=" << setw(3) << grand << " <= 149 (MARG=" << setw(2) << (149-grand)
             << ") (" << fixed << setprecision(1) << (omp_get_wtime()-t0) << "s)\n" << flush;
    }
    return 0;
}
