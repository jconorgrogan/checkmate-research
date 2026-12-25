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

static int min_capture_cost(U pm, int c) {
    int f[8], d[8], cnt = 0;
    while (pm) {
        int sq = pop_lsb(pm);
        f[cnt] = sq & 7;
        int rk = sq >> 3;
        d[cnt] = c ? (6 - rk) : (rk - 1);
        cnt++;
    }
    if (cnt == 0) return 0;
    int best = 99;
    function<void(int, unsigned, int)> dfs = [&](int idx, unsigned used, int cur) {
        if (cur >= best) return;
        if (idx == cnt) { best = cur; return; }
        int lo = max(0, f[idx] - d[idx]), hi = min(7, f[idx] + d[idx]);
        for (int dist = 0; dist <= d[idx]; dist++) {
            if (cur + dist >= best) break;
            int h1 = f[idx] - dist;
            if (h1 >= lo && h1 <= hi && !(used & (1u << h1)))
                dfs(idx + 1, used | (1u << h1), cur + dist);
            if (dist > 0) {
                int h2 = f[idx] + dist;
                if (h2 >= lo && h2 <= hi && !(used & (1u << h2)))
                    dfs(idx + 1, used | (1u << h2), cur + dist);
            }
        }
    };
    dfs(0, 0, 0);
    return best;
}

// Compute minimum combined capture cost accounting for same-file passing (if a White pawn is above a Black pawn on file f,
// they cannot BOTH start on file f without at least one detouring (+2) if it has d>=2).
// Exact check: compute best assignment (hW, hB) where if any White pawn on file f with rank rW > rB of a Black pawn on file f
// has hW==f AND hB==f, add +2 (if max(dW,dB)>=2, else invalid). Actually check worst-case slack!
static inline int passing_files_count(U wp, U bp) {
    int cnt = 0;
    for (int f = 0; f < 8; f++) {
        int maxW = -1, minB = 9;
        for (int r = 1; r <= 6; r++) {
            U b_ = bit(r * 8 + f);
            if (wp & b_) maxW = max(maxW, r);
            if (bp & b_) minB = min(minB, r);
        }
        if (maxW > minB) cnt++;
    }
    return cnt;
}

struct Position {
    int t = 1, n0 = 0, rights = 0, ep = -1;
    int h[18], s[18];

    inline U occ() const { U o = 0; for (int j = 0; j < n0; j++) o |= bit(s[j]); return o; }
    inline bool chk(int side) const {
        U o = occ();
        for (int j = 0; j < n0; j++)
            if (col(h[j]) != side && hits(h[j], s[j], s[side], o)) return true;
        return false;
    }
    inline bool origins_ok() const {
        U wp = 0, bp = 0;
        for (int j = 2; j < n0; j++) {
            if (h[j] == P) wp |= bit(s[j]);
            else if (h[j] == p) bp |= bit(s[j]);
        }
        return origins_ok_mask(wp, 0) && origins_ok_mask(bp, 1);
    }

    template <bool FirstPly, class Visitor>
    bool reverse(Visitor visit) const {
        U o = occ();
        int mover = 1 - t;
        if (ep != -1) {
            int j = ep;
            Position f = *this;
            f.s[j] += mover ? 16 : -16;
            f.ep = -1; f.t = mover;
            if (!f.chk(t) && f.origins_ok() && visit(f)) return true;
            return false;
        }
        int tag = 0;
        for (int i = 2; i < n0; i++)
            if (col(h[i]) == mover && hits(h[i], s[i], s[t], o)) tag |= (1 << i);
        U opp_pawns = 0;
        if constexpr (FirstPly) for (int i = 2; i < n0; i++) if (h[i] == p) opp_pawns |= bit(s[i]);

        for (int j = 0; j < n0; j++) if (col(h[j]) == mover) {
            U good = ~o;
            for (unsigned bits = tag & ~(1 << j); bits; bits &= bits - 1)
                good &= lineTo[s[__builtin_ctz(bits)]][s[t]];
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
                            U adj = (fl > 0 ? bit(end - 1) : 0) | (fl < 7 ? bit(end + 1) : 0);
                            if (opp_pawns & adj) continue;
                        }
                    }
                    Position f = *this;
                    f.t = mover; f.s[j] = a; f.h[j] = z;
                    if (typ(z) != P || a % 8 == end % 8) {
                        if (!f.chk(t) && f.origins_ok() && visit(f)) return true;
                        if (typ(z) == P) continue;
                    }
                    f.s[n0] = end; f.n0 = n0 + 1;
                    static const int takes[5] = { N, R, B, Q, P };
                    for (int take : takes) {
                        if (take == P && !(bit(end) & PAWNS_MASK)) continue;
                        f.h[n0] = take + 6 * t;
                        if (f.chk(t)) break;
                        if (f.origins_ok() && visit(f)) return true;
                    }
                    if (typ(z) == P && end / 8 == (mover ? 2 : 5) && !(o & (bit(end + back) | bit(end - back)))) {
                        f.s[n0] = end + back; f.h[n0] = P + 6 * t; f.ep = n0;
                        if (!f.chk(t) && f.origins_ok() && visit(f)) return true;
                    }
                }
            }
        }
        return false;
    }

    template <bool FirstPly = false>
    bool chain(int len) const {
        if (len == 0) return true;
        return reverse<FirstPly>([&](const Position &g) { return g.chain<false>(len - 1); });
    }
};

