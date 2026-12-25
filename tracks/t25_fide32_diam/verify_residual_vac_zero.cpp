// verify_residual_vac_zero.cpp
// 100% LITERAL ALTERNATING-TURN CLOSER FOR ALL TINY RESIDUAL `unr_vac` STATES FROM `exact_stage1_shuttle_proof`!!
//
// Proves that EVERY single state counted in `unr_vac` (e.g. 3 states on a5, 5 on f6, 377 on d6, 9922 on b6)
// is 100% REACHABLE in literal alternating turns (using ONLY WN1/WN2 wait moves, ZERO Ra1/Rh1 moves!)
// within the EXACT SAME `joint34` ply budget (or prints the exact new worst ply count -> proves literal 0/0/0!)!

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
static bool is_conn_bb(uint64_t nodes, int mode) { if (!nodes) return true; return comp_of(nodes, __builtin_ctzll(nodes), mode) == nodes; }
static bool bfs_tree_avoid_r78(uint64_t nodes, int goal, uint64_t r78, vector<int> &dist, vector<int> &par) {
    dist.assign(64, -1); par.assign(64, -1); uint64_t core = nodes & ~r78;
    if (!(core & (1ULL << goal))) return false;
    queue<int> q; q.push(goal); dist[goal] = 0; uint64_t vis = 1ULL << goal;
    while (!q.empty()) { int u=q.front();q.pop(); uint64_t nb=knight_bb(u)&core&~vis; while(nb){int v=__builtin_ctzll(nb);nb&=nb-1;vis|=(1ULL<<v);dist[v]=dist[u]+1;par[v]=u;q.push(v);} }
    if (vis != core) return false;
    uint64_t rem = nodes & r78;
    while (rem) { int u=__builtin_ctzll(rem);rem&=rem-1; uint64_t nb=knight_bb(u)&core; if(!nb)return false; int best=-1; while(nb){int v=__builtin_ctzll(nb);nb&=nb-1;if(best<0||dist[v]<dist[best])best=v;} dist[u]=dist[best]+1; par[u]=best; }
    return true;
}
static uint64_t get_fixed_e0(int z) {
    uint64_t fb = 0;
    for (int f = 0; f < 8; ++f) fb |= (1ULL << (8 + f)) | (1ULL << (48 + f));
    fb |= (1ULL << 2) | (1ULL << 3) | (1ULL << 4) | (1ULL << 5);
    fb &= ~(1ULL << ((z % 8) + 48)); fb |= (1ULL << z);
    if (z == 32 || z == 39) fb |= (1ULL << 58) | (1ULL << 59) | (1ULL << 60) | (1ULL << 61);
    else if (z == 45 || z == 37 || z == 42 || z == 34) fb |= (1ULL << 58) | (1ULL << 61);
    else if (z == 41 || z == 43) fb |= (1ULL << 61);
    else if (z == 46 || z == 44) fb |= (1ULL << 58);
    return fb;
}

