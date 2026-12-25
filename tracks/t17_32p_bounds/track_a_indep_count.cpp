/*
 * INDEPENDENT C++20 + GMP integer cross-check for Track A V2!
 * Uses a COMPLETELY DIFFERENT counting method from track_a_count_v2.py:
 *   - Independent bitboard BFS for exterior peeling (written from scratch in C++)
 *   - Independent multinomial / subset-inclusion counting via 2-step frequency-table
 *     polynomial convolution (grouping squares with identical 10-bit allowed masks
 *     and computing exact GMP integers)!
 * Must match track_a_count_v2.py (24,051,167,801,644,462,668 per winner) to the LAST DIGIT!
 */
#include <bits/stdc++.h>
#include <gmpxx.h>
using namespace std;

static inline int sq_idx(int f, int r) { return r * 8 + f; }
static inline int sq_col(int s) { return ((s % 8) + (s / 8)) & 1; } // 1=light, 0=dark

uint64_t KNIGHT_ATK[64];
const uint64_t SHELTER_BB =
    (1ULL<<7)|(1ULL<<14)|(1ULL<<15)|(1ULL<<5)|(1ULL<<6)|
    (1ULL<<63)|(1ULL<<54)|(1ULL<<55)|(1ULL<<61)|(1ULL<<62)|
    (1ULL<<47)|(1ULL<<53); // h1,g2,h2,f1,g1, h8,g7,h7,f8,g8, h6,f7

uint64_t U17_BB = 0;
vector<int> U17_LIST, L_BOT_LIST, L_TOP_LIST;
int H10_SQ[10];

void init_chess() {
    const int kdf[8] = {1,2,-1,-2,1,2,-1,-2}, kdr[8] = {2,1,2,1,-2,-1,-2,-1};
    for (int s = 0; s < 64; s++) {
        uint64_t m = 0;
        int f = s % 8, r = s / 8;
        for (int d = 0; d < 8; d++) {
            int nf = f + kdf[d], nr = r + kdr[d];
            if (nf>=0 && nf<8 && nr>=0 && nr<8) m |= (1ULL << (nr*8 + nf));
        }
        KNIGHT_ATK[s] = m;
    }
    for (int f = 1; f <= 7; f++) {
        U17_LIST.push_back(sq_idx(f, 3));
        U17_LIST.push_back(sq_idx(f, 4));
    }
    U17_LIST.push_back(sq_idx(6, 2)); // g3
    U17_LIST.push_back(sq_idx(7, 2)); // h3
    U17_LIST.push_back(sq_idx(6, 5)); // g6
    for (int s : U17_LIST) U17_BB |= (1ULL << s);
    for (int f = 1; f <= 6; f++) {
        L_BOT_LIST.push_back(sq_idx(f, 3));
        L_TOP_LIST.push_back(sq_idx(f, 4));
    }
    int hi = 0;
    for (int f = 1; f <= 5; f++) for (int r = 3; r <= 4; r++) H10_SQ[hi++] = sq_idx(f, r);
}

