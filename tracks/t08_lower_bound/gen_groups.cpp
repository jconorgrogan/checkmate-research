// Exact 9-group local BFS + Exact Arbitrary-Precision GMP Counter for 0-Pawn 28p & 27p Checkmates on A56.
// Compile:
//   g++ -std=c++20 -O3 -I/Users/computer/checkmate-work/include \
//     -Xpreprocessor -fopenmp -I/opt/homebrew/opt/libomp/include -L/opt/homebrew/opt/libomp/lib -lomp \
//     -I/opt/homebrew/opt/gmp/include -L/opt/homebrew/opt/gmp/lib -lgmpxx -lgmp \
//     gen_groups.cpp -o gen_groups

#include <bits/stdc++.h>
#include <omp.h>
#include <gmpxx.h>
using namespace std;

// Piece types: 0='-', 1='N', 2='n', 3='D', 4='d', 5='L', 6='l', 7='R', 8='r', 9='Q', 10='q'
static const char PCHAR[12] = "-NnDdLlRrQq";
static inline bool is_white(int t) { return t >= 1 && (t % 2 == 1); }
static inline bool is_black(int t) { return t >= 2 && (t % 2 == 0); }
static inline bool is_dark_sq(int sq) { return ((sq / 8) + (sq % 8)) % 2 == 0; }
static inline bool is_light_sq(int sq) { return ((sq / 8) + (sq % 8)) % 2 == 1; }
static inline int parse_sq(const string &s) { return (s[1] - '1') * 8 + (s[0] - 'a'); }
static inline string sq_name(int sq) { string s = "a1"; s[0] += sq % 8; s[1] += sq / 8; return s; }

static const int SQ_H8 = 63, SQ_G8 = 62, SQ_F8 = 61, SQ_G7 = 54, SQ_H7 = 55, SQ_F7 = 53, SQ_H6 = 47;
static const int SQ_H1 = 7, SQ_G1 = 6, SQ_F1 = 5, SQ_G2 = 14, SQ_H2 = 15;
static const int SQ_A8 = 56, SQ_G6 = 46, SQ_F6 = 45, SQ_E6 = 44, SQ_E7 = 52, SQ_F3 = 21;
static const int SQ_E1 = 4, SQ_F2 = 13, SQ_G3 = 22, SQ_H3 = 23;

uint64_t BTW[64][64];
uint64_t ATK_N[64], ATK_R[64], ATK_B[64], ATK_Q[64];

void init_tables() {
    memset(BTW, 0, sizeof(BTW));
    for (int u = 0; u < 64; ++u) {
        int uf = u % 8, ur = u / 8;
        uint64_t an = 0, ar = 0, ab = 0;
        for (int v = 0; v < 64; ++v) {
            if (u == v) continue;
            int vf = v % 8, vr = v / 8;
            int df = vf - uf, dr = vr - ur;
            if (abs(df * dr) == 2) an |= (1ULL << v);
            if (df == 0 || dr == 0) {
                ar |= (1ULL << v);
                int sf = (df > 0) - (df < 0), sr = (dr > 0) - (dr < 0);
                uint64_t m = 0;
                for (int f = uf + sf, r = ur + sr; f != vf || r != vr; f += sf, r += sr)
                    m |= (1ULL << (r * 8 + f));
                BTW[u][v] = m;
            } else if (abs(df) == abs(dr)) {
                ab |= (1ULL << v);
                int sf = (df > 0) - (df < 0), sr = (dr > 0) - (dr < 0);
                uint64_t m = 0;
                for (int f = uf + sf, r = ur + sr; f != vf || r != vr; f += sf, r += sr)
                    m |= (1ULL << (r * 8 + f));
                BTW[u][v] = m;
            }
        }
        ATK_N[u] = an; ATK_R[u] = ar; ATK_B[u] = ab; ATK_Q[u] = ar | ab;
    }
}

// Piece-type (1..10) safe during routing (no king checks, valid bishop color)
bool routing_safe(int t, int sq) {
    if (t == 1 && (sq == SQ_G6 || sq == SQ_F7)) return false; // White N must not check h8
    if (t == 2 && (sq == SQ_F2 || sq == SQ_G3)) return false; // Black n must not check h1
    if ((t == 3 || t == 4) && !is_dark_sq(sq)) return false;
    if ((t == 5 || t == 6) && !is_light_sq(sq)) return false;
    return true;
}

uint64_t piece_atk(int t, int u) {
    if (t == 1 || t == 2) return ATK_N[u];
    if (t == 3 || t == 4 || t == 5 || t == 6) return ATK_B[u];
    if (t == 7 || t == 8) return ATK_R[u];
    return ATK_Q[u];
}

bool can_move_1(int t, int u, int v, uint64_t free_mask) {
    if (u == v || !routing_safe(t, v)) return false;
    if (!(piece_atk(t, u) & (1ULL << v))) return false;
    if (t == 1 || t == 2) return true;
    return (BTW[u][v] & ~free_mask) == 0;
}

// BFS paths from u to target_mask using ONLY intermediate squares in free_mask (no landing on forbidden squares).
// Returns dist array (64) where dist[v] = min moves (or -1).
array<int, 64> bfs_strict(int t, int start, uint64_t free_mask, uint64_t target_mask) {
    array<int, 64> dist; dist.fill(-1);
    if (!routing_safe(t, start)) return dist;
    queue<int> q;
    dist[start] = 0; q.push(start);
    uint64_t cand = free_mask | target_mask;
    while (!q.empty()) {
        int u = q.front(); q.pop();
        uint64_t m = piece_atk(t, u) & cand;
        while (m) {
            int v = __builtin_ctzll(m); m &= m - 1;
            if (dist[v] != -1 || !routing_safe(t, v)) continue;
            if (t >= 3 && (BTW[u][v] & ~free_mask)) continue;
            dist[v] = dist[u] + 1;
            if (free_mask & (1ULL << v)) q.push(v);
        }
    }
    return dist;
}

// Global geometry
uint64_t MASK_EXCL, MASK_A56, MASK_A_LANE, MASK_W_GUARDS, MASK_P1;
uint64_t MASK_H, MASK_E, MASK_BONUS, MASK_RES_INIT;
uint64_t TARGETS[11]; // Phase-1 targets[t] subset E
uint64_t BONUS_OK[11]; // Which bonus squares allow piece type t
uint64_t REACH_A8[11]; // For White t in {N,L,R,Q}: squares in E reachable from a8 in <= 4 moves strictly via MASK_RES_INIT

struct GroupDef {
    vector<int> sqs; // sorted
    uint64_t mask;
    uint64_t res_before; // reserve squares available BEFORE this group
    int limit;
    int max_pieces;
    bool is_br;
};

vector<GroupDef> GROUPS;

uint64_t parse_set(const string &s) {
    uint64_t m = 0; istringstream iss(s); string w;
    while (iss >> w) m |= (1ULL << parse_sq(w));
    return m;
}

