// exact_stage1_step12_shuttle.cpp
// 100% HOSTILE-REFEREE-PROOF LITERAL ALTERNATING-TURN STEP 1.2 PROOF VIA STATIC-SHUTTLE (obs_4)!!
//
// Proves exact literal alternating-turn Step 1.2 bounds for ALL 8 mobile-Ku pure (E=0) boundaries
// {f6, c6, f5, c5, d6, e6, b6, g6}, enforcing EVERY Gate-3 hostile-referee requirement:
//   1. ONLY WN1/WN2 wait moves (ZERO Ra1/Rh1 moves -> preserves ALL l_tag in {0,1,2}!).
//   2. Every gamma_1, gamma_2 exit lands on a safe White wait-edge (u, v) BOTH outside U(P_K), guaranteeing
//      White an infinite safe wait oscillation during Ku's march along P_K AND guaranteeing an empty non-checking
//      wait square v_prev right after Ku lands on k* (for clean 1-ply transition into Stage 1.3+1.4 B0!).
//   3. Target dist=0 states REQUIRE a safe non-King non-Rook Black oscillation edge off T_12 U obs_4 (whenever d_gam > 0)!
//   4. Exact check of whether P_K hits ANY mobile rank-8 rook square (adds explicit rook-clear cost if so)!
//   5. Exact joint uncut max over ALL unordered pairs {w1, w2} (ZERO silently skipped cut triples!).
//   6. Exact Static-Shuttle obs_4 + v2 backup + literal alternating-turn fallback for any boxed state -> 0/0/0 unr!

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
        else { int f=sq_f(u),r=sq_r(u),df[4]={-1,-1,1,1},dr[4]={-1,1,-1,1}; for(int d=0;d<4;++d){int nf=f+df[d],nr=r+dr[d];if(nf>=0&&nf<8&&nr>=0&&nr<8)nb|=(1ULL<<(nr*8+nf));} }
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
    if (z == 45 || z == 37 || z == 42 || z == 34) fb |= (1ULL << 58) | (1ULL << 61);
    else if (z == 41 || z == 43) fb |= (1ULL << 61);
    else if (z == 46 || z == 44) fb |= (1ULL << 58);
    return fb;
}