// Piece types: 0=Q, 1=R, 2=Bl, 3=Bd, 4=WN, 5=BN
uint64_t bfs_reach(int pt, uint64_t starts_bb, uint64_t reg_bb) {
    uint64_t vis = 0;
    int q[64], qh = 0, qt = 0;
    uint64_t sb = starts_bb & reg_bb;
    while (sb) {
        int s = __builtin_ctzll(sb); sb &= sb - 1;
        if (pt == 2 && sq_col(s) != 1) continue;
        if (pt == 3 && sq_col(s) != 0) continue;
        if (pt == 4 && s == sq_idx(6, 5)) continue; // g6
        if (pt == 5 && (s == sq_idx(5, 1) || s == sq_idx(6, 2))) continue; // f2, g3
        vis |= (1ULL << s);
        q[qt++] = s;
    }
    const int odf[4]={1,-1,0,0}, odr[4]={0,0,1,-1};
    const int ddf[4]={1,1,-1,-1}, ddr[4]={1,-1,1,-1};
    while (qh < qt) {
        int u = q[qh++];
        if (pt == 4 || pt == 5) {
            uint64_t m = KNIGHT_ATK[u] & reg_bb & ~vis;
            if (pt == 4) m &= ~(1ULL << sq_idx(6, 5));
            if (pt == 5) m &= ~((1ULL << sq_idx(5, 1)) | (1ULL << sq_idx(6, 2)));
            while (m) {
                int v = __builtin_ctzll(m); m &= m - 1;
                vis |= (1ULL << v); q[qt++] = v;
            }
        } else {
            int f0 = u % 8, r0 = u / 8;
            if (pt == 0 || pt == 1) {
                for (int d = 0; d < 4; d++) {
                    int nf = f0+odf[d], nr = r0+odr[d];
                    while (nf>=0 && nf<8 && nr>=0 && nr<8) {
                        int v = nr*8+nf;
                        if (!(reg_bb & (1ULL<<v))) break;
                        if (!(vis & (1ULL<<v))) { vis |= (1ULL<<v); q[qt++] = v; }
                        nf += odf[d]; nr += odr[d];
                    }
                }
            }
            if (pt == 0 || pt == 2 || pt == 3) {
                for (int d = 0; d < 4; d++) {
                    int nf = f0+ddf[d], nr = r0+ddr[d];
                    while (nf>=0 && nf<8 && nr>=0 && nr<8) {
                        int v = nr*8+nf;
                        if (!(reg_bb & (1ULL<<v))) break;
                        if (!(vis & (1ULL<<v))) { vis |= (1ULL<<v); q[qt++] = v; }
                        nf += ddf[d]; nr += ddr[d];
                    }
                }
            }
        }
    }
    return vis;
}

void bfs_rook_dist(uint64_t starts_bb, uint64_t reg_bb, int dist[64]) {
    for (int i = 0; i < 64; i++) dist[i] = 999;
    int q[64], qh = 0, qt = 0;
    uint64_t sb = starts_bb & reg_bb;
    while (sb) {
        int s = __builtin_ctzll(sb); sb &= sb - 1;
        dist[s] = 0; q[qt++] = s;
    }
    const int odf[4]={1,-1,0,0}, odr[4]={0,0,1,-1};
    while (qh < qt) {
        int u = q[qh++], f0 = u % 8, r0 = u / 8;
        for (int d = 0; d < 4; d++) {
            int nf = f0+odf[d], nr = r0+odr[d];
            while (nf>=0 && nf<8 && nr>=0 && nr<8) {
                int v = nr*8+nf;
                if (!(reg_bb & (1ULL<<v))) break;
                if (dist[v] == 999) { dist[v] = dist[u] + 1; q[qt++] = v; }
                nf += odf[d]; nr += odr[d];
            }
        }
    }
}

// Masks for piece-safety exclusions
const uint64_t WN_U17_FORB = (1ULL<<sq_idx(2,3))|(1ULL<<sq_idx(4,4))|(1ULL<<sq_idx(6,3))|(1ULL<<sq_idx(7,3))|(1ULL<<sq_idx(6,5));
const uint64_t BN_FIN_FORB = (1ULL<<sq_idx(5,1))|(1ULL<<sq_idx(6,2))|(1ULL<<sq_idx(3,7))|(1ULL<<sq_idx(3,5))|(1ULL<<sq_idx(4,4))|(1ULL<<sq_idx(6,4))|(1ULL<<sq_idx(6,3));
const uint64_t WN_FIN_FORB = (1ULL<<sq_idx(5,6))|(1ULL<<sq_idx(6,5));
const uint64_t B_DIAG_ALWAYS = (1ULL<<sq_idx(4,7))|(1ULL<<sq_idx(6,5))|(1ULL<<sq_idx(7,4));
const uint64_t B_DIAG_EOPEN  = (1ULL<<sq_idx(3,4))|(1ULL<<sq_idx(2,3))|(1ULL<<sq_idx(1,2))|(1ULL<<sq_idx(0,1));