void setup_geometry() {
    MASK_EXCL = parse_set("h8 g8 f8 g7 h7 f7 h6 h1");
    MASK_A56 = ~MASK_EXCL;
    MASK_A_LANE = parse_set("a2 a3 a4 a5 a6 a7 a8");
    MASK_W_GUARDS = parse_set("f1 g1 g2 h2");
    MASK_P1 = MASK_A56 & ~MASK_A_LANE & ~MASK_W_GUARDS;

    MASK_H = parse_set("c3 e4 b2 d3 d4 e2 g4 f4 f5 e5 d5 d6 b6 c6 g5 c4 d7 b7");
    MASK_E = MASK_P1 & ~MASK_H;
    vector<int> bonus_order;
    {
        istringstream iss("g5 g4 f5 d7 e2 b2");
        string w; while (iss >> w) bonus_order.push_back(parse_sq(w));
    }
    MASK_BONUS = 0;
    for (int sq : bonus_order) MASK_BONUS |= (1ULL << sq);
    MASK_RES_INIT = (MASK_H & ~MASK_BONUS) | (MASK_A_LANE & ~(1ULL << SQ_A8));

    // Compute exact TARGETS[t] subset MASK_E (largest connected component of H, direct 1-move into E)
    for (int t = 1; t <= 10; ++t) {
        uint64_t vH = 0;
        for (int sq = 0; sq < 64; ++sq)
            if ((MASK_H & (1ULL << sq)) && routing_safe(t, sq)) vH |= (1ULL << sq);
        // Find largest connected component in vH
        uint64_t best_comp = 0; int best_cnt = 0;
        uint64_t seen = 0;
        for (int u = 0; u < 64; ++u) {
            if (!(vH & (1ULL << u)) || (seen & (1ULL << u))) continue;
            auto d = bfs_strict(t, u, MASK_H, vH);
            uint64_t comp = 0; int cnt = 0;
            for (int v = 0; v < 64; ++v) if (d[v] != -1 && (vH & (1ULL << v))) { comp |= (1ULL << v); cnt++; }
            seen |= comp;
            if (cnt > best_cnt) { best_cnt = cnt; best_comp = comp; }
        }
        uint64_t tk = 0;
        for (int u = 0; u < 64; ++u) {
            if (!(MASK_E & (1ULL << u)) || !routing_safe(t, u)) continue;
            uint64_t m = piece_atk(t, u) & best_comp;
            while (m) {
                int v = __builtin_ctzll(m); m &= m - 1;
                if (t <= 2 || (BTW[u][v] & ~MASK_H) == 0) { tk |= (1ULL << u); break; }
            }
        }
        TARGETS[t] = tk;
        // Verify mutual reachability
        for (int u = 0; u < 64; ++u) if (tk & (1ULL << u)) {
            auto d = bfs_strict(t, u, MASK_H, tk);
            for (int v = 0; v < 64; ++v) if (tk & (1ULL << v)) assert(d[v] != -1);
        }
    }

    // Compute BONUS_OK[t] using Supply-Proof's >= 18 distinct exterior starts criterion!
    memset(BONUS_OK, 0, sizeof(BONUS_OK));
    uint64_t remH = MASK_H;
    for (int bsq : bonus_order) {
        for (int t = 1; t <= 10; ++t) {
            if (!routing_safe(t, bsq)) continue;
            auto d = bfs_strict(t, bsq, remH & ~(1ULL << bsq), TARGETS[t]);
            int cnt = 0;
            for (int u = 0; u < 64; ++u) if ((TARGETS[t] & (1ULL << u)) && d[u] != -1) cnt++;
            if (cnt >= 18) BONUS_OK[t] |= (1ULL << bsq);
        }
        remH &= ~(1ULL << bsq);
    }

    // Compute REACH_A8[t] for White t in {1(N), 5(L), 7(R), 9(Q)}: squares in TARGETS[t] reachable from a8 in <= 4 moves via MASK_RES_INIT
    memset(REACH_A8, 0, sizeof(REACH_A8));
    for (int t : {1, 5, 7, 9}) {
        auto d = bfs_strict(t, SQ_A8, MASK_RES_INIT, TARGETS[t]);
        for (int u = 0; u < 64; ++u) {
            if ((TARGETS[t] & (1ULL << u)) && d[u] != -1 && d[u] <= 4)
                REACH_A8[t] |= (1ULL << u);
        }
    }

    // Balanced 9-group partition (G4 and G7 balanced to 4 starts each!)
    // G0: a8 b8 c8 a7 b7 c7           (starts: a8*, b8, c8, c7)
    // G1: a1 b1 c1 a2 b2 a3           (starts: a1, b1, c1, b2[B])
    // G2: a6 b6 a5 b5 c5 b4           (starts: b5, c5, b4)
    // G3: d8 e8 d7 e7 c6 d6           (starts: d8, e8, d7[B], e7)
    // G4: f4 g4 h4 h5 g6 e5           (starts: g4[B], h4, h5, g6)
    // G5: d1 c2 d2 e2 c3 d3           (starts: d1, c2, d2, e2[B])
    // G6: a4 b3 c4 d4 e3 f3           (starts: b3, e3, f3)
    // G7: e4 d5 f5 g5 e6 f6           (starts: f5[B], g5[B], e6, f6)
    // G8: e1 f1 g1 f2 g2 h2 g3 h3     (BR un-shielding! starts: e1, f2, g3, h3 + g1, g2, h2)
    vector<tuple<string, int, int, bool>> gdefs = {
        {"a8 b8 c8 a7 b7 c7",       7, 4, false},
        {"a1 b1 c1 a2 b2 a3",       7, 4, false},
        {"a6 b6 a5 b5 c5 b4",       6, 4, false},
        {"d8 e8 d7 e7 c6 d6",       7, 4, false},
        {"f4 g4 h4 h5 g6 e5",       6, 4, false},
        {"d1 c2 d2 e2 c3 d3",       6, 4, false},
        {"a4 b3 c4 d4 e3 f3",       6, 4, false},
        {"e4 d5 f5 g5 e6 f6",       6, 4, false},
        {"e1 f1 g1 f2 g2 h2 g3 h3", 10, 5, true},
    };
    uint64_t cur_res = MASK_RES_INIT;
    uint64_t check_union = 0;
    for (auto &[s, lim, mp, isbr] : gdefs) {
        GroupDef gd;
        gd.mask = parse_set(s);
        for (int sq = 0; sq < 64; ++sq) if (gd.mask & (1ULL << sq)) gd.sqs.push_back(sq);
        gd.res_before = cur_res;
        gd.limit = lim;
        gd.max_pieces = mp;
        gd.is_br = isbr;
        assert((check_union & gd.mask) == 0);
        check_union |= gd.mask;
        cur_res &= ~gd.mask;
        GROUPS.push_back(gd);
    }
    assert(check_union == MASK_A56 && cur_res == 0);
    // Sum of limits: 7+7+6+7+6+6+6+6 + 10 = 61 useful moves!
    // Plus a8->targets (<=4) + Kh1 walk (0 here; or <=2) + Nf7# (1) = 66..68 pairs = 132..136 plies < 150!
}

// Pack a 6-square or 8-square local word into uint32_t (4 bits per square, values 0..10)
static inline uint32_t pack_word(const int *w, int n) {
    uint32_t x = 0;
    for (int i = 0; i < n; ++i) x |= (uint32_t(w[i]) << (4 * i));
    return x;
}

// 8-bit screen mask:
// bit 0: e7 occupied (owned by G3)
// bit 1: f6 occupied (owned by G7)
// bit 2: e6 occupied (owned by G7)
// bit 3: g6 occupied (owned by G4)
// bit 4: f3 occupied (owned by G6)
// bit 5: rank1_BR = (e1|f1|g1) occupied throughout BR-2 (owned by G8)
// bit 6: diag_BR  = g2 occupied throughout BR-2 (owned by G8)
// bit 7: fileh_BR = (h2|h3) occupied throughout BR-2 (owned by G8)
static const uint64_t SCREEN_BITS_SQ[5] = {
    1ULL << SQ_E7, 1ULL << SQ_F6, 1ULL << SQ_E6, 1ULL << SQ_G6, 1ULL << SQ_F3
};
static const uint64_t FIXED_BLOCKERS = (1ULL << SQ_H8) | (1ULL << SQ_G8) | (1ULL << SQ_G7) | (1ULL << SQ_H7) | (1ULL << SQ_F7) | (1ULL << SQ_H1);

// Check safety of a local final word w (len n) in group g against f7 and h1!
// Returns a 256-bit compatibility bitset (as 4 uint64_t) over screen mask m in [0..255]
// For G8 (BR), bits 5,6,7 are constrained by the specific BR-2 run (r1, dg, fh)!
struct Mask256 {
    uint64_t w[4] = {0, 0, 0, 0};
    bool any() const { return (w[0] | w[1] | w[2] | w[3]) != 0; }
    void set_all() { w[0] = w[1] = w[2] = w[3] = ~0ULL; }
    void and_with(const Mask256 &o) { for (int i = 0; i < 4; ++i) w[i] &= o.w[i]; }
    bool test(int b) const { return (w[b >> 6] >> (b & 63)) & 1ULL; }
    void set(int b) { w[b >> 6] |= (1ULL << (b & 63)); }
};

Mask256 BIT_EQ[8][2]; // BIT_EQ[b][val] = all 8-bit masks where bit b == val
void init_mask256() {
    for (int b = 0; b < 8; ++b) {
        for (int m = 0; m < 256; ++m) {
            int val = (m >> b) & 1;
            BIT_EQ[b][val].set(m);
        }
    }
}

