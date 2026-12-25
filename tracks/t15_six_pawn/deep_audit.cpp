#include <bits/stdc++.h>
#include <omp.h>
using namespace std;

using U = uint64_t;
static inline U bit(int s) { return 1ULL << s; }
static inline int pop_lsb(U &x) { int v = __builtin_ctzll(x); x &= x - 1; return v; }

enum { EMPTY, P, N, B, R, Q, K, p, n, b, r, q, k };
static inline int col(int z) { return z > 6; }
static inline int typ(int z) { return z > 6 ? z - 6 : z; }

static U att[13][64], lineTo[64][64];
static constexpr U PAWNS_MASK = 0x00ffffffffffff00ULL;
static const string TYPES = ".PNBRQKpnbrqk";

static string sq_str(int s) {
    return string(1, char('a' + (s & 7))) + char('1' + (s >> 3));
}

static void setup_tables() {
    memset(att, 0, sizeof(att));
    memset(lineTo, 0, sizeof(lineTo));
    for (int a = 0; a < 64; a++) {
        for (int d = 0; d < 64; d++) if (d != a) {
            int f = d % 8 - a % 8, h = d / 8 - a / 8;
            if (abs(f) == 1 && abs(h) == 1) att[h > 0 ? P : p][a] |= bit(d);
            if (abs(f * h) == 2) att[N][a] |= bit(d);
            if (max(abs(f), abs(h)) == 1) att[K][a] |= bit(d);
            if (f * h == 0 || abs(f) == abs(h)) {
                att[f * h ? B : R][a] |= bit(d);
                att[Q][a] |= bit(d);
                int step = (f > 0) - (f < 0) + 8 * ((h > 0) - (h < 0));
                for (int i = a + step; i != d; i += step) lineTo[a][d] |= bit(i);
            }
            for (int i = N; i <= K; i++) att[i + 6][a] = att[i][a];
        }
    }
}

static inline bool hits(int piece, int s, int t, U occ) {
    return (att[piece][s] & bit(t)) && !(lineTo[s][t] & occ);
}

static inline int castle_rights(int wk, int bk, int piece, int sq) {
    if (piece == R && wk == 4) return sq == 0 ? 1 : (sq == 7 ? 2 : 0);
    if (piece == r && bk == 60) return sq == 56 ? 4 : (sq == 63 ? 8 : 0);
    return 0;
}

static inline bool origins_ok_mask(U pm, int c) {
    int cnt = 0;
    uint8_t L[9], R_[9];
    while (pm) {
        int sq = pop_lsb(pm);
        int f = sq & 7, rk = sq >> 3;
        int d = c ? (6 - rk) : (rk - 1);
        if (d < 0) return false;
        int lo = max(0, f - d), hi = min(7, f + d);
        int i = cnt++;
        if (cnt > 8) return false;
        while (i > 0 && (R_[i - 1] > hi || (R_[i - 1] == hi && L[i - 1] > lo))) {
            L[i] = L[i - 1]; R_[i] = R_[i - 1]; i--;
        }
        L[i] = (uint8_t)lo; R_[i] = (uint8_t)hi;
    }
    unsigned used = 0;
    for (int i = 0; i < cnt; i++) {
        unsigned mask = ((1u << (R_[i] + 1)) - 1u) & ~((1u << L[i]) - 1u);
        unsigned avail = mask & ~used;
        if (!avail) return false;
        used |= (avail & (~avail + 1u));
    }
    return true;
}

