#ifdef NDEBUG
#error keep assertions
#endif
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;
using B = uint64_t;
inline B bit(int i) { return 1ULL << i; }
inline int pop(B &z) { int i = __builtin_ctzll(z); z &= z - 1; return i; }

B jump[64], king_att[64];
string sqn(int s) { return string(1, 'a' + s % 8) + char('1' + s / 8); }

// =========================================================================
// PROBE 1: audit_t1_s5_zero36_complete.cpp `oth == 36` phantom 2-ply bug
//          + check whether ANY UNREACHED state in Q10/Q20 has 2-ply check escape into !good!
// =========================================================================
namespace Probe1 {
constexpr int N = 37, K = 666, W = 11;
int a[K], b[K], id[N][N], H[] = {56, 63, 0, 7}, P[] = {1, 5, 25, 125};
B pm[K];
inline int dig(int r, int j) { return r / P[j] % 5; }
struct Row {
    B z[W] = {};
    void set(int x) { z[x / 64] |= bit(x % 64); }
    bool has(int x) const { return (z[x / 64] & bit(x % 64)) != 0; }
    void add(const Row &o) { for (int i = 0; i < W; i++) z[i] |= o.z[i]; }
    void cut(const Row &o) { for (int i = 0; i < W; i++) z[i] &= ~o.z[i]; }
    void keep(const Row &o) { for (int i = 0; i < W; i++) z[i] &= o.z[i]; }
};
Row touch[N];
struct Frame {
    int raw = 0, mask = 0, sq[N], ix[64], rook = 0, king_other = -1;
    B safe[2] = {}, adj[N] = {};
    vector<pair<int, int>> undo_same[2], undo_pawn[2];
    Row full[2], live[K], good[2][K];
};

void run() {
    int n = 0;
    for (int i = 0; i < N; i++) for (int j = i + 1; j < N; j++) {
        a[n] = i; b[n] = j; pm[n] = bit(i) | bit(j); touch[i].set(n); touch[j].set(n); id[i][j] = id[j][i] = n++;
    }
    string P31 = "/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality";
    string ql_path = P31 + "/Checkmate-Four-Diagonals/Checkmate-Three-Steps/Checkmate-30-Proof/Checkmate-Layers/Checkmate-31-Proof/queen-left.txt";
    vector<pair<string, int>> Q4 = {{"Q10",32},{"Q10",37},{"Q20",37},{"Q20",39}};
    long long sum_sa35 = 0, sum_true = 0, sum_phantom = 0, sum_unr_2ply = 0, sum_unr_to_unr = 0;
    for (auto [grp, d] : Q4) {
        int tag[2] = {grp[1] - '0', grp[2] - '0'};
        int t = (d < 32), s = (t ? 8 : 48) + d % 8;
        bool split = (abs(d - s) == 16) && (s % 8 == 0 || s % 8 == 7 || (s % 8 == 5 && tag[t]));
        vector<int> idx(5000, -1); vector<Frame> F; map<int, vector<int>> groups;
        for (int m = 0; m < 5000; m++) {
            bool ok = true;
            for (int j = 0; j < 4; j++) {
                int r = dig(m, j);
                if (tag[j / 2] == j % 2 + 1 && r != 0 && r != 2) ok = false;
                if ((H[j] ^ 8) == s && r < 2) ok = false;
            }
            for (int j : {0, 1}) if (((m / 625 >> j) & 1) && (!tag[j] || s == (j ? 13 : 53))) ok = false;
            if (ok) { idx[m] = (int)F.size(); F.emplace_back(); F.back().raw = m; }
        }
        for (int j = 0; j < (int)F.size(); j++) {
            auto &f = F[j]; int m = f.raw; fill(f.ix, f.ix + 64, -1);
            auto back_same = [&](int p, int r, int x) { f.undo_same[p].emplace_back(idx[r], x); };
            auto back_pawn = [&](int p, int r, int x) { f.undo_pawn[p].emplace_back(idx[r], x); };
            for (int i = 0; i < 32; i++) f.sq[i] = 16 + i;
            f.sq[d - 16] = s; int king = m / 2500; f.sq[36] = 3 + king;
            f.king_other = idx[(m + 2500) % 5000]; back_same(1, (m + 2500) % 5000, 36);
            for (int i = 0; i < 4; i++) {
                int h = H[i], r = dig(m, i), p = i / 2, l = P[i];
                int k = ((h ^ 8) == s) ? d - 16 : (h ^ 16) - 16;
                f.sq[32 + i] = h ^ 1;
                if ((h ^ 8) != s && r >= 2) { f.mask |= 1 << i; f.sq[k] = h ^ 8; if (r < 4) back_pawn(p, m - 2 * l, k); }
                if (r == 1 || r == 3) { f.sq[32 + i] = h; f.rook |= 1 << i; }
                if (r == 4) f.sq[k] = h;
                if (tag[p] == i % 2 + 1) continue;
                if (r == 0 || r == 2) back_same(p, m + l, 32 + i);
                if (r == 1 || r == 3) back_same(p, m - l, 32 + i);
                if (r == 2) back_same(p, m + 2 * l, k);
                if (r == 4) back_same(p, m - 2 * l, k);
            }
            for (int p : {0, 1}) if ((m / 625 >> p) & 1) {
                int h = p ? 21 : 45; f.mask |= 16 << p; f.sq[h - 16] = h ^ 24; back_pawn(p, m - (625 << p), h - 16);
            }
            groups[f.mask].push_back(j);
            for (int i = 0; i < N; i++) {
                int h = f.sq[i]; f.ix[h] = i;
                for (int k = 0; k < N; k++) if (jump[h] & bit(f.sq[k])) f.adj[i] |= bit(k);
                for (int k : {0, 1}) if (!(jump[k ? 60 : 4 - king] & bit(h))) f.safe[k] |= bit(i);
            }
            for (int u = 0; u < K; u++) for (int k : {0, 1}) if (!(pm[u] & ~f.safe[k])) f.full[k].set(u);
            for (int u = 0; u < K; u++) if (f.full[0].has(u)) { f.live[u] = f.full[1]; f.live[u].cut(touch[a[u]]); f.live[u].cut(touch[b[u]]); }
        }
        B ban = bit(d - 16); if (abs(s - d) == 16) ban |= bit((s + d) / 2 - 16);
        for (int j : groups[0]) {
            auto &f = F[j];
            if ((s % 8 == 0 || s % 8 == 7) && dig(f.raw, 2 * t + (s % 8 == 7)) == 4) continue;
            for (int u = 0; u < K; u++) if (!(pm[u] & ban)) {
                Row z = f.live[u]; B w = ban; while (w) z.cut(touch[pop(w)]);
                f.good[1 - t][u] = z;
            }
        }
        for (auto &[mask, grp_idx] : groups) {
            if (mask > 0) for (int j : grp_idx) {
                auto &f = F[j];
                for (int p : {0, 1}) for (auto [jj, i] : f.undo_pawn[p])
                    for (int u = 0; u < K; u++) if (f.full[0].has(u) && !(pm[u] & bit(i))) {
                        Row r = F[jj].good[p][u]; r.cut(touch[i]); r.keep(f.live[u]); f.good[1 - p][u].add(r);
                    }
            }
            bool changed = true;
            while (changed) {
                changed = false;
                for (int j : grp_idx) {
                    auto &f = F[j];
                    for (int p : {0, 1}) for (int u = 0; u < K; u++) if (f.full[0].has(u)) {
                        auto &g = f.good[1 - p][u];
                        if (!memcmp(&g, &f.live[u], sizeof(Row))) continue;
                        Row z = g;
                        for (auto [jj, i] : f.undo_same[p]) if (!(pm[u] & bit(i))) { Row r = F[jj].good[p][u]; r.cut(touch[i]); z.add(r); }
                        if (p == 0) {
                            for (int x : {a[u], b[u]}) {
                                B ds = f.adj[x] & f.safe[0] & ~pm[u]; int oth = x ^ a[u] ^ b[u];
                                while (ds) z.add(f.good[0][id[oth][pop(ds)]]);
                            }
                        } else {
                            const auto &src_r = f.good[1][u];
                            for (int wi = 0; wi < W; wi++) {
                                B bits = src_r.z[wi];
                                while (bits) {
                                    int v = 64 * wi + pop(bits);
                                    for (int x : {a[v], b[v]}) {
                                        B ds = f.adj[x] & f.safe[1] & ~(pm[u] | pm[v]); int oth = x ^ a[v] ^ b[v];
                                        while (ds) z.set(id[oth][pop(ds)]);
                                    }
                                }
                            }
                        }
                        z.keep(f.live[u]);
                        if (memcmp(&z, &g, sizeof(Row))) { g = z; changed = true; }
                    }
                }
            }
        }
        long long c_sa35 = 0, c_true = 0, c_ph = 0, c_unr2 = 0, c_unr2unr = 0;
        bool printed = false;
        for (int j = 0; j < (int)F.size(); j++) {
            const auto &f = F[j]; int jo = f.king_other; const auto &fo = F[jo];
            for (int u = 0; u < K; u++) if (f.full[0].has(u)) {
                for (int x : {a[u], b[u]}) {
                    B ds = f.adj[x] & ~f.safe[0] & ~pm[u] & ~bit(36);
                    int oth = x ^ a[u] ^ b[u];
                    while (ds) {
                        int ns = pop(ds), nu = id[oth][ns];
                        if (!fo.full[0].has(nu)) continue;
                        bool is_phantom = (oth == 36);
                        // Reached states:
                        for (int wi = 0; wi < W; wi++) {
                            B bits = f.good[0][u].z[wi];
                            while (bits) {
                                int v = 64 * wi + pop(bits);
                                if ((pm[v] & bit(36)) || (pm[v] & bit(ns))) continue;
                                c_sa35++;
                                if (is_phantom) {
                                    c_ph++;
                                    if (!printed) {
                                        printed = true;
                                        cout << "  [PHANTOM SAMPLE] " << grp << "." << d << " raw=" << f.raw
                                             << " king=" << sqn(4 - f.raw / 2500) << "->target=" << sqn(f.sq[36])
                                             << " BlackKnights={" << sqn(f.sq[oth]) << "(ON TARGET KING SQ!), " << sqn(f.sq[x]) << "->" << sqn(f.sq[ns]) << "}"
                                             << " (Ke1xd1 is a CAPTURE, NOT quiet; fo slot36=" << sqn(fo.sq[36]) << " teleports knight!)\n";
                                    }
                                } else {
                                    c_true++;
                                    assert(fo.good[0][nu].has(v));
                                }
                            }
                        }
                        // Unreached states (!good[0][u]) — TRUE quiet 2-ply check escapes only:
                        if (!is_phantom) {
                            for (int wi = 0; wi < W; wi++) {
                                B bits = f.live[u].z[wi] & ~f.good[0][u].z[wi];
                                while (bits) {
                                    int v = 64 * wi + pop(bits);
                                    if ((pm[v] & bit(36)) || (pm[v] & bit(ns))) continue;
                                    c_unr2++;
                                    if (!fo.good[0][nu].has(v)) c_unr2unr++;
                                }
                            }
                        }
                    }
                }
            }
        }
        cout << "  PROBE1 " << grp << "." << d << ": sa35_2ply=" << c_sa35 << " true_quiet_2ply=" << c_true
             << " phantom_captures=" << c_ph << " | unr_2ply=" << c_unr2 << " unr_to_unr=" << c_unr2unr << "\n";
        sum_sa35 += c_sa35; sum_true += c_true; sum_phantom += c_ph;
        sum_unr_2ply += c_unr2; sum_unr_to_unr += c_unr2unr;
    }
    cout << "PROBE1 TOTAL: sa35=" << sum_sa35 << " true_quiet=" << sum_true << " phantom=" << sum_phantom
         << " | unr_2ply=" << sum_unr_2ply << " unr_to_unr=" << sum_unr_to_unr << "\n\n";
}
} // namespace Probe1