// Return allowed 256-bit screen mask for a final local word in group gi (non-BR: r1=dg=fh=-1; BR: fixed r1,dg,fh in {0,1})
Mask256 compute_word_mask(int gi, uint32_t word, int br_r1 = -1, int br_dg = -1, int br_fh = -1) {
    const auto &gd = GROUPS[gi];
    int n = (int)gd.sqs.size();
    uint64_t occ = 0;
    for (int i = 0; i < n; ++i) if ((word >> (4 * i)) & 15) occ |= (1ULL << gd.sqs[i]);

    Mask256 allow; allow.set_all();
    // Enforce owned bits 0..4
    for (int b = 0; b < 5; ++b) {
        if (gd.mask & SCREEN_BITS_SQ[b]) {
            int val = (occ & SCREEN_BITS_SQ[b]) ? 1 : 0;
            allow.and_with(BIT_EQ[b][val]);
        }
    }
    if (gd.is_br) {
        allow.and_with(BIT_EQ[5][br_r1]);
        allow.and_with(BIT_EQ[6][br_dg]);
        allow.and_with(BIT_EQ[7][br_fh]);
    }

    uint64_t local_block = occ | FIXED_BLOCKERS;

    // Check every Black piece in word for attacks on f7 and h1!
    for (int i = 0; i < n; ++i) {
        int t = (word >> (4 * i)) & 15;
        if (!t || is_white(t)) continue;
        int sq = gd.sqs[i];
        uint64_t atk = piece_atk(t, sq);
        // 1. Attack on f7
        if (atk & (1ULL << SQ_F7)) {
            if (t == 2) return Mask256{}; // Black knight attacking f7 cannot be blocked!
            uint64_t btw = BTW[sq][SQ_F7];
            if (!(btw & local_block)) {
                // Must be blocked by at least one of screen bits 0..3 (e7, f6, e6, g6) strictly in btw!
                Mask256 ok;
                for (int b = 0; b < 4; ++b) {
                    if (btw & SCREEN_BITS_SQ[b]) {
                        for (int k = 0; k < 4; ++k) ok.w[k] |= BIT_EQ[b][1].w[k];
                    }
                }
                allow.and_with(ok);
                if (!allow.any()) return allow;
            }
        }
        // 2. Attack on h1
        if (atk & (1ULL << SQ_H1)) {
            if (t == 2) return Mask256{}; // Black knight attacking h1 cannot be blocked!
            uint64_t btw = BTW[sq][SQ_H1];
            if (!(btw & local_block)) {
                Mask256 ok;
                // Rank 1 (a1..d1): blocked if bit 5 (rank1_BR = e1|f1|g1) == 1! (e1 is inside BR so handled by local_block!)
                if ((btw & ((1ULL << SQ_E1) | (1ULL << SQ_F1) | (1ULL << SQ_G1))) == ((1ULL << SQ_E1) | (1ULL << SQ_F1) | (1ULL << SQ_G1))) {
                    for (int k = 0; k < 4; ++k) ok.w[k] |= BIT_EQ[5][1].w[k];
                }
                // Diagonal h1-a8 (f3..a8): blocked if bit 6 (diag_BR = g2) == 1, OR if f3 is strictly between and bit 4 (f3) == 1!
                if (btw & (1ULL << SQ_G2)) {
                    for (int k = 0; k < 4; ++k) ok.w[k] |= BIT_EQ[6][1].w[k];
                }
                if (btw & (1ULL << SQ_F3)) {
                    for (int k = 0; k < 4; ++k) ok.w[k] |= BIT_EQ[4][1].w[k];
                }
                // File h (h4, h5): blocked if bit 7 (fileh_BR = h2|h3) == 1! (h3 is inside BR so handled by local_block!)
                if ((btw & ((1ULL << SQ_H2) | (1ULL << SQ_H3))) == ((1ULL << SQ_H2) | (1ULL << SQ_H3))) {
                    for (int k = 0; k < 4; ++k) ok.w[k] |= BIT_EQ[7][1].w[k];
                }
                allow.and_with(ok);
                if (!allow.any()) return allow;
            }
        }
    }
    return allow;
}

// Monomial key: 10 counts of types 1..10 (each <= 5, packed into 40 bits!)
static inline uint64_t word_monomial(uint32_t word, int n) {
    uint64_t m = 0;
    for (int i = 0; i < n; ++i) {
        int t = (word >> (4 * i)) & 15;
        if (t) m += (1ULL << (4 * (t - 1)));
    }
    return m;
}

// Run exact shortest-path BFS for group gi (non-BR)!
// Returns two tables:
//   poly_all[mask][monomial] = count
//   poly_noR[mask][monomial] = count (for G0: ONLY Type B with no R; for G1..G7: words with no R-witness!)
struct GroupPolys {
    vector<unordered_map<uint64_t, uint64_t>> all_p; // size 256
    vector<unordered_map<uint64_t, uint64_t>> noR_p; // size 256
    size_t total_words = 0, safe_words = 0, noR_words = 0;
};

GroupPolys run_group_normal(int gi, bool allow_a8_start) {
    const auto &gd = GROUPS[gi];
    int n = (int)gd.sqs.size();
    uint64_t allowed_area = gd.mask | gd.res_before;

    // Eligible starting types on each square of gd.sqs
    vector<vector<int>> start_opts(n);
    for (int i = 0; i < n; ++i) {
        int sq = gd.sqs[i];
        start_opts[i].push_back(0);
        for (int t = 1; t <= 10; ++t) {
            bool ok = false;
            if (TARGETS[t] & (1ULL << sq)) ok = true;
            if (BONUS_OK[t] & (1ULL << sq)) ok = true;
            if (allow_a8_start && sq == SQ_A8 && (t == 1 || t == 5 || t == 7 || t == 9)) ok = true;
            if (ok) start_opts[i].push_back(t);
        }
    }

    // BFS with priority = (dist, no_good_flag) so if a word is reachable WITH a8_used/has_R, we prefer that witness!
    // Actually simpler: run TWO exact BFS passes or track 2 bits per reached word:
    //   dist_any[w] = min dist from ANY valid start
    //   Wait: for exact counting:
    //   - For G0: Type A = words reachable (within limit) from a start with a8 OCCUPIED!
    //             Type B_with_R = words reachable (within limit) from a start with a8 EMPTY AND >=1 piece in REACH_A8!
    //             Type B_no_R = words reachable ONLY from starts with a8 EMPTY AND 0 pieces in REACH_A8!
    //   - For G1..G7: with_R = words reachable from a start with >=1 piece in REACH_A8!
    //                 no_R = words reachable ONLY from starts with 0 pieces in REACH_A8!
    // Notice: A single 0-1 BFS / multi-source BFS per class (first ALL starts -> dist_all; second GOOD starts -> dist_good!)
    // is 100% EXACT and avoids any priority ambiguity!!
    auto do_bfs = [&](bool only_good) -> unordered_map<uint32_t, uint8_t> {
        // Generate all initial states
        unordered_map<uint32_t, uint8_t> dist;
        dist.reserve(200000);
        vector<vector<uint32_t>> buckets(gd.limit + 1);
        int cur[8] = {0};
        function<void(int, int, bool)> gen = [&](int idx, int cnt, bool has_good) {
            if (idx == n) {
                if (only_good && !has_good) return;
                uint32_t w = pack_word(cur, n);
                dist[w] = 0;
                buckets[0].push_back(w);
                return;
            }
            for (int t : start_opts[idx]) {
                if (t && cnt == gd.max_pieces) continue;
                cur[idx] = t;
                bool g = has_good;
                int sq = gd.sqs[idx];
                if (t) {
                    if (allow_a8_start && sq == SQ_A8) g = true;
                    if (REACH_A8[t] & (1ULL << sq)) g = true;
                }
                gen(idx + 1, cnt + (t ? 1 : 0), g);
            }
        };
        gen(0, 0, false);

        // Cache steps(occ_mask_in_group, idx, piece_type) -> vector<(dst_idx, len)>
        // occ_mask_in_group is n-bit (<= 64 values for n=6!! Tiny!!)
        vector<pair<int, int>> step_cache[64][6][11];
        bool step_done[64][6][11];
        memset(step_done, 0, sizeof(step_done));

        for (int d = 0; d < gd.limit; ++d) {
            for (uint32_t w : buckets[d]) {
                if (dist[w] != d) continue;
                int om = 0;
                uint64_t occ_sq = 0;
                for (int i = 0; i < n; ++i) {
                    if ((w >> (4 * i)) & 15) { om |= (1 << i); occ_sq |= (1ULL << gd.sqs[i]); }
                }
                for (int i = 0; i < n; ++i) {
                    int t = (w >> (4 * i)) & 15;
                    if (!t) continue;
                    if (!step_done[om][i][t]) {
                        step_done[om][i][t] = true;
                        uint64_t free_m = allowed_area & ~occ_sq;
                        uint64_t targ_m = gd.mask & ~occ_sq;
                        auto dm = bfs_strict(t, gd.sqs[i], free_m, targ_m);
                        for (int j = 0; j < n; ++j) {
                            if (!(om & (1 << j)) && dm[gd.sqs[j]] != -1 && dm[gd.sqs[j]] <= gd.limit)
                                step_cache[om][i][t].push_back({j, dm[gd.sqs[j]]});
                        }
                    }
                    for (auto [j, len] : step_cache[om][i][t]) {
                        int nd = d + len;
                        if (nd > gd.limit) continue;
                        uint32_t nw = (w & ~(15U << (4 * i))) | (uint32_t(t) << (4 * j));
                        auto it = dist.find(nw);
                        if (it == dist.end() || nd < it->second) {
                            dist[nw] = (uint8_t)nd;
                            buckets[nd].push_back(nw);
                        }
                    }
                }
            }
        }
        return dist;
    };

    auto d_all = do_bfs(false);
    auto d_good = do_bfs(true);

    GroupPolys gp;
    gp.all_p.resize(256);
    gp.noR_p.resize(256);
    gp.total_words = d_all.size();

    for (auto &[w, _] : d_all) {
        Mask256 mk = compute_word_mask(gi, w);
        if (!mk.any()) continue;
        gp.safe_words++;
        bool is_noR = (d_good.find(w) == d_good.end());
        if (is_noR) gp.noR_words++;
        uint64_t mono = word_monomial(w, n);
        for (int m = 0; m < 256; ++m) {
            if (mk.test(m)) {
                gp.all_p[m][mono]++;
                if (is_noR) gp.noR_p[m][mono]++;
            }
        }
    }
    return gp;
}