// Exact minimum capture cost for pawns in pm (color c) using distinct home files within [f-d, f+d].
// Returns 99 if impossible.
static int min_capture_cost(U pm, int c) {
    int f[8], d[8], cnt = 0;
    while (pm) {
        int sq = pop_lsb(pm);
        if (cnt >= 8) return 99;
        f[cnt] = sq & 7;
        int rk = sq >> 3;
        d[cnt] = c ? (6 - rk) : (rk - 1);
        if (d[cnt] < 0) return 99;
        cnt++;
    }
    if (cnt == 0) return 0;
    // Fast lower bound: each pawn on same file stacks; only run DP if needed or always (cnt <= 8, DP is tiny!)
    // Actually bitmask DP over cnt pawns assigning home files 0..7? Or just recursion with pruning!
    int best = 99;
    function<void(int, unsigned, int)> dfs = [&](int idx, unsigned used, int cur) {
        if (cur >= best) return;
        if (idx == cnt) { best = cur; return; }
        int lo = max(0, f[idx] - d[idx]), hi = min(7, f[idx] + d[idx]);
        // Try closer files first for fast bound
        for (int dist = 0; dist <= d[idx]; dist++) {
            if (cur + dist >= best) break;
            int h1 = f[idx] - dist;
            if (h1 >= lo && h1 <= hi && !(used & (1u << h1))) {
                dfs(idx + 1, used | (1u << h1), cur + dist);
            }
            if (dist > 0) {
                int h2 = f[idx] + dist;
                if (h2 >= lo && h2 <= hi && !(used & (1u << h2))) {
                    dfs(idx + 1, used | (1u << h2), cur + dist);
                }
            }
        }
    };
    dfs(0, 0, 0);
    return best;
}

struct Position {
    int t = 1, n0 = 0, rights = 0, ep = -1;
    int h[20], s[20];

    string show() const {
        string z;
        for (int j = 0; j < n0; j++) {
            if (j) z += ' ';
            z += TYPES[h[j]] + sq_str(s[j]);
        }
        return z;
    }

    inline U occ() const {
        U o = 0;
        for (int j = 0; j < n0; j++) o |= bit(s[j]);
        return o;
    }
    inline bool chk(int side) const {
        U o = occ();
        for (int j = 0; j < n0; j++)
            if (col(h[j]) != side && hits(h[j], s[j], s[side], o)) return true;
        return false;
    }
    inline bool locked(int j) const {
        if (j < 2) return rights & (3 << (2 * j));
        return rights & castle_rights(s[0], s[1], h[j], s[j]);
    }
    inline bool origins_ok() const {
        U wp = 0, bp = 0;
        for (int j = 2; j < n0; j++) {
            if (h[j] == P) wp |= bit(s[j]);
            else if (h[j] == p) bp |= bit(s[j]);
        }
        return origins_ok_mask(wp, 0) && origins_ok_mask(bp, 1);
    }
    inline bool budget_ok() const {
        U wp = 0, bp = 0;
        int nW = 1, nB = 1; // kings
        for (int j = 2; j < n0; j++) {
            if (col(h[j]) == 0) { nW++; if (h[j] == P) wp |= bit(s[j]); }
            else { nB++; if (h[j] == p) bp |= bit(s[j]); }
        }
        if (nW > 16 || nB > 16) return false;
        if (!origins_ok_mask(wp, 0) || !origins_ok_mask(bp, 1)) return false;
        int cW = min_capture_cost(wp, 0);
        if (cW > 16 - nB) return false;
        int cB = min_capture_cost(bp, 1);
        if (cB > 16 - nW) return false;
        return true;
    }

