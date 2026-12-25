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

// Extra Black piece moved in Depth 2 (e.g. Bc8->sq, Qd8->sq, Ke8->d7, Ra8->c8)
// We model:
//  - bc_sq: 0=c8(58), 1=dst_bc (any square on c8-h3 diagonal if moved; direct quiet move c8<->dst_bc!)
//  - extra_b: 0=home, 1=dst_eb (if extra_b_home >= 0: Qd8->d7..d3/c8/b8/a8, or Ke8->d7, or Ra8->c8!)
//  - cap1: 0=d7(51), 1=c6(42), 2=c5(34) [if c6_pushed!]
struct State {
    uint8_t cap1;    // 0=d7, 1=c6, 2=c5
    uint8_t bc_st;   // 0=c8, 1=bc_dst
    uint8_t eb_st;   // 0=eb_home, 1=eb_dst
    uint8_t turn;    // 0=Black, 1=White
    uint8_t r[4];    // 0=H[j], 1=H[j]^1, 2=H[j]^8
    uint8_t p[7];
    uint8_t u1, u2;
    uint8_t v1, v2;

    bool operator==(const State &o) const {
        return cap1 == o.cap1 && bc_st == o.bc_st && eb_st == o.eb_st && turn == o.turn &&
               r[0] == o.r[0] && r[1] == o.r[1] && r[2] == o.r[2] && r[3] == o.r[3] &&
               p[0] == o.p[0] && p[1] == o.p[1] && p[2] == o.p[2] && p[3] == o.p[3] &&
               p[4] == o.p[4] && p[5] == o.p[5] && p[6] == o.p[6] &&
               u1 == o.u1 && u2 == o.u2 && v1 == o.v1 && v2 == o.v2;
    }
};

