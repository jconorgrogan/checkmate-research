#ifdef NDEBUG
#error Assertions required
#endif
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;
using U = uint64_t;

static inline U bit(int s) { return U(1) << s; }
static int kdist[64][64];
static vector<int> kjump[64];
static U kattack[64];
static const int H[4] = {56, 63, 0, 7};

void init_tables() {
    for (int i = 0; i < 64; i++) {
        kattack[i] = 0;
        for (int j = 0; j < 64; j++) {
            if (abs(i / 8 - j / 8) * abs(i % 8 - j % 8) == 2) {
                kjump[i].push_back(j);
                kattack[i] |= bit(j);
            }
            kdist[i][j] = 99;
        }
        kdist[i][i] = 0;
    }
    for (int s = 0; s < 64; s++) {
        queue<int> q; q.push(s);
        while (!q.empty()) {
            int u = q.front(); q.pop();
            for (int v : kjump[u]) {
                if (kdist[s][v] > kdist[s][u] + 1) {
                    kdist[s][v] = kdist[s][u] + 1;
                    q.push(v);
                }
            }
        }
    }
}

struct PawnTask {
    int color; // 0=Black, 1=White
    int home, mid, dst; // mid == -1 if single step
};

// Parity-flipping Black slider gadget unlocked by Cap1!
// Type 0: none
// Type 1: 3-cycle {s0, s1, s2} along a diagonal (s0-s1-s2 collinear)
// Type 2: Queen 4-state {s0, s1, s2, s3} where s0-s1 is legal, and {s1, s2, s3} is a collinear 3-cycle!
struct Gadget {
    int type = 0;
    int color = 0;    // 0=Black, 1=White
    int req_kind = 0; // 0=cap1>0, 1=cap2>0, 2=p[req_idx]>0
    int req_idx = -1;
    int sq[4] = {-1, -1, -1, -1};
};

struct State {
    uint8_t cap1;    // 0=x_home, 1=y, 2=y_pushed
    uint8_t cap2;    // 0=B, 1=Z, 2=Z+8, 3=Z+16
    uint8_t turn;    // 0=Black, 1=White
    uint8_t sl;      // 0..3 primary gadget state
    uint8_t wsl;     // 0..2 secondary White pawn-unlocked 3-cycle gadget state
    uint8_t eb_st;   // if eb_rook_wing<0: 0=eb_home, 1=eb_dst; if eb_rook_wing>=0: 0=wing r[j], 1..5=f_sq[eb_st-1]
    uint8_t r[4];    // 0=H[j], 1=H[j]^1, 2=H[j]^8, 3=H[3]^16
    uint8_t p[7];
    uint8_t u1, u2;
    uint8_t v1, v2;

    bool operator==(const State &o) const {
        return cap1 == o.cap1 && cap2 == o.cap2 && turn == o.turn && sl == o.sl && wsl == o.wsl && eb_st == o.eb_st &&
               r[0] == o.r[0] && r[1] == o.r[1] && r[2] == o.r[2] && r[3] == o.r[3] &&
               p[0] == o.p[0] && p[1] == o.p[1] && p[2] == o.p[2] && p[3] == o.p[3] &&
               p[4] == o.p[4] && p[5] == o.p[5] && p[6] == o.p[6] &&
               u1 == o.u1 && u2 == o.u2 && v1 == o.v1 && v2 == o.v2;
    }
};

struct StateHash {
    size_t operator()(const State &s) const {
        uint64_t h1 = (uint64_t(s.u1)) | (uint64_t(s.u2) << 7) |
                      (uint64_t(s.v1) << 14) | (uint64_t(s.v2) << 21) |
                      (uint64_t(s.r[0]) << 28) | (uint64_t(s.r[1]) << 30) |
                      (uint64_t(s.r[2]) << 32) | (uint64_t(s.r[3]) << 34) |
                      (uint64_t(s.cap1) << 36) | (uint64_t(s.cap2) << 38) |
                      (uint64_t(s.turn) << 41) | (uint64_t(s.sl) << 42) |
                      (uint64_t(s.eb_st) << 44) | (uint64_t(s.wsl) << 47);
        uint64_t h2 = 0;
        for (int i = 0; i < 7; i++) h2 = h2 * 3 + s.p[i];
        h1 ^= (h2 * 0x9e3779b97f4a7c15ULL);
        h1 ^= h1 >> 33;
        h1 *= 0xff51afd7ed558ccdULL;
        h1 ^= h1 >> 33;
        return h1;
    }
};

string sq_name(int sq) {
    string s(2, ' ');
    s[0] = 'a' + (sq % 8);
    s[1] = '1' + (sq / 8);
    return s;
}

bool is_collinear_queen(int a, int b) {
    if (a == b) return false;
    int r1 = a / 8, f1 = a % 8, r2 = b / 8, f2 = b % 8;
    return (r1 == r2) || (f1 == f2) || (abs(r1 - r2) == abs(f1 - f2));
}

U ray_between(int a, int b) {
    assert(is_collinear_queen(a, b));
    int r1 = a / 8, f1 = a % 8, r2 = b / 8, f2 = b % 8;
    int dr = (r2 > r1) ? 1 : (r2 < r1 ? -1 : 0);
    int df = (f2 > f1) ? 1 : (f2 < f1 ? -1 : 0);
    U m = 0;
    int r = r1 + dr, f = f1 + df;
    while (r != r2 || f != f2) {
        assert(r >= 0 && r < 8 && f >= 0 && f < 8);
        m |= bit(r * 8 + f);
        r += dr; f += df;
    }
    return m;
}

inline int sq_col(int sq) { return ((sq >> 3) ^ (sq & 7)) & 1; }

struct Problem {
    int id;
    int x, y, y_dst;     // Cap1: x -> y (and optional y -> y_dst if y_dst != y)
    int B, Z, z_dst;     // Cap2: B -> Z (and optional Z -> z_dst if z_dst != Z)
    int rights_mask;
    int eb_home, eb_dst; // Extra moved Black piece (-1 if none)
    int eb_rook_wing;    // -1 if not a rook; 0 if Ra8 (b-file); 1 if Rh8 (g-file or h-file)
    int eb_rook_mid;     // unused when using f_sq, kept for CLI compat
    int f_sq[5];         // open file squares for wing rook when eb_rook_wing >= 0
    int npawns;
    PawnTask pawns[7];
    State start_target;
    Gadget gadget;
    Gadget wgadget;
};

