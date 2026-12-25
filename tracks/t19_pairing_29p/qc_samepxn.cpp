// Module 3E: Q + C + displaced pawn on Y takes a knight on Z (8 diagonals: b6xa5/c5, g6xf5/h5, b3xa4/c4, g3xf4/h4).
// Seeded directly from Checkmate-30's proven erasure/qxp.cpp (every state after Qd1 + XxY without corner knight is paired!):
// Take a paired 3-knight state in qxp.cpp (no knight on corner C, X empty, d_J != 4, turn 1-A),
// play one quiet move of 1-A moving its knight to Z (so turn becomes A), then play Y x Z!
// Since Y is now vacant, the 2-knight BFS freely moves an A-knight into C via Y!
#ifdef NDEBUG
#error Enable assertions
#endif
#include <bits/stdc++.h>
using namespace std;
using B = uint64_t;
static inline B bit(int i) { return 1ULL << i; }
static inline int pop(B &z) { int i = __builtin_ctzll(z); z &= z - 1; return i; }

int home[4] = {56, 63, 0, 7}, mult[4] = {1, 5, 25, 125};
B jump[64];
static inline int digit(int r, int j) { return (r % 625) / mult[j] % 5; }
static inline int key2(int m, int t, int a, int b) { return (((m * 2 + t) * 64 + a) * 64 + b); }