// =========================================================================
// Generic 1-piece dynamic-slider-ray solver for PROBES 2, 3, 4
// =========================================================================
B slide_att(int sq, B occ, B allowed, bool diag, bool ortho) {
    B att = 0; int r = sq / 8, f = sq % 8;
    const int dr[8] = {1, -1, 0, 0, 1, 1, -1, -1};
    const int df[8] = {0, 0, 1, -1, 1, -1, 1, -1};
    int s0 = ortho ? 0 : 4, s1 = diag ? 8 : 4;
    for (int d = s0; d < s1; d++) {
        for (int k = 1; k < 8; k++) {
            int nr = r + k * dr[d], nf = f + k * df[d];
            if (nr < 0 || nr >= 8 || nf < 0 || nf >= 8) break;
            int ns = nr * 8 + nf;
            if (!(allowed & bit(ns)) || (occ & bit(ns))) break;
            att |= bit(ns);
        }
    }
    return att;
}

// Returns bitmask of intermediate squares between s and target_sq if aligned along (diag/ortho) and
// NOT blocked by any fixed pawn/piece (~allowed_bb); otherwise returns ~0ULL (means NEVER checks!).
B ray_between_unblocked(int s, int target_sq, B allowed_bb, bool diag, bool ortho) {
    if (s == target_sq) return ~0ULL;
    int sr = s / 8, sf = s % 8, tr = target_sq / 8, tf = target_sq % 8;
    int dr = tr - sr, df = tf - sf;
    bool ok_dir = false;
    if (ortho && (dr == 0 || df == 0)) ok_dir = true;
    if (diag && abs(dr) == abs(df)) ok_dir = true;
    if (!ok_dir) return ~0ULL;
    int step_r = (dr > 0) - (dr < 0), step_f = (df > 0) - (df < 0);
    B between = 0;
    for (int r = sr + step_r, f = sf + step_f; r != tr || f != tf; r += step_r, f += step_f) {
        int mid = r * 8 + f;
        if (!(allowed_bb & bit(mid))) return ~0ULL; // permanently blocked by fixed pawn/piece!
        between |= bit(mid);
    }
    return between; // if 0 -> adjacent, ALWAYS checks! If >0 -> checks iff (knights_bb & between) == 0!
}

