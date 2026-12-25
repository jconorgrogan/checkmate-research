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
    int home, mid, dst;
};

struct Gadget {
    int type = 0; // 0=none, 1=3-cycle (Bc8), 2=queen-4 (Qd8)
    int sq[4] = {-1, -1, -1, -1};
};

// State for B3_dir (0 White knights at end, 2 Black knights u1 < u2, TWO Upper PxN captures!)
// cap1: Upper X -> Y (removes White knight #1 on Y)
// cap2: Upper Z -> W (removes White knight #2 on W)
// White knights count = (cap1==0) + (cap2==0): stored in v1, v2 (64 if absent, sorted v1 <= v2!)
struct State {
    uint8_t cap1;    // 0 or 1
    uint8_t cap2;    // 0 or 1
    uint8_t turn;    // 0=Black, 1=White
    uint8_t sl;      // 0..3 Black gadget (requires cap2==1!)
    uint8_t r[4];    // 0=H[j], 1=H[j]^1, 2=H[j]^8
    uint8_t p[7];
    uint8_t u1, u2;  // 2 Black knights (always present!)
    uint8_t v1, v2;  // 0, 1, or 2 White knights (64 = absent; sorted v1 <= v2!)

    bool operator==(const State &o) const {
        return cap1 == o.cap1 && cap2 == o.cap2 && turn == o.turn && sl == o.sl &&
               r[0] == o.r[0] && r[1] == o.r[1] && r[2] == o.r[2] && r[3] == o.r[3] &&
               p[0] == o.p[0] && p[1] == o.p[1] && p[2] == o.p[2] && p[3] == o.p[3] &&
               p[4] == o.p[4] && p[5] == o.p[5] && p[6] == o.p[6] &&
               u1 == o.u1 && u2 == o.u2 && v1 == o.v1 && v2 == o.v2;
    }
};