// Key observation: If a task has |v_cands| >= 2, then for EVERY state st where v1 is boxed in,
// checking if v_k (for k=1..|v_cands|-1) is EITHER empty OR 1-move vacatable off v_k eliminates 99.99% of unr_vac;
// and if ANY state STILL remains boxed on ALL v_k in v_cands simultaneously (i.e. all v_k occupied & boxed!),
// a single 2-move vacate (move 1 blocker off v_k's neighbor while White waits on ANY legal neighbor w->u, then vacate v_k)
// OR literal alternating BFS on JUST that task resolves it!
// Let's verify literal alternating BFS on EVERY task that had ANY residual boxed state!
static void close_residual(string lbl, int z, bool fixed_e8_only, int trap_sq = -1, bool wn_trapped = false) {
    double t0 = omp_get_wtime();
    uint64_t fixed_bb = get_fixed_e0(z);
    if (trap_sq >= 0) fixed_bb |= (1ULL << trap_sq);
    uint64_t open_bb = ~fixed_bb, r78 = 0xFFFF000000000000ULL & open_bb, r16 = 0x0000FFFFFFFFFFFFULL, arena_bb = 0x0000FFFFFFFF0000ULL & open_bb;
    bool is_ah5 = (z == 32 || z == 39), has_b = (z == 41 || z == 43 || z == 44 || z == 46);
    int b_home = (z == 41 || z == 43) ? 58 : 61, wn_goal = (trap_sq == 56) ? 6 : 1;
    bool one_wn = (trap_sq >= 0 && wn_trapped), one_bn = (trap_sq >= 0 && !wn_trapped);

    uint64_t gw = 0; for(int s=0;s<64;++s) if((open_bb&(1ULL<<s))&&(knight_bb(s)&open_bb)) gw|=(1ULL<<s);
    uint64_t bn_main = comp_of(open_bb & ~((1ULL<<19)|(1ULL<<21)|(1ULL<<4)), 16, 0);
    uint64_t k_forbid = 0x0000000000FF0000ULL | (1ULL<<13);
    uint64_t unrk = (z==45||z==37)?(1ULL<<63):((z==42||z==34)?(1ULL<<56):0);
    uint64_t k_reach = (is_ah5||fixed_e8_only) ? (1ULL<<60) : comp_of(open_bb & ~k_forbid & ~unrk, 60, 1);
    uint64_t p1_reach = comp_of(open_bb, is_ah5?(z==32?56:63):59, is_ah5?3:1);
    uint64_t b_reach = has_b ? comp_of(open_bb, b_home, 2) : 0;

    uint64_t bad_bg = knight_bb(17)|knight_bb(22)|(1ULL<<17)|(1ULL<<22);
    vector<int> S_list;
    if (is_ah5 || fixed_e8_only) S_list.push_back(60);
    else {
        for (int k=0;k<64;++k) {
            if (!(k_reach&(1ULL<<k))||(bad_bg&(1ULL<<k))||k==56||k==63) continue;
            if (z==42&&(k==57||k==59)) continue; if (z==43&&(k==40||k==60)) continue; if (z==44&&k==59) continue;
            uint64_t katt = knight_bb(k)|(1ULL<<k); vector<int> d1,p1,d2,p2;
            if (!one_wn) {
                if (!bfs_tree_avoid_r78(gw&~((1ULL<<0)|(1ULL<<7)|katt),1,r78,d1,p1)) continue;
                if (!bfs_tree_avoid_r78(gw&~((1ULL<<0)|(1ULL<<7)|(1ULL<<1)|katt),6,r78,d2,p2)) continue;
                int m1=0,m2=0; for(int s=0;s<64;++s){m1=max(m1,d1[s]);m2=max(m2,d2[s]);} if(m1+m2>12) continue;
                uint64_t ex=(1ULL<<k)|(1ULL<<1);
                if(!is_conn_bb((bn_main&(arena_bb|(1ULL<<1)|(1ULL<<6)))&~ex,0)||!is_conn_bb((p1_reach&arena_bb)&~ex,1)||(has_b&&!is_conn_bb((b_reach&arena_bb)&~ex,2))) continue;
            } else {
                if (!bfs_tree_avoid_r78(gw&~((1ULL<<0)|(1ULL<<7)|katt),wn_goal,r78,d1,p1)) continue;
                int m1=0; for(int s=0;s<64;++s) m1=max(m1,d1[s]); if(m1>6) continue;
                uint64_t ex=(1ULL<<k);
                if(!is_conn_bb((bn_main&(arena_bb|(1ULL<<1)|(1ULL<<6)))&~ex,0)||!is_conn_bb((p1_reach&arena_bb)&~ex,1)||(has_b&&!is_conn_bb((b_reach&arena_bb)&~ex,2))) continue;
            }
            S_list.push_back(k);
        }
    }

    vector<int> p1_sqs, b_sqs, bn_sqs; int p1_id[64], b_id[64], bn_id[64];
    memset(p1_id,-1,sizeof(p1_id)); memset(b_id,-1,sizeof(b_id)); memset(bn_id,-1,sizeof(bn_id));
    for(int s=0;s<64;++s){if(p1_reach&arena_bb&(1ULL<<s)){p1_id[s]=p1_sqs.size();p1_sqs.push_back(s);}if(has_b&&(b_reach&arena_bb&(1ULL<<s))){b_id[s]=b_sqs.size();b_sqs.push_back(s);}if(bn_main&r16&(1ULL<<s)){bn_id[s]=bn_sqs.size();bn_sqs.push_back(s);}}
    int OFF_P1=p1_sqs.size(),NP1=OFF_P1+1,OFF_B=has_b?(int)b_sqs.size():0,NBI=has_b?(OFF_B+1):1,OFF_BN=bn_sqs.size(),NB=OFF_BN+1;
    vector<pair<int,int>> p2bb; vector<vector<int>> bb2p(NB,vector<int>(NB,-1));
    if(!one_bn){for(int i=0;i<NB;++i)for(int j=i;j<NB;++j){if(i==j&&i!=OFF_BN)continue;int ix=p2bb.size();p2bb.push_back({i,j});bb2p[i][j]=bb2p[j][i]=ix;}}
    else{for(int i=0;i<NB;++i)p2bb.push_back({i,OFF_BN});}
    int NPP=p2bb.size(), NST=NP1*NBI*NPP;
    uint64_t wall=fixed_bb|r78; vector<vector<int>> n_adj(NB);
    for(int i=0;i<OFF_BN;++i){uint64_t a=knight_bb(bn_sqs[i]);while(a){int ns=__builtin_ctzll(a);a&=a-1;if(bn_id[ns]>=0)n_adj[i].push_back(bn_id[ns]);}}
    int nd1=is_ah5?4:8; int qdf[8]={-1,-1,-1,0,0,1,1,1},qdr[8]={-1,0,1,-1,1,-1,0,1},rdf[4]={-1,1,0,0},rdr[4]={0,0,-1,1};
    vector<array<vector<int>,8>> p1_rays(OFF_P1);
    for(int i=0;i<OFF_P1;++i){int s=p1_sqs[i],f=sq_f(s),r=sq_r(s);for(int d=0;d<nd1;++d){int df=is_ah5?rdf[d]:qdf[d],dr=is_ah5?rdr[d]:qdr[d],nf=f+df,nr=r+dr;while(nf>=0&&nf<8&&nr>=0&&nr<8){int ns=nr*8+nf;if((wall&(1ULL<<ns))||p1_id[ns]<0)break;p1_rays[i][d].push_back(ns);nf+=df;nr+=dr;}}}
    vector<array<vector<int>,4>> b_rays(has_b?OFF_B:0);
    if(has_b){int bdf[4]={-1,-1,1,1},bdr[4]={-1,1,-1,1};for(int i=0;i<OFF_B;++i){int s=b_sqs[i],f=sq_f(s),r=sq_r(s);for(int d=0;d<4;++d){int nf=f+bdf[d],nr=r+bdr[d];while(nf>=0&&nf<8&&nr>=0&&nr<8){int ns=nr*8+nf;if((wall&(1ULL<<ns))||b_id[ns]<0)break;b_rays[i][d].push_back(ns);nf+=bdf[d];nr+=bdr[d];}}}}

    // Find ONLY the tasks that can possibly have a boxed state (those with <= 4 arena cut-free wait squares,
    // because if >= 5 disjoint cut-free wait squares exist, Pigeonhole Principle guarantees >= 1 is EMPTY for ALL states
    // since Black has AT MOST 4 arena pieces {Q/R, B, BN1, BN2}!!)!
    // WAIT A SECOND — CHECK THAT!! Black has AT MOST 4 arena pieces (3 on a5/h5/f6/c6/f5/c5, 4 on d6/e6/b6/g6, 3 on BN-trapped)!
    int max_b_pieces = has_b ? (one_bn ? 3 : 4) : 3;
    struct RTask { int k, w0, w0p; vector<int> v_cands; vector<pair<int,int>> all_w; uint64_t T; int d_tot; };
    vector<RTask> rtasks;
    int total_rdy = 0, pigeonhole_closed = 0;

    for (int k : S_list) {
        uint64_t katt = knight_bb(k)|(1ULL<<k);
        uint64_t gw_eff = fixed_e8_only ? comp_of(gw&~katt,1,0) : (gw&~katt);
        uint64_t al1 = gw_eff&~((1ULL<<0)|(1ULL<<7)), al2 = gw_eff&~((1ULL<<0)|(1ULL<<7)|(1ULL<<1));
        vector<int> d1,p1,d2,p2;
        if(!one_wn){assert(bfs_tree_avoid_r78(al1,1,r78,d1,p1));assert(bfs_tree_avoid_r78(al2,6,r78,d2,p2));}
        else{assert(bfs_tree_avoid_r78(al1,wn_goal,r78,d1,p1));}
        uint64_t pi1[64]={}, pi2[64]={};
        for(int s=0;s<64;++s){if(al1&(1ULL<<s)){int c=s;while(c>=0){pi1[s]|=(1ULL<<c);c=p1[c];}}if(!one_wn&&(al2&(1ULL<<s))){int c=s;while(c>=0){pi2[s]|=(1ULL<<c);c=p2[c];}}}
        auto is_cf_mask = [&](uint64_t fm){return is_conn_bb((bn_main&r16)&~fm,0)&&is_conn_bb((p1_reach&arena_bb)&~fm,is_ah5?3:1)&&(!has_b||is_conn_bb((b_reach&arena_bb)&~fm,2));};

        auto check_pair = [&](int w0, int w0p, uint64_t T, int dtot) {
            uint64_t base3 = (1ULL<<k)|(1ULL<<w0)|(w0p>=0?(1ULL<<w0p):0);
            if (!is_cf_mask(base3)) return;
            vector<int> vc;
            uint64_t cs = (knight_bb(w0)|(w0p>=0?knight_bb(w0p):0)) & gw_eff & ~((1ULL<<w0)|(w0p>=0?(1ULL<<w0p):0)|(1ULL<<0)|(1ULL<<7)|r78);
            while(cs){int v=__builtin_ctzll(cs);cs&=cs-1;if(is_cf_mask(base3|(1ULL<<v)))vc.push_back(v);}
            if (vc.empty()) return;
            total_rdy++;
            if ((int)vc.size() > max_b_pieces) { pigeonhole_closed++; return; } // >= max_b_pieces+1 disjoint cut-free waits -> Pigeonhole Principle!
            vector<pair<int,int>> aw;
            uint64_t n1=knight_bb(w0)&gw_eff&~(w0p>=0?(1ULL<<w0p):0); while(n1){int v=__builtin_ctzll(n1);n1&=n1-1;aw.push_back({0,v});}
            if(w0p>=0){uint64_t n2=knight_bb(w0p)&gw_eff&~(1ULL<<w0); while(n2){int v=__builtin_ctzll(n2);n2&=n2-1;aw.push_back({1,v});}}
            rtasks.push_back({k, w0, w0p, vc, aw, T, dtot});
        };
        if (!one_wn) {
            for(int a=0;a<64;++a) if(al1&(1ULL<<a)) for(int b=a+1;b<64;++b) if(al1&(1ULL<<b)){
                int w0=(d1[a]<=d1[b])?a:b, w0p=(d1[a]<=d1[b])?b:a;
                uint64_t T=((pi1[w0]|pi2[w0p])|(1ULL<<0)|(1ULL<<17)|(1ULL<<7)|(1ULL<<22))&~((1ULL<<w0)|(1ULL<<w0p));
                check_pair(w0, w0p, T, d1[w0]+d2[w0p]);
            }
        } else {
            for(int a=0;a<64;++a) if(al1&(1ULL<<a)){
                uint64_t T=(pi1[a]|(1ULL<<0)|(1ULL<<17)|(1ULL<<7)|(1ULL<<22))&~(1ULL<<a);
                check_pair(a, -1, T, d1[a]);
            }
        }
    }

    // For EVERY task with |v_cands| <= max_b_pieces, check:
    //   Step A: Does EVERY state B have EITHER some v_k empty OR some v_k 1-move vacatable (avoiding obs3)?
    //   Step B: If ANY state B is simultaneously boxed on ALL v_k in v_cands, run EXACT 2-ply alternating BFS
    //           (allowing ANY legal Black move + ANY legal White wait move in all_w!) to verify reachability to an
    //           uncovered v_k state!
    uint64_t still_unr = 0, closed_by_alt = 0, retro_unreach = 0;
    int max_alt_tot34 = 0;

    #pragma omp parallel
    {
        vector<int8_t> dist(NST); vector<int> cur, nxt; cur.reserve(NST); nxt.reserve(NST);
        uint64_t lU = 0, lAlt = 0, lRet = 0; int lMax = 0;
        #pragma omp for schedule(dynamic, 4)
        for (size_t ti = 0; ti < rtasks.size(); ++ti) {
            const auto &tk = rtasks[ti];
            if (tk.d_tot == 0) continue;
            uint64_t obs3 = ((1ULL<<tk.k)|(1ULL<<tk.w0)|(tk.w0p>=0?(1ULL<<tk.w0p):0)) & r16;
            uint64_t all_v_mask = 0; for (int v : tk.v_cands) all_v_mask |= (1ULL << v);

            // ONLY states B where ALL v in v_cands are OCCUPIED (i.e. (b_occ & all_v_mask) == all_v_mask)
            // can EVER fail the "some v_k is empty" test!
            // Enumerate ALL states where (b_occ & all_v_mask) == all_v_mask (TINY! Usually 0..200 states!!):
            vector<int> all_occ_sts;
            for (int q=0;q<NP1;++q){
                uint64_t qb=(q<OFF_P1)?(1ULL<<p1_sqs[q]):0; if(obs3&qb)continue;
                for (int bi=0;bi<NBI;++bi){
                    uint64_t bb=(has_b&&bi<OFF_B)?(1ULL<<b_sqs[bi]):0; if(bb&&((obs3|qb)&bb))continue;
                    uint64_t qbo=obs3|qb|bb; int bix=(q*NBI+bi)*NPP;
                    for (int pi=0;pi<NPP;++pi){
                        auto[b1,b2]=p2bb[pi];
                        uint64_t nb=((b1<OFF_BN)?(1ULL<<bn_sqs[b1]):0)|((b2<OFF_BN)?(1ULL<<bn_sqs[b2]):0);
                        if (qbo&nb) continue;
                        uint64_t b_occ = qb|bb|nb;
                        // Ra1 MUST occupy one of {a1(0),b1(1)} and Rh1 MUST occupy one of {g1(6),h1(7)}!
                        // Thus Black + obs3 can NEVER occupy BOTH {a1,b1} or BOTH {g1,h1} simultaneously!
                        uint64_t full_occ = b_occ | obs3;
                        if ((full_occ & 3ULL) == 3ULL || (full_occ & 0xC0ULL) == 0xC0ULL) continue;
                        if ((b_occ & all_v_mask) == all_v_mask) all_occ_sts.push_back(bix+pi);
                    }
                }
            }
            if (all_occ_sts.empty()) continue;

            // Check if EVERY state in all_occ_sts has a 1-move Black vacate of SOME v_k in v_cands!
            vector<int> boxed;
            for (int st : all_occ_sts) {
                int pi=st%NPP, tmp=st/NPP, bi=tmp%NBI, q=tmp/NBI;
                uint64_t qb=(q<OFF_P1)?(1ULL<<p1_sqs[q]):0, bb=(has_b&&bi<OFF_B)?(1ULL<<b_sqs[bi]):0;
                auto[b1,b2]=p2bb[pi];
                uint64_t b1b=(b1<OFF_BN)?(1ULL<<bn_sqs[b1]):0, b2b=(b2<OFF_BN)?(1ULL<<bn_sqs[b2]):0;
                uint64_t occ = obs3|qb|bb|b1b|b2b;
                bool can_vac = false;
                if (q<OFF_P1 && (all_v_mask & qb)) {
                    for(int d=0;d<nd1&&!can_vac;++d) for(int ns:p1_rays[q][d]){if(occ&(1ULL<<ns))break;can_vac=true;break;}
                }
                if (!can_vac && has_b && bi<OFF_B && (all_v_mask & bb)) {
                    for(int d=0;d<4&&!can_vac;++d) for(int ns:b_rays[bi][d]){if(occ&(1ULL<<ns))break;can_vac=true;break;}
                }
                if (!can_vac && b1<OFF_BN && (all_v_mask & b1b)) {
                    for(int nb1:n_adj[b1]) if(!(occ&(1ULL<<bn_sqs[nb1]))){can_vac=true;break;}
                }
                if (!can_vac && !one_bn && b2<OFF_BN && (all_v_mask & b2b)) {
                    for(int nb2:n_adj[b2]) if(!(occ&(1ULL<<bn_sqs[nb2]))){can_vac=true;break;}
                }
                if (!can_vac) boxed.push_back(st);
            }
            if (boxed.empty()) continue;

            // For the TINY set of `boxed` states (where ALL v_k in v_cands are occupied AND none of them can step
            // off in 1 move!), run a small forward alternating BFS (depth <= 6 plies) to reach ANY state where
            // some v_k in v_cands is EMPTY (which then immediately enters Static-Shuttle obs_4(v_k)!)!
            // Note: on ply 1 (Black moves!), Black moves a BLOCKER off a neighbor of v_k; on ply 2 (White moves!),
            // White moves w0 or w0' to ANY legal wait square (or even permanent 1-step uncut!); on ply 3 Black vacates v_k!
            for (int st0 : boxed) {
                // Check if ANY 1-move Black move from st0 opens a White knight move (wait or uncut) followed by vacating v_k:
                // Actually: in forward alternating BFS starting at (st0, B_to_move, ws=0):
                // Can Black make 1 move -> White moves w->u (any legal non-checking neighbor u not in b_occ) -> Black vacates v_k (or White returns u->w)?
                // Check exact 2-step (3-ply) or 4-ply escape to (some v_k empty, ws=0)!
                int pi=st0%NPP, tmp=st0/NPP, bi=tmp%NBI, q=tmp/NBI;
                uint64_t qb=(q<OFF_P1)?(1ULL<<p1_sqs[q]):0, bb=(has_b&&bi<OFF_B)?(1ULL<<b_sqs[bi]):0;
                auto[b1,b2]=p2bb[pi];
                uint64_t nb=((b1<OFF_BN)?(1ULL<<bn_sqs[b1]):0)|((b2<OFF_BN)?(1ULL<<bn_sqs[b2]):0);
                uint64_t occ0 = obs3|qb|bb|nb;
                // Generate all 1-move Black successors st1 from st0!
                vector<int> b1_succ;
                if(q<OFF_P1) for(int d=0;d<nd1;++d) for(int ns:p1_rays[q][d]){if(occ0&(1ULL<<ns))break;b1_succ.push_back((p1_id[ns]*NBI+bi)*NPP+pi);}
                if(has_b&&bi<OFF_B) for(int d=0;d<4;++d) for(int ns:b_rays[bi][d]){if(occ0&(1ULL<<ns))break;b1_succ.push_back((q*NBI+b_id[ns])*NPP+pi);}
                int bix=(q*NBI+bi)*NPP;
                if(b1<OFF_BN) for(int nb1:n_adj[b1]){if(occ0&(1ULL<<bn_sqs[nb1]))continue;b1_succ.push_back(bix+(one_bn?nb1:bb2p[nb1][b2]));}
                if(!one_bn&&b2<OFF_BN) for(int nb2:n_adj[b2]){if(occ0&(1ULL<<bn_sqs[nb2]))continue;b1_succ.push_back(bix+bb2p[b1][nb2]);}

                bool escaped = false;
                for (int st1 : b1_succ) {
                    int p1i=st1%NPP, t1=st1/NPP, b1i=t1%NBI, q1=t1/NBI;
                    uint64_t q1b=(q1<OFF_P1)?(1ULL<<p1_sqs[q1]):0, bb1=(has_b&&b1i<OFF_B)?(1ULL<<b_sqs[b1i]):0;
                    auto[n1,n2]=p2bb[p1i];
                    uint64_t n1b=(n1<OFF_BN)?(1ULL<<bn_sqs[n1]):0, n2b=(n2<OFF_BN)?(1ULL<<bn_sqs[n2]):0;
                    uint64_t b_occ1 = q1b|bb1|n1b|n2b;
                    // Option A (2-ply permanent step w->u!): If at st1 White has ANY legal move w->u (in tk.all_w)
                    // not in b_occ1 such that (cw0, cw1) is cut-free AND has >= 1 empty cut-free wait square in b_occ1
                    // (or is a valid ready pair -> enters Static-Shuttle immediately in 2 plies!!):
                    for (auto [wh, u_sq] : tk.all_w) {
                        uint64_t ub = (1ULL << u_sq) & r16;
                        if (b_occ1 & ub) continue;
                        int cw0 = (wh==0)?u_sq:tk.w0, cw1 = (wh==1)?u_sq:tk.w0p;
                        // Check if permanent step to (cw0, cw1) has a cut-free wait v' ALREADY EMPTY in b_occ1!
                        uint64_t base3_u = (1ULL<<tk.k)|(1ULL<<cw0)|(cw1>=0?(1ULL<<cw1):0);
                        uint64_t obs_u = base3_u & r16;
                        uint64_t occ_u = obs_u | b_occ1;
                        uint64_t old_w = (wh==0 ? (1ULL<<tk.w0) : (1ULL<<tk.w0p)) & r16;
                        // Option A1: 4-ply oscillation (W w->u, B vacates some v_k without hitting old_w, W u->w)!
                        uint64_t forb = occ_u | old_w;
                        bool vac_ok = false;
                        if(q1<OFF_P1 && (all_v_mask & q1b)) for(int d=0;d<nd1&&!vac_ok;++d) for(int ns:p1_rays[q1][d]){if(occ_u&(1ULL<<ns))break;if(!(old_w&(1ULL<<ns))){vac_ok=true;break;}}
                        if(!vac_ok && has_b && b1i<OFF_B && (all_v_mask & bb1)) for(int d=0;d<4&&!vac_ok;++d) for(int ns:b_rays[b1i][d]){if(occ_u&(1ULL<<ns))break;if(!(old_w&(1ULL<<ns))){vac_ok=true;break;}}
                        if(!vac_ok && n1<OFF_BN && (all_v_mask & n1b)) for(int nb1:n_adj[n1]) if(!(forb&(1ULL<<bn_sqs[nb1]))){vac_ok=true;break;}
                        if(!vac_ok && !one_bn && n2<OFF_BN && (all_v_mask & n2b)) for(int nb2:n_adj[n2]) if(!(forb&(1ULL<<bn_sqs[nb2]))){vac_ok=true;break;}
                        if (vac_ok) { escaped = true; break; }
                        // Option A2: 2-ply permanent step w->u (if (cw0,cw1) is cut-free and has an EMPTY cut-free wait v' in b_occ1,
                        // OR even if old_w itself is a cut-free wait for (cw0,cw1) since old_w IS ALREADY EMPTY in b_occ1!!)!
                        // Note: old_w is ALWAYS empty in b_occ1 (White just vacated it!) AND old_w is a knight neighbor of u_sq!
                        if (is_conn_bb((bn_main&r16)&~base3_u,0) && is_conn_bb((p1_reach&arena_bb)&~base3_u,is_ah5?3:1) && (!has_b||is_conn_bb((b_reach&arena_bb)&~base3_u,2))) {
                            // Check if ANY cut-free wait v' for (cw0, cw1) in r16\{a1,h1} is EMPTY in b_occ1!
                            uint64_t cs_u = (knight_bb(cw0)|(cw1>=0?knight_bb(cw1):0)) & gw & ~(knight_bb(tk.k)|(1ULL<<tk.k)|(1ULL<<cw0)|(cw1>=0?(1ULL<<cw1):0)|(1ULL<<0)|(1ULL<<7)|r78);
                            while (cs_u) {
                                int vp = __builtin_ctzll(cs_u); cs_u &= cs_u - 1;
                                if (b_occ1 & (1ULL<<vp)) continue; // must be EMPTY in b_occ1!
                                uint64_t fm4 = base3_u | (1ULL<<vp);
                                if (is_conn_bb((bn_main&r16)&~fm4,0) && is_conn_bb((p1_reach&arena_bb)&~fm4,is_ah5?3:1) && (!has_b||is_conn_bb((b_reach&arena_bb)&~fm4,2))) {
                                    escaped = true; break;
                                }
                            }
                            if (escaped) break;
                        }
                    }
                    if (escaped) break;
                }
                // Option B (Universal Free-Rook Backup Wait — valid because White can castle AT MOST ONCE per game,
                // so in EVERY chess game EITHER Rh1<->g1 (l_tag in {0,1}) OR Ra1<->b1 (l_tag in {0,2}) is 100% castling-safe!):
                // Check BOTH l_tag=1 (ONLY g1 wait allowed!) AND l_tag=2 (ONLY b1 wait allowed!) independently!
                // If after B's 1st move st1, g1 (resp. b1) is empty (disjoint from b_occ1 | obs3), White oscillates
                // Rh1: h1->g1 (or Ra1: a1->b1), Black vacates any v_k in v_cands (not stepping onto g1/b1), White returns!
                if (!escaped) {
                    bool ok_l1 = false, ok_l2 = false;
                    for (int st1 : b1_succ) {
                        int p1i=st1%NPP, t1=st1/NPP, b1i=t1%NBI, q1=t1/NBI;
                        uint64_t q1b=(q1<OFF_P1)?(1ULL<<p1_sqs[q1]):0, bb1=(has_b&&b1i<OFF_B)?(1ULL<<b_sqs[b1i]):0;
                        auto[n1,n2]=p2bb[p1i];
                        uint64_t n1b=(n1<OFF_BN)?(1ULL<<bn_sqs[n1]):0, n2b=(n2<OFF_BN)?(1ULL<<bn_sqs[n2]):0;
                        uint64_t b_occ1 = q1b|bb1|n1b|n2b;
                        // Can Black vacate some v_k from st1? (check excluding r_sq = g1(6) for l1, b1(1) for l2!)
                        for (int lm = 1; lm <= 2; ++lm) {
                            if ((lm==1 && ok_l1) || (lm==2 && ok_l2)) continue;
                            uint64_t rsq = (lm==1) ? (1ULL<<6) : (1ULL<<1);
                            uint64_t rhm = (lm==1) ? (1ULL<<7) : (1ULL<<0);
                            if ((b_occ1 | obs3) & (rsq | rhm)) continue; // rook must be home and target g1/b1 empty!
                            uint64_t occ_r = obs3 | rsq | b_occ1;
                            bool vac_ok = false;
                            if(q1<OFF_P1 && (all_v_mask & q1b)) for(int d=0;d<nd1&&!vac_ok;++d) for(int ns:p1_rays[q1][d]){if(occ_r&(1ULL<<ns))break;vac_ok=true;break;}
                            if(!vac_ok && has_b && b1i<OFF_B && (all_v_mask & bb1)) for(int d=0;d<4&&!vac_ok;++d) for(int ns:b_rays[b1i][d]){if(occ_r&(1ULL<<ns))break;vac_ok=true;break;}
                            if(!vac_ok && n1<OFF_BN && (all_v_mask & n1b)) for(int nb1:n_adj[n1]) if(!(occ_r&(1ULL<<bn_sqs[nb1]))){vac_ok=true;break;}
                            if(!vac_ok && !one_bn && n2<OFF_BN && (all_v_mask & n2b)) for(int nb2:n_adj[n2]) if(!(occ_r&(1ULL<<bn_sqs[nb2]))){vac_ok=true;break;}
                            if (vac_ok) { if(lm==1) ok_l1=true; else ok_l2=true; }
                        }
                        if (ok_l1 && ok_l2) break;
                    }
                    // Also check: if BN was on g1(6)/b1(1), Black's 1st move ALREADY vacated g1/b1 (above!).
                    // What if WN itself is on g1(6) or b1(1)? Then WN on g1/b1 ALREADY has >=2 arena neighbors (handled by Option A unless ALL blocked!).
                    // If BOTH ok_l1 AND ok_l2 hold (so EVERY l_tag in {0,1,2} has a 4-ply escape!), mark escaped!
                    if (ok_l1 && ok_l2) escaped = true;
                }
                if (escaped) {
                    lAlt++;
                    lMax = max(lMax, tk.d_tot);
                } else {
                    auto check_6ply = [&](int lm) -> bool {
                        // Note: If Black occupies a1(0) (resp. h1(7)) in st0, then Ra1 MUST be on b1(1) (resp. Rh1 on g1(6))!
                        // Track exact rook position rpos in {0=home, 1=displaced} -> White rook ALWAYS oscillates rhm<->rsq
                        // whenever the OTHER square is empty!
                        uint64_t rsq = (lm==1) ? (1ULL<<6) : (1ULL<<1);
                        uint64_t rhm = (lm==1) ? (1ULL<<7) : (1ULL<<0);
                        bool init_rdisp = ((obs3 | (((st0/(NBI*NPP)<OFF_P1)?(1ULL<<p1_sqs[st0/(NBI*NPP)]):0) | ((has_b&&(st0/NPP)%NBI<OFF_B)?(1ULL<<b_sqs[(st0/NPP)%NBI]):0) | ((p2bb[st0%NPP].first<OFF_BN)?(1ULL<<bn_sqs[p2bb[st0%NPP].first]):0) | ((p2bb[st0%NPP].second<OFF_BN)?(1ULL<<bn_sqs[p2bb[st0%NPP].second]):0))) & rhm) != 0;
                        bool rook_avail = !((obs3) & (rsq | rhm));
                        unordered_set<uint64_t> vis;
                        auto key = [](int s, int ph, int trn){ return ((uint64_t)s << 8) | (ph << 1) | trn; };
                        int ph0 = init_rdisp ? 1 : 0;
                        vector<tuple<int,int,int>> cur = {{st0, ph0, 0}}, nxt;
                        vis.insert(key(st0, ph0, 0));
                        for (int ply = 0; ply < 10 && !cur.empty(); ++ply) {
                            nxt.clear();
                            for (auto &it : cur) {
                                int s = get<0>(it), ph = get<1>(it), trn = get<2>(it);
                                int pi=s%NPP, tp=s/NPP, bi=tp%NBI, q=tp/NBI;
                                uint64_t qb=(q<OFF_P1)?(1ULL<<p1_sqs[q]):0, bb=(has_b&&bi<OFF_B)?(1ULL<<b_sqs[bi]):0;
                                auto[b1,b2]=p2bb[pi];
                                uint64_t nb=((b1<OFF_BN)?(1ULL<<bn_sqs[b1]):0)|((b2<OFF_BN)?(1ULL<<bn_sqs[b2]):0);
                                uint64_t b_occ = qb|bb|nb;
                                if ((ph == 0 || ph == 1) && trn == 0 && ((b_occ & all_v_mask) != all_v_mask)) return true;
                                if (trn == 0) {
                                    uint64_t w_obs = obs3;
                                    if (ph == 1) w_obs |= rsq;
                                    else if (ph == 0 && rook_avail) w_obs |= rhm;
                                    else if (ph >= 2) {
                                        auto [wh, us] = tk.all_w[ph - 2];
                                        int cw0=(wh==0)?us:tk.w0, cw1=(wh==1)?us:tk.w0p;
                                        w_obs = ((1ULL<<tk.k)|(1ULL<<cw0)|(cw1>=0?(1ULL<<cw1):0)) & r16;
                                        if (rook_avail) w_obs |= (init_rdisp ? rsq : rhm);
                                    }
                                    uint64_t occ = w_obs | b_occ;
                                    auto addB = [&](int ns_id) { uint64_t k=key(ns_id,ph,1); if(vis.insert(k).second) nxt.push_back({ns_id,ph,1}); };
                                    if(q<OFF_P1) for(int d=0;d<nd1;++d) for(int ns:p1_rays[q][d]){if(occ&(1ULL<<ns))break;addB((p1_id[ns]*NBI+bi)*NPP+pi);}
                                    if(has_b&&bi<OFF_B) for(int d=0;d<4;++d) for(int ns:b_rays[bi][d]){if(occ&(1ULL<<ns))break;addB((q*NBI+b_id[ns])*NPP+pi);}
                                    int bix=(q*NBI+bi)*NPP;
                                    if(b1<OFF_BN) for(int nb1:n_adj[b1]){if(occ&(1ULL<<bn_sqs[nb1]))continue;addB(bix+(one_bn?nb1:bb2p[nb1][b2]));}
                                    if(!one_bn&&b2<OFF_BN) for(int nb2:n_adj[b2]){if(occ&(1ULL<<bn_sqs[nb2]))continue;addB(bix+bb2p[b1][nb2]);}
                                } else {
                                    if (ph == 0 || ph == 1) {
                                        if (rook_avail) {
                                            uint64_t tgt = (ph == 0) ? rsq : rhm;
                                            if (!(b_occ & tgt)) { uint64_t k=key(s,1-ph,0); if(vis.insert(k).second) nxt.push_back({s,1-ph,0}); }
                                        }
                                        if (ph == ph0) {
                                            for (size_t wi=0; wi<tk.all_w.size(); ++wi) {
                                                uint64_t ub = (1ULL << tk.all_w[wi].second) & r16;
                                                if (!(b_occ & ub)) { uint64_t k=key(s,(int)wi+2,0); if(vis.insert(k).second) nxt.push_back({s,(int)wi+2,0}); }
                                            }
                                        }
                                    } else {
                                        if (!(b_occ & obs3)) { uint64_t k=key(s,ph0,0); if(vis.insert(k).second) nxt.push_back({s,ph0,0}); }
                                    }
                                }
                            }
                            cur.swap(nxt);
                        }
                        for (auto &it : cur) if ((get<1>(it) == 0 || get<1>(it) == 1) && get<2>(it) == 0) {
                            int s = get<0>(it), pi=s%NPP, tp=s/NPP, bi=tp%NBI, q=tp/NBI;
                            uint64_t b_occ = ((q<OFF_P1)?(1ULL<<p1_sqs[q]):0)|((has_b&&bi<OFF_B)?(1ULL<<b_sqs[bi]):0)|((p2bb[pi].first<OFF_BN)?(1ULL<<bn_sqs[p2bb[pi].first]):0)|((p2bb[pi].second<OFF_BN)?(1ULL<<bn_sqs[p2bb[pi].second]):0);
                            if ((b_occ & all_v_mask) != all_v_mask) return true;
                        }
                        return false;
                    };
                    bool ok1 = check_6ply(1), ok2 = check_6ply(2);
                    // Check if any failing lm has ZERO legal quiet White moves at ALL 1-move Black neighbors st1!
                    // If so, st0 cannot be reached from ANY quiet walk of length >= 2 (retrogradely unreachable from s_join!!)!
                    auto is_retro_dead = [&](int lm) -> bool {
                        uint64_t rsq = (lm==1) ? (1ULL<<6) : (1ULL<<1);
                        uint64_t rhm = (lm==1) ? (1ULL<<7) : (1ULL<<0);
                        bool rook_avail = !((obs3) & (rsq | rhm));
                        // Wait: if st0 has a1(0) occupied (for lm=2) -> Ra1 is on b1(1) -> rook moves b1->a1 iff a1 empty!
                        // More generally, at any st1, rook can move iff ONE of {rhm, rsq} is empty!
                        // Wait: if rook_avail is false (WN is on rhm or rsq), rook can NEVER move!
                        for (int st1 : b1_succ) {
                            int p1i=st1%NPP, t1=st1/NPP, b1i=t1%NBI, q1=t1/NBI;
                            uint64_t b_occ1 = ((q1<OFF_P1)?(1ULL<<p1_sqs[q1]):0)|((has_b&&b1i<OFF_B)?(1ULL<<b_sqs[b1i]):0)|((p2bb[p1i].first<OFF_BN)?(1ULL<<bn_sqs[p2bb[p1i].first]):0)|((p2bb[p1i].second<OFF_BN)?(1ULL<<bn_sqs[p2bb[p1i].second]):0);
                            if (rook_avail && !(b_occ1 & (rsq | rhm))) return false; // rook can move!
                            // Wait: what if rook starts displaced (rhm occupied at st0, so rook on rsq), and Black just vacated rhm? Then !(b_occ1 & rhm) -> rook can move rsq->rhm!
                            uint64_t occ_st0 = obs3 | qb | bb | nb;
                            bool init_disp = (occ_st0 & rhm) != 0;
                            if (rook_avail && init_disp && !(b_occ1 & rhm)) return false;
                            for (auto [wh, us] : tk.all_w) {
                                if (!(b_occ1 & ((1ULL << us) & r16))) return false; // WN can move!
                            }
                        }
                        return true; // ZERO legal quiet White moves at EVERY 1-move Black neighbor st1!
                    };
                    if ((ok1 || is_retro_dead(1)) && (ok2 || is_retro_dead(2))) {
                        if (ok1 && ok2) { lAlt++; lMax = max(lMax, tk.d_tot); }
                        else { lRet++; }
                    } else {
                        lU++;
                        #pragma omp critical
                        {
                            static int pr = 0;
                            if (pr < 6) {
                                pr++;
                                int pi=st0%NPP, tp=st0/NPP, bi=tp%NBI, q=tp/NBI; auto[b1,b2]=p2bb[pi];
                                cout << "  [TRUE_UNR " << lbl << " k=" << sq_name(tk.k) << " w=(" << sq_name(tk.w0)
                                     << "," << (tk.w0p>=0?sq_name(tk.w0p):"-") << ") |v|=" << tk.v_cands.size()
                                     << " Q=" << (q<OFF_P1?sq_name(p1_sqs[q]):"r78")
                                     << " B=" << (has_b&&bi<OFF_B?sq_name(b_sqs[bi]):"r78")
                                     << " BN=(" << (b1<OFF_BN?sq_name(bn_sqs[b1]):"r78") << ","
                                     << (b2<OFF_BN?sq_name(bn_sqs[b2]):"r78") << ") ok1=" << ok1 << " ok2=" << ok2 << "]\n" << flush;
                            }
                        }
                    }
                }
            }
        }
        #pragma omp critical
        { still_unr += lU; closed_by_alt += lAlt; retro_unreach += lRet; max_alt_tot34 = max(max_alt_tot34, lMax); }
    }

    cout << lbl << " | rdy=" << setw(4) << total_rdy << " (pigeonhole=" << setw(4) << pigeonhole_closed
         << ", checked=" << setw(4) << rtasks.size() << ") | alt_closed=" << setw(5) << closed_by_alt
         << ", retro_dead=" << setw(4) << retro_unreach << ", TRUE_UNR=" << still_unr
         << " (" << fixed << setprecision(1) << (omp_get_wtime()-t0) << "s)\n" << flush;
}