int pts_to_mask10(int pt_mask6, int sq, bool b_e_open, uint64_t r7_forb) {
    int m = 0;
    uint64_t sb = 1ULL << sq;
    if (pt_mask6 & (1<<0)) m |= (1<<0);
    if (pt_mask6 & (1<<1)) m |= (1<<1);
    if (pt_mask6 & (1<<2)) m |= (1<<2);
    if (pt_mask6 & (1<<3)) m |= (1<<3);
    if ((pt_mask6 & (1<<4)) && !(sb & WN_FIN_FORB) && !((sb & U17_BB) && (sb & WN_U17_FORB))) m |= (1<<4);
    if ((pt_mask6 & (1<<0)) && !(sb & B_DIAG_ALWAYS) && !(sb & r7_forb) && !(b_e_open && (sb & B_DIAG_EOPEN))) m |= (1<<5);
    if ((pt_mask6 & (1<<1)) && !(sb & r7_forb)) m |= (1<<6);
    if ((pt_mask6 & (1<<2)) && !(sb & B_DIAG_ALWAYS) && !(b_e_open && (sb & B_DIAG_EOPEN))) m |= (1<<7);
    if (pt_mask6 & (1<<3)) m |= (1<<8);
    if ((pt_mask6 & (1<<5)) && !(sb & BN_FIN_FORB)) m |= (1<<9);
    return m;
}

// Completely independent counting engine:
// Group identical 10-bit square masks `(m, count c)` and apply exact binomial expansion!
// State index = m9 * 3 + bn (0..1535). Uses exact 64-bit unsigned ints (wait: intermediate sums fit in uint64_t?
// Max 11-officer placements on 40 squares is 3e15 < 2^52! So uint64_t has 1000x headroom, and final sums use mpz_class!).
void add_group_multinomial(array<uint64_t, 1536>& dp, int mask10, int c, int max_tot) {
    if (mask10 == 0 || c == 0) return;
    // Choose a subset `s` of singletons (up to min(c, popcount)) and `b` in {0,1,2} BNs
    // with popcount(s) + b <= c, multiplying by P(c, popcount(s)) * C(c - popcount(s), b)
    // Wait: placing identical BNs on distinct squares -> C(c - k, b) (unordered!) while distinct singletons -> P(c, k) = k! * C(c, k)!
    // Let's build the transition list (add_m9, add_bn, coeff) for this group ONCE!
    int singles[9], ns = 0;
    for (int i = 0; i < 9; i++) if (mask10 & (1<<i)) singles[ns++] = i;
    bool has_bn = (mask10 & (1<<9)) != 0;

    // Precompute C(n, k) and P(n, k) up to 40
    static uint64_t C[45][45], P[45][45];
    static bool inited = false;
    if (!inited) {
        for (int n = 0; n < 45; n++) {
            C[n][0] = P[n][0] = 1;
            for (int k = 1; k <= n; k++) {
                C[n][k] = C[n-1][k-1] + C[n-1][k];
                P[n][k] = P[n][k-1] * (n - k + 1);
            }
        }
        inited = true;
    }

    struct Trans { int m9, bn; uint64_t w; };
    vector<Trans> tr;
    // Enumerate subsets of singles of size <= min(c, max_tot)
    for (int sub = 0; sub < (1 << ns); sub++) {
        int k = __builtin_popcount(sub);
        if (k > c || k > max_tot) continue;
        int m9 = 0;
        for (int i = 0; i < ns; i++) if (sub & (1<<i)) m9 |= (1 << singles[i]);
        int rem = c - k;
        for (int b = 0; b <= (has_bn ? 2 : 0); b++) {
            if (b > rem || k + b > max_tot) continue;
            // Number of ways to assign these k distinct singletons and b identical BNs to c labeled squares:
            // First pick ordered squares for the k singletons: P(c, k), then pick unordered b squares from remaining c-k: C(c-k, b)!
            uint64_t w = P[c][k] * C[rem][b];
            tr.push_back({m9, b, w});
        }
    }

    array<uint64_t, 1536> nxt{};
    for (int m9 = 0; m9 < 512; m9++) {
        int k0 = __builtin_popcount(m9);
        for (int bn = 0; bn <= 2; bn++) {
            uint64_t val = dp[m9 * 3 + bn];
            if (!val) continue;
            if (k0 + bn > max_tot) continue;
            for (const auto& t : tr) {
                if ((m9 & t.m9) == 0 && bn + t.bn <= 2 && k0 + bn + __builtin_popcount(t.m9) + t.bn <= max_tot) {
                    nxt[(m9 | t.m9) * 3 + (bn + t.bn)] += val * t.w;
                }
            }
        }
    }
    dp = nxt;
}

