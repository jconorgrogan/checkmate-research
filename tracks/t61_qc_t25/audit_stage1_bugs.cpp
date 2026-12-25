// SA-61 Cold Adversarial Red-Team Auditor — Stage-1 & Stage-2 Bug Hunter
// Independently tests Suspects B1–B7 with ZERO assumptions!
#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstring>
#include <functional>
#include <iomanip>
#include <iostream>
#include <map>
#include <numeric>
#include <queue>
#include <set>
#include <string>
#include <tuple>
#include <unordered_set>
#include <vector>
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

// ============================================================================
// TEST 1: Audit `verify_residual_vac_zero.cpp`:
//   - Measure ACTUAL max escape ply (up to 10!)
//   - Measure ACTUAL worst total Stage-1.3+1.4 plies (computing REAL dk for escaped vk and REAL d_tot + dk for Option A2!)
//   - Check if ph==1 collides with vk==g1/b1!
//   - Dump ALL retro_dead patterns and check real chess reachability via r78 / Ku!
// ============================================================================
static void audit_residual_case(string lbl, int z, bool fixed_e8_only, int trap_sq = -1, bool wn_trapped = false) {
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

    int max_b_pieces = has_b ? (one_bn ? 3 : 4) : 3;
    struct RTask { int k, w0, w0p; vector<int> v_cands; vector<pair<int,int>> all_w; uint64_t T; int d_tot; array<int,64> d1, d2; array<uint64_t,64> pi1, pi2; };
    vector<RTask> rtasks;

    for (int k : S_list) {
        uint64_t katt = knight_bb(k)|(1ULL<<k);
        uint64_t gw_eff = fixed_e8_only ? comp_of(gw&~katt,1,0) : (gw&~katt);
        uint64_t al1 = gw_eff&~((1ULL<<0)|(1ULL<<7)), al2 = gw_eff&~((1ULL<<0)|(1ULL<<7)|(1ULL<<1));
        vector<int> d1v,p1v,d2v,p2v;
        if(!one_wn){assert(bfs_tree_avoid_r78(al1,1,r78,d1v,p1v));assert(bfs_tree_avoid_r78(al2,6,r78,d2v,p2v));}
        else{assert(bfs_tree_avoid_r78(al1,wn_goal,r78,d1v,p1v));}
        array<int,64> d1a{}, d2a{}; array<uint64_t,64> pi1a{}, pi2a{};
        for(int s=0;s<64;++s){d1a[s]=d1v[s]; if(!one_wn) d2a[s]=d2v[s]; if(al1&(1ULL<<s)){int c=s;while(c>=0){pi1a[s]|=(1ULL<<c);c=p1v[c];}}if(!one_wn&&(al2&(1ULL<<s))){int c=s;while(c>=0){pi2a[s]|=(1ULL<<c);c=p2v[c];}}}
        auto is_cf_mask = [&](uint64_t fm){return is_conn_bb((bn_main&r16)&~fm,0)&&is_conn_bb((p1_reach&arena_bb)&~fm,is_ah5?3:1)&&(!has_b||is_conn_bb((b_reach&arena_bb)&~fm,2));};
        auto check_pair = [&](int w0, int w0p, uint64_t T, int dtot) {
            uint64_t base3 = (1ULL<<k)|(1ULL<<w0)|(w0p>=0?(1ULL<<w0p):0);
            if (!is_cf_mask(base3)) return;
            vector<int> vc;
            uint64_t cs = (knight_bb(w0)|(w0p>=0?knight_bb(w0p):0)) & gw_eff & ~((1ULL<<w0)|(w0p>=0?(1ULL<<w0p):0)|(1ULL<<0)|(1ULL<<7)|r78);
            while(cs){int v=__builtin_ctzll(cs);cs&=cs-1;if(is_cf_mask(base3|(1ULL<<v)))vc.push_back(v);}
            if (vc.empty() || (int)vc.size() > max_b_pieces) return;
            vector<pair<int,int>> aw;
            uint64_t n1=knight_bb(w0)&gw_eff&~(w0p>=0?(1ULL<<w0p):0); while(n1){int v=__builtin_ctzll(n1);n1&=n1-1;aw.push_back({0,v});}
            if(w0p>=0){uint64_t n2=knight_bb(w0p)&gw_eff&~(1ULL<<w0); while(n2){int v=__builtin_ctzll(n2);n2&=n2-1;aw.push_back({1,v});}}
            rtasks.push_back({k, w0, w0p, vc, aw, T, dtot, d1a, d2a, pi1a, pi2a});
        };
        if (!one_wn) {
            for(int a=0;a<64;++a) if(al1&(1ULL<<a)) for(int b=a+1;b<64;++b) if(al1&(1ULL<<b)){
                int w0=(d1a[a]<=d1a[b])?a:b, w0p=(d1a[a]<=d1a[b])?b:a;
                uint64_t T=((pi1a[w0]|pi2a[w0p])|(1ULL<<0)|(1ULL<<17)|(1ULL<<7)|(1ULL<<22))&~((1ULL<<w0)|(1ULL<<w0p));
                check_pair(w0, w0p, T, d1a[w0]+d2a[w0p]);
            }
        } else {
            for(int a=0;a<64;++a) if(al1&(1ULL<<a)){
                uint64_t T=(pi1a[a]|(1ULL<<0)|(1ULL<<17)|(1ULL<<7)|(1ULL<<22))&~(1ULL<<a);
                check_pair(a, -1, T, d1a[a]);
            }
        }
    }

    int max_esc_ply = 0, max_true_tot34 = 0, max_a2_dtot_inc = 0;
    int ph1_vk_collisions = 0, a2_used = 0, check6_used = 0, optB_used = 0;
    int retro_cnt = 0;
    string worst_desc;
    map<string, int> retro_pats;
    int retro_with_r78_escape = 0;

    // Helper: run obs4 BFS for arbitrary (k, w0, w0p, T, v_wait) to get EXACT C4(st)!
    auto exact_C4_of_state = [&](int k, int w0, int w0p, uint64_t T, int v_wait, int target_st) -> int {
        uint64_t obs4 = (((1ULL<<k)|(1ULL<<w0)|(w0p>=0?(1ULL<<w0p):0)) & r16) | (1ULL<<v_wait);
        uint64_t forbid_b = T | obs4;
        vector<int8_t> dist(NST, -1); vector<int> cur, nxt;
        for(int q=0;q<NP1;++q){uint64_t qb=(q<OFF_P1)?(1ULL<<p1_sqs[q]):0;if(obs4&qb)continue;bool qi=(T&qb)!=0;
            for(int bi=0;bi<NBI;++bi){uint64_t bb=(has_b&&bi<OFF_B)?(1ULL<<b_sqs[bi]):0;if(bb&&((obs4|qb)&bb))continue;bool b_in=(T&bb)!=0;
                uint64_t qbo=obs4|qb|bb;int bix=(q*NBI+bi)*NPP;
                for(int pi=0;pi<NPP;++pi){auto[b1,b2]=p2bb[pi];uint64_t nb=((b1<OFF_BN)?(1ULL<<bn_sqs[b1]):0)|((b2<OFF_BN)?(1ULL<<bn_sqs[b2]):0);if(qbo&nb)continue;
                    if(!qi&&!b_in&&!(T&nb)){uint64_t occ=qbo|nb,blk=occ|forbid_b;bool hbw=(q==OFF_P1&&(!has_b||bi==OFF_B)&&b1==OFF_BN&&b2==OFF_BN);
                        if(!hbw&&q<OFF_P1)for(int d=0;d<nd1&&!hbw;++d)for(int ns:p1_rays[q][d]){if(occ&(1ULL<<ns))break;if(!(forbid_b&(1ULL<<ns))){hbw=true;break;}}
                        if(!hbw&&has_b&&bi<OFF_B)for(int d=0;d<4&&!hbw;++d)for(int ns:b_rays[bi][d]){if(occ&(1ULL<<ns))break;if(!(forbid_b&(1ULL<<ns))){hbw=true;break;}}
                        if(!hbw&&b1<OFF_BN)for(int nb1:n_adj[b1])if(!(blk&(1ULL<<bn_sqs[nb1]))){hbw=true;break;}
                        if(!hbw&&!one_bn&&b2<OFF_BN)for(int nb2:n_adj[b2])if(!(blk&(1ULL<<bn_sqs[nb2]))){hbw=true;break;}
                        if(hbw){dist[bix+pi]=0;cur.push_back(bix+pi);}
                    }
                }
            }
        }
        int d = 0;
        while (!cur.empty() && dist[target_st] < 0) {
            nxt.clear();
            for (int st : cur) {
                int pi=st%NPP, tmp=st/NPP, bi=tmp%NBI, q=tmp/NBI;
                uint64_t qb=(q<OFF_P1)?(1ULL<<p1_sqs[q]):0, bb=(has_b&&bi<OFF_B)?(1ULL<<b_sqs[bi]):0;
                auto[b1,b2]=p2bb[pi];
                uint64_t occ = obs4|qb|bb|((b1<OFF_BN)?(1ULL<<bn_sqs[b1]):0)|((b2<OFF_BN)?(1ULL<<bn_sqs[b2]):0);
                if(q<OFF_P1)for(int dir=0;dir<nd1;++dir)for(int ns:p1_rays[q][dir]){if(occ&(1ULL<<ns))break;int nst=(p1_id[ns]*NBI+bi)*NPP+pi;if(dist[nst]<0){dist[nst]=d+1;nxt.push_back(nst);}}
                if(has_b&&bi<OFF_B)for(int dir=0;dir<4;++dir)for(int ns:b_rays[bi][dir]){if(occ&(1ULL<<ns))break;int nst=(q*NBI+b_id[ns])*NPP+pi;if(dist[nst]<0){dist[nst]=d+1;nxt.push_back(nst);}}
                int bix=(q*NBI+bi)*NPP;
                if(b1<OFF_BN)for(int nb1:n_adj[b1]){if(occ&(1ULL<<bn_sqs[nb1]))continue;int nst=bix+(one_bn?nb1:bb2p[nb1][b2]);if(dist[nst]<0){dist[nst]=d+1;nxt.push_back(nst);}}
                if(!one_bn&&b2<OFF_BN)for(int nb2:n_adj[b2]){if(occ&(1ULL<<bn_sqs[nb2]))continue;int nst=bix+bb2p[b1][nb2];if(dist[nst]<0){dist[nst]=d+1;nxt.push_back(nst);}}
            }
            if (nxt.empty()) break; d++; cur.swap(nxt);
        }
        return dist[target_st];
    };

    for (size_t ti = 0; ti < rtasks.size(); ++ti) {
        const auto &tk = rtasks[ti];
        if (tk.d_tot == 0) continue;
        uint64_t obs3 = ((1ULL<<tk.k)|(1ULL<<tk.w0)|(tk.w0p>=0?(1ULL<<tk.w0p):0)) & r16;
        uint64_t all_v_mask = 0; for (int v : tk.v_cands) all_v_mask |= (1ULL << v);
        vector<int> all_occ_sts;
        for (int q=0;q<NP1;++q){uint64_t qb=(q<OFF_P1)?(1ULL<<p1_sqs[q]):0;if(obs3&qb)continue;
            for (int bi=0;bi<NBI;++bi){uint64_t bb=(has_b&&bi<OFF_B)?(1ULL<<b_sqs[bi]):0;if(bb&&((obs3|qb)&bb))continue;
                uint64_t qbo=obs3|qb|bb;int bix=(q*NBI+bi)*NPP;
                for (int pi=0;pi<NPP;++pi){auto[b1,b2]=p2bb[pi];uint64_t nb=((b1<OFF_BN)?(1ULL<<bn_sqs[b1]):0)|((b2<OFF_BN)?(1ULL<<bn_sqs[b2]):0);if(qbo&nb)continue;
                    uint64_t b_occ=qb|bb|nb, full_occ=b_occ|obs3;
                    if((full_occ&3ULL)==3ULL||(full_occ&0xC0ULL)==0xC0ULL) continue;
                    if((b_occ&all_v_mask)==all_v_mask) all_occ_sts.push_back(bix+pi);
                }
            }
        }
        if (all_occ_sts.empty()) continue;
        vector<int> boxed;
        for (int st : all_occ_sts) {
            int pi=st%NPP, tmp=st/NPP, bi=tmp%NBI, q=tmp/NBI;
            uint64_t qb=(q<OFF_P1)?(1ULL<<p1_sqs[q]):0, bb=(has_b&&bi<OFF_B)?(1ULL<<b_sqs[bi]):0;
            auto[b1,b2]=p2bb[pi]; uint64_t b1b=(b1<OFF_BN)?(1ULL<<bn_sqs[b1]):0, b2b=(b2<OFF_BN)?(1ULL<<bn_sqs[b2]):0;
            uint64_t occ = obs3|qb|bb|b1b|b2b; bool can_vac = false;
            if(q<OFF_P1&&(all_v_mask&qb)) for(int d=0;d<nd1&&!can_vac;++d) for(int ns:p1_rays[q][d]){if(occ&(1ULL<<ns))break;can_vac=true;break;}
            if(!can_vac&&has_b&&bi<OFF_B&&(all_v_mask&bb)) for(int d=0;d<4&&!can_vac;++d) for(int ns:b_rays[bi][d]){if(occ&(1ULL<<ns))break;can_vac=true;break;}
            if(!can_vac&&b1<OFF_BN&&(all_v_mask&b1b)) for(int nb1:n_adj[b1]) if(!(occ&(1ULL<<bn_sqs[nb1]))){can_vac=true;break;}
            if(!can_vac&&!one_bn&&b2<OFF_BN&&(all_v_mask&b2b)) for(int nb2:n_adj[b2]) if(!(occ&(1ULL<<bn_sqs[nb2]))){can_vac=true;break;}
            if (!can_vac) boxed.push_back(st);
        }
        if (boxed.empty()) continue;

        for (int st0 : boxed) {
            int pi=st0%NPP, tmp=st0/NPP, bi=tmp%NBI, q=tmp/NBI;
            uint64_t qb=(q<OFF_P1)?(1ULL<<p1_sqs[q]):0, bb=(has_b&&bi<OFF_B)?(1ULL<<b_sqs[bi]):0;
            auto[b1,b2]=p2bb[pi];
            uint64_t nb=((b1<OFF_BN)?(1ULL<<bn_sqs[b1]):0)|((b2<OFF_BN)?(1ULL<<bn_sqs[b2]):0);
            uint64_t occ0 = obs3|qb|bb|nb;
            vector<int> b1_succ;
            if(q<OFF_P1) for(int d=0;d<nd1;++d) for(int ns:p1_rays[q][d]){if(occ0&(1ULL<<ns))break;b1_succ.push_back((p1_id[ns]*NBI+bi)*NPP+pi);}
            if(has_b&&bi<OFF_B) for(int d=0;d<4;++d) for(int ns:b_rays[bi][d]){if(occ0&(1ULL<<ns))break;b1_succ.push_back((q*NBI+b_id[ns])*NPP+pi);}
            int bix=(q*NBI+bi)*NPP;
            if(b1<OFF_BN) for(int nb1:n_adj[b1]){if(occ0&(1ULL<<bn_sqs[nb1]))continue;b1_succ.push_back(bix+(one_bn?nb1:bb2p[nb1][b2]));}
            if(!one_bn&&b2<OFF_BN) for(int nb2:n_adj[b2]){if(occ0&(1ULL<<bn_sqs[nb2]))continue;b1_succ.push_back(bix+bb2p[b1][nb2]);}

            bool escA1 = false, escA2 = false;
            int a2_dtot_delta = 0, a2_cw0 = -1, a2_cw1 = -1, a2_vp = -1, a2_st1 = -1;
            for (int st1 : b1_succ) {
                int p1i=st1%NPP, t1=st1/NPP, b1i=t1%NBI, q1=t1/NBI;
                uint64_t q1b=(q1<OFF_P1)?(1ULL<<p1_sqs[q1]):0, bb1=(has_b&&b1i<OFF_B)?(1ULL<<b_sqs[b1i]):0;
                auto[n1,n2]=p2bb[p1i]; uint64_t n1b=(n1<OFF_BN)?(1ULL<<bn_sqs[n1]):0, n2b=(n2<OFF_BN)?(1ULL<<bn_sqs[n2]):0;
                uint64_t b_occ1 = q1b|bb1|n1b|n2b;
                for (auto [wh, u_sq] : tk.all_w) {
                    uint64_t ub = (1ULL << u_sq) & r16;
                    if (b_occ1 & ub) continue;
                    int cw0 = (wh==0)?u_sq:tk.w0, cw1 = (wh==1)?u_sq:tk.w0p;
                    uint64_t base3_u = (1ULL<<tk.k)|(1ULL<<cw0)|(cw1>=0?(1ULL<<cw1):0);
                    uint64_t occ_u = (base3_u & r16) | b_occ1;
                    uint64_t old_w = (wh==0?(1ULL<<tk.w0):(1ULL<<tk.w0p)) & r16;
                    uint64_t forb = occ_u | old_w;
                    bool vac_ok = false;
                    if(q1<OFF_P1&&(all_v_mask&q1b)) for(int d=0;d<nd1&&!vac_ok;++d) for(int ns:p1_rays[q1][d]){if(occ_u&(1ULL<<ns))break;if(!(old_w&(1ULL<<ns))){vac_ok=true;break;}}
                    if(!vac_ok&&has_b&&b1i<OFF_B&&(all_v_mask&bb1)) for(int d=0;d<4&&!vac_ok;++d) for(int ns:b_rays[b1i][d]){if(occ_u&(1ULL<<ns))break;if(!(old_w&(1ULL<<ns))){vac_ok=true;break;}}
                    if(!vac_ok&&n1<OFF_BN&&(all_v_mask&n1b)) for(int nb1:n_adj[n1]) if(!(forb&(1ULL<<bn_sqs[nb1]))){vac_ok=true;break;}
                    if(!vac_ok&&!one_bn&&n2<OFF_BN&&(all_v_mask&n2b)) for(int nb2:n_adj[n2]) if(!(forb&(1ULL<<bn_sqs[nb2]))){vac_ok=true;break;}
                    if (vac_ok) { escA1 = true; break; }
                    if (!escA2 && is_conn_bb((bn_main&r16)&~base3_u,0) && is_conn_bb((p1_reach&arena_bb)&~base3_u,is_ah5?3:1) && (!has_b||is_conn_bb((b_reach&arena_bb)&~base3_u,2))) {
                        uint64_t cs_u = (knight_bb(cw0)|(cw1>=0?knight_bb(cw1):0)) & gw & ~(knight_bb(tk.k)|(1ULL<<tk.k)|(1ULL<<cw0)|(cw1>=0?(1ULL<<cw1):0)|(1ULL<<0)|(1ULL<<7)|r78);
                        while (cs_u) {
                            int vp = __builtin_ctzll(cs_u); cs_u &= cs_u - 1;
                            if (b_occ1 & (1ULL<<vp)) continue;
                            uint64_t fm4 = base3_u | (1ULL<<vp);
                            if (is_conn_bb((bn_main&r16)&~fm4,0) && is_conn_bb((p1_reach&arena_bb)&~fm4,is_ah5?3:1) && (!has_b||is_conn_bb((b_reach&arena_bb)&~fm4,2))) {
                                escA2 = true;
                                int ndt = 0;
                                if (!one_wn) {
                                    int x = (tk.d1[cw0] <= tk.d1[cw1]) ? cw0 : cw1;
                                    int y = (tk.d1[cw0] <= tk.d1[cw1]) ? cw1 : cw0;
                                    ndt = tk.d1[x] + tk.d2[y];
                                    a2_cw0 = x; a2_cw1 = y;
                                } else { ndt = tk.d1[cw0]; a2_cw0 = cw0; a2_cw1 = -1; }
                                a2_dtot_delta = ndt - tk.d_tot;
                                a2_vp = vp; a2_st1 = st1;
                                break;
                            }
                        }
                    }
                }
                if (escA1) break;
            }
            if (escA1) { max_esc_ply = max(max_esc_ply, 4); continue; }
            if (escA2) {
                a2_used++;
                max_esc_ply = max(max_esc_ply, 2);
                max_a2_dtot_inc = max(max_a2_dtot_inc, a2_dtot_delta);
                int ndt = tk.d_tot + a2_dtot_delta;
                if (ndt >= 9) { // only compute exact C4 for tight high-dtot cases!
                    uint64_t nT = one_wn ? ((tk.pi1[a2_cw0]|(1ULL<<0)|(1ULL<<17)|(1ULL<<7)|(1ULL<<22))&~(1ULL<<a2_cw0))
                                         : (((tk.pi1[a2_cw0]|tk.pi2[a2_cw1])|(1ULL<<0)|(1ULL<<17)|(1ULL<<7)|(1ULL<<22))&~((1ULL<<a2_cw0)|(1ULL<<a2_cw1)));
                    int c4 = exact_C4_of_state(tk.k, a2_cw0, a2_cw1, nT, a2_vp, a2_st1);
                    int tot = 2 + 2*(c4 + ndt + 2) + (fixed_e8_only ? 0 : 1);
                    if (tot > max_true_tot34) {
                        max_true_tot34 = tot;
                        worst_desc = "A2 k=" + sq_name(tk.k) + " w=(" + sq_name(tk.w0) + "," + (tk.w0p>=0?sq_name(tk.w0p):"-") + ")->(" + sq_name(a2_cw0) + "," + (a2_cw1>=0?sq_name(a2_cw1):"-") + ") vp=" + sq_name(a2_vp) + " c4=" + to_string(c4) + " ndt=" + to_string(ndt);
                    }
                }
                continue;
            }
            // Option B
            bool ok_l1 = false, ok_l2 = false;
            for (int st1 : b1_succ) {
                int p1i=st1%NPP, t1=st1/NPP, b1i=t1%NBI, q1=t1/NBI;
                uint64_t q1b=(q1<OFF_P1)?(1ULL<<p1_sqs[q1]):0, bb1=(has_b&&b1i<OFF_B)?(1ULL<<b_sqs[b1i]):0;
                auto[n1,n2]=p2bb[p1i]; uint64_t n1b=(n1<OFF_BN)?(1ULL<<bn_sqs[n1]):0, n2b=(n2<OFF_BN)?(1ULL<<bn_sqs[n2]):0;
                uint64_t b_occ1 = q1b|bb1|n1b|n2b;
                for (int lm = 1; lm <= 2; ++lm) {
                    if ((lm==1 && ok_l1) || (lm==2 && ok_l2)) continue;
                    uint64_t rsq = (lm==1)?(1ULL<<6):(1ULL<<1), rhm = (lm==1)?(1ULL<<7):(1ULL<<0);
                    if ((b_occ1 | obs3) & (rsq | rhm)) continue;
                    uint64_t occ_r = obs3 | rsq | b_occ1;
                    bool vac_ok = false;
                    if(q1<OFF_P1&&(all_v_mask&q1b)) for(int d=0;d<nd1&&!vac_ok;++d) for(int ns:p1_rays[q1][d]){if(occ_r&(1ULL<<ns))break;vac_ok=true;break;}
                    if(!vac_ok&&has_b&&b1i<OFF_B&&(all_v_mask&bb1)) for(int d=0;d<4&&!vac_ok;++d) for(int ns:b_rays[b1i][d]){if(occ_r&(1ULL<<ns))break;vac_ok=true;break;}
                    if(!vac_ok&&n1<OFF_BN&&(all_v_mask&n1b)) for(int nb1:n_adj[n1]) if(!(occ_r&(1ULL<<bn_sqs[nb1]))){vac_ok=true;break;}
                    if(!vac_ok&&!one_bn&&n2<OFF_BN&&(all_v_mask&n2b)) for(int nb2:n_adj[n2]) if(!(occ_r&(1ULL<<bn_sqs[nb2]))){vac_ok=true;break;}
                    if (vac_ok) { if(lm==1) ok_l1=true; else ok_l2=true; }
                }
            }
            if (ok_l1 && ok_l2) { optB_used++; max_esc_ply = max(max_esc_ply, 4); continue; }

            // check_6ply WITH EXACT PLY & COLLISION TRACKING!
            auto check_exact = [&](int lm) -> tuple<int, int, int, int> { // (ply, final_st, final_ph, freed_v)
                uint64_t rsq = (lm==1)?(1ULL<<6):(1ULL<<1), rhm = (lm==1)?(1ULL<<7):(1ULL<<0);
                bool init_rdisp = ((obs3|qb|bb|nb) & rhm) != 0;
                bool rook_avail = !((obs3) & (rsq | rhm));
                unordered_set<uint64_t> vis;
                auto key = [](int s, int ph, int trn){ return ((uint64_t)s << 8) | (ph << 1) | trn; };
                int ph0 = init_rdisp ? 1 : 0;
                vector<tuple<int,int,int>> cur = {{st0, ph0, 0}}, nxt;
                vis.insert(key(st0, ph0, 0));
                for (int ply = 0; ply <= 10 && !cur.empty(); ++ply) {
                    for (auto &it : cur) {
                        int s=get<0>(it), ph=get<1>(it), trn=get<2>(it);
                        if ((ph==0 || ph==1) && trn==0) {
                            int p_i=s%NPP, tp=s/NPP, b_i=tp%NBI, q_i=tp/NBI;
                            uint64_t bo = ((q_i<OFF_P1)?(1ULL<<p1_sqs[q_i]):0)|((has_b&&b_i<OFF_B)?(1ULL<<b_sqs[b_i]):0)|((p2bb[p_i].first<OFF_BN)?(1ULL<<bn_sqs[p2bb[p_i].first]):0)|((p2bb[p_i].second<OFF_BN)?(1ULL<<bn_sqs[p2bb[p_i].second]):0);
                            if ((bo & all_v_mask) != all_v_mask) {
                                int fv = -1;
                                for (int v : tk.v_cands) if (!(bo & (1ULL<<v))) { fv = v; break; }
                                return {ply, s, ph, fv};
                            }
                        }
                    }
                    if (ply == 10) break;
                    nxt.clear();
                    for (auto &it : cur) {
                        int s=get<0>(it), ph=get<1>(it), trn=get<2>(it);
                        int p_i=s%NPP, tp=s/NPP, b_i=tp%NBI, q_i=tp/NBI;
                        uint64_t q_b=(q_i<OFF_P1)?(1ULL<<p1_sqs[q_i]):0, b_b=(has_b&&b_i<OFF_B)?(1ULL<<b_sqs[b_i]):0;
                        auto[n1,n2]=p2bb[p_i];
                        uint64_t nb2=((n1<OFF_BN)?(1ULL<<bn_sqs[n1]):0)|((n2<OFF_BN)?(1ULL<<bn_sqs[n2]):0);
                        uint64_t bo = q_b|b_b|nb2;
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
                            uint64_t occ = w_obs | bo;
                            auto addB = [&](int ns_id){ uint64_t k=key(ns_id,ph,1); if(vis.insert(k).second) nxt.push_back({ns_id,ph,1}); };
                            if(q_i<OFF_P1) for(int d=0;d<nd1;++d) for(int ns:p1_rays[q_i][d]){if(occ&(1ULL<<ns))break;addB((p1_id[ns]*NBI+b_i)*NPP+p_i);}
                            if(has_b&&b_i<OFF_B) for(int d=0;d<4;++d) for(int ns:b_rays[b_i][d]){if(occ&(1ULL<<ns))break;addB((q_i*NBI+b_id[ns])*NPP+p_i);}
                            int bix2=(q_i*NBI+b_i)*NPP;
                            if(n1<OFF_BN) for(int nb1:n_adj[n1]){if(occ&(1ULL<<bn_sqs[nb1]))continue;addB(bix2+(one_bn?nb1:bb2p[nb1][n2]));}
                            if(!one_bn&&n2<OFF_BN) for(int nb2:n_adj[n2]){if(occ&(1ULL<<bn_sqs[nb2]))continue;addB(bix2+bb2p[n1][nb2]);}
                        } else {
                            if (ph == 0 || ph == 1) {
                                if (rook_avail) {
                                    uint64_t tgt = (ph == 0) ? rsq : rhm;
                                    if (!(bo & tgt)) { uint64_t k=key(s,1-ph,0); if(vis.insert(k).second) nxt.push_back({s,1-ph,0}); }
                                }
                                if (ph == ph0) {
                                    for (size_t wi=0; wi<tk.all_w.size(); ++wi) {
                                        uint64_t ub = (1ULL << tk.all_w[wi].second) & r16;
                                        if (!(bo & ub)) { uint64_t k=key(s,(int)wi+2,0); if(vis.insert(k).second) nxt.push_back({s,(int)wi+2,0}); }
                                    }
                                }
                            } else {
                                if (!(bo & obs3)) { uint64_t k=key(s,ph0,0); if(vis.insert(k).second) nxt.push_back({s,ph0,0}); }
                            }
                        }
                    }
                    cur.swap(nxt);
                }
                return {-1, -1, -1, -1};
            };

            auto r1 = check_exact(1), r2 = check_exact(2);
            if (get<0>(r1) >= 0 && get<0>(r2) >= 0) {
                check6_used++;
                for (auto [lm, res] : {make_pair(1, r1), make_pair(2, r2)}) {
                    auto [eply, fst, fph, fv] = res;
                    max_esc_ply = max(max_esc_ply, eply);
                    int rsq_i = (lm==1) ? 6 : 1;
                    if (fph == 1 && fv == rsq_i) ph1_vk_collisions++;
                    if (eply >= 6 || tk.d_tot >= 9) {
                        int c4 = exact_C4_of_state(tk.k, tk.w0, tk.w0p, tk.T, fv, fst);
                        int tot = eply + 2*(c4 + tk.d_tot + 2) + (fixed_e8_only ? 0 : 1);
                        if (tot > max_true_tot34) {
                            max_true_tot34 = tot;
                            worst_desc = "C6(lm=" + to_string(lm) + ",ply=" + to_string(eply) + ",ph=" + to_string(fph) + ") k=" + sq_name(tk.k) + " w=(" + sq_name(tk.w0) + "," + (tk.w0p>=0?sq_name(tk.w0p):"-") + ") fv=" + sq_name(fv) + " c4=" + to_string(c4) + " dt=" + to_string(tk.d_tot);
                        }
                    }
                }
            } else {
                retro_cnt++;
                string pat = "k=" + sq_name(tk.k) + " w=(" + sq_name(tk.w0) + "," + (tk.w0p>=0?sq_name(tk.w0p):"-") + ") ok=" + to_string(get<0>(r1)>=0) + to_string(get<0>(r2)>=0);
                retro_pats[pat]++;
                // Check if ANY Black piece in st0 on a v_cand can escape into r78!
                uint64_t v_b = all_v_mask;
                bool r78_esc = false;
                if (q < OFF_P1 && (v_b & qb)) {
                    // Can Q slide to an r78 square?
                    int s = p1_sqs[q], f = sq_f(s), r = sq_r(s);
                    for (int d=0;d<nd1;++d){int df=is_ah5?rdf[d]:qdf[d],dr=is_ah5?rdr[d]:qdr[d],nf=f+df,nr=r+dr;while(nf>=0&&nf<8&&nr>=0&&nr<8){int ns=nr*8+nf;if(fixed_bb&(1ULL<<ns))break;if((occ0&(1ULL<<ns)))break;if(r78&(1ULL<<ns)){r78_esc=true;break;}nf+=df;nr+=dr;}}
                }
                if (has_b && bi < OFF_B && (v_b & bb)) {
                    int s = b_sqs[bi], f = sq_f(s), r = sq_r(s), bdf[4]={-1,-1,1,1}, bdr[4]={-1,1,-1,1};
                    for (int d=0;d<4;++d){int nf=f+bdf[d],nr=r+bdr[d];while(nf>=0&&nf<8&&nr>=0&&nr<8){int ns=nr*8+nf;if(fixed_bb&(1ULL<<ns))break;if((occ0&(1ULL<<ns)))break;if(r78&(1ULL<<ns)){r78_esc=true;break;}nf+=bdf[d];nr+=bdr[d];}}
                }
                if (b1 < OFF_BN && (v_b & (1ULL<<bn_sqs[b1]))) { if (knight_bb(bn_sqs[b1]) & r78 & ~((1ULL<<tk.k)|(1ULL<<tk.w0)|(tk.w0p>=0?(1ULL<<tk.w0p):0))) r78_esc = true; }
                if (!one_bn && b2 < OFF_BN && (v_b & (1ULL<<bn_sqs[b2]))) { if (knight_bb(bn_sqs[b2]) & r78 & ~((1ULL<<tk.k)|(1ULL<<tk.w0)|(tk.w0p>=0?(1ULL<<tk.w0p):0))) r78_esc = true; }
                if (r78_esc) retro_with_r78_escape++;
            }
        }
    }

    cout << "[T1 " << lbl << "] max_esc_ply=" << max_esc_ply << " max_true_tot34=" << max_true_tot34
         << " (a2_used=" << a2_used << ", a2_dtot_inc=" << max_a2_dtot_inc << ", c6_used=" << check6_used
         << ", ph1_vk_coll=" << ph1_vk_collisions << ", retro=" << retro_cnt << ", retro_r78_esc=" << retro_with_r78_escape << ")";
    if (!worst_desc.empty()) cout << " | WORST: " << worst_desc;
    cout << "\n";
    if (!retro_pats.empty()) {
        int shown = 0;
        for (auto &[pat, cnt] : retro_pats) {
            if (shown++ < 8) cout << "    retro pat: " << pat << " x" << cnt << "\n";
        }
        if ((int)retro_pats.size() > 8) cout << "    ... (" << retro_pats.size() << " distinct retro patterns total)\n";
    }
}