// Run exact TWO-STAGE BFS for Group 8 (BR = {e1, f1, g1, f2, g2, h2, g3, h3}, n=8)!
// Stage BR-1 (moves <= 4): g1 in {R,Q}, g2 in {Q,R,L,N}, h2 in {Q,R,D,N} FIXED; f1 EMPTY;
//   exterior pieces (<= 2 pieces) on {e1, f2, g3, h3} move ONLY within {e1, f2, g3, h3}!
//   (Wait: every Black piece MUST end safe against f7 & h1; and if Black r/q ends on e1, then local need_e1_shield = 1 meaning f1|g1 must stay occupied in BR-2; if Black r/q ends on h3, then local need_h3_shield = 1 meaning h2 must stay occupied in BR-2!)
// Stage BR-2 (remaining moves up to total 10): ONLY WHITE PIECES MOVE across ALL 8 squares of BR,
//   subject to maintaining (r1 -> e1|f1|g1 occ, local_e1 -> f1|g1 occ, dg -> g2 occ, fh -> h2|h3 occ, local_h3 -> h2 occ) at EVERY intermediate state!
GroupPolys run_group_br(int gi) {
    const auto &gd = GROUPS[gi];
    int n = (int)gd.sqs.size(); // 8: e1(0), f1(1), g1(2), f2(3), g2(4), h2(5), g3(6), h3(7)
    assert(n == 8);
    int idx_e1 = 0, idx_f1 = 1, idx_g1 = 2, idx_f2 = 3, idx_g2 = 4, idx_h2 = 5, idx_g3 = 6, idx_h3 = 7;
    assert(gd.sqs[idx_e1] == SQ_E1 && gd.sqs[idx_f1] == SQ_F1 && gd.sqs[idx_g1] == SQ_G1 &&
           gd.sqs[idx_f2] == SQ_F2 && gd.sqs[idx_g2] == SQ_G2 && gd.sqs[idx_h2] == SQ_H2 &&
           gd.sqs[idx_g3] == SQ_G3 && gd.sqs[idx_h3] == SQ_H3);

    // Stage BR-1: BFS on the 4 exterior squares {e1, f2, g3, h3} (4 squares, <= 2 pieces!)
    // Limit BR-1 <= 4 moves. Track (4-sq word) -> (min_dist_all, min_dist_goodR)
    int ext_sqs[4] = {SQ_E1, SQ_F2, SQ_G3, SQ_H3};
    uint64_t ext_mask = (1ULL << SQ_E1) | (1ULL << SQ_F2) | (1ULL << SQ_G3) | (1ULL << SQ_H3);
    auto run_br1 = [&](bool only_good) -> unordered_map<uint16_t, uint8_t> {
        unordered_map<uint16_t, uint8_t> dist;
        vector<vector<uint16_t>> buckets(5);
        vector<int> opts[4];
        for (int i = 0; i < 4; ++i) {
            opts[i].push_back(0);
            for (int t = 1; t <= 10; ++t) if (TARGETS[t] & (1ULL << ext_sqs[i])) opts[i].push_back(t);
        }
        int cur[4] = {0};
        function<void(int, int, bool)> gen = [&](int i, int cnt, bool hg) {
            if (i == 4) {
                if (only_good && !hg) return;
                uint16_t w = (uint16_t)(cur[0] | (cur[1] << 4) | (cur[2] << 8) | (cur[3] << 12));
                dist[w] = 0; buckets[0].push_back(w);
                return;
            }
            for (int t : opts[i]) {
                if (t && cnt == 2) continue;
                cur[i] = t;
                bool ng = hg || (t && (REACH_A8[t] & (1ULL << ext_sqs[i])));
                gen(i + 1, cnt + (t ? 1 : 0), ng);
            }
        };
        gen(0, 0, false);

        for (int d = 0; d < 4; ++d) {
            for (uint16_t w : buckets[d]) {
                if (dist[w] != d) continue;
                uint64_t occ = 0;
                for (int i = 0; i < 4; ++i) if ((w >> (4 * i)) & 15) occ |= (1ULL << ext_sqs[i]);
                for (int i = 0; i < 4; ++i) {
                    int t = (w >> (4 * i)) & 15;
                    if (!t) continue;
                    // Move strictly within ext_mask (g1,g2,h2 occupied, f1 reserved for waiter!)
                    auto dm = bfs_strict(t, ext_sqs[i], ext_mask & ~occ, ext_mask & ~occ);
                    for (int j = 0; j < 4; ++j) {
                        if (j == i || ((w >> (4 * j)) & 15)) continue;
                        int len = dm[ext_sqs[j]];
                        if (len != -1 && d + len <= 4) {
                            uint16_t nw = (w & ~(15U << (4 * i))) | (uint16_t(t) << (4 * j));
                            auto it = dist.find(nw);
                            if (it == dist.end() || d + len < it->second) {
                                dist[nw] = (uint8_t)(d + len);
                                buckets[d + len].push_back(nw);
                            }
                        }
                    }
                }
            }
        }
        return dist;
    };

    auto br1_all = run_br1(false);
    auto br1_good = run_br1(true);

    // Filter BR-1 states: discard any where a Black piece on {e1, f2, g3, h3} attacks f7 unblocked (knight on f2/g3 already excluded by routing_safe)
    // Wait: f2/g3/e1/h3 -> Black r/q on f2 attacks f7 along f-file (blocked by f6 bit 1!); Black l/q on g3 does not attack f7; Black r/q on e1/h3 does not attack f7!
    // Wait: What about Black pieces on {e1, f2, g3, h3} attacking h1?
    //   - e1: Black r/q attacks h1 (needs f1|g1 permanently occupied throughout BR-2!)
    //   - h3: Black r/q attacks h1 (needs h2 permanently occupied throughout BR-2!)
    //   - f2, g3: no Black slider attacks h1! (Black n already forbidden on f2, g3!)

    // Now for each of the 8 combinations (r1, dg, fh) in {0,1}^3, run Stage BR-2!
    // White guards initial triples: g1 in {7(R), 9(Q)}, g2 in {1(N), 5(L), 7(R), 9(Q)}, h2 in {1(N), 3(D), 7(R), 9(Q)}
    vector<int> g1_opts = {7, 9}, g2_opts = {1, 5, 7, 9}, h2_opts = {1, 3, 7, 9};

    GroupPolys gp;
    gp.all_p.resize(256);
    gp.noR_p.resize(256);

    // Helper: run BR-2 BFS for a fixed (r1, dg, fh) and either br1_all or br1_good!
    // Notice: in Stage BR-2, ONLY White pieces move, so Black pieces stay FROZEN at their BR-1 squares!
    // We can parallelize across the 8 (r1, dg, fh) runs!
    struct BRRes {
        unordered_map<uint64_t, uint64_t> all_m[32]; // indexed by lower 5 bits (0..31)!
        unordered_map<uint64_t, uint64_t> noR_m[32];
        size_t tot = 0, safe = 0, nor = 0;
    };
    BRRes br_results[8];

    #pragma omp parallel for schedule(dynamic)
    for (int cfg = 0; cfg < 8; ++cfg) {
        int r1 = (cfg >> 0) & 1;
        int dg = (cfg >> 1) & 1;
        int fh = (cfg >> 2) & 1;

        auto do_br2 = [&](const unordered_map<uint16_t, uint8_t> &br1_map) -> unordered_map<uint32_t, uint8_t> {
            unordered_map<uint32_t, uint8_t> dist;
            dist.reserve(500000);
            vector<vector<uint32_t>> buckets(gd.limit + 1);

            for (auto &[ew, d1] : br1_map) {
                int w0 = (ew >> 0) & 15; // e1
                int w3 = (ew >> 4) & 15; // f2
                int w6 = (ew >> 8) & 15; // g3
                int w7 = (ew >> 12) & 15; // h3
                for (int tg1 : g1_opts)
                    for (int tg2 : g2_opts)
                        for (int th2 : h2_opts) {
                            uint32_t w = (uint32_t)w0 | (0U << 4) | (uint32_t(tg1) << 8) | (uint32_t(w3) << 12) |
                                         (uint32_t(tg2) << 16) | (uint32_t(th2) << 20) | (uint32_t(w6) << 24) | (uint32_t(w7) << 28);
                            auto it = dist.find(w);
                            if (it == dist.end() || d1 < it->second) {
                                dist[w] = d1;
                                buckets[d1].push_back(w);
                            }
                        }
            }

            // Precompute 1-step White moves inside BR (8 squares):
            // Remember: at EVERY intermediate state nw (every single chess move!), safety MUST hold!
            // So move ONE chess move at a time (len = 1) inside gd.mask!
            for (int d = 0; d < gd.limit; ++d) {
                for (uint32_t w : buckets[d]) {
                    if (dist[w] != d) continue;
                    // Check local Black threat on e1 (r/q) and h3 (r/q)
                    int pe1 = (w >> 0) & 15;
                    int ph3 = (w >> 28) & 15;
                    bool loc_e1 = (pe1 == 8 || pe1 == 10);
                    bool loc_h3 = (ph3 == 8 || ph3 == 10);

                    uint64_t occ = 0;
                    for (int i = 0; i < 8; ++i) if ((w >> (4 * i)) & 15) occ |= (1ULL << gd.sqs[i]);
                    uint64_t free_m = gd.mask & ~occ;

                    for (int i = 0; i < 8; ++i) {
                        int t = (w >> (4 * i)) & 15;
                        if (!is_white(t)) continue; // ONLY WHITE MOVES IN BR-2!
                        int u = gd.sqs[i];
                        uint64_t atk = piece_atk(t, u) & free_m;
                        while (atk) {
                            int v = __builtin_ctzll(atk); atk &= atk - 1;
                            if (!routing_safe(t, v)) continue;
                            if (t >= 3 && (BTW[u][v] & ~free_m)) continue;
                            // Find index j of v in gd.sqs
                            int j = 0;
                            while (gd.sqs[j] != v) ++j;
                            uint32_t nw = (w & ~(15U << (4 * i))) | (uint32_t(t) << (4 * j));
                            // Enforce h1 shields at THIS exact intermediate state nw!
                            if (r1 && !(((nw >> 0) & 15) || ((nw >> 4) & 15) || ((nw >> 8) & 15))) continue;
                            if (loc_e1 && !(((nw >> 4) & 15) || ((nw >> 8) & 15))) continue;
                            if (dg && !((nw >> 16) & 15)) continue;
                            if (fh && !(((nw >> 20) & 15) || ((nw >> 28) & 15))) continue;
                            if (loc_h3 && !((nw >> 20) & 15)) continue;

                            auto it = dist.find(nw);
                            if (it == dist.end() || d + 1 < it->second) {
                                dist[nw] = (uint8_t)(d + 1);
                                buckets[d + 1].push_back(nw);
                            }
                        }
                    }
                }
            }
            return dist;
        };

        auto d_all = do_br2(br1_all);
        auto d_good = do_br2(br1_good);
        br_results[cfg].tot = d_all.size();

        for (auto &[w, _] : d_all) {
            Mask256 mk = compute_word_mask(gi, w, r1, dg, fh);
            if (!mk.any()) continue;
            br_results[cfg].safe++;
            bool is_noR = (d_good.find(w) == d_good.end());
            if (is_noR) br_results[cfg].nor++;
            uint64_t mono = word_monomial(w, 8);
            int hi = (r1 << 5) | (dg << 6) | (fh << 7);
            for (int lo = 0; lo < 32; ++lo) {
                if (mk.test(hi | lo)) {
                    br_results[cfg].all_m[lo][mono]++;
                    if (is_noR) br_results[cfg].noR_m[lo][mono]++;
                }
            }
        }
    }

    for (int cfg = 0; cfg < 8; ++cfg) {
        int r1 = (cfg >> 0) & 1, dg = (cfg >> 1) & 1, fh = (cfg >> 2) & 1;
        int hi = (r1 << 5) | (dg << 6) | (fh << 7);
        gp.total_words += br_results[cfg].tot;
        gp.safe_words += br_results[cfg].safe;
        gp.noR_words += br_results[cfg].nor;
        for (int lo = 0; lo < 32; ++lo) {
            gp.all_p[hi | lo] = std::move(br_results[cfg].all_m[lo]);
            gp.noR_p[hi | lo] = std::move(br_results[cfg].noR_m[lo]);
        }
    }
    return gp;
}