array<uint64_t, 1536> count_from_masks(const vector<int>& masks, int max_tot) {
    map<int, int> freq;
    for (int m : masks) if (m) freq[m]++;
    array<uint64_t, 1536> dp{};
    dp[0] = 1;
    for (auto [m, c] : freq) add_group_multinomial(dp, m, c, max_tot);
    return dp;
}

int main() {
    init_chess();
    // Precompute U17 weighted DP for all (cleared_mask10 in 0..1023, b_e_open in 0..1)
    static array<uint64_t, 1536> u17_cache[1024][2];
    static bool u17_done[1024][2]{};
    auto get_u17 = [&](int cm, int eo) -> const array<uint64_t, 1536>& {
        if (u17_done[cm][eo]) return u17_cache[cm][eo];
        array<uint64_t, 1536> tot{};
        uint64_t h_cl[4] = {
            0,
            (1ULL<<sq_idx(7,2)),
            (1ULL<<sq_idx(7,2))|(1ULL<<sq_idx(7,3)),
            (1ULL<<sq_idx(7,2))|(1ULL<<sq_idx(7,3))|(1ULL<<sq_idx(7,4))
        };
        uint64_t cl_bb = 0;
        for (int i = 0; i < 10; i++) if (cm & (1<<i)) cl_bb |= (1ULL << H10_SQ[i]);
        for (int h = 0; h < 4; h++) {
            vector<int> masks;
            for (int sq : U17_LIST) {
                uint64_t sb = 1ULL << sq;
                if (sb & (h_cl[h] | cl_bb)) continue;
                int pt6 = (1<<0)|(1<<1)|(1<<4)|(1<<5)|(sq_col(sq) ? (1<<2) : (1<<3));
                masks.push_back(pts_to_mask10(pt6, sq, eo != 0, 0));
            }
            auto sub = count_from_masks(masks, 5);
            for (int i = 0; i < 1536; i++) tot[i] += sub[i];
        }
        u17_cache[cm][eo] = tot;
        u17_done[cm][eo] = true;
        return u17_cache[cm][eo];
    };

    // Build per-file P1 -> list of (cleared_mask10, b_e_open)
    struct Exp { int cm; bool eo; };
    auto build_file_map = [&](int f, int wmin, int bmin_extra, int bmax) {
        map<pair<int,int>, vector<Exp>> mp;
        for (int w = wmin; w < bmax; w++) {
            for (int b = max(w + 1, bmin_extra); b <= bmax; b++) {
                int p1w = (w==1||w==2||w==5) ? w : 2;
                int p1b = (b==6||b==5||b==2) ? b : 5;
                int cm = 0;
                if (w==3||w==4) for (int r=3; r<=w; r++) cm |= (1 << ((f-1)*2 + (r-3)));
                if (b==3||b==4) for (int r=b; r<=4; r++) cm |= (1 << ((f-1)*2 + (r-3)));
                mp[{p1w, p1b}].push_back({cm, f==4 && b<5});
            }
        }
        return mp;
    };
    auto gb = build_file_map(1, 1, 2, 6);
    auto gc = build_file_map(2, 1, 2, 6);
    auto gd = build_file_map(3, 1, 2, 6);
    auto ge = build_file_map(4, 2, 3, 5);
    auto gf = build_file_map(5, 1, 3, 5);

    uint64_t lbot_bb = 0, ltop_bb = 0;
    for (int s : L_BOT_LIST) lbot_bb |= (1ULL << s);
    for (int s : L_TOP_LIST) ltop_bb |= (1ULL << s);
    const uint64_t KN_BOT[2] = {
        (1ULL<<sq_idx(1,3))|(1ULL<<sq_idx(3,3))|(1ULL<<sq_idx(4,3))|(1ULL<<sq_idx(5,3)), // WN: b4,d4,e4,f4
        (1ULL<<sq_idx(1,3))|(1ULL<<sq_idx(2,3))|(1ULL<<sq_idx(5,3))|(1ULL<<sq_idx(6,3)), // BN: b4,c4,f4,g4
    };
    const uint64_t KN_TOP[2] = {
        (1ULL<<sq_idx(2,4))|(1ULL<<sq_idx(3,4))|(1ULL<<sq_idx(5,4))|(1ULL<<sq_idx(6,4)), // WN: c5,d5,f5,g5
        (1ULL<<sq_idx(3,4))|(1ULL<<sq_idx(4,4)),                                         // BN: d5,e5
    };
    const int R1_SQS[5] = {4, 3, 2, 1, 0}; // e1,d1,c1,b1,a1

    mpz_class total_single_wing = 0;
    int p1_cnt = 0;
    for (auto& [p1b, vb] : gb)
    for (auto& [p1c, vc] : gc)
    for (auto& [p1d, vd] : gd) {
        if (p1b.first == 1 && p1d.first == 1) continue;
        if (p1b.second == 6 && p1d.second == 6) continue;
        for (auto& [p1e, ve] : ge)
        for (auto& [p1f, vf] : gf) {
            p1_cnt++;
            uint64_t pawns = (1ULL<<sq_idx(0,3))|(1ULL<<sq_idx(0,4));
            pair<int,int> arr[5] = {p1b, p1c, p1d, p1e, p1f};
            for (int i = 0; i < 5; i++) {
                pawns |= (1ULL << sq_idx(i+1, arr[i].first));
                pawns |= (1ULL << sq_idx(i+1, arr[i].second));
            }
            uint64_t occ = SHELTER_BB | pawns;
            vector<int> ebot, etop;
            for (int s = 0; s < 64; s++) {
                if ((occ | U17_BB) & (1ULL<<s)) continue;
                if (s/8 <= 2) ebot.push_back(s);
                else if (s/8 >= 5) etop.push_back(s);
            }
            int pt_mask[64]{};
            auto do_peel = [&](vector<int>& ext, uint64_t lane_bb, bool is_bot) {
                uint64_t ext_bb = 0; for (int s : ext) ext_bb |= (1ULL<<s);
                int rdist[64];
                bfs_rook_dist(lane_bb, ext_bb | lane_bb, rdist);
                sort(ext.begin(), ext.end(), [&](int a, int b) {
                    int da = rdist[a], db = rdist[b];
                    if (da != db) return da > db;
                    int ra = is_bot ? (3 - a/8) : (a/8 - 4);
                    int rb = is_bot ? (3 - b/8) : (b/8 - 4);
                    if (ra != rb) return ra > rb;
                    return (a%8) > (b%8);
                });
                uint64_t rem = ext_bb;
                for (int sq : ext) {
                    uint64_t reg = lane_bb | rem;
                    int m6 = 0;
                    for (int pt = 0; pt < 6; pt++) {
                        uint64_t st = (pt < 4) ? lane_bb : (is_bot ? KN_BOT[pt-4] : KN_TOP[pt-4]);
                        if (bfs_reach(pt, st, reg) & (1ULL<<sq)) m6 |= (1<<pt);
                    }
                    pt_mask[sq] = m6;
                    rem ^= (1ULL<<sq);
                }
            };
            do_peel(ebot, lbot_bb, true);
            do_peel(etop, ltop_bb, false);

            uint64_t r7_forb = 0;
            for (int f = 4; f >= 0; f--) {
                int s = sq_idx(f, 6);
                if (pawns & (1ULL<<s)) break;
                r7_forb |= (1ULL<<s);
            }

            // Compute weighted exterior DP for eo=0 and eo=1
            array<uint64_t, 1536> ext_dp[2];
            for (int eo = 0; eo < 2; eo++) {
                vector<int> base_m;
                for (int sq : ebot) if (sq > 4) base_m.push_back(pts_to_mask10(pt_mask[sq], sq, eo!=0, r7_forb));
                for (int sq : etop) base_m.push_back(pts_to_mask10(pt_mask[sq], sq, eo!=0, r7_forb));
                auto cur = count_from_masks(base_m, 11);
                array<uint64_t, 1536> tot = cur; // a1
                for (int idx = 4; idx >= 0; idx--) {
                    int r1_m = pts_to_mask10(pt_mask[R1_SQS[idx]], R1_SQS[idx], eo!=0, r7_forb);
                    add_group_multinomial(cur, r1_m, 1, 11);
                    uint64_t w = (idx == 0) ? 2 : 1;
                    for (int i = 0; i < 1536; i++) tot[i] += w * cur[i];
                }
                ext_dp[eo] = tot;
            }

            // Aggregate cleared masks across files b..f
            map<pair<int,int>, uint64_t> cl_dist;
            cl_dist[{0, 0}] = 1;
            const vector<Exp>* vecs[5] = {&vb, &vc, &vd, &ve, &vf};
            for (int fi = 0; fi < 5; fi++) {
                map<pair<int,int>, uint64_t> nxt;
                for (auto [k0, cnt0] : cl_dist) {
                    for (const auto& ex : *vecs[fi]) {
                        nxt[{k0.first | ex.cm, k0.second | (ex.eo ? 1 : 0)}] += cnt0;
                    }
                }
                cl_dist.swap(nxt);
            }
            for (auto [key, np] : cl_dist) {
                const auto& udp = get_u17(key.first, key.second);
                const auto& edp = ext_dp[key.second];
                mpz_class ways = 0;
                for (int u9 = 0; u9 < 512; u9++) {
                    for (int ubn = 0; ubn <= 2; ubn++) {
                        uint64_t uv = udp[u9*3 + ubn];
                        if (!uv) continue;
                        uint64_t ev = edp[(511 ^ u9)*3 + (2 - ubn)];
                        if (ev) ways += mpz_class((unsigned long)uv) * mpz_class((unsigned long)ev);
                    }
                }
                total_single_wing += mpz_class((unsigned long)np) * ways;
            }
        }
    }
    mpz_class per_winner = total_single_wing * 2;
    mpz_class prior_wing("146167087344");
    mpz_class grand_each = per_winner + prior_wing;
    cout << "INDEPENDENT C++20+GMP CROSS-CHECK (P1 layouts=" << p1_cnt << "):" << endl;
    cout << "  Single wing:           " << total_single_wing << endl;
    cout << "  Track A per winner:    " << per_winner << endl;
    cout << "  Total 32p per winner:  " << grand_each << endl;
    cout << "  Total 32p combined:    " << (grand_each * 2) << endl;
    mpz_class py_expected("24051167801644462668");
    assert(per_winner == py_expected);
    cout << "EXACT BIT-FOR-BIT INTEGER MATCH WITH PYTHON COUNTER VERIFIED!!" << endl;
    return 0;
}