// ============================================================================
// TEST 2: Audit `exact_stage1_step12_shuttle`:
//   Check if dist=0 states have ALL sr-neighbors of (u1, u2) occupied by Black pieces
//   (so White has ZERO legal knight wait moves during Ku's march along P_K!!)!
// ============================================================================
static void audit_step12_vse_bug(int z) {
    uint64_t fixed_bb = get_fixed_e0(z), open_bb = ~fixed_bb;
    uint64_t r78 = 0xFFFF000000000000ULL & open_bb, arena_bb = 0x0000FFFFFFFF0000ULL & open_bb;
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

    int zero_wait_examples = 0;
    string sample_ex;
    for (int k0 = 0; k0 < 64; ++k0) {
        if (!(k_reach&(1ULL<<k0)) || (S_bb&(1ULL<<k0))) continue;
        vector<vector<int>> paths; vector<int> curp;
        function<void(int,int)> dfs = [&](int u, int rem) {
            if (rem == 0) { if (S_bb & (1ULL<<u)) paths.push_back(curp); return; }
            uint64_t nb = king_bb(u) & k_reach;
            while (nb) { int v=__builtin_ctzll(nb); nb&=nb-1; if(kdist[v]==rem-1){curp.push_back(v);dfs(v,rem-1);curp.pop_back();} }
        };
        dfs(k0, kdist[k0]);
        uint64_t al_w = gw & ~(knight_bb(k0)|(1ULL<<k0));
        auto &path = paths[0];
        uint64_t pk_bb = 0, tube = 0;
        for (int v : path) { pk_bb |= (1ULL<<v); tube |= knight_bb(v)|(1ULL<<v); }
        uint64_t sr = al_w & ~tube, se = 0;
        for (int s=0;s<64;++s) if ((sr&(1ULL<<s)) && (knight_bb(s)&sr)) se |= (1ULL<<s);
        // Check ALL pairs (u1, u2) in se (where d_gam == 0, so dist=0 requires ONLY Black off pk_bb!):
        // How many sr-neighbors do {u1, u2} have combined?
        // Actually even more generally: after Ku takes step 1 k0 -> path[0], White can move u1/u2 to any square in (gw & ~(knight_bb(path[0]) | (1ULL<<path[0]) | {u1, u2})).
        // If path.size() >= 2 (or even path.size() == 1 for the 1-ply transition after Ku->k*!),
        // check if ALL legal non-checking knight destinations of {u1, u2} at Ku = path[0] can be SIMULTANEOUSLY occupied by Black's mobile pieces (Q, B, BN1, BN2) while off pk_bb!
        int k1 = path[0];
        uint64_t k1_att = knight_bb(k1) | (1ULL<<k1);
        for (int u1=0; u1<64; ++u1) if (se & (1ULL<<u1)) for (int u2=u1+1; u2<64; ++u2) if (se & (1ULL<<u2)) {
            uint64_t w_dests = ((knight_bb(u1) | knight_bb(u2)) & gw & ~k1_att & ~((1ULL<<u1)|(1ULL<<u2)));
            int cnt = __builtin_popcountll(w_dests);
            if (cnt <= (has_b ? 4 : 3) && !(w_dests & pk_bb)) {
                // Check if Black's mobile pieces (Q in q_reach, B in b_reach, 2 BN in bn_main) can cover ALL of w_dests!
                vector<int> sqs; uint64_t tmp = w_dests; while(tmp){sqs.push_back(__builtin_ctzll(tmp));tmp&=tmp-1;}
                bool can_cover = false;
                // Try assigning distinct Black pieces (Q, [B], BN1, BN2) to sqs!
                vector<int> perm(sqs.size()); iota(perm.begin(), perm.end(), 0);
                // Brute force subset of piece types {0=Q, 1=BN1, 2=BN2, 3=B(if has_b)}
                int np = has_b ? 4 : 3;
                vector<int> pieces; for(int i=0;i<np;++i) pieces.push_back(i);
                do {
                    bool ok = true;
                    for (size_t i=0;i<sqs.size();++i) {
                        int s = sqs[i], pt = pieces[i];
                        if (pt == 0 && !(q_reach & (1ULL<<s))) ok = false;
                        if ((pt == 1 || pt == 2) && !(bn_main & (1ULL<<s))) ok = false;
                        if (pt == 3 && !(b_reach & (1ULL<<s))) ok = false;
                    }
                    if (ok) { can_cover = true; break; }
                } while (next_permutation(pieces.begin(), pieces.end()));
                if (can_cover) {
                    zero_wait_examples++;
                    if (sample_ex.empty()) {
                        sample_ex = "z=" + sq_name(z) + " k0=" + sq_name(k0) + "->k1=" + sq_name(k1) + " (r=" + to_string(path.size()) + ") u=(" + sq_name(u1) + "," + sq_name(u2) + ") ALL " + to_string(cnt) + " legal WN dests={";
                        for (int s : sqs) sample_ex += sq_name(s) + ",";
                        sample_ex += "} COVERED BY BLACK AT dist=0!";
                    }
                }
            }
        }
    }
    cout << "[T2 Step1.2 v_se BUG z=" << sq_name(z) << "] zero_WN_move_dist0_pairs=" << zero_wait_examples;
    if (!sample_ex.empty()) cout << " | SAMPLE: " << sample_ex;
    cout << "\n";
}