struct StateHash {
    size_t operator()(const State &s) const {
        uint64_t h1 = (uint64_t(s.cap1) << 62) | (uint64_t(s.bc_st) << 61) |
                      (uint64_t(s.eb_st) << 60) | (uint64_t(s.turn) << 59) |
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

struct Problem {
    int id;
    int rights_mask;
    int bc_dst;          // 58 if at c8, else square on c8-h3 diagonal
    int eb_home, eb_dst; // -1 if none; if eb_home == 56 (Ra8->c8), r[0] is replaced while eb_st==1!
    int eb_is_rook0;     // 1 if eb moves Ra8 (so r[0] must be 0 when eb_st==0, or Ra8 moved via b8->c8!)
    int c6_pushed;       // 1 if cap1 ends on c5(34) instead of c6(42)
    int npawns;
    PawnTask pawns[7];
    State start_target;
};

U ray_between(int a, int b) {
    int r1 = a / 8, f1 = a % 8, r2 = b / 8, f2 = b % 8;
    int dr = (r2 > r1) ? 1 : (r2 < r1 ? -1 : 0);
    int df = (f2 > f1) ? 1 : (f2 < f1 ? -1 : 0);
    U m = 0;
    int r = r1 + dr, f = f1 + df;
    while (r != r2 || f != f2) {
        m |= bit(r * 8 + f);
        r += dr; f += df;
    }
    return m;
}

// Find ANY single path from remove(h2) (either starting turn 0 or 1!) to prob.start_target!
tuple<bool, int, vector<pair<int, int>>> solve_remove_h2(const Problem &prob, int weight, int max_expansions) {
    U base_occ = bit(2) | bit(3) | bit(4) | bit(5) | bit(59) | bit(60) | bit(61);
    if (prob.eb_home >= 0 && !prob.eb_is_rook0) base_occ &= ~bit(prob.eb_home);
    U home_pawns = 0x00ff00000000ff00ULL;
    home_pawns &= ~(bit(51) | bit(15)); // d7 is cap1, h2 is ALREADY REMOVED!
    for (int i = 0; i < prob.npawns; i++) home_pawns &= ~bit(prob.pawns[i].home);
    base_occ |= home_pawns;

    U bc_ray = (prob.bc_dst != 58) ? ray_between(58, prob.bc_dst) : 0;
    U eb_ray = (prob.eb_home >= 0) ? ray_between(prob.eb_home, prob.eb_dst) : 0;

    auto get_occ = [&](const State &s) -> U {
        U occ = base_occ;
        occ |= bit(s.bc_st ? prob.bc_dst : 58);
        if (prob.eb_home >= 0 && !prob.eb_is_rook0) {
            occ |= bit(s.eb_st ? prob.eb_dst : prob.eb_home);
        }
        int c1sq = (s.cap1 == 0) ? 51 : (s.cap1 == 1 ? 42 : 34);
        occ |= bit(c1sq);
        for (int j = 0; j < 4; j++) {
            if (prob.eb_is_rook0 && j == 0 && s.eb_st == 1) {
                occ |= bit(prob.eb_dst);
            } else {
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
        if (ep == 15) return true; // h2 is ALREADY REMOVED!
        for (int i = 0; i < prob.npawns; i++) {
            if (prob.pawns[i].home == ep) return (s.p[i] > 0);
        }
        return false;
    };

    auto is_goal = [&](const State &s) -> bool {
        if (s.cap1 != 0 || s.bc_st != 0 || s.eb_st != 0) return false;
        if (s.u1 != 57 || s.u2 != 62 || s.v1 != 1 || s.v2 != 6) return false;
        for (int j = 0; j < 4; j++) if (s.r[j] != 0) return false;
        for (int i = 0; i < prob.npawns; i++) if (s.p[i] != 0) return false;
        return true;
    };

    auto heuristic = [&](const State &s) -> int {
        int h = s.cap1 + s.bc_st + s.eb_st;
        for (int j = 0; j < 4; j++) if (s.r[j] != 0) h++;
        for (int i = 0; i < prob.npawns; i++) if (s.p[i] != 0) h++;
        int du = min(kdist[s.u1][57] + kdist[s.u2][62], kdist[s.u1][62] + kdist[s.u2][57]);
        int dv = (s.cap1 == 0)
            ? min(kdist[s.v1][1] + kdist[s.v2][6], kdist[s.v1][6] + kdist[s.v2][1])
            : min(kdist[s.v1][1] + kdist[42][6], kdist[s.v1][6] + kdist[42][1]);
        return h + du + dv;
    };

    vector<State> nodes;
    vector<int> parent_idx;
    vector<pair<int, int>> forward_move;
    vector<int> g_cost;
    unordered_map<State, int, StateHash> visited;
    visited.reserve(16384);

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
            return {true, (int)cur.turn, seq};
        }
        expansions++;
        U occ = get_occ(cur);
        int mover = 1 - cur.turn;
        int bk_sq = (prob.eb_home == 60 && cur.eb_st == 1) ? prob.eb_dst : 60;

        auto push_prev = [&](State nxt, int fm_from, int fm_to) {
            if ((kattack[4] & (bit(nxt.u1) | bit(nxt.u2))) != 0) return;
            int nbk = (prob.eb_home == 60 && nxt.eb_st == 1) ? prob.eb_dst : 60;
            U w_kn = bit(nxt.v1) | (nxt.cap1 == 0 ? bit(nxt.v2) : 0);
            if ((kattack[nbk] & w_kn) != 0) return;
            // Check Black queen on d3/d4/d5/d6/d7 never checks White king e1: d3..d7 don't attack e1!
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

        // 1. Reverse cap1 (c6->c5 or d7xc6): MUST return Bc8 and eb home before putting d7 pawn back!
        if (mover == 0) {
            if (cur.cap1 == 2 && !(occ & bit(42))) {
                State nxt = cur; nxt.cap1 = 1;
                push_prev(nxt, 42, 34);
            } else if (cur.cap1 == 1 && cur.bc_st == 0 && cur.eb_st == 0 && !(occ & bit(51))) {
                State nxt = cur; nxt.cap1 = 0;
                uint8_t a = cur.v1, b = 42; if (a > b) swap(a, b);
                nxt.v1 = a; nxt.v2 = b;
                push_prev(nxt, 51, 42);
            }
        }

        // 2. Reverse Bc8 (58 <-> bc_dst): return eb home before putting Bc8 back on c8!
        if (mover == 0 && prob.bc_dst != 58) {
            if (cur.bc_st == 1 && cur.eb_st == 0 && !(occ & bit(58)) && !(occ & bc_ray)) {
                State nxt = cur; nxt.bc_st = 0;
                push_prev(nxt, 58, prob.bc_dst);
            } else if (cur.bc_st == 0 && !(occ & bit(prob.bc_dst)) && !(occ & bc_ray)) {
                State nxt = cur; nxt.bc_st = 1;
                push_prev(nxt, prob.bc_dst, 58);
            }
        }

        // 3. Reverse extra Black piece (Qd8, Ke8, or Ra8->c8)
        if (mover == 0 && prob.eb_home >= 0) {
            if (prob.eb_is_rook0) {
                // Ra8(56) or Rb8(57) <-> c8(58)
                if (cur.eb_st == 1) {
                    if (!(occ & bit(57))) { State nxt = cur; nxt.eb_st = 0; nxt.r[0] = 1; push_prev(nxt, 57, prob.eb_dst); }
                    if (!(occ & bit(56)) && !(occ & bit(57))) { State nxt = cur; nxt.eb_st = 0; nxt.r[0] = 0; push_prev(nxt, 56, prob.eb_dst); }
                }
            } else {
                if (cur.eb_st == 1 && !(occ & bit(prob.eb_home)) && !(occ & eb_ray)) {
                    State nxt = cur; nxt.eb_st = 0;
                    push_prev(nxt, prob.eb_home, prob.eb_dst);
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
            if (prob.eb_is_rook0 && j == 0 && cur.eb_st == 1) continue;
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
    return {false, -1, {}};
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
        cin >> p.rights_mask >> p.bc_dst >> p.eb_home >> p.eb_dst >> p.eb_is_rook0 >> p.c6_pushed
            >> turn >> r0 >> r1 >> r2 >> r3 >> u1 >> u2 >> v1 >> np;
        p.npawns = np;
        assert(np <= 7);
        State s{};
        s.cap1 = p.c6_pushed ? 2 : 1;
        s.bc_st = (p.bc_dst != 58) ? 1 : 0;
        s.eb_st = (p.eb_home >= 0) ? 1 : 0;
        s.turn = turn;
        s.r[0] = r0; s.r[1] = r1; s.r[2] = r2; s.r[3] = r3;
        s.u1 = u1; s.u2 = u2; s.v1 = v1; s.v2 = 64;
        for (int i = 0; i < np; i++) {
            cin >> p.pawns[i].color >> p.pawns[i].home >> p.pawns[i].mid >> p.pawns[i].dst;
            s.p[i] = (p.pawns[i].mid >= 0) ? 2 : 1;
        }
        p.start_target = s;
        probs.push_back(std::move(p));
    }

    vector<string> outputs(probs.size());
    int ok_cnt = 0, fail_cnt = 0;

    #pragma omp parallel for schedule(dynamic, 16) reduction(+:ok_cnt,fail_cnt)
    for (int i = 0; i < (int)probs.size(); i++) {
        auto [ok, init_t, seq] = solve_remove_h2(probs[i], 3, 12000);
        if (!ok) tie(ok, init_t, seq) = solve_remove_h2(probs[i], 2, 30000);
        if (ok) {
            ok_cnt++;
            ostringstream os;
            os << probs[i].id << " OK " << init_t << " " << seq.size();
            for (auto [f, t] : seq) os << " " << sq_name(f) << sq_name(t);
            outputs[i] = os.str();
        } else {
            fail_cnt++;
            outputs[i] = to_string(probs[i].id) + " FAIL";
        }
    }
    for (const auto &line : outputs) cout << line << "\n";
    cerr << "remove(h2) solver: ok=" << ok_cnt << " fail=" << fail_cnt << "\n";
    return 0;
}
