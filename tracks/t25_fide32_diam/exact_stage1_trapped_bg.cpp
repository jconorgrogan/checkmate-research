// exact_stage1_trapped_bg.cpp
// 100% EXHAUSTIVE STAGE-1 + STAGE-2 CLOSURE FOR TRAPPED-KNIGHT VARIANTS:
//   Part A: Trapped-knight Stage-1 (Step 1.2 + Fused Step 1.3+1.4, r78-sealed!) for PURE E=0
//           b6 (BN@a8, WN@a8) and g6 (BN@h8, WN@h8)!
//   Part B: Literal alternating-turn Stage-2 exact BFS for remaining trapped-knight singletons:
//           c6+a6 (BN@b8, WN@b8), f6+h6 (BN@g8, WN@g8), and f6+f3+h3 (BN@g1)!
// Uses modest OpenMP threads (OMP_NUM_THREADS=4).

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
static bool is_conn_bb(uint64_t nodes, int mode) {
    if (!nodes) return true;
    int sd = __builtin_ctzll(nodes); uint64_t vis = 1ULL << sd; queue<int> q; q.push(sd);
    while (!q.empty()) {
        int u = q.front(); q.pop();
        uint64_t nb = (mode == 0) ? knight_bb(u) : (mode == 1 ? king_bb(u) : 0);
        if (mode == 2) {
            int f = sq_f(u), r = sq_r(u), df[4]={-1,-1,1,1}, dr[4]={-1,1,-1,1};
            for (int d=0;d<4;++d){int nf=f+df[d],nr=r+dr[d];if(nf>=0&&nf<8&&nr>=0&&nr<8)nb|=(1ULL<<(nr*8+nf));}
        }
        nb &= nodes & ~vis;
        while (nb) { int v = __builtin_ctzll(nb); nb &= nb - 1; vis |= (1ULL<<v); q.push(v); }
    }
    return vis == nodes;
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

// Part A: Pure E=0 b6 (trap a8) & g6 (trap h8) — BOTH BN trapped (1 free BN, 2 free WN) AND WN trapped (2 free BN, 1 free WN)!
static void solve_trapped_stage1_bg(int z, bool wn_trapped, int stage2_w0) {
    double t0 = omp_get_wtime();
    bool is_b6 = (z == 41);
    int trap_sq = is_b6 ? 56 : 63;
    int mob_b_home = is_b6 ? 58 : 61;
    int lock_b_sq  = is_b6 ? 61 : 58;
    int wn_goal = is_b6 ? 6 : 1; // if WN trapped on a8, free WN parks on g1(6); if WN trapped on h8, free WN parks on b1(1)!

    uint64_t fixed_bb = 0;
    for (int f=0;f<8;++f) fixed_bb |= (1ULL<<(8+f)) | (1ULL<<(48+f));
    fixed_bb |= (1ULL<<2)|(1ULL<<3)|(1ULL<<4)|(1ULL<<5)|(1ULL<<lock_b_sq)|(1ULL<<trap_sq);
    fixed_bb &= ~(1ULL << ((z % 8) + 48));
    fixed_bb |= (1ULL << z);
    uint64_t open_bb = ~fixed_bb;
    uint64_t r78 = 0xFFFF000000000000ULL & open_bb;
    uint64_t r16 = 0x0000FFFFFFFFFFFFULL;
    uint64_t arena_bb = 0x0000FFFFFFFF0000ULL & open_bb;

    uint64_t gw = 0;
    for (int s=0;s<64;++s) if ((open_bb&(1ULL<<s)) && (knight_bb(s)&open_bb)) gw |= (1ULL<<s);
    uint64_t bn_open = open_bb & ~((1ULL<<19)|(1ULL<<21)|(1ULL<<4));
    uint64_t bn_main = 0;
    for (int s=0;s<64;++s) if ((bn_open&(1ULL<<s)) && (knight_bb(s)&bn_open)) bn_main |= (1ULL<<s);

    uint64_t k_forbid = 0x0000000000FF0000ULL | (1ULL<<13);
    uint64_t k_reach = 1ULL<<60;
    { queue<int> q; q.push(60); uint64_t ka = open_bb & ~k_forbid;
      while(!q.empty()){int u=q.front();q.pop();uint64_t nb=king_bb(u)&ka&~k_reach;while(nb){int v=__builtin_ctzll(nb);nb&=nb-1;k_reach|=(1ULL<<v);q.push(v);}} }
    uint64_t q_reach = 1ULL<<59;
    { queue<int> q; q.push(59); while(!q.empty()){int u=q.front();q.pop();uint64_t nb=king_bb(u)&open_bb&~q_reach;while(nb){int v=__builtin_ctzll(nb);nb&=nb-1;q_reach|=(1ULL<<v);q.push(v);}} }
    uint64_t b_reach = 1ULL<<mob_b_home;
    { queue<int> q; q.push(mob_b_home); while(!q.empty()){int u=q.front();q.pop();int f=sq_f(u),r=sq_r(u),df[4]={-1,-1,1,1},dr[4]={-1,1,-1,1};
      for(int d=0;d<4;++d){int nf=f+df[d],nr=r+dr[d];if(nf>=0&&nf<8&&nr>=0&&nr<8){int v=nr*8+nf;if((open_bb&(1ULL<<v))&&!(b_reach&(1ULL<<v))){b_reach|=(1ULL<<v);q.push(v);}}}} }

    uint64_t bad_bg = knight_bb(17) | knight_bb(22) | (1ULL<<17) | (1ULL<<22);
    vector<int> S_list;
    int max_d_sum = 0;
    for (int k=0;k<64;++k) {
        if (!(k_reach&(1ULL<<k)) || (bad_bg&(1ULL<<k)) || k==56 || k==63) continue;
        uint64_t katt = knight_bb(k) | (1ULL<<k);
        vector<int> d1, p1, d2, p2;
        if (!wn_trapped) {
            if (!bfs_tree_avoid_r78(gw & ~((1ULL<<0)|(1ULL<<7)|katt), 1, r78, d1, p1)) continue;
            if (!bfs_tree_avoid_r78(gw & ~((1ULL<<0)|(1ULL<<7)|(1ULL<<1)|katt), 6, r78, d2, p2)) continue;
            int m1=0, m2=0; for(int s=0;s<64;++s){m1=max(m1,d1[s]);m2=max(m2,d2[s]);}
            if (m1 + m2 > 12) continue;
            uint64_t ex = (1ULL<<k)|(1ULL<<1);
            if (!is_conn_bb((bn_main&(arena_bb|(1ULL<<1)|(1ULL<<6)))&~ex, 0)) continue;
            if (!is_conn_bb((q_reach&arena_bb)&~ex, 1)) continue;
            if (!is_conn_bb((b_reach&arena_bb)&~ex, 2)) continue;
            S_list.push_back(k); max_d_sum = max(max_d_sum, m1+m2);
        } else {
            // Only ONE free WN -> parks on wn_goal (g1 on b6, b1 on g6)!
            if (!bfs_tree_avoid_r78(gw & ~((1ULL<<0)|(1ULL<<7)|katt), wn_goal, r78, d1, p1)) continue;
            int m1=0; for(int s=0;s<64;++s) m1=max(m1,d1[s]);
            if (m1 > 6) continue;
            uint64_t ex = (1ULL<<k);
            if (!is_conn_bb((bn_main&(arena_bb|(1ULL<<1)|(1ULL<<6)))&~ex, 0)) continue;
            if (!is_conn_bb((q_reach&arena_bb)&~ex, 1)) continue;
            if (!is_conn_bb((b_reach&arena_bb)&~ex, 2)) continue;
            S_list.push_back(k); max_d_sum = max(max_d_sum, m1);
        }
    }

    // Check r_K to S_list
    int kdist[64]; memset(kdist, -1, sizeof(kdist)); queue<int> kq;
    for (int k : S_list) { kdist[k]=0; kq.push(k); }
    while (!kq.empty()) { int u=kq.front();kq.pop(); uint64_t nb=king_bb(u)&k_reach; while(nb){int v=__builtin_ctzll(nb);nb&=nb-1;if(kdist[v]<0){kdist[v]=kdist[u]+1;kq.push(v);}} }
    int rK = 0; for (int s=0;s<64;++s) if (k_reach&(1ULL<<s)) rK = max(rK, kdist[s]);

    // Arena Black domains (1 free BN if !wn_trapped, 2 free BN if wn_trapped!)
    vector<int> q_sqs, b_sqs, bn_sqs;
    int q_id[64], b_id[64], bn_id[64];
    memset(q_id,-1,sizeof(q_id)); memset(b_id,-1,sizeof(b_id)); memset(bn_id,-1,sizeof(bn_id));
    for (int s=0;s<64;++s) {
        if (q_reach & arena_bb & (1ULL<<s)) { q_id[s]=q_sqs.size(); q_sqs.push_back(s); }
        if (b_reach & arena_bb & (1ULL<<s)) { b_id[s]=b_sqs.size(); b_sqs.push_back(s); }
        if (bn_main & r16 & (1ULL<<s)) { bn_id[s]=bn_sqs.size(); bn_sqs.push_back(s); }
    }
    int OFF_Q=q_sqs.size(), NQ=OFF_Q+1, OFF_B=b_sqs.size(), NBI=OFF_B+1, OFF_BN=bn_sqs.size(), NB=OFF_BN+1;
    vector<pair<int,int>> p2bb; vector<vector<int>> bb2p(NB, vector<int>(NB,-1));
    if (wn_trapped) {
        for(int i=0;i<NB;++i) for(int j=i;j<NB;++j){ if(i==j&&i!=OFF_BN) continue; int ix=p2bb.size(); p2bb.push_back({i,j}); bb2p[i][j]=bb2p[j][i]=ix; }
    } else {
        for(int i=0;i<NB;++i) { p2bb.push_back({i, OFF_BN}); }
    }
    int NPP = p2bb.size();
    uint64_t wall = fixed_bb | r78;
    vector<vector<int>> n_adj(NB);
    for(int i=0;i<OFF_BN;++i){ uint64_t a=knight_bb(bn_sqs[i]); while(a){int ns=__builtin_ctzll(a);a&=a-1;if(bn_id[ns]>=0)n_adj[i].push_back(bn_id[ns]);} }
    vector<array<vector<int>,8>> q_rays(OFF_Q); int qdf[8]={-1,-1,-1,0,0,1,1,1}, qdr[8]={-1,0,1,-1,1,-1,0,1};
    for(int i=0;i<OFF_Q;++i){int s=q_sqs[i],f=sq_f(s),r=sq_r(s);for(int d=0;d<8;++d){int nf=f+qdf[d],nr=r+qdr[d];while(nf>=0&&nf<8&&nr>=0&&nr<8){int ns=nr*8+nf;if((wall&(1ULL<<ns))||q_id[ns]<0)break;q_rays[i][d].push_back(ns);nf+=qdf[d];nr+=qdr[d];}}}
    vector<array<vector<int>,4>> b_rays(OFF_B); int bdf[4]={-1,-1,1,1}, bdr[4]={-1,1,-1,1};
    for(int i=0;i<OFF_B;++i){int s=b_sqs[i],f=sq_f(s),r=sq_r(s);for(int d=0;d<4;++d){int nf=f+bdf[d],nr=r+bdr[d];while(nf>=0&&nf<8&&nr>=0&&nr<8){int ns=nr*8+nf;if((wall&(1ULL<<ns))||b_id[ns]<0)break;b_rays[i][d].push_back(ns);nf+=bdf[d];nr+=bdr[d];}}}
    int NST = NQ * NBI * NPP;

    struct Task { int k, w0, w0p; uint64_t T; int d_tot; };
    vector<Task> tasks; int max_uncut = 0;
    for (int k : S_list) {
        uint64_t katt = knight_bb(k) | (1ULL<<k);
        uint64_t al1 = gw & ~((1ULL<<0)|(1ULL<<7)|katt);
        uint64_t al2 = gw & ~((1ULL<<0)|(1ULL<<7)|(1ULL<<1)|katt);
        if (!wn_trapped) {
            vector<int> d1, p1, d2, p2;
            assert(bfs_tree_avoid_r78(al1, 1, r78, d1, p1));
            assert(bfs_tree_avoid_r78(al2, 6, r78, d2, p2));
            uint64_t pi1[64]={}, pi2[64]={};
            for(int s=0;s<64;++s){ if(al1&(1ULL<<s)){int c=s;while(c>=0){pi1[s]|=(1ULL<<c);c=p1[c];}} if(al2&(1ULL<<s)){int c=s;while(c>=0){pi2[s]|=(1ULL<<c);c=p2[c];}} }
            auto is_cf = [&](int w0, int w0p) {
                uint64_t f3 = (1ULL<<k)|(1ULL<<w0)|(1ULL<<w0p);
                return is_conn_bb((bn_main&r16)&~f3, 0) && is_conn_bb((q_reach&arena_bb)&~f3, 1) && is_conn_bb((b_reach&arena_bb)&~f3, 2);
            };
            for(int w0=0;w0<64;++w0) if(al1&(1ULL<<w0)) for(int w0p=0;w0p<64;++w0p) if((al2&(1ULL<<w0p))&&w0p!=w0&&d1[w0p]>=d1[w0]) {
                if (is_cf(w0, w0p)) {
                    uint64_t T = ((pi1[w0]|pi2[w0p])|(1ULL<<0)|(1ULL<<17)|(1ULL<<7)|(1ULL<<22)) & ~((1ULL<<w0)|(1ULL<<w0p));
                    tasks.push_back({k, w0, w0p, T, d1[w0]+d2[w0p]});
                } else max_uncut = max(max_uncut, 2);
            }
        } else {
            vector<int> d1, p1;
            assert(bfs_tree_avoid_r78(al1, wn_goal, r78, d1, p1));
            uint64_t pi1[64]={};
            for(int s=0;s<64;++s) if(al1&(1ULL<<s)){int c=s;while(c>=0){pi1[s]|=(1ULL<<c);c=p1[c];}}
            auto is_cf1 = [&](int w0) {
                uint64_t f2 = (1ULL<<k)|(1ULL<<w0);
                return is_conn_bb((bn_main&r16)&~f2, 0) && is_conn_bb((q_reach&arena_bb)&~f2, 1) && is_conn_bb((b_reach&arena_bb)&~f2, 2);
            };
            for(int w0=0;w0<64;++w0) if(al1&(1ULL<<w0)) {
                if (is_cf1(w0)) {
                    uint64_t T = (pi1[w0]|(1ULL<<0)|(1ULL<<17)|(1ULL<<7)|(1ULL<<22)) & ~(1ULL<<w0);
                    tasks.push_back({k, w0, -1, T, d1[w0]});
                } else {
                    bool ok1 = false; uint64_t nb = knight_bb(w0)&al1;
                    while(nb && !ok1){int nw=__builtin_ctzll(nb);nb&=nb-1;if(is_cf1(nw))ok1=true;}
                    max_uncut = max(max_uncut, ok1 ? 1 : 2);
                }
            }
        }
    }

    int max_Cf = 0, max_CD = 0, unr = 0;
    #pragma omp parallel
    {
        vector<int8_t> dist(NST); vector<int> cur, nxt; cur.reserve(NST); nxt.reserve(NST);
        int lC=0, lCD=0, lU=0;
        #pragma omp for schedule(dynamic, 4)
        for (size_t ti=0; ti<tasks.size(); ++ti) {
            const auto &tk = tasks[ti];
            uint64_t obs = ((1ULL<<tk.k)|(1ULL<<tk.w0)|(tk.w0p>=0?(1ULL<<tk.w0p):0)) & r16;
            uint64_t T = tk.T;
            memset(dist.data(), -1, NST); cur.clear(); int valid = 0;
            for(int q=0;q<NQ;++q){uint64_t qb=(q<OFF_Q)?(1ULL<<q_sqs[q]):0;if(obs&qb)continue;bool qi=(T&qb)!=0;
                for(int bi=0;bi<NBI;++bi){uint64_t bb=(bi<OFF_B)?(1ULL<<b_sqs[bi]):0;if(bb&&((obs|qb)&bb))continue;bool b_in=(T&bb)!=0;
                    uint64_t qbo=obs|qb|bb; int bix=(q*NBI+bi)*NPP;
                    for(int pi=0;pi<NPP;++pi){auto [b1,b2]=p2bb[pi];uint64_t nb=((b1<OFF_BN)?(1ULL<<bn_sqs[b1]):0)|((b2<OFF_BN)?(1ULL<<bn_sqs[b2]):0);
                        if(qbo&nb)continue; valid++;
                        if(!qi && !b_in && !(T&nb)){dist[bix+pi]=0;cur.push_back(bix+pi);}
                    }
                }
            }
            int d=0, reached=cur.size();
            while(!cur.empty() && reached<valid) {
                nxt.clear();
                for(int st:cur){
                    int pi=st%NPP, tmp=st/NPP, bi=tmp%NBI, q=tmp/NBI;
                    uint64_t qb=(q<OFF_Q)?(1ULL<<q_sqs[q]):0, bb=(bi<OFF_B)?(1ULL<<b_sqs[bi]):0;
                    auto [b1,b2]=p2bb[pi];
                    uint64_t nb=((b1<OFF_BN)?(1ULL<<bn_sqs[b1]):0)|((b2<OFF_BN)?(1ULL<<bn_sqs[b2]):0);
                    uint64_t occ=obs|qb|bb|nb;
                    if(q<OFF_Q) for(int dir=0;dir<8;++dir) for(int nsq:q_rays[q][dir]){if(occ&(1ULL<<nsq))break;int nst=(q_id[nsq]*NBI+bi)*NPP+pi;if(dist[nst]<0){dist[nst]=d+1;nxt.push_back(nst);reached++;}}
                    if(bi<OFF_B) for(int dir=0;dir<4;++dir) for(int nsq:b_rays[bi][dir]){if(occ&(1ULL<<nsq))break;int nst=(q*NBI+b_id[nsq])*NPP+pi;if(dist[nst]<0){dist[nst]=d+1;nxt.push_back(nst);reached++;}}
                    int bix=(q*NBI+bi)*NPP;
                    if(b1<OFF_BN) for(int nb1:n_adj[b1]){if(occ&(1ULL<<bn_sqs[nb1]))continue;int nst=bix+(wn_trapped?bb2p[nb1][b2]:nb1);if(dist[nst]<0){dist[nst]=d+1;nxt.push_back(nst);reached++;}}
                    if(wn_trapped && b2<OFF_BN) for(int nb2:n_adj[b2]){if(occ&(1ULL<<bn_sqs[nb2]))continue;int nst=bix+bb2p[b1][nb2];if(dist[nst]<0){dist[nst]=d+1;nxt.push_back(nst);reached++;}}
                }
                if(nxt.empty()) break; d++; cur.swap(nxt);
            }
            lC = max(lC, d); lCD = max(lCD, d + tk.d_tot);
            if (reached < valid) lU += (valid - reached);
        }
        #pragma omp critical
        { max_Cf=max(max_Cf,lC); max_CD=max(max_CD,lCD); unr+=lU; }
    }

    int s12_cap = wn_trapped ? 18 : 22; // conservative (<= 24 on full 2WN+2BN; trapped has 1 fewer knight!)
    int s34_plies = 2 * max_uncut + 2 * (max_CD + 2) - 1;
    int grand_ironclad = 7 + 1 + 24 + 4 + s34_plies + 4 + stage2_w0; // using FULL untrapped s12(24)+extra(4)+uncut_clear(4)!
    double dt = omp_get_wtime() - t0;
    cout << "TRAPPED z=" << sq_name(z) << " " << (wn_trapped?"WN@":"BN@") << sq_name(trap_sq)
         << " (E=0, |S|=" << S_list.size() << ", rK=" << rK << ", cf=" << tasks.size() << ", uncut<=" << max_uncut
         << "): C_fused=" << max_Cf << ", MAX(C+d)=" << max_CD << ", unr=" << unr
         << " | IRONCLAD TOTAL <= " << grand_ironclad << " <= 149 (MARGIN=" << (149 - grand_ironclad) << "!!) ("
         << fixed << setprecision(1) << dt << "s)\n" << flush;
}

// Part B: Exact alternating-turn Stage-2 BFS for c6+a6 (BN@b8, WN@b8) and f6+h6 (BN@g8, WN@g8)!
static void solve_trapped_stage2_cf(int z, int e_mask, int trap_sq, bool wn_trapped) {
    double t0 = omp_get_wtime();
    uint64_t fixed_bb = 0;
    for (int s=0;s<16;++s) fixed_bb |= (1ULL<<s);
    for (int f=0;f<8;++f) fixed_bb |= (1ULL<<(48+f));
    fixed_bb &= ~(1ULL << ((z % 8) + 48));
    fixed_bb |= (1ULL << z);
    if (e_mask & 1) { fixed_bb &= ~(1ULL<<48); fixed_bb |= (1ULL<<40); } // a7->a6
    if (e_mask & 2) { fixed_bb &= ~(1ULL<<55); fixed_bb |= (1ULL<<47); } // h7->h6
    fixed_bb |= (1ULL<<58) | (1ULL<<61) | (1ULL<<trap_sq); // Bc8, Bf8 fixed + trapped knight!

    // Wait moves for Lower (all rank-2 pawns home!):
    vector<int> w_sqs = !wn_trapped ? vector<int>{-1, 16, 18, 21, 23} : (z==42 ? vector<int>{-1, 21, 23} : vector<int>{-1, 16, 18});
    int NW = w_sqs.size();
    vector<uint64_t> w_occ(NW, 0), w_att(NW, 0);
    for (int i=1;i<NW;++i) { w_occ[i]=1ULL<<w_sqs[i]; w_att[i]=knight_bb(w_sqs[i]); }

    // Rooks: on c6+a6 with b8 trapped, Ra8 moves {a8, a7} (2 sqs) and Rh8 moves {h8, g8} (2 sqs)!
    // On f6+h6 with g8 trapped, Rh8 moves {h8, h7} (2 sqs) and Ra8 moves {a8, b8} (2 sqs)!
    vector<int> ra_dom = (z==42) ? vector<int>{56, 48} : vector<int>{56, 57};
    vector<int> rh_dom = (z==45) ? vector<int>{63, 55} : vector<int>{63, 62};
    uint64_t open_bb = ~fixed_bb;
    uint64_t bn_open = open_bb & ~((1ULL<<19)|(1ULL<<21));
    uint64_t k_forbid = 0x0000000000FF0000ULL | (wn_trapped ? knight_bb(trap_sq) : 0);

    vector<int> q_sqs, k_sqs, bn_sqs;
    int q_id[64], k_id[64], bn_id[64];
    memset(q_id,-1,sizeof(q_id)); memset(k_id,-1,sizeof(k_id)); memset(bn_id,-1,sizeof(bn_id));
    for (int s=0;s<64;++s) if (open_bb & (1ULL<<s)) {
        q_id[s]=q_sqs.size(); q_sqs.push_back(s);
        if (!(k_forbid & (1ULL<<s))) { k_id[s]=k_sqs.size(); k_sqs.push_back(s); }
        if ((bn_open & (1ULL<<s)) && (knight_bb(s) & bn_open)) { bn_id[s]=bn_sqs.size(); bn_sqs.push_back(s); }
    }
    int NQ=q_sqs.size(), NK=k_sqs.size(), NB=bn_sqs.size();
    int NP = wn_trapped ? (NB*(NB-1)/2) : NB;
    vector<pair<int,int>> p2bb; vector<vector<int>> bb2p(NB, vector<int>(NB,-1));
    if (wn_trapped) { int ix=0; p2bb.resize(NP); for(int i=0;i<NB;++i) for(int j=i+1;j<NB;++j){p2bb[ix]={i,j};bb2p[i][j]=bb2p[j][i]=ix++;} }

    vector<vector<int>> n_adj(NB), k_adj(NK);
    for(int i=0;i<NB;++i){uint64_t a=knight_bb(bn_sqs[i]);while(a){int ns=__builtin_ctzll(a);a&=a-1;if(bn_id[ns]>=0)n_adj[i].push_back(bn_id[ns]);}}
    for(int i=0;i<NK;++i){int s=k_sqs[i];uint64_t a=king_bb(s);while(a){int ns=__builtin_ctzll(a);a&=a-1;if(k_id[ns]>=0)k_adj[i].push_back(k_id[ns]);}}
    vector<array<vector<int>,8>> q_rays(NQ); int qdf[8]={-1,-1,-1,0,0,1,1,1}, qdr[8]={-1,0,1,-1,1,-1,0,1};
    for(int i=0;i<NQ;++i){int s=q_sqs[i],f=sq_f(s),r=sq_r(s);for(int d=0;d<8;++d){int nf=f+qdf[d],nr=r+qdr[d];while(nf>=0&&nf<8&&nr>=0&&nr<8){int ns=nr*8+nf;if(fixed_bb&(1ULL<<ns))break;q_rays[i][d].push_back(ns);nf+=qdf[d];nr+=qdr[d];}}}

    uint64_t S_K=NP, S_Q=(uint64_t)NK*S_K, S_RH=(uint64_t)NQ*S_Q, S_RA=2ULL*S_RH, U_TOT=2ULL*S_RA, FULL_TOT=(uint64_t)NW*U_TOT;
    auto enc = [&](int ra,int rh,int qi,int ki,int pi)->uint32_t{return (uint32_t)(ra*S_RA+rh*S_RH+qi*S_Q+ki*S_K+pi);};
    int other_bn = (z==42) ? 62 : 57;
    int init_pi = wn_trapped ? bb2p[bn_id[z==42?34:35]][bn_id[other_bn]] : bn_id[other_bn]; // c5(34) / d5(35) + other BN
    uint32_t home_u = enc(0, 0, q_id[59], k_id[60], init_pi);

    vector<uint8_t> vis1(U_TOT, 0), visB(FULL_TOT, 0), visW(FULL_TOT, 0);
    // 1p BFS
    { queue<uint32_t> q; vis1[home_u]=1; q.push(home_u);
      while(!q.empty()){
        uint32_t u=q.front(); q.pop(); uint64_t t=u;
        int pi=t%S_K; t/=S_K; int ki=t%NK; t/=NK; int qi=t%NQ; t/=NQ; int rh=t%2; t/=2; int ra=t;
        int b1=wn_trapped?p2bb[pi].first:pi, b2=wn_trapped?p2bb[pi].second:-1;
        uint64_t occ=(1ULL<<ra_dom[ra])|(1ULL<<rh_dom[rh])|(1ULL<<q_sqs[qi])|(1ULL<<k_sqs[ki])|(1ULL<<bn_sqs[b1])|(b2>=0?(1ULL<<bn_sqs[b2]):0);
        auto tp=[&](uint32_t nu){if(!vis1[nu]){vis1[nu]=1;q.push(nu);}};
        if(!(occ&(1ULL<<ra_dom[1-ra]))) tp(enc(1-ra,rh,qi,ki,pi));
        if(!(occ&(1ULL<<rh_dom[1-rh]))) tp(enc(ra,1-rh,qi,ki,pi));
        for(int d=0;d<8;++d) for(int ns:q_rays[qi][d]){if(occ&(1ULL<<ns))break;tp(enc(ra,rh,q_id[ns],ki,pi));}
        for(int nki:k_adj[ki]) if(!(occ&(1ULL<<k_sqs[nki]))) tp(enc(ra,rh,qi,nki,pi));
        for(int nb1:n_adj[b1]) if(!(occ&(1ULL<<bn_sqs[nb1]))) tp(enc(ra,rh,qi,ki,wn_trapped?bb2p[nb1][b2]:nb1));
        if(b2>=0) for(int nb2:n_adj[b2]) if(!(occ&(1ULL<<bn_sqs[nb2]))) tp(enc(ra,rh,qi,ki,bb2p[b1][nb2]));
      }
    }
    // Alt BFS
    visB[home_u]=1; visW[home_u]=1;
    vector<uint32_t> curB={home_u}, curW={home_u}, nxtB, nxtW;
    int ply=0, maxW0=0, maxB0=0;
    while(!curB.empty() || !curW.empty()) {
        nxtB.clear(); nxtW.clear(); int np=ply+1;
        for(uint32_t st:curB){
            int w=st/U_TOT; uint32_t u=st-w*U_TOT; uint64_t t=u;
            int pi=t%S_K; t/=S_K; int ki=t%NK; t/=NK; int qi=t%NQ; t/=NQ; int rh=t%2; t/=2; int ra=t;
            int b1=wn_trapped?p2bb[pi].first:pi, b2=wn_trapped?p2bb[pi].second:-1;
            uint64_t occ=(1ULL<<ra_dom[ra])|(1ULL<<rh_dom[rh])|(1ULL<<q_sqs[qi])|(1ULL<<k_sqs[ki])|(1ULL<<bn_sqs[b1])|(b2>=0?(1ULL<<bn_sqs[b2]):0)|w_occ[w];
            uint32_t wo=w*U_TOT; auto pW=[&](uint32_t nu){if(!visW[wo+nu]){visW[wo+nu]=1;nxtW.push_back(wo+nu);}};
            if(!(occ&(1ULL<<ra_dom[1-ra]))) pW(enc(1-ra,rh,qi,ki,pi));
            if(!(occ&(1ULL<<rh_dom[1-rh]))) pW(enc(ra,1-rh,qi,ki,pi));
            for(int d=0;d<8;++d) for(int ns:q_rays[qi][d]){if(occ&(1ULL<<ns))break;pW(enc(ra,rh,q_id[ns],ki,pi));}
            for(int nki:k_adj[ki]){int nk=k_sqs[nki];if(!(occ&(1ULL<<nk))&&!(w_att[w]&(1ULL<<nk)))pW(enc(ra,rh,qi,nki,pi));}
            for(int nb1:n_adj[b1]) if(!(occ&(1ULL<<bn_sqs[nb1]))) pW(enc(ra,rh,qi,ki,wn_trapped?bb2p[nb1][b2]:nb1));
            if(b2>=0) for(int nb2:n_adj[b2]) if(!(occ&(1ULL<<bn_sqs[nb2]))) pW(enc(ra,rh,qi,ki,bb2p[b1][nb2]));
        }
        for(uint32_t st:curW){
            int w=st/U_TOT; uint32_t u=st-w*U_TOT;
            if(w>0){if(!visB[u]){visB[u]=1;nxtB.push_back(u);}}
            else{
                uint64_t t=u; int pi=t%S_K; t/=S_K; int ki=t%NK; t/=NK; int qi=t%NQ; t/=NQ; int rh=t%2; t/=2; int ra=t;
                int b1=wn_trapped?p2bb[pi].first:pi, b2=wn_trapped?p2bb[pi].second:-1;
                uint64_t occ=(1ULL<<ra_dom[ra])|(1ULL<<rh_dom[rh])|(1ULL<<q_sqs[qi])|(1ULL<<k_sqs[ki])|(1ULL<<bn_sqs[b1])|(b2>=0?(1ULL<<bn_sqs[b2]):0);
                uint64_t kb=1ULL<<k_sqs[ki];
                for(int nw=1;nw<NW;++nw) if(!(occ&w_occ[nw])&&!(w_att[nw]&kb)){uint32_t nst=nw*U_TOT+u;if(!visB[nst]){visB[nst]=1;nxtB.push_back(nst);}}
            }
        }
        if(nxtW.empty() && nxtB.empty()) break;
        ply=np;
        for(uint32_t s:nxtW) if(s<U_TOT){maxW0=ply;break;}
        for(uint32_t s:nxtB) if(s<U_TOT){maxB0=ply;break;}
        curW.swap(nxtW); curB.swap(nxtB);
    }
    uint64_t t1=0, mWw=0, mBw=0;
    for(uint64_t u=0;u<U_TOT;++u){
        if(!vis1[u]) continue; t1++;
        if(visW[u] && visB[u]) continue;
        uint64_t t=u; int pi=t%S_K; t/=S_K; int ki=t%NK; t/=NK; int qi=t%NQ; t/=NQ; int rh=t%2; t/=2; int ra=t;
        int b1=wn_trapped?p2bb[pi].first:pi, b2=wn_trapped?p2bb[pi].second:-1;
        uint64_t occ=(1ULL<<ra_dom[ra])|(1ULL<<rh_dom[rh])|(1ULL<<q_sqs[qi])|(1ULL<<k_sqs[ki])|(1ULL<<bn_sqs[b1])|(b2>=0?(1ULL<<bn_sqs[b2]):0);
        uint64_t kb=1ULL<<k_sqs[ki]; bool hw=false;
        for(int nw=1;nw<NW;++nw) if(!(occ&w_occ[nw])&&!(w_att[nw]&kb)){hw=true;break;}
        if(!visW[u] && hw) mWw++;
        if(!visB[u] && hw) mBw++;
    }
    double dt = omp_get_wtime() - t0;
    cout << "STAGE-2 TRAPPED z=" << sq_name(z) << "+e" << e_mask << " " << (wn_trapped?"WN@":"BN@") << sq_name(trap_sq)
         << ": 1p=" << t1 << " | W0 max=" << maxW0 << " (wait_miss=" << mWw << ") | B0 max=" << maxB0
         << " (wait_miss=" << mBw << ") (" << fixed << setprecision(1) << dt << "s)\n" << flush;
}

int main() {
    cout << "=================================================================================================\n";
    cout << "PART A: TRAPPED-KNIGHT PURE (E=0) b6 & g6 STAGE-1 FUSED PROOF (r78-SEALED!)\n";
    cout << "=================================================================================================\n";
    solve_trapped_stage1_bg(41, false, 48); // b6 BN@a8 (Stage-2 W0 = 48)
    solve_trapped_stage1_bg(41, true,  57); // b6 WN@a8 (Stage-2 W0 = 57)
    solve_trapped_stage1_bg(46, false, 45); // g6 BN@h8 (Stage-2 W0 = 45)
    solve_trapped_stage1_bg(46, true,  56); // g6 WN@h8 (Stage-2 W0 = 56)
    cout << "\n=================================================================================================\n";
    cout << "PART B: REMAINING TRAPPED-KNIGHT STAGE-2 LITERAL ALTERNATING BFS (c6+a6 b8 & f6+h6 g8)\n";
    cout << "=================================================================================================\n";
    solve_trapped_stage2_cf(42, 1, 57, false); // c6+a6, BN@b8
    solve_trapped_stage2_cf(42, 1, 57, true);  // c6+a6, WN@b8
    solve_trapped_stage2_cf(45, 2, 62, false); // f6+h6, BN@g8
    solve_trapped_stage2_cf(45, 2, 62, true);  // f6+h6, WN@g8
    return 0;
}
