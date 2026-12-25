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
static const int BC_SQ[6] = {58, 51, 44, 37, 30, 23}; // c8, d7, e6, f5, g4, h3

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
    int home, mid, dst;
};

// Optional White slider/rook 3-cycle gadget unlocked by an extra White pawn move!
// Type 0: none
// Type 1: 3-cycle {s0, s1, s2} (Bc1: 2,9,16 or 2,11,20; Bf1: 5,12,19 or 5,14,23; Ra1: 0,8,16 when a2->a4 & Ra1 unreserved!)
// Type 2: Queen 4-state {s0, s1, s2, s3} (Qd1: 3,10,18,26 or 3,11,19,27 or 3,12,20,28)
struct WGadget {
    int type = 0;
    int req_pidx = -1; // index in prob.pawns that must be >=1 (or ==2 for Ra1 a2->a4!)
    int req_pmin = 1;
    int r_wing = -1;   // if >=0, uses rook r[r_wing] (must have r[r_wing]==0)
    int sq[4] = {-1, -1, -1, -1};
};

struct State {
    uint8_t cap1;    // 0=d7 home, 1=d7xc6 done
    uint8_t h2st;    // 0=h2 home, 1=h3 stepped, 2=captured by Bc8 on h3
    uint8_t bc;      // 0..5 index into BC_SQ
    uint8_t wsl;     // 0..3 White gadget state
    uint8_t turn;    // 0=Black, 1=White
    uint8_t r[4];    // 0=H[j], 1=H[j]^1, 2=H[j]^8
    uint8_t p[6];
    uint8_t u1, u2;
    uint8_t v1, v2;

    bool operator==(const State &o) const {
        return cap1 == o.cap1 && h2st == o.h2st && bc == o.bc && wsl == o.wsl && turn == o.turn &&
               r[0] == o.r[0] && r[1] == o.r[1] && r[2] == o.r[2] && r[3] == o.r[3] &&
               p[0] == o.p[0] && p[1] == o.p[1] && p[2] == o.p[2] && p[3] == o.p[3] && p[4] == o.p[4] && p[5] == o.p[5] &&
               u1 == o.u1 && u2 == o.u2 && v1 == o.v1 && v2 == o.v2;
    }
};

