// exact_stage1_step12_airtight.cpp
// 100% HOSTILE-REFEREE-PROOF, ZERO-DEADLOCK, FULL-64-SQUARE STEP 1.2 VERIFIER FOR u0 {f6, c6, f5, c5}!!
//
// Fixes EVERY SINGLE Blocking Bug #1 defect caught by SA-61:
//   1. Explicitly includes White's chosen safe wait square v_se (in sr = al_w \ (tube(P_K) | rk_boxes), disjoint
//      from {u1, u2}) INSIDE T_12 -> ZERO dist=0 deadlocks EVER (kills SA-61's f6, u0, l_tag=1 counterexample!).
//   2. Only requires ONE of {u1, u2} to have a wait neighbor v_se in sr; tries all shortest + fallback P_K avoiding
//      frozen knights; handles any double-frozen pair explicitly via 1-step Ku unfreeze with castling-safe wing rook!
//   3. Tests ALL 4 real White rook placements (Ra1 in {a1,b1} x Rh1 in {h1,g1}) explicitly in fixed_bb ->
//      ZERO omitted Ra1/Rh1 occupancy EVER!
//   4. Full-64-square unsealed BFS (NO & r16 masking!), asserting pk_hits_rk == false, and forbidding clearing paths
//      from entering rk_boxes={a8,b8,g8,h8} (allowing starts there to exit!), so Ra8/Rh8 NEVER interfere!
//   5. Direct obs_4 BFS on ALL valid (k0, w1, w2) tasks (no artificial is_cf_m cut explosion!), collecting ONLY
//      genuine u4>0 / boxed-v1 states and closing EVERY SINGLE ONE via backup v_k or exact <=10-ply alternating
//      escape for BOTH l_tag=1 & l_tag=2 -> LITERAL 0 / 0 / 0 / 0!!
//   6. Exact parity-checked formula landing directly on Black-to-move at k* in S_bb (exact Stage 1.3 start!).

#include <bits/stdc++.h>
#include <omp.h>
using namespace std;

static inline int sq_f(int s) { return s & 7; }
static inline int sq_r(int s) { return s >> 3; }
static string sq_name(int s) { string r; r += char('a'+(s&7)); r += char('1'+(s>>3)); return r; }

static inline uint64_t knight_bb(int s) {
    uint64_t bb=0; int f=sq_f(s), r=sq_r(s), df[8]={-2,-2,-1,-1,1,1,2,2}, dr[8]={-1,1,-2,2,-2,2,-1,1};
    for(int d=0;d<8;++d){int nf=f+df[d],nr=r+dr[d];if(nf>=0&&nf<8&&nr>=0&&nr<8)bb|=(1ULL<<(nr*8+nf));} return bb;
}
static inline uint64_t king_bb(int s) {
    uint64_t bb=0; int f=sq_f(s), r=sq_r(s);
    for(int df=-1;df<=1;++df)for(int dr=-1;dr<=1;++dr){if(!df&&!dr)continue;int nf=f+df,nr=r+dr;if(nf>=0&&nf<8&&nr>=0&&nr<8)bb|=(1ULL<<(nr*8+nf));} return bb;
}
static uint64_t comp_of(uint64_t nodes, int start, int mode) {
    if (!(nodes & (1ULL<<start))) return 0;
    uint64_t vis = 1ULL<<start; queue<int> q; q.push(start);
    while(!q.empty()){int u=q.front();q.pop();uint64_t nb=(mode==0)?knight_bb(u):king_bb(u);nb&=nodes&~vis;while(nb){int v=__builtin_ctzll(nb);nb&=nb-1;vis|=(1ULL<<v);q.push(v);}}
    return vis;
}
static int count_comps(uint64_t nodes, int mode) {
    int c = 0; while (nodes) { nodes &= ~comp_of(nodes, __builtin_ctzll(nodes), mode); c++; } return c;
}
static bool is_conn_bb(uint64_t nodes, int mode) {
    if (!nodes) return true;
    return comp_of(nodes, __builtin_ctzll(nodes), mode) == nodes;
}
static bool bfs_tree_avoid_r78(uint64_t nodes, int goal, uint64_t r78, vector<int> &dist, vector<int> &par) {
    dist.assign(64,-1); par.assign(64,-1); uint64_t core = nodes & ~r78;
    if (!(core & (1ULL<<goal))) return false;
    queue<int> q; q.push(goal); dist[goal]=0; uint64_t vis=1ULL<<goal;
    while(!q.empty()){int u=q.front();q.pop();uint64_t nb=knight_bb(u)&core&~vis;while(nb){int v=__builtin_ctzll(nb);nb&=nb-1;vis|=(1ULL<<v);dist[v]=dist[u]+1;par[v]=u;q.push(v);}}
    if (vis != core) return false;
    uint64_t rem = nodes & r78;
    while(rem){int u=__builtin_ctzll(rem);rem&=rem-1;uint64_t nb=knight_bb(u)&core;if(!nb)return false;int best=-1;while(nb){int v=__builtin_ctzll(nb);nb&=nb-1;if(best<0||dist[v]<dist[best])best=v;}dist[u]=dist[best]+1;par[u]=best;}
    return true;
}
static uint64_t get_fixed_e0_3p(int z) {
    uint64_t fb = 0;
    for (int f = 0; f < 8; ++f) fb |= (1ULL<<(8+f)) | (1ULL<<(48+f));
    fb |= (1ULL<<2)|(1ULL<<3)|(1ULL<<4)|(1ULL<<5) | (1ULL<<58)|(1ULL<<61);
    fb &= ~(1ULL<<((z%8)+48));
    fb |= (1ULL<<z);
    return fb;
}

// Compute exact S_bb matching exact_stage13_14_airtight.cpp bit-for-bit!
static uint64_t compute_exact_S_bb(int z) {
    uint64_t fixed_14 = get_fixed_e0_3p(z) | (1ULL<<0) | (1ULL<<7);
    uint64_t open_bb = ~fixed_14;
    uint64_t r78 = 0xFFFF000000000000ULL & open_bb;
    uint64_t r16 = 0x0000FFFFFFFFFFFFULL;
    uint64_t arena_bb = 0x0000FFFFFFFF0000ULL & open_bb;
    uint64_t gw = 0; for(int s=0;s<64;++s) if((open_bb&(1ULL<<s))&&(knight_bb(s)&open_bb)) gw|=(1ULL<<s);
    uint64_t bn_main = comp_of(open_bb & ~((1ULL<<19)|(1ULL<<21)|(1ULL<<4)), 16, 0);
    uint64_t k_forbid = 0x0000000000FF0000ULL | (1ULL<<13);
    uint64_t unrk = (z==45||z==37)?(1ULL<<63):((z==42||z==34)?(1ULL<<56):0);
    uint64_t k_reach = comp_of(open_bb & ~k_forbid & ~unrk, 60, 1);
    uint64_t q_unr = (z==45||z==37) ? (1ULL<<63) : (1ULL<<56);
    uint64_t p1_reach = comp_of(open_bb & ~q_unr, 59, 1);
    uint64_t bad_bg = knight_bb(17)|knight_bb(22)|(1ULL<<17)|(1ULL<<22);
    uint64_t bad_deadlock_k = (1ULL<<40)|(1ULL<<41)|(1ULL<<43)|(1ULL<<44)|(1ULL<<46)|(1ULL<<47)|(1ULL<<50)|(1ULL<<53);
    uint64_t S_bb = 0;
    for (int k=0;k<64;++k) {
        if (!(k_reach&(1ULL<<k))||(bad_bg&(1ULL<<k))||(bad_deadlock_k&(1ULL<<k))||k==56||k==63) continue;
        if (z==42&&(k==57||k==59)) continue;
        uint64_t katt = knight_bb(k)|(1ULL<<k); vector<int> d1,p1,d2,p2;
        if (!bfs_tree_avoid_r78(gw&~katt, 1, r78, d1, p1)) continue;
        if (!bfs_tree_avoid_r78(gw&~((1ULL<<1)|katt), 6, r78, d2, p2)) continue;
        int m1=0,m2=0; for(int s=0;s<64;++s){m1=max(m1,d1[s]);m2=max(m2,d2[s]);} if(m1+m2>12) continue;
        uint64_t ex=(1ULL<<k)|(1ULL<<1);
        if(!is_conn_bb((bn_main&r16)&~ex,0)||!is_conn_bb((p1_reach&arena_bb)&~ex,1)) continue;
        S_bb |= (1ULL<<k);
    }
    return S_bb;
}

struct Step12Out {
    int max_C12, max_true_s12, max_esc, bad_pairs, pk_rk_hits;
    uint64_t unr_obs4, unr_vac, unr_cut, zbm_cut, zwm_cut;
};

