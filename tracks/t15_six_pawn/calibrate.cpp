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

// Check if pawns in bitmask (for color c: 0=White, 1=Black) admit distinct starting files.
static inline bool origins_ok_mask(U pm, int c) {
    int cnt = 0;
    uint8_t L[9], R_[9];
    while (pm) {
        int sq = pop_lsb(pm);
        int f = sq & 7;
        int rk = sq >> 3;
        int d = c ? (6 - rk) : (rk - 1);
        if (d < 0) return false;
        int lo = f - d; if (lo < 0) lo = 0;
        int hi = f + d; if (hi > 7) hi = 7;
        // insertion sort by (hi, lo)
        int i = cnt++;
        if (cnt > 8) return false;
        while (i > 0 && (R_[i - 1] > hi || (R_[i - 1] == hi && L[i - 1] > lo))) {
            L[i] = L[i - 1];
            R_[i] = R_[i - 1];
            i--;
        }
        L[i] = (uint8_t)lo;
        R_[i] = (uint8_t)hi;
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

struct Position {
    int t = 1, n0 = 0, rights = 0, ep = -1;
    int h[18], s[18];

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

    // Reverse one ply. If first_ply is true, exclude double-step pawn moves that permit en passant defense.
    template <bool CheckOrigins, bool FirstPly, class Visitor>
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
                if constexpr (CheckOrigins) {
                    if (!f.origins_ok()) return false;
                }
                if (visit(f)) return true;
            }
            return false;
        }
        int tag = 0;
        for (int i = 2; i < n0; i++)
            if (col(h[i]) == mover && hits(h[i], s[i], s[t], o)) tag |= (1 << i);

        // Precompute Black pawn bitmask if FirstPly (mover == 0, White checking pawn)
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
                        // Exclude double step by White pawn if adjacent Black pawn can capture e.p.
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
                            if constexpr (CheckOrigins) {
                                if (f.origins_ok() && visit(f)) return true;
                            } else {
                                if (visit(f)) return true;
                            }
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
                        if constexpr (CheckOrigins) {
                            if (!f.origins_ok()) continue;
                        }
                        if (visit(f)) return true;
                    }
                    if (typ(z) == P && end / 8 == (mover ? 2 : 5) && !(o & (bit(end + back) | bit(end - back)))) {
                        f.s[n0] = end + back;
                        f.h[n0] = P + 6 * t;
                        f.ep = n0;
                        if (!f.chk(t)) {
                            if constexpr (CheckOrigins) {
                                if (f.origins_ok() && visit(f)) return true;
                            } else {
                                if (visit(f)) return true;
                            }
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
                        if constexpr (CheckOrigins) {
                            if (f.origins_ok() && visit(f)) return true;
                        } else {
                            if (visit(f)) return true;
                        }
                    }
                }
            }
        }
        return false;
    }

    template <bool CheckOrigins, bool FirstPly = false>
    bool chain(int len) const {
        if (len == 0) return true;
        return reverse<CheckOrigins, FirstPly>([&](const Position &g) {
            return g.chain<CheckOrigins, false>(len - 1);
        });
    }
};

struct SplitStats {
    uint64_t cands = 0;
    uint64_t fail1 = 0, fail2 = 0, fail3 = 0;
    uint64_t fail_orig_mate = 0, fail_orig_pre = 0;
    uint64_t pass_sep = 0;       // 5P style: chain(3) + origins_mate + origins_pre(no-ep)
    uint64_t pass_joint = 0;     // 6P style: origins_mate + chain<CheckOrigins=true, FirstPly=true>(3)
    uint64_t fail_joint_d4 = 0;  // passes pass_joint (depth 3), fails depth 4 with CheckOrigins=true
};

struct Worker {
    int total_pawns;
    int w_pawns, b_pawns;
    bool check_d4;
    int wk, bk, chkp;
    SplitStats st;

