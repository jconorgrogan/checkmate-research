#ifdef NDEBUG
#error Assertions required
#endif
#include <bits/stdc++.h>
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
            if (abs(i/8 - j/8) * abs(i%8 - j%8) == 2) {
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
    int mid;   // -1 if single step, else intermediate square
    int dst;
};

struct State {
    uint8_t cap;       // 0 or 1 (whether X x Y has happened)
    uint8_t turn;      // 0=Black, 1=White
    uint8_t r[4];      // 0=H[j], 1=H[j]^1, 2=H[j]^8
    uint8_t p[6];      // 0=home, 1=mid (if mid>=0), 2=dst (or 1=dst if mid==-1)
    uint8_t u1, u2;    // sorted Black knights (u1 < u2)
    uint8_t v1, v2;    // sorted White knights (if cap==1, v2=64)

    bool operator==(const State& o) const {
        return cap == o.cap && turn == o.turn &&
               r[0]==o.r[0] && r[1]==o.r[1] && r[2]==o.r[2] && r[3]==o.r[3] &&
               p[0]==o.p[0] && p[1]==o.p[1] && p[2]==o.p[2] && p[3]==o.p[3] && p[4]==o.p[4] && p[5]==o.p[5] &&
               u1==o.u1 && u2==o.u2 && v1==o.v1 && v2==o.v2;
    }
};

struct StateHash {
    size_t operator()(const State& s) const {
        uint64_t h1 = (uint64_t(s.cap) << 63) | (uint64_t(s.turn) << 62) |
                      (uint64_t(s.u1) << 56) | (uint64_t(s.u2) << 50) |
                      (uint64_t(s.v1) << 44) | (uint64_t(s.v2) << 37) |
                      (uint64_t(s.r[0]) << 34) | (uint64_t(s.r[1]) << 31) |
                      (uint64_t(s.r[2]) << 28) | (uint64_t(s.r[3]) << 25);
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
    int z_home, x, y, rights_mask; // rights_mask: 4 bits for H[0..3]
    int npawns;
    PawnTask pawns[6];
    State start_target; // target board (start of backward search)
};

// Solve one problem with weighted A* backward search from start_target to removed[z_home]
// If require_zero_clk is true, the first backward step MUST undo X x Y or a pawn push (giving halfmove_clock == 0)!
tuple<bool, int, vector<pair<int,int>>> solve_problem(const Problem& prob, bool require_zero_clk, int weight, int max_expansions) {
    // Compute fixed base occupancy (kings, queens, bishops, unmoved pawns excluding z_home, x, and prob.pawns)
    U base_occ = 0;
    // Kings, queens, bishops
    base_occ |= bit(2)|bit(3)|bit(4)|bit(5) | bit(58)|bit(59)|bit(60)|bit(61);
    // Home pawns on ranks 2 and 7
    U home_pawns = 0x00ff00000000ff00ULL;
    home_pawns &= ~bit(prob.z_home);
    home_pawns &= ~bit(prob.x);
    for (int i = 0; i < prob.npawns; i++) home_pawns &= ~bit(prob.pawns[i].home);
    base_occ |= home_pawns;

    auto get_occ = [&](const State& s) -> U {
        U occ = base_occ;
        occ |= bit(s.cap ? prob.y : prob.x);
        for (int j = 0; j < 4; j++) {
            int sq = (s.r[j] == 0) ? H[j] : (s.r[j] == 1 ? (H[j]^1) : (H[j]^8));
            occ |= bit(sq);
        }
        for (int i = 0; i < prob.npawns; i++) {
            int sq = (s.p[i] == 0) ? prob.pawns[i].home :
                     (prob.pawns[i].mid >= 0 && s.p[i] == 1 ? prob.pawns[i].mid : prob.pawns[i].dst);
            occ |= bit(sq);
        }
        occ |= bit(s.u1) | bit(s.u2) | bit(s.v1);
        if (s.cap == 0) occ |= bit(s.v2);
        return occ;
    };

    auto edge_pawn_absent = [&](const State& s, int h_sq) -> bool {
        int ep = h_sq ^ 8;
        if (ep == prob.z_home) return true;
        if (ep == prob.x) return (s.cap == 1);
        for (int i = 0; i < prob.npawns; i++) {
            if (prob.pawns[i].home == ep) return (s.p[i] > 0);
        }
        return false;
    };

    auto heuristic = [&](const State& s) -> int {
        int h = s.cap;
        for (int j = 0; j < 4; j++) if (s.r[j] != 0) h++;
        for (int i = 0; i < prob.npawns; i++) h += (s.p[i] > 0 ? 1 : 0);
        int du = min(kdist[s.u1][57] + kdist[s.u2][62], kdist[s.u1][62] + kdist[s.u2][57]);
        int dv;
        if (s.cap == 0) {
            dv = min(kdist[s.v1][1] + kdist[s.v2][6], kdist[s.v1][6] + kdist[s.v2][1]);
        } else {
            dv = min(kdist[s.v1][1] + kdist[prob.y][6], kdist[s.v1][6] + kdist[prob.y][1]);
        }
        return h + du + dv;
    };

    auto is_goal = [&](const State& s) -> bool {
        if (s.cap != 0) return false;
        if (s.u1 != 57 || s.u2 != 62 || s.v1 != 1 || s.v2 != 6) return false;
        for (int j = 0; j < 4; j++) if (s.r[j] != 0) return false;
        for (int i = 0; i < prob.npawns; i++) if (s.p[i] != 0) return false;
        return true;
    };

    // Node storage
    vector<State> nodes;
    vector<int> parent_idx;
    vector<pair<int,int>> forward_move; // move from child(prev) -> parent(cur)
    vector<int> g_cost;
    unordered_map<State, int, StateHash> visited;
    visited.reserve(16384);

    // Min-heap of (f, g, node_idx)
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
            vector<pair<int,int>> seq;
            int c = idx;
            while (parent_idx[c] != -1) {
                seq.push_back(forward_move[c]);
                c = parent_idx[c];
            }
            // Note: forward_move[c] is move from c -> parent[c], so seq is ALREADY in forward order!
            return {true, int(cur.turn), seq};
        }
        expansions++;
        U occ = get_occ(cur);
        int mover = 1 - cur.turn; // color that made the move arriving at `cur`
        bool only_reset = (require_zero_clk && idx == 0);