    template <bool CheckOrigins, bool CheckBudget, bool FirstPly, class Visitor>
    bool reverse(Visitor visit) const {
        U o = occ();
        int mover = 1 - t;
        if (ep != -1) {
            int j = ep;
            Position f = *this;
            f.s[j] += mover ? 16 : -16;
            f.ep = -1;
            f.t = mover;
            if (!f.chk(t)) {
                if constexpr (CheckBudget) { if (!f.budget_ok()) return false; }
                else if constexpr (CheckOrigins) { if (!f.origins_ok()) return false; }
                if (visit(f)) return true;
            }
            return false;
        }
        int tag = 0;
        for (int i = 2; i < n0; i++)
            if (col(h[i]) == mover && hits(h[i], s[i], s[t], o)) tag |= (1 << i);

        U opp_pawns = 0;
        if constexpr (FirstPly) {
            for (int i = 2; i < n0; i++) if (h[i] == p) opp_pawns |= bit(s[i]);
        }

        for (int j = 0; j < n0; j++) if (col(h[j]) == mover && !locked(j)) {
            U good = ~o;
            for (unsigned bits = tag & ~(1 << j); bits; bits &= bits - 1) {
                int l = __builtin_ctz(bits);
                good &= lineTo[s[l]][s[t]];
            }
            if (!good && !(typ(h[j]) == P && s[j] / 8 == (mover ? 2 : 5))) continue;
            int end = s[j], piece = h[j];
            for (int pm = 0; pm <= (typ(piece) != K && typ(piece) != P && end / 8 == (mover ? 0 : 7)); pm++) {
                int z = pm ? P + 6 * mover : piece;
                int back = mover ? 8 : -8;
                U from = att[z][end];
                if (typ(z) == P) {
                    from = att[t * 6 + P][end] | bit(end + back);
                    if (end / 8 == (mover ? 4 : 3)) from |= bit(end + 2 * back);
                    from &= PAWNS_MASK;
                }
                from &= ~o;
                if (!(typ(piece) == P && end / 8 == (mover ? 2 : 5))) from &= good;
                while (from) {
                    int a = pop_lsb(from);
                    if (lineTo[end][a] & o) continue;
                    if constexpr (FirstPly) {
                        if (z == P && end - a == 16) {
                            int fl = end & 7;
                            U adj = 0;
                            if (fl > 0) adj |= bit(end - 1);
                            if (fl < 7) adj |= bit(end + 1);
                            if (opp_pawns & adj) continue;
                        }
                    }
                    Position f = *this;
                    f.t = mover;
                    f.s[j] = a;
                    f.h[j] = z;
                    if (typ(z) != P || a % 8 == end % 8) {
                        if (!f.chk(t)) {
                            bool ok = true;
                            if constexpr (CheckBudget) ok = f.budget_ok();
                            else if constexpr (CheckOrigins) ok = f.origins_ok();
                            if (ok && visit(f)) return true;
                        }
                        if (typ(z) == P) continue;
                    }
                    f.s[n0] = end;
                    f.n0 = n0 + 1;
                    static const int takes[5] = { N, R, B, Q, P };
                    for (int take : takes) {
                        if (take == P && !(bit(end) & PAWNS_MASK)) continue;
                        f.h[n0] = take + 6 * t;
                        if (f.chk(t)) break;
                        bool ok = true;
                        if constexpr (CheckBudget) ok = f.budget_ok();
                        else if constexpr (CheckOrigins) ok = f.origins_ok();
                        if (!ok) continue;
                        if (visit(f)) return true;
                    }
                    if (typ(z) == P && end / 8 == (mover ? 2 : 5) && !(o & (bit(end + back) | bit(end - back)))) {
                        f.s[n0] = end + back;
                        f.h[n0] = P + 6 * t;
                        f.ep = n0;
                        if (!f.chk(t)) {
                            bool ok = true;
                            if constexpr (CheckBudget) ok = f.budget_ok();
                            else if constexpr (CheckOrigins) ok = f.origins_ok();
                            if (ok && visit(f)) return true;
                        }
                    }
                }
            }
        }
        int base = mover ? 56 : 0;
        if (!locked(mover) && (s[mover] == base + 2 || s[mover] == base + 6)) {
            bool ks = (s[mover] == base + 6);
            int mid = base + (ks ? 5 : 3);
            int home = base + (ks ? 7 : 0);
            if (!(o & (bit(home) | bit(base + 4) | (ks ? U(0) : bit(base + 1))))) {
                for (int j = 2; j < n0; j++) if (h[j] == R + mover * 6 && s[j] == mid) {
                    Position f = *this;
                    f.t = mover;
                    f.s[j] = home;
                    f.s[mover] = mid;
                    if (f.chk(mover)) continue;
                    f.s[mover] = base + 4;
                    f.rights |= castle_rights(f.s[0], f.s[1], f.h[j], home);
                    if (!f.chk(mover) && !f.chk(t)) {
                        bool ok = true;
                        if constexpr (CheckBudget) ok = f.budget_ok();
                        else if constexpr (CheckOrigins) ok = f.origins_ok();
                        if (ok && visit(f)) return true;
                    }
                }
            }
        }
        return false;
    }

    template <bool CheckOrigins, bool CheckBudget, bool FirstPly = false>
    bool chain(int len) const {
        if (len == 0) return true;
        return reverse<CheckOrigins, CheckBudget, FirstPly>([&](const Position &g) {
            return g.chain<CheckOrigins, CheckBudget, false>(len - 1);
        });
    }
};