struct Stats { int max_d = 0; long long unr = 0; long long n_screened = 0; long long n_2ply = 0; string sample; };

// Exact dynamic-ray-check + pin-respecting 1-piece solver!
Stats solve_dynamic(
    const vector<int> &sqs, B allowed_bb, B base_pok_bb,
    int mover_turn, B home_slots, int ke1_sq, int ke8_sq,
    bool diag, bool ortho, bool is_king, B king_forbidden_bb,
    bool mover_has_other_rook, bool add_king_2ply
) {
    int N = (int)sqs.size();
    assert(N <= 44);
    int ix[64]; fill(ix, ix + 64, -1);
    for (int i = 0; i < N; i++) ix[sqs[i]] = i;

    int opp_k = (mover_turn == 0) ? ke1_sq : ke8_sq;
    B ray_slots[44];
    for (int i = 0; i < N; i++) {
        if (is_king) { ray_slots[i] = ~0ULL; continue; }
        B rb = ray_between_unblocked(sqs[i], opp_k, allowed_bb, diag, ortho);
        if (rb == ~0ULL) ray_slots[i] = ~0ULL;
        else {
            B sm = 0;
            while (rb) { int m = pop(rb); assert(ix[m] >= 0); sm |= bit(ix[m]); }
            ray_slots[i] = sm; // 0 = direct check (always illegal); >0 = needs >=1 knight in sm!
        }
    }

    B adj[44] = {}, ok_raw[2] = {};
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) if (jump[sqs[i]] & bit(sqs[j])) adj[i] |= bit(j);
        if (!is_king) {
            if (!(jump[sqs[i]] & bit(ke1_sq))) ok_raw[0] |= bit(i);
            if (!(jump[sqs[i]] & bit(ke8_sq))) ok_raw[1] |= bit(i);
        } else {
            ok_raw[0] |= bit(i);
            if (!(jump[sqs[i]] & bit(ke8_sq))) ok_raw[1] |= bit(i);
        }
    }
    B ok[2] = {0, 0};
    for (int t : {0, 1}) {
        queue<int> kq;
        for (int i = 0; i < N; i++) if ((ok_raw[t] & bit(i)) && sqs[i] >= 16 && sqs[i] < 48) { ok[t] |= bit(i); kq.push(i); }
        while (!kq.empty()) {
            int u = kq.front(); kq.pop();
            B nbs = adj[u] & ok_raw[t] & ~ok[t];
            while (nbs) { int v = pop(nbs); ok[t] |= bit(v); kq.push(v); }
        }
    }

    // Static piece reachability (for sliders: allow any square in base_pok_bb whose ray_slots != 0,
    // since screened squares ray_slots > 0 CAN be reached when a knight screens!)
    B static_pok = 0;
    for (int i = 0; i < N; i++) {
        if (!(base_pok_bb & bit(sqs[i]))) continue;
        if (!is_king && ray_slots[i] == 0) continue; // adjacent to opp_k -> always checks
        if (is_king && (king_forbidden_bb & bit(sqs[i]))) continue;
        static_pok |= bit(sqs[i]);
    }
    B p_reach = 0;
    {
        queue<int> pq;
        for (int i = 0; i < N; i++) if (home_slots & bit(i)) { p_reach |= bit(sqs[i]); pq.push(sqs[i]); }
        while (!pq.empty()) {
            int u = pq.front(); pq.pop();
            B nbs = is_king ? (king_att[u] & static_pok) : (slide_att(u, 0, allowed_bb, diag, ortho) & static_pok);
            nbs &= ~p_reach;
            while (nbs) { int v = pop(nbs); p_reach |= bit(v); pq.push(v); }
        }
    }
    B eff_pok = static_pok & p_reach;

    vector<int> p_slots;
    int p_to_idx[44]; fill(p_to_idx, p_to_idx + 44, -1);
    for (int i = 0; i < N; i++) if (eff_pok & bit(sqs[i])) { p_to_idx[i] = (int)p_slots.size(); p_slots.push_back(i); }
    int NP = (int)p_slots.size();

    vector<int> usqs, vsqs;
    int u_ix[44], v_ix[44]; fill(u_ix, u_ix + 44, -1); fill(v_ix, v_ix + 44, -1);
    for (int i = 0; i < N; i++) {
        if (ok[0] & bit(i)) { u_ix[i] = (int)usqs.size(); usqs.push_back(i); }
        if (ok[1] & bit(i)) { v_ix[i] = (int)vsqs.size(); vsqs.push_back(i); }
    }
    int NU1 = (int)usqs.size(), NV1 = (int)vsqs.size();
    int n_u[3], u_a[3][950], u_b[3][950], uid[44][44]; B umask[3][950];
    int n_v[3], v_a[3][950], v_b[3][950], vid[44][44]; B vmask[3][950];
    n_u[0] = 1; umask[0][0] = 0;
    n_u[1] = NU1; for (int i = 0; i < NU1; i++) { u_a[1][i] = usqs[i]; umask[1][i] = bit(usqs[i]); }
    int c = 0;
    for (int i = 0; i < NU1; i++) for (int j = i + 1; j < NU1; j++) { u_a[2][c] = usqs[i]; u_b[2][c] = usqs[j]; uid[usqs[i]][usqs[j]] = uid[usqs[j]][usqs[i]] = c; umask[2][c++] = bit(usqs[i]) | bit(usqs[j]); }
    n_u[2] = c;
    n_v[0] = 1; vmask[0][0] = 0;
    n_v[1] = NV1; for (int i = 0; i < NV1; i++) { v_a[1][i] = vsqs[i]; vmask[1][i] = bit(vsqs[i]); }
    c = 0;
    for (int i = 0; i < NV1; i++) for (int j = i + 1; j < NV1; j++) { v_a[2][c] = vsqs[i]; v_b[2][c] = vsqs[j]; vid[vsqs[i]][vsqs[j]] = vid[vsqs[j]][vsqs[i]] = c; vmask[2][c++] = bit(vsqs[i]) | bit(vsqs[j]); }
    n_v[2] = c;

    auto slider_safe = [&](int ps, B knights_mask) -> bool {
        if (is_king) return true;
        B rs = ray_slots[ps];
        if (rs == ~0ULL) return true;
        return (knights_mask & rs) != 0; // MUST have at least one knight screening the ray!
    };

    Stats st;
    for (int kb = 0; kb <= 2; kb++) for (int kw = 0; kw <= 2; kw++) {
        int NU = n_u[kb], NV = n_v[kw];
        int k_mover = (mover_turn == 0) ? kb : kw;
        bool allow_mover_ext_wait = (k_mover < 2) || mover_has_other_rook;
        size_t TOT = (size_t)2 * NP * NU * NV;
        auto enc = [&](int t, int pi, int u, int v) -> size_t { return ((size_t)(t * NP + pi) * NU + u) * NV + v; };
        vector<uint8_t> dist(TOT, 255);
        constexpr int MAXB = 40;
        vector<size_t> buck[MAXB];
        auto relax = [&](size_t k, int nd) { if (nd < dist[k]) { assert(nd < MAXB); dist[k] = (uint8_t)nd; buck[nd].push_back(k); } };
        auto king_safe = [&](int p_slot, int u) -> bool {
            if (!is_king) return true;
            int ksq = sqs[p_slot];
            if (kb == 1 && (jump[sqs[u_a[1][u]]] & bit(ksq))) return false;
            if (kb == 2 && ((jump[sqs[u_a[2][u]]] | jump[sqs[u_b[2][u]]]) & bit(ksq))) return false;
            return true;
        };

        for (int t : {0, 1})
            for (int pi = 0; pi < NP; pi++) {
                int ps = p_slots[pi]; if (!(home_slots & bit(ps))) continue;
                for (int u = 0; u < NU; u++) {
                    if ((umask[kb][u] & bit(ps)) || !king_safe(ps, u)) continue;
                    for (int v = 0; v < NV; v++) {
                        if (vmask[kw][v] & (bit(ps) | umask[kb][u])) continue;
                        if (!slider_safe(ps, umask[kb][u] | vmask[kw][v])) continue;
                        size_t k = enc(t, pi, u, v); dist[k] = 0; buck[0].push_back(k);
                    }
                }
            }

        for (int d = 0; d < MAXB; d++) {
            for (size_t qi = 0; qi < buck[d].size(); qi++) {
                size_t k = buck[d][qi]; if (dist[k] < d) continue;
                st.max_d = max(st.max_d, d);
                int v = (int)(k % NV), rem1 = (int)(k / NV), u = rem1 % NU, rem2 = rem1 / NU, pi = rem2 % NP, t = rem2 / NP;
                int ps = p_slots[pi];
                B kn = umask[kb][u] | vmask[kw][v];
                B occ = bit(ps) | kn;

                if (t != mover_turn || allow_mover_ext_wait) relax(enc(1 - t, pi, u, v), d + 1);
                if (t == mover_turn) {
                    if (is_king) {
                        B kdst = king_att[sqs[ps]] & eff_pok;
                        while (kdst) {
                            int ns = ix[pop(kdst)];
                            if ((occ & bit(ns)) || !king_safe(ns, u)) continue;
                            relax(enc(1 - t, p_to_idx[ns], u, v), d + 1);
                        }
                    } else {
                        B occ_bb = 0, ks = kn; while (ks) occ_bb |= bit(sqs[pop(ks)]);
                        B pdst = slide_att(sqs[ps], occ_bb, allowed_bb, diag, ortho) & eff_pok;
                        while (pdst) {
                            int ns = ix[pop(pdst)];
                            if (!slider_safe(ns, kn)) continue; // cannot move slider to unscreened checking square!
                            relax(enc(1 - t, p_to_idx[ns], u, v), d + 1);
                        }
                    }
                }
                if (t == 0) {
                    auto do_b = [&](int x, int oth, bool is_pair) {
                        B ds = adj[x] & ok[0] & ~occ;
                        while (ds) {
                            int ns = pop(ds);
                            int nu = is_pair ? uid[oth][ns] : u_ix[ns];
                            B kn2 = umask[kb][nu] | vmask[kw][v];
                            if (!slider_safe(ps, kn2)) continue; // pinned or discovered check!
                            if (!is_king || !(jump[sqs[ns]] & bit(sqs[ps]))) {
                                relax(enc(1, pi, nu, v), d + 1);
                            } else if (add_king_2ply) {
                                B kdst = king_att[sqs[ps]] & eff_pok;
                                B occ2 = kn2;
                                while (kdst) {
                                    int nks = ix[pop(kdst)];
                                    if ((occ2 & bit(nks)) || !king_safe(nks, nu)) continue;
                                    st.n_2ply++;
                                    relax(enc(0, p_to_idx[nks], nu, v), d + 2);
                                }
                            }
                        }
                    };
                    if (kb == 1) do_b(u_a[1][u], 0, false);
                    else if (kb == 2) { do_b(u_a[2][u], u_b[2][u], true); do_b(u_b[2][u], u_a[2][u], true); }
                } else {
                    auto do_w = [&](int x, int oth, bool is_pair) {
                        B ds = adj[x] & ok[1] & ~occ;
                        while (ds) {
                            int ns = pop(ds);
                            int nv = is_pair ? vid[oth][ns] : v_ix[ns];
                            B kn2 = umask[kb][u] | vmask[kw][nv];
                            if (!slider_safe(ps, kn2)) continue; // pinned or discovered check!
                            relax(enc(0, pi, u, nv), d + 1);
                        }
                    };
                    if (kw == 1) do_w(v_a[1][v], 0, false);
                    else if (kw == 2) { do_w(v_a[2][v], v_b[2][v], true); do_w(v_b[2][v], v_a[2][v], true); }
                }
            }
            vector<size_t>().swap(buck[d]);
        }

        for (int t : {0, 1})
            for (int pi = 0; pi < NP; pi++) {
                int ps = p_slots[pi]; if (home_slots & bit(ps)) continue;
                for (int u = 0; u < NU; u++) {
                    if ((umask[kb][u] & bit(ps)) || !king_safe(ps, u)) continue;
                    for (int v = 0; v < NV; v++) {
                        if (vmask[kw][v] & (bit(ps) | umask[kb][u])) continue;
                        B kn = umask[kb][u] | vmask[kw][v];
                        if (!slider_safe(ps, kn)) continue;
                        if (!is_king && ray_slots[ps] != ~0ULL) st.n_screened++;
                        if (dist[enc(t, pi, u, v)] == 255) {
                            st.unr++;
                            if (st.sample.empty()) {
                                ostringstream os; os << "kb=" << kb << " kw=" << kw << " t=" << t << " P=" << sqn(sqs[ps]);
                                st.sample = os.str();
                            }
                        }
                    }
                }
            }
    }
    return st;
}

