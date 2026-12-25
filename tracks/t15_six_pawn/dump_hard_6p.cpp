#include <bits/stdc++.h>
#include <omp.h>
using namespace std;

using U = uint64_t;
static inline U bit(int s) { return 1ULL << s; }
static inline int pop_lsb(U &x) { int v = __builtin_ctzll(x); x &= x - 1; return v; }

enum { EMPTY, P, N, B, R, Q, K, p, n, b, r, q, k };
static inline int col(int z) { return z > 6; }
static inline int typ(int z) { return z > 6 ? z - 6 : z; }
static const string TYPES = ".PNBRQKpnbrqk";
static string sq_str(int s) { return string(1, char('a' + (s & 7))) + char('1' + (s >> 3)); }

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
    int cnt = 0; uint8_t L[9], R_[9];
    while (pm) {
        int sq = pop_lsb(pm); int f = sq & 7, rk = sq >> 3;
        int d = c ? (6 - rk) : (rk - 1); if (d < 0) return false;
        int lo = max(0, f - d), hi = min(7, f + d);
        int i = cnt++; if (cnt > 8) return false;
        while (i > 0 && (R_[i - 1] > hi || (R_[i - 1] == hi && L[i - 1] > lo))) {
            L[i] = L[i - 1]; R_[i] = R_[i - 1]; i--;
        }
        L[i] = (uint8_t)lo; R_[i] = (uint8_t)hi;
    }
    unsigned used = 0;
    for (int i = 0; i < cnt; i++) {
        unsigned mask = ((1u << (R_[i] + 1)) - 1u) & ~((1u << L[i]) - 1u);
        unsigned avail = mask & ~used; if (!avail) return false;
        used |= (avail & (~avail + 1u));
    }
    return true;
}
static int min_capture_cost(U pm, int c) {
    int f[8], d[8], cnt = 0;
    while (pm) { int sq = pop_lsb(pm); f[cnt] = sq & 7; d[cnt] = c ? (6 - (sq >> 3)) : ((sq >> 3) - 1); cnt++; }
    if (cnt == 0) return 0;
    int best = 99;
    function<void(int, unsigned, int)> dfs = [&](int idx, unsigned used, int cur) {
        if (cur >= best) return;
        if (idx == cnt) { best = cur; return; }
        int lo = max(0, f[idx] - d[idx]), hi = min(7, f[idx] + d[idx]);
        for (int dist = 0; dist <= d[idx]; dist++) {
            if (cur + dist >= best) break;
            int h1 = f[idx] - dist;
            if (h1 >= lo && h1 <= hi && !(used & (1u << h1))) dfs(idx + 1, used | (1u << h1), cur + dist);
            if (dist > 0) {
                int h2 = f[idx] + dist;
                if (h2 >= lo && h2 <= hi && !(used & (1u << h2))) dfs(idx + 1, used | (1u << h2), cur + dist);
            }
        }
    };
    dfs(0, 0, 0);
    return best;
}