    inline void eval_board(U wp_other, U bp) {
        st.cands++;
        U wp_all = wp_other | bit(chkp);

        Position pos;
        pos.t = 1;
        pos.rights = 0;
        pos.ep = -1;
        pos.h[0] = K; pos.s[0] = wk;
        pos.h[1] = k; pos.s[1] = bk;
        pos.h[2] = P; pos.s[2] = chkp;
        int idx = 3;
        U tmp = wp_other;
        while (tmp) { pos.h[idx] = P; pos.s[idx] = pop_lsb(tmp); idx++; }
        tmp = bp;
        while (tmp) { pos.h[idx] = p; pos.s[idx] = pop_lsb(tmp); idx++; }
        pos.n0 = idx;

        // First check 5P-style breakdown (without CheckOrigins inside chain, without ep filter in chain1..3? Wait: let's test both!)
        // Actually check fast path: if checker has empty square directly behind (chkp - 8) AND origins_ok, let's see!
        // For exact breakdown on 4P and 5P, run full hierarchy.
        bool ok_orig_mate = origins_ok_mask(wp_all, 0) && origins_ok_mask(bp, 1);

        // 6P joint test: origins at mate AND 3-ply chain with CheckOrigins=true and FirstPly=true (ep excluded)
        bool ok_joint = false;
        if (ok_orig_mate) {
            ok_joint = pos.chain<true, true>(3);
            if (ok_joint) {
                st.pass_joint++;
                if (check_d4) {
                    if (!pos.chain<true, true>(4)) st.fail_joint_d4++;
                }
            }
        }

        // For 4P and 5P (total_pawns <= 5), also compute exact 5P table columns
        if (total_pawns <= 5) {
            if (!pos.chain<false, false>(1)) {
                st.fail1++;
            } else if (!pos.chain<false, false>(2)) {
                st.fail2++;
            } else if (!pos.chain<false, false>(3)) {
                st.fail3++;
            } else if (!ok_orig_mate) {
                st.fail_orig_mate++;
            } else {
                // Check pre-mate origins (at least one ply-1 retraction excluding ep-defense double step passes origins)
                bool ok_pre = pos.reverse<true, true>([&](const Position &) { return true; });
                if (!ok_pre) st.fail_orig_pre++;
                else st.pass_sep++;
            }
        }
    }

    void place_b(int remB, U availB, U wp_other, U bp) {
        if (remB == 0) {
            eval_board(wp_other, bp);
            return;
        }
        int cnt = __builtin_popcountll(availB);
        if (cnt < remB) return;
        U m = availB;
        while (cnt >= remB) {
            int sq = pop_lsb(m);
            cnt--;
            place_b(remB - 1, m, wp_other, bp | bit(sq));
        }
    }

    void place_w(int remW, int remB, U availW, U availB, U wp_other, U bp) {
        if (remW == 0) {
            place_b(remB, availB & ~wp_other, wp_other, bp);
            return;
        }
        int cnt = __builtin_popcountll(availW);
        if (cnt < remW) return;
        U m = availW;
        while (cnt >= remW) {
            int sq = pop_lsb(m);
            cnt--;
            place_w(remW - 1, remB, m, availB, wp_other | bit(sq), bp);
        }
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

        // Pick escape with minimum branching factor (MRV)
        int best_e = -1, best_opts = 99;
        U tmp = esc;
        while (tmp) {
            int e = pop_lsb(tmp);
            int opts = 0;
            if (remW > 0) opts += __builtin_popcountll(att[p][e] & PAWNS_MASK & ~banW);
            if (remB > 0 && ((PAWNS_MASK & ~banB) & bit(e))) opts++;
            if (opts == 0) return;
            if (opts < best_opts) {
                best_opts = opts;
                best_e = e;
                if (opts == 1) break;
            }
        }
        int e = best_e;
        U curBanW = banW;
        U curBanB = banB;

        if (remW > 0) {
            U wopts = att[p][e] & PAWNS_MASK & ~curBanW;
            while (wopts) {
                int sq = pop_lsb(wopts);
                U bsq = bit(sq);
                // Place White pawn on sq; ban earlier options in curBanW; sq is occupied so ban from both
                cover_esc(esc & ~att[P][sq], remW - 1, remB,
                          curBanW | bsq, curBanB | bsq, wp_other | bsq, bp);
                curBanW |= bsq;
            }
        }
        if (remB > 0 && ((PAWNS_MASK & ~curBanB) & bit(e))) {
            U be = bit(e);
            cover_esc(esc & ~be, remW, remB - 1,
                      curBanW | be, curBanB | be, wp_other, bp | be);
        }
    }
};

struct Task { int wk, bk, chkp; };