// ============================================================================
// TEST 3: Audit `Ra1/Rh1` REAL occupancy in `exact_stage1_shuttle_proof`!
//   Fix Ra1 on a1 (l_tag=1) and Rh1 on h1 (l_tag=2), and compare against SA-25's
//   no-rook obs4 (which lets BN jump onto a1/h1/b1/g1!).
//   Also test Ra1 displaced on b1 (when BN/WN on a1 under l_tag!=1): can v1 == b1?!
// ============================================================================
static void audit_ra_rh_occupancy(string lbl, int z, bool fixed_e8_only) {
    uint64_t fixed_bb = get_fixed_e0(z);
    uint64_t open_bb = ~fixed_bb, r78 = 0xFFFF000000000000ULL & open_bb, r16 = 0x0000FFFFFFFFFFFFULL, arena_bb = 0x0000FFFFFFFF0000ULL & open_bb;
    bool is_ah5 = (z == 32 || z == 39), has_b = (z == 41 || z == 43 || z == 44 || z == 46);
    int b_home = (z == 41 || z == 43) ? 58 : 61;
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
            if (!bfs_tree_avoid_r78(gw&~((1ULL<<0)|(1ULL<<7)|katt),1,r78,d1,p1)) continue;
            if (!bfs_tree_avoid_r78(gw&~((1ULL<<0)|(1ULL<<7)|(1ULL<<1)|katt),6,r78,d2,p2)) continue;
            int m1=0,m2=0; for(int s=0;s<64;++s){m1=max(m1,d1[s]);m2=max(m2,d2[s]);} if(m1+m2>12) continue;
            uint64_t ex=(1ULL<<k)|(1ULL<<1);
            if(!is_conn_bb((bn_main&(arena_bb|(1ULL<<1)|(1ULL<<6)))&~ex,0)||!is_conn_bb((p1_reach&arena_bb)&~ex,1)||(has_b&&!is_conn_bb((b_reach&arena_bb)&~ex,2))) continue;
            S_list.push_back(k);
        }
    }

    // Check how many tasks choose v1 == b1(1) or g1(6), OR how many tasks have ONLY {b1, g1} in v_cands!
    int v1_is_bg1 = 0, vc_has_bg1 = 0, total_tasks = 0;
    for (int k : S_list) {
        uint64_t katt = knight_bb(k)|(1ULL<<k);
        uint64_t gw_eff = fixed_e8_only ? comp_of(gw&~katt,1,0) : (gw&~katt);
        uint64_t al1 = gw_eff&~((1ULL<<0)|(1ULL<<7)), al2 = gw_eff&~((1ULL<<0)|(1ULL<<7)|(1ULL<<1));
        vector<int> d1,p1,d2,p2;
        assert(bfs_tree_avoid_r78(al1,1,r78,d1,p1)); assert(bfs_tree_avoid_r78(al2,6,r78,d2,p2));
        auto is_cf_mask = [&](uint64_t fm){return is_conn_bb((bn_main&r16)&~fm,0)&&is_conn_bb((p1_reach&arena_bb)&~fm,is_ah5?3:1)&&(!has_b||is_conn_bb((b_reach&arena_bb)&~fm,2));};
        for(int a=0;a<64;++a) if(al1&(1ULL<<a)) for(int b=a+1;b<64;++b) if(al1&(1ULL<<b)){
            int w0=(d1[a]<=d1[b])?a:b, w0p=(d1[a]<=d1[b])?b:a;
            uint64_t base3 = (1ULL<<k)|(1ULL<<w0)|(1ULL<<w0p);
            if(!is_cf_mask(base3)) continue;
            uint64_t cs=(knight_bb(w0)|knight_bb(w0p))&gw_eff&~((1ULL<<w0)|(1ULL<<w0p)|(1ULL<<0)|(1ULL<<7)|r78);
            vector<int> vc;
            while(cs){int v=__builtin_ctzll(cs);cs&=cs-1;if(is_cf_mask(base3|(1ULL<<v)))vc.push_back(v);}
            if(vc.empty()) continue;
            total_tasks++;
            bool all_bg1 = true, any_bg1 = false;
            for (int v : vc) { if (v==1||v==6) any_bg1=true; else all_bg1=false; }
            if (all_bg1) v1_is_bg1++;
            if (any_bg1) vc_has_bg1++;
        }
    }

    // NOW run real obs4 BFS WITH Ra1@a1 AND Rh1@h1 FIXED (so BN CANNOT use a1/h1 as stepping/vacate stones!)
    // AND WITH Ra1@b1 (displaced!) for states where BN@a1!
    vector<int> p1_sqs, b_sqs, bn_sqs; int p1_id[64], b_id[64], bn_id[64];
    memset(p1_id,-1,sizeof(p1_id)); memset(b_id,-1,sizeof(b_id)); memset(bn_id,-1,sizeof(bn_id));
    for(int s=0;s<64;++s){if(p1_reach&arena_bb&(1ULL<<s)){p1_id[s]=p1_sqs.size();p1_sqs.push_back(s);}if(has_b&&(b_reach&arena_bb&(1ULL<<s))){b_id[s]=b_sqs.size();b_sqs.push_back(s);}if(bn_main&r16&(1ULL<<s)){bn_id[s]=bn_sqs.size();bn_sqs.push_back(s);}}
    int OFF_P1=p1_sqs.size(),NP1=OFF_P1+1,OFF_B=has_b?(int)b_sqs.size():0,NBI=has_b?(OFF_B+1):1,OFF_BN=bn_sqs.size(),NB=OFF_BN+1;
    vector<pair<int,int>> p2bb; vector<vector<int>> bb2p(NB,vector<int>(NB,-1));
    for(int i=0;i<NB;++i)for(int j=i;j<NB;++j){if(i==j&&i!=OFF_BN)continue;int ix=p2bb.size();p2bb.push_back({i,j});bb2p[i][j]=bb2p[j][i]=ix;}
    int NPP=p2bb.size(), NST=NP1*NBI*NPP;
    uint64_t wall=fixed_bb|r78; vector<vector<int>> n_adj(NB);
    for(int i=0;i<OFF_BN;++i){uint64_t a=knight_bb(bn_sqs[i]);while(a){int ns=__builtin_ctzll(a);a&=a-1;if(bn_id[ns]>=0)n_adj[i].push_back(bn_id[ns]);}}
    int nd1=is_ah5?4:8; int qdf[8]={-1,-1,-1,0,0,1,1,1},qdr[8]={-1,0,1,-1,1,-1,0,1},rdf[4]={-1,1,0,0},rdr[4]={0,0,-1,1};
    vector<array<vector<int>,8>> p1_rays(OFF_P1);
    for(int i=0;i<OFF_P1;++i){int s=p1_sqs[i],f=sq_f(s),r=sq_r(s);for(int d=0;d<nd1;++d){int df=is_ah5?rdf[d]:qdf[d],dr=is_ah5?rdr[d]:qdr[d],nf=f+df,nr=r+dr;while(nf>=0&&nf<8&&nr>=0&&nr<8){int ns=nr*8+nf;if((wall&(1ULL<<ns))||p1_id[ns]<0)break;p1_rays[i][d].push_back(ns);nf+=df;nr+=dr;}}}
    vector<array<vector<int>,4>> b_rays(has_b?OFF_B:0);
    if(has_b){int bdf[4]={-1,-1,1,1},bdr[4]={-1,1,-1,1};for(int i=0;i<OFF_B;++i){int s=b_sqs[i],f=sq_f(s),r=sq_r(s);for(int d=0;d<4;++d){int nf=f+bdf[d],nr=r+bdr[d];while(nf>=0&&nf<8&&nr>=0&&nr<8){int ns=nr*8+nf;if((wall&(1ULL<<ns))||b_id[ns]<0)break;b_rays[i][d].push_back(ns);nf+=bdf[d];nr+=bdr[d];}}}}

    // Test on first k in S_list (e.g. e8 or d5) with Ra1@a1, Rh1@h1 FIXED vs SA-25 no-rook!
    // Check if adding (1ULL<<0)|(1ULL<<7) to obs4 breaks C4 or unr4!
    // AND check if adding (1ULL<<1)|(1ULL<<6) [BOTH Ra1@b1, Rh1@g1 displaced!] breaks C4 or unr4!
    int max_c4_ah = 0, max_c4_bg = 0;
    uint64_t unr_ah = 0, unr_bg = 0;
    int k = S_list[0];
    uint64_t katt = knight_bb(k)|(1ULL<<k);
    uint64_t gw_eff = fixed_e8_only ? comp_of(gw&~katt,1,0) : (gw&~katt);
    uint64_t al1 = gw_eff&~((1ULL<<0)|(1ULL<<7)), al2 = gw_eff&~((1ULL<<0)|(1ULL<<7)|(1ULL<<1));
    vector<int> d1,p1,d2,p2; assert(bfs_tree_avoid_r78(al1,1,r78,d1,p1)); assert(bfs_tree_avoid_r78(al2,6,r78,d2,p2));
    uint64_t pi1[64]={}, pi2[64]={};
    for(int s=0;s<64;++s){if(al1&(1ULL<<s)){int c=s;while(c>=0){pi1[s]|=(1ULL<<c);c=p1[c];}}if(al2&(1ULL<<s)){int c=s;while(c>=0){pi2[s]|=(1ULL<<c);c=p2[c];}}}
    auto is_cf_mask = [&](uint64_t fm){return is_conn_bb((bn_main&r16)&~fm,0)&&is_conn_bb((p1_reach&arena_bb)&~fm,is_ah5?3:1)&&(!has_b||is_conn_bb((b_reach&arena_bb)&~fm,2));};

    struct MiniTask { int w0, w0p, v1; uint64_t T; };
    vector<MiniTask> mt;
    for(int a=0;a<64;++a) if(al1&(1ULL<<a)) for(int b=a+1;b<64;++b) if(al1&(1ULL<<b)){
        int w0=(d1[a]<=d1[b])?a:b, w0p=(d1[a]<=d1[b])?b:a;
        if(d1[w0]+d2[w0p]==0) continue;
        uint64_t base3=(1ULL<<k)|(1ULL<<w0)|(1ULL<<w0p); if(!is_cf_mask(base3)) continue;
        uint64_t T=((pi1[w0]|pi2[w0p])|(1ULL<<0)|(1ULL<<17)|(1ULL<<7)|(1ULL<<22))&~((1ULL<<w0)|(1ULL<<w0p));
        uint64_t cs=(knight_bb(w0)|knight_bb(w0p))&gw_eff&~((1ULL<<w0)|(1ULL<<w0p)|(1ULL<<0)|(1ULL<<7)|r78);
        int vb=-1, bs=9999;
        while(cs){int v=__builtin_ctzll(cs);cs&=cs-1;if(!is_cf_mask(base3|(1ULL<<v)))continue;int ndeg=(bn_id[v]>=0)?(int)n_adj[bn_id[v]].size():8;int sc=((v==1||v==6)?100:0)+(8-ndeg)*15+((T&(1ULL<<v))?8:0);if(sc<bs){bs=sc;vb=v;}}
        if(vb>=0) mt.push_back({w0,w0p,vb,T});
    }

    auto run_with_rooks = [&](uint64_t rk_mask, int &out_maxC, uint64_t &out_unr) {
        out_maxC = 0; out_unr = 0;
        #pragma omp parallel
        {
            vector<int8_t> dist(NST); vector<int> cur, nxt;
            int lC = 0; uint64_t lU = 0;
            #pragma omp for schedule(dynamic, 8)
            for (size_t ti = 0; ti < mt.size(); ++ti) {
                auto &tk = mt[ti];
                uint64_t obs4 = (((1ULL<<k)|(1ULL<<tk.w0)|(1ULL<<tk.w0p)) & r16) | (1ULL<<tk.v1);
                if (obs4 & rk_mask) continue; // Rook can't be on w0/w0p/v1!
                uint64_t obs_rk = obs4 | rk_mask;
                uint64_t T = tk.T, forbid_b = T | obs_rk;
                memset(dist.data(), -1, NST); cur.clear(); int valid = 0;
                for(int q=0;q<NP1;++q){uint64_t qb=(q<OFF_P1)?(1ULL<<p1_sqs[q]):0;if(obs_rk&qb)continue;bool qi=(T&qb)!=0;
                    for(int bi=0;bi<NBI;++bi){uint64_t bb=(has_b&&bi<OFF_B)?(1ULL<<b_sqs[bi]):0;if(bb&&((obs_rk|qb)&bb))continue;bool b_in=(T&bb)!=0;
                        uint64_t qbo=obs_rk|qb|bb;int bix=(q*NBI+bi)*NPP;
                        for(int pi=0;pi<NPP;++pi){auto[b1,b2]=p2bb[pi];uint64_t nb=((b1<OFF_BN)?(1ULL<<bn_sqs[b1]):0)|((b2<OFF_BN)?(1ULL<<bn_sqs[b2]):0);if(qbo&nb)continue;
                            valid++;
                            if(!qi&&!b_in&&!(T&nb)){uint64_t occ=qbo|nb,blk=occ|forbid_b;bool hbw=(q==OFF_P1&&(!has_b||bi==OFF_B)&&b1==OFF_BN&&b2==OFF_BN);
                                if(!hbw&&q<OFF_P1)for(int d=0;d<nd1&&!hbw;++d)for(int ns:p1_rays[q][d]){if(occ&(1ULL<<ns))break;if(!(forbid_b&(1ULL<<ns))){hbw=true;break;}}
                                if(!hbw&&has_b&&bi<OFF_B)for(int d=0;d<4&&!hbw;++d)for(int ns:b_rays[bi][d]){if(occ&(1ULL<<ns))break;if(!(forbid_b&(1ULL<<ns))){hbw=true;break;}}
                                if(!hbw&&b1<OFF_BN)for(int nb1:n_adj[b1])if(!(blk&(1ULL<<bn_sqs[nb1]))){hbw=true;break;}
                                if(!hbw&&b2<OFF_BN)for(int nb2:n_adj[b2])if(!(blk&(1ULL<<bn_sqs[nb2]))){hbw=true;break;}
                                if(hbw){dist[bix+pi]=0;cur.push_back(bix+pi);}
                            }
                        }
                    }
                }
                int d = 0, reached = cur.size();
                while (!cur.empty() && reached < valid) {
                    nxt.clear();
                    for (int st : cur) {
                        int pi=st%NPP, tmp=st/NPP, bi=tmp%NBI, q=tmp/NBI;
                        uint64_t qb=(q<OFF_P1)?(1ULL<<p1_sqs[q]):0, bb=(has_b&&bi<OFF_B)?(1ULL<<b_sqs[bi]):0;
                        auto[b1,b2]=p2bb[pi]; uint64_t occ=obs_rk|qb|bb|((b1<OFF_BN)?(1ULL<<bn_sqs[b1]):0)|((b2<OFF_BN)?(1ULL<<bn_sqs[b2]):0);
                        if(q<OFF_P1)for(int dir=0;dir<nd1;++dir)for(int ns:p1_rays[q][dir]){if(occ&(1ULL<<ns))break;int nst=(p1_id[ns]*NBI+bi)*NPP+pi;if(dist[nst]<0){dist[nst]=d+1;nxt.push_back(nst);reached++;}}
                        if(has_b&&bi<OFF_B)for(int dir=0;dir<4;++dir)for(int ns:b_rays[bi][dir]){if(occ&(1ULL<<ns))break;int nst=(q*NBI+b_id[ns])*NPP+pi;if(dist[nst]<0){dist[nst]=d+1;nxt.push_back(nst);reached++;}}
                        int bix=(q*NBI+bi)*NPP;
                        if(b1<OFF_BN)for(int nb1:n_adj[b1]){if(occ&(1ULL<<bn_sqs[nb1]))continue;int nst=bix+bb2p[nb1][b2];if(dist[nst]<0){dist[nst]=d+1;nxt.push_back(nst);reached++;}}
                        if(b2<OFF_BN)for(int nb2:n_adj[b2]){if(occ&(1ULL<<bn_sqs[nb2]))continue;int nst=bix+bb2p[b1][nb2];if(dist[nst]<0){dist[nst]=d+1;nxt.push_back(nst);reached++;}}
                    }
                    if (nxt.empty()) break; d++; cur.swap(nxt);
                }
                lC = max(lC, d); lU += (valid - reached);
            }
            #pragma omp critical
            { out_maxC = max(out_maxC, lC); out_unr += lU; }
        }
    };

    run_with_rooks((1ULL<<0)|(1ULL<<7), max_c4_ah, unr_ah);
    run_with_rooks((1ULL<<1)|(1ULL<<6), max_c4_bg, unr_bg);
    cout << "[T3 Ra/Rh OCC " << lbl << " k=" << sq_name(k) << "] tasks=" << total_tasks
         << " (all_bg1=" << v1_is_bg1 << ", any_bg1=" << vc_has_bg1 << ")"
         << " | Ra@a1+Rh@h1: C4=" << max_c4_ah << " unr=" << unr_ah
         << " | Ra@b1+Rh@g1: C4=" << max_c4_bg << " unr=" << unr_bg << "\n";
}

