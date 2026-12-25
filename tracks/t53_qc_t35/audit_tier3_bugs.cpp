#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <queue>
#include <sstream>
#include <string>
#include <vector>
#include <omp.h>
using namespace std;
using B = uint64_t;
inline B bit(int i) { return 1ULL << i; }
inline int pop(B &z) { int i = __builtin_ctzll(z); z &= z - 1; return i; }

// SA-53 Cold Adversarial Audit of Tier-3 Retraction Theorems R2, R3, R4:
//   Test A (R4): Q10.46 (g6, Bf8) has l_tag == 0, so Ke1 can sit on d1 (3) — NOT tested by SA-35's prove_t3_r4_single15.cpp!
//   Test B (R2): Qd8 (c5/c6) can legally step onto vacated {a7, h7, a2, h2, f7} when those pawns stepped — OMITTED by SA-35!
//   Test C (R3): Ke1 (c3/c4/f3/f4) can legally step onto vacated {a2, h2} when a2-a3/h2-h3 stepped — OMITTED by SA-35!

B jump[64], king_att[64];
string sqn(int s) { return string(1, 'a' + s % 8) + char('1' + s / 8); }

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

struct Stats { int max_d = 0; long long unr = 0; string sample; };

// Exact copy of prove_t3_r4_single15.cpp's solve_bishop, parameterized by opp_k (e1=4 or d1=3!)
Stats solve_bishop_k(const vector<int> &sqs, B allowed_bb, int mover_turn, int b_home_slot, bool mover_has_wait, int w_king_sq) {
    int N = (int)sqs.size();
    int ix[64]; fill(ix, ix + 64, -1);
    for (int i = 0; i < N; i++) ix[sqs[i]] = i;

    B adj[48] = {}, ok_raw[2] = {};
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) if (jump[sqs[i]] & bit(sqs[j])) adj[i] |= bit(j);
        if (!(jump[sqs[i]] & bit(w_king_sq))) ok_raw[0] |= bit(i);
        if (!(jump[sqs[i]] & bit(60))) ok_raw[1] |= bit(i);
    }

    B ok[2] = {0, 0};
    for (int t : {0, 1}) {
        queue<int> kq;
        for (int i = 0; i < N; i++) {
            if ((ok_raw[t] & bit(i)) && sqs[i] >= 16 && sqs[i] < 48) { ok[t] |= bit(i); kq.push(i); }
        }
        while (!kq.empty()) {
            int u = kq.front(); kq.pop();
            B nbs = adj[u] & ok_raw[t] & ~ok[t];
            while (nbs) { int v = pop(nbs); ok[t] |= bit(v); kq.push(v); }
        }
    }

    B b_reach = bit(sqs[b_home_slot]);
    {
        queue<int> bq; bq.push(sqs[b_home_slot]);
        while (!bq.empty()) {
            int u = bq.front(); bq.pop();
            B nbs = slide_att(u, 0, allowed_bb, true, false) & ~b_reach;
            while (nbs) { int v = pop(nbs); b_reach |= bit(v); bq.push(v); }
        }
        int opp_k = (mover_turn == 1) ? 60 : w_king_sq;
        for (int i = 0; i < N; i++) {
            if (!(b_reach & bit(sqs[i]))) continue;
            int kr = opp_k / 8, kf = opp_k % 8, sr = sqs[i] / 8, sf = sqs[i] % 8;
            if (abs(kr - sr) == abs(kf - sf)) {
                int dr = (sr > kr ? 1 : -1), df = (sf > kf ? 1 : -1);
                bool clear = true;
                for (int r = kr + dr, f = kf + df; r != sr; r += dr, f += df)
                    if (!(allowed_bb & bit(r * 8 + f))) { clear = false; break; }
                if (clear) b_reach &= ~bit(sqs[i]);
            }
        }
    }

    vector<int> p_slots; int p_to_idx[48]; fill(p_to_idx, p_to_idx + 48, -1);
    for (int i = 0; i < N; i++) if (b_reach & bit(sqs[i])) { p_to_idx[i] = (int)p_slots.size(); p_slots.push_back(i); }
    int NP = (int)p_slots.size();

    vector<int> usqs, vsqs; int u_ix[48], v_ix[48]; fill(u_ix, u_ix + 48, -1); fill(v_ix, v_ix + 48, -1);
    for (int i = 0; i < N; i++) {
        if (ok[0] & bit(i)) { u_ix[i] = (int)usqs.size(); usqs.push_back(i); }
        if (ok[1] & bit(i)) { v_ix[i] = (int)vsqs.size(); vsqs.push_back(i); }
    }
    int NU1 = (int)usqs.size(), NV1 = (int)vsqs.size();
    int n_u[3], u_a[3][1000], u_b[3][1000], uid[48][48]; B umask[3][1000];
    int n_v[3], v_a[3][1000], v_b[3][1000], vid[48][48]; B vmask[3][1000];
    n_u[0] = 1; umask[0][0] = 0; n_u[1] = NU1; for (int i = 0; i < NU1; i++) { u_a[1][i] = usqs[i]; umask[1][i] = bit(usqs[i]); }
    int c = 0; for (int i = 0; i < NU1; i++) for (int j = i + 1; j < NU1; j++) { u_a[2][c] = usqs[i]; u_b[2][c] = usqs[j]; uid[usqs[i]][usqs[j]] = uid[usqs[j]][usqs[i]] = c; umask[2][c++] = bit(usqs[i]) | bit(usqs[j]); }
    n_u[2] = c;
    n_v[0] = 1; vmask[0][0] = 0; n_v[1] = NV1; for (int i = 0; i < NV1; i++) { v_a[1][i] = vsqs[i]; vmask[1][i] = bit(vsqs[i]); }
    c = 0; for (int i = 0; i < NV1; i++) for (int j = i + 1; j < NV1; j++) { v_a[2][c] = vsqs[i]; v_b[2][c] = vsqs[j]; vid[vsqs[i]][vsqs[j]] = vid[vsqs[j]][vsqs[i]] = c; vmask[2][c++] = bit(vsqs[i]) | bit(vsqs[j]); }
    n_v[2] = c;

    Stats st;
    for (int kb = 0; kb <= 2; kb++) for (int kw = 0; kw <= 2; kw++) {
        int NU = n_u[kb], NV = n_v[kw];
        int k_mover = (mover_turn == 0) ? kb : kw;
        bool allow_mover_ext_wait = (k_mover < 2) || mover_has_wait;
        size_t TOT = (size_t)2 * NP * NU * NV;
        auto enc = [&](int t, int pi, int u, int v) -> size_t { return ((size_t)(t * NP + pi) * NU + u) * NV + v; };
        vector<uint8_t> dist(TOT, 255); vector<size_t> q; q.reserve(TOT / 2);
        int home_pi = p_to_idx[b_home_slot];
        for (int t : {0, 1}) for (int u = 0; u < NU; u++) {
            if (umask[kb][u] & bit(b_home_slot)) continue;
            for (int v = 0; v < NV; v++) {
                if (vmask[kw][v] & (bit(b_home_slot) | umask[kb][u])) continue;
                size_t k = enc(t, home_pi, u, v); dist[k] = 0; q.push_back(k);
            }
        }
        for (size_t qi = 0; qi < q.size(); qi++) {
            size_t k = q[qi]; int d = dist[k]; st.max_d = max(st.max_d, d);
            int v = (int)(k % NV), rem1 = (int)(k / NV), u = rem1 % NU, rem2 = rem1 / NU, pi = rem2 % NP, t = rem2 / NP;
            int ps = p_slots[pi]; B occ = bit(ps) | umask[kb][u] | vmask[kw][v];
            if (t != mover_turn || allow_mover_ext_wait) {
                size_t nk = enc(1 - t, pi, u, v); if (dist[nk] == 255) { dist[nk] = d + 1; q.push_back(nk); }
            }
            if (t == mover_turn) {
                B occ_bb = 0, ks = umask[kb][u] | vmask[kw][v];
                while (ks) occ_bb |= bit(sqs[pop(ks)]);
                B pdst = slide_att(sqs[ps], occ_bb, allowed_bb, true, false) & b_reach;
                while (pdst) { int ns = ix[pop(pdst)]; size_t nk = enc(1 - t, p_to_idx[ns], u, v); if (dist[nk] == 255) { dist[nk] = d + 1; q.push_back(nk); } }
            }
            if (t == 0) {
                if (kb == 1) { B ds = adj[u_a[1][u]] & ok[0] & ~occ; while (ds) { size_t nk = enc(1, pi, u_ix[pop(ds)], v); if (dist[nk] == 255) { dist[nk] = d + 1; q.push_back(nk); } } }
                else if (kb == 2) { for (int x : {u_a[2][u], u_b[2][u]}) { int oth = x ^ u_a[2][u] ^ u_b[2][u]; B ds = adj[x] & ok[0] & ~occ; while (ds) { size_t nk = enc(1, pi, uid[oth][pop(ds)], v); if (dist[nk] == 255) { dist[nk] = d + 1; q.push_back(nk); } } } }
            } else {
                if (kw == 1) { B ds = adj[v_a[1][v]] & ok[1] & ~occ; while (ds) { size_t nk = enc(0, pi, u, v_ix[pop(ds)]); if (dist[nk] == 255) { dist[nk] = d + 1; q.push_back(nk); } } }
                else if (kw == 2) { for (int x : {v_a[2][v], v_b[2][v]}) { int oth = x ^ v_a[2][v] ^ v_b[2][v]; B ds = adj[x] & ok[1] & ~occ; while (ds) { size_t nk = enc(0, pi, u, vid[oth][pop(ds)]); if (dist[nk] == 255) { dist[nk] = d + 1; q.push_back(nk); } } } }
            }
        }
        for (int t : {0, 1}) for (int pi = 0; pi < NP; pi++) {
            int ps = p_slots[pi]; if (ps == b_home_slot) continue;
            for (int u = 0; u < NU; u++) {
                if (umask[kb][u] & bit(ps)) continue;
                for (int v = 0; v < NV; v++) {
                    if (vmask[kw][v] & (bit(ps) | umask[kb][u])) continue;
                    if (dist[enc(t, pi, u, v)] == 255) { st.unr++; if (st.sample.empty()) st.sample = "B=" + sqn(sqs[ps]); }
                }
            }
        }
    }
    return st;
}

