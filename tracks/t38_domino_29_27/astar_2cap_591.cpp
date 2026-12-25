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
static const int H[4] = {56, 63, 0, 7}; // a8, h8, a1, h1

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
        queue<int> q;
        q.push(s);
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
    int home;
    int dst;   // single step dst
};

// Parity-flipping slider/rook gadget specification:
// Type 0: None (no gadget)
// Type 1: 3-square linear/diagonal 3-cycle {s0, s1, s2} (s0=home, s1=mid, s2=far; s0<->s2 passes through s1!)
//         Valid when `req_cap` (1 for cap1, 2 for cap2) == 1 (or 2 if stepped cap1) AND `color` moves.
//         Examples: Bc8 (58,49,40), Bf8 (61,54,47), Bf1 (5,12,19), Bc1 (2,9,16),
//                   Ra8 (56,48,40), Rh8 (63,55,47), Ra1 (0,8,16), Rh1 (7,15,23) (when rook unreserved!).
// Type 2: 4-square Queen lollipop {s0, s1, s2, s3} where s0<->s1 (diag/vert), and {s1,s2,s3} collinear (file)!
//         s1<->s3 passes through s2.
//         Examples: Qd8 on c7 (59,50,42,34), Qd8 on d7 (59,51,43,35),
//                   Qd1 on c2 (3,10,18,26), Qd1 on e2 (3,12,20,28).
// Note: If gadget is a rook on wing `r_wing >= 0`, it replaces `r[r_wing]` when active (we require r[r_wing]==0 to enter gadget!).
struct Gadget {
    int type = 0;     // 0=none, 1=3-cycle, 2=queen-4
    int color = 0;    // 0=Black, 1=White
    int req_cap = 0;  // 1=requires cap1 done, 2=requires cap2 done
    int r_wing = -1;  // if >=0, uses rook r[r_wing] (must be at home 0 when gadget sl==0!)
    int sq[4] = {-1, -1, -1, -1};
};

struct State {
    uint8_t cap1;     // 0=home, (1=stepped if cap1_stepped), final=(cap1_stepped ? 2 : 1)
    uint8_t cap2;     // 0=home, 1=captured
    uint8_t turn;     // 0=Black, 1=White
    uint8_t sl;       // 0..3 gadget state
    uint8_t r[4];     // 0=H[j], 1=H[j]^1, 2=H[j]^8
    uint8_t p[6];     // 0=home, 1=dst
    uint8_t u1, u2;   // sorted Black knights (u2=64 if cap2==1)
    uint8_t v1, v2;   // sorted White knights (v2=64 if cap1==cap1_done)

    bool operator==(const State &o) const {
        return cap1 == o.cap1 && cap2 == o.cap2 && turn == o.turn && sl == o.sl &&
               r[0] == o.r[0] && r[1] == o.r[1] && r[2] == o.r[2] && r[3] == o.r[3] &&
               p[0] == o.p[0] && p[1] == o.p[1] && p[2] == o.p[2] && p[3] == o.p[3] && p[4] == o.p[4] && p[5] == o.p[5] &&
               u1 == o.u1 && u2 == o.u2 && v1 == o.v1 && v2 == o.v2;
    }
};