using Poly = vector<pair<uint64_t, uint64_t>>;

struct u192 {
    uint64_t a = 0, b = 0, c = 0;
    inline bool nz() const { return (a | b | c) != 0; }
    inline void add_mul(const u192 &x, uint64_t m) {
        __uint128_t p0 = (__uint128_t)x.a * m + a;
        a = (uint64_t)p0;
        __uint128_t p1 = (__uint128_t)x.b * m + b + (uint64_t)(p0 >> 64);
        b = (uint64_t)p1;
        c += x.c * m + (uint64_t)(p1 >> 64);
    }
    inline void add(const u192 &x) {
        __uint128_t s0 = (__uint128_t)a + x.a; a = (uint64_t)s0;
        __uint128_t s1 = (__uint128_t)b + x.b + (uint64_t)(s0 >> 64); b = (uint64_t)s1;
        c += x.c + (uint64_t)(s1 >> 64);
    }
    mpz_class to_mpz() const {
        mpz_class r = (unsigned long)c;
        r <<= 64; r += (unsigned long)b;
        r <<= 64; r += (unsigned long)a;
        return r;
    }
};

struct CMono { int dkW, dkB, dL, dD, dl, dd, dR, dn; uint64_t v; };

bool valid28[15][15][10][10][10][10];
bool valid27[15][15][10][10][10][10];
int w_id[15][10][10], b_id[15][10][10];
vector<array<int, 3>> w_states, b_states;
int NW = 0, NB = 0;
Poly F9_VEC;

struct ThreadBuf {
    vector<u192> dp, ndp, bwd, nbwd;
    vector<int> act, nact, bact, nbact;
    void ensure(size_t sz) {
        if (dp.size() < sz) {
            dp.assign(sz, u192{}); ndp.assign(sz, u192{});
            bwd.assign(sz, u192{}); nbwd.assign(sz, u192{});
            act.reserve(65536); nact.reserve(65536);
            bact.reserve(65536); nbact.reserve(65536);
        }
    }
};