Stats solve_generic(const vector<int> &sqs, B allowed_bb, B piece_ok_bb, int mover_turn, B home_slots,
                    int ke1_sq, bool diag, bool ortho, bool is_king, B pawn_att_to_king, bool mover_has_other_rook) {
    int N = (int)sqs.size(); int ix[64]; fill(ix, ix + 64, -1); for (int i = 0; i < N; i++) ix[sqs[i]] = i;
    B adj[48] = {}, ok_raw[2] = {};
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) if (jump[sqs[i]] & bit(sqs[j])) adj[i] |= bit(j);
        if (!is_king) { if (!(jump[sqs[i]] & bit(ke1_sq))) ok_raw[0] |= bit(i); } else ok_raw[0] |= bit(i);
        if (!(jump[sqs[i]] & bit(60))) ok_raw[1] |= bit(i);
    }
    B static_reach = 0;
    if (is_king) {
        queue<int> kq;
        for (int i = 0; i < N; i++) if (home_slots & bit(i)) { static_reach |= bit(sqs[i]); kq.push(sqs[i]); }
        while (!kq.empty()) {
            int u = kq.front(); kq.pop();
            B nbs = king_att[u] & allowed_bb & ~pawn_att_to_king & ~static_reach;
            while (nbs) { int v = pop(nbs); static_reach |= bit(v); kq.push(v); }
        }
    } else {
        queue<int> pq;
        for (int i = 0; i < N; i++) if (home_slots & bit(i)) { static_reach |= bit(sqs[i]); pq.push(sqs[i]); }
        while (!pq.empty()) {
            int u = pq.front(); pq.pop();
            B nbs = slide_att(u, 0, allowed_bb, diag, ortho) & piece_ok_bb & ~static_reach;
            while (nbs) { int v = pop(nbs); static_reach |= bit(v); pq.push(v); }
        }
    }
    vector<int> p_slots; int p_to_idx[48]; fill(p_to_idx, p_to_idx + 48, -1);
    for (int i = 0; i < N; i++) if ((piece_ok_bb & bit(sqs[i])) && (static_reach & bit(sqs[i]))) { p_to_idx[i] = (int)p_slots.size(); p_slots.push_back(i); }
    int NP = (int)p_slots.size();
    int n_u[3], pa[3][1000], pb[3][1000], pid[48][48]; B pmask[3][1000];
    n_u[0] = 1; pmask[0][0] = 0; n_u[1] = N; for (int i = 0; i < N; i++) { pa[1][i] = i; pmask[1][i] = bit(i); }
    int c = 0; for (int i = 0; i < N; i++) for (int j = i + 1; j < N; j++) { pa[2][c] = i; pb[2][c] = j; pid[i][j] = pid[j][i] = c; pmask[2][c++] = bit(i) | bit(j); }
    n_u[2] = c;

    Stats st;
    for (int kb = 0; kb <= 2; kb++) for (int kw = 0; kw <= 2; kw++) {
        int NU = n_u[kb], NV = n_u[kw];
        int k_mover = (mover_turn == 0) ? kb : kw;
        bool allow_ext = (k_mover < 2) || mover_has_other_rook;
        size_t TOT = (size_t)2 * NP * NU * NV;
        auto enc = [&](int t, int pi, int u, int v) -> size_t { return ((size_t)(t * NP + pi) * NU + u) * NV + v; };
        vector<uint8_t> dist(TOT, 255); vector<size_t> q; q.reserve(TOT / 2);
        auto king_safe = [&](int ps, int u) -> bool {
            if (!is_king) return true;
            int ksq = sqs[ps];
            if (kb == 1 && (jump[sqs[pa[1][u]]] & bit(ksq))) return false;
            if (kb == 2 && ((jump[sqs[pa[2][u]]] | jump[sqs[pb[2][u]]]) & bit(ksq))) return false;
            return true;
        };
        for (int t : {0, 1}) for (int pi = 0; pi < NP; pi++) {
            int ps = p_slots[pi]; if (!(home_slots & bit(ps))) continue;
            for (int u = 0; u < NU; u++) {
                if ((pmask[kb][u] & (bit(ps) | ~ok_raw[0])) || !king_safe(ps, u)) continue;
                for (int v = 0; v < NV; v++) {
                    if (pmask[kw][v] & (bit(ps) | pmask[kb][u] | ~ok_raw[1])) continue;
                    size_t k = enc(t, pi, u, v); dist[k] = 0; q.push_back(k);
                }
            }
        }
        for (size_t qi = 0; qi < q.size(); qi++) {
            size_t k = q[qi]; int d = dist[k]; st.max_d = max(st.max_d, d);
            int v = (int)(k % NV), rem1 = (int)(k / NV), u = rem1 % NU, rem2 = rem1 / NU, pi = rem2 % NP, t = rem2 / NP;
            int ps = p_slots[pi]; B occ = bit(ps) | pmask[kb][u] | pmask[kw][v];
            if (t != mover_turn || allow_ext) { size_t nk = enc(1 - t, pi, u, v); if (dist[nk] == 255) { dist[nk] = d + 1; q.push_back(nk); } }
            if (t == mover_turn) {
                if (is_king) {
                    B kdst = king_att[sqs[ps]] & allowed_bb;
                    while (kdst) {
                        int nsq = pop(kdst), ns = ix[nsq];
                        if (ns < 0 || p_to_idx[ns] < 0 || (occ & bit(ns)) || !king_safe(ns, u)) continue;
                        size_t nk = enc(1 - t, p_to_idx[ns], u, v); if (dist[nk] == 255) { dist[nk] = d + 1; q.push_back(nk); }
                    }
                } else {
                    B occ_bb = 0, ks = pmask[kb][u] | pmask[kw][v]; while (ks) occ_bb |= bit(sqs[pop(ks)]);
                    B pdst = slide_att(sqs[ps], occ_bb, allowed_bb, diag, ortho) & piece_ok_bb;
                    while (pdst) {
                        int nsq = pop(pdst), ns = ix[nsq]; if (ns < 0 || p_to_idx[ns] < 0) continue;
                        size_t nk = enc(1 - t, p_to_idx[ns], u, v); if (dist[nk] == 255) { dist[nk] = d + 1; q.push_back(nk); }
                    }
                }
            }
            if (t == 0) {
                if (kb == 1) { B ds = adj[pa[1][u]] & ok_raw[0] & ~occ; while (ds) { int nu = pop(ds); if (is_king && (jump[sqs[nu]] & bit(sqs[ps]))) continue; size_t nk = enc(1, pi, nu, v); if (dist[nk] == 255) { dist[nk] = d + 1; q.push_back(nk); } } }
                else if (kb == 2) { for (int x : {pa[2][u], pb[2][u]}) { int oth = x ^ pa[2][u] ^ pb[2][u]; B ds = adj[x] & ok_raw[0] & ~occ; while (ds) { int ns = pop(ds); if (is_king && (jump[sqs[ns]] & bit(sqs[ps]))) continue; size_t nk = enc(1, pi, pid[oth][ns], v); if (dist[nk] == 255) { dist[nk] = d + 1; q.push_back(nk); } } } }
            } else {
                if (kw == 1) { B ds = adj[pa[1][v]] & ok_raw[1] & ~occ; while (ds) { size_t nk = enc(0, pi, u, pop(ds)); if (dist[nk] == 255) { dist[nk] = d + 1; q.push_back(nk); } } }
                else if (kw == 2) { for (int x : {pa[2][v], pb[2][v]}) { int oth = x ^ pa[2][v] ^ pb[2][v]; B ds = adj[x] & ok_raw[1] & ~occ; while (ds) { size_t nk = enc(0, pi, u, pid[oth][pop(ds)]); if (dist[nk] == 255) { dist[nk] = d + 1; q.push_back(nk); } } } }
            }
        }
        for (int t : {0, 1}) for (int pi = 0; pi < NP; pi++) {
            int ps = p_slots[pi]; if (home_slots & bit(ps)) continue;
            for (int u = 0; u < NU; u++) {
                if ((pmask[kb][u] & (bit(ps) | ~ok_raw[0])) || !king_safe(ps, u)) continue;
                for (int v = 0; v < NV; v++) {
                    if (pmask[kw][v] & (bit(ps) | pmask[kb][u] | ~ok_raw[1])) continue;
                    if (dist[enc(t, pi, u, v)] == 255) {
                        st.unr++;
                        if (st.sample.empty()) st.sample = "kb=" + to_string(kb) + " kw=" + to_string(kw) + " t=" + to_string(t) + " P=" + sqn(sqs[ps]);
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

    // TEST A: R4 Q10.46 (g6, Bf8) with Ke1 = d1 (3)!! (SA-35 only ran Ke1 = e1!)
    {
        int gmax = 0; long long gunr = 0; string samp;
        #pragma omp parallel for num_threads(4) schedule(dynamic, 1)
        for (int pm = 0; pm < 32; pm++) { // l_tag==0 => bit 32 (f2-f3) not allowed!
            B pawns = bit(46);
            vector<int> sqs = {61, 54}; B allowed = bit(61) | bit(54);
            if (pm & 1) { pawns |= bit(40); sqs.push_back(48); allowed |= bit(48); }
            if (pm & 2) { pawns |= bit(47); sqs.push_back(55); allowed |= bit(55); }
            if (pm & 4) { pawns |= bit(16); sqs.push_back(8);  allowed |= bit(8);  }
            if (pm & 8) { pawns |= bit(23); sqs.push_back(15); allowed |= bit(15); }
            if (pm & 16){ pawns |= bit(45); sqs.push_back(53); allowed |= bit(53); }
            for (int s = 16; s < 48; s++) if (!(pawns & bit(s))) { sqs.push_back(s); allowed |= bit(s); }
            auto st = solve_bishop_k(sqs, allowed, 0, 0, true, 3); // w_king_sq = d1 (3)!
            #pragma omp critical
            { gmax = max(gmax, st.max_d); gunr += st.unr; if (samp.empty() && !st.sample.empty()) samp = "pm=" + to_string(pm) + " " + st.sample; }
        }
        cout << "TEST A (R4 Q10.46 Bf8 with Ke1=d1, 32 masks): MAX_RETRACT=" << gmax << " | UNREACHED=" << gunr
             << (samp.empty() ? "" : (" sample=" + samp)) << "\n" << flush;
    }

    // TEST B: R2 (Qd8, c5/c6) INCLUDING vacated {a7, h7, a2, h2, f7} when stepped (which Qd8 CAN legally reach!)
    for (int ke1_sq : {4, 3}) {
        int gmax = 0; long long gunr = 0; string samp;
        #pragma omp parallel for num_threads(4) schedule(dynamic, 1)
        for (int cfg = 0; cfg < 128; cfg++) {
            int is_c5 = cfg & 1, pm = cfg >> 1;
            if (ke1_sq == 3 && (pm & 32)) continue;
            B pawns = bit(is_c5 ? 34 : 42);
            vector<int> sqs = {59, 50}; B allowed = bit(59) | bit(50);
            if (pm & 1) { pawns |= bit(40); sqs.push_back(48); allowed |= bit(48); }
            if (pm & 2) { pawns |= bit(47); sqs.push_back(55); allowed |= bit(55); }
            if (pm & 4) { pawns |= bit(16); sqs.push_back(8);  allowed |= bit(8);  }
            if (pm & 8) { pawns |= bit(23); sqs.push_back(15); allowed |= bit(15); }
            if (pm & 16){ pawns |= bit(45); sqs.push_back(53); allowed |= bit(53); }
            if (pm & 32){ pawns |= bit(21); } // f2(13) checks e1!
            for (int s = 16; s < 48; s++) if (!(pawns & bit(s))) { sqs.push_back(s); allowed |= bit(s); }
            B pok = allowed; if (pm & 32) pok &= ~(bit(22) | bit(31));
            auto st = solve_generic(sqs, allowed, pok, 0, bit(0), ke1_sq, true, true, false, 0, false);
            #pragma omp critical
            { gmax = max(gmax, st.max_d); gunr += st.unr; if (samp.empty() && !st.sample.empty()) samp = "cfg=" + to_string(cfg) + " " + st.sample; }
        }
        cout << "TEST B (R2 Qd8 WITH vacated a7/h7/a2/h2/f7, Ke1=" << (ke1_sq==4?"e1":"d1")
             << "): MAX_RETRACT=" << gmax << " (SA-35 claimed " << (ke1_sq==4?12:10) << ") | UNREACHED=" << gunr
             << (samp.empty() ? "" : (" sample=" + samp)) << "\n" << flush;
    }

    // TEST C: R3 (Ke1, c3/c4/f3/f4) INCLUDING vacated {a2, h2} (which Ke1 CAN legally reach!) and {a7, h7, f7}!
    {
        int gmax = 0; long long gunr = 0; string samp;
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
            if (pm & 16){ pawns |= bit(45); bpawns ^= bit(53) | bit(45); sqs.push_back(53); allowed |= bit(53); }
            B bp_att = ((bpawns & ~0x0101010101010101ULL) >> 9) | ((bpawns & ~0x8080808080808080ULL) >> 7);
            for (int s = 16; s < 48; s++) if (!(pawns & bit(s))) { sqs.push_back(s); allowed |= bit(s); }
            auto st = solve_generic(sqs, allowed, allowed, 1, bit(0) | bit(1), 4, false, false, true, bp_att, true);
            #pragma omp critical
            { gmax = max(gmax, st.max_d); gunr += st.unr; if (samp.empty() && !st.sample.empty()) samp = "cfg=" + to_string(cfg) + " " + st.sample; }
        }
        cout << "TEST C (R3 Ke1 WITH vacated a2/h2/a7/h7/f7, 128 configs): MAX_RETRACT=" << gmax
             << " (SA-35 claimed 17) | UNREACHED=" << gunr
             << (samp.empty() ? "" : (" sample=" + samp)) << "\n" << flush;
    }
}