struct StateHash {
    size_t operator()(const State &s) const {
        uint64_t h1 = (uint64_t(s.cap1) << 62) | (uint64_t(s.cap2) << 61) |
                      (uint64_t(s.turn) << 60) | (uint64_t(s.sl) << 58) |
                      (uint64_t(s.u1) << 51) | (uint64_t(s.u2) << 44) |
                      (uint64_t(s.v1) << 37) | (uint64_t(s.v2) << 30) |
                      (uint64_t(s.r[0]) << 27) | (uint64_t(s.r[1]) << 24) |
                      (uint64_t(s.r[2]) << 21) | (uint64_t(s.r[3]) << 18);
        uint64_t h2 = 0;
        for (int i = 0; i < 6; i++) h2 = h2 * 3 + s.p[i];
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

struct Problem {
    int id;
    int x_home, x_src, y; // Cap1: Upper pawn starts at x_home (rank 7), if x_src != x_home steps to x_src (rank 6), then x_src -> y
    int B, Z;             // Cap2: Lower pawn B (rank 2) -> Z (rank 3)
    int rights_mask;      // bit 0..3 for H[0..3] (a8, h8, a1, h1)
    int npawns;
    PawnTask pawns[6];
    State start_target;
    vector<Gadget> gadgets;
};

vector<Gadget> build_gadgets(const Problem &prob) {
    vector<Gadget> gs;
    // Lower B vacated (cap2==1):
    if (prob.B == 9)  gs.push_back({1, 1, 2, -1, {2, 9, 16, -1}});     // Bc1: c1-b2-a3
    if (prob.B == 10) gs.push_back({2, 1, 2, -1, {3, 10, 18, 26}});    // Qd1: d1-c2-c3-c4
    if (prob.B == 11) {
        gs.push_back({2, 1, 2, -1, {3, 11, 19, 27}});                  // Qd1: d1-d2-d3-d4
        gs.push_back({1, 1, 2, -1, {2, 11, 20, -1}});                  // Bc1: c1-d2-e3
    }
    if (prob.B == 12) {
        gs.push_back({1, 1, 2, -1, {5, 12, 19, -1}});                  // Bf1: f1-e2-d3
        gs.push_back({2, 1, 2, -1, {3, 12, 20, 28}});                  // Qd1: d1-e2-e3-e4
    }
    if (prob.B == 14) gs.push_back({1, 1, 2, -1, {5, 14, 23, -1}});    // Bf1: f1-g2-h3
    if (prob.B == 8  && !((prob.rights_mask >> 2) & 1))
        gs.push_back({1, 1, 2, 2, {0, 8, 16, -1}});                    // Ra1: a1-a2-a3
    if (prob.B == 15 && !((prob.rights_mask >> 3) & 1))
        gs.push_back({1, 1, 2, 3, {7, 15, 23, -1}});                   // Rh1: h1-h2-h3

    // Upper x_home vacated (cap1==cap1_done):
    if (prob.x_home == 49) gs.push_back({1, 0, 1, -1, {58, 49, 40, -1}}); // Bc8: c8-b7-a6
    if (prob.x_home == 50) gs.push_back({2, 0, 1, -1, {59, 50, 42, 34}}); // Qd8: d8-c7-c6-c5
    if (prob.x_home == 51) {
        gs.push_back({2, 0, 1, -1, {59, 51, 43, 35}});                    // Qd8: d8-d7-d6-d5
        gs.push_back({1, 0, 1, -1, {58, 51, 44, -1}});                    // Bc8: c8-d7-e6
    }
    if (prob.x_home == 52) {
        gs.push_back({1, 0, 1, -1, {61, 52, 43, -1}});                    // Bf8: f8-e7-d6
        gs.push_back({2, 0, 1, -1, {59, 52, 44, 36}});                    // Qd8: d8-e7-e6-e5
    }
    if (prob.x_home == 54) gs.push_back({1, 0, 1, -1, {61, 54, 47, -1}}); // Bf8: f8-g7-h6
    if (prob.x_home == 48 && !((prob.rights_mask >> 0) & 1))
        gs.push_back({1, 0, 1, 0, {56, 48, 40, -1}});                     // Ra8: a8-a7-a6
    if (prob.x_home == 55 && !((prob.rights_mask >> 1) & 1))
        gs.push_back({1, 0, 1, 1, {63, 55, 47, -1}});                     // Rh8: h8-h7-h6

    // Also unreserved king? (Not needed for 3-cycle unless 2 adjacent empty squares -> skip!)
    // Always add a dummy "no gadget" option first if parity already matches!
    gs.insert(gs.begin(), Gadget{0, 0, 0, -1, {-1, -1, -1, -1}});
    return gs;
}

inline int sq_col(int sq) { return ((sq >> 3) ^ (sq & 7)) & 1; }

tuple<bool, vector<pair<int, int>>> solve_with_gadget(const Problem &prob, const Gadget &G, int want_turn, int weight, int max_expansions) {
    bool cap1_stepped = (prob.x_src != prob.x_home);
    uint8_t cap1_done = cap1_stepped ? 2 : 1;

    U base_occ = bit(2) | bit(3) | bit(4) | bit(5) | bit(58) | bit(59) | bit(60) | bit(61);
    if (G.type != 0 && G.r_wing < 0) base_occ &= ~bit(G.sq[0]);
    U home_pawns = 0x00ff00000000ff00ULL;
    home_pawns &= ~bit(prob.x_home);
    home_pawns &= ~bit(prob.B);
    for (int i = 0; i < prob.npawns; i++) home_pawns &= ~bit(prob.pawns[i].home);
    base_occ |= home_pawns;

    auto get_occ = [&](const State &s) -> U {
        U occ = base_occ;
        if (G.type != 0 && G.r_wing < 0) occ |= bit(G.sq[s.sl]);
        int c1sq = (s.cap1 == 0) ? prob.x_home : ((cap1_stepped && s.cap1 == 1) ? prob.x_src : prob.y);
        occ |= bit(c1sq);
        occ |= bit(s.cap2 ? prob.Z : prob.B);
        for (int j = 0; j < 4; j++) {
            if (G.type != 0 && G.r_wing == j && s.sl > 0) {
                occ |= bit(G.sq[s.sl]);
            } else {
                int sq = (s.r[j] == 0) ? H[j] : (s.r[j] == 1 ? (H[j] ^ 1) : (H[j] ^ 8));
                occ |= bit(sq);
            }
        }
        for (int i = 0; i < prob.npawns; i++) {
            occ |= bit(s.p[i] ? prob.pawns[i].dst : prob.pawns[i].home);
        }
        occ |= bit(s.u1) | bit(s.v1);
        if (s.cap2 == 0) occ |= bit(s.u2);
        if (s.cap1 < cap1_done) occ |= bit(s.v2);
        return occ;
    };

    auto edge_pawn_absent = [&](const State &s, int h_sq) -> bool {
        int ep = h_sq ^ 8;
        if (ep == prob.x_home) return (s.cap1 > 0);
        if (ep == prob.B) return (s.cap2 > 0);
        for (int i = 0; i < prob.npawns; i++) {
            if (prob.pawns[i].home == ep) return (s.p[i] > 0);
        }
        return false;
    };

    // Exact bipartite parity invariant (flips ONLY on gadget's odd-cycle chord!)
    auto state_parity = [&](const State &s) -> int {
        int par = s.turn;
        if (G.type != 0 && G.r_wing < 0) par ^= sq_col(G.sq[s.sl]);
        int c1sq = (s.cap1 == 0) ? prob.x_home : ((cap1_stepped && s.cap1 == 1) ? prob.x_src : prob.y);
        par ^= sq_col(c1sq);
        par ^= sq_col(s.cap2 ? prob.Z : prob.B);
        for (int j = 0; j < 4; j++) {
            int sq = (G.type != 0 && G.r_wing == j && s.sl > 0) ? G.sq[s.sl]
                     : ((s.r[j] == 0) ? H[j] : (s.r[j] == 1 ? (H[j] ^ 1) : (H[j] ^ 8)));
            par ^= sq_col(sq);
        }
        for (int i = 0; i < prob.npawns; i++) {
            par ^= sq_col(s.p[i] ? prob.pawns[i].dst : prob.pawns[i].home);
        }
        par ^= sq_col(s.u1) ^ sq_col(s.v1);
        if (s.cap2 == 0) par ^= sq_col(s.u2);
        if (s.cap1 < cap1_done) par ^= sq_col(s.v2);
        // Each pawn capture changes turn by 1, keeps pawn color (diagonal), removes victim knight (sq_col(victim)):
        if (s.cap1 == cap1_done) par ^= (1 ^ sq_col(prob.y));
        if (s.cap2 == 1) par ^= (1 ^ sq_col(prob.Z));
        return par & 1;
    };

    State goal_st{};
    goal_st.cap1 = 0; goal_st.cap2 = 0; goal_st.turn = want_turn; goal_st.sl = 0;
    goal_st.u1 = 57; goal_st.u2 = 62; goal_st.v1 = 1; goal_st.v2 = 6;
    int goal_par = state_parity(goal_st);

    // Quick pruning: if G.type == 0 and parity differs, impossible!
    if (G.type == 0 && state_parity(prob.start_target) != goal_par) {
        return {false, {}};
    }

    // Check if gadget slider/rook could ever check the opposing king on any of its squares!
    // (None of our gadgets attack e1/e8 unless e-file/d-file open, and e2/e7 stays home on opposing side!)
    auto is_king_attacked_by_gadget = [&](const State &s, U occ) -> bool {
        if (G.type == 0 || s.sl == 0) return false;
        int sq = G.sq[s.sl];
        int opp_k = (G.color == 1) ? 60 : 4;
        int r1 = sq / 8, f1 = sq % 8, r2 = opp_k / 8, f2 = opp_k % 8;
        if (G.r_wing >= 0) {
            // Rook on file a or h: never same rank/file as e1/e8 (since sq is rank 2,3,6,7 and e1/e8 is rank 1/8, file e!)
            return false;
        }
        // Check diagonal or orthogonal ray for Queen/Bishop!
        int dr = (r2 > r1) ? 1 : (r2 < r1 ? -1 : 0);
        int df = (f2 > f1) ? 1 : (f2 < f1 ? -1 : 0);
        bool diag = (abs(r1 - r2) == abs(f1 - f2));
        bool orth = (r1 == r2 || f1 == f2);
        if (G.type == 1 && !diag) return false; // Bishop
        if (G.type == 2 && !diag && !orth) return false; // Queen
        int r = r1 + dr, f = f1 + df;
        while (r != r2 || f != f2) {
            if (occ & bit(r * 8 + f)) return false;
            r += dr; f += df;
        }
        return true;
    };

    auto heuristic = [&](const State &s) -> int {
        int par_diff = (state_parity(s) != goal_par) ? 1 : 0;
        int h = s.cap1 + s.cap2;
        if (par_diff) {
            h += (s.sl > 0 ? 1 : 3);
            if ((G.req_cap == 1 && s.cap1 < cap1_done) || (G.req_cap == 2 && s.cap2 == 0)) h += 8;
        } else {
            h += (s.sl > 0 ? 1 : 0);
        }
        for (int j = 0; j < 4; j++) if (s.r[j] != 0) h++;
        for (int i = 0; i < prob.npawns; i++) if (s.p[i] != 0) h++;
        int du = (s.cap2 == 0)
            ? min(kdist[s.u1][57] + kdist[s.u2][62], kdist[s.u1][62] + kdist[s.u2][57])
            : min(kdist[s.u1][57] + kdist[prob.Z][62], kdist[s.u1][62] + kdist[prob.Z][57]);
        int dv = (s.cap1 < cap1_done)
            ? min(kdist[s.v1][1] + kdist[s.v2][6], kdist[s.v1][6] + kdist[s.v2][1])
            : min(kdist[s.v1][1] + kdist[prob.y][6], kdist[s.v1][6] + kdist[prob.y][1]);
        return h + du + dv;
    };

    auto is_goal = [&](const State &s) -> bool {
        if (s.turn != want_turn || s.cap1 != 0 || s.cap2 != 0 || s.sl != 0) return false;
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

    bool z_checks_e1 = (kattack[4] & bit(prob.Z)) != 0;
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

        auto push_prev = [&](State nxt, int fm_from, int fm_to, bool allow_chk_e1 = false, bool allow_chk_e8 = false) {
            U b_knights = bit(nxt.u1) | (nxt.cap2 == 0 ? bit(nxt.u2) : 0);
            if (!allow_chk_e1 && (kattack[4] & b_knights) != 0) return;
            U w_knights = bit(nxt.v1) | (nxt.cap1 < cap1_done ? bit(nxt.v2) : 0);
            if (!allow_chk_e8 && (kattack[60] & w_knights) != 0) return;
            if (G.type != 0 && nxt.sl > 0 && is_king_attacked_by_gadget(nxt, get_occ(nxt))) return;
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

        // Special check handling: if cur has White king e1 in check by Z (right after undoing cap2!)
        U cur_b_knights = bit(cur.u1) | (cur.cap2 == 0 ? bit(cur.u2) : 0);
        if (cur.turn == 1 && (kattack[4] & cur_b_knights)) {
            int chk_sq = prob.Z;
            int oth = (cur.u1 == chk_sq) ? cur.u2 : cur.u1;
            if (!(kattack[4] & bit(oth))) {
                for (int from : kjump[chk_sq]) {
                    if (occ & bit(from)) continue;
                    State nxt = cur;
                    uint8_t a = from, b = oth;
                    if (a > b) swap(a, b);
                    nxt.u1 = a; nxt.u2 = b;
                    push_prev(nxt, from, chk_sq);
                }
            }
            continue;
        }
        // Special check handling: if cur has Black king e8 in check by y (right after undoing cap1!)
        U cur_w_knights = bit(cur.v1) | (cur.cap1 < cap1_done ? bit(cur.v2) : 0);
        if (cur.turn == 0 && (kattack[60] & cur_w_knights)) {
            int chk_sq = prob.y;
            int oth = (cur.v1 == chk_sq) ? cur.v2 : cur.v1;
            if (!(kattack[60] & bit(oth))) {
                for (int from : kjump[chk_sq]) {
                    if (occ & bit(from)) continue;
                    State nxt = cur;
                    uint8_t a = from, b = oth;
                    if (a > b) swap(a, b);
                    nxt.v1 = a; nxt.v2 = b;
                    push_prev(nxt, from, chk_sq);
                }
            }
            continue;
        }

        // 1. Reverse cap1 (Upper pawn x_src -> y, or step x_home -> x_src)
        if (mover == 0) {
            if (cur.cap1 == cap1_done && (G.req_cap != 1 || cur.sl == 0) && !(occ & bit(prob.x_src))) {
                State nxt = cur;
                nxt.cap1 = cap1_done - 1;
                uint8_t a = cur.v1, b = prob.y;
                if (a > b) swap(a, b);
                nxt.v1 = a; nxt.v2 = b;
                if (!y_checks_e8 || !(kattack[60] & bit(cur.v1))) {
                    push_prev(nxt, prob.x_src, prob.y, false, y_checks_e8);
                }
            } else if (cap1_stepped && cur.cap1 == 1 && (G.req_cap != 1 || cur.sl == 0) && !(occ & bit(prob.x_home))) {
                State nxt = cur;
                nxt.cap1 = 0;
                push_prev(nxt, prob.x_home, prob.x_src);
            }
        }

        // 2. Reverse cap2 (Lower pawn B -> Z)
        if (mover == 1 && cur.cap2 == 1 && (G.req_cap != 2 || cur.sl == 0) && !(occ & bit(prob.B))) {
            State nxt = cur;
            nxt.cap2 = 0;
            uint8_t a = cur.u1, b = prob.Z;
            if (a > b) swap(a, b);
            nxt.u1 = a; nxt.u2 = b;
            if (!z_checks_e1 || !(kattack[4] & bit(cur.u1))) {
                push_prev(nxt, prob.B, prob.Z, z_checks_e1, false);
            }
        }

        // 3. Reverse extra single-step pawn pushes
        for (int i = 0; i < prob.npawns; i++) {
            if (prob.pawns[i].color != mover || cur.p[i] == 0) continue;
            if (!(occ & bit(prob.pawns[i].home))) {
                State nxt = cur; nxt.p[i] = 0;
                push_prev(nxt, prob.pawns[i].home, prob.pawns[i].dst);
            }
        }

        // 4. Reverse gadget slider/rook moves!
        if (G.type != 0 && mover == G.color) {
            bool cap_ok = (G.req_cap == 1 ? (cur.cap1 == cap1_done) : (cur.cap2 == 1));
            bool rook_ok = (G.r_wing < 0) || (cur.r[G.r_wing] == 0);
            if (cap_ok && rook_ok) {
                if (G.type == 1) {
                    // 3-cycle among sq[0], sq[1], sq[2]; 0<->2 passes through sq[1]
                    for (int prev_sl : {0, 1, 2}) {
                        if (prev_sl == cur.sl) continue;
                        if (occ & bit(G.sq[prev_sl])) continue;
                        if ((prev_sl == 0 && cur.sl == 2) || (prev_sl == 2 && cur.sl == 0)) {
                            if (occ & bit(G.sq[1])) continue;
                        }
                        State nxt = cur; nxt.sl = prev_sl;
                        push_prev(nxt, G.sq[prev_sl], G.sq[cur.sl]);
                    }
                } else if (G.type == 2) {
                    // Queen 4-state: 0<->1, and {1,2,3} mutually collinear (1<->3 passes through 2)
                    if (cur.sl == 0) {
                        if (!(occ & bit(G.sq[1]))) { State nxt = cur; nxt.sl = 1; push_prev(nxt, G.sq[1], G.sq[0]); }
                    } else if (cur.sl == 1) {
                        if (!(occ & bit(G.sq[0]))) { State nxt = cur; nxt.sl = 0; push_prev(nxt, G.sq[0], G.sq[1]); }
                        if (!(occ & bit(G.sq[2]))) { State nxt = cur; nxt.sl = 2; push_prev(nxt, G.sq[2], G.sq[1]); }
                        if (!(occ & bit(G.sq[3])) && !(occ & bit(G.sq[2]))) { State nxt = cur; nxt.sl = 3; push_prev(nxt, G.sq[3], G.sq[1]); }
                    } else if (cur.sl == 2) {
                        if (!(occ & bit(G.sq[1]))) { State nxt = cur; nxt.sl = 1; push_prev(nxt, G.sq[1], G.sq[2]); }
                        if (!(occ & bit(G.sq[3]))) { State nxt = cur; nxt.sl = 3; push_prev(nxt, G.sq[3], G.sq[2]); }
                    } else if (cur.sl == 3) {
                        if (!(occ & bit(G.sq[2]))) { State nxt = cur; nxt.sl = 2; push_prev(nxt, G.sq[2], G.sq[3]); }
                        if (!(occ & bit(G.sq[1])) && !(occ & bit(G.sq[2]))) { State nxt = cur; nxt.sl = 1; push_prev(nxt, G.sq[1], G.sq[3]); }
                    }
                }
            }
        }

        // 5. Reverse knight moves
        if (mover == 0) {
            int cnt = (cur.cap2 == 0) ? 2 : 1;
            for (int which = 0; which < cnt; which++) {
                int to = (which == 0) ? cur.u1 : cur.u2;
                int oth = (which == 0) ? cur.u2 : cur.u1;
                for (int from : kjump[to]) {
                    if (occ & bit(from)) continue;
                    State nxt = cur;
                    if (cur.cap2 == 1) nxt.u1 = from;
                    else { uint8_t a = from, b = oth; if (a > b) swap(a, b); nxt.u1 = a; nxt.u2 = b; }
                    push_prev(nxt, from, to);
                }
            }
        } else {
            int cnt = (cur.cap1 < cap1_done) ? 2 : 1;
            for (int which = 0; which < cnt; which++) {
                int to = (which == 0) ? cur.v1 : cur.v2;
                int oth = (which == 0) ? cur.v2 : cur.v1;
                for (int from : kjump[to]) {
                    if (occ & bit(from)) continue;
                    State nxt = cur;
                    if (cur.cap1 == cap1_done) nxt.v1 = from;
                    else { uint8_t a = from, b = oth; if (a > b) swap(a, b); nxt.v1 = a; nxt.v2 = b; }
                    push_prev(nxt, from, to);
                }
            }
        }

        // 6. Reverse rook moves
        int r_start = (mover == 0) ? 0 : 2;
        for (int j = r_start; j < r_start + 2; j++) {
            if ((prob.rights_mask >> j) & 1) continue;
            if (G.type != 0 && G.r_wing == j && cur.sl > 0) continue; // currently in gadget!
            int cur_r = cur.r[j];
            int cur_sq = (cur_r == 0) ? H[j] : (cur_r == 1 ? (H[j] ^ 1) : (H[j] ^ 8));
            if (cur_r == 0) {
                if (!(occ & bit(H[j] ^ 1))) { State nxt = cur; nxt.r[j] = 1; push_prev(nxt, H[j] ^ 1, H[j]); }
                if (!(occ & bit(H[j] ^ 8)) && edge_pawn_absent(cur, H[j])) { State nxt = cur; nxt.r[j] = 2; push_prev(nxt, H[j] ^ 8, H[j]); }
            } else {
                if (!(occ & bit(H[j]))) { State nxt = cur; nxt.r[j] = 0; push_prev(nxt, H[j], cur_sq); }
            }
        }
    }
    return {false, {}};
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    init_tables();

    // Input format per line:
    // id x_home x_src y B Z rights_mask turn r0 r1 r2 r3 u1 v1 npawns [color home dst]...
    vector<Problem> probs;
    int id;
    while (cin >> id) {
        Problem p{};
        p.id = id;
        int turn, r0, r1, r2, r3, u1, v1, np;
        cin >> p.x_home >> p.x_src >> p.y >> p.B >> p.Z >> p.rights_mask >> turn >> r0 >> r1 >> r2 >> r3 >> u1 >> v1 >> np;
        p.npawns = np;
        assert(np <= 6);
        State s{};
        s.cap1 = (p.x_src != p.x_home) ? 2 : 1;
        s.cap2 = 1; s.turn = turn; s.sl = 0;
        s.r[0] = r0; s.r[1] = r1; s.r[2] = r2; s.r[3] = r3;
        s.u1 = u1; s.u2 = 64; s.v1 = v1; s.v2 = 64;
        for (int i = 0; i < np; i++) {
            cin >> p.pawns[i].color >> p.pawns[i].home >> p.pawns[i].dst;
            s.p[i] = 1;
        }
        p.start_target = s;
        p.gadgets = build_gadgets(p);
        probs.push_back(std::move(p));
    }

    vector<string> outputs(probs.size() * 2);
    int ok0 = 0, fail0 = 0, ok1 = 0, fail1 = 0;

    #pragma omp parallel for schedule(dynamic, 4) reduction(+:ok0,fail0,ok1,fail1)
    for (int i = 0; i < (int)probs.size(); i++) {
        for (int wt : {0, 1}) {
            bool solved = false;
            vector<pair<int, int>> best_seq;
            for (const auto &G : probs[i].gadgets) {
                auto [ok, seq] = solve_with_gadget(probs[i], G, wt, 3, 50000);
                if (!ok) tie(ok, seq) = solve_with_gadget(probs[i], G, wt, 2, 150000);
                if (ok) {
                    solved = true;
                    best_seq = std::move(seq);
                    break;
                }
            }
            if (solved) {
                if (wt == 0) ok0++; else ok1++;
                ostringstream os;
                os << probs[i].id << " " << wt << " OK " << best_seq.size();
                for (auto [f, t] : best_seq) os << " " << sq_name(f) << sq_name(t);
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