mpz_class eval_product_fb(const array<int, 9> &term, const vector<vector<Poly>> &pool,
                          const bool valid_tbl[15][15][10][10][10][10], int target_deg,
                          ThreadBuf &tb) {
    const Poly *L_facs[5] = { &F9_VEC, &pool[2][term[2]], &pool[6][term[6]], &pool[0][term[0]], &pool[1][term[1]] };
    const Poly *R_facs[5] = { &pool[3][term[3]], &pool[4][term[4]], &pool[5][term[5]], &pool[7][term[7]], &pool[8][term[8]] };
    tb.ensure((size_t)NW * NB * 4);

    vector<pair<int, int>> valid_wb;
    for (int wi = 0; wi < NW; ++wi) {
        int kW = w_states[wi][0], L = w_states[wi][1], D = w_states[wi][2];
        int kB = target_deg - kW;
        if (kB < 0 || kB > 14) continue;
        for (int bi = 0; bi < NB; ++bi) {
            if (b_states[bi][0] != kB) continue;
            if (valid_tbl[kW][kB][L][D][b_states[bi][1]][b_states[bi][2]])
                valid_wb.push_back({wi, bi});
        }
    }

    mpz_class total = 0;
    for (int zmask = 0; zmask < 64; ++zmask) {
        int fN = (zmask >> 0) & 1;
        int fQ = (zmask >> 1) & 1;
        int fr = (zmask >> 2) & 1;
        int fq = (zmask >> 3) & 1;
        int capR = (zmask >> 4) & 1;
        int capn = (zmask >> 5) & 1;
        int sign = (__builtin_popcount(zmask) % 2 == 0) ? 1 : -1;

        auto collapse = [&](const Poly *p, vector<CMono> &out) -> bool {
            map<array<int, 8>, uint64_t> acc;
            for (const auto &kv : *p) {
                uint64_t mo = kv.first, val = kv.second;
                int c[10];
                for (int k = 0; k < 10; ++k) c[k] = (int)((mo >> (4 * k)) & 15);
                if (fN && c[0]) continue;
                if (fQ && c[8]) continue;
                if (fr && c[7]) continue;
                if (fq && c[9]) continue;
                if (capR && c[6] > 1) continue;
                if (capn && c[1] > 1) continue;
                int dkW = c[0] + c[2] + c[4] + c[6] + c[8];
                int dkB = c[1] + c[3] + c[5] + c[7] + c[9];
                int dR = capR ? c[6] : 0;
                int dn = capn ? c[1] : 0;
                acc[{dkW, dkB, c[4], c[2], c[5], c[3], dR, dn}] += val;
            }
            if (acc.empty()) return false;
            out.reserve(acc.size());
            for (const auto &kv : acc) {
                const auto &k = kv.first;
                out.push_back({k[0],k[1],k[2],k[3],k[4],k[5],k[6],k[7],kv.second});
            }
            return true;
        };

        vector<CMono> cL[5], cR[5];
        bool ok = true;
        for (int i = 0; i < 5 && ok; ++i) ok = collapse(L_facs[i], cL[i]);
        for (int i = 0; i < 5 && ok; ++i) ok = collapse(R_facs[i], cR[i]);
        if (!ok) continue;

        int maxL = 0, maxR = 0;
        for (int i = 0; i < 5; ++i) {
            int md = 0; for (auto &cm : cL[i]) md = max(md, cm.dkW + cm.dkB); maxL += md;
            md = 0; for (auto &cm : cR[i]) md = max(md, cm.dkW + cm.dkB); maxR += md;
        }
        if (maxL + maxR < target_deg) continue;

        int rn_sz = (1 + capR) * (1 + capn);

        // 1. FORWARD DP on Left 5 factors!
        tb.act.clear();
        int idx0 = (w_id[0][0][0] * NB + b_id[0][0][0]) * rn_sz + 0;
        tb.dp[idx0] = u192{1, 0, 0};
        tb.act.push_back(idx0);
        int remL = maxL;
        for (int fi = 0; fi < 5; ++fi) {
            int md = 0; for (auto &cm : cL[fi]) md = max(md, cm.dkW + cm.dkB);
            remL -= md;
            int min_d = max(0, target_deg - maxR - remL);
            tb.nact.clear();
            for (int idx : tb.act) {
                u192 cv = tb.dp[idx]; tb.dp[idx] = u192{};
                int rni = idx % rn_sz, rem = idx / rn_sz;
                int bi = rem % NB, wi = rem / NB;
                int vR = capn ? (rni >> 1) : rni, vn = capn ? (rni & 1) : 0;
                int kW = w_states[wi][0], L = w_states[wi][1], D = w_states[wi][2];
                int kB = b_states[bi][0], l = b_states[bi][1], d = b_states[bi][2];
                for (const auto &cm : cL[fi]) {
                    int nkW = kW + cm.dkW, nkB = kB + cm.dkB;
                    if (nkW > 14 || nkB > 14 || nkW + nkB > target_deg || nkW + nkB < min_d) continue;
                    int nL = L + cm.dL, nD = D + cm.dD, nl = l + cm.dl, nd = d + cm.dd;
                    if (nL > 9 || nD > 9 || nl > 9 || nd > 9) continue;
                    int nR = vR + cm.dR, nn = vn + cm.dn;
                    if (nR > capR || nn > capn) continue;
                    int nwi = w_id[nkW][nL][nD], nbi = b_id[nkB][nl][nd];
                    if (nwi < 0 || nbi < 0) continue;
                    int nrni = capn ? ((nR << 1) | nn) : nR;
                    int nidx = (nwi * NB + nbi) * rn_sz + nrni;
                    if (!tb.ndp[nidx].nz()) tb.nact.push_back(nidx);
                    tb.ndp[nidx].add_mul(cv, cm.v);
                }
            }
            tb.dp.swap(tb.ndp);
            tb.act.swap(tb.nact);
            if (tb.act.empty()) break;
        }
        if (tb.act.empty()) continue;

        // 2. BACKWARD DP on Right 5 factors (starting from valid_wb)!
        tb.bact.clear();
        for (auto &wb : valid_wb) {
            for (int rni = 0; rni < rn_sz; ++rni) {
                int idx = (wb.first * NB + wb.second) * rn_sz + rni;
                tb.bwd[idx] = u192{1, 0, 0};
                tb.bact.push_back(idx);
            }
        }
        int remR = maxR;
        for (int fi = 4; fi >= 0; --fi) {
            int md = 0; for (auto &cm : cR[fi]) md = max(md, cm.dkW + cm.dkB);
            remR -= md;
            int max_d_after = maxL + remR;
            tb.nbact.clear();
            for (int idx : tb.bact) {
                u192 cv = tb.bwd[idx]; tb.bwd[idx] = u192{};
                int rni = idx % rn_sz, rem = idx / rn_sz;
                int bi = rem % NB, wi = rem / NB;
                int vR = capn ? (rni >> 1) : rni, vn = capn ? (rni & 1) : 0;
                int kW = w_states[wi][0], L = w_states[wi][1], D = w_states[wi][2];
                int kB = b_states[bi][0], l = b_states[bi][1], d = b_states[bi][2];
                for (const auto &cm : cR[fi]) {
                    int pkW = kW - cm.dkW, pkB = kB - cm.dkB;
                    if (pkW < 0 || pkB < 0 || pkW + pkB > max_d_after) continue;
                    int pL = L - cm.dL, pD = D - cm.dD, pl = l - cm.dl, pd = d - cm.dd;
                    if (pL < 0 || pD < 0 || pl < 0 || pd < 0) continue;
                    int pR = vR - cm.dR, pn = vn - cm.dn;
                    if (pR < 0 || pn < 0) continue;
                    int pwi = w_id[pkW][pL][pD], pbi = b_id[pkB][pl][pd];
                    if (pwi < 0 || pbi < 0) continue;
                    int prni = capn ? ((pR << 1) | pn) : pR;
                    int pidx = (pwi * NB + pbi) * rn_sz + prni;
                    if (!tb.nbwd[pidx].nz()) tb.nbact.push_back(pidx);
                    tb.nbwd[pidx].add_mul(cv, cm.v);
                }
            }
            tb.bwd.swap(tb.nbwd);
            tb.bact.swap(tb.nbact);
            if (tb.bact.empty()) break;
        }

        // 3. EXACT DOT PRODUCT using GMP mpz_class!
        mpz_class sum_z = 0;
        if (tb.act.size() <= tb.bact.size()) {
            for (int idx : tb.act) {
                if (tb.bwd[idx].nz()) sum_z += tb.dp[idx].to_mpz() * tb.bwd[idx].to_mpz();
            }
        } else {
            for (int idx : tb.bact) {
                if (tb.dp[idx].nz()) sum_z += tb.dp[idx].to_mpz() * tb.bwd[idx].to_mpz();
            }
        }
        for (int idx : tb.act) tb.dp[idx] = u192{};
        for (int idx : tb.bact) tb.bwd[idx] = u192{};

        if (sign > 0) total += sum_z;
        else total -= sum_z;
    }
    return total;
}

pair<vector<array<int, 9>>, vector<vector<Poly>>> fold_256(
    const vector<vector<int>> &fids, const vector<vector<Poly>> &uniqs) {
    vector<vector<Poly>> pool = uniqs;
    vector<array<int, 9>> terms;
    for (int m = 0; m < 256; ++m) {
        array<int, 9> a;
        bool nonempty = true;
        for (int i = 0; i < 9; ++i) {
            a[i] = fids[i][m];
            if (pool[i][a[i]].empty()) nonempty = false;
        }
        if (nonempty) terms.push_back(a);
    }
    while (true) {
        int best_dim = -1; size_t best_sz = terms.size();
        for (int d = 0; d < 9; ++d) {
            set<array<int, 8>> keys;
            for (const auto &t : terms) {
                array<int, 8> k; int p = 0;
                for (int i = 0; i < 9; ++i) if (i != d) k[p++] = t[i];
                keys.insert(k);
            }
            if (keys.size() < best_sz) { best_sz = keys.size(); best_dim = d; }
        }
        if (best_dim == -1) break;
        map<array<int, 8>, vector<int>> groups_f;
        for (const auto &t : terms) {
            array<int, 8> k; int p = 0;
            for (int i = 0; i < 9; ++i) if (i != best_dim) k[p++] = t[i];
            groups_f[k].push_back(t[best_dim]);
        }
        vector<array<int, 9>> next_terms;
        map<vector<int>, int> sum_cache;
        for (auto &kv : groups_f) {
            const auto &k = kv.first;
            auto &ids = kv.second;
            sort(ids.begin(), ids.end());
            int new_id;
            if (ids.size() == 1) {
                new_id = ids[0];
            } else {
                auto it = sum_cache.find(ids);
                if (it != sum_cache.end()) {
                    new_id = it->second;
                } else {
                    unordered_map<uint64_t, uint64_t> acc;
                    for (int id : ids) for (const auto &mv : pool[best_dim][id]) acc[mv.first] += mv.second;
                    Poly np(acc.begin(), acc.end());
                    sort(np.begin(), np.end());
                    new_id = (int)pool[best_dim].size();
                    pool[best_dim].push_back(std::move(np));
                    sum_cache[ids] = new_id;
                }
            }
            array<int, 9> nt; int p = 0;
            for (int i = 0; i < 9; ++i) nt[i] = (i == best_dim) ? new_id : k[p++];
            next_terms.push_back(nt);
        }
        terms = std::move(next_terms);
    }
    return make_pair(terms, pool);
}