int run_diag(int J, int Z_sq) {
    int A = J / 2; // 0=Upper, 1=Lower
    int C_sq = home[J], X_sq = C_sq ^ 8, Y_sq = C_sq ^ 17;
    auto king_sq = [](int r, int col) { return col == 0 ? 60 : (4 - r / 625); };

    // Wing J digit in {0, 1, 2} => rook on C, C^1, X (displaced pawn left X and Y and now sits on Z_sq!).
    // Wait: what about edge pawns on OTHER wings? Can Z_sq collide with another edge pawn?
    // Z_sq is on rank 5 (a5=32, c5=34, f5=37, h5=39) or rank 4 (a4=24, c4=26, f4=29, h4=31).
    // Opening edge singles only reach ranks 3 & 6 (a3=16, h3=23, a6=40, h6=47) - NEVER rank 4 or 5!
    B free_sq[1250] = {};
    vector<pair<int, int>> steps[1250][2];
    for (int r = 0; r < 1250; r++) {
        if (digit(r, J) >= 3) continue;
        int kl = r / 625;
        B fixed = 0xffff00000000ffffULL;
        fixed &= ~bit(3 + kl);
        for (int j = 0; j < 4; j++) fixed &= ~(bit(home[j]) | bit(home[j] ^ 1) | bit(home[j] ^ 8));
        for (int j = 0; j < 4; j++) {
            int d = digit(r, j), h = home[j];
            int rx = (d == 4 || (j == J && d == 2)) ? (h ^ 8) : (d % 2 ? (h ^ 1) : h);
            fixed |= bit(rx);
            if (j == J) fixed |= bit(Z_sq);
            else fixed |= bit(h ^ (d < 2 ? 8 : 16));
            auto edge = [&](int nd, int dest) {
                steps[r][j / 2].emplace_back(r + (nd - d) * mult[j], dest);
            };
            if (j == J) {
                if (d == 0) { edge(1, h ^ 1); edge(2, h ^ 8); }
                if (d == 1) edge(0, h);
                if (d == 2) edge(0, h);
            } else {
                if (d < 2) edge(d + 2, h ^ 16);
                if (d == 0 || d == 2) edge(d + 1, h ^ 1);
                if (d == 1 || d == 3) edge(d - 1, h);
                if (d == 2) edge(4, h ^ 8);
                if (d == 4) edge(2, h);
            }
        }
        free_sq[r] = ~fixed;
        assert(__builtin_popcountll(free_sq[r]) == 37);
    }

    struct State { int m, t, a, b; };
    vector<uint8_t> seen(1250 * 2 * 64 * 64, 0);
    vector<State> q;
    q.reserve(1000000);
    auto mark = [&](int m, int t, int a, int b) {
        if (a > b) swap(a, b);
        int k = key2(m, t, a, b);
        if (seen[k]) return;
        assert((free_sq[m] & bit(a)) && (free_sq[m] & bit(b)) && a != b);
        assert(!(jump[king_sq(m, 1 - A)] & (bit(a) | bit(b))));
        seen[k] = 1;
        q.push_back({m, t, a, b});
    };

    // Seeds from erasure/qxp.cpp:
    // After Qd1 + X x Y (with NO knight on C_sq, X_sq empty, d_J in {0, 1}), turn is 1-A.
    // Suppose the 2 A-knights are on a, b (neither on C_sq, X_sq, Y_sq, Z_sq, safe vs king_{1-A}),
    // and the lone (1-A)-knight starts on a square w (not C_sq, X_sq, Y_sq, Z_sq, a, b; safe vs king_A)
    // one knight-jump from Z_sq (and Z_sq is safe vs king_A, which is always true since Z_sq is rank 4/5!).
    // Then (1-A) plays N_{w -> Z_sq} (legal quiet move!) and A plays Y_sq x Z_sq => lands at (r, 1-A, a, b)!
    for (int r = 0; r < 1250; r++) {
        if (digit(r, J) >= 2) continue;
        // Free squares before Y x Z = (free_sq[r] | bit(Z_sq)) & ~bit(Y_sq)
        B pre_free = (free_sq[r] | bit(Z_sq)) & ~bit(Y_sq);
        // Valid squares for the 3 knights in qxp.cpp: in pre_free, not C_sq, not X_sq
        B qxp_room = pre_free & ~bit(C_sq) & ~bit(X_sq);
        int opp_k = king_sq(r, 1 - A), own_k = king_sq(r, A);
        assert(!(jump[own_k] & bit(Z_sq))); // Z_sq on rank 4/5 never checks e8/d1/e1!
        B a_ok = qxp_room & ~bit(Z_sq) & ~jump[opp_k];
        B w_ok = jump[Z_sq] & qxp_room & ~bit(Z_sq) & ~jump[own_k];
        for (B as = a_ok; as;) {
            int a = pop(as);
            for (B bs = a_ok & ~((1ULL << (a + 1)) - 1); bs;) {
                int b = pop(bs);
                if (w_ok & ~(bit(a) | bit(b))) mark(r, 1 - A, a, b);
            }
        }
    }

    size_t nseeds = q.size();
    for (size_t qi = 0; qi < q.size(); qi++) {
        auto [m, t, a, b] = q[qi];
        if (t == A) {
            int opp_k = king_sq(m, 1 - A);
            B dest = jump[a] & free_sq[m] & ~bit(b) & ~jump[opp_k];
            while (dest) mark(m, 1 - t, pop(dest), b);
            B dest2 = jump[b] & free_sq[m] & ~bit(a) & ~jump[opp_k];
            while (dest2) mark(m, 1 - t, a, pop(dest2));
        }
        if (t == 1) {
            int vacant_lk = 3 + m / 625;
            if (vacant_lk != a && vacant_lk != b) {
                int mm = m < 625 ? m + 625 : m - 625;
                int new_lk = 4 - mm / 625;
                if (A == 1 || !(jump[new_lk] & (bit(a) | bit(b)))) mark(mm, 0, a, b);
            }
        }
        for (auto [mm, d] : steps[m][t]) if (d != a && d != b) mark(mm, 1 - t, a, b);
    }

    int64_t targets = 0, miss = 0;
    for (int m = 0; m < 1250; m++) if (digit(m, J) == 1) {
        int opp_k = king_sq(m, 1 - A);
        // Trapped knight of color A is on C_sq; other knight of color A is anywhere safe in free_sq[m] \ {C_sq, Y_sq}!
        // (Y_sq is empty right after Y x Z!)
        B others = free_sq[m] & ~bit(C_sq) & ~bit(Y_sq) & ~jump[opp_k];
        while (others) {
            int o = pop(others);
            int a = C_sq, b = o;
            if (a > b) swap(a, b);
            targets++;
            if (!seen[key2(m, 1 - A, a, b)]) {
                miss++;
                if (miss <= 20) cerr << "MISS J=" << J << " Z=" << Z_sq << " m=" << m << " o=" << o << "\n";
            }
        }
    }
    cout << "qc_samepxn J=" << J << " Z=" << Z_sq
         << " seeds=" << nseeds << " reached=" << q.size()
         << " targets=" << targets << " miss=" << miss << endl;
    return miss != 0;
}

int main() {
    for (int i = 0; i < 64; i++)
        for (int j = 0; j < 64; j++)
            if (abs(i / 8 - j / 8) * abs(i % 8 - j % 8) == 2) jump[i] |= bit(j);
    int fail = 0;
    // J=0 (a8, Y=b6=41): a5=32, c5=34
    fail |= run_diag(0, 32); fail |= run_diag(0, 34);
    // J=1 (h8, Y=g6=46): f5=37, h5=39
    fail |= run_diag(1, 37); fail |= run_diag(1, 39);
    // J=2 (a1, Y=b3=17): a4=24, c4=26
    fail |= run_diag(2, 24); fail |= run_diag(2, 26);
    // J=3 (h1, Y=g3=22): f4=29, h4=31
    fail |= run_diag(3, 29); fail |= run_diag(3, 31);
    return fail;
}
