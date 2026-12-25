// Module 5E: Q + Q + C + displaced pawn on Y takes knight on Z (J=0: a5/c5, J=1: f5/h5; Lower by J).
// Seeded from our newly proven qq_qxp (zero non-corner misses!).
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
    int C_sq = home[J], X_sq = C_sq ^ 8, Y_sq = C_sq ^ 17;
    auto king_sq = [](int r, int col) {
        int ks = r / 625;
        return col == 0 ? (60 - ((ks >> 1) & 1)) : (4 - (ks & 1));
    };

    B free_sq[2500] = {};
    vector<pair<int, int>> steps[2500][2];
    for (int r = 0; r < 2500; r++) {
        if (digit(r, J) >= 3) continue;
        int ks = r / 625, kl = ks & 1, ku = (ks >> 1) & 1;
        B fixed = 0xffff00000000ffffULL;
        fixed &= ~(bit(3 + kl) | bit(59 + ku));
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
        assert(__builtin_popcountll(free_sq[r]) == 38);
    }

    struct State { int m, t, a, b; };
    vector<uint8_t> seen(2500 * 2 * 64 * 64, 0);
    vector<State> q;
    q.reserve(2000000);
    auto mark = [&](int m, int t, int a, int b) {
        if (a > b) swap(a, b);
        int k = key2(m, t, a, b);
        if (seen[k]) return;
        assert((free_sq[m] & bit(a)) && (free_sq[m] & bit(b)) && a != b);
        assert(!(jump[king_sq(m, 1)] & (bit(a) | bit(b))));
        seen[k] = 1;
        q.push_back({m, t, a, b});
    };

    for (int r = 0; r < 2500; r++) {
        if (digit(r, J) >= 2) continue;
        B pre_free = (free_sq[r] | bit(Z_sq)) & ~bit(Y_sq);
        B qxp_room = pre_free & ~bit(C_sq) & ~bit(X_sq);
        int lk = king_sq(r, 1), uk = king_sq(r, 0);
        assert(!(jump[uk] & bit(Z_sq)));
        B a_ok = qxp_room & ~bit(Z_sq) & ~jump[lk];
        B w_ok = jump[Z_sq] & qxp_room & ~bit(Z_sq) & ~jump[uk];
        for (B as = a_ok; as;) {
            int a = pop(as);
            for (B bs = a_ok & ~((1ULL << (a + 1)) - 1); bs;) {
                int b = pop(bs);
                if (w_ok & ~(bit(a) | bit(b))) mark(r, 1, a, b);
            }
        }
    }

    size_t nseeds = q.size();
    for (size_t qi = 0; qi < q.size(); qi++) {
        auto [m, t, a, b] = q[qi];
        if (t == 0) {
            int lk = king_sq(m, 1);
            B dest = jump[a] & free_sq[m] & ~bit(b) & ~jump[lk];
            while (dest) mark(m, 1, pop(dest), b);
            B dest2 = jump[b] & free_sq[m] & ~bit(a) & ~jump[lk];
            while (dest2) mark(m, 1, a, pop(dest2));
            int ku = (m / 625) >> 1;
            int vacant_uk = 59 + ku;
            if (vacant_uk != a && vacant_uk != b) {
                int mm = (((m / 625) ^ 2) * 625) + (m % 625);
                mark(mm, 1, a, b);
            }
        } else {
            int kl = (m / 625) & 1;
            int vacant_lk = 3 + kl;
            if (vacant_lk != a && vacant_lk != b) {
                int mm = (((m / 625) ^ 1) * 625) + (m % 625);
                int new_lk = king_sq(mm, 1);
                if (!(jump[new_lk] & (bit(a) | bit(b)))) mark(mm, 0, a, b);
            }
        }
        for (auto [mm, d] : steps[m][t]) if (d != a && d != b) mark(mm, 1 - t, a, b);
    }

    int64_t targets = 0, miss = 0;
    for (int m = 0; m < 2500; m++) if (digit(m, J) == 1) {
        int lk = king_sq(m, 1);
        B others = free_sq[m] & ~bit(C_sq) & ~bit(Y_sq) & ~jump[lk];
        while (others) {
            int o = pop(others);
            int a = C_sq, b = o;
            if (a > b) swap(a, b);
            targets++;
            if (!seen[key2(m, 1, a, b)]) {
                miss++;
                if (miss <= 20) cerr << "MISS J=" << J << " Z=" << Z_sq << " m=" << m << " o=" << o << "\n";
            }
        }
    }
    cout << "qqc_samepxn J=" << J << " Z=" << Z_sq
         << " seeds=" << nseeds << " reached=" << q.size()
         << " targets=" << targets << " miss=" << miss << endl;
    return miss != 0;
}

int main() {
    for (int i = 0; i < 64; i++)
        for (int j = 0; j < 64; j++)
            if (abs(i / 8 - j / 8) * abs(i % 8 - j % 8) == 2) jump[i] |= bit(j);
    int fail = 0;
    fail |= run_diag(0, 32); fail |= run_diag(0, 34);
    fail |= run_diag(1, 37); fail |= run_diag(1, 39);
    return fail;
}