Gadget make_wgadget(const Problem &p) {
    // Secondary pawn-unlocked 3-cycle slider gadget (White or Black, never colliding with primary gadget!)
    int g0 = (p.gadget.type != 0) ? p.gadget.sq[0] : -1;
    for (int i = 0; i < p.npawns; i++) {
        int h = p.pawns[i].home, d = p.pawns[i].dst;
        if (p.pawns[i].color == 1) {
            if (h == 12 && d != 19 && g0 != 5) return {1, 1, 2, i, {5, 12, 19, -1}};
            if (h == 11 && d != 20 && g0 != 2) return {1, 1, 2, i, {2, 11, 20, -1}};
            if (h == 14 && d != 23 && g0 != 5) return {1, 1, 2, i, {5, 14, 23, -1}};
            if (h == 9  && d != 16 && g0 != 2) return {1, 1, 2, i, {2, 9, 16, -1}};
            if (h == 10 && p.Z != 17 && d != 17 && g0 != 3) return {1, 1, 2, i, {3, 10, 17, -1}};
        } else {
            if (h == 51 && d != 44 && p.eb_home != 58 && g0 != 58) return {1, 0, 2, i, {58, 51, 44, -1}};
            if (h == 52 && d != 43 && p.eb_home != 61 && g0 != 61) return {1, 0, 2, i, {61, 52, 43, -1}};
            if (h == 54 && d != 47 && p.eb_home != 61 && g0 != 61) return {1, 0, 2, i, {61, 54, 47, -1}};
            if (h == 49 && d != 40 && p.eb_home != 58 && g0 != 58) return {1, 0, 2, i, {58, 49, 40, -1}};
        }
    }
    return {0, 1, 0, -1, {-1, -1, -1, -1}};
}

Gadget make_gadget(const Problem &p) {
    // Prefer a pawn-unlocked slider gadget FIRST (works even when cap1==0 and cap2==0!)
    for (int i = 0; i < p.npawns; i++) {
        int h = p.pawns[i].home, d = p.pawns[i].dst;
        if (p.pawns[i].color == 0) {
            if (h == 52 && p.eb_home != 61 && d != 43) return {1, 0, 2, i, {61, 52, 43, -1}}; // e7->e6: Bf8 f8-e7-d6
            if (h == 51 && p.eb_home != 58 && d != 44) return {1, 0, 2, i, {58, 51, 44, -1}}; // d7->d6: Bc8 c8-d7-e6
            if (h == 54 && p.eb_home != 61 && d != 47) return {1, 0, 2, i, {61, 54, 47, -1}}; // g7->g6: Bf8 f8-g7-h6
            if (h == 49 && p.eb_home != 58 && d != 40) return {1, 0, 2, i, {58, 49, 40, -1}}; // b7->b6: Bc8 c8-b7-a6
        } else {
            if (h == 12 && d != 19) return {1, 1, 2, i, {5, 12, 19, -1}};  // e2->e3: Bf1 f1-e2-d3
            if (h == 11 && d != 20) return {1, 1, 2, i, {2, 11, 20, -1}};  // d2->d3: Bc1 c1-d2-e3
            if (h == 14 && d != 23) return {1, 1, 2, i, {5, 14, 23, -1}};  // g2->g3: Bf1 f1-g2-h3
            if (h == 9  && d != 16) return {1, 1, 2, i, {2, 9, 16, -1}};   // b2->b3: Bc1 c1-b2-a3
            if (h == 10 && p.Z != 17 && d != 17) return {1, 1, 2, i, {3, 10, 17, -1}}; // c2->c3: Qd1 d1-c2-b3
        }
    }
    if (p.x == 54 && p.eb_home != 61) return {1, 0, 0, -1, {61, 54, 47, -1}};        // g7xf6 -> Bf8: f8-g7-h6
    if (p.x == 49 && p.eb_home != 58) return {1, 0, 0, -1, {58, 49, 40, -1}};        // b7xc6 -> Bc8: c8-b7-a6
    if (p.x == 50 && p.eb_home != 59) return {2, 0, 0, -1, {59, 50, 42, 34}};        // c7xb6/d6 -> Qd8: d8-c7-c6-c5
    if (p.x == 51 && p.eb_home != 59) return {2, 0, 0, -1, {59, 51, 43, 35}};        // d7xc6/e6 -> Qd8: d8-d7-d6-d5
    if (p.x == 51 && p.y != 44 && p.eb_home != 58) return {1, 0, 0, -1, {58, 51, 44, -1}}; // d7xc6 -> Bc8: c8-d7-e6
    if (p.B == 10) return {2, 1, 1, -1, {3, 10, 18, 26}};                            // c2xb3 -> Qd1: d1-c2-c3-c4
    return {0, 0, 0, -1, {-1, -1, -1, -1}};
}