struct Prof {
    uint64_t surv = 0;
    uint64_t max_cW = 0, max_cB = 0, max_slack_W = 99, max_slack_B = 99;
    uint64_t cW_gt7 = 0, cB_gt7 = 0;
    uint64_t has_quiet1 = 0;     // chkp-8 empty, origins ok, AND chain(2) from P1
    uint64_t has_diagN1 = 0;     // diagonal capture of Black knight on chkp, origins ok, AND chain(2) from P1
    uint64_t needs_ep_or_dbl = 0;// neither quiet1 nor diagN1 works!
    uint64_t quiet1_bk_moves = 0;// quiet1 AND bK has >=1 legal escape/retraction in P1 (or a Black pawn has one)
    uint64_t only_diag_nonN = 0; // diagonal capture works ONLY with non-knight (R/B/Q/P) or ep!
    uint64_t cW_hist[16] = {};
    uint64_t cB_hist[16] = {};
};

struct Worker {
    int w_pawns, b_pawns, wk, bk, chkp;
    Prof pr;

    inline void eval_board(U wp_other, U bp) {
        U wp_all = wp_other | bit(chkp);
        if (!origins_ok_mask(wp_all, 0) || !origins_ok_mask(bp, 1)) return;

        Position pos;
        pos.t = 1; pos.rights = 0; pos.ep = -1;
        pos.h[0] = K; pos.s[0] = wk;
        pos.h[1] = k; pos.s[1] = bk;
        pos.h[2] = P; pos.s[2] = chkp;
        int idx = 3;
        U tmp = wp_other; while (tmp) { pos.h[idx] = P; pos.s[idx] = pop_lsb(tmp); idx++; }
        tmp = bp; while (tmp) { pos.h[idx] = p; pos.s[idx] = pop_lsb(tmp); idx++; }
        pos.n0 = idx;

        if (!pos.chain<true>(3)) return;
        pr.surv++;

        int cW = min_capture_cost(wp_all, 0);
        int cB = min_capture_cost(bp, 1);
        if ((uint64_t)cW > pr.max_cW) pr.max_cW = cW;
        if ((uint64_t)cB > pr.max_cB) pr.max_cB = cB;
        int slW = (15 - b_pawns) - cW;
        int slB = (15 - w_pawns) - cB;
        if ((uint64_t)slW < pr.max_slack_W) pr.max_slack_W = slW;
        if ((uint64_t)slB < pr.max_slack_B) pr.max_slack_B = slB;
        if (cW > 7) pr.cW_gt7++;
        if (cB > 7) pr.cB_gt7++;
        if (cW < 16) pr.cW_hist[cW]++;
        if (cB < 16) pr.cB_hist[cB]++;

        // Classify ply-1 retraction type!
        U o = pos.occ();
        bool q1 = false, dN1 = false;
        // 1) Quiet 1-step: chkp - 8
        int src = chkp - 8;
        if (src >= 8 && !(o & bit(src))) {
            Position f = pos;
            f.t = 0; f.s[2] = src;
            if (!f.chk(1) && f.origins_ok() && f.chain<false>(2)) q1 = true;
        }
        // 2) Diagonal capture of a Black KNIGHT on chkp
        U diag = att[p][chkp] & PAWNS_MASK & ~o;
        while (diag && !dN1) {
            int a = pop_lsb(diag);
            Position f = pos;
            f.t = 0; f.s[2] = a;
            f.s[f.n0] = chkp; f.h[f.n0] = n; f.n0++;
            if (!f.chk(1) && f.origins_ok() && f.chain<false>(2)) dN1 = true;
        }
        if (q1) pr.has_quiet1++;
        if (dN1) pr.has_diagN1++;
        if (!q1 && !dN1) pr.needs_ep_or_dbl++;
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
        if (__builtin_popcountll(esc) > 2 * remW + remB) return;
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
                int sq = pop_lsb(wopts); U bsq = bit(sq);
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
    for (int w = 1; w <= 6; w++) {
        int b = 6 - w;
        vector<Task> tasks;
        for (int bk = 16; bk < 64; bk++) {
            U chk_sqs = att[p][bk] & PAWNS_MASK;
            while (chk_sqs) {
                int chkp = pop_lsb(chk_sqs);
                for (int wk = 0; wk < 64; wk++) {
                    if ((wk & 7) >= 4) continue;
                    if (wk == bk || wk == chkp || (att[K][bk] & bit(wk))) continue;
                    tasks.push_back({wk, bk, chkp});
                }
            }
        }
        Prof tot;
        #pragma omp parallel
        {
            Prof loc;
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
                loc.surv += wrk.pr.surv;
                loc.max_cW = max(loc.max_cW, wrk.pr.max_cW);
                loc.max_cB = max(loc.max_cB, wrk.pr.max_cB);
                loc.max_slack_W = min(loc.max_slack_W, wrk.pr.max_slack_W);
                loc.max_slack_B = min(loc.max_slack_B, wrk.pr.max_slack_B);
                loc.cW_gt7 += wrk.pr.cW_gt7;
                loc.cB_gt7 += wrk.pr.cB_gt7;
                loc.has_quiet1 += wrk.pr.has_quiet1;
                loc.has_diagN1 += wrk.pr.has_diagN1;
                loc.needs_ep_or_dbl += wrk.pr.needs_ep_or_dbl;
                for (int k = 0; k < 16; k++) { loc.cW_hist[k] += wrk.pr.cW_hist[k]; loc.cB_hist[k] += wrk.pr.cB_hist[k]; }
            }
            #pragma omp critical
            {
                tot.surv += loc.surv;
                tot.max_cW = max(tot.max_cW, loc.max_cW);
                tot.max_cB = max(tot.max_cB, loc.max_cB);
                tot.max_slack_W = min(tot.max_slack_W, loc.max_slack_W);
                tot.max_slack_B = min(tot.max_slack_B, loc.max_slack_B);
                tot.cW_gt7 += loc.cW_gt7;
                tot.cB_gt7 += loc.cB_gt7;
                tot.has_quiet1 += loc.has_quiet1;
                tot.has_diagN1 += loc.has_diagN1;
                tot.needs_ep_or_dbl += loc.needs_ep_or_dbl;
                for (int k = 0; k < 16; k++) { tot.cW_hist[k] += loc.cW_hist[k]; tot.cB_hist[k] += loc.cB_hist[k]; }
            }
        }
        cout << w << "v" << b << " surv=" << tot.surv * 2
             << " max_cW=" << tot.max_cW << "(minSlack=" << tot.max_slack_W << ",>7:" << tot.cW_gt7 * 2 << ")"
             << " max_cB=" << tot.max_cB << "(minSlack=" << tot.max_slack_B << ",>7:" << tot.cB_gt7 * 2 << ")"
             << " q1=" << tot.has_quiet1 * 2
             << " dN1=" << tot.has_diagN1 * 2
             << " needs_ep_or_dbl=" << tot.needs_ep_or_dbl * 2 << "\n";
        cout << "  cW_hist:";
        for (int k = 0; k <= (int)tot.max_cW; k++) cout << " " << k << ":" << tot.cW_hist[k] * 2;
        cout << "\n  cB_hist:";
        for (int k = 0; k <= (int)tot.max_cB; k++) cout << " " << k << ":" << tot.cB_hist[k] * 2;
        cout << "\n" << flush;
    }
    return 0;
}
