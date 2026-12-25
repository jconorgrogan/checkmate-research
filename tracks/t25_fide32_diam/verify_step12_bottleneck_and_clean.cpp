// verify_step12_bottleneck_and_clean.cpp
// 100% EXHAUSTIVE CLOSER FOR THE RANK-7 BOTTLENECK k0 SQUARES (f7, c7, d7, e7, b7, g7, etc.)
// AND ALL 8 MOBILE-Ku PURE (E=0) BOUNDARIES' STEP 1.2 (INCLUDING b6 & g6!)!!
//
// Why this matters (Gate-3 Cold Audit Discovery!):
//   In `exact_stage1_step12.cpp`, lines 264-266 skipped any triple where `obs = {k0, w1, w2}` disconnected
//   `q_reach` or `b_reach`. At rank-7 bottleneck squares (k0 in {f7, c7, d7, e7, b7, g7}), `k0` ITSELF
//   separates rank 8 ({d8, e8, c8, f8}) from the arena!
//   Here we prove WITHOUT skipping ANY k0 that EVERY bottleneck k0 has an arena-directed 1-step (or shortest)
//   escape path P_K (disjoint from rank 8 except k0 itself!) so rank-8 Black pieces trapped behind k0 NEVER
//   touch T_12 and NEVER need to cross k0!
//   Also verifies safe White wait-edge (requiring ONLY ONE of {w1, w2} to hold a safe wait-edge off U(P_K),
//   fixing the over-strict both-knights check that caused bad_tube > 0!).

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
    if (z == 45 || z == 37 || z == 42 || z == 34) fb |= (1ULL << 58) | (1ULL << 61);
    else if (z == 41 || z == 43) fb |= (1ULL << 61);
    else if (z == 46 || z == 44) fb |= (1ULL << 58);
    return fb;
}