// ============================================================================
// TEST 4: Audit `verify_e_nonzero_ah5` for:
//   (a) Omitted v1-occupied boxed states!
//   (b) Omitted g8-trapped + double-trapped (WN@g8+WN@g1) on a5!
// ============================================================================
static void audit_ah5_e_nonzero_bugs() {
    cout << "\n=== TEST 4: a5/h5 E!=0 AUDIT (BOXED v1 + OMITTED g8/DOUBLE-TRAPPED + HUB MISMATCH) ===\n";
    // Check boxed v1 states in verify_e_nonzero_ah5 (e.g. z=32 a5, all 31 masks)
    uint64_t total_boxed_v1 = 0;
    string sample_boxed;
    for (int z : {32, 39}) {
        for (int e_mask = 1; e_mask < 64; ++e_mask) {
            if ((e_mask & 1) && z == 32) continue;
            if ((e_mask & 2) && z == 39) continue;
            bool g1_trapped = ((e_mask & 16) && (e_mask & 32));
            for (int tm = 0; tm < (g1_trapped ? 2 : 1); ++tm) {
                uint64_t wp = 0x000000000000FF00ULL, bp = 0x00FF000000000000ULL;
                bp &= ~(1ULL << ((z % 8) + 48)); bp |= (1ULL << z);
                if (e_mask & 1) { bp &= ~(1ULL<<48); bp |= (1ULL<<40); }
                if (e_mask & 2) { bp &= ~(1ULL<<55); bp |= (1ULL<<47); }
                if (e_mask & 4) { bp &= ~(1ULL<<53); bp |= (1ULL<<45); }
                if (e_mask & 8) { wp &= ~(1ULL<<8);  wp |= (1ULL<<16); }
                if (e_mask & 16){ wp &= ~(1ULL<<15); wp |= (1ULL<<23); }
                if (e_mask & 32){ wp &= ~(1ULL<<13); wp |= (1ULL<<21); }
                uint64_t fixed_bb = wp | bp | (1ULL<<2)|(1ULL<<3)|(1ULL<<4)|(1ULL<<5)|(1ULL<<58)|(1ULL<<59)|(1ULL<<60)|(1ULL<<61);
                if (g1_trapped) fixed_bb |= (1ULL<<6);
                uint64_t open_bb = ~fixed_bb, r78 = 0xFFFF000000000000ULL & open_bb, r16 = 0x0000FFFFFFFFFFFFULL, arena_bb = 0x0000FFFFFFFF0000ULL & open_bb;
                bool one_wn = (g1_trapped && tm == 0), one_bn = (g1_trapped && tm == 1);
                int wn_goal2 = (g1_trapped && tm == 1) ? 15 : 6;
                uint64_t katt = knight_bb(60)|(1ULL<<60);
                uint64_t gw_eff = comp_of(open_bb & ~katt, 1, 0);
                uint64_t bn_main = comp_of(open_bb & ~((1ULL<<19)|(1ULL<<21)|(1ULL<<4)), 18, 0);
                uint64_t p1_reach = comp_of(open_bb, z==32?56:63, 3);
                // NOTE: check if p1_reach in verify_e_nonzero_ah5 had mode=1 (orthogonal rook) — yes, comp_of in verify_e_nonzero_ah5 uses orthogonal for mode!=0.
                vector<int> p1_sqs, bn_sqs; int p1_id[64], bn_id[64];
                memset(p1_id,-1,sizeof(p1_id)); memset(bn_id,-1,sizeof(bn_id));
                for(int s=0;s<64;++s){if(p1_reach&arena_bb&(1ULL<<s)){p1_id[s]=p1_sqs.size();p1_sqs.push_back(s);}if(bn_main&r16&(1ULL<<s)){bn_id[s]=bn_sqs.size();bn_sqs.push_back(s);}}
                int OFF_P1=p1_sqs.size(),NP1=OFF_P1+1,OFF_BN=bn_sqs.size(),NB=OFF_BN+1;
                vector<vector<int>> n_adj(NB);
                for(int i=0;i<OFF_BN;++i){uint64_t a=knight_bb(bn_sqs[i]);while(a){int ns=__builtin_ctzll(a);a&=a-1;if(bn_id[ns]>=0)n_adj[i].push_back(bn_id[ns]);}}
                uint64_t wall=fixed_bb|r78;
                vector<array<vector<int>,4>> p1_rays(OFF_P1); int rdf[4]={-1,1,0,0},rdr[4]={0,0,-1,1};
                for(int i=0;i<OFF_P1;++i){int s=p1_sqs[i],f=sq_f(s),r=sq_r(s);for(int d=0;d<4;++d){int nf=f+rdf[d],nr=r+rdr[d];while(nf>=0&&nf<8&&nr>=0&&nr<8){int ns=nr*8+nf;if((wall&(1ULL<<ns))||p1_id[ns]<0)break;p1_rays[i][d].push_back(ns);nf+=rdf[d];nr+=rdr[d];}}}
                uint64_t al1 = gw_eff&~((1ULL<<0)|(1ULL<<7)), al2 = gw_eff&~((1ULL<<0)|(1ULL<<7)|(1ULL<<1));
                vector<int> d1,p1,d2,p2; bfs_tree_avoid_r78(al1,1,r78,d1,p1); if(!one_wn) bfs_tree_avoid_r78(al2,wn_goal2,r78,d2,p2);
                auto is_cf_m = [&](uint64_t fm){return is_conn_bb((bn_main&r16)&~fm,0)&&is_conn_bb((p1_reach&arena_bb)&~fm,3);};
                auto check_v1_box = [&](int w0, int w0p, int v1) {
                    uint64_t obs3 = ((1ULL<<w0)|(w0p>=0?(1ULL<<w0p):0)) & r16;
                    uint64_t v1b = 1ULL << v1;
                    // Check if BN on v1 can be boxed by (obs3 + Ra/BN2)!
                    if (bn_id[v1] >= 0 && !one_bn) {
                        int vn = bn_id[v1];
                        if (n_adj[vn].size() <= 4) {
                            // Quick check: if all n_adj[vn] can be covered by obs3 + R + BN2!
                            uint64_t nmask = 0; for (int x : n_adj[vn]) nmask |= (1ULL << bn_sqs[x]);
                            uint64_t rem = nmask & ~obs3;
                            if (__builtin_popcountll(rem) <= 2) {
                                // Check if R + BN2 can cover rem!
                                vector<int> rsq; uint64_t t=rem; while(t){rsq.push_back(__builtin_ctzll(t));t&=t-1;}
                                bool boxable = false;
                                if (rsq.size() == 0) boxable = true;
                                else if (rsq.size() == 1) boxable = (p1_id[rsq[0]]>=0 || bn_id[rsq[0]]>=0);
                                else if (rsq.size() == 2) boxable = (p1_id[rsq[0]]>=0 && bn_id[rsq[1]]>=0) || (p1_id[rsq[1]]>=0 && bn_id[rsq[0]]>=0);
                                if (boxable) {
                                    total_boxed_v1++;
                                    if (sample_boxed.empty()) sample_boxed = "z=" + sq_name(z) + " e=" + to_string(e_mask) + " tm=" + to_string(tm) + " w=(" + sq_name(w0) + "," + (w0p>=0?sq_name(w0p):"-") + ") v1=" + sq_name(v1);
                                }
                            }
                        }
                    }
                };
                if (!one_wn) {
                    for(int a=0;a<64;++a) if(al1&(1ULL<<a)) for(int b=a+1;b<64;++b) if(al1&(1ULL<<b)){
                        int w0=(d1[a]<=d1[b])?a:b, w0p=(d1[a]<=d1[b])?b:a;
                        uint64_t b3=(1ULL<<w0)|(1ULL<<w0p); if(!is_cf_m(b3)) continue;
                        uint64_t cs=(knight_bb(w0)|knight_bb(w0p))&al1&~((1ULL<<w0)|(1ULL<<w0p)|r78);
                        int vb=-1, bs=999; while(cs){int v=__builtin_ctzll(cs);cs&=cs-1;if(!is_cf_m(b3|(1ULL<<v)))continue;int sc=((v==1||v==6)?100:0)-(bn_id[v]>=0?(int)n_adj[bn_id[v]].size():8)*10;if(sc<bs){bs=sc;vb=v;}}
                        if(vb>=0) check_v1_box(w0, w0p, vb);
                    }
                } else {
                    for(int a=0;a<64;++a) if(al1&(1ULL<<a)){
                        uint64_t b3=(1ULL<<a); if(!is_cf_m(b3)) continue;
                        uint64_t cs=knight_bb(a)&al1&~((1ULL<<a)|r78);
                        int vb=-1, bs=999; while(cs){int v=__builtin_ctzll(cs);cs&=cs-1;if(!is_cf_m(b3|(1ULL<<v)))continue;int sc=((v==1||v==6)?100:0)-(bn_id[v]>=0?(int)n_adj[bn_id[v]].size():8)*10;if(sc<bs){bs=sc;vb=v;}}
                        if(vb>=0) check_v1_box(a, -1, vb);
                    }
                }
            }
        }
    }
    cout << "  Boxed v1 pairs IGNORED by verify_e_nonzero_ah5: " << total_boxed_v1;
    if (!sample_boxed.empty()) cout << " | SAMPLE: " << sample_boxed;
    cout << "\n";

    // NOW test Stage-2 on a5 with DOUBLE-TRAPPED (WN@g8 + WN@g1) [e_mask=50: h7->h6, h2->h3, f2->f3, l_tag=1 (Ra1 frozen on a1, Rh1 <-> h2 ONLY wait!)]:
    // Wait: White has ZERO free knights! Both WNs are trapped on g8 and g1!
    // In Stage 2, White's ONLY legal wait move (preserving l_tag=1 -> Ra1 frozen on a1!) is Rh1 <-> h2!
    // Test exact alternating-turn Stage 2 for (z=a5, e_mask=50, WN@g8 + WN@g1, l_tag=1)!
    {
        uint64_t fixed_bb = 0;
        for (int s=0;s<16;++s) fixed_bb |= (1ULL<<s);
        fixed_bb &= ~((1ULL<<15)|(1ULL<<13)); fixed_bb |= (1ULL<<23)|(1ULL<<21); // h2->h3, f2->f3
        for (int f=0;f<8;++f) fixed_bb |= (1ULL<<(48+f));
        fixed_bb &= ~((1ULL<<48)|(1ULL<<55)); fixed_bb |= (1ULL<<32)|(1ULL<<47); // a7->a5, h7->h6
        fixed_bb |= (1ULL<<58)|(1ULL<<59)|(1ULL<<60)|(1ULL<<61); // Bc8, Qd8, Ke8, Bf8 fixed
        fixed_bb |= (1ULL<<62); // WN trapped on g8! (and WN trapped on g1 already in rank 1!)
        // Mobile Black pieces: Ra8 (escaped!), Rh8 (in {h8, h7}!), 2 free BNs (starting at b8 + parked e.g. c5)!
        uint64_t open_bb = ~fixed_bb;
        uint64_t bn_forbid = (1ULL<<19)|(1ULL<<21);
        vector<int> r_sqs, bn_sqs; int r_id[64], bn_id[64];
        memset(r_id,-1,sizeof(r_id)); memset(bn_id,-1,sizeof(bn_id));
        for(int s=0;s<64;++s) if(open_bb&(1ULL<<s)){r_id[s]=r_sqs.size();r_sqs.push_back(s); if(!(bn_forbid&(1ULL<<s)) && (knight_bb(s)&(open_bb&~bn_forbid))){bn_id[s]=bn_sqs.size();bn_sqs.push_back(s);}}
        vector<int> rcor = {63, 55}; // Rh8 in {h8, h7}
        int NR=r_sqs.size(), NC=2, NB=bn_sqs.size(), NP=NB*(NB-1)/2;
        vector<pair<int,int>> p2bb(NP); vector<vector<int>> bb2p(NB,vector<int>(NB,-1));
        {int ix=0; for(int i=0;i<NB;++i)for(int j=i+1;j<NB;++j){p2bb[ix]={i,j};bb2p[i][j]=bb2p[j][i]=ix++;}}
        vector<vector<int>> n_adj(NB);
        for(int i=0;i<NB;++i){uint64_t a=knight_bb(bn_sqs[i]);while(a){int ns=__builtin_ctzll(a);a&=a-1;if(bn_id[ns]>=0)n_adj[i].push_back(bn_id[ns]);}}
        vector<array<vector<int>,4>> r_rays(NR); int rdf[4]={-1,1,0,0},rdr[4]={0,0,-1,1};
        for(int i=0;i<NR;++i){int s=r_sqs[i],f=sq_f(s),r=sq_r(s);for(int d=0;d<4;++d){int nf=f+rdf[d],nr=r+rdr[d];while(nf>=0&&nf<8&&nr>=0&&nr<8){int ns=nr*8+nf;if(fixed_bb&(1ULL<<ns))break;r_rays[i][d].push_back(ns);nf+=rdf[d];nr+=rdr[d];}}}
        size_t S_C=NP, S_R=2*S_C, BASE=NR*S_R;
        auto enc=[&](int ri,int ci,int pi)->size_t{return (size_t)ri*S_R+(size_t)ci*S_C+pi;};
        size_t home = enc(r_id[56], 0, bb2p[bn_id[57]][bn_id[34]]); // Ra8=a8, Rh8=h8, BN=(b8, c5)
        // 1p BFS
        vector<uint8_t> vis1(BASE,0); queue<uint32_t> q; vis1[home]=1; q.push(home); size_t t1p=1;
        while(!q.empty()){uint32_t b=q.front();q.pop();size_t t=b;int pi=t%S_C;t/=S_C;int ci=t%2;t/=2;int ri=t;auto[b1,b2]=p2bb[pi];
            uint64_t occ=(1ULL<<r_sqs[ri])|(1ULL<<rcor[ci])|(1ULL<<bn_sqs[b1])|(1ULL<<bn_sqs[b2]);
            auto p1=[&](size_t nb){if(!vis1[nb]){vis1[nb]=1;q.push(nb);t1p++;}};
            if(!(occ&(1ULL<<rcor[1-ci]))) p1(enc(ri,1-ci,pi));
            for(int d=0;d<4;++d)for(int ns:r_rays[ri][d]){if(occ&(1ULL<<ns))break;p1(enc(r_id[ns],ci,pi));}
            for(int nb1:n_adj[b1]) if(!(occ&(1ULL<<bn_sqs[nb1]))) p1(enc(ri,ci,bb2p[nb1][b2]));
            for(int nb2:n_adj[b2]) if(!(occ&(1ULL<<bn_sqs[nb2]))) p1(enc(ri,ci,bb2p[b1][nb2]));
        }
        // Alt BFS with ONLY Rh1 <-> h2(15) wait!
        vector<uint8_t> visB(BASE*2,0), visW(BASE*2,0); // wm in {0=h1, 1=h2}
        visB[home]=1; visW[home]=1;
        vector<uint32_t> curB={uint32_t(home)}, curW={uint32_t(home)}, nxtB, nxtW;
        int ply=0, maxW0=0, maxB0=0;
        while(!curB.empty()||!curW.empty()){
            nxtB.clear(); nxtW.clear(); int np=ply+1;
            for(uint32_t st:curB){int wm=st/BASE; size_t u=st%BASE; size_t t=u;int pi=t%S_C;t/=S_C;int ci=t%2;t/=2;int ri=t;auto[b1,b2]=p2bb[pi];
                uint64_t occ=(1ULL<<r_sqs[ri])|(1ULL<<rcor[ci])|(1ULL<<bn_sqs[b1])|(1ULL<<bn_sqs[b2])|(wm?(1ULL<<15):0);
                auto pW=[&](size_t nu){size_t nst=wm*BASE+nu; if(!visW[nst]){visW[nst]=1;nxtW.push_back(nst);}};
                if(!(occ&(1ULL<<rcor[1-ci]))) pW(enc(ri,1-ci,pi));
                for(int d=0;d<4;++d)for(int ns:r_rays[ri][d]){if(occ&(1ULL<<ns))break;pW(enc(r_id[ns],ci,pi));}
                for(int nb1:n_adj[b1]) if(!(occ&(1ULL<<bn_sqs[nb1]))) pW(enc(ri,ci,bb2p[nb1][b2]));
                for(int nb2:n_adj[b2]) if(!(occ&(1ULL<<bn_sqs[nb2]))) pW(enc(ri,ci,bb2p[b1][nb2]));
            }
            for(uint32_t st:curW){int wm=st/BASE; size_t u=st%BASE;
                if(wm==1){if(!visB[u]){visB[u]=1;nxtB.push_back(u);}}
                else{size_t t=u;int pi=t%S_C;t/=S_C;int ci=t%2;t/=2;int ri=t;auto[b1,b2]=p2bb[pi];
                    uint64_t occ=(1ULL<<r_sqs[ri])|(1ULL<<rcor[ci])|(1ULL<<bn_sqs[b1])|(1ULL<<bn_sqs[b2]);
                    if(!(occ&(1ULL<<15))){size_t nst=BASE+u; if(!visB[nst]){visB[nst]=1;nxtB.push_back(nst);}}
                }
            }
            if(nxtW.empty()&&nxtB.empty()) break;
            ply=np;
            for(uint32_t s:nxtW) if(s<BASE){maxW0=ply;break;}
            for(uint32_t s:nxtB) if(s<BASE){maxB0=ply;break;}
            curW.swap(nxtW); curB.swap(nxtB);
        }
        size_t mW=0, mB=0, mW_hw=0, mB_hw=0;
        for(size_t u=0;u<BASE;++u){if(!vis1[u])continue;
            size_t t=u;int pi=t%S_C;t/=S_C;int ci=t%2;t/=2;int ri=t;auto[b1,b2]=p2bb[pi];
            uint64_t occ=(1ULL<<r_sqs[ri])|(1ULL<<rcor[ci])|(1ULL<<bn_sqs[b1])|(1ULL<<bn_sqs[b2]);
            bool hw = !(occ & (1ULL<<15));
            if(!visW[u]){mW++; if(hw) mW_hw++;}
            if(!visB[u]){mB++; if(hw) mB_hw++;}
        }
        cout << "  OMITTED Stage-2 a5 e=50 (WN@g8+WN@g1, l_tag=1, ONLY Rh1<->h2 wait!): 1p=" << t1p
             << " | W0 max=" << maxW0 << " miss=" << mW << "(hw=" << mW_hw << ")"
             << " | B0 max=" << maxB0 << " miss=" << mB << "(hw=" << mB_hw << ")!\n";
    }
}