struct Stats {
    uint64_t cands = 0;
    uint64_t f1 = 0, f2 = 0, f3 = 0, om = 0, op = 0, pass_sep = 0;
    uint64_t pass_joint3 = 0;
    uint64_t fail_budget3 = 0;
    uint64_t fail_d4 = 0, fail_d5 = 0, fail_d6 = 0;
    uint64_t max_cost_w = 0, max_cost_b = 0;
    vector<string> samples_budget, samples_d4, samples_d5, samples_d6, samples_joint_diff;
};

struct Worker {
    int w_pawns, b_pawns;
    int wk, bk, chkp;
    Stats st;

    inline void eval_board(U wp_other, U bp) {
        st.cands++;
        U wp_all = wp_other | bit(chkp);

        Position pos;
        pos.t = 1; pos.rights = 0; pos.ep = -1;
        pos.h[0] = K; pos.s[0] = wk;
        pos.h[1] = k; pos.s[1] = bk;
        pos.h[2] = P; pos.s[2] = chkp;
        int idx = 3;
        U tmp = wp_other;
        while (tmp) { pos.h[idx] = P; pos.s[idx] = pop_lsb(tmp); idx++; }
        tmp = bp;
        while (tmp) { pos.h[idx] = p; pos.s[idx] = pop_lsb(tmp); idx++; }
        pos.n0 = idx;

        bool ok_om = origins_ok_mask(wp_all, 0) && origins_ok_mask(bp, 1);

        // Compute exact separate breakdown (like Five-Pawn-Proof)
        bool ok_sep = false;
        if (!pos.chain<false, false, false>(1)) {
            st.f1++;
        } else if (!pos.chain<false, false, false>(2)) {
            st.f2++;
        } else if (!pos.chain<false, false, false>(3)) {
            st.f3++;
        } else if (!ok_om) {
            st.om++;
        } else {
            bool ok_pre = pos.reverse<true, false, true>([&](const Position &) { return true; });
            if (!ok_pre) st.op++;
            else { st.pass_sep++; ok_sep = true; }
        }

        // Joint 3-ply + origins test
        bool ok_j3 = false;
        if (ok_om) {
            ok_j3 = pos.chain<true, false, true>(3);
        }
        if (ok_sep && !ok_j3) {
            if (st.samples_joint_diff.size() < 20) st.samples_joint_diff.push_back(pos.show());
        }
        if (ok_j3) {
            st.pass_joint3++;
            // Check exact capture budget in 3 plies!
            if (!pos.budget_ok() || !pos.chain<true, true, true>(3)) {
                st.fail_budget3++;
                if (st.samples_budget.size() < 20) st.samples_budget.push_back(pos.show());
            }
            // Check depth 4, 5, 6!
            if (!pos.chain<true, false, true>(4)) {
                st.fail_d4++;
                if (st.samples_d4.size() < 20) st.samples_d4.push_back(pos.show());
            } else if (!pos.chain<true, false, true>(5)) {
                st.fail_d5++;
                if (st.samples_d5.size() < 20) st.samples_d5.push_back(pos.show());
            } else if (!pos.chain<true, false, true>(6)) {
                st.fail_d6++;
                if (st.samples_d6.size() < 20) st.samples_d6.push_back(pos.show());
            }
        }
    }