struct StateHash {
    size_t operator()(const State &s) const {
        uint64_t h1 = (uint64_t(s.cap1) << 63) | (uint64_t(s.cap2) << 62) |
                      (uint64_t(s.turn) << 61) | (uint64_t(s.sl) << 59) |
                      (uint64_t(s.u1) << 52) | (uint64_t(s.u2) << 45) |
                      (uint64_t(s.v1) << 38) | (uint64_t(s.v2) << 31) |
                      (uint64_t(s.r[0]) << 28) | (uint64_t(s.r[1]) << 25) |
                      (uint64_t(s.r[2]) << 22) | (uint64_t(s.r[3]) << 19);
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

inline int sq_col(int sq) { return ((sq >> 3) ^ (sq & 7)) & 1; }

struct Problem {
    int id;
    int X, Y, Z, W;
    int rights_mask;
    int npawns;
    PawnTask pawns[7];
    State start_target;
    Gadget gadget;
};

Gadget make_gadget(int Z) {
    if (Z == 49) return {1, {58, 49, 40, -1}}; // Bc8: c8-b7-a6
    if (Z == 50) return {2, {59, 50, 42, 34}}; // Qd8: d8-c7-c6-c5
    if (Z == 51) return {2, {59, 51, 43, 35}}; // Qd8: d8-d7-d6-d5
    return {0, {-1, -1, -1, -1}};
}

tuple<bool, vector<pair<int, int>>> solve_b3dir(const Problem &prob, bool use_g, int want_turn, int weight, int max_expansions) {
    Gadget G = use_g ? prob.gadget : Gadget{0, {-1, -1, -1, -1}};

    U base_occ = bit(2) | bit(3) | bit(4) | bit(5) | bit(58) | bit(59) | bit(60) | bit(61);
    if (G.type != 0) base_occ &= ~bit(G.sq[0]);
    U home_pawns = 0x00ff00000000ff00ULL;
    home_pawns &= ~(bit(prob.X) | bit(prob.Z));
    for (int i = 0; i < prob.npawns; i++) home_pawns &= ~bit(prob.pawns[i].home);
    base_occ |= home_pawns;

    auto get_occ = [&](const State &s) -> U {
        U occ = base_occ;
        if (G.type != 0) occ |= bit(G.sq[s.sl]);
        occ |= bit(s.cap1 ? prob.Y : prob.X);
        occ |= bit(s.cap2 ? prob.W : prob.Z);
        for (int j = 0; j < 4; j++) {
            int sq = (s.r[j] == 0) ? H[j] : (s.r[j] == 1 ? (H[j] ^ 1) : (H[j] ^ 8));
            occ |= bit(sq);
        }
        for (int i = 0; i < prob.npawns; i++) {
            int sq = (s.p[i] == 0) ? prob.pawns[i].home
                     : (prob.pawns[i].mid >= 0 && s.p[i] == 1 ? prob.pawns[i].mid : prob.pawns[i].dst);
            occ |= bit(sq);
        }
        occ |= bit(s.u1) | bit(s.u2);
        if (s.v1 < 64) occ |= bit(s.v1);
        if (s.v2 < 64) occ |= bit(s.v2);
        return occ;
    };

    auto edge_pawn_absent = [&](const State &s, int h_sq) -> bool {
        int ep = h_sq ^ 8;
        if (ep == prob.X) return (s.cap1 > 0);
        if (ep == prob.Z) return (s.cap2 > 0);
        for (int i = 0; i < prob.npawns; i++) {
            if (prob.pawns[i].home == ep) return (s.p[i] > 0);
        }
        return false;
    };

    auto state_parity = [&](const State &s) -> int {
        int par = s.turn;
        if (G.type != 0) par ^= sq_col(G.sq[s.sl]);
        par ^= sq_col(s.cap1 ? prob.Y : prob.X);
        par ^= sq_col(s.cap2 ? prob.W : prob.Z);
        for (int j = 0; j < 4; j++) {
            int sq = (s.r[j] == 0) ? H[j] : (s.r[j] == 1 ? (H[j] ^ 1) : (H[j] ^ 8));
            par ^= sq_col(sq);
        }
        for (int i = 0; i < prob.npawns; i++) {
            int sq = (s.p[i] == 0) ? prob.pawns[i].home
                     : (prob.pawns[i].mid >= 0 && s.p[i] == 1 ? prob.pawns[i].mid : prob.pawns[i].dst);
            par ^= sq_col(sq);
        }
        par ^= sq_col(s.u1) ^ sq_col(s.u2);
        if (s.v1 < 64) par ^= sq_col(s.v1);
        if (s.v2 < 64) par ^= sq_col(s.v2);
        if (s.cap1) par ^= (1 ^ sq_col(prob.Y));
        if (s.cap2) par ^= (1 ^ sq_col(prob.W));
        return par & 1;
    };

    State goal_st{};
    goal_st.cap1 = 0; goal_st.cap2 = 0; goal_st.turn = want_turn; goal_st.sl = 0;
    goal_st.u1 = 57; goal_st.u2 = 62; goal_st.v1 = 1; goal_st.v2 = 6;
    int goal_par = state_parity(goal_st);

    bool any_double = false;
    for (int i = 0; i < prob.npawns; i++) if (prob.pawns[i].mid >= 0) any_double = true;
    if (G.type == 0 && !any_double && state_parity(prob.start_target) != goal_par) {
        return {false, {}};
    }

    auto heuristic = [&](const State &s) -> int {
        int par_diff = (state_parity(s) != goal_par) ? 1 : 0;
        bool has_double = false;
        for (int i = 0; i < prob.npawns; i++) if (prob.pawns[i].mid >= 0 && s.p[i] == 2) has_double = true;
        bool has_g = (G.type != 0 && s.cap2 == 1);
        int h = s.cap1 + s.cap2 + (s.sl > 0 ? 1 : 0);
        if (par_diff) {
            if (!has_g && !has_double) h += 100;
            else h += 2;
        }
        for (int j = 0; j < 4; j++) if (s.r[j] != 0) h++;
        for (int i = 0; i < prob.npawns; i++) if (s.p[i] != 0) h++;
        int du = min(kdist[s.u1][57] + kdist[s.u2][62], kdist[s.u1][62] + kdist[s.u2][57]);
        int dv = 0;
        if (s.v2 < 64) {
            dv = min(kdist[s.v1][1] + kdist[s.v2][6], kdist[s.v1][6] + kdist[s.v2][1]);
        } else if (s.v1 < 64) {
            int rem_sq = s.cap1 ? prob.Y : prob.W;
            dv = min(kdist[s.v1][1] + kdist[rem_sq][6], kdist[s.v1][6] + kdist[rem_sq][1]);
        } else {
            dv = min(kdist[prob.Y][1] + kdist[prob.W][6], kdist[prob.Y][6] + kdist[prob.W][1]);
        }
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
            U w_kn = (nxt.v1 < 64 ? bit(nxt.v1) : 0) | (nxt.v2 < 64 ? bit(nxt.v2) : 0);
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

        auto add_white_knight = [](State &nxt, int sq) {
            if (nxt.v1 == 64) nxt.v1 = sq;
            else {
                uint8_t a = nxt.v1, b = sq;
                if (a > b) swap(a, b);
                nxt.v1 = a; nxt.v2 = b;
            }
        };

        // 1. Reverse cap1 (Upper X -> Y) — allowed in EITHER order!
        if (mover == 0 && cur.cap1 == 1 && !(occ & bit(prob.X))) {
            State nxt = cur; nxt.cap1 = 0;
            add_white_knight(nxt, prob.Y);
            push_prev(nxt, prob.X, prob.Y);
        }

        // 2. Reverse cap2 (Upper Z -> W) — requires sl == 0!
        if (mover == 0 && cur.cap2 == 1 && cur.sl == 0 && !(occ & bit(prob.Z))) {
            State nxt = cur; nxt.cap2 = 0;
            add_white_knight(nxt, prob.W);
            push_prev(nxt, prob.Z, prob.W);
        }

        // 3. Reverse Black gadget (requires cap2 == 1)
        if (G.type != 0 && mover == 0 && cur.cap2 == 1) {
            if (G.type == 1) {
                for (int prev : {0, 1, 2}) {
                    if (prev == cur.sl) continue;
                    if (occ & bit(G.sq[prev])) continue;
                    if ((prev == 0 && cur.sl == 2) || (prev == 2 && cur.sl == 0)) {
                        if (occ & bit(G.sq[1])) continue;
                    }
                    State nxt = cur; nxt.sl = prev;
                    push_prev(nxt, G.sq[prev], G.sq[cur.sl]);
                }
            } else if (G.type == 2) {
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

        // 4. Reverse pawns
        for (int i = 0; i < prob.npawns; i++) {
            if (prob.pawns[i].color != mover || cur.p[i] == 0) continue;
            const auto &pt = prob.pawns[i];
            if (pt.mid < 0) {
                if (!(occ & bit(pt.home))) { State nxt = cur; nxt.p[i] = 0; push_prev(nxt, pt.home, pt.dst); }
            } else {
                if (cur.p[i] == 2) {
                    if (!(occ & bit(pt.mid))) {
                        State nxt = cur; nxt.p[i] = 1; push_prev(nxt, pt.mid, pt.dst);
                        if (!(occ & bit(pt.home))) { State nxt2 = cur; nxt2.p[i] = 0; push_prev(nxt2, pt.home, pt.dst); }
                    }
                } else {
                    if (!(occ & bit(pt.home))) { State nxt = cur; nxt.p[i] = 0; push_prev(nxt, pt.home, pt.mid); }
                }
            }
        }

        // 5. Reverse knights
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
            int cnt = (cur.v1 < 64) + (cur.v2 < 64);
            for (int which = 0; which < cnt; which++) {
                int to = (which == 0) ? cur.v1 : cur.v2;
                int oth = (which == 0) ? cur.v2 : cur.v1;
                for (int from : kjump[to]) {
                    if (occ & bit(from)) continue;
                    State nxt = cur;
                    if (cnt == 1) nxt.v1 = from;
                    else { uint8_t a = from, b = oth; if (a > b) swap(a, b); nxt.v1 = a; nxt.v2 = b; }
                    push_prev(nxt, from, to);
                }
            }
        }

        // 6. Reverse rooks
        int r_start = (mover == 0) ? 0 : 2;
        for (int j = r_start; j < r_start + 2; j++) {
            if ((prob.rights_mask >> j) & 1) continue;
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
        int turn, r0, r1, r2, r3, u1, u2, np;
        cin >> p.X >> p.Y >> p.Z >> p.W >> p.rights_mask >> turn >> r0 >> r1 >> r2 >> r3 >> u1 >> u2 >> np;
        p.npawns = np;
        assert(np <= 7);
        State s{};
        s.cap1 = 1; s.cap2 = 1; s.turn = turn; s.sl = 0;
        s.r[0] = r0; s.r[1] = r1; s.r[2] = r2; s.r[3] = r3;
        s.u1 = u1; s.u2 = u2; s.v1 = 64; s.v2 = 64;
        for (int i = 0; i < np; i++) {
            cin >> p.pawns[i].color >> p.pawns[i].home >> p.pawns[i].mid >> p.pawns[i].dst;
            s.p[i] = (p.pawns[i].mid >= 0) ? 2 : 1;
        }
        p.start_target = s;
        p.gadget = make_gadget(p.Z);
        probs.push_back(std::move(p));
    }

    vector<string> outputs(probs.size() * 2);
    int ok0 = 0, fail0 = 0, ok1 = 0, fail1 = 0;

    #pragma omp parallel for schedule(dynamic, 4) reduction(+:ok0,fail0,ok1,fail1)
    for (int i = 0; i < (int)probs.size(); i++) {
        for (int wt : {0, 1}) {
            auto [ok, seq] = solve_b3dir(probs[i], false, wt, 3, 25000);
            if (!ok) tie(ok, seq) = solve_b3dir(probs[i], true, wt, 3, 50000);
            if (!ok) tie(ok, seq) = solve_b3dir(probs[i], true, wt, 2, 120000);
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