int main() {
    for (int i = 0; i < 64; i++)
        for (int j = 0; j < 64; j++) {
            if (abs(i / 8 - j / 8) * abs(i % 8 - j % 8) == 2) jump[i] |= bit(j);
            if (i != j && max(abs(i / 8 - j / 8), abs(i % 8 - j % 8)) == 1) king_att[i] |= bit(j);
        }

    cout << "=== PROBE 1: Q10/Q20 2-PLY PHANTOM CAPTURES + UNREACHED 2-PLY CHECK ===\n" << flush;
    Probe1::run();

    cout << "=== PROBE 2A: R2 (Qd8, Ke1=e1, pm&32 f2-f3 stepped) WITH SCREENED {g3,h4} & PINS ===\n" << flush;
    for (bool mr : {false, true}) {
        int gmax = 0; long long gunr = 0, gscr = 0; string samp;
        #pragma omp parallel for num_threads(4) schedule(dynamic, 1)
        for (int cfg = 0; cfg < 128; cfg++) {
            int is_c5 = cfg & 1, pm = cfg >> 1;
            if (!(pm & 32)) continue; // only f2-f3 stepped has screened {g3,h4}!
            B pawns = bit(is_c5 ? 34 : 42);
            vector<int> sqs = {59, 50}; B allowed = bit(59) | bit(50);
            if (pm & 1) { pawns |= bit(40); sqs.push_back(48); allowed |= bit(48); }
            if (pm & 2) { pawns |= bit(47); sqs.push_back(55); allowed |= bit(55); }
            if (pm & 4) { pawns |= bit(16); sqs.push_back(8);  allowed |= bit(8);  }
            if (pm & 8) { pawns |= bit(23); sqs.push_back(15); allowed |= bit(15); }
            if (pm & 16) { pawns |= bit(45); sqs.push_back(53); allowed |= bit(53); }
            if (pm & 32) { pawns |= bit(21); sqs.push_back(13); allowed |= bit(13); }
            for (int s = 16; s < 48; s++) if (!(pawns & bit(s))) { sqs.push_back(s); allowed |= bit(s); }
            auto st = solve_dynamic(sqs, allowed, allowed, 0, bit(0), 4, 60, true, true, false, 0, mr, false);
            #pragma omp critical
            { gmax = max(gmax, st.max_d); gunr += st.unr; gscr += st.n_screened; if (samp.empty() && !st.sample.empty()) samp = st.sample + " cfg=" + to_string(cfg); }
        }
        cout << "  R2 SCREENED (mr=" << (mr ? "TRUE" : "FALSE") << ", Ke1=e1, 64 f2-f3 cfgs): MAX_RETRACT=" << gmax
             << " | UNREACHED=" << gunr << " | screened_states=" << gscr
             << (samp.empty() ? "" : (" sample=" + samp)) << "\n" << flush;
    }

    cout << "\n=== PROBE 2B: R4 (Bf8 pm&32 & Bf1 pm&16) WITH SCREENED {g3,h4}/{g6,h5} & PINS ===\n" << flush;
    {
        struct BCase { int d, bsq, door, turn, req_bit; const char *name; };
        BCase bcases[3] = {
            {20, 5, 12, 1, 16, "e3(Bf1,f7-f6)"},
            {22, 5, 14, 1, 16, "g3(Bf1,f7-f6)"},
            {46, 61, 54, 0, 32, "g6(Bf8,f2-f3)"}
        };
        for (auto bc : bcases) {
            int gmax = 0; long long gunr = 0, gscr = 0; string samp;
            #pragma omp parallel for num_threads(4) schedule(dynamic, 1)
            for (int pm = 0; pm < 64; pm++) {
                if (!(pm & bc.req_bit)) continue;
                B pawns = bit(bc.d);
                vector<int> sqs = {bc.bsq, bc.door}; B allowed = bit(bc.bsq) | bit(bc.door);
                if (pm & 1) { pawns |= bit(40); sqs.push_back(48); allowed |= bit(48); }
                if (pm & 2) { pawns |= bit(47); sqs.push_back(55); allowed |= bit(55); }
                if (pm & 4) { pawns |= bit(16); sqs.push_back(8);  allowed |= bit(8);  }
                if (pm & 8) { pawns |= bit(23); sqs.push_back(15); allowed |= bit(15); }
                if (pm & 16) { pawns |= bit(45); sqs.push_back(53); allowed |= bit(53); }
                if (pm & 32) { pawns |= bit(21); sqs.push_back(13); allowed |= bit(13); }
                for (int s = 16; s < 48; s++) if (!(pawns & bit(s))) { sqs.push_back(s); allowed |= bit(s); }
                int bcol = ((bc.bsq / 8) + (bc.bsq % 8)) & 1;
                B pok = 0;
                for (int s : sqs) if ((((s / 8) + (s % 8)) & 1) == bcol) pok |= bit(s);
                auto st = solve_dynamic(sqs, allowed, pok, bc.turn, bit(0), 4, 60, true, false, false, 0, true, false);
                #pragma omp critical
                { gmax = max(gmax, st.max_d); gunr += st.unr; gscr += st.n_screened; if (samp.empty() && !st.sample.empty()) samp = st.sample + " pm=" + to_string(pm); }
            }
            cout << "  R4 SCREENED " << bc.name << " (32 cfgs): MAX_RETRACT=" << gmax
                 << " | UNREACHED=" << gunr << " | screened_states=" << gscr
                 << (samp.empty() ? "" : (" sample=" + samp)) << "\n" << flush;
        }
    }

    cout << "\n=== PROBE 3: R3 (Ke1, 128 cfgs) FORBIDDING BACK-RANK-ATTACKED {a7, f7, h7} ===\n" << flush;
    for (bool two_ply : {false, true}) {
        int gmax = 0; long long gunr = 0, g2 = 0;
        int d_list[4] = {18, 26, 21, 29};
        #pragma omp parallel for num_threads(4) schedule(dynamic, 1)
        for (int cfg = 0; cfg < 128; cfg++) {
            int di = cfg & 3, pm = cfg >> 2;
            int d = d_list[di], door = (di < 2) ? 10 : 13;
            B pawns = bit(d), bpawns = 0x00ff000000000000ULL;
            vector<int> sqs = {4, 3, door}; B allowed = bit(4) | bit(3) | bit(door);
            if (pm & 1) { pawns |= bit(40); bpawns ^= bit(48) | bit(40); sqs.push_back(48); allowed |= bit(48); }
            if (pm & 2) { pawns |= bit(47); bpawns ^= bit(55) | bit(47); sqs.push_back(55); allowed |= bit(55); }
            if (pm & 4) { pawns |= bit(16); sqs.push_back(8);  allowed |= bit(8);  }
            if (pm & 8) { pawns |= bit(23); sqs.push_back(15); allowed |= bit(15); }
            if (pm & 16) { pawns |= bit(45); bpawns ^= bit(53) | bit(45); sqs.push_back(53); allowed |= bit(53); }
            B bp_att = ((bpawns & ~0x0101010101010101ULL) >> 9) | ((bpawns & ~0x8080808080808080ULL) >> 7);
            // Also forbid {a7(48), f7(53), h7(55)} attacked by Ra8/Ke8/Rh8!
            B k_forbid = bp_att | bit(48) | bit(53) | bit(55);
            for (int s = 16; s < 48; s++) if (!(pawns & bit(s))) { sqs.push_back(s); allowed |= bit(s); }
            auto st = solve_dynamic(sqs, allowed, allowed, 1, bit(0) | bit(1), 4, 60, false, false, true, k_forbid, true, two_ply);
            #pragma omp critical
            { gmax = max(gmax, st.max_d); gunr += st.unr; g2 += st.n_2ply; }
        }
        cout << "  R3 STRICT (forbid a7/f7/h7, two_ply=" << (two_ply ? "TRUE" : "FALSE") << "): MAX_RETRACT=" << gmax
             << " | UNREACHED=" << gunr << " | 2ply_bridges=" << g2 << "\n" << flush;
    }

    cout << "\n=== PROBE 4: R1 ASYMMETRIC BLACK FREE ROOK (Ra8/Rh8, mover_turn=0, Ke1=d1, Q10.39/Q20.32) ===\n" << flush;
    for (int side_h : {0, 1}) { // 0=Ra8(a5/Q20.32), 1=Rh8(h5/Q10.39)
        for (bool mr : {false, true}) {
            int gmax = 0; long long gunr = 0; string samp;
            #pragma omp parallel for num_threads(4) schedule(dynamic, 1)
            for (int pm = 0; pm < 32; pm++) { // l_tag==0 => no f2-f3 (bit 32)!
                B pawns = 0;
                int rhome = side_h ? 63 : 56, r2 = side_h ? 55 : 48, p5 = side_h ? 39 : 32;
                vector<int> sqs = {rhome, r2}; B allowed = bit(rhome) | bit(r2), pok = bit(rhome) | bit(r2);
                if (pm & 1) pawns |= bit(p5);
                if (pm & 2) { int o7 = side_h ? 48 : 55, o6 = side_h ? 40 : 47; pawns |= bit(o6); sqs.push_back(o7); allowed |= bit(o7); }
                if (pm & 4) { pawns |= bit(16); sqs.push_back(8);  allowed |= bit(8);  }
                if (pm & 8) { pawns |= bit(23); sqs.push_back(15); allowed |= bit(15); }
                if (pm & 16) { pawns |= bit(45); sqs.push_back(53); allowed |= bit(53); }
                for (int s = 16; s < 48; s++) if (!(pawns & bit(s))) { sqs.push_back(s); allowed |= bit(s); pok |= bit(s); }
                auto st = solve_dynamic(sqs, allowed, pok, 0, bit(0) | bit(1), 3, 60, false, true, false, 0, mr, false);
                #pragma omp critical
                { gmax = max(gmax, st.max_d); gunr += st.unr; if (samp.empty() && !st.sample.empty()) samp = st.sample + " pm=" + to_string(pm); }
            }
            cout << "  R1 BLACK " << (side_h ? "Rh8(Q10.39)" : "Ra8(Q20.32)") << " (Ke1=d1, vac=T, mr=" << (mr ? "TRUE" : "FALSE")
                 << "): MAX_RETRACT=" << gmax << " | UNREACHED=" << gunr
                 << (samp.empty() ? "" : (" sample=" + samp)) << "\n" << flush;
        }
    }
}