    void place_b(int remB, U availB, U wp_other, U bp) {
        if (remB == 0) { eval_board(wp_other, bp); return; }
        int cnt = __builtin_popcountll(availB);
        if (cnt < remB) return;
        U m = availB;
        while (cnt >= remB) { int sq = pop_lsb(m); cnt--; place_b(remB - 1, m, wp_other, bp | bit(sq)); }
    }
    void place_w(int remW, int remB, U availW, U availB, U wp_other, U bp) {
        if (remW == 0) { place_b(remB, availB & ~wp_other, wp_other, bp); return; }
        int cnt = __builtin_popcountll(availW);
        if (cnt < remW) return;
        U m = availW;
        while (cnt >= remW) { int sq = pop_lsb(m); cnt--; place_w(remW - 1, remB, m, availB, wp_other | bit(sq), bp); }
    }
    void cover_esc(U esc, int remW, int remB, U banW, U banB, U wp_other, U bp) {
        if (esc == 0) {
            U availW = PAWNS_MASK & ~banW & ~wp_other & ~bp;
            U availB = PAWNS_MASK & ~banB & ~wp_other & ~bp;
            place_w(remW, remB, availW, availB, wp_other, bp);
            return;
        }
        int need = __builtin_popcountll(esc);
        if (need > 2 * remW + remB) return;
        int best_e = -1, best_opts = 99;
        U tmp = esc;
        while (tmp) {
            int e = pop_lsb(tmp);
            int opts = 0;
            if (remW > 0) opts += __builtin_popcountll(att[p][e] & PAWNS_MASK & ~banW);
            if (remB > 0 && ((PAWNS_MASK & ~banB) & bit(e))) opts++;
            if (opts == 0) return;
            if (opts < best_opts) { best_opts = opts; best_e = e; if (opts == 1) break; }
        }
        int e = best_e;
        U curBanW = banW, curBanB = banB;
        if (remW > 0) {
            U wopts = att[p][e] & PAWNS_MASK & ~curBanW;
            while (wopts) {
                int sq = pop_lsb(wopts);
                U bsq = bit(sq);
                cover_esc(esc & ~att[P][sq], remW - 1, remB, curBanW | bsq, curBanB | bsq, wp_other | bsq, bp);
                curBanW |= bsq;
            }
        }
        if (remB > 0 && ((PAWNS_MASK & ~curBanB) & bit(e))) {
            U be = bit(e);
            cover_esc(esc & ~be, remW, remB - 1, curBanW | be, curBanB | be, wp_other, bp | be);
        }
    }
};

struct Task { int wk, bk, chkp; };