static SplitStats run_split(int w, int b, bool half_sym, bool check_d4) {
    vector<Task> tasks;
    for (int bk = 16; bk < 64; bk++) { // rank >= 2 (chess rank 3..8) so White pawn on rank 2..7 can check
        U chk_sqs = att[p][bk] & PAWNS_MASK;
        while (chk_sqs) {
            int chkp = pop_lsb(chk_sqs);
            for (int wk = 0; wk < 64; wk++) {
                if (half_sym && (wk & 7) >= 4) continue;
                if (wk == bk || wk == chkp) continue;
                if (att[K][bk] & bit(wk)) continue;
                tasks.push_back({wk, bk, chkp});
            }
        }
    }

    SplitStats total;
    #pragma omp parallel
    {
        SplitStats loc;
        #pragma omp for schedule(dynamic, 16)
        for (size_t i = 0; i < tasks.size(); i++) {
            Worker wrk;
            wrk.total_pawns = w + b;
            wrk.w_pawns = w;
            wrk.b_pawns = b;
            wrk.check_d4 = check_d4;
            wrk.wk = tasks[i].wk;
            wrk.bk = tasks[i].bk;
            wrk.chkp = tasks[i].chkp;

            U occ0 = bit(wrk.wk) | bit(wrk.bk) | bit(wrk.chkp);
            U banW = occ0 | ~PAWNS_MASK | att[p][wrk.bk]; // no second checking pawn
            U banB = occ0 | ~PAWNS_MASK | att[P][wrk.wk] | att[P][wrk.chkp]; // safe wK, no capture of chkp
            U esc = att[K][wrk.bk] & ~att[K][wrk.wk];

            wrk.cover_esc(esc, w - 1, b, banW, banB, 0, 0);

            loc.cands += wrk.st.cands;
            loc.fail1 += wrk.st.fail1;
            loc.fail2 += wrk.st.fail2;
            loc.fail3 += wrk.st.fail3;
            loc.fail_orig_mate += wrk.st.fail_orig_mate;
            loc.fail_orig_pre += wrk.st.fail_orig_pre;
            loc.pass_sep += wrk.st.pass_sep;
            loc.pass_joint += wrk.st.pass_joint;
            loc.fail_joint_d4 += wrk.st.fail_joint_d4;
        }
        #pragma omp critical
        {
            total.cands += loc.cands;
            total.fail1 += loc.fail1;
            total.fail2 += loc.fail2;
            total.fail3 += loc.fail3;
            total.fail_orig_mate += loc.fail_orig_mate;
            total.fail_orig_pre += loc.fail_orig_pre;
            total.pass_sep += loc.pass_sep;
            total.pass_joint += loc.pass_joint;
            total.fail_joint_d4 += loc.fail_joint_d4;
        }
    }
    if (half_sym) {
        total.cands *= 2;
        total.fail1 *= 2;
        total.fail2 *= 2;
        total.fail3 *= 2;
        total.fail_orig_mate *= 2;
        total.fail_orig_pre *= 2;
        total.pass_sep *= 2;
        total.pass_joint *= 2;
        total.fail_joint_d4 *= 2;
    }
    return total;
}

int main(int argc, char **argv) {
    setup_tables();
    int max_n = (argc > 1) ? atoi(argv[1]) : 6;
    bool half_sym = (argc > 2) ? atoi(argv[2]) != 0 : true;
    bool check_d4 = (argc > 3) ? atoi(argv[3]) != 0 : false;
    cout << "Threads: " << omp_get_max_threads() << " half_sym=" << half_sym << " check_d4=" << check_d4 << "\n";

    for (int n = 4; n <= max_n; n++) {
        double t0 = omp_get_wtime();
        cout << "\n=== 2K + " << n << "P ===\n";
        SplitStats sum;
        for (int w = 1; w <= n; w++) {
            int b = n - w;
            double ts = omp_get_wtime();
            SplitStats st = run_split(w, b, half_sym, check_d4);
            double te = omp_get_wtime();
            cout << w << "v" << b
                 << " cands=" << st.cands
                 << " pass_joint=" << st.pass_joint;
            if (n <= 5) {
                cout << " [f1=" << st.fail1
                     << " f2=" << st.fail2
                     << " f3=" << st.fail3
                     << " om=" << st.fail_orig_mate
                     << " op=" << st.fail_orig_pre
                     << " pass_sep=" << st.pass_sep << "]";
            }
            if (check_d4) cout << " fail_d4=" << st.fail_joint_d4;
            cout << " (" << fixed << setprecision(2) << (te - ts) << "s)\n";
            sum.cands += st.cands;
            sum.fail1 += st.fail1;
            sum.fail2 += st.fail2;
            sum.fail3 += st.fail3;
            sum.fail_orig_mate += st.fail_orig_mate;
            sum.fail_orig_pre += st.fail_orig_pre;
            sum.pass_sep += st.pass_sep;
            sum.pass_joint += st.pass_joint;
            sum.fail_joint_d4 += st.fail_joint_d4;
        }
        double t1 = omp_get_wtime();
        cout << "TOTAL " << n << "P: cands=" << sum.cands
             << " pass_joint=" << sum.pass_joint;
        if (n <= 5) {
            cout << " [f1=" << sum.fail1
                 << " f2=" << sum.fail2
                 << " f3=" << sum.fail3
                 << " om=" << sum.fail_orig_mate
                 << " op=" << sum.fail_orig_pre
                 << " pass_sep=" << sum.pass_sep << "]";
        }
        if (check_d4) cout << " fail_d4=" << sum.fail_joint_d4;
        cout << " (" << fixed << setprecision(2) << (t1 - t0) << "s)\n";
    }
    return 0;
}