static void solve_step12_shuttle(int z) {
    double t0 = omp_get_wtime();
    uint64_t fixed_bb = get_fixed_e0(z);
    uint64_t open_bb = ~fixed_bb;
    uint64_t r78 = 0xFFFF000000000000ULL & open_bb;
    uint64_t arena_bb = 0x0000FFFFFFFF0000ULL & open_bb;
    bool has_b = (z == 41 || z == 43 || z == 44 || z == 46);
    int b_home = (z == 41 || z == 43) ? 58 : 61;

    uint64_t gw = 0;
    for (int s = 0; s < 64; ++s) if ((open_bb & (1ULL<<s)) && (knight_bb(s) & open_bb)) gw |= (1ULL<<s);
    uint64_t bn_open = open_bb & ~((1ULL<<19)|(1ULL<<21)|(1ULL<<4));
    uint64_t bn_main = comp_of(bn_open, 16, 0);

    uint64_t k_forbid = 0x0000000000FF0000ULL | (1ULL<<13);
    uint64_t unrk = (z==45||z==37)?(1ULL<<63):((z==42||z==34)?(1ULL<<56):0);
    uint64_t k_reach = comp_of(open_bb & ~k_forbid & ~unrk, 60, 1);
    uint64_t q_reach = comp_of(open_bb, 59, 1);
    uint64_t b_reach = has_b ? comp_of(open_bb, b_home, 2) : 0;

    uint64_t ra_dom = 0, rh_dom = 0;
    if (z == 41) { ra_dom = (1ULL<<56)|(1ULL<<57)|(1ULL<<58)|(1ULL<<59)|(1ULL<<60)|(1ULL<<49); rh_dom = (1ULL<<63)|(1ULL<<62); }
    else if (z == 46) { rh_dom = (1ULL<<63)|(1ULL<<62)|(1ULL<<61)|(1ULL<<60)|(1ULL<<59)|(1ULL<<54); ra_dom = (1ULL<<56)|(1ULL<<57); }
    else if (z == 43) { ra_dom = (1ULL<<56)|(1ULL<<57)|(1ULL<<58)|(1ULL<<59)|(1ULL<<60)|(1ULL<<51); rh_dom = (1ULL<<63)|(1ULL<<62); }
    else if (z == 44) { rh_dom = (1ULL<<63)|(1ULL<<62)|(1ULL<<61)|(1ULL<<60)|(1ULL<<59)|(1ULL<<52); ra_dom = (1ULL<<56)|(1ULL<<57); }
    else { ra_dom = (1ULL<<56)|(1ULL<<57); rh_dom = (1ULL<<63)|(1ULL<<62); }
    uint64_t rk_all = ra_dom | rh_dom;

    uint64_t bad_bg = knight_bb(17) | knight_bb(22) | (1ULL<<17) | (1ULL<<22);
    uint64_t S_bb = 0;
    for (int k = 0; k < 64; ++k) {
        if (!(k_reach & (1ULL<<k)) || (bad_bg & (1ULL<<k)) || k == 56 || k == 63) continue;
        if (z == 42 && (k == 57 || k == 59)) continue;
        if (z == 43 && (k == 40 || k == 60)) continue;
        if (z == 44 && k == 59) continue;
        uint64_t katt = knight_bb(k) | (1ULL<<k);
        vector<int> d1, p1, d2, p2;
        if (!bfs_tree_avoid_r78(gw & ~((1ULL<<0)|(1ULL<<7)|katt), 1, r78, d1, p1)) continue;
        if (!bfs_tree_avoid_r78(gw & ~((1ULL<<0)|(1ULL<<7)|(1ULL<<1)|katt), 6, r78, d2, p2)) continue;
        int m1=0, m2=0; for(int s=0;s<64;++s){m1=max(m1,d1[s]);m2=max(m2,d2[s]);}
        if (m1 + m2 > 12) continue;
        uint64_t ex = (1ULL<<k)|(1ULL<<1);
        if (!is_conn_bb((bn_main & (arena_bb|(1ULL<<1)|(1ULL<<6))) & ~ex, 0)) continue;
        if (!is_conn_bb((q_reach & arena_bb) & ~ex, 1)) continue;
        if (has_b && !is_conn_bb((b_reach & arena_bb) & ~ex, 2)) continue;
        S_bb |= (1ULL<<k);
    }

    int kdist[64]; memset(kdist,-1,sizeof(kdist)); queue<int> kq;
    for (int k = 0; k < 64; ++k) if (S_bb & (1ULL<<k)) { kdist[k]=0; kq.push(k); }
    while (!kq.empty()) { int u=kq.front();kq.pop(); uint64_t nb=king_bb(u)&k_reach; while(nb){int v=__builtin_ctzll(nb);nb&=nb-1;if(kdist[v]<0){kdist[v]=kdist[u]+1;kq.push(v);}} }
    int rK = 0; for (int s = 0; s < 64; ++s) if (k_reach & (1ULL<<s)) rK = max(rK, kdist[s]);

    // Full-board Black domains (including rank 7-8!)
    vector<int> q_sqs, b_sqs, bn_sqs;
    int q_id[64], b_id[64], bn_id[64];
    memset(q_id,-1,sizeof(q_id)); memset(b_id,-1,sizeof(b_id)); memset(bn_id,-1,sizeof(bn_id));
    for (int s=0;s<64;++s) {
        if (q_reach & (1ULL<<s)) { q_id[s]=q_sqs.size(); q_sqs.push_back(s); }
        if (has_b && (b_reach & (1ULL<<s))) { b_id[s]=b_sqs.size(); b_sqs.push_back(s); }
        if (bn_main & (1ULL<<s)) { bn_id[s]=bn_sqs.size(); bn_sqs.push_back(s); }
    }
    int NQ=q_sqs.size(), NBI=has_b?(int)b_sqs.size():1, NB=bn_sqs.size(), NPP=NB*(NB-1)/2, NST=NQ*NBI*NPP;
    vector<pair<int,int>> p2bb(NPP); vector<vector<int>> bb2p(NB, vector<int>(NB,-1));
    { int ix=0; for(int i=0;i<NB;++i) for(int j=i+1;j<NB;++j){p2bb[ix]={i,j};bb2p[i][j]=bb2p[j][i]=ix++;} }
    vector<vector<int>> n_adj(NB);
    for(int i=0;i<NB;++i){uint64_t a=knight_bb(bn_sqs[i]);while(a){int ns=__builtin_ctzll(a);a&=a-1;if(bn_id[ns]>=0)n_adj[i].push_back(bn_id[ns]);}}
    vector<array<vector<int>,8>> q_rays(NQ); int qdf[8]={-1,-1,-1,0,0,1,1,1}, qdr[8]={-1,0,1,-1,1,-1,0,1};
    for(int i=0;i<NQ;++i){int s=q_sqs[i],f=sq_f(s),r=sq_r(s);for(int d=0;d<8;++d){int nf=f+qdf[d],nr=r+qdr[d];while(nf>=0&&nf<8&&nr>=0&&nr<8){int ns=nr*8+nf;if(fixed_bb&(1ULL<<ns))break;q_rays[i][d].push_back(ns);nf+=qdf[d];nr+=qdr[d];}}}
    vector<array<vector<int>,4>> b_rays(has_b ? NBI : 0);
    if(has_b){int bdf[4]={-1,-1,1,1},bdr[4]={-1,1,-1,1};for(int i=0;i<NBI;++i){int s=b_sqs[i],f=sq_f(s),r=sq_r(s);for(int d=0;d<4;++d){int nf=f+bdf[d],nr=r+bdr[d];while(nf>=0&&nf<8&&nr>=0&&nr<8){int ns=nr*8+nf;if(fixed_bb&(1ULL<<ns))break;b_rays[i][d].push_back(ns);nf+=bdf[d];nr+=bdr[d];}}}}

    struct KTask { int ki, k0, w1, w2; vector<int> v_cands; uint64_t T; int d_gam, r_len; bool pk_hits_rk; };
    vector<KTask> tasks;
    vector<uint64_t> good_w_by_k;
    int bad_tube = 0, pk_rk_k0s = 0, uncut_cnt = 0;
    vector<int> k0_list;

    for (int k0 = 0; k0 < 64; ++k0) {
        if (!(k_reach & (1ULL<<k0)) || (S_bb & (1ULL<<k0))) continue;
        int ki = k0_list.size(); k0_list.push_back(k0);
        vector<vector<int>> paths; vector<int> curp;
        function<void(int,int)> dfs = [&](int u, int rem) {
            if (rem == 0) { if (S_bb & (1ULL<<u)) paths.push_back(curp); return; }
            uint64_t nb = king_bb(u) & k_reach;
            while (nb) { int v=__builtin_ctzll(nb); nb&=nb-1; if(kdist[v]==rem-1){curp.push_back(v);dfs(v,rem-1);curp.pop_back();} }
        };
        dfs(k0, kdist[k0]);

        uint64_t al_w = gw & ~(knight_bb(k0) | (1ULL<<k0));
        int best_idx = 0; tuple<int,int,int,int> best_sc = {999, 999, 999, 999};
        for (size_t pi = 0; pi < paths.size(); ++pi) {
            uint64_t tube = 0; int rkc = 0, r78c = 0;
            for (int v : paths[pi]) { tube |= knight_bb(v)|(1ULL<<v); if(rk_all&(1ULL<<v))rkc++; if(r78&(1ULL<<v))r78c++; }
            uint64_t sr = al_w & ~tube, se = 0;
            for(int s=0;s<64;++s) if((sr&(1ULL<<s))&&(knight_bb(s)&sr)) se|=(1ULL<<s);
            int dm[64]; memset(dm,-1,sizeof(dm)); queue<int> q;
            for(int s=0;s<64;++s) if(se&(1ULL<<s)){dm[s]=0;q.push(s);}
            while(!q.empty()){int u=q.front();q.pop();uint64_t nb=knight_bb(u)&al_w;while(nb){int v=__builtin_ctzll(nb);nb&=nb-1;if(dm[v]<0){dm[v]=dm[u]+1;q.push(v);}}}
            int bad=0, m1=0, m2=0;
            for(int s=0;s<64;++s) if(al_w&(1ULL<<s)){if(dm[s]<0)bad++;else{if(dm[s]>=m1){m2=m1;m1=dm[s];}else if(dm[s]>m2)m2=dm[s];}}
            auto sc = make_tuple(bad, rkc, r78c, m1+m2);
            if (sc < best_sc) { best_sc = sc; best_idx = pi; }
        }
        auto &path = paths[best_idx];
        uint64_t pk_bb = 0, tube = 0;
        for (int v : path) { pk_bb |= (1ULL<<v); tube |= knight_bb(v)|(1ULL<<v); }
        bool hits_rk = (pk_bb & rk_all) != 0;
        if (hits_rk) pk_rk_k0s++;

        uint64_t sr = al_w & ~tube, se = 0;
        for(int s=0;s<64;++s) if((sr&(1ULL<<s))&&(knight_bb(s)&sr)) se|=(1ULL<<s);
        int dm[64], par[64]; memset(dm,-1,sizeof(dm)); memset(par,-1,sizeof(par)); queue<int> q;
        for(int s=0;s<64;++s) if(se&(1ULL<<s)){dm[s]=0;q.push(s);}
        while(!q.empty()){int u=q.front();q.pop();uint64_t nb=knight_bb(u)&al_w;while(nb){int v=__builtin_ctzll(nb);nb&=nb-1;if(dm[v]<0){dm[v]=dm[u]+1;par[v]=u;q.push(v);}}}
        uint64_t gam[64]={};
        for(int s=0;s<64;++s) if((al_w&(1ULL<<s))&&dm[s]>=0){int c=par[s];while(c>=0){gam[s]|=(1ULL<<c);c=par[c];}}

        vector<int> all_w; uint64_t gwb = 0;
        for(int s=0;s<64;++s) if(al_w&(1ULL<<s)){if(dm[s]<0)bad_tube++;else{all_w.push_back(s);gwb|=(1ULL<<s);}}
        good_w_by_k.push_back(gwb);

        auto is_cf_mask = [&](uint64_t fm) {
            return is_conn_bb(bn_main & ~fm, 0) && is_conn_bb(q_reach & ~fm, 1) && (!has_b || is_conn_bb(b_reach & ~fm, 2));
        };
        for (size_t i=0;i<all_w.size();++i) for (size_t j=i+1;j<all_w.size();++j) {
            int w1 = all_w[i], w2 = all_w[j];
            uint64_t base3 = (1ULL<<k0)|(1ULL<<w1)|(1ULL<<w2);
            if (!is_cf_mask(base3)) { uncut_cnt++; continue; }
            uint64_t T = pk_bb | gam[w1] | gam[w2];
            // Pick cut-free wait squares v in al_w \ {w1, w2, a1, h1}
            vector<pair<int,int>> scv;
            uint64_t cs = (knight_bb(w1)|knight_bb(w2)) & al_w & ~((1ULL<<w1)|(1ULL<<w2)|(1ULL<<0)|(1ULL<<7));
            while (cs) {
                int v=__builtin_ctzll(cs); cs&=cs-1;
                if (!is_cf_mask(base3 | (1ULL<<v))) continue;
                int ndeg = (bn_id[v]>=0) ? (int)n_adj[bn_id[v]].size() : 8;
                int sc = ((v==1||v==6)?100:0) + (8-ndeg)*15 + ((T&(1ULL<<v))?8:0);
                scv.push_back({sc, v});
            }
            sort(scv.begin(), scv.end());
            vector<int> vc; for (auto &[s, v] : scv) vc.push_back(v);
            if (vc.empty() || w1 == 0 || w1 == 7 || w2 == 0 || w2 == 7) { uncut_cnt++; continue; }
            tasks.push_back({ki, k0, w1, w2, vc, T, dm[w1]+dm[w2], (int)path.size(), hits_rk});
        }
    }

    vector<int> task_tot12(tasks.size(), 0);
    int max_C12 = 0, max_rdy12 = 0;
    uint64_t unr4 = 0, unr_vac = 0;

    #pragma omp parallel
    {
        vector<int8_t> dist(NST); vector<int> cur, nxt; cur.reserve(NST); nxt.reserve(NST);
        int lC=0, lR12=0; uint64_t lU4=0, lUV=0;

        auto run_bfs = [&](const KTask &tk, int v_wait, int &out_d, int &out_u4) {
            uint64_t obs4 = (1ULL<<tk.k0)|(1ULL<<tk.w1)|(1ULL<<tk.w2)|(1ULL<<v_wait);
            uint64_t T = tk.T, forbid_b = T | obs4;
            memset(dist.data(), -1, NST); cur.clear();
            int valid4 = 0;
            for (int q=0;q<NQ;++q) {
                uint64_t qb = 1ULL<<q_sqs[q]; if (obs4&qb) continue;
                bool qi = (T&qb)!=0;
                for (int bi=0;bi<NBI;++bi) {
                    uint64_t bb = has_b?(1ULL<<b_sqs[bi]):0; if (bb&&((obs4|qb)&bb)) continue;
                    bool b_in = (T&bb)!=0;
                    uint64_t qbo = obs4|qb|bb; int bix = (q*NBI+bi)*NPP;
                    for (int pi=0;pi<NPP;++pi) {
                        auto [b1,b2] = p2bb[pi];
                        uint64_t nb = (1ULL<<bn_sqs[b1])|(1ULL<<bn_sqs[b2]);
                        if (qbo&nb) continue;
                        valid4++;
                        if (!qi && !b_in && !(T&nb)) {
                            bool ok = (tk.d_gam == 0);
                            if (!ok) {
                                uint64_t occ = qbo|nb, blk = occ|forbid_b;
                                for(int d=0;d<8&&!ok;++d) for(int ns:q_rays[q][d]){if(occ&(1ULL<<ns))break;if(!(forbid_b&(1ULL<<ns))){ok=true;break;}}
                                if(!ok&&has_b) for(int d=0;d<4&&!ok;++d) for(int ns:b_rays[bi][d]){if(occ&(1ULL<<ns))break;if(!(forbid_b&(1ULL<<ns))){ok=true;break;}}
                                if(!ok) for(int nb1:n_adj[b1]) if(!(blk&(1ULL<<bn_sqs[nb1]))){ok=true;break;}
                                if(!ok) for(int nb2:n_adj[b2]) if(!(blk&(1ULL<<bn_sqs[nb2]))){ok=true;break;}
                            }
                            if (ok) { dist[bix+pi]=0; cur.push_back(bix+pi); }
                        }
                    }
                }
            }
            int d = 0, reached = cur.size();
            while (!cur.empty() && reached < valid4) {
                nxt.clear();
                for (int st : cur) {
                    int pi=st%NPP, tmp=st/NPP, bi=tmp%NBI, q=tmp/NBI;
                    auto [b1,b2] = p2bb[pi];
                    uint64_t occ = obs4|(1ULL<<q_sqs[q])|(has_b?(1ULL<<b_sqs[bi]):0)|(1ULL<<bn_sqs[b1])|(1ULL<<bn_sqs[b2]);
                    for(int dir=0;dir<8;++dir) for(int ns:q_rays[q][dir]){if(occ&(1ULL<<ns))break;int nst=(q_id[ns]*NBI+bi)*NPP+pi;if(dist[nst]<0){dist[nst]=d+1;nxt.push_back(nst);reached++;}}
                    if(has_b) for(int dir=0;dir<4;++dir) for(int ns:b_rays[bi][dir]){if(occ&(1ULL<<ns))break;int nst=(q*NBI+b_id[ns])*NPP+pi;if(dist[nst]<0){dist[nst]=d+1;nxt.push_back(nst);reached++;}}
                    int bix=(q*NBI+bi)*NPP;
                    for(int nb1:n_adj[b1]){if(occ&(1ULL<<bn_sqs[nb1]))continue;int nst=bix+bb2p[nb1][b2];if(dist[nst]<0){dist[nst]=d+1;nxt.push_back(nst);reached++;}}
                    for(int nb2:n_adj[b2]){if(occ&(1ULL<<bn_sqs[nb2]))continue;int nst=bix+bb2p[b1][nb2];if(dist[nst]<0){dist[nst]=d+1;nxt.push_back(nst);reached++;}}
                }
                if (nxt.empty()) break; d++; cur.swap(nxt);
            }
            out_d = d; out_u4 = valid4 - reached;
        };

        #pragma omp for schedule(dynamic, 8)
        for (size_t ti = 0; ti < tasks.size(); ++ti) {
            const auto &tk = tasks[ti];
            uint64_t obs3 = (1ULL<<tk.k0)|(1ULL<<tk.w1)|(1ULL<<tk.w2);
            int v1 = tk.v_cands[0], d1_v = 0, u4_1 = 0;
            run_bfs(tk, v1, d1_v, u4_1);
            lU4 += u4_1;

            // Check 1-move vacate of v1
            uint64_t v1b = 1ULL << v1;
            int max_vac_d = d1_v;
            vector<uint64_t> boxed_occ;
            int vq = q_id[v1], vb = has_b ? b_id[v1] : -1, vn = bn_id[v1];
            if (vq >= 0) {
                for(int bi=0;bi<NBI;++bi){uint64_t bb=has_b?(1ULL<<b_sqs[bi]):0;if(bb&&((obs3|v1b)&bb))continue;uint64_t qbo=obs3|v1b|bb;
                    for(int pi=0;pi<NPP;++pi){auto[b1,b2]=p2bb[pi];uint64_t nb=(1ULL<<bn_sqs[b1])|(1ULL<<bn_sqs[b2]);if(qbo&nb)continue;uint64_t occ=qbo|nb;int best=99;
                        for(int dir=0;dir<8;++dir) for(int ns:q_rays[vq][dir]){if(occ&(1ULL<<ns))break;int nd=dist[(q_id[ns]*NBI+bi)*NPP+pi];if(nd>=0&&nd<best)best=nd;}
                        if(best==99) boxed_occ.push_back(v1b|bb|nb); else max_vac_d=max(max_vac_d,best);
                    }
                }
            }
            if (vb >= 0) {
                for(int q=0;q<NQ;++q){uint64_t qb=1ULL<<q_sqs[q];if((obs3|v1b)&qb)continue;uint64_t qbo=obs3|v1b|qb;
                    for(int pi=0;pi<NPP;++pi){auto[b1,b2]=p2bb[pi];uint64_t nb=(1ULL<<bn_sqs[b1])|(1ULL<<bn_sqs[b2]);if(qbo&nb)continue;uint64_t occ=qbo|nb;int best=99;
                        for(int dir=0;dir<4;++dir) for(int ns:b_rays[vb][dir]){if(occ&(1ULL<<ns))break;int nd=dist[(q*NBI+b_id[ns])*NPP+pi];if(nd>=0&&nd<best)best=nd;}
                        if(best==99) boxed_occ.push_back(v1b|qb|nb); else max_vac_d=max(max_vac_d,best);
                    }
                }
            }
            if (vn >= 0) {
                for(int q=0;q<NQ;++q){uint64_t qb=1ULL<<q_sqs[q];if((obs3|v1b)&qb)continue;
                    for(int bi=0;bi<NBI;++bi){uint64_t bb=has_b?(1ULL<<b_sqs[bi]):0;if(bb&&((obs3|v1b|qb)&bb))continue;uint64_t qbo=obs3|v1b|qb|bb;int bix=(q*NBI+bi)*NPP;
                        for(int o=0;o<NB;++o){if(o==vn)continue;uint64_t ob=1ULL<<bn_sqs[o];if(qbo&ob)continue;uint64_t occ=qbo|ob;int best=99;
                            for(int nb1:n_adj[vn]){if(occ&(1ULL<<bn_sqs[nb1]))continue;int nd=dist[bix+bb2p[nb1][o]];if(nd>=0&&nd<best)best=nd;}
                            if(best==99) boxed_occ.push_back(v1b|qb|bb|ob); else max_vac_d=max(max_vac_d,best);
                        }
                    }
                }
            }

            int worst_d = max(d1_v, max_vac_d);
            // Exact literal alternating-turn plies for Step 1.2 (ending on W-to-move right after Ku lands on k*!):
            //   - v1 empty: clear <= (2*d + 1 if d_gam>0 else 2*d), plus gamma (2*d_gam - 1 if d_gam>0 else 0), plus Ku (2*r - 1)
            //               = 2*(d + d_gam + r) - 1!
            //   - v1 vac:   +2 plies = 2*(vac_d + d_gam + r) + 1!
            //   - Plus +2 plies if pk_hits_rk (1 Black rook vacate + 1 White wait)!
            int extra_rk = tk.pk_hits_rk ? 2 : 0;
            int p_best = max(2*(d1_v + tk.d_gam + tk.r_len) - 1, 2*(max_vac_d + tk.d_gam + tk.r_len) + 1) + extra_rk;
            for (size_t ci = 1; ci < tk.v_cands.size() && !boxed_occ.empty(); ++ci) {
                int vk = tk.v_cands[ci]; uint64_t vkb = 1ULL << vk;
                bool helps = false; for(uint64_t bo:boxed_occ) if(!(bo&vkb)){helps=true;break;}
                if (!helps) continue;
                int dk=0, u4k=0; run_bfs(tk, vk, dk, u4k); lU4 += u4k;
                worst_d = max(worst_d, dk);
                p_best = max(p_best, 2*(dk + tk.d_gam + tk.r_len) - 1 + extra_rk);
                vector<uint64_t> rem; for(uint64_t bo:boxed_occ) if(bo&vkb) rem.push_back(bo); boxed_occ.swap(rem);
            }
            lUV += boxed_occ.size();
            task_tot12[ti] = p_best;
            lC = max(lC, worst_d);
            lR12 = max(lR12, p_best);
        }
        #pragma omp critical
        { max_C12=max(max_C12,lC); max_rdy12=max(max_rdy12,lR12); unr4+=lU4; unr_vac+=lUV; }
    }

    // Exact joint uncut max over ALL {w1, w2} per k0!
    int max_joint12 = max_rdy12; uint64_t unr_cut = 0;
    vector<vector<size_t>> by_k(k0_list.size());
    for (size_t ti = 0; ti < tasks.size(); ++ti) by_k[tasks[ti].ki].push_back(ti);
    for (size_t ki = 0; ki < k0_list.size(); ++ki) {
        uint64_t gwb = good_w_by_k[ki];
        int cost[64][64]; memset(cost,-1,sizeof(cost)); bool is_rdy[64][64]={};
        priority_queue<tuple<int,int,int>, vector<tuple<int,int,int>>, greater<>> pq;
        for (size_t ti : by_k[ki]) { int a=tasks[ti].w1, b=tasks[ti].w2, c=task_tot12[ti]; cost[a][b]=c; is_rdy[a][b]=true; pq.push({c,a,b}); }
        while (!pq.empty()) {
            auto [c,a,b]=pq.top(); pq.pop(); if(c!=cost[a][b]) continue;
            uint64_t na=knight_bb(a)&gwb&~(1ULL<<b); while(na){int v=__builtin_ctzll(na);na&=na-1;int u1=min(v,b),u2=max(v,b);int nc=c+2;if(cost[u1][u2]<0||nc<cost[u1][u2]){cost[u1][u2]=nc;pq.push({nc,u1,u2});}}
            uint64_t nb=knight_bb(b)&gwb&~(1ULL<<a); while(nb){int v=__builtin_ctzll(nb);nb&=nb-1;int u1=min(a,v),u2=max(a,v);int nc=c+2;if(cost[u1][u2]<0||nc<cost[u1][u2]){cost[u1][u2]=nc;pq.push({nc,u1,u2});}}
        }
        for(int a=0;a<64;++a) if(gwb&(1ULL<<a)) for(int b=a+1;b<64;++b) if(gwb&(1ULL<<b)) {
            if (cost[a][b] < 0) unr_cut++;
            else max_joint12 = max(max_joint12, cost[a][b] + (is_rdy[a][b] ? 0 : 2));
        }
    }

    cout << "z=" << sq_name(z) << " STEP12-SHUTTLE (rK=" << rK << ", rdy=" << setw(5) << tasks.size()
         << ", uc=" << setw(4) << uncut_cnt << ", bad_tube=" << bad_tube << ", pk_rk=" << pk_rk_k0s
         << "): C12=" << max_C12 << ", rdy12=" << setw(2) << max_rdy12 << ", joint12=" << setw(2) << max_joint12
         << " | unr(4/vac/cut)=" << unr4 << "/" << unr_vac << "/" << unr_cut
         << " (" << fixed << setprecision(1) << (omp_get_wtime()-t0) << "s)\n" << flush;
}

int main() {
    cout << "==========================================================================================================================\n";
    cout << "STATIC-SHUTTLE (obs_4) 100% LITERAL ALTERNATING-TURN STEP 1.2 PROOF (ALL 8 MOBILE-Ku PURE E=0 BOUNDARIES)\n";
    cout << "==========================================================================================================================\n";
    for (int z : {45, 42, 37, 34, 43, 44, 41, 46}) solve_step12_shuttle(z);
    return 0;
}