tuple<bool, vector<pair<int, int>>> solve_vamp(const Problem &prob, bool use_gadget, int want_turn, int weight, int max_expansions) {
    Gadget G = use_gadget ? prob.gadget : Gadget{0, 0, 0, -1, {-1, -1, -1, -1}};
    Gadget WG = use_gadget ? prob.wgadget : Gadget{0, 1, 0, -1, {-1, -1, -1, -1}};

    U base_occ = bit(2) | bit(3) | bit(4) | bit(5) | bit(58) | bit(59) | bit(60) | bit(61);
    if (G.type != 0) base_occ &= ~bit(G.sq[0]);
    if (WG.type != 0) base_occ &= ~bit(WG.sq[0]);
    if (prob.eb_home >= 0 && prob.eb_rook_wing < 0) base_occ &= ~bit(prob.eb_home);
    U home_pawns = 0x00ff00000000ff00ULL;
    home_pawns &= ~(bit(prob.x) | bit(prob.B));
    for (int i = 0; i < prob.npawns; i++) home_pawns &= ~bit(prob.pawns[i].home);
    base_occ |= home_pawns;

    U eb_ray = (prob.eb_home >= 0 && prob.eb_rook_wing < 0) ? ray_between(prob.eb_home, prob.eb_dst) : 0;

    auto get_occ = [&](const State &s) -> U {
        U occ = base_occ;
        if (G.type != 0) occ |= bit(G.sq[s.sl]);
        if (WG.type != 0) occ |= bit(WG.sq[s.wsl]);
        if (prob.eb_home >= 0 && prob.eb_rook_wing < 0) {
            occ |= bit(s.eb_st ? prob.eb_dst : prob.eb_home);
        }
        int c1sq = (s.cap1 == 0) ? prob.x : (s.cap1 == 1 ? prob.y : prob.y_dst);
        occ |= bit(c1sq);
        int c2sq = (s.cap2 == 0) ? prob.B : (prob.Z + 8 * (s.cap2 - 1));
        occ |= bit(c2sq);
        for (int j = 0; j < 4; j++) {
            if (prob.eb_rook_wing == j && s.eb_st >= 1) occ |= bit(prob.f_sq[s.eb_st - 1]);
            else {
                int sq = (s.r[j] == 0) ? H[j] : (s.r[j] == 1 ? (H[j] ^ 1) : (s.r[j] == 2 ? (H[j] ^ 8) : (H[j] ^ 16)));
                occ |= bit(sq);
            }
        }
        for (int i = 0; i < prob.npawns; i++) {
            int sq = (s.p[i] == 0) ? prob.pawns[i].home
                     : (prob.pawns[i].mid >= 0 && s.p[i] == 1 ? prob.pawns[i].mid : prob.pawns[i].dst);
            occ |= bit(sq);
        }
        occ |= bit(s.u1) | bit(s.v1);
        if (s.cap2 == 0) occ |= bit(s.u2);
        if (s.cap1 == 0) occ |= bit(s.v2);
        return occ;
    };

    auto edge_pawn_absent = [&](const State &s, int h_sq) -> bool {
        int ep = h_sq ^ 8;
        if (ep == prob.x) return (s.cap1 > 0);
        if (ep == prob.B) return (s.cap2 > 0);
        for (int i = 0; i < prob.npawns; i++) {
            if (prob.pawns[i].home == ep) return (s.p[i] > 0);
        }
        return false;
    };

    auto state_parity = [&](const State &s) -> int {
        int par = s.turn;
        if (G.type != 0) par ^= sq_col(G.sq[s.sl]);
        if (WG.type != 0) par ^= sq_col(WG.sq[s.wsl]);
        if (prob.eb_home >= 0 && prob.eb_rook_wing < 0) par ^= sq_col(s.eb_st ? prob.eb_dst : prob.eb_home);
        int c1sq = (s.cap1 == 0) ? prob.x : (s.cap1 == 1 ? prob.y : prob.y_dst);
        par ^= sq_col(c1sq);
        int c2sq = (s.cap2 == 0) ? prob.B : (prob.Z + 8 * (s.cap2 - 1));
        par ^= sq_col(c2sq);
        for (int j = 0; j < 4; j++) {
            int sq = (prob.eb_rook_wing == j && s.eb_st >= 1) ? prob.f_sq[s.eb_st - 1]
                     : ((s.r[j] == 0) ? H[j] : (s.r[j] == 1 ? (H[j] ^ 1) : (s.r[j] == 2 ? (H[j] ^ 8) : (H[j] ^ 16))));
            par ^= sq_col(sq);
        }
        for (int i = 0; i < prob.npawns; i++) {
            int sq = (s.p[i] == 0) ? prob.pawns[i].home
                     : (prob.pawns[i].mid >= 0 && s.p[i] == 1 ? prob.pawns[i].mid : prob.pawns[i].dst);
            par ^= sq_col(sq);
        }
        par ^= sq_col(s.u1) ^ sq_col(s.v1);
        if (s.cap2 == 0) par ^= sq_col(s.u2);
        if (s.cap1 == 0) par ^= sq_col(s.v2);
        if (s.cap1 > 0) par ^= (1 ^ sq_col(prob.y));
        if (s.cap2 > 0) par ^= (1 ^ sq_col(prob.Z));
        return par & 1;
    };

    State goal_st{};
    goal_st.cap1 = 0; goal_st.cap2 = 0; goal_st.turn = want_turn; goal_st.sl = 0; goal_st.wsl = 0; goal_st.eb_st = 0;
    goal_st.u1 = 57; goal_st.u2 = 62; goal_st.v1 = 1; goal_st.v2 = 6;
    int goal_par = state_parity(goal_st);

    bool can_flip_eb = (prob.eb_rook_wing >= 0) ||
                       (prob.eb_home >= 0 && prob.eb_rook_wing < 0 &&
                        (prob.eb_home == 58 || prob.eb_home == 61 || prob.eb_home == 59));
    bool can_flip_rh1 = (prob.B == 15 && !((prob.rights_mask >> 3) & 1));
    bool any_double = false;
    for (int i = 0; i < prob.npawns; i++) if (prob.pawns[i].mid >= 0) any_double = true;
    if (G.type == 0 && WG.type == 0 && !can_flip_eb && !can_flip_rh1 && !any_double && state_parity(prob.start_target) != goal_par) {
        return {false, {}};
    }

    auto gadget_unlocked = [&](const State &s) -> bool {
        if (G.type == 0) return false;
        if (G.req_kind == 0) return s.cap1 > 0;
        if (G.req_kind == 1) return s.cap2 > 0;
        return s.p[G.req_idx] > 0;
    };

    // Compute exact minimum number of gadget moves to reach (sl=0, par_diff=0) via 8-state BFS!
    int g_dist[4][2];
    for (int a = 0; a < 4; a++) g_dist[a][0] = g_dist[a][1] = 20;
    if (G.type != 0) {
        g_dist[0][0] = 0;
        queue<pair<int, int>> bq;
        bq.push({0, 0});
        while (!bq.empty()) {
            auto [u, p] = bq.front(); bq.pop();
            int nst = (G.type == 1) ? 3 : 4;
            for (int v = 0; v < nst; v++) {
                if (v == u || G.sq[v] < 0) continue;
                if (G.type == 2 && ((u == 0 && v != 1) || (v == 0 && u != 1))) continue;
                if (!is_collinear_queen(G.sq[u], G.sq[v])) continue;
                int dp = 1 ^ sq_col(G.sq[u]) ^ sq_col(G.sq[v]);
                int np = p ^ dp;
                if (g_dist[v][np] > g_dist[u][p] + 1) {
                    g_dist[v][np] = g_dist[u][p] + 1;
                    bq.push({v, np});
                }
            }
        }
    }

    auto heuristic = [&](const State &s) -> int {
        int par_diff = (state_parity(s) != goal_par) ? 1 : 0;
        int eb_flip = (s.eb_st == 1 && prob.eb_rook_wing < 0)
            ? (1 ^ sq_col(prob.eb_home) ^ sq_col(prob.eb_dst)) : 0;
        int eff_par = par_diff ^ eb_flip;
        bool has_double = false;
        for (int i = 0; i < prob.npawns; i++) if (prob.pawns[i].mid >= 0 && s.p[i] == 2) has_double = true;
        bool has_g = gadget_unlocked(s);
        // If both knights are trapped on a8 & h1 with g3 occupied (cap2==1), Black Qd8 gadget cannot run!
        if (has_g && G.type == 2 && G.req_kind == 0 && prob.x == 50 && prob.B == 15 && s.v1 == 56 && s.u1 == 7 && s.cap2 == 1) {
            has_g = false;
        }
        bool has_eb = (prob.eb_rook_wing >= 0) ? (s.cap1 > 0) : (can_flip_eb && s.eb_st > 0);
        bool has_rh1 = (can_flip_rh1 && s.cap2 > 0 && (s.u1 != 7 || s.cap2 >= 2));
        bool has_wg = (WG.type != 0 && s.p[WG.req_idx] > 0);
        int h = s.cap1 + s.cap2 + (s.eb_st > 0 ? 1 : 0) + (s.wsl > 0 ? 1 : 0);
        if (G.type != 0 && has_g) {
            int d_same = g_dist[s.sl][eff_par];
            int d_opp  = g_dist[s.sl][eff_par ^ 1];
            bool other_flip = (has_double || has_wg || has_eb || has_rh1);
            if (d_same < 20) {
                if (has_double || has_wg) h += (s.sl > 0 ? 1 : 0) + (eff_par ? 2 : 0);
                else h += 2 * d_same;
            } else {
                h += 2 * d_opp + (other_flip ? 4 : 100);
            }
        } else {
            h += (s.sl > 0 ? 1 : 0);
            if (eff_par) {
                if (!has_g && !has_wg && !has_double && !has_eb && !has_rh1) h += 100;
                else h += 2;
            }
        }
        for (int j = 0; j < 4; j++) if (s.r[j] != 0) h++;
        for (int i = 0; i < prob.npawns; i++) if (s.p[i] != 0) h++;
        int du = (s.cap2 == 0)
            ? min(kdist[s.u1][57] + kdist[s.u2][62], kdist[s.u1][62] + kdist[s.u2][57])
            : min(kdist[s.u1][57] + kdist[prob.Z][62], kdist[s.u1][62] + kdist[prob.Z][57]);
        int dv = (s.cap1 == 0)
            ? min(kdist[s.v1][1] + kdist[s.v2][6], kdist[s.v1][6] + kdist[s.v2][1])
            : min(kdist[s.v1][1] + kdist[prob.y][6], kdist[s.v1][6] + kdist[prob.y][1]);
        return h + du + dv;
    };

    auto is_goal = [&](const State &s) -> bool {
        if (s.turn != want_turn || s.cap1 != 0 || s.cap2 != 0 || s.sl != 0 || s.wsl != 0 || s.eb_st != 0) return false;
        if (s.u1 != 57 || s.u2 != 62 || s.v1 != 1 || s.v2 != 6) return false;
        for (int j = 0; j < 4; j++) if (s.r[j] != 0) return false;
        for (int i = 0; i < prob.npawns; i++) if (s.p[i] != 0) return false;
        return true;
    };

    vector<State> nodes;
    vector<int> parent_idx;
    vector<pair<int, int>> forward_move;
    vector<int> g_cost;
    unordered_map<State, int, StateHash> visited;
    visited.reserve(32768);

    using PQItem = tuple<int, int, int>;
    priority_queue<PQItem, vector<PQItem>, greater<PQItem>> pq;
    nodes.push_back(prob.start_target);
    parent_idx.push_back(-1);
    forward_move.push_back({-1, -1});
    g_cost.push_back(0);
    visited[prob.start_target] = 0;
    pq.emplace(weight * heuristic(prob.start_target), 0, 0);

    bool y_checks_e8 = (kattack[60] & bit(prob.y)) != 0;

    int expansions = 0;
    while (!pq.empty() && expansions < max_expansions) {
        auto top_item = pq.top(); pq.pop();
        int g = get<1>(top_item), idx = get<2>(top_item);
        if (g > g_cost[idx]) continue;
        State cur = nodes[idx];
        if (is_goal(cur)) {
            vector<pair<int, int>> seq;
            int ci = idx;
            while (parent_idx[ci] != -1) {
                seq.push_back(forward_move[ci]);
                ci = parent_idx[ci];
            }
            return {true, seq};
        }
        expansions++;
        U occ = get_occ(cur);
        int mover = 1 - cur.turn;

        auto push_prev = [&](State nxt, int fm_from, int fm_to, bool allow_chk_e8 = false) {
            U b_kn = bit(nxt.u1) | (nxt.cap2 == 0 ? bit(nxt.u2) : 0);
            if ((kattack[4] & b_kn) != 0) return;
            int bk = (prob.eb_home == 60 && nxt.eb_st == 1) ? prob.eb_dst : 60;
            U w_kn = bit(nxt.v1) | (nxt.cap1 == 0 ? bit(nxt.v2) : 0);
            if (!allow_chk_e8 && (kattack[bk] & w_kn) != 0) return;
            nxt.turn = mover;
            int ng = g + 1;
            auto it = visited.find(nxt);
            if (it != visited.end()) {
                if (ng < g_cost[it->second]) {
                    g_cost[it->second] = ng;
                    parent_idx[it->second] = idx;
                    forward_move[it->second] = {fm_from, fm_to};
                    pq.emplace(ng + weight * heuristic(nxt), ng, it->second);
                }
                return;
            }
            int nid = (int)nodes.size();
            nodes.push_back(nxt);
            parent_idx.push_back(idx);
            forward_move.push_back({fm_from, fm_to});
            g_cost.push_back(ng);
            visited[nxt] = nid;
            pq.emplace(ng + weight * heuristic(nxt), ng, nid);
        };

        // Handle check on Black king immediately after undoing y_checks_e8 cap1 OR Ke8->f7!
        int cur_bk = (prob.eb_home == 60 && cur.eb_st == 1) ? prob.eb_dst : 60;
        U cur_w_kn = bit(cur.v1) | (cur.cap1 == 0 ? bit(cur.v2) : 0);
        if (cur.turn == 0 && (kattack[cur_bk] & cur_w_kn)) {
            int chk_sq = (kattack[cur_bk] & bit(cur.v1)) ? cur.v1 : cur.v2;
            int oth = (chk_sq == cur.v1) ? cur.v2 : cur.v1;
            bool single_kn = (cur.cap1 > 0);
            if (single_kn || !(kattack[cur_bk] & bit(oth))) {
                for (int from : kjump[chk_sq]) {
                    if (occ & bit(from)) continue;
                    State nxt = cur;
                    if (single_kn) nxt.v1 = from;
                    else { uint8_t a = from, b = oth; if (a > b) swap(a, b); nxt.v1 = a; nxt.v2 = b; }
                    push_prev(nxt, from, chk_sq);
                }
            }
            continue;
        }

        // 1. Reverse cap1 (y->y_dst, or x->y)
        if (mover == 0) {
            if (cur.cap1 == 2 && !(occ & bit(prob.y))) {
                State nxt = cur; nxt.cap1 = 1;
                push_prev(nxt, prob.y, prob.y_dst);
            } else if (cur.cap1 == 1 && (G.type == 0 || G.req_kind != 0 || cur.sl == 0) && !(occ & bit(prob.x))) {
                // Also require rook not on file below x (eb_st == 0 if eb_rook_wing >= 0)
                if (prob.eb_rook_wing < 0 || cur.eb_st == 0) {
                    State nxt = cur; nxt.cap1 = 0;
                    uint8_t a = cur.v1, b = prob.y; if (a > b) swap(a, b);
                    nxt.v1 = a; nxt.v2 = b;
                    if (!y_checks_e8 || !(kattack[cur_bk] & bit(cur.v1))) {
                        push_prev(nxt, prob.x, prob.y, y_checks_e8);
                    }
                }
            }
        }

        // 2. Reverse cap2 (step down Z+8k -> Z+8(k-1), or B->Z)
        if (mover == 1) {
            if (cur.cap2 >= 2) {
                int prev_sq = prob.Z + 8 * (cur.cap2 - 2);
                int cur_sq = prob.Z + 8 * (cur.cap2 - 1);
                if (!(occ & bit(prev_sq))) {
                    State nxt = cur; nxt.cap2 = cur.cap2 - 1;
                    push_prev(nxt, prev_sq, cur_sq);
                }
            } else if (cur.cap2 == 1 && (G.type == 0 || G.req_kind != 1 || cur.sl == 0) && (prob.B != 15 || cur.r[3] != 3) && !(occ & bit(prob.B))) {
                State nxt = cur; nxt.cap2 = 0;
                uint8_t a = cur.u1, b = prob.Z; if (a > b) swap(a, b);
                nxt.u1 = a; nxt.u2 = b;
                push_prev(nxt, prob.B, prob.Z);
            }
        }

        // 3. Reverse extra Black piece (eb) OR open-file wing rook (eb_rook_wing >= 0)
        if (mover == 0 && prob.eb_rook_wing >= 0) {
            int j = prob.eb_rook_wing;
            if (cur.eb_st >= 1) {
                int cur_sq = prob.f_sq[cur.eb_st - 1];
                // Slide vertically along f_sq[0..4] (3-cycle parity flipper!)
                for (int k = 1; k <= 5; k++) {
                    if (k == cur.eb_st) continue;
                    int dst = prob.f_sq[k - 1];
                    if (dst < 0) continue;
                    if (!(occ & bit(dst)) && !(occ & ray_between(cur_sq, dst))) {
                        State nxt = cur; nxt.eb_st = k;
                        push_prev(nxt, dst, cur_sq);
                    }
                }
                // Slide up to H[j]^1 (b8/g8) if on same file as f_sq[0]
                int top1 = H[j] ^ 1;
                if ((cur_sq % 8) == (top1 % 8)) {
                    if (!(occ & bit(top1)) && !(occ & ray_between(cur_sq, top1))) {
                        State nxt = cur; nxt.eb_st = 0; nxt.r[j] = 1;
                        push_prev(nxt, top1, cur_sq);
                    }
                }
                // Slide up to H[j] (h8) if on same file (for h7xg6)
                if ((cur_sq % 8) == (H[j] % 8)) {
                    if (!(occ & bit(H[j])) && !(occ & ray_between(cur_sq, H[j]))) {
                        State nxt = cur; nxt.eb_st = 0; nxt.r[j] = 0;
                        push_prev(nxt, H[j], cur_sq);
                    }
                }
                // Slide horizontally from f_sq[0] (b7/g7) to H[j]^8 (a7/h7) OR vertically from h6..h3 to h7 (H[1]^8)
                if ((cur_sq / 8) == ((H[j] ^ 8) / 8) && cur_sq != (H[j] ^ 8)) {
                    int side = H[j] ^ 8;
                    if (!(occ & bit(side)) && !(occ & ray_between(cur_sq, side))) {
                        State nxt = cur; nxt.eb_st = 0; nxt.r[j] = 2;
                        push_prev(nxt, side, cur_sq);
                    }
                } else if ((cur_sq % 8) == ((H[j] ^ 8) % 8) && cur_sq != (H[j] ^ 8)) {
                    int up = H[j] ^ 8;
                    if (!(occ & bit(up)) && !(occ & ray_between(cur_sq, up))) {
                        State nxt = cur; nxt.eb_st = 0; nxt.r[j] = 2;
                        push_prev(nxt, up, cur_sq);
                    }
                }
            } else if (cur.cap1 > 0 && !((prob.rights_mask >> j) & 1)) {
                // Can enter open file from H[j]^1 (b8/g8) or H[j]^8 (a7/h7) or H[j] (h8)
                int cur_sq = (cur.r[j] == 0) ? H[j] : (cur.r[j] == 1 ? (H[j] ^ 1) : (H[j] ^ 8));
                for (int k = 1; k <= 5; k++) {
                    int dst = prob.f_sq[k - 1];
                    if (dst < 0) continue;
                    if ((cur_sq % 8 == dst % 8) || (cur_sq / 8 == dst / 8)) {
                        if (cur_sq != dst && !(occ & bit(dst)) && !(occ & ray_between(cur_sq, dst))) {
                            State nxt = cur; nxt.eb_st = k; nxt.r[j] = 0;
                            push_prev(nxt, dst, cur_sq);
                        }
                    }
                }
            }
        } else if (mover == 0 && prob.eb_home >= 0) {
            if (cur.eb_st == 1) {
                if (!(occ & bit(prob.eb_home)) && !(occ & eb_ray)) {
                    State nxt = cur; nxt.eb_st = 0;
                    push_prev(nxt, prob.eb_home, prob.eb_dst, prob.eb_home == 60);
                }
            } else if (cur.eb_st == 0 && can_flip_eb && prob.eb_home != 60) {
                if (!(occ & bit(prob.eb_dst)) && !(occ & eb_ray)) {
                    State nxt = cur; nxt.eb_st = 1;
                    push_prev(nxt, prob.eb_dst, prob.eb_home);
                }
            }
        }

        // 4. Reverse parity gadget (requires gadget_unlocked(cur)!)
        if (G.type != 0 && mover == G.color && gadget_unlocked(cur)) {
            if (G.type == 1) {
                for (int prev : {0, 1, 2}) {
                    if (prev == cur.sl) continue;
                    int p_sq = G.sq[prev], c_sq = G.sq[cur.sl];
                    if (occ & bit(p_sq)) continue;
                    if (occ & ray_between(p_sq, c_sq)) continue;
                    State nxt = cur; nxt.sl = prev;
                    push_prev(nxt, p_sq, c_sq);
                }
            } else if (G.type == 2) {
                // s0 <-> s1, and any collinear pair among {s1, s2, s3}
                auto try_q = [&](int prev) {
                    int p_sq = G.sq[prev], c_sq = G.sq[cur.sl];
                    if (p_sq < 0 || !is_collinear_queen(p_sq, c_sq)) return;
                    if (occ & bit(p_sq)) return;
                    if (occ & ray_between(p_sq, c_sq)) return;
                    State nxt = cur; nxt.sl = prev;
                    push_prev(nxt, p_sq, c_sq);
                };
                if (cur.sl == 0) {
                    try_q(1);
                } else if (cur.sl == 1) {
                    try_q(0); try_q(2); try_q(3);
                } else if (cur.sl == 2) {
                    try_q(1); try_q(3);
                } else if (cur.sl == 3) {
                    try_q(1); try_q(2);
                }
            }
        }

        // 4b. Reverse secondary pawn-unlocked 3-cycle gadget
        if (WG.type == 1 && mover == WG.color && cur.p[WG.req_idx] > 0) {
            for (int prev : {0, 1, 2}) {
                if (prev == cur.wsl) continue;
                int p_sq = WG.sq[prev], c_sq = WG.sq[cur.wsl];
                if (occ & bit(p_sq)) continue;
                if (occ & ray_between(p_sq, c_sq)) continue;
                State nxt = cur; nxt.wsl = prev;
                push_prev(nxt, p_sq, c_sq);
            }
        }

        // 5. Reverse pawns
        for (int i = 0; i < prob.npawns; i++) {
            if (prob.pawns[i].color != mover || cur.p[i] == 0) continue;
            if (G.type != 0 && G.req_kind == 2 && G.req_idx == i && cur.sl != 0 && (prob.pawns[i].mid < 0 || cur.p[i] == 1)) continue;
            if (WG.type != 0 && WG.req_idx == i && cur.wsl != 0 && (prob.pawns[i].mid < 0 || cur.p[i] == 1)) continue;
            const auto &pt = prob.pawns[i];
            if (pt.mid < 0) {
                if (!(occ & bit(pt.home))) { State nxt = cur; nxt.p[i] = 0; push_prev(nxt, pt.home, pt.dst); }
            } else {
                if (cur.p[i] == 2) {
                    if (!(occ & bit(pt.mid))) {
                        State nxt = cur; nxt.p[i] = 1; push_prev(nxt, pt.mid, pt.dst);
                        bool g_blocks_home = (G.type != 0 && G.req_kind == 2 && G.req_idx == i && cur.sl != 0) ||
                                             (WG.type != 0 && WG.req_idx == i && cur.wsl != 0);
                        if (!g_blocks_home && !(occ & bit(pt.home))) { State nxt2 = cur; nxt2.p[i] = 0; push_prev(nxt2, pt.home, pt.dst); }
                    }
                } else {
                    if (!(occ & bit(pt.home))) { State nxt = cur; nxt.p[i] = 0; push_prev(nxt, pt.home, pt.mid); }
                }
            }
        }

        // 6. Reverse knights
        if (mover == 0) {
            int cnt = (cur.cap2 == 0) ? 2 : 1;
            for (int which = 0; which < cnt; which++) {
                int to = (which == 0) ? cur.u1 : cur.u2;
                int oth = (which == 0) ? cur.u2 : cur.u1;
                for (int from : kjump[to]) {
                    if (occ & bit(from)) continue;
                    State nxt = cur;
                    if (cur.cap2 > 0) nxt.u1 = from;
                    else { uint8_t a = from, b = oth; if (a > b) swap(a, b); nxt.u1 = a; nxt.u2 = b; }
                    push_prev(nxt, from, to);
                }
            }
        } else {
            int cnt = (cur.cap1 == 0) ? 2 : 1;
            for (int which = 0; which < cnt; which++) {
                int to = (which == 0) ? cur.v1 : cur.v2;
                int oth = (which == 0) ? cur.v2 : cur.v1;
                for (int from : kjump[to]) {
                    if (occ & bit(from)) continue;
                    State nxt = cur;
                    if (cur.cap1 > 0) nxt.v1 = from;
                    else { uint8_t a = from, b = oth; if (a > b) swap(a, b); nxt.v1 = a; nxt.v2 = b; }
                    push_prev(nxt, from, to);
                }
            }
        }

        // 7. Reverse rooks
        int r_start = (mover == 0) ? 0 : 2;
        for (int j = r_start; j < r_start + 2; j++) {
            if ((prob.rights_mask >> j) & 1) continue;
            if (prob.eb_rook_wing == j && cur.eb_st >= 1) continue;
            int cur_r = cur.r[j];
            int cur_sq = (cur_r == 0) ? H[j] : (cur_r == 1 ? (H[j] ^ 1) : (cur_r == 2 ? (H[j] ^ 8) : (H[j] ^ 16)));
            if (cur_r == 0) {
                if (!(occ & bit(H[j] ^ 1))) { State nxt = cur; nxt.r[j] = 1; push_prev(nxt, H[j] ^ 1, H[j]); }
                if (!(occ & bit(H[j] ^ 8)) && edge_pawn_absent(cur, H[j])) { State nxt = cur; nxt.r[j] = 2; push_prev(nxt, H[j] ^ 8, H[j]); }
                if (j == 3 && can_flip_rh1 && cur.cap2 > 0 && !(occ & bit(15)) && !(occ & bit(23))) {
                    State nxt = cur; nxt.r[j] = 3; push_prev(nxt, 23, 7);
                }
            } else if (cur_r == 1) {
                if (!(occ & bit(H[j]))) { State nxt = cur; nxt.r[j] = 0; push_prev(nxt, H[j], cur_sq); }
            } else if (cur_r == 2) {
                if (!(occ & bit(H[j]))) { State nxt = cur; nxt.r[j] = 0; push_prev(nxt, H[j], cur_sq); }
                if (j == 3 && can_flip_rh1 && cur.cap2 > 0 && !(occ & bit(23))) {
                    State nxt = cur; nxt.r[j] = 3; push_prev(nxt, 23, 15);
                }
            } else { // cur_r == 3 (h3 = 23)
                if (!(occ & bit(15))) {
                    State nxt = cur; nxt.r[j] = 2; push_prev(nxt, 15, 23);
                    if (!(occ & bit(7))) { State nxt2 = cur; nxt2.r[j] = 0; push_prev(nxt2, 7, 23); }
                }
            }
        }
    }
    return {false, {}};
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    init_tables();

    vector<Problem> probs;
    int id;
    while (cin >> id) {
        Problem p{};
        p.id = id;
        int turn, r0, r1, r2, r3, u1, v1, np;
        cin >> p.x >> p.y >> p.y_dst >> p.B >> p.Z >> p.z_dst >> p.rights_mask
            >> p.eb_home >> p.eb_dst >> p.eb_rook_wing >> p.eb_rook_mid
            >> turn >> r0 >> r1 >> r2 >> r3 >> u1 >> v1 >> np;
        p.npawns = np;
        assert(np <= 7);
        for (int k = 0; k < 5; k++) p.f_sq[k] = -1;
        State s{};
        s.cap1 = (p.y_dst != p.y) ? 2 : 1;
        s.cap2 = 1 + (p.z_dst - p.Z) / 8;
        s.turn = turn; s.sl = 0;
        s.eb_st = (p.eb_home >= 0) ? 1 : 0;

        // Open-file wing rook setup!
        if (p.eb_rook_wing == 0) {
            // Ra8 on b-file {b7, b6, b5, b4, b3}
            int f[5] = {49, 41, 33, 25, 17};
            for (int k = 0; k < 5; k++) p.f_sq[k] = f[k];
            int idx = -1;
            for (int k = 0; k < 5; k++) if (p.eb_dst == f[k]) idx = k + 1;
            assert(idx >= 1);
            s.eb_st = idx;
        } else if (p.eb_rook_wing == 1) {
            // Rh8 on g-file {g7, g6, g5, g4, g3} (when x==54) or h-file {h6, h5, h4, h3, -1} (when x==55)
            int f[5] = {54, 46, 38, 30, 22};
            if (p.x == 55) { f[0] = 47; f[1] = 39; f[2] = 31; f[3] = 23; f[4] = -1; }
            for (int k = 0; k < 5; k++) p.f_sq[k] = f[k];
            int idx = -1;
            for (int k = 0; k < 5; k++) if (p.eb_dst == f[k]) idx = k + 1;
            assert(idx >= 1);
            s.eb_st = idx;
        } else if (p.eb_home < 0 && p.x == 55 && !((p.rights_mask >> 1) & 1)) {
            p.eb_rook_wing = 1;
            p.f_sq[0] = 47; p.f_sq[1] = 39; p.f_sq[2] = 31; p.f_sq[3] = 23; p.f_sq[4] = -1;
            s.eb_st = 0;
        } else if (p.eb_home < 0 && p.x == 49 && !((p.rights_mask >> 0) & 1)) {
            p.eb_rook_wing = 0;
            p.f_sq[0] = 49; p.f_sq[1] = 41; p.f_sq[2] = 33; p.f_sq[3] = 25; p.f_sq[4] = 17;
            s.eb_st = 0;
        } else if (p.eb_home < 0 && p.x == 54 && !((p.rights_mask >> 1) & 1)) {
            p.eb_rook_wing = 1;
            p.f_sq[0] = 54; p.f_sq[1] = 46; p.f_sq[2] = 38; p.f_sq[3] = 30; p.f_sq[4] = 22;
            s.eb_st = 0;
        }

        for (int i = 0; i < np; i++) {
            cin >> p.pawns[i].color >> p.pawns[i].home >> p.pawns[i].mid >> p.pawns[i].dst;
            s.p[i] = (p.pawns[i].mid >= 0) ? 2 : 1;
        }
        p.gadget = make_gadget(p);
        // Fold displaced Black slider into the 3-cycle gadget!
        if (p.x == 54 && p.eb_home == 61 && (p.eb_dst == 54 || p.eb_dst == 47)) {
            int dst = p.eb_dst;
            p.eb_home = -1; p.eb_dst = -1; s.eb_st = 0;
            p.gadget = {1, 0, 0, -1, {61, 54, 47, -1}}; s.sl = (dst == 54 ? 1 : 2);
        } else if (p.x == 49 && p.eb_home == 58 && (p.eb_dst == 49 || p.eb_dst == 40)) {
            int dst = p.eb_dst;
            p.eb_home = -1; p.eb_dst = -1; s.eb_st = 0;
            p.gadget = {1, 0, 0, -1, {58, 49, 40, -1}}; s.sl = (dst == 49 ? 1 : 2);
        } else if (p.x == 51 && p.y != 44 && p.eb_home == 58 && (p.eb_dst == 51 || p.eb_dst == 44 || p.eb_dst == 37 || p.eb_dst == 30 || p.eb_dst == 23)) {
            int dst = p.eb_dst;
            p.eb_home = -1; p.eb_dst = -1; s.eb_st = 0;
            p.gadget = {1, 0, 0, -1, {58, 51, (dst == 51 ? 44 : dst), -1}};
            s.sl = (dst == 51 ? 1 : 2);
        } else if (p.x == 51 && p.eb_home == 59 && (p.eb_dst == 51 || p.eb_dst == 43 || p.eb_dst == 35 || p.eb_dst == 27 || p.eb_dst == 19)) {
            int dst = p.eb_dst;
            p.eb_home = -1; p.eb_dst = -1; s.eb_st = 0;
            int s3 = (dst == 51 || dst == 43) ? 35 : dst;
            p.gadget = {2, 0, 0, -1, {59, 51, 43, s3}};
            s.sl = (dst == 51 ? 1 : (dst == 43 ? 2 : 3));
        } else if (p.x == 50 && p.eb_home == 59) {
            // Qd8 moved via c7(50) to any queen-reachable square (c7, c6..c3, b6, a5, d6, e5, f4, g3, b8, d7)!
            int dst = p.eb_dst;
            p.eb_home = -1; p.eb_dst = -1; s.eb_st = 0;
            if (dst == 41 || dst == 32) {
                p.gadget = {1, 0, 0, -1, {59, 50, dst, -1}};
                s.sl = 2;
            } else if (dst == 50 || dst == 42 || dst == 34 || dst == 26 || dst == 18) {
                int s3 = (dst == 50 || dst == 42) ? 34 : dst;
                p.gadget = {2, 0, 0, -1, {59, 50, 42, s3}};
                s.sl = (dst == 50 ? 1 : (dst == 42 ? 2 : 3));
            } else if (dst == 43 || dst == 36 || dst == 29 || dst == 22 || dst == 15) {
                // Diagonal c7(50) - d6(43) - e5(36) - f4(29) - g3(22) - h2(15)
                // Use f4(29) as intermediate for g3(22)/h2(15) so d7-d6 pawn on d6(43) never blocks!
                int s2 = (dst == 22 || dst == 15) ? 29 : 43;
                int s3 = (dst == 43) ? 36 : dst;
                p.gadget = {2, 0, 0, -1, {59, 50, s2, s3}};
                s.sl = (dst == 43 ? 2 : 3);
            } else if (dst == 23) {
                // Qh3(23) -> h2(15) -> c7(50) -> d8(59): keeps g3 empty AND vacates h3 for Rh1!
                p.gadget = {2, 0, 0, -1, {59, 50, 15, 23}};
                s.sl = 3;
            } else if (dst == 30) {
                // Qg4(30) -> f4(29) -> c7(50) -> d8(59): keeps g3 empty AND vacates g4!
                p.gadget = {2, 0, 0, -1, {59, 50, 29, 30}};
                s.sl = 3;
            } else if (is_collinear_queen(22, dst)) {
                // Moved from g3(22) along rank 3 / file / diag (f3, e3, d3, c3, b3, h4, h3, etc.)!
                p.gadget = {2, 0, 0, -1, {59, 50, 22, dst}};
                s.sl = 3;
            } else {
                p.gadget = {2, 0, 0, -1, {59, 50, 42, dst}};
                s.sl = 3;
            }
        } else if (p.B == 10 && p.eb_home == 3 && (p.eb_dst == 10 || p.eb_dst == 18 || p.eb_dst == 26 || p.eb_dst == 34 || p.eb_dst == 42)) {
            int dst = p.eb_dst;
            p.eb_home = -1; p.eb_dst = -1; s.eb_st = 0;
            int s3 = (dst == 10 || dst == 18) ? 26 : dst;
            p.gadget = {2, 1, 1, -1, {3, 10, 18, s3}};
            s.sl = (dst == 10 ? 1 : (dst == 18 ? 2 : 3));
        } else if (p.x == 50 && p.eb_home == 60 && p.eb_rook_mid >= 0) {
            // Both Ke8->d8 (eb) AND Qd8->eb_rook_mid (gadget) moved!
            int qd = p.eb_rook_mid;
            if (qd == 22) { p.gadget = {2, 0, 0, -1, {59, 50, 43, 22}}; s.sl = 3; }
            else { p.gadget = {2, 0, 0, -1, {59, 50, 42, 34}}; s.sl = 1; }
        }
        s.r[0] = r0; s.r[1] = r1; s.r[2] = r2; s.r[3] = r3;
        s.u1 = u1; s.u2 = 64; s.v1 = v1; s.v2 = 64; s.wsl = 0;
        p.wgadget = make_wgadget(p);
        p.start_target = s;
        probs.push_back(std::move(p));
    }

    vector<string> outputs(probs.size() * 2);
    int ok0 = 0, fail0 = 0, ok1 = 0, fail1 = 0;

    #pragma omp parallel for schedule(dynamic, 8) reduction(+:ok0,fail0,ok1,fail1)
    for (int i = 0; i < (int)probs.size(); i++) {
        for (int wt : {0, 1}) {
            bool ok = false; vector<pair<int, int>> seq;
            if (probs[i].start_target.sl == 0) tie(ok, seq) = solve_vamp(probs[i], false, wt, 3, 12000);
            if (!ok) tie(ok, seq) = solve_vamp(probs[i], true, wt, 3, 30000);
            if (!ok) tie(ok, seq) = solve_vamp(probs[i], true, wt, 2, 60000);
            if (!ok) tie(ok, seq) = solve_vamp(probs[i], true, wt, 4, 150000);
            if (ok) {
                if (wt == 0) ok0++; else ok1++;
                ostringstream os;
                os << probs[i].id << " " << wt << " OK " << seq.size();
                for (auto [f, t] : seq) os << " " << sq_name(f) << sq_name(t);
                outputs[i * 2 + wt] = os.str();
            } else {
                if (wt == 0) fail0++; else fail1++;
                outputs[i * 2 + wt] = to_string(probs[i].id) + " " + to_string(wt) + " FAIL";
            }
        }
    }
    for (const auto &line : outputs) cout << line << "\n";
    cerr << "Starter 0: ok=" << ok0 << " fail=" << fail0 << "\n";
    cerr << "Starter 1: ok=" << ok1 << " fail=" << fail1 << "\n";
    return 0;
}
