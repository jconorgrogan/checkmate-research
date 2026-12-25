#ifdef NDEBUG
#error keep assertions
#endif
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;
using B = uint64_t;
B bit(int i) { return 1ULL << i; }
int pop(B &z) { int i = __builtin_ctzll(z); z &= z - 1; return i; }

B jump[64];
string sqn(int s) { return string(1, 'a' + s % 8) + char('1' + s / 8); }

B slide_diag(int sq, B occ, B allowed) {
    B att = 0; int r = sq / 8, f = sq % 8;
    const int dr[4] = {1, 1, -1, -1}, df[4] = {1, -1, 1, -1};
    for (int d = 0; d < 4; d++) {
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

struct Stats { int max_d = 0; long long unr = 0; string sample; };

// Exhaustive 1-Bishop Arena Retraction for all 5 single-push bishop geometries:
//   White Bc1: b3 (d=17, door=b2), d3 (d=19, door=d2)  [l_tag=2 => Ke1,Rh1 reserved; Ra1 unreserved]
//   White Bf1: e3 (d=20, door=e2), g3 (d=22, door=g2)  [l_tag=1 => Ke1,Ra1 reserved; Rh1 unreserved]
//   Black Bf8: g6 (d=46, door=g7)                      [u_tag=1 => Ke8,Ra8 reserved; Rh8 unreserved]
// In ALL 5 cases:
//   - Bishop-side king is 100% RESERVED (cannot move!), so no checking-square knight transit through d3/f3/d6/f6!
//   - Bishop-side wing rook is unreserved (caged behind rank-3/6 pawn wall), so mover_has_other_rook=TRUE (Wait: ALSO check FALSE!).
//   - Include rank-2/7 corner-pawn vacated squares (a2, h2, a7, h7, f2, f7) when those pawns stepped,
//     AND filter knight squares to EXACT statically reachable knight squares from the arena ranks 3..6!
Stats solve_bishop(const vector<int> &sqs, B allowed_bb, int mover_turn, int b_home_slot, bool mover_has_wait) {
    int N = (int)sqs.size();
    int ix[64]; fill(ix, ix + 64, -1);
    for (int i = 0; i < N; i++) ix[sqs[i]] = i;

    B adj[44] = {}, ok_raw[2] = {};
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) if (jump[sqs[i]] & bit(sqs[j])) adj[i] |= bit(j);
        if (!(jump[sqs[i]] & bit(4))) ok_raw[0] |= bit(i);
        if (!(jump[sqs[i]] & bit(60))) ok_raw[1] |= bit(i);
    }

    // Exact static knight reachability from the open arena (ranks 3..6, sqs 16..47) in ok_raw[t]!
    // Since Ke1/Ke8 is reserved (for the bishop side; for opponent, check if opponent king is fixed or d1!),
    // wait: for maximum soundness, only filter out squares with ZERO knight path from ranks 3..6 in ok_raw[t]
    // (remember: for b3/d3/e3/g3, Ke1 is reserved so Black knight NEVER transits d3/f3; for g6, Ke8 is reserved so White knight NEVER transits d6/f6!).
    B ok[2] = {0, 0};
    for (int t : {0, 1}) {
        queue<int> kq;
        for (int i = 0; i < N; i++) {
            if ((ok_raw[t] & bit(i)) && sqs[i] >= 16 && sqs[i] < 48) {
                ok[t] |= bit(i); kq.push(i);
            }
        }
        while (!kq.empty()) {
            int u = kq.front(); kq.pop();
            B nbs = adj[u] & ok_raw[t] & ~ok[t];
            while (nbs) { int v = pop(nbs); ok[t] |= bit(v); kq.push(v); }
        }
    }

    // Exact static bishop reachability from b_home_slot!
    B b_reach = bit(sqs[b_home_slot]);
    {
        queue<int> bq; bq.push(sqs[b_home_slot]);
        while (!bq.empty()) {
            int u = bq.front(); bq.pop();
            B nbs = slide_diag(u, 0, allowed_bb) & ~b_reach;
            while (nbs) { int v = pop(nbs); b_reach |= bit(v); bq.push(v); }
        }
        // Exclude squares where bishop checks opponent king!
        //Wait: check if bishop on allowed_bb can attack opponent king (e8=60 for White bishop, e1=4 for Black bishop)!
        // We compute attacks against full board (pawns on rank 2/7 protect e1/e8 EXCEPT if f7-f6 or f2-f3 opened h5-e8 / h4-e1!).
        int opp_k = (mover_turn == 1) ? 60 : 4;
        for (int i = 0; i < N; i++) {
            if (!(b_reach & bit(sqs[i]))) continue;
            // Does bishop at sqs[i] check opp_k with ONLY pawns blocking? (pawns = ~allowed_bb on ranks 2..7!)
            // Actually opp_k is outside allowed_bb, so check ray from opp_k into allowed_bb!
            int kr = opp_k / 8, kf = opp_k % 8, sr = sqs[i] / 8, sf = sqs[i] % 8;
            if (abs(kr - sr) == abs(kf - sf)) {
                int dr = (sr > kr ? 1 : -1), df = (sf > kf ? 1 : -1);
                bool clear = true;
                for (int r = kr + dr, f = kf + df; r != sr; r += dr, f += df) {
                    if (!(allowed_bb & bit(r * 8 + f))) { clear = false; break; }
                }
                if (clear) b_reach &= ~bit(sqs[i]);
            }
        }
    }

    vector<int> p_slots;
    int p_to_idx[44]; fill(p_to_idx, p_to_idx + 44, -1);
    for (int i = 0; i < N; i++) if (b_reach & bit(sqs[i])) {
        p_to_idx[i] = (int)p_slots.size();
        p_slots.push_back(i);
    }
    int NP = (int)p_slots.size();

    // Only keep knight slots in ok[0] / ok[1] (huge speedup + exact!)
    vector<int> usqs, vsqs;
    int u_ix[44], v_ix[44]; fill(u_ix, u_ix + 44, -1); fill(v_ix, v_ix + 44, -1);
    for (int i = 0; i < N; i++) {
        if (ok[0] & bit(i)) { u_ix[i] = (int)usqs.size(); usqs.push_back(i); }
        if (ok[1] & bit(i)) { v_ix[i] = (int)vsqs.size(); vsqs.push_back(i); }
    }
    int NU1 = (int)usqs.size(), NV1 = (int)vsqs.size();
    int n_u[3], u_a[3][900], u_b[3][900], uid[44][44]; B umask[3][900];
    int n_v[3], v_a[3][900], v_b[3][900], vid[44][44]; B vmask[3][900];
    n_u[0] = 1; umask[0][0] = 0;
    n_u[1] = NU1; for (int i = 0; i < NU1; i++) { u_a[1][i] = usqs[i]; umask[1][i] = bit(usqs[i]); }
    int c = 0;
    for (int i = 0; i < NU1; i++) for (int j = i + 1; j < NU1; j++) {
        u_a[2][c] = usqs[i]; u_b[2][c] = usqs[j]; uid[usqs[i]][usqs[j]] = uid[usqs[j]][usqs[i]] = c;
        umask[2][c++] = bit(usqs[i]) | bit(usqs[j]);
    }
    n_u[2] = c;
    n_v[0] = 1; vmask[0][0] = 0;
    n_v[1] = NV1; for (int i = 0; i < NV1; i++) { v_a[1][i] = vsqs[i]; vmask[1][i] = bit(vsqs[i]); }
    c = 0;
    for (int i = 0; i < NV1; i++) for (int j = i + 1; j < NV1; j++) {
        v_a[2][c] = vsqs[i]; v_b[2][c] = vsqs[j]; vid[vsqs[i]][vsqs[j]] = vid[vsqs[j]][vsqs[i]] = c;
        vmask[2][c++] = bit(vsqs[i]) | bit(vsqs[j]);
    }
    n_v[2] = c;

    Stats st;
    for (int kb = 0; kb <= 2; kb++) for (int kw = 0; kw <= 2; kw++) {
        int NU = n_u[kb], NV = n_v[kw];
        int k_mover = (mover_turn == 0) ? kb : kw;
        bool allow_mover_ext_wait = (k_mover < 2) || mover_has_wait;
        size_t TOT = (size_t)2 * NP * NU * NV;
        auto enc = [&](int t, int pi, int u, int v) -> size_t { return ((size_t)(t * NP + pi) * NU + u) * NV + v; };
        vector<uint8_t> dist(TOT, 255);
        vector<size_t> q; q.reserve(TOT / 2);

        int home_pi = p_to_idx[b_home_slot];
        assert(home_pi >= 0);
        for (int t : {0, 1})
            for (int u = 0; u < NU; u++) {
                if (umask[kb][u] & bit(b_home_slot)) continue;
                for (int v = 0; v < NV; v++) {
                    if (vmask[kw][v] & (bit(b_home_slot) | umask[kb][u])) continue;
                    size_t k = enc(t, home_pi, u, v); dist[k] = 0; q.push_back(k);
                }
            }

        for (size_t qi = 0; qi < q.size(); qi++) {
            size_t k = q[qi]; int d = dist[k]; st.max_d = max(st.max_d, d);
            int v = (int)(k % NV), rem1 = (int)(k / NV), u = rem1 % NU, rem2 = rem1 / NU, pi = rem2 % NP, t = rem2 / NP;
            int ps = p_slots[pi];
            B occ = bit(ps) | umask[kb][u] | vmask[kw][v];

            if (t != mover_turn || allow_mover_ext_wait) {
                size_t nk = enc(1 - t, pi, u, v);
                if (dist[nk] == 255) { dist[nk] = d + 1; q.push_back(nk); }
            }
            if (t == mover_turn) {
                B occ_bb = 0, ks = umask[kb][u] | vmask[kw][v];
                while (ks) occ_bb |= bit(sqs[pop(ks)]);
                B pdst = slide_diag(sqs[ps], occ_bb, allowed_bb) & b_reach;
                while (pdst) {
                    int ns = ix[pop(pdst)];
                    size_t nk = enc(1 - t, p_to_idx[ns], u, v);
                    if (dist[nk] == 255) { dist[nk] = d + 1; q.push_back(nk); }
                }
            }
            if (t == 0) {
                if (kb == 1) {
                    B ds = adj[u_a[1][u]] & ok[0] & ~occ;
                    while (ds) { size_t nk = enc(1, pi, u_ix[pop(ds)], v); if (dist[nk] == 255) { dist[nk] = d + 1; q.push_back(nk); } }
                } else if (kb == 2) {
                    for (int x : {u_a[2][u], u_b[2][u]}) {
                        int oth = x ^ u_a[2][u] ^ u_b[2][u]; B ds = adj[x] & ok[0] & ~occ;
                        while (ds) { size_t nk = enc(1, pi, uid[oth][pop(ds)], v); if (dist[nk] == 255) { dist[nk] = d + 1; q.push_back(nk); } }
                    }
                }
            } else {
                if (kw == 1) {
                    B ds = adj[v_a[1][v]] & ok[1] & ~occ;
                    while (ds) { size_t nk = enc(0, pi, u, v_ix[pop(ds)]); if (dist[nk] == 255) { dist[nk] = d + 1; q.push_back(nk); } }
                } else if (kw == 2) {
                    for (int x : {v_a[2][v], v_b[2][v]}) {
                        int oth = x ^ v_a[2][v] ^ v_b[2][v]; B ds = adj[x] & ok[1] & ~occ;
                        while (ds) { size_t nk = enc(0, pi, u, vid[oth][pop(ds)]); if (dist[nk] == 255) { dist[nk] = d + 1; q.push_back(nk); } }
                    }
                }
            }
        }

        for (int t : {0, 1})
            for (int pi = 0; pi < NP; pi++) {
                int ps = p_slots[pi]; if (ps == b_home_slot) continue;
                for (int u = 0; u < NU; u++) {
                    if (umask[kb][u] & bit(ps)) continue;
                    for (int v = 0; v < NV; v++) {
                        if (vmask[kw][v] & (bit(ps) | umask[kb][u])) continue;
                        if (dist[enc(t, pi, u, v)] == 255) {
                            st.unr++;
                            if (st.sample.empty()) {
                                ostringstream os;
                                os << "kb=" << kb << " kw=" << kw << " t=" << t << " B=" << sqn(sqs[ps]);
                                if (kb >= 1) os << " u1=" << sqn(sqs[u_a[kb][u]]);
                                if (kb == 2) os << " u2=" << sqn(sqs[u_b[kb][u]]);
                                if (kw >= 1) os << " v1=" << sqn(sqs[v_a[kw][v]]);
                                if (kw == 2) os << " v2=" << sqn(sqs[v_b[kw][v]]);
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
        for (int j = 0; j < 64; j++)
            if (abs(i / 8 - j / 8) * abs(i % 8 - j % 8) == 2) jump[i] |= bit(j);

    struct BCase { int d, bsq, door, turn; const char *name; };
    BCase bcases[5] = {
        {17, 2, 9, 1, "b3(Bc1)"},
        {19, 2, 11, 1, "d3(Bc1)"},
        {20, 5, 12, 1, "e3(Bf1)"},
        {22, 5, 14, 1, "g3(Bf1)"},
        {46, 61, 54, 0, "g6(Bf8)"},
    };
    for (bool mw : {false, true}) {
        int gmax = 0; long long gunr = 0; string samp;
        #pragma omp parallel for num_threads(10) schedule(dynamic, 1)
        for (int cfg = 0; cfg < 5 * 64; cfg++) {
            int bi = cfg % 5, pm = cfg / 5; BCase bc = bcases[bi];
            B pawns = bit(bc.d);
            vector<int> sqs = {bc.bsq, bc.door}; B allowed = bit(bc.bsq) | bit(bc.door);
            if (pm & 1) { pawns |= bit(40); sqs.push_back(48); allowed |= bit(48); }
            if (pm & 2) { pawns |= bit(47); sqs.push_back(55); allowed |= bit(55); }
            if (pm & 4) { pawns |= bit(16); sqs.push_back(8);  allowed |= bit(8);  }
            if (pm & 8) { pawns |= bit(23); sqs.push_back(15); allowed |= bit(15); }
            if (pm & 16) { pawns |= bit(45); sqs.push_back(53); allowed |= bit(53); }
            if (pm & 32) { pawns |= bit(21); sqs.push_back(13); allowed |= bit(13); }
            for (int s = 16; s < 48; s++) if (!(pawns & bit(s))) { sqs.push_back(s); allowed |= bit(s); }
            auto st = solve_bishop(sqs, allowed, bc.turn, 0, mw);
            #pragma omp critical
            { gmax = max(gmax, st.max_d); gunr += st.unr; if (samp.empty() && !st.sample.empty()) samp = string(bc.name) + " pm=" + to_string(pm) + " " + st.sample; }
        }
        cout << "THEOREM R4 (15 SINGLE-PUSH BISHOP GROUPS, 320 CONFIGS, mover_wait=" << (mw ? "TRUE" : "FALSE")
             << "): MAX_RETRACT=" << gmax << " | UNREACHED=" << gunr
             << (samp.empty() ? "" : (" sample=" + samp)) << "\n" << flush;
        if (gunr == 0) break;
    }
}