        auto push_prev = [&](State nxt, int fm_from, int fm_to) {
            // Check no king is in check in `nxt`!
            if ((kattack[4] & (bit(nxt.u1) | bit(nxt.u2))) != 0) return;
            U w_knights = bit(nxt.v1) | (nxt.cap == 0 ? bit(nxt.v2) : 0);
            if ((kattack[60] & w_knights) != 0) return;
            // Also check pawns don't check opposing kings (never happens in ranks 2-7, safe sanity check)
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
            int nid = nodes.size();
            nodes.push_back(nxt);
            parent_idx.push_back(idx);
            forward_move.push_back({fm_from, fm_to});
            g_cost.push_back(ng);
            visited[nxt] = nid;
            pq.emplace(ng + weight * heuristic(nxt), ng, nid);
        };

        // 1. Reverse capture X x Y (mover == 0 Black, cur.cap == 1, X vacant)
        if (mover == 0 && cur.cap == 1 && !(occ & bit(prob.x))) {
            State nxt = cur;
            nxt.cap = 0;
            uint8_t a = cur.v1, b = prob.y;
            if (a > b) swap(a, b);
            nxt.v1 = a; nxt.v2 = b;
            push_prev(nxt, prob.x, prob.y);
        }

        // 2. Reverse pawn moves by `mover` (placed BEFORE knights/rooks so only_reset can break cleanly!)
        for (int i = 0; i < prob.npawns; i++) {
            if (prob.pawns[i].color != mover) continue;
            int st = cur.p[i];
            if (st == 0) continue;
            const auto& pt = prob.pawns[i];
            if (pt.mid < 0) {
                if (!(occ & bit(pt.home))) {
                    State nxt = cur; nxt.p[i] = 0;
                    push_prev(nxt, pt.home, pt.dst);
                }
            } else {
                if (st == 2) {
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

        if (only_reset) continue;

        // 3. Reverse knight moves by `mover`
        if (mover == 0) {
            for (int which : {0, 1}) {
                int to = (which == 0) ? cur.u1 : cur.u2;
                int oth = (which == 0) ? cur.u2 : cur.u1;
                for (int from : kjump[to]) {
                    if (occ & bit(from)) continue;
                    State nxt = cur;
                    uint8_t a = from, b = oth;
                    if (a > b) swap(a, b);
                    nxt.u1 = a; nxt.u2 = b;
                    push_prev(nxt, from, to);
                }
            }
        } else {
            int cnt = (cur.cap == 0) ? 2 : 1;
            for (int which = 0; which < cnt; which++) {
                int to = (which == 0) ? cur.v1 : cur.v2;
                int oth = (which == 0) ? cur.v2 : cur.v1;
                for (int from : kjump[to]) {
                    if (occ & bit(from)) continue;
                    State nxt = cur;
                    if (cur.cap == 1) {
                        nxt.v1 = from;
                    } else {
                        uint8_t a = from, b = oth;
                        if (a > b) swap(a, b);
                        nxt.v1 = a; nxt.v2 = b;
                    }
                    push_prev(nxt, from, to);
                }
            }
        }

        // 4. Reverse rook moves by `mover`
        int r_start = (mover == 0) ? 0 : 2;
        for (int j = r_start; j < r_start + 2; j++) {
            if ((prob.rights_mask >> j) & 1) continue; // reserved rook cannot move
            int cur_r = cur.r[j];
            int cur_sq = (cur_r == 0) ? H[j] : (cur_r == 1 ? (H[j]^1) : (H[j]^8));
            if (cur_r == 0) {
                if (!(occ & bit(H[j]^1))) {
                    State nxt = cur; nxt.r[j] = 1;
                    push_prev(nxt, H[j]^1, H[j]);
                }
                if (!(occ & bit(H[j]^8)) && edge_pawn_absent(cur, H[j])) {
                    State nxt = cur; nxt.r[j] = 2;
                    push_prev(nxt, H[j]^8, H[j]);
                }
            } else {
                if (!(occ & bit(H[j]))) {
                    State nxt = cur; nxt.r[j] = 0;
                    push_prev(nxt, H[j], cur_sq);
                }
            }
        }
    }
    return {false, 0, {}};
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    init_tables();

    // Input format per line:
    // id z_home x y rights_mask turn r0 r1 r2 r3 u1 u2 v1 npawns [color home mid dst]...
    vector<Problem> probs;
    int id;
    while (cin >> id) {
        Problem p{};
        p.id = id;
        int turn, r0, r1, r2, r3, u1, u2, v1, np;
        cin >> p.z_home >> p.x >> p.y >> p.rights_mask >> turn >> r0 >> r1 >> r2 >> r3 >> u1 >> u2 >> v1 >> np;
        p.npawns = np;
        assert(np <= 6);
        State s{};
        s.cap = 1; s.turn = turn;
        s.r[0] = r0; s.r[1] = r1; s.r[2] = r2; s.r[3] = r3;
        if (u1 > u2) swap(u1, u2);
        s.u1 = u1; s.u2 = u2; s.v1 = v1; s.v2 = 64;
        for (int i = 0; i < np; i++) {
            cin >> p.pawns[i].color >> p.pawns[i].home >> p.pawns[i].mid >> p.pawns[i].dst;
            s.p[i] = (p.pawns[i].mid >= 0) ? 2 : 1;
        }
        p.start_target = s;
        probs.push_back(p);
    }

    vector<string> outputs(probs.size());
    int solved = 0, failed = 0;

    #pragma omp parallel for schedule(dynamic, 16) reduction(+:solved,failed)
    for (int i = 0; i < (int)probs.size(); i++) {
        // First try require_zero_clk=true (guarantees halfmove_clock == 0!)
        auto [ok, sturn, seq] = solve_problem(probs[i], true, 3, 25000);
        if (!ok) tie(ok, sturn, seq) = solve_problem(probs[i], true, 2, 80000);
        // Fallback to unconstrained if no pawn/capture move can be last
        if (!ok) tie(ok, sturn, seq) = solve_problem(probs[i], false, 3, 25000);
        if (!ok) tie(ok, sturn, seq) = solve_problem(probs[i], false, 2, 100000);
        if (!ok) tie(ok, sturn, seq) = solve_problem(probs[i], false, 1, 300000);
        if (ok) {
            solved++;
            ostringstream os;
            os << probs[i].id << " OK " << sturn << " " << seq.size();
            for (auto [f, t] : seq) os << " " << sq_name(f) << sq_name(t);
            outputs[i] = os.str();
        } else {
            failed++;
            outputs[i] = to_string(probs[i].id) + " FAIL";
        }
    }

    for (const auto& line : outputs) cout << line << "\n";
    cerr << "Solved: " << solved << " / " << probs.size() << ", Failed: " << failed << "\n";
    return 0;
}