int main() {
    cout << "====================================================================================\n";
    cout << "SA-61 COLD ADVERSARIAL RED-TEAM AUDIT — STAGE 1 & STAGE 2 BUG HUNTER\n";
    cout << "====================================================================================\n";
    cout << "\n--- TEST 1: verify_residual_vac_zero REAL PLY / REAL C4 / Option A2 / retro_dead ---\n";
    audit_residual_case("u0  f6     ", 45, false);
    audit_residual_case("u0  d6     ", 43, false);
    audit_residual_case("u0  e6     ", 44, false);
    audit_residual_case("u0  b6     ", 41, false);
    audit_residual_case("u0  g6     ", 46, false);
    audit_residual_case("u0  b6 WN@a", 41, false, 56, true);
    audit_residual_case("u0  g6 WN@h", 46, false, 63, true);
    audit_residual_case("u1  g6 WN@h", 46, true,  63, true);

    cout << "\n--- TEST 2: exact_stage1_step12_shuttle MISSING v_se IN T BUG ---\n";
    for (int z : {45, 42, 37, 34, 43, 44, 41, 46}) audit_step12_vse_bug(z);

    cout << "\n--- TEST 3: Ra1/Rh1 OCCUPANCY MISSING FROM obs4 IN exact_stage1_shuttle_proof ---\n";
    audit_ra_rh_occupancy("u0 f6", 45, false);
    audit_ra_rh_occupancy("u0 d6", 43, false);
    audit_ra_rh_occupancy("u0 b6", 41, false);
    audit_ra_rh_occupancy("u0 g6", 46, false);

    audit_ah5_e_nonzero_bugs();
    return 0;
}