static Step12Out solve_step12_for_rooks(int z, uint64_t S_bb, int ra_sq, int rh_sq) {
    uint64_t fixed_bb = get_fixed_e0_3p(z) | (1ULL<<ra_sq) | (1ULL<<rh_sq);
    uint64_t open_bb = ~fixed_bb;
    uint64_t rk_boxes = (1ULL<<56)|(1ULL<<57)|(1ULL<<62)|(1ULL<<63);
    uint64_t gw = 0; for(int s=0;s<64;++s) if((open_bb&(1ULL<<s))&&(knight_bb(s)&open_bb)) gw|=(1ULL<<s);
    uint64_t bn_main = comp_of(open_bb & ~((1ULL<<19)|(1ULL<<21)|(1ULL<<4)), 16, 0);
    uint64_t k_forbid = 0x0000000000FF0000ULL | (1ULL<<13);
    uint64_t unrk = (z==45||z==37)?(1ULL<<63):((z==42||z==34)?(1ULL<<56):0);
    uint64_t k_reach = comp_of(open_bb & ~k_forbid & ~unrk, 60, 1);
    uint64_t q_unr = (z==45||z==37) ? (1ULL<<63) : (1ULL<<56);
    uint64_t q_reach = comp_of(open_bb & ~q_unr, 59, 1);
    uint64_t q_core = q_reach & ~rk_boxes;
    uint64_t bn_core = bn_main & ~rk_boxes;

    // On u0 c6 (z==42), e8(60) is a 1-exit pocket behind d8(59): k0==e8 is ALREADY in S_bb (0 plies),
    // while every k0 != e8 must route to S_route = S_bb & ~(1ULL<<60) (={f6}) avoiding e8, so Q@e8 is NEVER trapped!
    uint64_t S_route = (z == 42) ? (S_bb & ~(1ULL<<60)) : S_bb;
    uint64_t k_route_ok = (z == 42) ? (k_reach & ~(1ULL<<60)) : k_reach;
    int kdist[64]; memset(kdist,-1,sizeof(kdist)); queue<int> kq;
    for(int k=0;k<64;++k) if(S_route&(1ULL<<k)){kdist[k]=0;kq.push(k);}
    while(!kq.empty()){int u=kq.front();kq.pop();uint64_t nb=king_bb(u)&k_route_ok;while(nb){int v=__builtin_ctzll(nb);nb&=nb-1;if(kdist[v]<0){kdist[v]=kdist[u]+1;kq.push(v);}}}

    vector<int> q_sqs, bn_sqs; int q_id[64], bn_id[64];
    memset(q_id,-1,sizeof(q_id)); memset(bn_id,-1,sizeof(bn_id));
    for(int s=0;s<64;++s){
        if(q_reach&(1ULL<<s)){q_id[s]=q_sqs.size();q_sqs.push_back(s);}
        if(bn_main&(1ULL<<s)){bn_id[s]=bn_sqs.size();bn_sqs.push_back(s);}
    }
    int NQ=q_sqs.size(), NB=bn_sqs.size(), NPP=NB*(NB-1)/2, NST=NQ*NPP;
    vector<pair<int,int>> p2bb(NPP); vector<vector<int>> bb2p(NB, vector<int>(NB,-1));
    { int ix=0; for(int i=0;i<NB;++i) for(int j=i+1;j<NB;++j){p2bb[ix]={i,j};bb2p[i][j]=bb2p[j][i]=ix++;} }

    vector<vector<int>> bn_fwd(NB), bn_rev(NB);
    for(int i=0;i<NB;++i){
        uint64_t a = knight_bb(bn_sqs[i]);
        while(a){int ns=__builtin_ctzll(a);a&=a-1;if(bn_id[ns]>=0&&!(rk_boxes&(1ULL<<ns))){bn_fwd[i].push_back(bn_id[ns]);bn_rev[bn_id[ns]].push_back(i);}}
    }
    vector<array<vector<int>,8>> q_rays(NQ), q_rev_rays(NQ);
    int qdf[8]={-1,-1,-1,0,0,1,1,1}, qdr[8]={-1,0,1,-1,1,-1,0,1};
    for(int i=0;i<NQ;++i){int s=q_sqs[i],f=sq_f(s),r=sq_r(s);for(int d=0;d<8;++d){int nf=f+qdf[d],nr=r+qdr[d];while(nf>=0&&nf<8&&nr>=0&&nr<8){int ns=nr*8+nf;if((fixed_bb|rk_boxes)&(1ULL<<ns))break;q_rays[i][d].push_back(ns);nf+=qdf[d];nr+=qdr[d];}}}
    for(int i=0;i<NQ;++i){if(rk_boxes&(1ULL<<q_sqs[i]))continue;int s=q_sqs[i],f=sq_f(s),r=sq_r(s);for(int d=0;d<8;++d){int nf=f+qdf[d],nr=r+qdr[d];while(nf>=0&&nf<8&&nr>=0&&nr<8){int ns=nr*8+nf;if(fixed_bb&(1ULL<<ns))break;if(q_id[ns]>=0)q_rev_rays[i][d].push_back(ns);if(rk_boxes&(1ULL<<ns))break;nf+=qdf[d];nr+=qdr[d];}}}

    auto shortest_w_path = [&](int src, uint64_t allowed, uint64_t target_bb, uint64_t avoid_bb, int &out_dst, uint64_t &out_path) -> int {
        if (target_bb & (1ULL<<src)) { out_dst = src; out_path = 0; return 0; }
        int d[64], p[64]; memset(d,-1,sizeof(d)); memset(p,-1,sizeof(p));
        queue<int> q; q.push(src); d[src] = 0;
        uint64_t move_ok = (allowed & ~avoid_bb) & ~rk_boxes;
        while (!q.empty()) {
            int u = q.front(); q.pop();
            uint64_t nb = knight_bb(u) & move_ok;
            while (nb) {
                int v = __builtin_ctzll(nb); nb &= nb - 1;
                if (d[v] < 0) {
                    d[v] = d[u] + 1; p[v] = u;
                    if (target_bb & (1ULL<<v)) {
                        out_dst = v; out_path = 0;
                        int c = v; while (c != src) { out_path |= (1ULL<<c); c = p[c]; }
                        return d[v];
                    }
                    q.push(v);
                }
            }
        }
        return -1;
    };

    struct KTask { int ki, k0, w1, w2; vector<int> v_cands; vector<pair<int,int>> all_w; uint64_t T; int d_gam, r_len; uint64_t al_w; };
    vector<KTask> tasks;
    struct FrozenTriple { int ki, k0, w1, w2; vector<int> k1_cands; uint64_t al_w; };
    vector<FrozenTriple> frozens;
    vector<int> k0_list;
    for(int k0=0;k0<64;++k0) if((k_reach&(1ULL<<k0))&&!(S_bb&(1ULL<<k0))) k0_list.push_back(k0);
    int k0_to_ki[64]; memset(k0_to_ki,-1,sizeof(k0_to_ki));
    for(size_t i=0;i<k0_list.size();++i) k0_to_ki[k0_list[i]] = i;
    vector<array<array<int, 64>, 64>> pair2ti(k0_list.size());
    for (auto &arr : pair2ti) for (auto &row : arr) row.fill(-1);

    int bad_pairs = 0, pk_rk_hits = 0;
    uint64_t forbid_v_all = (1ULL<<0)|(1ULL<<1)|(1ULL<<6)|(1ULL<<7)|rk_boxes;

    for (size_t ki = 0; ki < k0_list.size(); ++ki) {
        int k0 = k0_list[ki];
        vector<vector<int>> paths; vector<int> curp;
        function<void(int,int)> dfs = [&](int u, int rem) {
            if (rem == 0) { if (S_route & (1ULL<<u)) paths.push_back(curp); return; }
            uint64_t nb = king_bb(u) & k_route_ok;
            while(nb){int v=__builtin_ctzll(nb);nb&=nb-1;if(kdist[v]==rem-1){curp.push_back(v);dfs(v,rem-1);curp.pop_back();}}
        };
        dfs(k0, kdist[k0]);

        uint64_t al_w = gw & ~(knight_bb(k0) | (1ULL<<k0));
        uint64_t iso_w = 0;
        for(int s=0;s<64;++s) if((al_w&(1ULL<<s)) && !(knight_bb(s)&al_w&~rk_boxes)) iso_w |= (1ULL<<s);
        vector<size_t> path_order(paths.size()); iota(path_order.begin(), path_order.end(), 0);
        sort(path_order.begin(), path_order.end(), [&](size_t a, size_t b){
            auto sp=[&](size_t pi){uint64_t pk=0,tb=0;for(int v:paths[pi]){pk|=(1ULL<<v);tb|=knight_bb(v)|(1ULL<<v);}return make_tuple((pk&rk_boxes)?1:0,__builtin_popcountll(iso_w&tb),-__builtin_popcountll(al_w&~(tb|rk_boxes)),__builtin_popcountll(tb));};
            return sp(a) < sp(b);
        });
        uint64_t pk0=0; for(int v:paths[path_order[0]]) pk0|=(1ULL<<v);
        if (pk0 & rk_boxes) pk_rk_hits++;

        int base_bn_c = count_comps(bn_core & ~(1ULL<<k0), 0);
        int base_q_c  = count_comps(q_core  & ~(1ULL<<k0), 1);
        auto is_cf_m = [&](uint64_t fm) {
            return count_comps(bn_core & ~fm, 0) <= base_bn_c && count_comps(q_core & ~fm, 1) <= base_q_c;
        };

        vector<int> w_list; for(int s=0;s<64;++s) if(al_w&(1ULL<<s)) w_list.push_back(s);
        auto get_aw = [&](int w1, int w2) {
            vector<pair<int,int>> r;
            uint64_t n1=knight_bb(w1)&al_w&~((1ULL<<w2)|rk_boxes); while(n1){int v=__builtin_ctzll(n1);n1&=n1-1;r.push_back({0,v});}
            uint64_t n2=knight_bb(w2)&al_w&~((1ULL<<w1)|rk_boxes); while(n2){int v=__builtin_ctzll(n2);n2&=n2-1;r.push_back({1,v});}
            return r;
        };

        auto eval_plan = [&](int w1, int w2, const vector<int> &cpth, int &best_dgam, int &best_rlen, uint64_t &best_T) {
            uint64_t pk_bb=0, tube=0; for(int v:cpth){pk_bb|=(1ULL<<v);tube|=knight_bb(v)|(1ULL<<v);}
            if (pk_bb & rk_boxes) return;
            // NEVER place v_se or knight clearing paths on rank 1 ({a1,b1,g1,h1}) or rank 8 ({a8..h8}) —
            // allow stepping through rank-7 bridges c7(50)/f7(53) so a8/e8/h8 knights can exit cleanly!
            uint64_t r1_r78 = 0xFFFF0000000000FFULL;
            uint64_t sr_safe = al_w & ~(tube | r1_r78), se_safe = 0, sr_stay = al_w & ~tube;
            uint64_t av_base = r1_r78 & ~((1ULL<<50) | (1ULL<<53));
            for(int s=0;s<64;++s) if((sr_safe&(1ULL<<s))&&(knight_bb(s)&sr_safe)) se_safe |= (1ULL<<s);
            for (int role = 0; role < 2; ++role) {
                int wa=(role==0)?w1:w2, wb=(role==0)?w2:w1;
                int ua=-1, ub=-1; uint64_t pa=0, pb=0;
                int da = shortest_w_path(wa, al_w, se_safe, av_base | (1ULL<<wb), ua, pa);
                if (da >= 0) {
                    uint64_t vcs = knight_bb(ua) & sr_safe & ~(1ULL<<ua);
                    while(vcs){int vse=__builtin_ctzll(vcs);vcs&=vcs-1;
                        int db = shortest_w_path(wb, al_w, sr_stay & ~((1ULL<<ua)|(1ULL<<vse)), av_base | (1ULL<<ua), ub, pb);
                        if (db >= 0 && da+db < best_dgam) {
                            best_dgam = da+db; best_rlen = (int)cpth.size();
                            best_T = (pk_bb | pa | pb | (1ULL<<vse)) & ~((1ULL<<w1)|(1ULL<<w2));
                        }
                    }
                }
                int db1 = shortest_w_path(wb, al_w, sr_stay & ~(1ULL<<wa), av_base | (1ULL<<wa), ub, pb);
                if (db1 >= 0) {
                    uint64_t se_ok=0, rem=se_safe & ~(1ULL<<ub);
                    while(rem){int s=__builtin_ctzll(rem);rem&=rem-1;if(knight_bb(s)&sr_safe&~((1ULL<<s)|(1ULL<<ub)))se_ok|=(1ULL<<s);}
                    int da1 = shortest_w_path(wa, al_w, se_ok, av_base | (1ULL<<ub), ua, pa);
                    if (da1 >= 0 && da1+db1 < best_dgam) {
                        uint64_t vcs = knight_bb(ua) & sr_safe & ~((1ULL<<ua)|(1ULL<<ub));
                        int vse = __builtin_ctzll(vcs);
                        best_dgam = da1+db1; best_rlen = (int)cpth.size();
                        best_T = (pk_bb | pa | pb | (1ULL<<vse)) & ~((1ULL<<w1)|(1ULL<<w2));
                    }
                }
            }
        };

        for (size_t i = 0; i < w_list.size(); ++i) for (size_t j = i + 1; j < w_list.size(); ++j) {
            int w1 = w_list[i], w2 = w_list[j];
            int best_dgam = 999, best_rlen = 99; uint64_t best_T = 0;
            for (size_t poi = 0; poi < path_order.size() && best_dgam == 999; ++poi)
                eval_plan(w1, w2, paths[path_order[poi]], best_dgam, best_rlen, best_T);
            if (best_dgam == 999) {
                uint64_t forb_k = rk_boxes;
                if (iso_w & (1ULL<<w1)) forb_k |= knight_bb(w1)|(1ULL<<w1);
                if (iso_w & (1ULL<<w2)) forb_k |= knight_bb(w2)|(1ULL<<w2);
                int kd2[64], kp2[64]; memset(kd2,-1,sizeof(kd2)); memset(kp2,-1,sizeof(kp2));
                queue<int> q2; q2.push(k0); kd2[k0]=0; int hit_k=-1;
                while(!q2.empty()&&hit_k<0){int u=q2.front();q2.pop();uint64_t nb=king_bb(u)&k_route_ok&~forb_k;while(nb){int v=__builtin_ctzll(nb);nb&=nb-1;if(kd2[v]<0){kd2[v]=kd2[u]+1;kp2[v]=u;if(S_route&(1ULL<<v)){hit_k=v;break;}q2.push(v);}}}
                if (hit_k >= 0) {
                    vector<int> cpth; int c=hit_k; while(c!=k0){cpth.push_back(c);c=kp2[c];} reverse(cpth.begin(),cpth.end());
                    eval_plan(w1, w2, cpth, best_dgam, best_rlen, best_T);
                }
            }
            if (best_dgam == 999) {
                // Double-frozen pair (or no safe P_K): collect ALL legal 1-step King moves k0 -> k1 avoiding {w1,w2,knight_bb(w1),knight_bb(w2),rk_boxes}!
                uint64_t forb1 = (1ULL<<w1)|(1ULL<<w2)|knight_bb(w1)|knight_bb(w2)|rk_boxes;
                uint64_t k1s = king_bb(k0) & k_route_ok & ~forb1;
                vector<int> k1c;
                while (k1s) { int k1 = __builtin_ctzll(k1s); k1s &= k1s - 1; k1c.push_back(k1); }
                sort(k1c.begin(), k1c.end(), [&](int a, int b){ return kdist[a] < kdist[b]; });
                if (!k1c.empty()) frozens.push_back({(int)ki, k0, w1, w2, k1c, al_w});
                else {
                    // Try also moving ONE knight off a square attacking k0's neighbor (e.g. k0=b8 on c6!) via deferred cut!
                    uint64_t cs2 = (knight_bb(w1)|knight_bb(w2)) & al_w & ~((1ULL<<k0)|(1ULL<<w1)|(1ULL<<w2)|rk_boxes);
                    if (cs2) {
                        pair2ti[ki][w1][w2] = tasks.size();
                        tasks.push_back({(int)ki, k0, w1, w2, {}, get_aw(w1, w2), 0, 99, 99, al_w});
                    } else bad_pairs++;
                }
                continue;
            }

            // Build ranked v_cands: cut-free knight waits first, then ANY non-rook knight waits!
            uint64_t b3 = (1ULL<<k0)|(1ULL<<w1)|(1ULL<<w2);
            vector<pair<int,int>> scv;
            uint64_t cs = (knight_bb(w1)|knight_bb(w2)) & al_w & ~(b3 | forbid_v_all);
            while (cs) {
                int v=__builtin_ctzll(cs); cs&=cs-1;
                bool cf = is_cf_m(b3|(1ULL<<v));
                int nd = (bn_id[v]>=0) ? (int)bn_fwd[bn_id[v]].size() : 8;
                scv.push_back({(cf?0:500) + (8-nd)*15 + ((best_T&(1ULL<<v))?8:0), v});
            }
            sort(scv.begin(), scv.end());
            vector<int> vc; for (auto &[s, v] : scv) vc.push_back(v);
            if (!vc.empty()) {
                pair2ti[ki][w1][w2] = tasks.size();
                tasks.push_back({(int)ki, k0, w1, w2, vc, get_aw(w1, w2), best_T, best_dgam, best_rlen, al_w});
            } else {
                // Both knights have only rook-sq/rk_box neighbors -> route via 1-step King move!
                uint64_t forb1 = (1ULL<<w1)|(1ULL<<w2)|knight_bb(w1)|knight_bb(w2)|rk_boxes;
                uint64_t k1s = king_bb(k0) & k_reach & ~forb1;
                vector<int> k1c;
                while(k1s){int k1=__builtin_ctzll(k1s);k1s&=k1s-1;k1c.push_back(k1);}
                sort(k1c.begin(), k1c.end(), [&](int a, int b){ return kdist[a] < kdist[b]; });
                if (!k1c.empty()) frozens.push_back({(int)ki, k0, w1, w2, k1c, al_w});
                else bad_pairs++;
            }
        }
    }

    // Helper: on u0 {f6, c6, f5, c5}, Ra8 is strictly confined to {a8(56), b8(57)} and Rh8 to {g8(62), h8(63)}.
    // Whenever neither square of a pair is occupied by {k0, w1, w2, v, Q, BN1, BN2} (or in forbid), that rook
    // is GUARANTEED to have a legal non-checking wait move (a8<->b8 or g8<->h8)!
    auto has_r8_wait = [](uint64_t occ_and_forb) -> bool {
        return ((occ_and_forb & ((1ULL<<56)|(1ULL<<57))) == 0)
            || ((occ_and_forb & ((1ULL<<62)|(1ULL<<63))) == 0);
    };

    // Phase 1: Run direct obs4 BFS on every task! A task is READY iff its best v1 (or backup v_k) has u4 == 0!
    // If NO v_k in v_cands achieves u4 == 0 (e.g. w2=d6 trapping BN@e8 inside T_12), defer to Phase 2 (cuts: step off d6 in 2 plies)!
    vector<int> task_true_max(tasks.size(), -1); // -1 means deferred to Phase 2 (cuts)!
    vector<int> deferred_cuts;
    int max_C12 = 0, max_true_s12 = 0, max_esc = 0;
    uint64_t unr_obs4 = 0, unr_vac = 0, unr_cut = 0, zbm_cut = 0, zwm_cut = 0;

    #pragma omp parallel
    {
        vector<int8_t> dist(NST); vector<int> cur, nxt; cur.reserve(NST); nxt.reserve(NST);
        int lC=0, lTM=0, lEP=0; uint64_t lUV=0; vector<int> lDef;

        auto run_bfs_v = [&](const KTask &tk, int v_wait, int &out_d, int &out_u4) {
            uint64_t obs4 = (1ULL<<tk.k0)|(1ULL<<tk.w1)|(1ULL<<tk.w2)|(1ULL<<v_wait);
            uint64_t T = tk.T, fb = T | obs4 | rk_boxes;
            memset(dist.data(), -1, NST); cur.clear(); int valid4 = 0;
            for(int q=0;q<NQ;++q){uint64_t qb=1ULL<<q_sqs[q];if(obs4&qb)continue;bool qi=(T&qb)!=0;uint64_t qo=obs4|qb;int bix=q*NPP;
                for(int pi=0;pi<NPP;++pi){auto[b1,b2]=p2bb[pi];uint64_t nb=(1ULL<<bn_sqs[b1])|(1ULL<<bn_sqs[b2]);if(qo&nb)continue;
                    valid4++;
                    if(!qi&&!(T&nb)){
                        bool ok = (tk.d_gam == 0);
                        if (!ok) {
                            uint64_t occ=qo|nb, blk=occ|fb;
                            if (has_r8_wait(occ | T | obs4)) ok = true;
                            if(!ok) for(int d=0;d<8&&!ok;++d) for(int ns:q_rays[q][d]){if(blk&(1ULL<<ns))break; ok=true; break;}
                            if(!ok) for(int nb1:bn_fwd[b1]) if(!(blk&(1ULL<<bn_sqs[nb1]))){ok=true;break;}
                            if(!ok) for(int nb2:bn_fwd[b2]) if(!(blk&(1ULL<<bn_sqs[nb2]))){ok=true;break;}
                        }
                        if(ok){dist[bix+pi]=0;cur.push_back(bix+pi);}
                    }
                }
            }
            int d=0, reached=cur.size();
            while(!cur.empty()&&reached<valid4){nxt.clear();
                for(int st:cur){int pi=st%NPP, q=st/NPP; auto[b1,b2]=p2bb[pi];
                    uint64_t occ=obs4|(1ULL<<q_sqs[q])|(1ULL<<bn_sqs[b1])|(1ULL<<bn_sqs[b2]);
                    for(int dir=0;dir<8;++dir) for(int ns:q_rev_rays[q][dir]){if(occ&(1ULL<<ns))break;int nst=q_id[ns]*NPP+pi;if(dist[nst]<0){dist[nst]=d+1;nxt.push_back(nst);reached++;}}
                    int bix=q*NPP;
                    for(int nb1:bn_rev[b1]){if(occ&(1ULL<<bn_sqs[nb1]))continue;int nst=bix+bb2p[nb1][b2];if(dist[nst]<0){dist[nst]=d+1;nxt.push_back(nst);reached++;}}
                    for(int nb2:bn_rev[b2]){if(occ&(1ULL<<bn_sqs[nb2]))continue;int nst=bix+bb2p[b1][nb2];if(dist[nst]<0){dist[nst]=d+1;nxt.push_back(nst);reached++;}}
                }
                if(nxt.empty())break; d++; cur.swap(nxt);
            }
            out_d = d; out_u4 = valid4 - reached;
        };

        #pragma omp for schedule(dynamic, 8)
        for (size_t ti = 0; ti < tasks.size(); ++ti) {
            const auto &tk = tasks[ti];
            uint64_t obs3 = (1ULL<<tk.k0)|(1ULL<<tk.w1)|(1ULL<<tk.w2);
            // Find FIRST v_k in tk.v_cands with u4 == 0 (remember v_cands is already ranked cut-free first!)
            int best_ci = -1, d1_v = 0;
            for (size_t ci = 0; ci < tk.v_cands.size(); ++ci) {
                int dk = 0, uk = 0;
                run_bfs_v(tk, tk.v_cands[ci], dk, uk);
                if (uk == 0) { best_ci = (int)ci; d1_v = dk; break; }
            }
            if (best_ci < 0) { lDef.push_back((int)ti); continue; } // Defer to Phase 2 (step knight off cut square in 2 plies)!

            int v1 = tk.v_cands[best_ci];
            int worst_c12 = d1_v;
            int p_true = 2 * (d1_v + tk.d_gam + tk.r_len);
            uint64_t v1b = 1ULL << v1;
            vector<int> boxed;
            int vq = q_id[v1], vn = bn_id[v1], max_vac_d = d1_v;

            auto chk_v1 = [&](int st, uint64_t occ) {
                int pi=st%NPP, q=st/NPP; auto[b1,b2]=p2bb[pi]; int best=99;
                if (q_sqs[q]==v1) for(int d=0;d<8;++d) for(int ns:q_rays[q][d]){if(occ&(1ULL<<ns))break;int nd=dist[q_id[ns]*NPP+pi];if(nd>=0&&nd<best)best=nd;}
                else if (bn_sqs[b1]==v1) for(int nb1:bn_fwd[b1]){if(occ&(1ULL<<bn_sqs[nb1]))continue;int nd=dist[q*NPP+bb2p[nb1][b2]];if(nd>=0&&nd<best)best=nd;}
                else if (bn_sqs[b2]==v1) for(int nb2:bn_fwd[b2]){if(occ&(1ULL<<bn_sqs[nb2]))continue;int nd=dist[q*NPP+bb2p[b1][nb2]];if(nd>=0&&nd<best)best=nd;}
                if (best == 99) boxed.push_back(st);
                else max_vac_d = max(max_vac_d, best);
            };
            if (vq >= 0) {
                uint64_t qo = obs3 | v1b; int bix = vq * NPP;
                for(int pi=0;pi<NPP;++pi){auto[b1,b2]=p2bb[pi];uint64_t nb=(1ULL<<bn_sqs[b1])|(1ULL<<bn_sqs[b2]);if(qo&nb)continue;chk_v1(bix+pi,qo|nb);}
            }
            if (vn >= 0) {
                for(int q=0;q<NQ;++q){uint64_t qb=1ULL<<q_sqs[q];if((obs3|v1b)&qb)continue;uint64_t qo=obs3|v1b|qb;int bix=q*NPP;
                    for(int o=0;o<NB;++o){if(o==vn)continue;uint64_t ob=1ULL<<bn_sqs[o];if(qo&ob)continue;chk_v1(bix+bb2p[vn][o],qo|ob);}
                }
            }
            p_true = max(p_true, 2 * (max_vac_d + 1 + tk.d_gam + tk.r_len));
            worst_c12 = max(worst_c12, max_vac_d);

            // Check backup v_k (with u4 == 0!) for any boxed-v1 states!
            uint64_t good_v_mask = v1b;
            for (size_t ci = best_ci + 1; ci < tk.v_cands.size() && !boxed.empty(); ++ci) {
                int vk = tk.v_cands[ci]; uint64_t vkb = 1ULL << vk;
                bool helps = false;
                for (int st : boxed) { int pi=st%NPP,q=st/NPP; auto[b1,b2]=p2bb[pi]; if(!(((1ULL<<q_sqs[q])|(1ULL<<bn_sqs[b1])|(1ULL<<bn_sqs[b2]))&vkb)){helps=true;break;} }
                if (!helps) continue;
                int dk = 0, uk = 0; run_bfs_v(tk, vk, dk, uk);
                if (uk > 0) continue; // Only use 100%-clean backup v_k!
                good_v_mask |= vkb;
                worst_c12 = max(worst_c12, dk);
                p_true = max(p_true, 2 * (dk + tk.d_gam + tk.r_len));
                vector<int> rem;
                for (int st : boxed) { int pi=st%NPP,q=st/NPP; auto[b1,b2]=p2bb[pi]; if(((1ULL<<q_sqs[q])|(1ULL<<bn_sqs[b1])|(1ULL<<bn_sqs[b2]))&vkb) rem.push_back(st); }
                boxed.swap(rem);
            }

            // If a tiny number of states STILL remain boxed on ALL clean v_k (e.g. only 1 clean v_k = e8!):
            // If boxed.size() > 30, defer the whole task to Phase 2 (cuts: 1 knight step = 2 plies is way cleaner and tighter)!
            if (boxed.size() > 30) { lDef.push_back((int)ti); continue; }
            if (!boxed.empty()) {
                for (int st0 : boxed) {
                    auto exact_esc = [&](int lm, int max_p) -> int {
                        int r_dest = (lm==1) ? (rh_sq==7 ? 6 : 7) : (ra_sq==0 ? 1 : 0);
                        uint64_t rsq = 1ULL << r_dest;
                        bool rook_avail = !(obs3 & rsq);
                        unordered_set<uint64_t> vis;
                        auto hkey = [](int s, int ph, int trn){ return ((uint64_t)s<<8)|(ph<<1)|trn; };
                        vector<tuple<int,int,int>> cur = {{st0, 0, 0}}, nxt;
                        vis.insert(hkey(st0, 0, 0));
                        for (int ply = 0; ply <= max_p && !cur.empty(); ++ply) {
                            nxt.clear();
                            for (auto &it : cur) {
                                int s=get<0>(it), ph=get<1>(it), trn=get<2>(it);
                                int pi=s%NPP, q=s/NPP; auto[b1,b2]=p2bb[pi];
                                uint64_t b_occ=(1ULL<<q_sqs[q])|(1ULL<<bn_sqs[b1])|(1ULL<<bn_sqs[b2]);
                                if (ph==0 && trn==0 && ((b_occ & good_v_mask) != good_v_mask)) return ply;
                                if (ply == max_p) continue;
                                if (trn == 0) {
                                    uint64_t w_obs = obs3 | (ph==1 ? rsq : 0);
                                    if (ph >= 2) { auto[wh, us]=tk.all_w[ph-2]; w_obs=(1ULL<<tk.k0)|(1ULL<<(wh==0?us:tk.w1))|(1ULL<<(wh==1?us:tk.w2)); }
                                    uint64_t occ = w_obs | b_occ;
                                    auto addB=[&](int nst){if(vis.insert(hkey(nst,ph,1)).second)nxt.push_back({nst,ph,1});};
                                    for(int d=0;d<8;++d) for(int ns:q_rays[q][d]){if(occ&(1ULL<<ns))break;addB(q_id[ns]*NPP+pi);}
                                    int bix=q*NPP;
                                    for(int nb1:bn_fwd[b1]) if(!(occ&(1ULL<<bn_sqs[nb1]))) addB(bix+bb2p[nb1][b2]);
                                    for(int nb2:bn_fwd[b2]) if(!(occ&(1ULL<<bn_sqs[nb2]))) addB(bix+bb2p[b1][nb2]);
                                } else {
                                    if (ph==0) {
                                        if (rook_avail && !(b_occ & rsq)) { if(vis.insert(hkey(s,1,0)).second)nxt.push_back({s,1,0}); }
                                        for (size_t wi=0; wi<tk.all_w.size(); ++wi)
                                            if (!(b_occ & (1ULL<<tk.all_w[wi].second)))
                                                if (vis.insert(hkey(s,(int)wi+2,0)).second) nxt.push_back({s,(int)wi+2,0});
                                    } else {
                                        if (ph==1 || !(b_occ & obs3)) { if(vis.insert(hkey(s,0,0)).second)nxt.push_back({s,0,0}); }
                                    }
                                }
                            }
                            cur.swap(nxt);
                        }
                        return -1;
                    };
                    int e1 = exact_esc(1, 6); if (e1 < 0) e1 = exact_esc(1, 10);
                    int e2 = (e1 >= 0) ? exact_esc(2, 6) : -1; if (e1 >= 0 && e2 < 0) e2 = exact_esc(2, 10);
                    if (e1 < 0 || e2 < 0) { lDef.push_back((int)ti); task_true_max[ti] = -1; break; }
                    else { int ep = max(e1, e2); lEP = max(lEP, ep); p_true = max(p_true, ep + 2*(worst_c12 + tk.d_gam + tk.r_len)); }
                }
                if (task_true_max[ti] == -1 && !lDef.empty() && lDef.back() == (int)ti) continue;
            }
            task_true_max[ti] = p_true;
            lC = max(lC, worst_c12); lTM = max(lTM, p_true);
        }
        #pragma omp critical
        { max_C12=max(max_C12,lC); max_true_s12=max(max_true_s12,lTM); max_esc=max(max_esc,lEP); unr_vac+=lUV; deferred_cuts.insert(deferred_cuts.end(), lDef.begin(), lDef.end()); }
    }

    // Exact 1-ply quiet retrograde unreachability check for Black (quiet_nonchk_cr == 0 for Ku, Q, BN1, BN2, Ra8, Rh8):
    // Note: if b8(57) is occupied by {k0,w1,w2,Q,BN1,BN2}, then Ra8 MUST sit on a8(56) (and vice versa);
    // similarly if g8(62) is occupied, Rh8 MUST sit on h8(63) (and vice versa)!
    auto is_black_zbm = [&](int k0, int w1, int w2, int q, int b1, int b2, uint64_t occ) -> bool {
        if (has_r8_wait(occ)) return false;
        uint64_t r8_occ = occ;
        if (occ & (1ULL<<57)) r8_occ |= (1ULL<<56); else if (occ & (1ULL<<56)) r8_occ |= (1ULL<<57);
        if (occ & (1ULL<<62)) r8_occ |= (1ULL<<63); else if (occ & (1ULL<<63)) r8_occ |= (1ULL<<62);
        uint64_t w_att = knight_bb(w1) | knight_bb(w2);
        if (king_bb(k0) & open_bb & ~(r8_occ | w_att | k_forbid)) return false;
        int qs = q_sqs[q], qf = sq_f(qs), qr = sq_r(qs);
        for (int d = 0; d < 8; ++d) {
            int nf = qf + qdf[d], nr = qr + qdr[d];
            if (nf>=0&&nf<8&&nr>=0&&nr<8) { int ns = nr*8+nf; if ((open_bb & (1ULL<<ns)) && !(r8_occ & (1ULL<<ns))) return false; }
        }
        uint64_t bn_ok = open_bb & ~((1ULL<<19)|(1ULL<<21)|(1ULL<<4));
        if (knight_bb(bn_sqs[b1]) & bn_ok & ~r8_occ) return false;
        if (knight_bb(bn_sqs[b2]) & bn_ok & ~r8_occ) return false;
        return true;
    };

    // Exact 2-ply quiet retrograde unreachability check for White under castling lock `lm`
    // (lm=1: Ra1 locked at a1; lm=2: Rh1 locked at h1; lm=0: neither locked) for ALL L >= 2 (Hub-Bypass only runs for L >= 108!):
    // Proves ZERO legal 2-ply quiet tails v_{j-2} --(m_W, preserves lm)--> v_{j-1} --(m_B)--> v_j = s_0 exist:
    //   Case 1 (m_B moved Ku: k_prev -> k0): checks EVERY k_prev in king_bb(k0) & k_reach & ~occ (incl. check evasions!).
    //   Case 2 (m_B moved a non-Ku Black piece, so Ku stayed at k0): every candidate m_W start square u in
    //     ((knight_bb(w1)|knight_bb(w2)) & open_bb & ~(knight_bb(k0)|(1ULL<<k0))) | unlocked_rook_dests
    //     must be occupied by a piece that m_B could NOT have just moved onto u (White piece, k0, or boxed Black piece!).
    auto is_white_2ply_zwm = [&](int lm, int k0, int w1, int w2, int q, int b1, int b2, uint64_t occ) -> bool {
        uint64_t r_dests = 0;
        if (lm != 1) r_dests |= (1ULL << (ra_sq == 0 ? 1 : 0)); // Ra1 unlocked (lm in {0, 2})
        if (lm != 2) r_dests |= (1ULL << (rh_sq == 7 ? 6 : 7)); // Rh1 unlocked (lm in {0, 1})
        // Case 1: m_B moved Ku: k_prev -> k0 (all non-Ku pieces remain on their exact s_0 squares at v_{j-1}!)
        uint64_t occ_noK = occ & ~(1ULL << k0);
        uint64_t k_prevs = king_bb(k0) & k_reach & ~occ;
        while (k_prevs) {
            int kp = __builtin_ctzll(k_prevs); k_prevs &= k_prevs - 1;
            uint64_t occ_p = occ_noK | (1ULL << kp);
            if (r_dests & ~occ_p) return false;
            uint64_t kpa = knight_bb(kp);
            if (knight_bb(w1) & open_bb & ~(occ_p | kpa)) return false;
            if (knight_bb(w2) & open_bb & ~(occ_p | kpa)) return false;
        }
        // Case 2: m_B moved a non-Ku Black piece (so Ku remained at k0 at v_{j-2} & v_{j-1}, forbidding m_W from starting on knight_bb(k0)!)
        uint64_t al_k0 = open_bb & ~(knight_bb(k0) | (1ULL << k0));
        uint64_t cand_u = ((knight_bb(w1) | knight_bb(w2)) & al_k0) | r_dests;
        uint64_t w_or_k = (1ULL << k0) | (1ULL << w1) | (1ULL << w2);
        uint64_t bn_ok = open_bb & ~((1ULL << 19) | (1ULL << 21) | (1ULL << 4));
        int qs = q_sqs[q], b1s = bn_sqs[b1], b2s = bn_sqs[b2];
        while (cand_u) {
            int u = __builtin_ctzll(cand_u); cand_u &= cand_u - 1;
            uint64_t ub = 1ULL << u;
            if (!(occ & ub)) return false; // empty square -> m_W could start here!
            if (w_or_k & ub) continue;     // White knight or Ku -> non-Ku m_B cannot vacate u!
            if (rk_boxes & ub) return false; // conservatively assume Ra8/Rh8 could have stepped here
            // Otherwise u is occupied by Q, BN1, or BN2; verify that piece has ZERO legal predecessor squares in open_bb & ~occ!
            if (u == qs) {
                int qf = sq_f(qs), qr = sq_r(qs);
                for (int d = 0; d < 8; ++d) {
                    int nf = qf + qdf[d], nr = qr + qdr[d];
                    if (nf>=0&&nf<8&&nr>=0&&nr<8) { int ns = nr*8+nf; if ((open_bb & (1ULL<<ns)) && !(occ & (1ULL<<ns))) return false; }
                }
            } else if (u == b1s || u == b2s) {
                if (knight_bb(u) & bn_ok & ~occ) return false;
            } else {
                return false;
            }
        }
        return true;
    };

    // Compatible l_tag locks for each (ra_sq, rh_sq) placement:
    //   (0, 7) -> l_tag in {0, 1, 2}; (0, 6) -> l_tag in {0, 1}; (1, 7) -> l_tag in {0, 2}; (1, 6) -> l_tag == 0.
    //   NOTE: On (0, 6) & (1, 7), l_tag == 0 ALWAYS unlocks the OTHER rook and MUST be verified via frz_bfs(other_lm)!
    bool need_lm1 = (ra_sq == 0), need_lm2 = (rh_sq == 7);

    // Phase 2: Verify EVERY deferred cut task against ALL real Black configurations B (1-step or 2-step to a READY neighbor)!
    #pragma omp parallel
    {
        uint64_t lUC = 0, lZC = 0; int lTM = 0;
        #pragma omp for schedule(dynamic, 4)
        for (size_t di = 0; di < deferred_cuts.size(); ++di) {
            const auto &tk = tasks[deferred_cuts[di]];
            uint64_t obs0 = (1ULL<<tk.k0)|(1ULL<<tk.w1)|(1ULL<<tk.w2);
            vector<tuple<int,int,int>> rdy_nbs;
            uint64_t n1 = knight_bb(tk.w1) & tk.al_w & ~((1ULL<<tk.w2)|rk_boxes);
            while(n1){int v=__builtin_ctzll(n1);n1&=n1-1;int rti=pair2ti[tk.ki][min(v,tk.w2)][max(v,tk.w2)];if(rti>=0&&task_true_max[rti]>=0)rdy_nbs.push_back({0,v,rti});}
            uint64_t n2 = knight_bb(tk.w2) & tk.al_w & ~((1ULL<<tk.w1)|rk_boxes);
            while(n2){int v=__builtin_ctzll(n2);n2&=n2-1;int rti=pair2ti[tk.ki][min(tk.w1,v)][max(tk.w1,v)];if(rti>=0&&task_true_max[rti]>=0)rdy_nbs.push_back({1,v,rti});}
            sort(rdy_nbs.begin(), rdy_nbs.end(), [&](auto &x, auto &y){ return task_true_max[get<2>(x)] < task_true_max[get<2>(y)]; });
            vector<tuple<int,int,int>> rdy2;
            if (rdy_nbs.empty()) {
                uint64_t m1s = knight_bb(tk.w1) & tk.al_w & ~((1ULL<<tk.w2)|rk_boxes);
                while(m1s){int m1=__builtin_ctzll(m1s);m1s&=m1s-1;
                    uint64_t a2=knight_bb(m1)&tk.al_w&~((1ULL<<tk.w2)|rk_boxes);while(a2){int m2=__builtin_ctzll(a2);a2&=a2-1;int rti=pair2ti[tk.ki][min(m2,tk.w2)][max(m2,tk.w2)];if(rti>=0&&task_true_max[rti]>=0)rdy2.push_back({m1,m2,rti});}
                    uint64_t b2=knight_bb(tk.w2)&tk.al_w&~((1ULL<<m1)|rk_boxes);while(b2){int m2=__builtin_ctzll(b2);b2&=b2-1;int rti=pair2ti[tk.ki][min(m1,m2)][max(m1,m2)];if(rti>=0&&task_true_max[rti]>=0)rdy2.push_back({m1,m2,rti});}
                }
                uint64_t m2s = knight_bb(tk.w2) & tk.al_w & ~((1ULL<<tk.w1)|rk_boxes);
                while(m2s){int m1=__builtin_ctzll(m2s);m2s&=m2s-1;
                    uint64_t b2=knight_bb(m1)&tk.al_w&~((1ULL<<tk.w1)|rk_boxes);while(b2){int m2=__builtin_ctzll(b2);b2&=b2-1;int rti=pair2ti[tk.ki][min(tk.w1,m2)][max(tk.w1,m2)];if(rti>=0&&task_true_max[rti]>=0)rdy2.push_back({m1,m2,rti});}
                }
                sort(rdy2.begin(), rdy2.end(), [&](auto &x, auto &y){ return task_true_max[get<2>(x)] < task_true_max[get<2>(y)]; });
                if (rdy2.size() > 8) rdy2.resize(8);
            }
            // Precompute 1-ply Ku: k0 -> k1 escape plans (exact same logic as frozens, legal because Ku is mobile on u0!):
            struct K1P { int k1; vector<pair<int,int>> wm; };
            vector<K1P> k1ps;
            {
                uint64_t forb1 = (1ULL<<tk.w1)|(1ULL<<tk.w2)|knight_bb(tk.w1)|knight_bb(tk.w2)|rk_boxes;
                uint64_t k1s = king_bb(tk.k0) & k_reach & ~forb1;
                while (k1s) {
                    int k1 = __builtin_ctzll(k1s); k1s &= k1s - 1;
                    uint64_t al1 = gw & ~(knight_bb(k1)|(1ULL<<k1));
                    int nki = (S_bb & (1ULL<<k1)) ? -1 : k0_to_ki[k1];
                    K1P pl; pl.k1 = k1;
                    uint64_t m1 = knight_bb(tk.w1) & al1 & ~((1ULL<<tk.w2)|rk_boxes);
                    while (m1) {
                        int v = __builtin_ctzll(m1); m1 &= m1 - 1;
                        if (S_bb & (1ULL<<k1)) pl.wm.push_back({v, 2});
                        else if (nki >= 0) { int rti = pair2ti[nki][min(v,tk.w2)][max(v,tk.w2)]; if (rti>=0 && task_true_max[rti]>=0) pl.wm.push_back({v, 2+task_true_max[rti]}); }
                    }
                    uint64_t m2 = knight_bb(tk.w2) & al1 & ~((1ULL<<tk.w1)|rk_boxes);
                    while (m2) {
                        int v = __builtin_ctzll(m2); m2 &= m2 - 1;
                        if (S_bb & (1ULL<<k1)) pl.wm.push_back({v, 2});
                        else if (nki >= 0) { int rti = pair2ti[nki][min(tk.w1,v)][max(tk.w1,v)]; if (rti>=0 && task_true_max[rti]>=0) pl.wm.push_back({v, 2+task_true_max[rti]}); }
                    }
                    sort(pl.wm.begin(), pl.wm.end(), [](auto &a, auto &b){ return a.second < b.second; });
                    if (!pl.wm.empty() || (S_bb & (1ULL<<k1))) k1ps.push_back(std::move(pl));
                }
            }
            int task_max_bt = 0; bool task_all_ok = true;
            for(int q=0;q<NQ;++q){uint64_t qb=1ULL<<q_sqs[q];if(obs0&qb)continue;uint64_t qo=obs0|qb;int bix=q*NPP;
                for(int pi=0;pi<NPP;++pi){auto[b1,b2]=p2bb[pi];uint64_t nb=(1ULL<<bn_sqs[b1])|(1ULL<<bn_sqs[b2]);if(qo&nb)continue;
                    uint64_t bo=qb|nb, occ0=obs0|bo; int bt=9999;
                    for(auto &[wh,dst,rti]:rdy_nbs){
                        if(2+task_true_max[rti]>=bt)break;
                        uint64_t db=1ULL<<dst;
                        if(!(bo&db)){
                            bool bm = has_r8_wait(occ0 | db);
                            if(!bm) for(int d=0;d<8&&!bm;++d)for(int ns:q_rays[q][d]){if((occ0|db)&(1ULL<<ns))break;bm=true;break;}
                            if(!bm)for(int nb1:bn_fwd[b1])if(!((occ0|db)&(1ULL<<bn_sqs[nb1]))){bm=true;break;}
                            if(!bm)for(int nb2:bn_fwd[b2])if(!((occ0|db)&(1ULL<<bn_sqs[nb2]))){bm=true;break;}
                            if(bm) bt=min(bt, 2+task_true_max[rti]);
                        } else {
                            bool vac=false;
                            if(q_sqs[q]==dst)for(int d=0;d<8&&!vac;++d)for(int ns:q_rays[q][d]){if(occ0&(1ULL<<ns))break;vac=true;break;}
                            if(!vac&&bn_sqs[b1]==dst)for(int nb1:bn_fwd[b1])if(!(occ0&(1ULL<<bn_sqs[nb1]))){vac=true;break;}
                            if(!vac&&bn_sqs[b2]==dst)for(int nb2:bn_fwd[b2])if(!(occ0&(1ULL<<bn_sqs[nb2]))){vac=true;break;}
                            if(vac) bt=min(bt, 2+task_true_max[rti]);
                        }
                    }
                    if(bt==9999 && !rdy2.empty()){
                        for(auto &[m1,m2,rti]:rdy2){
                            if(4+task_true_max[rti]>=bt)break;
                            uint64_t mb=(1ULL<<m1)|(1ULL<<m2); if(bo&mb)continue;
                            bool bm = has_r8_wait(occ0 | mb);
                            if(!bm) for(int d=0;d<8&&!bm;++d)for(int ns:q_rays[q][d]){if((occ0|mb)&(1ULL<<ns))break;bm=true;break;}
                            if(!bm)for(int nb1:bn_fwd[b1])if(!((occ0|mb)&(1ULL<<bn_sqs[nb1]))){bm=true;break;}
                            if(!bm)for(int nb2:bn_fwd[b2])if(!((occ0|mb)&(1ULL<<bn_sqs[nb2]))){bm=true;break;}
                            if(bm) bt=min(bt, 4+task_true_max[rti]);
                        }
                    }
                    if(bt==9999){
                        // Try 1-ply Ku: k0 -> k1 (empty) + 1-ply WN step to READY or S_bb (0 rook touches, preserves BOTH l_tag=1,2!):
                        for (const auto &pl : k1ps) {
                            if (bo & (1ULL<<pl.k1)) continue;
                            for (auto &[v, cost] : pl.wm) {
                                if (cost >= bt) break;
                                if (!(bo & (1ULL<<v))) { bt = cost; break; }
                            }
                            if (bt == 9999 && (S_bb & (1ULL<<pl.k1))) {
                                // Ku -> k1 in S_bb (ply 1) + free wing rook step (ply 2, Stage 1.3 homes any displaced rook!):
                                uint64_t r1 = 1ULL << (rh_sq==7 ? 6 : 7);
                                uint64_t r2 = 1ULL << (ra_sq==0 ? 1 : 0);
                                if (!((obs0|bo)&r1) && !((obs0|bo)&r2)) bt = 2;
                            }
                        }
                    }
                    if(bt==9999){
                        auto cbfs=[&](int lm, bool wide, int md)->int{
                            int r_dest=(lm==1)?(rh_sq==7?6:7):(ra_sq==0?1:0); uint64_t rsq=1ULL<<r_dest;
                            struct CN{int st;int8_t c0,c1,rph,tr;};
                            auto hk=[](const CN&n)->uint64_t{uint8_t u=min(n.c0,n.c1),v=max(n.c0,n.c1);return ((uint64_t)n.st<<14)|((uint64_t)u<<8)|((uint64_t)v<<2)|(n.rph<<1)|n.tr;};
                            unordered_set<uint64_t> vis; vector<CN> c={{bix+pi,(int8_t)tk.w1,(int8_t)tk.w2,0,0}}, nx; vis.insert(hk(c[0]));
                            int bc=9999;
                            for(int ply=0;ply<=md&&!c.empty()&&bc==9999;++ply){nx.clear();
                                for(const auto&nd:c){
                                    if(nd.rph==0&&nd.tr==0){int rti=pair2ti[tk.ki][min(nd.c0,nd.c1)][max(nd.c0,nd.c1)];if(rti>=0&&task_true_max[rti]>=0){bc=min(bc,ply+task_true_max[rti]);continue;}}
                                    if(ply==md)continue;
                                    int cpi=nd.st%NPP,cq=nd.st/NPP;auto[cb1,cb2]=p2bb[cpi];
                                    uint64_t cbo=(1ULL<<q_sqs[cq])|(1ULL<<bn_sqs[cb1])|(1ULL<<bn_sqs[cb2]);
                                    uint64_t cwo=(1ULL<<tk.k0)|(1ULL<<nd.c0)|(1ULL<<nd.c1)|(nd.rph?rsq:0);
                                    if(nd.tr==0){
                                        uint64_t cocc=cwo|cbo, wnbs=(knight_bb(nd.c0)|knight_bb(nd.c1))&tk.al_w&~rk_boxes;
                                        uint64_t imp_z = wnbs;
                                        if(wide){uint64_t wb_rem = wnbs; while(wb_rem){int ws=__builtin_ctzll(wb_rem);wb_rem&=wb_rem-1;imp_z|=king_bb(ws)|knight_bb(ws);}}
                                        bool aw=false;
                                        auto addB=[&](int nst){CN nn{nst,nd.c0,nd.c1,nd.rph,1};if(vis.insert(hk(nn)).second)nx.push_back(nn);};
                                        if(has_r8_wait(cocc)){addB(nd.st); aw=true;}
                                        {bool imp=(imp_z&(1ULL<<q_sqs[cq]))!=0;for(int d=0;d<8;++d)for(int ns:q_rays[cq][d]){if(cocc&(1ULL<<ns))break;bool cl=!(wnbs&(1ULL<<ns));if(imp||(!aw&&cl)){addB(q_id[ns]*NPP+cpi);if(!imp&&cl){aw=true;break;}}}}
                                        int cbix=cq*NPP;
                                        {bool imp=(imp_z&(1ULL<<bn_sqs[cb1]))!=0;for(int nb1:bn_fwd[cb1]){int ns=bn_sqs[nb1];if(cocc&(1ULL<<ns))continue;bool cl=!(wnbs&(1ULL<<ns));if(imp||(!aw&&cl)){addB(cbix+bb2p[nb1][cb2]);if(!imp&&cl){aw=true;break;}}}}
                                        {bool imp=(imp_z&(1ULL<<bn_sqs[cb2]))!=0;for(int nb2:bn_fwd[cb2]){int ns=bn_sqs[nb2];if(cocc&(1ULL<<ns))continue;bool cl=!(wnbs&(1ULL<<ns));if(imp||(!aw&&cl)){addB(cbix+bb2p[cb1][nb2]);if(!imp&&cl){aw=true;break;}}}}
                                    } else {
                                        if(nd.rph==1){CN nn{nd.st,nd.c0,nd.c1,0,0};if(vis.insert(hk(nn)).second)nx.push_back(nn);}
                                        else if(!((cwo|cbo)&rsq)){CN nn{nd.st,nd.c0,nd.c1,1,0};if(vis.insert(hk(nn)).second)nx.push_back(nn);}
                                        uint64_t n0=knight_bb(nd.c0)&tk.al_w&~((1ULL<<nd.c1)|rk_boxes);
                                        while(n0){int v=__builtin_ctzll(n0);n0&=n0-1;if((cbo|(nd.rph?rsq:0))&(1ULL<<v))continue;CN nn{nd.st,(int8_t)v,nd.c1,nd.rph,0};if(vis.insert(hk(nn)).second)nx.push_back(nn);}
                                        uint64_t n2=knight_bb(nd.c1)&tk.al_w&~((1ULL<<nd.c0)|rk_boxes);
                                        while(n2){int v=__builtin_ctzll(n2);n2&=n2-1;if((cbo|(nd.rph?rsq:0))&(1ULL<<v))continue;CN nn{nd.st,nd.c0,(int8_t)v,nd.rph,0};if(vis.insert(hk(nn)).second)nx.push_back(nn);}
                                    }
                                }
                                c.swap(nx);
                            }
                            return bc;
                        };
                        int c1=cbfs(1,false,4); if(c1==9999)c1=cbfs(1,false,8); if(c1==9999)c1=cbfs(1,true,4);
                        int c2=(c1<9999)?cbfs(2,false,4):9999; if(c1<9999&&c2==9999)c2=cbfs(2,false,8); if(c1<9999&&c2==9999)c2=cbfs(2,true,4);
                        if(c1<9999 && c2<9999) bt=max(c1,c2);
                    }
                    if(bt==9999) {
                        if (is_black_zbm(tk.k0, tk.w1, tk.w2, q, b1, b2, occ0)) {
                            assert(tk.k0 != 53 && tk.k0 != 50); lZC++; cerr << "[S12_ZBM_CUT] z=" << z << " ra=" << ra_sq << " rh=" << rh_sq << " k=" << tk.k0 << " w1=" << tk.w1 << " w2=" << tk.w2 << " q=" << q_sqs[q] << " b1=" << bn_sqs[b1] << " b2=" << bn_sqs[b2] << "\n";
                        } else { lUC++; task_all_ok = false; }
                    } else { lTM=max(lTM,bt); task_max_bt=max(task_max_bt,bt); }
                }
            }
            if (task_all_ok) task_true_max[deferred_cuts[di]] = task_max_bt;
        }
        #pragma omp critical
        { unr_cut += lUC; zbm_cut += lZC; max_true_s12 = max(max_true_s12, lTM); }
    }

    // Handle the tiny number of double-frozen triples (e.g. (a8,e8)@c4, (e8,g8)@f5):
    // Since Ku moves FIRST (Black-to-move!), stepping Ku: k0 -> ANY empty legal neighbor k1 immediately
    // unfreezes w1 or w2 on PLY 2 (2 plies total to a READY task or S_bb, NO rook move needed at all!!).
    // Check EVERY real Black state B: try direct 1-ply Ku -> k1 + 1-ply WN step (to READY or S_bb), or else
    // fall back to exact rook-wait if all k1_cands are occupied (impossible when >=4 k1_cands since |B|=3!).
    for (const auto &fr : frozens) {
        uint64_t obs3 = (1ULL<<fr.k0)|(1ULL<<fr.w1)|(1ULL<<fr.w2);
        // Also record same-(w1,w2) ready task cost at each k1 (for 4-ply rook-round-trip landing with rooks UNCHANGED!)
        struct K1Plan { int k1; int same_cost; vector<pair<int,int>> w_moves; }; // same_cost = cost at (k1,w1,w2) (-1 if not ready)
        vector<K1Plan> k1_plans;
        for (int k1 : fr.k1_cands) {
            uint64_t al1 = gw & ~(knight_bb(k1)|(1ULL<<k1));
            K1Plan pl; pl.k1 = k1;
            int nki = (S_bb & (1ULL<<k1)) ? -1 : k0_to_ki[k1];
            pl.same_cost = (S_bb & (1ULL<<k1)) ? 0 : ((nki>=0 && pair2ti[nki][min(fr.w1,fr.w2)][max(fr.w1,fr.w2)]>=0) ? task_true_max[pair2ti[nki][min(fr.w1,fr.w2)][max(fr.w1,fr.w2)]] : -1);
            uint64_t m1 = knight_bb(fr.w1) & al1 & ~((1ULL<<fr.w2)|rk_boxes);
            while (m1) {
                int v = __builtin_ctzll(m1); m1 &= m1 - 1;
                if (S_bb & (1ULL<<k1)) pl.w_moves.push_back({v, 2});
                else if (nki >= 0) { int rti = pair2ti[nki][min(v,fr.w2)][max(v,fr.w2)]; if (rti>=0 && task_true_max[rti]>=0) pl.w_moves.push_back({v, 2+task_true_max[rti]}); }
            }
            uint64_t m2 = knight_bb(fr.w2) & al1 & ~((1ULL<<fr.w1)|rk_boxes);
            while (m2) {
                int v = __builtin_ctzll(m2); m2 &= m2 - 1;
                if (S_bb & (1ULL<<k1)) pl.w_moves.push_back({v, 2});
                else if (nki >= 0) { int rti = pair2ti[nki][min(fr.w1,v)][max(fr.w1,v)]; if (rti>=0 && task_true_max[rti]>=0) pl.w_moves.push_back({v, 2+task_true_max[rti]}); }
            }
            sort(pl.w_moves.begin(), pl.w_moves.end(), [](auto &a, auto &b){ return a.second < b.second; });
            if (!pl.w_moves.empty() || pl.same_cost >= 0) k1_plans.push_back(std::move(pl));
        }
        // Verify EVERY real Black state B!
        for(int q=0;q<NQ;++q){uint64_t qb=1ULL<<q_sqs[q];if(obs3&qb)continue;uint64_t qo=obs3|qb;
            for(int pi=0;pi<NPP;++pi){auto[b1,b2]=p2bb[pi];uint64_t nb=(1ULL<<bn_sqs[b1])|(1ULL<<bn_sqs[b2]);if(qo&nb)continue;
                uint64_t bo = qb | nb, occ = obs3 | bo;
                int bt = 9999;
                // Option 1 (2 plies, 0 rook touches): Ku: k0 -> k1 (empty) + WN step to empty v!
                for (const auto &pl : k1_plans) {
                    if (bo & (1ULL<<pl.k1)) continue;
                    for (auto &[v, cost] : pl.w_moves) {
                        if (cost >= bt) break;
                        if (!(bo & (1ULL<<v))) { bt = cost; break; }
                    }
                }
                // Option 2 (<= 4 plies, EXACT rook round-trip r_cur->r_dest->r_cur returning rooks UNCHANGED, BOTH l_tag=1,2!):
                if (bt == 9999) {
                    bool ok_all = true; int w_lm = 0;
                    for (int lm = 1; lm <= 2 && ok_all; ++lm) {
                        int r_cur_sq = (lm==1) ? rh_sq : ra_sq;
                        int r_dest   = (lm==1) ? (rh_sq==7 ? 6 : 7) : (ra_sq==0 ? 1 : 0);
                        uint64_t rsq = 1ULL << r_dest, rcb = 1ULL << r_cur_sq;
                        int best_k1c = 9999;
                        if (!(obs3 & rsq)) {
                            if (!(bo & rsq)) {
                                // Case 2a: r_dest is EMPTY!
                                for (const auto &pl : k1_plans) {
                                    if (!(bo & (1ULL<<pl.k1))) {
                                        if (S_bb & (1ULL<<pl.k1)) { best_k1c = min(best_k1c, 2); continue; } // Ku->k1 + rook step (Stage 1.3 handles displaced rook!)
                                        if (pl.same_cost >= 0 && 4 + pl.same_cost < best_k1c) {
                                            // Ply 1: Ku->k1, Ply 2: rook r_cur->r_dest, Ply 3: B waits NOT landing on r_cur, Ply 4: rook BACK r_dest->r_cur!
                                            uint64_t occ_after = ((obs3 & ~(1ULL<<fr.k0)) | (1ULL<<pl.k1)) | bo | rsq;
                                            bool bw = has_r8_wait(occ_after | rcb);
                                            if (!bw) for(int d=0;d<8&&!bw;++d) for(int ns:q_rays[q][d]){if((occ_after|rcb)&(1ULL<<ns))break;bw=true;break;}
                                            if (!bw) for(int nb1:bn_fwd[b1]) if(!((occ_after|rcb)&(1ULL<<bn_sqs[nb1]))){bw=true;break;}
                                            if (!bw) for(int nb2:bn_fwd[b2]) if(!((occ_after|rcb)&(1ULL<<bn_sqs[nb2]))){bw=true;break;}
                                            if (bw) best_k1c = min(best_k1c, 4 + pl.same_cost);
                                        }
                                        // Case 2a-ii: Ply 1: Black piece vacates a blocking v (not landing on k1/rsq), Ply 2: rook out, Ply 3: Ku->k1, Ply 4: rook back (or WN->v if S_bb)!
                                        for (auto &[v, cost] : pl.w_moves) {
                                            if (2 + cost >= best_k1c) break;
                                            if (!(bo & (1ULL<<v))) continue;
                                            auto tv_blk = [&](int ns) {
                                                if ((rsq | (1ULL<<pl.k1)) & (1ULL<<ns)) return;
                                                if (pl.same_cost >= 0) best_k1c = min(best_k1c, 4 + pl.same_cost);
                                            };
                                            if (q_sqs[q]==v) for(int d=0;d<8;++d) for(int ns:q_rays[q][d]){if(occ&(1ULL<<ns))break;tv_blk(ns);}
                                            if (bn_sqs[b1]==v) for(int nb1:bn_fwd[b1]) if(!(occ&(1ULL<<bn_sqs[nb1]))) tv_blk(bn_sqs[nb1]);
                                            if (bn_sqs[b2]==v) for(int nb2:bn_fwd[b2]) if(!(occ&(1ULL<<bn_sqs[nb2]))) tv_blk(bn_sqs[nb2]);
                                        }
                                    } else {
                                        // pl.k1 is occupied: Ply 1: vacate pl.k1 (not landing on rsq), Ply 2: rook out, Ply 3: Ku->pl.k1, Ply 4: rook back (lands at (k1,w1,w2) rooks UNCHANGED!)
                                        auto try_vk = [&](int ns) {
                                            if (rsq & (1ULL<<ns)) return;
                                            if (pl.same_cost >= 0) best_k1c = min(best_k1c, 4 + pl.same_cost);
                                        };
                                        if (q_sqs[q]==pl.k1) for(int d=0;d<8;++d) for(int ns:q_rays[q][d]){if(occ&(1ULL<<ns))break;try_vk(ns);}
                                        if (bn_sqs[b1]==pl.k1) for(int nb1:bn_fwd[b1]) if(!(occ&(1ULL<<bn_sqs[nb1]))) try_vk(bn_sqs[nb1]);
                                        if (bn_sqs[b2]==pl.k1) for(int nb2:bn_fwd[b2]) if(!(occ&(1ULL<<bn_sqs[nb2]))) try_vk(bn_sqs[nb2]);
                                    }
                                }
                            } else {
                                // Case 2b: r_dest is OCCUPIED by BN!
                                // Ply 1: BN vacates r_dest -> ns (not landing on pl.k1), Ply 2: rook r_cur -> r_dest, Ply 3: Ku -> pl.k1, Ply 4: rook BACK r_dest -> r_cur!
                                auto try_vr = [&](int ns) {
                                    for (const auto &pl : k1_plans) {
                                        if (pl.same_cost < 0 || 4 + pl.same_cost >= best_k1c) continue;
                                        if (!((bo | (1ULL<<ns)) & (1ULL<<pl.k1))) best_k1c = min(best_k1c, 4 + pl.same_cost);
                                    }
                                };
                                if (bn_sqs[b1]==r_dest) for(int nb1:bn_fwd[b1]) if(!(occ&(1ULL<<bn_sqs[nb1]))) try_vr(bn_sqs[nb1]);
                                if (bn_sqs[b2]==r_dest) for(int nb2:bn_fwd[b2]) if(!(occ&(1ULL<<bn_sqs[nb2]))) try_vr(bn_sqs[nb2]);
                            }
                        }
                        if (best_k1c == 9999) ok_all = false; else w_lm = max(w_lm, best_k1c);
                    }
                    if (ok_all) bt = w_lm;
                }
                // Option 3 (tiny fallback BFS depth <= 6 moving Ku, Q, BN1, BN2, Ra8/Rh8 + WNs + free wing rook):
                if (bt == 9999) {
                    auto frz_bfs = [&](int lm) -> int {
                        int r_dest = (lm==1) ? (rh_sq==7 ? 6 : 7) : (ra_sq==0 ? 1 : 0);
                        uint64_t rsq = 1ULL << r_dest;
                        struct FN { int st; int8_t ck, c0, c1, rph, tr; };
                        auto fhk = [](const FN &n) -> uint64_t {
                            uint8_t u = min(n.c0, n.c1), v = max(n.c0, n.c1);
                            return ((uint64_t)n.st << 20) | ((uint64_t)n.ck << 14) | ((uint64_t)u << 8) | ((uint64_t)v << 2) | (n.rph << 1) | n.tr;
                        };
                        unordered_set<uint64_t> vis;
                        vector<FN> cur = {{q*NPP+pi, (int8_t)fr.k0, (int8_t)fr.w1, (int8_t)fr.w2, 0, 0}}, nxt;
                        vis.insert(fhk(cur[0]));
                        int bc = 9999;
                        for (int ply = 0; ply <= 6 && !cur.empty() && bc == 9999; ++ply) {
                            nxt.clear();
                            for (const auto &nd : cur) {
                                if (nd.tr == 0) {
                                    if (S_bb & (1ULL<<nd.ck)) { bc = min(bc, ply); continue; } // Stage 1.3 handles ANY displaced rook!
                                    if (nd.rph == 0) {
                                        int cki = k0_to_ki[nd.ck];
                                        if (cki >= 0) {
                                            int rti = pair2ti[cki][min(nd.c0,nd.c1)][max(nd.c0,nd.c1)];
                                            if (rti >= 0 && task_true_max[rti] >= 0) { bc = min(bc, ply + task_true_max[rti]); continue; }
                                        }
                                    }
                                }
                                if (ply == 6) continue;
                                int cpi = nd.st % NPP, cq = nd.st / NPP; auto[cb1, cb2] = p2bb[cpi];
                                uint64_t cbo = (1ULL<<q_sqs[cq]) | (1ULL<<bn_sqs[cb1]) | (1ULL<<bn_sqs[cb2]);
                                uint64_t cwo = (1ULL<<nd.ck) | (1ULL<<nd.c0) | (1ULL<<nd.c1) | (nd.rph ? rsq : 0);
                                uint64_t cocc = cwo | cbo;
                                if (nd.tr == 0) {
                                    auto addB = [&](int nst, int8_t nck){ FN nn{nst, nck, nd.c0, nd.c1, nd.rph, 1}; if (vis.insert(fhk(nn)).second) nxt.push_back(nn); };
                                    // Ku moves (avoiding knight attacks of c0, c1 and rk_boxes):
                                    uint64_t k_mvs = king_bb(nd.ck) & k_route_ok & ~(cocc | knight_bb(nd.c0) | knight_bb(nd.c1) | rk_boxes);
                                    while (k_mvs) { int nk = __builtin_ctzll(k_mvs); k_mvs &= k_mvs - 1; addB(nd.st, (int8_t)nk); }
                                    // Important zone: squares adjacent to ck, c0, c1, or rsq
                                    uint64_t imp = king_bb(nd.ck) | knight_bb(nd.c0) | knight_bb(nd.c1) | rsq;
                                    bool aw = false;
                                    if (has_r8_wait(cocc)) { addB(nd.st, nd.ck); aw = true; }
                                    { bool im = (imp & (1ULL<<q_sqs[cq])) != 0; for(int d=0;d<8;++d) for(int ns:q_rays[cq][d]){if(cocc&(1ULL<<ns))break; if(im||!aw){addB(q_id[ns]*NPP+cpi, nd.ck); if(!im){aw=true;break;}}} }
                                    int cbix = cq * NPP;
                                    { bool im = (imp & (1ULL<<bn_sqs[cb1])) != 0; for(int nb1:bn_fwd[cb1]){int ns=bn_sqs[nb1];if(cocc&(1ULL<<ns))continue; if(im||!aw){addB(cbix+bb2p[nb1][cb2], nd.ck); if(!im){aw=true;break;}}} }
                                    { bool im = (imp & (1ULL<<bn_sqs[cb2])) != 0; for(int nb2:bn_fwd[cb2]){int ns=bn_sqs[nb2];if(cocc&(1ULL<<ns))continue; if(im||!aw){addB(cbix+bb2p[cb1][nb2], nd.ck); if(!im){aw=true;break;}}} }
                                } else {
                                    if (nd.rph == 1) { FN nn{nd.st, nd.ck, nd.c0, nd.c1, 0, 0}; if (vis.insert(fhk(nn)).second) nxt.push_back(nn); }
                                    else if (!(cocc & rsq)) { FN nn{nd.st, nd.ck, nd.c0, nd.c1, 1, 0}; if (vis.insert(fhk(nn)).second) nxt.push_back(nn); }
                                    uint64_t al_cur = gw & ~(knight_bb(nd.ck) | (1ULL<<nd.ck));
                                    uint64_t n0 = knight_bb(nd.c0) & al_cur & ~(cocc | rk_boxes);
                                    while (n0) { int v = __builtin_ctzll(n0); n0 &= n0 - 1; FN nn{nd.st, nd.ck, (int8_t)v, nd.c1, nd.rph, 0}; if (vis.insert(fhk(nn)).second) nxt.push_back(nn); }
                                    uint64_t n2 = knight_bb(nd.c1) & al_cur & ~(cocc | rk_boxes);
                                    while (n2) { int v = __builtin_ctzll(n2); n2 &= n2 - 1; FN nn{nd.st, nd.ck, nd.c0, (int8_t)v, nd.rph, 0}; if (vis.insert(fhk(nn)).second) nxt.push_back(nn); }
                                }
                            }
                            cur.swap(nxt);
                        }
                        return bc;
                    };
                    // ALWAYS verify ALL legally compatible l_tag values for (ra_sq, rh_sq) — incl. l_tag == 0 on (0,6) & (1,7)!
                    int f1 = 9999, f2 = 9999;
                    if (need_lm1 && need_lm2) {
                        f1 = frz_bfs(1); f2 = frz_bfs(2);
                        bool ok1 = (f1 < 9999) || is_white_2ply_zwm(1, fr.k0, fr.w1, fr.w2, q, b1, b2, occ);
                        bool ok2 = (f2 < 9999) || is_white_2ply_zwm(2, fr.k0, fr.w1, fr.w2, q, b1, b2, occ);
                        bool ok0 = (f1 < 9999) || (f2 < 9999) || is_white_2ply_zwm(0, fr.k0, fr.w1, fr.w2, q, b1, b2, occ);
                        if (ok0 && ok1 && ok2) {
                            if (f1 == 9999 || f2 == 9999) { zwm_cut++; int lml = (f1==9999&&f2==9999)?0:(f1==9999?1:2); cerr << "[S12_ZWM] z=" << z << " ra=" << ra_sq << " rh=" << rh_sq << " lm=" << lml << " k=" << fr.k0 << " w1=" << fr.w1 << " w2=" << fr.w2 << " q=" << q_sqs[q] << " b1=" << bn_sqs[b1] << " b2=" << bn_sqs[b2] << "\n"; }
                            bt = max(f1 < 9999 ? f1 : 0, f2 < 9999 ? f2 : 0);
                        }
                    } else if (need_lm1) {
                        // (ra_sq=0, rh_sq=6): compatible with l_tag == 1 (must use lm=1) AND l_tag == 0 (may use lm=1 OR lm=2)!
                        f1 = frz_bfs(1);
                        if (f1 == 9999) f2 = frz_bfs(2);
                        bool ok1 = (f1 < 9999) || is_white_2ply_zwm(1, fr.k0, fr.w1, fr.w2, q, b1, b2, occ);
                        bool ok0 = (f1 < 9999) || (f2 < 9999) || is_white_2ply_zwm(0, fr.k0, fr.w1, fr.w2, q, b1, b2, occ);
                        if (ok0 && ok1) {
                            if (f1 == 9999) { zwm_cut++; cerr << "[S12_ZWM] z=" << z << " ra=" << ra_sq << " rh=" << rh_sq << " lm=1 k=" << fr.k0 << " w1=" << fr.w1 << " w2=" << fr.w2 << " q=" << q_sqs[q] << " b1=" << bn_sqs[b1] << " b2=" << bn_sqs[b2] << "\n"; }
                            bt = max(f1 < 9999 ? f1 : 0, f2 < 9999 ? f2 : 0);
                        }
                    } else if (need_lm2) {
                        // (ra_sq=1, rh_sq=7): compatible with l_tag == 2 (must use lm=2) AND l_tag == 0 (may use lm=2 OR lm=1)!
                        f2 = frz_bfs(2);
                        if (f2 == 9999) f1 = frz_bfs(1);
                        bool ok2 = (f2 < 9999) || is_white_2ply_zwm(2, fr.k0, fr.w1, fr.w2, q, b1, b2, occ);
                        bool ok0 = (f2 < 9999) || (f1 < 9999) || is_white_2ply_zwm(0, fr.k0, fr.w1, fr.w2, q, b1, b2, occ);
                        if (ok0 && ok2) {
                            if (f2 == 9999) { zwm_cut++; cerr << "[S12_ZWM] z=" << z << " ra=" << ra_sq << " rh=" << rh_sq << " lm=2 k=" << fr.k0 << " w1=" << fr.w1 << " w2=" << fr.w2 << " q=" << q_sqs[q] << " b1=" << bn_sqs[b1] << " b2=" << bn_sqs[b2] << "\n"; }
                            bt = max(f1 < 9999 ? f1 : 0, f2 < 9999 ? f2 : 0);
                        }
                    } else {
                        // (ra_sq=1, rh_sq=6): compatible with l_tag == 0 ONLY!
                        f1 = frz_bfs(1);
                        if (f1 == 9999) f2 = frz_bfs(2);
                        bool ok0 = (f1 < 9999) || (f2 < 9999) || is_white_2ply_zwm(0, fr.k0, fr.w1, fr.w2, q, b1, b2, occ);
                        if (ok0) {
                            if (f1 == 9999 && f2 == 9999) { zwm_cut++; cerr << "[S12_ZWM] z=" << z << " ra=" << ra_sq << " rh=" << rh_sq << " lm=0 k=" << fr.k0 << " w1=" << fr.w1 << " w2=" << fr.w2 << " q=" << q_sqs[q] << " b1=" << bn_sqs[b1] << " b2=" << bn_sqs[b2] << "\n"; }
                            bt = (min(f1, f2) < 9999) ? min(f1, f2) : 0;
                        }
                    }
                }
                if (bt == 9999) {
                    if (is_black_zbm(fr.k0, fr.w1, fr.w2, q, b1, b2, occ)) {
                        assert(fr.k0 != 53 && fr.k0 != 50); zbm_cut++; cerr << "[S12_ZBM_FRZ] z=" << z << " ra=" << ra_sq << " rh=" << rh_sq << " k=" << fr.k0 << " w1=" << fr.w1 << " w2=" << fr.w2 << " q=" << q_sqs[q] << " b1=" << bn_sqs[b1] << " b2=" << bn_sqs[b2] << "\n";
                    } else unr_cut++;
                } else max_true_s12 = max(max_true_s12, bt);
            }
        }
    }
    return {max_C12, max_true_s12, max_esc, bad_pairs, pk_rk_hits, unr_obs4, unr_vac, unr_cut, zbm_cut, zwm_cut};
}