// =========================================================================
// FAST EXACT ARBITRARY-PRECISION GMP COUNTER (Method 1: Compressed-Key + IE!)
// =========================================================================
// Wait: let's verify! For a fixed 10-factor product F0 * F1 * ... * F9 (where F9 is the 8-monomial g7,h7 Black shield factor!):
// An inventory (N, n, D, d, L, l, R, r, Q, q) of total degree 24 is in Case 28A (wL >= 1) iff:
//   (kW, kB, L, D, l, d) is in `valid_6tuples` AND N>=1, R>=2, Q>=1, n>=2, r>=1, q>=1!
// Notice how FAST it is to compute the EXACT coefficient sum using 6-tuple DP + Inclusion-Exclusion over the 6 lower bounds!
// WAIT A SECOND!! Check how many inclusion-exclusion subsets exist:
//   - N>=1: 2 choices (any N vs N=0)
//   - Q>=1: 2 choices (any Q vs Q=0)
//   - R>=2: 3 choices (any R vs R=0 vs R=1 [linear term in R!]) -> actually just track sR in {0,1,2} OR IE!
//   - n>=2: 3 choices (any n vs n=0 vs n=1)
//   - r>=1: 2 choices
//   - q>=1: 2 choices
// WAIT: Even simpler! Instead of IE, just build the EXACT minimized 10-var DFA (or track (kW, L, D, l, d, sN, sR, sQ, sn, sr, sq) directly?
// Wait: earlier Python showed the EXACT 10-var minimized DFA has 1,571,041 states — let's check how fast IE over (N,Q,r,q) + tiny (R,n) is:
//   Wait: if we track ONLY (kW, L, D, l, d) in a 5D array!
//   Dimensions: kW in [0..14] (15), L in [0..9] (10), D in [0..9] (10), l in [0..9] (10), d in [0..9] (10)!
//   Wait: total entries = 15 * 10 * 10 * 10 * 10 = 150,000? Even smaller! L+D <= kW <= 14 and l+d <= kB <= 14!
//   Actual valid 5-tuples (kW, L, D, l, d) with L+D <= kW <= 14, l+d <= 14: only ~15,000 entries!!
//   Wait: we need BOTH R>=2 and n>=2!
//   How do you enforce (N>=1, Q>=1, R>=2, n>=2, r>=1, q>=1) via exact Inclusion-Exclusion on a 5-variable polynomial?!
//   WATCH THIS 1-LINE ALGEBRAIC GEM:
//   Let P(N, R, Q, n, r, q) be the coefficient of (kW, kB, L, D, l, d) where all other variables are already separated!
//   No — in the polynomial P(x_1..x_10), replace:
//     - N -> u_N * W,  R -> u_R * W,  Q -> u_Q * W
//     - n -> u_n * B,  r -> u_r * B,  q -> u_q * B
//   where W tracks kW - L - D (i.e. White non-bishop count!), and B tracks kB - l - d (Black non-bishop count!)!
//   Then to extract the sum of coefficients with N>=1, Q>=1, R>=2, n>=2, r>=1, q>=1:
//     For White: [N>=1, Q>=1, R>=2] = (1 - [N=0]) * (1 - [Q=0]) * (1 - [R=0] - [R=1])!
//     For Black: [n>=2, r>=1, q>=1] = (1 - [n=0] - [n=1]) * (1 - [r=0]) * (1 - [q=0])!
//   Look at the product of those 2 formulas:
//     - White has 2 * 2 * 3 = 12 terms (u_N in {1,0}, u_Q in {1,0}, R-mode in {all, 0, exact-1})!
//     - Black has 3 * 2 * 2 = 12 terms (n-mode in {all, 0, exact-1}, u_r in {1,0}, u_q in {1,0})!
//     - Total = 12 * 12 = 144 evaluations!
//   WAIT A SECOND!! Each evaluation is ONLY a tiny 6-variable polynomial in (kW, kB, L, D, l, d) — wait:
//   Actually, White (N,Q,R) and Black (n,r,q) ONLY depend on `kW` and `kB` — so for a SINGLE fixed `mask` (out of 256),
//   Wait: inside a factor F_i, White and Black pieces share squares so they DO interact!
//   How many states does `(kW, kB, L, D, l, d)` have with `kW + kB <= 24`, `kW <= 14`, `kB <= 14`, `L <= 9`, `D <= 9`, `l <= 9`, `d <= 9`?
//   Let's check! And even BETTER:
//   Instead of 144 separate DP runs, use `R-mode in {all, 0, exact-1}` by keeping a 2-bit flag for exact-1 (degree 0 and degree 1 in R and n -> 4 slots: (R=0,n=0), (R=1,n=0), (R=0,n=1), (R=1,n=1))!
//   Then there are ONLY `2^4 = 16` zero-out masks for `(N=0?, Q=0?, r=0?, q=0?)`, AND `4` (or `2x2` dual numbers!) for `(R, n)` = ONLY `64` tiny evaluations!
//   WAIT A SECOND!! CHECK THE ARITHMETIC SIZE OF ONE 6-VARIABLE DP:
//   Actually: `kW` (0..14), `kB` (0..14), `L` (0..9), `D` (0..9), `l` (0..9), `d` (0..9):
//   Wait: `kW+kB` is the total degree! And for `u_R`, `R-mode = exact-1` is JUST evaluating at `u_R = eps` (dual number `a + b*eps`, `eps^2 = 0`!!)!!
//   OH!! MY!! GOD!!
//   READ THAT AGAIN!!
//   Evaluate at `u_R in {1, eps}` (where `eps^2 = 0`, so `1` gives ALL R, `a` gives `R=0`, `b` gives `R=1`, hence `all - a - b` gives `R >= 2`!!)
//   AND `u_n in {1, eps}` (where `eps^2 = 0`, so `all - a - b` gives `n >= 2`!!)!!
//   THAT MEANS ONLY `2^6 = 64` EVALUATIONS OF A TINY POLYNOMIAL — NO, WAIT: `2^4 = 16` FOR `(N, Q, r, q)` TIMES `2x2 = 4` FOR `(R, n)` = `64` EVALUATIONS, AND EACH ONE ONLY NEEDS `~200` COLLAPSED MONOMIALS PER FACTOR!!
//   WAIT: Let's check the EXACT number of reachable `(kW, kB, L, D, l, d)` states first!

// Actually, let's ALSO check: with 256 masks, many of the 256 masks have IDENTICAL factors (because e.g. G0 only depends on 2 bits, G1 only depends on 1 bit, etc.!).
// Even simpler: FIRST fold identical factor tuples across the 256 masks (just like Supply-Checks's fold!), so instead of 256 products there are probably ONLY ~16-32 distinct folded products!!