struct StateHash {
    size_t operator()(const State &s) const {
        uint64_t h1 = (uint64_t(s.cap1) << 63) | (uint64_t(s.h2st) << 61) |
                      (uint64_t(s.bc) << 58) | (uint64_t(s.wsl) << 56) | (uint64_t(s.turn) << 55) |
                      (uint64_t(s.u1) << 48) | (uint64_t(s.u2) << 41) |
                      (uint64_t(s.v1) << 34) | (uint64_t(s.v2) << 27) |
                      (uint64_t(s.r[0]) << 24) | (uint64_t(s.r[1]) << 21) |
                      (uint64_t(s.r[2]) << 18) | (uint64_t(s.r[3]) << 15);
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
    int rights_mask;
    int npawns;
    PawnTask pawns[6];
    State start_target;
    vector<WGadget> wgadgets;
};

vector<WGadget> build_wgadgets(const Problem &prob) {
    vector<WGadget> gs;
    gs.push_back(WGadget{0, -1, 0, -1, {-1, -1, -1, -1}});
    for (int i = 0; i < prob.npawns; i++) {
        if (prob.pawns[i].color != 1) continue;
        int hm = prob.pawns[i].home;
        if (hm == 9)  gs.push_back({1, i, 1, -1, {2, 9, 16, -1}});      // Bc1 on b2
        if (hm == 10) gs.push_back({2, i, 1, -1, {3, 10, 18, 26}});     // Qd1 on c2
        if (hm == 11) {
            gs.push_back({1, i, 1, -1, {2, 11, 20, -1}});               // Bc1 on d2
            gs.push_back({2, i, 1, -1, {3, 11, 19, 27}});               // Qd1 on d2
        }
        if (hm == 12) {
            gs.push_back({1, i, 1, -1, {5, 12, 19, -1}});               // Bf1 on e2
            gs.push_back({2, i, 1, -1, {3, 12, 20, 28}});               // Qd1 on e2
        }
        if (hm == 14) gs.push_back({1, i, 1, -1, {5, 14, 23, -1}});     // Bf1 on g2 (h3 is empty before h2h3!)
        if (hm == 8 && prob.pawns[i].dst == 24 && !((prob.rights_mask >> 2) & 1))
            gs.push_back({1, i, 2, 2, {0, 8, 16, -1}});                 // Ra1: a1-a2-a3 when a2->a4!
    }
    return gs;
}

inline int sq_col(int sq) { return ((sq >> 3) ^ (sq & 7)) & 1; }

tuple<bool, vector<pair<int, int>>> solve_bxp(const Problem &prob, const WGadget &WG, int want_turn, int weight, int max_expansions) {
    U base_occ = bit(2) | bit(3) | bit(4) | bit(5) | bit(59) | bit(60) | bit(61);
    if (WG.type != 0 && WG.r_wing < 0) base_occ &= ~bit(WG.sq[0]);
    U home_pawns = 0x00ff00000000ff00ULL;
    home_pawns &= ~(bit(51) | bit(15));
    for (int i = 0; i < prob.npawns; i++) home_pawns &= ~bit(prob.pawns[i].home);
    base_occ |= home_pawns;

    auto get_occ = [&](const State &s) -> U {
        U occ = base_occ;
        if (WG.type != 0 && WG.r_wing < 0) occ |= bit(WG.sq[s.wsl]);
        occ |= bit(BC_SQ[s.bc]);
        occ |= bit(s.cap1 ? 42 : 51);
        if (s.h2st == 0) occ |= bit(15);
        else if (s.h2st == 1) occ |= bit(23);
        for (int j = 0; j < 4; j++) {
            if (WG.type != 0 && WG.r_wing == j && s.wsl > 0) occ |= bit(WG.sq[s.wsl]);
            else {
                int sq = (s.r[j] == 0) ? H[j] : (s.r[j] == 1 ? (H[j] ^ 1) : (H[j] ^ 8));
                occ |= bit(sq);
            }
        }
        for (int i = 0; i < prob.npawns; i++) {
            int sq = (s.p[i] == 0) ? prob.pawns[i].home
                     : (prob.pawns[i].mid >= 0 && s.p[i] == 1 ? prob.pawns[i].mid : prob.pawns[i].dst);
            occ |= bit(sq);
        }
        occ |= bit(s.u1) | bit(s.u2) | bit(s.v1);
        if (s.cap1 == 0) occ |= bit(s.v2);
        return occ;
    };

    auto edge_pawn_absent = [&](const State &s, int h_sq) -> bool {
        int ep = h_sq ^ 8;
        if (ep == 15) return (s.h2st > 0);
        for (int i = 0; i < prob.npawns; i++) {
            if (prob.pawns[i].home == ep) return (s.p[i] > 0);
        }
        return false;
    };

    auto state_parity = [&](const State &s) -> int {
        int par = s.turn;
        if (WG.type != 0 && WG.r_wing < 0) par ^= sq_col(WG.sq[s.wsl]);
        par ^= sq_col(BC_SQ[s.bc]);
        par ^= sq_col(s.cap1 ? 42 : 51);
        if (s.h2st == 0) par ^= sq_col(15);
        else if (s.h2st == 1) par ^= sq_col(23);
        for (int j = 0; j < 4; j++) {
            int sq = (WG.type != 0 && WG.r_wing == j && s.wsl > 0) ? WG.sq[s.wsl]
                     : ((s.r[j] == 0) ? H[j] : (s.r[j] == 1 ? (H[j] ^ 1) : (H[j] ^ 8)));
            par ^= sq_col(sq);
        }
        for (int i = 0; i < prob.npawns; i++) {
            int sq = (s.p[i] == 0) ? prob.pawns[i].home
                     : (prob.pawns[i].mid >= 0 && s.p[i] == 1 ? prob.pawns[i].mid : prob.pawns[i].dst);
            par ^= sq_col(sq);
        }
        par ^= sq_col(s.u1) ^ sq_col(s.u2) ^ sq_col(s.v1);
        if (s.cap1 == 0) par ^= sq_col(s.v2);
        if (s.cap1 == 1) par ^= (1 ^ sq_col(42));
        if (s.h2st == 2) par ^= (1 ^ sq_col(23));
        return par & 1;
    };

    State goal_st{};
    goal_st.cap1 = 0; goal_st.h2st = 0; goal_st.bc = 0; goal_st.wsl = 0; goal_st.turn = want_turn;
    goal_st.u1 = 57; goal_st.u2 = 62; goal_st.v1 = 1; goal_st.v2 = 6;
    int goal_par = state_parity(goal_st);

    auto heuristic = [&](const State &s) -> int {
        int par_diff = (state_parity(s) != goal_par) ? 1 : 0;
        bool has_double = false;
        for (int i = 0; i < prob.npawns; i++) if (prob.pawns[i].mid >= 0 && s.p[i] == 2) has_double = true;
        bool has_wg = (WG.type != 0) && (s.p[WG.req_pidx] >= WG.req_pmin);
        int h = s.cap1 + (s.h2st > 0 ? 1 : 0) + (s.bc > 0 ? 1 : 0) + (s.wsl > 0 ? 1 : 0);
        if (par_diff) {
            if (s.cap1 == 0 && !has_double && !has_wg) h += 100;
            else h += 2;
        }
        for (int j = 0; j < 4; j++) if (s.r[j] != 0) h++;
        for (int i = 0; i < prob.npawns; i++) if (s.p[i] != 0) h++;
        int du = min(kdist[s.u1][57] + kdist[s.u2][62], kdist[s.u1][62] + kdist[s.u2][57]);
        int dv = (s.cap1 == 0)
            ? min(kdist[s.v1][1] + kdist[s.v2][6], kdist[s.v1][6] + kdist[s.v2][1])
            : min(kdist[s.v1][1] + kdist[42][6], kdist[s.v1][6] + kdist[42][1]);
        return h + du + dv;
    };

    auto is_goal = [&](const State &s) -> bool {
        if (s.turn != want_turn || s.cap1 != 0 || s.h2st != 0 || s.bc != 0 || s.wsl != 0) return false;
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

        auto push_prev = [&](State nxt, int fm_from, int fm_to) {
            if ((kattack[4] & (bit(nxt.u1) | bit(nxt.u2))) != 0) return;
            U w_kn = bit(nxt.v1) | (nxt.cap1 == 0 ? bit(nxt.v2) : 0);
            if ((kattack[60] & w_kn) != 0) return;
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

        // 1. Reverse cap1 (Black d7xc6)
        if (mover == 0 && cur.cap1 == 1 && cur.bc == 0 && !(occ & bit(51))) {
            State nxt = cur; nxt.cap1 = 0;
            uint8_t a = cur.v1, b = 42; if (a > b) swap(a, b);
            nxt.v1 = a; nxt.v2 = b;
            push_prev(nxt, 51, 42);
        }

        // 2. Reverse Bc8 moves
        if (mover == 0 && cur.cap1 == 1) {
            if (cur.bc == 5 && cur.h2st == 2) {
                for (int prev = 4; prev >= 0; prev--) {
                    if (occ & bit(BC_SQ[prev])) break;
                    State nxt = cur; nxt.bc = prev; nxt.h2st = 1;
                    push_prev(nxt, BC_SQ[prev], BC_SQ[5]);
                }
            } else if (cur.bc < 5 && cur.h2st < 2) {
                for (int prev = cur.bc - 1; prev >= 0; prev--) {
                    if (occ & bit(BC_SQ[prev])) break;
                    State nxt = cur; nxt.bc = prev;
                    push_prev(nxt, BC_SQ[prev], BC_SQ[cur.bc]);
                }
                for (int prev = cur.bc + 1; prev <= 4; prev++) {
                    if (occ & bit(BC_SQ[prev])) break;
                    State nxt = cur; nxt.bc = prev;
                    push_prev(nxt, BC_SQ[prev], BC_SQ[cur.bc]);
                }
            }
        }

        // 2b. Reverse White gadget slider/rook moves!
        if (WG.type != 0 && mover == 1 && cur.p[WG.req_pidx] >= WG.req_pmin &&
            (WG.r_wing < 0 || cur.r[WG.r_wing] == 0)) {
            if (WG.type == 1) {
                for (int prev : {0, 1, 2}) {
                    if (prev == cur.wsl) continue;
                    if (occ & bit(WG.sq[prev])) continue;
                    if ((prev == 0 && cur.wsl == 2) || (prev == 2 && cur.wsl == 0)) {
                        if (occ & bit(WG.sq[1])) continue;
                    }
                    State nxt = cur; nxt.wsl = prev;
                    push_prev(nxt, WG.sq[prev], WG.sq[cur.wsl]);
                }
            } else if (WG.type == 2) {
                if (cur.wsl == 0) {
                    if (!(occ & bit(WG.sq[1]))) { State nxt = cur; nxt.wsl = 1; push_prev(nxt, WG.sq[1], WG.sq[0]); }
                } else if (cur.wsl == 1) {
                    if (!(occ & bit(WG.sq[0]))) { State nxt = cur; nxt.wsl = 0; push_prev(nxt, WG.sq[0], WG.sq[1]); }
                    if (!(occ & bit(WG.sq[2]))) { State nxt = cur; nxt.wsl = 2; push_prev(nxt, WG.sq[2], WG.sq[1]); }
                    if (!(occ & bit(WG.sq[3])) && !(occ & bit(WG.sq[2]))) { State nxt = cur; nxt.wsl = 3; push_prev(nxt, WG.sq[3], WG.sq[1]); }
                } else if (cur.wsl == 2) {
                    if (!(occ & bit(WG.sq[1]))) { State nxt = cur; nxt.wsl = 1; push_prev(nxt, WG.sq[1], WG.sq[2]); }
                    if (!(occ & bit(WG.sq[3]))) { State nxt = cur; nxt.wsl = 3; push_prev(nxt, WG.sq[3], WG.sq[2]); }
                } else if (cur.wsl == 3) {
                    if (!(occ & bit(WG.sq[2]))) { State nxt = cur; nxt.wsl = 2; push_prev(nxt, WG.sq[2], WG.sq[3]); }
                    if (!(occ & bit(WG.sq[1])) && !(occ & bit(WG.sq[2]))) { State nxt = cur; nxt.wsl = 1; push_prev(nxt, WG.sq[1], WG.sq[3]); }
                }
            }
        }

        // 3. Reverse h2 -> h3
        if (mover == 1 && cur.h2st == 1 && !(occ & bit(15))) {
            State nxt = cur; nxt.h2st = 0;
            push_prev(nxt, 15, 23);
        }

        // 4. Reverse extra pawn moves (never undo WG.req_pidx while cur.wsl > 0!)
        for (int i = 0; i < prob.npawns; i++) {
            if (prob.pawns[i].color != mover || cur.p[i] == 0) continue;
            if (WG.type != 0 && WG.req_pidx == i && cur.wsl > 0) continue;
            const auto &pt = prob.pawns[i];
            if (pt.mid < 0) {
                if (!(occ & bit(pt.home))) {
                    State nxt = cur; nxt.p[i] = 0;
                    push_prev(nxt, pt.home, pt.dst);
                }
            } else {
                if (cur.p[i] == 2) {
                    if (!(occ & bit(pt.mid))) {
                        State nxt = cur; nxt.p[i] = 1;
                        push_prev(nxt, pt.mid, pt.dst);
                        if (!(occ & bit(pt.home))) {
                            State nxt2 = cur; nxt2.p[i] = 0;
                            push_prev(nxt2, pt.home, pt.dst);
                        }
                    }
                } else {
                    if (!(occ & bit(pt.home))) {
                        State nxt = cur; nxt.p[i] = 0;
                        push_prev(nxt, pt.home, pt.mid);
                    }
                }
            }
        }

        // 5. Reverse knight moves
        if (mover == 0) {
            for (int which : {0, 1}) {
                int to = (which == 0) ? cur.u1 : cur.u2;
                int oth = (which == 0) ? cur.u2 : cur.u1;
                for (int from : kjump[to]) {
                    if (occ & bit(from)) continue;
                    State nxt = cur;
                    uint8_t a = from, b = oth; if (a > b) swap(a, b);
                    nxt.u1 = a; nxt.u2 = b;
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
                    if (cur.cap1 == 1) nxt.v1 = from;
                    else { uint8_t a = from, b = oth; if (a > b) swap(a, b); nxt.v1 = a; nxt.v2 = b; }
                    push_prev(nxt, from, to);
                }
            }
        }

        // 6. Reverse rook moves
        int r_start = (mover == 0) ? 0 : 2;
        for (int j = r_start; j < r_start + 2; j++) {
            if ((prob.rights_mask >> j) & 1) continue;
            if (WG.type != 0 && WG.r_wing == j && cur.wsl > 0) continue;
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

    vector<Problem> probs;
    int id;
    while (cin >> id) {
        Problem p{};
        p.id = id;
        int turn, r0, r1, r2, r3, u1, u2, v1, np;
        cin >> p.rights_mask >> turn >> r0 >> r1 >> r2 >> r3 >> u1 >> u2 >> v1 >> np;
        p.npawns = np;
        assert(np <= 6);
        State s{};
        s.cap1 = 1; s.h2st = 2; s.bc = 5; s.wsl = 0; s.turn = turn;
        s.r[0] = r0; s.r[1] = r1; s.r[2] = r2; s.r[3] = r3;
        s.u1 = u1; s.u2 = u2; s.v1 = v1; s.v2 = 64;
        for (int i = 0; i < np; i++) {
            cin >> p.pawns[i].color >> p.pawns[i].home >> p.pawns[i].mid >> p.pawns[i].dst;
            s.p[i] = (p.pawns[i].mid >= 0) ? 2 : 1;
        }
        p.start_target = s;
        p.wgadgets = build_wgadgets(p);
        probs.push_back(std::move(p));
    }

    vector<string> outputs(probs.size() * 2);
    int ok0 = 0, fail0 = 0, ok1 = 0, fail1 = 0;

    #pragma omp parallel for schedule(dynamic, 4) reduction(+:ok0,fail0,ok1,fail1)
    for (int i = 0; i < (int)probs.size(); i++) {
        for (int wt : {0, 1}) {
            bool solved = false;
            vector<pair<int, int>> best_seq;
            for (const auto &WG : probs[i].wgadgets) {
                auto [ok, seq] = solve_bxp(probs[i], WG, wt, 3, 50000);
                if (!ok) tie(ok, seq) = solve_bxp(probs[i], WG, wt, 2, 150000);
                if (ok) { solved = true; best_seq = std::move(seq); break; }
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