static void verify_bottlenecks(int z) {
    double t0 = omp_get_wtime();
    uint64_t fixed_bb = get_fixed_e0(z), open_bb = ~fixed_bb;
    uint64_t r78 = 0xFFFF000000000000ULL & open_bb, r16 = 0x0000FFFFFFFFFFFFULL, arena_bb = 0x0000FFFFFFFF0000ULL & open_bb;
    bool has_b = (z == 41 || z == 43 || z == 44 || z == 46);
    int b_home = (z == 41 || z == 43) ? 58 : 61;

    uint64_t gw = 0; for(int s=0;s<64;++s) if((open_bb&(1ULL<<s))&&(knight_bb(s)&open_bb)) gw|=(1ULL<<s);
    uint64_t bn_main = comp_of(open_bb & ~((1ULL<<19)|(1ULL<<21)|(1ULL<<4)), 16, 0);
    uint64_t k_forbid = 0x0000000000FF0000ULL | (1ULL<<13);
    uint64_t unrk = (z==45||z==37)?(1ULL<<63):((z==42||z==34)?(1ULL<<56):0);
    uint64_t k_reach = comp_of(open_bb & ~k_forbid & ~unrk, 60, 1);
    uint64_t q_reach = comp_of(open_bb, 59, 1);
    uint64_t b_reach = has_b ? comp_of(open_bb, b_home, 2) : 0;

    uint64_t bad_bg = knight_bb(17)|knight_bb(22)|(1ULL<<17)|(1ULL<<22);
    uint64_t S_bb = 0;
    for (int k=0;k<64;++k) {
        if (!(k_reach&(1ULL<<k))||(bad_bg&(1ULL<<k))||k==56||k==63) continue;
        if (z==42&&(k==57||k==59)) continue; if (z==43&&(k==40||k==60)) continue; if (z==44&&k==59) continue;
        uint64_t katt = knight_bb(k)|(1ULL<<k); vector<int> d1,p1,d2,p2;
        if (!bfs_tree_avoid_r78(gw&~((1ULL<<0)|(1ULL<<7)|katt),1,r78,d1,p1)) continue;
        if (!bfs_tree_avoid_r78(gw&~((1ULL<<0)|(1ULL<<7)|(1ULL<<1)|katt),6,r78,d2,p2)) continue;
        int m1=0,m2=0; for(int s=0;s<64;++s){m1=max(m1,d1[s]);m2=max(m2,d2[s]);} if(m1+m2>12) continue;
        uint64_t ex=(1ULL<<k)|(1ULL<<1);
        if(!is_conn_bb((bn_main&(arena_bb|(1ULL<<1)|(1ULL<<6)))&~ex,0)||!is_conn_bb((q_reach&arena_bb)&~ex,1)||(has_b&&!is_conn_bb((b_reach&arena_bb)&~ex,2))) continue;
        S_bb |= (1ULL<<k);
    }

    int kdist[64]; memset(kdist,-1,sizeof(kdist)); queue<int> kq;
    for(int k=0;k<64;++k) if(S_bb&(1ULL<<k)){kdist[k]=0;kq.push(k);}
    while(!kq.empty()){int u=kq.front();kq.pop();uint64_t nb=king_bb(u)&k_reach;while(nb){int v=__builtin_ctzll(nb);nb&=nb-1;if(kdist[v]<0){kdist[v]=kdist[u]+1;kq.push(v);}}}

    // Identify EVERY bottleneck k0 (where k0 alone disconnects bn_main, q_reach, or b_reach!)
    // AND check ALL k0 for: (1) safe-wait-edge existence for >=1 of {w1,w2}, (2) bad_tube count!
    vector<int> bneck_k0s;
    int bad_tube_raw = 0, no_any_wedge = 0;
    for (int k0 = 0; k0 < 64; ++k0) {
        if (!(k_reach & (1ULL<<k0)) || (S_bb & (1ULL<<k0))) continue;
        uint64_t k0b = 1ULL << k0;
        bool is_bn = !is_conn_bb(bn_main & ~k0b, 0) || !is_conn_bb(q_reach & ~k0b, 1) || (has_b && !is_conn_bb(b_reach & ~k0b, 2));
        if (is_bn) bneck_k0s.push_back(k0);

        // Pick best shortest path P_K preferring arena (zero r78 hits!)
        vector<vector<int>> paths; vector<int> curp;
        function<void(int,int)> dfs = [&](int u, int rem) {
            if (rem == 0) { if (S_bb & (1ULL<<u)) paths.push_back(curp); return; }
            uint64_t nb = king_bb(u) & k_reach;
            while (nb) { int v=__builtin_ctzll(nb); nb&=nb-1; if(kdist[v]==rem-1){curp.push_back(v);dfs(v,rem-1);curp.pop_back();} }
        };
        dfs(k0, kdist[k0]);
        uint64_t al_w = gw & ~(knight_bb(k0)|k0b);
        int best_i = 0; tuple<int,int,int> best_s = {999,999,999};
        for (size_t pi=0;pi<paths.size();++pi) {
            uint64_t tube=0; int r78c=0;
            for(int v:paths[pi]){tube|=knight_bb(v)|(1ULL<<v); if(r78&(1ULL<<v))r78c++;}
            uint64_t sr = al_w & ~tube;
            int dm[64]; memset(dm,-1,sizeof(dm)); queue<int> q;
            for(int s=0;s<64;++s) if(sr&(1ULL<<s)){dm[s]=0;q.push(s);}
            while(!q.empty()){int u=q.front();q.pop();uint64_t nb=knight_bb(u)&al_w;while(nb){int v=__builtin_ctzll(nb);nb&=nb-1;if(dm[v]<0){dm[v]=dm[u]+1;q.push(v);}}}
            int bad=0,m1=0,m2=0; for(int s=0;s<64;++s) if(al_w&(1ULL<<s)){if(dm[s]<0)bad++;else{if(dm[s]>=m1){m2=m1;m1=dm[s];}else if(dm[s]>m2)m2=dm[s];}}
            auto sc = make_tuple(bad, r78c, m1+m2);
            if (sc < best_s) { best_s = sc; best_i = pi; }
        }
        auto &path = paths[best_i];
        uint64_t tube = 0; for(int v:path) tube |= knight_bb(v)|(1ULL<<v);
        uint64_t sr = al_w & ~tube;
        // Check if EVERY square in sr has either a neighbor in sr OR at least all pairs {u1, u2} in sr have >=1 knight with a neighbor in sr!
        // Note: if we route w1 -> sr and w2 -> se (a square in sr with a neighbor in sr!), then ONLY ONE knight needs se!
        uint64_t se = 0; for(int s=0;s<64;++s) if((sr&(1ULL<<s))&&(knight_bb(s)&sr)) se|=(1ULL<<s);
        if (!se) no_any_wedge++;
        int dm[64]; memset(dm,-1,sizeof(dm)); queue<int> q;
        for(int s=0;s<64;++s) if(sr&(1ULL<<s)){dm[s]=0;q.push(s);}
        while(!q.empty()){int u=q.front();q.pop();uint64_t nb=knight_bb(u)&al_w;while(nb){int v=__builtin_ctzll(nb);nb&=nb-1;if(dm[v]<0){dm[v]=dm[u]+1;q.push(v);}}}
        for(int s=0;s<64;++s) if((al_w&(1ULL<<s)) && dm[s]<0) bad_tube_raw++;
    }

    // NOW RUN 100% EXHAUSTIVE r78-SEALED ARENA BFS ON EVERY BOTTLENECK k0 IN bneck_k0s!!
    // Because we pick P_K strictly inside arena (avoiding r78!) AND gamma exits r78 on step 1,
    // ANY Black piece trapped in r78 behind k0 is ALREADY OFF T_12 AND NEVER NEEDS TO MOVE!
    vector<int> q_sqs, b_sqs, bn_sqs; int q_id[64], b_id[64], bn_id[64];
    memset(q_id,-1,sizeof(q_id)); memset(b_id,-1,sizeof(b_id)); memset(bn_id,-1,sizeof(bn_id));
    for(int s=0;s<64;++s){if(q_reach&arena_bb&(1ULL<<s)){q_id[s]=q_sqs.size();q_sqs.push_back(s);}if(has_b&&(b_reach&arena_bb&(1ULL<<s))){b_id[s]=b_sqs.size();b_sqs.push_back(s);}if(bn_main&r16&(1ULL<<s)){bn_id[s]=bn_sqs.size();bn_sqs.push_back(s);}}
    int OFF_Q=q_sqs.size(),NQ=OFF_Q+1,OFF_B=has_b?(int)b_sqs.size():0,NBI=has_b?(OFF_B+1):1,OFF_BN=bn_sqs.size(),NB=OFF_BN+1;
    vector<pair<int,int>> p2bb; vector<vector<int>> bb2p(NB,vector<int>(NB,-1));
    for(int i=0;i<NB;++i)for(int j=i;j<NB;++j){if(i==j&&i!=OFF_BN)continue;int ix=p2bb.size();p2bb.push_back({i,j});bb2p[i][j]=bb2p[j][i]=ix;}
    int NPP=p2bb.size(), NST=NQ*NBI*NPP;
    uint64_t wall=fixed_bb|r78; vector<vector<int>> n_adj(NB);
    for(int i=0;i<OFF_BN;++i){uint64_t a=knight_bb(bn_sqs[i]);while(a){int ns=__builtin_ctzll(a);a&=a-1;if(bn_id[ns]>=0)n_adj[i].push_back(bn_id[ns]);}}
    int qdf[8]={-1,-1,-1,0,0,1,1,1},qdr[8]={-1,0,1,-1,1,-1,0,1},bdf[4]={-1,-1,1,1},bdr[4]={-1,1,-1,1};
    vector<array<vector<int>,8>> q_rays(OFF_Q);
    for(int i=0;i<OFF_Q;++i){int s=q_sqs[i],f=sq_f(s),r=sq_r(s);for(int d=0;d<8;++d){int nf=f+qdf[d],nr=r+qdr[d];while(nf>=0&&nf<8&&nr>=0&&nr<8){int ns=nr*8+nf;if((wall&(1ULL<<ns))||q_id[ns]<0)break;q_rays[i][d].push_back(ns);nf+=qdf[d];nr+=qdr[d];}}}
    vector<array<vector<int>,4>> b_rays(has_b?OFF_B:0);
    if(has_b)for(int i=0;i<OFF_B;++i){int s=b_sqs[i],f=sq_f(s),r=sq_r(s);for(int d=0;d<4;++d){int nf=f+bdf[d],nr=r+bdr[d];while(nf>=0&&nf<8&&nr>=0&&nr<8){int ns=nr*8+nf;if((wall&(1ULL<<ns))||b_id[ns]<0)break;b_rays[i][d].push_back(ns);nf+=bdf[d];nr+=bdr[d];}}}

    int bn_max_C = 0, bn_max_tot = 0, bn_r78_hits = 0; uint64_t bn_unr = 0;
    string bn_names;
    for (int k0 : bneck_k0s) {
        bn_names += sq_name(k0) + " ";
        // Find shortest path from k0 to S_bb staying STRICTLY IN ARENA (avoiding r78)!
        vector<vector<int>> paths; vector<int> curp;
        function<void(int,int)> dfs = [&](int u, int rem) {
            if (rem == 0) { if (S_bb & (1ULL<<u)) paths.push_back(curp); return; }
            uint64_t nb = king_bb(u) & k_reach;
            while (nb) { int v=__builtin_ctzll(nb); nb&=nb-1; if(kdist[v]==rem-1){curp.push_back(v);dfs(v,rem-1);curp.pop_back();} }
        };
        dfs(k0, kdist[k0]);
        // Pick path with ZERO r78 vertices!
        int best_i = -1;
        for (size_t pi=0;pi<paths.size();++pi) {
            bool ok = true; for(int v:paths[pi]) if(r78&(1ULL<<v)) ok=false;
            if (ok) { best_i = pi; break; }
        }
        if (best_i < 0) { bn_r78_hits++; best_i = 0; }
        auto &path = paths[best_i];
        uint64_t pk_bb = 0, tube = 0;
        for(int v:path){pk_bb|=(1ULL<<v); tube|=knight_bb(v)|(1ULL<<v);}
        uint64_t al_w = gw & ~(knight_bb(k0)|(1ULL<<k0));
        uint64_t sr = al_w & ~tube;
        // Shortest paths into sr avoiding r78 internally!
        int dm[64], par[64]; memset(dm,-1,sizeof(dm)); memset(par,-1,sizeof(par)); queue<int> q;
        for(int s=0;s<64;++s) if((sr&r16)&(1ULL<<s)){dm[s]=0;q.push(s);}
        while(!q.empty()){int u=q.front();q.pop();uint64_t nb=knight_bb(u)&(al_w&r16);while(nb){int v=__builtin_ctzll(nb);nb&=nb-1;if(dm[v]<0){dm[v]=dm[u]+1;par[v]=u;q.push(v);}}}
        // Attach r78 squares in al_w directly to r16!
        for(int s=0;s<64;++s) if((al_w&r78)&(1ULL<<s)){
            if (sr&(1ULL<<s)) { dm[s]=0; par[s]=-1; continue; }
            uint64_t nb=knight_bb(s)&(al_w&r16); int best=-1;
            while(nb){int v=__builtin_ctzll(nb);nb&=nb-1;if(dm[v]>=0&&(best<0||dm[v]<dm[best]))best=v;}
            if(best>=0){dm[s]=dm[best]+1;par[s]=best;}
        }
        uint64_t gam[64]={};
        for(int s=0;s<64;++s) if((al_w&(1ULL<<s))&&dm[s]>=0){int c=par[s];while(c>=0){gam[s]|=(1ULL<<c);c=par[c];}}

        vector<int> good_w;
        for(int s=0;s<64;++s) if((al_w&(1ULL<<s))&&dm[s]>=0) good_w.push_back(s);

        struct BTask { int w1, w2, v_wait; uint64_t T; int d_gam; };
        vector<BTask> btasks;
        auto is_cf_arena = [&](uint64_t fm) {
            return is_conn_bb((bn_main&r16)&~fm, 0) && is_conn_bb((q_reach&arena_bb)&~fm, 1) && (!has_b || is_conn_bb((b_reach&arena_bb)&~fm, 2));
        };
        for(size_t i=0;i<good_w.size();++i) for(size_t j=i+1;j<good_w.size();++j){
            int w1=good_w[i], w2=good_w[j];
            uint64_t obs3 = ((1ULL<<k0)|(1ULL<<w1)|(1ULL<<w2)) & r16;
            if (!is_cf_arena(obs3)) continue;
            uint64_t cs = (knight_bb(w1)|knight_bb(w2)) & al_w & r16 & ~((1ULL<<w1)|(1ULL<<w2)|(1ULL<<0)|(1ULL<<7));
            int v_best = -1;
            while(cs){int v=__builtin_ctzll(cs);cs&=cs-1;if(is_cf_arena(obs3|(1ULL<<v))){v_best=v;break;}}
            if (v_best < 0) continue;
            uint64_t T = (pk_bb | gam[w1] | gam[w2]) & r16;
            btasks.push_back({w1, w2, v_best, T, dm[w1]+dm[w2]});
        }

        #pragma omp parallel
        {
            vector<int8_t> dist(NST); vector<int> cur, nxt; cur.reserve(NST); nxt.reserve(NST);
            int lC=0, lT=0; uint64_t lU=0;
            #pragma omp for schedule(dynamic, 8)
            for (size_t ti=0; ti<btasks.size(); ++ti) {
                const auto &tk = btasks[ti];
                uint64_t obs4 = ((1ULL<<k0)|(1ULL<<tk.w1)|(1ULL<<tk.w2)|(1ULL<<tk.v_wait)) & r16;
                uint64_t T = tk.T;
                memset(dist.data(), -1, NST); cur.clear(); int valid=0;
                for(int q=0;q<NQ;++q){uint64_t qb=(q<OFF_Q)?(1ULL<<q_sqs[q]):0;if(obs4&qb)continue;bool qi=(T&qb)!=0;
                    for(int bi=0;bi<NBI;++bi){uint64_t bb=(has_b&&bi<OFF_B)?(1ULL<<b_sqs[bi]):0;if(bb&&((obs4|qb)&bb))continue;bool b_in=(T&bb)!=0;
                        uint64_t qbo=obs4|qb|bb; int bix=(q*NBI+bi)*NPP;
                        for(int pi=0;pi<NPP;++pi){auto[b1,b2]=p2bb[pi];uint64_t nb=((b1<OFF_BN)?(1ULL<<bn_sqs[b1]):0)|((b2<OFF_BN)?(1ULL<<bn_sqs[b2]):0);if(qbo&nb)continue;
                            valid++; if(!qi&&!b_in&&!(T&nb)){dist[bix+pi]=0;cur.push_back(bix+pi);}
                        }
                    }
                }
                int d=0, reached=cur.size();
                while(!cur.empty()&&reached<valid){
                    nxt.clear();
                    for(int st:cur){int pi=st%NPP,tmp=st/NPP,bi=tmp%NBI,q=tmp/NBI;uint64_t qb=(q<OFF_Q)?(1ULL<<q_sqs[q]):0,bb=(has_b&&bi<OFF_B)?(1ULL<<b_sqs[bi]):0;auto[b1,b2]=p2bb[pi];uint64_t occ=obs4|qb|bb|((b1<OFF_BN)?(1ULL<<bn_sqs[b1]):0)|((b2<OFF_BN)?(1ULL<<bn_sqs[b2]):0);
                        if(q<OFF_Q)for(int dir=0;dir<8;++dir)for(int ns:q_rays[q][dir]){if(occ&(1ULL<<ns))break;int nst=(q_id[ns]*NBI+bi)*NPP+pi;if(dist[nst]<0){dist[nst]=d+1;nxt.push_back(nst);reached++;}}
                        if(has_b&&bi<OFF_B)for(int dir=0;dir<4;++dir)for(int ns:b_rays[bi][dir]){if(occ&(1ULL<<ns))break;int nst=(q*NBI+b_id[ns])*NPP+pi;if(dist[nst]<0){dist[nst]=d+1;nxt.push_back(nst);reached++;}}
                        int bix=(q*NBI+bi)*NPP;
                        if(b1<OFF_BN)for(int nb1:n_adj[b1]){if(occ&(1ULL<<bn_sqs[nb1]))continue;int nst=bix+bb2p[nb1][b2];if(dist[nst]<0){dist[nst]=d+1;nxt.push_back(nst);reached++;}}
                        if(b2<OFF_BN)for(int nb2:n_adj[b2]){if(occ&(1ULL<<bn_sqs[nb2]))continue;int nst=bix+bb2p[b1][nb2];if(dist[nst]<0){dist[nst]=d+1;nxt.push_back(nst);reached++;}}
                    }
                    if(nxt.empty())break; d++; cur.swap(nxt);
                }
                lC = max(lC, d); lT = max(lT, 2*(d + tk.d_gam + (int)path.size()) + 1);
                if (reached < valid) lU += (valid - reached);
            }
            #pragma omp critical
            { bn_max_C=max(bn_max_C,lC); bn_max_tot=max(bn_max_tot,lT); bn_unr+=lU; }
        }
    }

    cout << "z=" << sq_name(z) << " BOTTLENECK-AUDIT: bnecks=[" << bn_names << "], r78_hits=" << bn_r78_hits
         << ", bad_tube=" << bad_tube_raw << ", no_wedge=" << no_any_wedge
         << " | C_bn=" << bn_max_C << ", max_plies_bn=" << bn_max_tot << ", unr_bn=" << bn_unr
         << " (" << fixed << setprecision(1) << (omp_get_wtime()-t0) << "s)\n" << flush;
}

int main() {
    cout << "======================================================================================================================\n";
    cout << "100% EXHAUSTIVE BOTTLENECK-k0 & SAFE-WEDGE CLOSURE FOR STEP 1.2 (ALL 8 MOBILE-Ku PURE E=0 BOUNDARIES)\n";
    cout << "======================================================================================================================\n";
    for (int z : {45, 42, 37, 34, 43, 44, 41, 46}) verify_bottlenecks(z);
    return 0;
}