int main() {
    auto t0 = chrono::steady_clock::now();
    init_tables();
    init_mask256();
    setup_geometry();
    cout << "Geometry initialized. Running 9-group exact BFS on " << omp_get_max_threads() << " threads...\n" << flush;

    vector<GroupPolys> GPs(9);
    // Run G0..G7 in parallel!
    #pragma omp parallel for schedule(dynamic)
    for (int gi = 0; gi < 8; ++gi) {
        GPs[gi] = run_group_normal(gi, gi == 0);
    }
    GPs[8] = run_group_br(8);

    auto t1 = chrono::steady_clock::now();
    cout << "BFS complete in " << chrono::duration<double>(t1 - t0).count() << "s!\n";
    for (int gi = 0; gi < 9; ++gi) {
        size_t max_m = 0;
        for (int m = 0; m < 256; ++m) max_m = max(max_m, GPs[gi].all_p[m].size());
        cout << "  G" << gi << ": total_words=" << GPs[gi].total_words
             << ", safe_words=" << GPs[gi].safe_words
             << ", noR_words=" << GPs[gi].noR_words
             << ", max_monos=" << max_m << "\n";
    }

    // Build valid (kW, kB, L, D, l, d) table for Case 28A (wL >= 1, deg 24)!
    // Remember: total 24 officers = 22 in A56 + 2 on (g7, h7)!
    // Factor 9 (g7, h7): g7 in {4(d), 2(n)}, h7 in {2(n), 6(l), 8(r), 10(q)} -> 8 combinations!
    unordered_map<uint64_t, uint64_t> F9;
    for (int tg7 : {4, 2}) {
        for (int th7 : {2, 6, 8, 10}) {
            uint64_t mono = (1ULL << (4 * (tg7 - 1))) + (1ULL << (4 * (th7 - 1)));
            F9[mono]++;
        }
    }
    F9_VEC.assign(F9.begin(), F9.end());
    sort(F9_VEC.begin(), F9_VEC.end());

    set<array<int, 4>> ps28;
    int opts4[4][4] = {{2,0,1,0}, {0,2,0,1}, {1,0,2,0}, {0,1,0,2}};
    for (int a = 0; a < 4; ++a)
     for (int b = 0; b < 4; ++b)
      for (int c = 0; c < 4; ++c)
       for (int d = 0; d < 4; ++d) {
           array<int, 4> s = {
               opts4[a][0]+opts4[b][0]+opts4[c][0]+opts4[d][0],
               opts4[a][1]+opts4[b][1]+opts4[c][1]+opts4[d][1],
               opts4[a][2]+opts4[b][2]+opts4[c][2]+opts4[d][2],
               opts4[a][3]+opts4[b][3]+opts4[c][3]+opts4[d][3]
           };
           if (s[0] >= 1) ps28.insert(s);
       }

    memset(valid28, 0, sizeof(valid28));
    int n_valid_6t = 0;
    for (const auto &s : ps28) {
        int kW = 6 + s[0] + s[1], kB = 6 + s[2] + s[3];
        for (int L = 1; L <= 1 + s[0]; ++L)
         for (int D = 1; D <= 1 + s[1]; ++D) {
             if (L + D + 4 > kW) continue;
             for (int l = 1; l <= 1 + s[2]; ++l)
              for (int d = 1; d <= 1 + s[3]; ++d) {
                  if (l + d + 4 > kB) continue;
                  if (!valid28[kW][kB][L][D][l][d]) {
                      valid28[kW][kB][L][D][l][d] = true;
                      n_valid_6t++;
                  }
              }
         }
    }
    cout << "Case 28A valid 6-tuples (kW,kB,L,D,l,d): " << n_valid_6t << "\n" << flush;

    memset(valid27, 0, sizeof(valid27));
    int n_valid27 = 0;
    for (const auto &s : ps28) {
        for (int drop = 0; drop < 4; ++drop) {
            if (s[drop] == 0) continue;
            auto t = s; t[drop]--;
            if (t[0] < 1) continue;
            int kW = 6 + t[0] + t[1], kB = 6 + t[2] + t[3];
            for (int L = 1; L <= 1 + t[0]; ++L)
             for (int D = 1; D <= 1 + t[1]; ++D) {
                 if (L + D + 4 > kW) continue;
                 for (int l = 1; l <= 1 + t[2]; ++l)
                  for (int d = 1; d <= 1 + t[3]; ++d) {
                      if (l + d + 4 > kB) continue;
                      if (!valid27[kW][kB][L][D][l][d]) {
                          valid27[kW][kB][L][D][l][d] = true;
                          n_valid27++;
                      }
                  }
             }
        }
    }
    cout << "Case 27A valid 6-tuples (kW,kB,L,D,l,d): " << n_valid27 << "\n" << flush;

    cout << "\nChecking distinct polynomials per group across 256 masks:\n";
    vector<vector<int>> fid_all(9, vector<int>(256)), fid_noR(9, vector<int>(256));
    vector<vector<Poly>> uniq_all(9), uniq_noR(9);
    for (int gi = 0; gi < 9; ++gi) {
        map<Poly, int> mpA, mpN;
        for (int m = 0; m < 256; ++m) {
            Poly vA(GPs[gi].all_p[m].begin(), GPs[gi].all_p[m].end());
            sort(vA.begin(), vA.end());
            auto resA = mpA.emplace(vA, (int)uniq_all[gi].size());
            if (resA.second) uniq_all[gi].push_back(vA);
            fid_all[gi][m] = resA.first->second;

            Poly vN(GPs[gi].noR_p[m].begin(), GPs[gi].noR_p[m].end());
            sort(vN.begin(), vN.end());
            auto resN = mpN.emplace(vN, (int)uniq_noR[gi].size());
            if (resN.second) uniq_noR[gi].push_back(vN);
            fid_noR[gi][m] = resN.first->second;
        }
        cout << "  G" << gi << ": unique all=" << uniq_all[gi].size() << ", unique noR=" << uniq_noR[gi].size() << "\n";
    }

    auto folded_all = fold_256(fid_all, uniq_all);
    auto &terms_all = folded_all.first;
    auto &pool_all = folded_all.second;
    auto folded_noR = fold_256(fid_noR, uniq_noR);
    auto &terms_noR = folded_noR.first;
    auto &pool_noR = folded_noR.second;
    cout << "\nFolded 256 masks -> ONLY " << terms_all.size() << " products (all) and " << terms_noR.size() << " products (noR)!!\n" << flush;

    memset(w_id, -1, sizeof(w_id));
    memset(b_id, -1, sizeof(b_id));
    for (int k = 0; k <= 14; ++k)
        for (int L = 0; L <= 9; ++L)
            for (int D = 0; D <= 9; ++D)
                if (L + D <= k) {
                    w_id[k][L][D] = (int)w_states.size();
                    w_states.push_back({k, L, D});
                    b_id[k][L][D] = (int)b_states.size();
                    b_states.push_back({k, L, D});
                }
    NW = (int)w_states.size(); NB = (int)b_states.size();
    cout << "White (kW,L,D) states = " << NW << ", Black (kB,l,d) states = " << NB << "\n" << flush;

    mpz_class max_mass = 0;
    for (const auto &t : terms_all) {
        mpz_class pm = 8;
        for (int i = 0; i < 9; ++i) {
            mpz_class fm = 0;
            for (const auto &mv : pool_all[i][t[i]]) fm += (unsigned long)mv.second;
            pm *= fm;
        }
        if (pm > max_mass) max_mass = pm;
    }
    cout << "Max single folded product total mass bit-length: " << mpz_sizeinbase(max_mass.get_mpz_t(), 2)
         << " bits\n" << flush;

    auto t2 = chrono::steady_clock::now();
    cout << "\nEvaluating all " << terms_all.size() << " (all) + " << terms_noR.size() << " (noR) folded products for 28p & 27p...\n" << flush;

    int nthr = omp_get_max_threads();
    vector<ThreadBuf> tbufs(nthr);
    vector<mpz_class> vals28_all(terms_all.size()), vals28_noR(terms_noR.size());
    vector<mpz_class> vals27_all(terms_all.size()), vals27_noR(terms_noR.size());

    #pragma omp parallel for schedule(dynamic)
    for (int i = 0; i < (int)terms_all.size(); ++i) {
        int tid = omp_get_thread_num();
        vals28_all[i] = eval_product_fb(terms_all[i], pool_all, valid28, 24, tbufs[tid]);
        vals27_all[i] = eval_product_fb(terms_all[i], pool_all, valid27, 23, tbufs[tid]);
    }
    #pragma omp parallel for schedule(dynamic)
    for (int i = 0; i < (int)terms_noR.size(); ++i) {
        int tid = omp_get_thread_num();
        vals28_noR[i] = eval_product_fb(terms_noR[i], pool_noR, valid28, 24, tbufs[tid]);
        vals27_noR[i] = eval_product_fb(terms_noR[i], pool_noR, valid27, 23, tbufs[tid]);
    }

    mpz_class s28a = 0, s28n = 0, s27a = 0, s27n = 0;
    for (auto &v : vals28_all) s28a += v;
    for (auto &v : vals28_noR) s28n += v;
    for (auto &v : vals27_all) s27a += v;
    for (auto &v : vals27_noR) s27n += v;
    mpz_class net28 = s28a - s28n, net27 = s27a - s27n;
    mpz_class pw28 = net28 * 2, pw27 = net27 * 2;
    mpz_class old_rec("5524393909147723416203104354726");
    mpz_class old_27("23592182");
    mpz_class new_total_pw = old_rec + pw28 + (pw27 - old_27);

    auto t3 = chrono::steady_clock::now();
    cout << "Exact 5+5 FB GMP evaluation finished in " << chrono::duration<double>(t3 - t2).count() << "s!\n";
    cout << "\n================ CASE 28A (0 PAWNS, 56-SQ ARENA, Kh1 FIXED ON h1) ================\n";
    cout << "sum_all (1 orient):  " << s28a.get_str() << "\n";
    cout << "sum_noR (1 orient):  " << s28n.get_str() << "\n";
    cout << "NET 28p (1 orient):  " << net28.get_str() << "\n";
    cout << "28p PER WINNER (x2): " << pw28.get_str() << "\n";
    cout << "28p COMBINED   (x4): " << mpz_class(net28 * 4).get_str() << "\n";
    cout << "\n================ CASE 27A (0 PAWNS, 56-SQ ARENA, Kh1 FIXED ON h1) ================\n";
    cout << "sum_all (1 orient):  " << s27a.get_str() << "\n";
    cout << "sum_noR (1 orient):  " << s27n.get_str() << "\n";
    cout << "NET 27p (1 orient):  " << net27.get_str() << "\n";
    cout << "27p PER WINNER (x2): " << pw27.get_str() << "\n";
    cout << "27p COMBINED   (x4): " << mpz_class(net27 * 4).get_str() << "\n";
    cout << "\n================ COMBINED GLOBAL LOWER BOUND (BEFORE Kh1 WALKS!) ================\n";
    cout << "OLD per winner:      " << old_rec.get_str() << "\n";
    cout << "NEW per winner:      " << new_total_pw.get_str() << "\n";
    cout << "NEW combined:        " << mpz_class(new_total_pw * 2).get_str() << "\n";
    cout << "SPEEDUP OVER RECORD: " << fixed << setprecision(2) << (new_total_pw.get_d() / old_rec.get_d()) << "x !!\n";
    return 0;
}