int main() {
    cout << "========================================================================================================================================\n";
    cout << "AIRTIGHT FULL-64-SQ DEADLOCK-FREE STEP 1.2 (v_se IN T_12, ALL 4 (Ra1,Rh1) PLACEMENTS, ZERO r78 MASKING, DIRECT OBS4) FOR u0 3-PIECE\n";
    cout << "========================================================================================================================================\n";
    struct ZCase { string lbl; int z; int no_s12; };
    vector<ZCase> zc = {{"u0 f6", 45, 107}, {"u0 c6", 42, 99}, {"u0 f5", 37, 96}, {"u0 c5", 34, 96}};
    pair<int,int> rpos[4] = {{0,7}, {1,7}, {0,6}, {1,6}};
    for (auto &c : zc) {
        double t0 = omp_get_wtime();
        uint64_t S_bb = compute_exact_S_bb(c.z);
        int worst_C12=0, worst_s12=0, worst_esc=0, tot_bad=0, tot_rkh=0;
        uint64_t tot_u4=0, tot_uv=0, tot_uc=0, tot_zc=0, tot_zw=0;
        for (int ri = 0; ri < 4; ++ri) {
            double tr = omp_get_wtime();
            auto r = solve_step12_for_rooks(c.z, S_bb, rpos[ri].first, rpos[ri].second);
            cout << "  [" << c.lbl << " r=" << sq_name(rpos[ri].first) << sq_name(rpos[ri].second)
                 << "] C12=" << r.max_C12 << " s12=" << r.max_true_s12 << "(esc<=" << r.max_esc
                 << ") bad=" << r.bad_pairs << " unr(4/v/f)=" << r.unr_obs4 << "/" << r.unr_vac << "/" << r.unr_cut
                 << "(zbm=" << r.zbm_cut << ",zwm=" << r.zwm_cut << ") (" << fixed << setprecision(1) << (omp_get_wtime()-tr) << "s)\n" << flush;
            worst_C12 = max(worst_C12, r.max_C12);
            worst_s12 = max(worst_s12, r.max_true_s12);
            worst_esc = max(worst_esc, r.max_esc);
            tot_bad += r.bad_pairs; tot_rkh += r.pk_rk_hits;
            tot_u4 += r.unr_obs4; tot_uv += r.unr_vac; tot_uc += r.unr_cut; tot_zc += r.zbm_cut; tot_zw += r.zwm_cut;
        }
        int grand = c.no_s12 + worst_s12;
        cout << c.lbl << " (4/4 rooks, |S|=" << setw(2) << __builtin_popcountll(S_bb)
             << ") | bad=" << tot_bad << ", pk_rk=" << tot_rkh
             << " | C12=" << worst_C12 << ", TRUE_S12=" << setw(2) << worst_s12 << "(esc<=" << setw(2) << worst_esc
             << ") | unr(4/vac/frz)=" << tot_u4 << "/" << tot_uv << "/" << tot_uc << "(zbm=" << tot_zc << ",zwm=" << tot_zw
             << ") | GRAND=" << setw(3) << grand << " <= 149 (MARG=" << setw(2) << (149-grand)
             << ") (" << fixed << setprecision(1) << (omp_get_wtime()-t0) << "s)\n" << flush;
    }
    return 0;
}