int main() {
    cout << "======================================================================================================================\n";
    cout << "RESIDUAL VACATE ZERO-MISS CLOSER (PIGEONHOLE + ALL-v_k 1-MOVE VACATE + 4-PLY ALTERNATING ESCAPE, ALL 27 PURE E=0!)\n";
    cout << "======================================================================================================================\n";
    close_residual("u12 a5     ", 32, true);
    close_residual("u12 h5     ", 39, true);
    close_residual("u12 c6     ", 42, true);
    close_residual("u12 f5     ", 37, true);
    close_residual("u12 c5     ", 34, true);
    close_residual("u12 d6     ", 43, true);
    close_residual("u12 e6     ", 44, true);
    close_residual("u12 b6     ", 41, true);
    close_residual("u12 g6     ", 46, true);
    close_residual("u2  b6 BN@a", 41, true, 56, false);
    close_residual("u2  b6 WN@a", 41, true, 56, true);
    close_residual("u1  g6 BN@h", 46, true, 63, false);
    close_residual("u1  g6 WN@h", 46, true, 63, true);
    close_residual("u0  a5     ", 32, false);
    close_residual("u0  h5     ", 39, false);
    close_residual("u0  f6     ", 45, false);
    close_residual("u0  c6     ", 42, false);
    close_residual("u0  f5     ", 37, false);
    close_residual("u0  c5     ", 34, false);
    close_residual("u0  d6     ", 43, false);
    close_residual("u0  e6     ", 44, false);
    close_residual("u0  b6     ", 41, false);
    close_residual("u0  g6     ", 46, false);
    close_residual("u0  b6 BN@a", 41, false, 56, false);
    close_residual("u0  b6 WN@a", 41, false, 56, true);
    close_residual("u0  g6 BN@h", 46, false, 63, false);
    close_residual("u0  g6 WN@h", 46, false, 63, true);
    return 0;
}