int main() {
    setup_tables();
    cout << "Deep Audit of 2K + 6P (half_sym=1, threads=" << omp_get_max_threads() << ")\n";
    Stats grand;
    for (int w = 1; w <= 6; w++) {
        int b = 6 - w;
        vector<Task> tasks;
        for (int bk = 16; bk < 64; bk++) {
            U chk_sqs = att[p][bk] & PAWNS_MASK;
            while (chk_sqs) {
                int chkp = pop_lsb(chk_sqs);
                for (int wk = 0; wk < 64; wk++) {
                    if ((wk & 7) >= 4) continue;
                    if (wk == bk || wk == chkp) continue;
                    if (att[K][bk] & bit(wk)) continue;
                    tasks.push_back({wk, bk, chkp});
                }
            }
        }
        double t0 = omp_get_wtime();
        Stats tot;
        #pragma omp parallel
        {
            Stats loc;
            #pragma omp for schedule(dynamic, 16)
            for (size_t i = 0; i < tasks.size(); i++) {
                Worker wrk;
                wrk.w_pawns = w; wrk.b_pawns = b;
                wrk.wk = tasks[i].wk; wrk.bk = tasks[i].bk; wrk.chkp = tasks[i].chkp;
                U occ0 = bit(wrk.wk) | bit(wrk.bk) | bit(wrk.chkp);
                U banW = occ0 | ~PAWNS_MASK | att[p][wrk.bk];
                U banB = occ0 | ~PAWNS_MASK | att[P][wrk.wk] | att[P][wrk.chkp];
                U esc = att[K][wrk.bk] & ~att[K][wrk.wk];
                wrk.cover_esc(esc, w - 1, b, banW, banB, 0, 0);
                loc.cands += wrk.st.cands;
                loc.f1 += wrk.st.f1; loc.f2 += wrk.st.f2; loc.f3 += wrk.st.f3;
                loc.om += wrk.st.om; loc.op += wrk.st.op; loc.pass_sep += wrk.st.pass_sep;
                loc.pass_joint3 += wrk.st.pass_joint3;
                loc.fail_budget3 += wrk.st.fail_budget3;
                loc.fail_d4 += wrk.st.fail_d4; loc.fail_d5 += wrk.st.fail_d5; loc.fail_d6 += wrk.st.fail_d6;
                for (auto &s : wrk.st.samples_budget) if (loc.samples_budget.size() < 10) loc.samples_budget.push_back(s);
                for (auto &s : wrk.st.samples_d4) if (loc.samples_d4.size() < 10) loc.samples_d4.push_back(s);
                for (auto &s : wrk.st.samples_d5) if (loc.samples_d5.size() < 10) loc.samples_d5.push_back(s);
                for (auto &s : wrk.st.samples_d6) if (loc.samples_d6.size() < 10) loc.samples_d6.push_back(s);
                for (auto &s : wrk.st.samples_joint_diff) if (loc.samples_joint_diff.size() < 10) loc.samples_joint_diff.push_back(s);
            }
            #pragma omp critical
            {
                tot.cands += loc.cands;
                tot.f1 += loc.f1; tot.f2 += loc.f2; tot.f3 += loc.f3;
                tot.om += loc.om; tot.op += loc.op; tot.pass_sep += loc.pass_sep;
                tot.pass_joint3 += loc.pass_joint3;
                tot.fail_budget3 += loc.fail_budget3;
                tot.fail_d4 += loc.fail_d4; tot.fail_d5 += loc.fail_d5; tot.fail_d6 += loc.fail_d6;
                for (auto &s : loc.samples_budget) if (tot.samples_budget.size() < 10) tot.samples_budget.push_back(s);
                for (auto &s : loc.samples_d4) if (tot.samples_d4.size() < 10) tot.samples_d4.push_back(s);
                for (auto &s : loc.samples_d5) if (tot.samples_d5.size() < 10) tot.samples_d5.push_back(s);
                for (auto &s : loc.samples_d6) if (tot.samples_d6.size() < 10) tot.samples_d6.push_back(s);
                for (auto &s : loc.samples_joint_diff) if (tot.samples_joint_diff.size() < 10) tot.samples_joint_diff.push_back(s);
            }
        }
        double t1 = omp_get_wtime();
        auto dbl = [](uint64_t x) { return x * 2; };
        cout << w << "v" << b
             << " cands=" << dbl(tot.cands)
             << " f1=" << dbl(tot.f1)
             << " f2=" << dbl(tot.f2)
             << " f3=" << dbl(tot.f3)
             << " om=" << dbl(tot.om)
             << " op=" << dbl(tot.op)
             << " pass_sep=" << dbl(tot.pass_sep)
             << " pass_j3=" << dbl(tot.pass_joint3)
             << " sep-j3=" << (int64_t)(dbl(tot.pass_sep) - dbl(tot.pass_joint3))
             << " fail_bud3=" << dbl(tot.fail_budget3)
             << " fail_d4=" << dbl(tot.fail_d4)
             << " fail_d5=" << dbl(tot.fail_d5)
             << " fail_d6=" << dbl(tot.fail_d6)
             << " (" << fixed << setprecision(2) << (t1 - t0) << "s)\n";
        for (auto &s : tot.samples_joint_diff) cout << "  [sep_not_j3] " << s << "\n";
        for (auto &s : tot.samples_budget) cout << "  [fail_bud3]  " << s << "\n";
        for (auto &s : tot.samples_d4) cout << "  [fail_d4]    " << s << "\n";
        for (auto &s : tot.samples_d5) cout << "  [fail_d5]    " << s << "\n";
        for (auto &s : tot.samples_d6) cout << "  [fail_d6]    " << s << "\n";
        cout << flush;

        grand.cands += tot.cands;
        grand.f1 += tot.f1; grand.f2 += tot.f2; grand.f3 += tot.f3;
        grand.om += tot.om; grand.op += tot.op; grand.pass_sep += tot.pass_sep;
        grand.pass_joint3 += tot.pass_joint3;
        grand.fail_budget3 += tot.fail_budget3;
        grand.fail_d4 += tot.fail_d4; grand.fail_d5 += tot.fail_d5; grand.fail_d6 += tot.fail_d6;
    }
    auto dbl = [](uint64_t x) { return x * 2; };
    cout << "\nGRAND TOTAL 6P:"
         << " cands=" << dbl(grand.cands)
         << " f1=" << dbl(grand.f1)
         << " f2=" << dbl(grand.f2)
         << " f3=" << dbl(grand.f3)
         << " om=" << dbl(grand.om)
         << " op=" << dbl(grand.op)
         << " pass_sep=" << dbl(grand.pass_sep)
         << " pass_j3=" << dbl(grand.pass_joint3)
         << " sep-j3=" << (int64_t)(dbl(grand.pass_sep) - dbl(grand.pass_joint3))
         << " fail_bud3=" << dbl(grand.fail_budget3)
         << " fail_d4=" << dbl(grand.fail_d4)
         << " fail_d5=" << dbl(grand.fail_d5)
         << " fail_d6=" << dbl(grand.fail_d6) << "\n";
    return 0;
}