struct Position {
    int t = 1, n0 = 0, rights = 0, ep = -1;
    int h[18], s[18];
    string fen() const {
        char bd[64]; memset(bd, 0, 64);
        for (int j = 0; j < n0; j++) bd[s[j]] = TYPES[h[j]];
        string out;
        for (int r = 7; r >= 0; r--) {
            int emp = 0;
            for (int f = 0; f < 8; f++) {
                char c = bd[r * 8 + f];
                if (!c) emp++;
                else { if (emp) { out += char('0' + emp); emp = 0; } out += c; }
            }
            if (emp) out += char('0' + emp);
            if (r) out += '/';
        }
        out += (t ? " b - - 0 1" : " w - - 0 1");
        return out;
    }
    inline U occ() const { U o = 0; for (int j = 0; j < n0; j++) o |= bit(s[j]); return o; }
    inline bool chk(int side) const {
        U o = occ();
        for (int j = 0; j < n0; j++) if (col(h[j]) != side && hits(h[j], s[j], s[side], o)) return true;
        return false;
    }
    inline bool origins_ok() const {
        U wp = 0, bp = 0;
        for (int j = 2; j < n0; j++) { if (h[j] == P) wp |= bit(s[j]); else if (h[j] == p) bp |= bit(s[j]); }
        return origins_ok_mask(wp, 0) && origins_ok_mask(bp, 1);
    }
    template <bool FirstPly, class Visitor>
    bool reverse(Visitor visit) const {
        U o = occ(); int mover = 1 - t;
        if (ep != -1) {
            int j = ep; Position f = *this; f.s[j] += mover ? 16 : -16; f.ep = -1; f.t = mover;
            return !f.chk(t) && f.origins_ok() && visit(f);
        }
        int tag = 0;
        for (int i = 2; i < n0; i++) if (col(h[i]) == mover && hits(h[i], s[i], s[t], o)) tag |= (1 << i);
        U opp_pawns = 0;
        if constexpr (FirstPly) for (int i = 2; i < n0; i++) if (h[i] == p) opp_pawns |= bit(s[i]);
        for (int j = 0; j < n0; j++) if (col(h[j]) == mover) {
            U good = ~o;
            for (unsigned bits = tag & ~(1 << j); bits; bits &= bits - 1)
                good &= lineTo[s[__builtin_ctz(bits)]][s[t]];
            if (!good && !(typ(h[j]) == P && s[j] / 8 == (mover ? 2 : 5))) continue;
            int end = s[j], piece = h[j];
            for (int pm = 0; pm <= (typ(piece) != K && typ(piece) != P && end / 8 == (mover ? 0 : 7)); pm++) {
                int z = pm ? P + 6 * mover : piece; int back = mover ? 8 : -8;
                U from = att[z][end];
                if (typ(z) == P) {
                    from = att[t * 6 + P][end] | bit(end + back);
                    if (end / 8 == (mover ? 4 : 3)) from |= bit(end + 2 * back);
                    from &= PAWNS_MASK;
                }
                from &= ~o;
                if (!(typ(piece) == P && end / 8 == (mover ? 2 : 5))) from &= good;
                while (from) {
                    int a = pop_lsb(from); if (lineTo[end][a] & o) continue;
                    if constexpr (FirstPly) {
                        if (z == P && end - a == 16) {
                            int fl = end & 7;
                            U adj = (fl > 0 ? bit(end - 1) : 0) | (fl < 7 ? bit(end + 1) : 0);
                            if (opp_pawns & adj) continue;
                        }
                    }
                    Position f = *this; f.t = mover; f.s[j] = a; f.h[j] = z;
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

struct Worker {
    int w_pawns, b_pawns, wk, bk, chkp;
    vector<string> cw14, special;
    uint64_t only_dbl = 0, only_ep = 0, only_nonN = 0;

    inline void eval_board(U wp_other, U bp) {
        U wp_all = wp_other | bit(chkp);
        if (!origins_ok_mask(wp_all, 0) || !origins_ok_mask(bp, 1)) return;
        Position pos; pos.t = 1; pos.rights = 0; pos.ep = -1;
        pos.h[0] = K; pos.s[0] = wk; pos.h[1] = k; pos.s[1] = bk; pos.h[2] = P; pos.s[2] = chkp;
        int idx = 3;
        U tmp = wp_other; while (tmp) { pos.h[idx] = P; pos.s[idx] = pop_lsb(tmp); idx++; }
        tmp = bp; while (tmp) { pos.h[idx] = p; pos.s[idx] = pop_lsb(tmp); idx++; }
        pos.n0 = idx;
        if (!pos.chain<true>(3)) return;

        if (w_pawns == 6 && min_capture_cost(wp_all, 0) == 14) {
            cw14.push_back(pos.fen());
        }

        U o = pos.occ();
        bool q1 = false, dN1 = false;
        int src = chkp - 8;
        if (src >= 8 && !(o & bit(src))) {
            Position f = pos; f.t = 0; f.s[2] = src;
            if (!f.chk(1) && f.origins_ok() && f.chain<false>(2)) q1 = true;
        }
        U diag = att[p][chkp] & PAWNS_MASK & ~o;
        while (diag && !dN1) {
            int a = pop_lsb(diag);
            Position f = pos; f.t = 0; f.s[2] = a;
            f.s[f.n0] = chkp; f.h[f.n0] = n; f.n0++;
            if (!f.chk(1) && f.origins_ok() && f.chain<false>(2)) dN1 = true;
        }
        if (!q1 && !dN1) {
            // Check what DOES work!
            bool dbl_ok = false, ep_ok = false, nonN_ok = false;
            if (chkp / 8 == 3 && !(o & (bit(chkp - 8) | bit(chkp - 16)))) {
                int fl = chkp & 7;
                U adj = (fl > 0 ? bit(chkp - 1) : 0) | (fl < 7 ? bit(chkp + 1) : 0);
                if (!(bp & adj)) {
                    Position f = pos; f.t = 0; f.s[2] = chkp - 16;
                    if (!f.chk(1) && f.origins_ok() && f.chain<false>(2)) dbl_ok = true;
                }
            }
            U d2 = att[p][chkp] & PAWNS_MASK & ~o;
            while (d2) {
                int a = pop_lsb(d2);
                for (int tk : {R, B, Q, P}) {
                    Position f = pos; f.t = 0; f.s[2] = a;
                    f.s[f.n0] = chkp; f.h[f.n0] = tk + 6; f.n0++;
                    if (!f.chk(1) && f.origins_ok() && f.chain<false>(2)) nonN_ok = true;
                }
                if (chkp / 8 == 5 && !(o & (bit(chkp - 8) | bit(chkp + 8)))) {
                    Position f = pos; f.t = 0; f.s[2] = a;
                    f.s[f.n0] = chkp - 8; f.h[f.n0] = p; f.ep = f.n0; f.n0++;
                    if (!f.chk(1) && f.origins_ok() && f.chain<false>(2)) ep_ok = true;
                }
            }
            string tag = (dbl_ok ? "DBL " : "") + string(nonN_ok ? "nonN " : "") + string(ep_ok ? "EP " : "");
            if (dbl_ok) only_dbl++;
            if (ep_ok) only_ep++;
            if (nonN_ok) only_nonN++;
            if (special.size() < 30) special.push_back(to_string(w_pawns) + "v" + to_string(b_pawns) + " [" + tag + "] " + pos.fen());
        }
    }
    void place_b(int remB, U availB, U wp_other, U bp) {
        if (remB == 0) { eval_board(wp_other, bp); return; }
        int cnt = __builtin_popcountll(availB); if (cnt < remB) return;
        U m = availB; while (cnt >= remB) { int sq = pop_lsb(m); cnt--; place_b(remB - 1, m, wp_other, bp | bit(sq)); }
    }
    void place_w(int remW, int remB, U availW, U availB, U wp_other, U bp) {
        if (remW == 0) { place_b(remB, availB & ~wp_other, wp_other, bp); return; }
        int cnt = __builtin_popcountll(availW); if (cnt < remW) return;
        U m = availW; while (cnt >= remW) { int sq = pop_lsb(m); cnt--; place_w(remW - 1, remB, m, availB, wp_other | bit(sq), bp); }
    }
    void cover_esc(U esc, int remW, int remB, U banW, U banB, U wp_other, U bp) {
        if (esc == 0) {
            place_w(remW, remB, PAWNS_MASK & ~banW & ~wp_other & ~bp, PAWNS_MASK & ~banB & ~wp_other & ~bp, wp_other, bp);
            return;
        }
        if (__builtin_popcountll(esc) > 2 * remW + remB) return;
        int best_e = -1, best_opts = 99; U tmp = esc;
        while (tmp) {
            int e = pop_lsb(tmp); int opts = 0;
            if (remW > 0) opts += __builtin_popcountll(att[p][e] & PAWNS_MASK & ~banW);
            if (remB > 0 && ((PAWNS_MASK & ~banB) & bit(e))) opts++;
            if (opts == 0) return;
            if (opts < best_opts) { best_opts = opts; best_e = e; if (opts == 1) break; }
        }
        int e = best_e; U curBanW = banW, curBanB = banB;
        if (remW > 0) {
            U wopts = att[p][e] & PAWNS_MASK & ~curBanW;
            while (wopts) { int sq = pop_lsb(wopts); U bsq = bit(sq); cover_esc(esc & ~att[P][sq], remW - 1, remB, curBanW | bsq, curBanB | bsq, wp_other | bsq, bp); curBanW |= bsq; }
        }
        if (remB > 0 && ((PAWNS_MASK & ~curBanB) & bit(e))) { U be = bit(e); cover_esc(esc & ~be, remW, remB - 1, curBanW | be, curBanB | be, wp_other, bp | be); }
    }
};

int main() {
    setup_tables();
    for (int w = 3; w <= 6; w++) {
        int b = 6 - w;
        vector<array<int, 3>> tasks;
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
        vector<string> all_cw14, all_spec;
        uint64_t dbl = 0, ep = 0, nonN = 0;
        #pragma omp parallel
        {
            vector<string> lcw, lsp;
            uint64_t ld = 0, le = 0, ln = 0;
            #pragma omp for schedule(dynamic, 16)
            for (size_t i = 0; i < tasks.size(); i++) {
                Worker wrk; wrk.w_pawns = w; wrk.b_pawns = b;
                wrk.wk = tasks[i][0]; wrk.bk = tasks[i][1]; wrk.chkp = tasks[i][2];
                U occ0 = bit(wrk.wk) | bit(wrk.bk) | bit(wrk.chkp);
                U banW = occ0 | ~PAWNS_MASK | att[p][wrk.bk];
                U banB = occ0 | ~PAWNS_MASK | att[P][wrk.wk] | att[P][wrk.chkp];
                U esc = att[K][wrk.bk] & ~att[K][wrk.wk];
                wrk.cover_esc(esc, w - 1, b, banW, banB, 0, 0);
                ld += wrk.only_dbl; le += wrk.only_ep; ln += wrk.only_nonN;
                for (auto &s : wrk.cw14) lcw.push_back(s);
                for (auto &s : wrk.special) if (lsp.size() < 20) lsp.push_back(s);
            }
            #pragma omp critical
            {
                dbl += ld; ep += le; nonN += ln;
                for (auto &s : lcw) all_cw14.push_back(s);
                for (auto &s : lsp) if (all_spec.size() < 20) all_spec.push_back(s);
            }
        }
        cout << w << "v" << b << " special(pairs): dbl=" << dbl << " ep=" << ep << " nonN=" << nonN << "\n";
        for (auto &s : all_spec) cout << "  SPEC: " << s << "\n";
        if (!all_cw14.empty()) {
            cout << "  CW=14 (" << all_cw14.size() << " pairs):\n";
            for (auto &s : all_cw14) cout << "    " << s << "\n";
        }
    }
    return 0;
}
