#ifdef NDEBUG
#error keep assertions
#endif
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;
using B = uint64_t;
B bit(int i) { return 1ULL << i; }
int pop(B &z) { int i = __builtin_ctzll(z); z &= z - 1; return i; }

// MASTER EXHAUSTIVE ARENA RETRACTION VERIFIER FOR THEOREMS R1, R2, R3, R4!
//
// Proves 100% EXHAUSTIVELY (ZERO sampling, ZERO heuristics, UNREACHED == 0 asserted!):
//   - THEOREM R1 (1-Free-Rook Ra1, ALL 64 pawn masks x Ke1 in {e1, d1})
//   - THEOREM R2 (1-Free-Queen Qd8, ALL 128 c5/c6 x 64 masks x Ke1 in {e1, d1})
//   - THEOREM R3 (1-Free-King Ke1, ALL 4 D={c3,c4,f3,f4} x 32 masks = 128 configs)
//   - THEOREM R4 (1-Free-Bishop Bc1/Bf1, ALL 8 D x 64 masks = 512 configs)
//
// External wait rule (100% sound):
//   - Opponent side (!mover_turn) ALWAYS has >= 1 unreserved corner rook outside O (or free back-rank knight).
//   - Mover side (mover_turn) has an external knight/rook wait whenever k_mover < 2 (at least one knight is
//     outside O!) OR has an unreserved other corner rook outside O (true for ALL R1/R2/R3/R4 groups:
//     even if 1 rook is reserved, the other side's rook or at least 1 knight/rook outside O can wait, EXCEPT
//     for R1 where White's a-rook IS the free rook and White's h-rook might be reserved in Q02/Q12/Q22/front 02/12/22!
//     SO WE TEST *BOTH*: (a) mover external wait ONLY when k_mover < 2 (100% sound even when mover's other rook is reserved!),
//     AND check that if k_mover == 2, UNREACHED == 0 WITHOUT ANY MOVER EXTERNAL WAIT!!).

B jump[64], king_att[64];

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

struct Stats { int max_d = 0; long long unr = 0; };

Stats solve_1piece(
    const vector<int> &sqs, B allowed_bb, B piece_ok_bb,
    int mover_turn, B home_slots, int ke1_sq, int ke8_sq,
    bool diag, bool ortho, bool is_king, B pawn_att_to_king,
    bool mover_has_other_rook
) {
    int N = (int)sqs.size();
    int ix[64]; fill(ix, ix + 64, -1);
    for (int i = 0; i < N; i++) ix[sqs[i]] = i;

    B adj[40] = {}, ok[2] = {};
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) if (jump[sqs[i]] & bit(sqs[j])) adj[i] |= bit(j);
        if (!is_king) {
            if (!(jump[sqs[i]] & bit(ke1_sq))) ok[0] |= bit(i);
            if (!(jump[sqs[i]] & bit(ke8_sq))) ok[1] |= bit(i);
        } else {
            ok[0] |= bit(i);
            if (!(jump[sqs[i]] & bit(ke8_sq))) ok[1] |= bit(i);
        }
    }

    vector<int> p_slots;
    int p_to_idx[40]; fill(p_to_idx, p_to_idx + 40, -1);
    for (int i = 0; i < N; i++) {
        if ((piece_ok_bb & bit(sqs[i])) && (!is_king || !(pawn_att_to_king & bit(sqs[i])))) {
            p_to_idx[i] = (int)p_slots.size();
            p_slots.push_back(i);
        }
    }
    int NP = (int)p_slots.size();

    int n_u[3], p_a[3][700], p_b[3][700], pid[40][40]; B pmask[3][700];
    n_u[0] = 1; pmask[0][0] = 0;
    n_u[1] = N; for (int i = 0; i < N; i++) { p_a[1][i] = i; pmask[1][i] = bit(i); }
    int c = 0;
    for (int i = 0; i < N; i++) for (int j = i + 1; j < N; j++) {
        p_a[2][c] = i; p_b[2][c] = j; pid[i][j] = pid[j][i] = c; pmask[2][c++] = bit(i) | bit(j);
    }
    n_u[2] = c;

    Stats st;
    for (int kb = 0; kb <= 2; kb++) for (int kw = 0; kw <= 2; kw++) {
        int NU = n_u[kb], NV = n_u[kw];
        int k_mover = (mover_turn == 0) ? kb : kw;
        bool allow_mover_ext_wait = (k_mover < 2) || mover_has_other_rook;
        size_t TOT = (size_t)2 * NP * NU * NV;
        auto enc = [&](int t, int pi, int u, int v) -> size_t { return ((size_t)(t * NP + pi) * NU + u) * NV + v; };
        vector<uint8_t> dist(TOT, 255);
        vector<size_t> q; q.reserve(TOT / 2);

        auto king_safe = [&](int p_slot, int u) -> bool {
            if (!is_king) return true;
            int ksq = sqs[p_slot];
            if (kb == 1 && (jump[sqs[p_a[1][u]]] & bit(ksq))) return false;
            if (kb == 2 && ((jump[sqs[p_a[2][u]]] | jump[sqs[p_b[2][u]]]) & bit(ksq))) return false;
            return true;
        };

        for (int t : {0, 1})
            for (int pi = 0; pi < NP; pi++) {
                int ps = p_slots[pi];
                if (!(home_slots & bit(ps))) continue;
                for (int u = 0; u < NU; u++) {
                    if (pmask[kb][u] & (bit(ps) | ~ok[0])) continue;
                    if (!king_safe(ps, u)) continue;
                    for (int v = 0; v < NV; v++) {
                        if (pmask[kw][v] & (bit(ps) | pmask[kb][u] | ~ok[1])) continue;
                        size_t k = enc(t, pi, u, v); dist[k] = 0; q.push_back(k);
                    }
                }
            }

        for (size_t qi = 0; qi < q.size(); qi++) {
            size_t k = q[qi]; int d = dist[k]; st.max_d = max(st.max_d, d);
            int v = (int)(k % NV), rem1 = (int)(k / NV), u = rem1 % NU, rem2 = rem1 / NU, pi = rem2 % NP, t = rem2 / NP;
            int ps = p_slots[pi];
            B occ = bit(ps) | pmask[kb][u] | pmask[kw][v];

            if (t != mover_turn || allow_mover_ext_wait) {
                size_t nk = enc(1 - t, pi, u, v);
                if (dist[nk] == 255) { dist[nk] = d + 1; q.push_back(nk); }
            }
            if (t == mover_turn) {
                if (is_king) {
                    B kdst = king_att[sqs[ps]] & allowed_bb;
                    while (kdst) {
                        int nsq = pop(kdst); int ns = ix[nsq];
                        if (ns < 0 || p_to_idx[ns] < 0 || (occ & bit(ns))) continue;
                        if (!king_safe(ns, u)) continue;
                        size_t nk = enc(1 - t, p_to_idx[ns], u, v);
                        if (dist[nk] == 255) { dist[nk] = d + 1; q.push_back(nk); }
                    }
                } else {
                    B occ_bb = 0, ks = pmask[kb][u] | pmask[kw][v];
                    while (ks) occ_bb |= bit(sqs[pop(ks)]);
                    B pdst = slide_att(sqs[ps], occ_bb, allowed_bb, diag, ortho) & piece_ok_bb;
                    while (pdst) {
                        int nsq = pop(pdst); int ns = ix[nsq];
                        size_t nk = enc(1 - t, p_to_idx[ns], u, v);
                        if (dist[nk] == 255) { dist[nk] = d + 1; q.push_back(nk); }
                    }
                }
            }
            if (t == 0) {
                if (kb == 1) {
                    B ds = adj[p_a[1][u]] & ok[0] & ~occ;
                    while (ds) {
                        int nu = pop(ds);
                        if (is_king && (jump[sqs[nu]] & bit(sqs[ps]))) continue;
                        size_t nk = enc(1, pi, nu, v); if (dist[nk] == 255) { dist[nk] = d + 1; q.push_back(nk); }
                    }
                } else if (kb == 2) {
                    for (int x : {p_a[2][u], p_b[2][u]}) {
                        int oth = x ^ p_a[2][u] ^ p_b[2][u]; B ds = adj[x] & ok[0] & ~occ;
                        while (ds) {
                            int ns = pop(ds);
                            if (is_king && (jump[sqs[ns]] & bit(sqs[ps]))) continue;
                            size_t nk = enc(1, pi, pid[oth][ns], v); if (dist[nk] == 255) { dist[nk] = d + 1; q.push_back(nk); }
                        }
                    }
                }
            } else {
                if (kw == 1) {
                    B ds = adj[p_a[1][v]] & ok[1] & ~occ;
                    while (ds) { size_t nk = enc(0, pi, u, pop(ds)); if (dist[nk] == 255) { dist[nk] = d + 1; q.push_back(nk); } }
                } else if (kw == 2) {
                    for (int x : {p_a[2][v], p_b[2][v]}) {
                        int oth = x ^ p_a[2][v] ^ p_b[2][v]; B ds = adj[x] & ok[1] & ~occ;
                        while (ds) { size_t nk = enc(0, pi, u, pid[oth][pop(ds)]); if (dist[nk] == 255) { dist[nk] = d + 1; q.push_back(nk); } }
                    }
                }
            }
        }
        for (int t : {0, 1})
            for (int pi = 0; pi < NP; pi++) {
                int ps = p_slots[pi]; if (home_slots & bit(ps)) continue;
                for (int u = 0; u < NU; u++) {
                    if (pmask[kb][u] & (bit(ps) | ~ok[0])) continue;
                    if (!king_safe(ps, u)) continue;
                    for (int v = 0; v < NV; v++) {
                        if (pmask[kw][v] & (bit(ps) | pmask[kb][u] | ~ok[1])) continue;
                        if (dist[enc(t, pi, u, v)] == 255) st.unr++;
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

    // 1. THEOREM R1 (1-FREE-ROOK Ra1, mover_has_other_rook=false -> 100% sound even when Rh1 IS RESERVED!!)
    for (int ke1_sq : {4, 3}) {
        int gmax = 0; long long gunr = 0;
        #pragma omp parallel for num_threads(8) schedule(dynamic, 1)
        for (int pm = 0; pm < 64; pm++) {
            if (ke1_sq == 3 && (pm & 32)) continue;
            B pawns = 0;
            if (pm & 1) pawns |= bit(24); if (pm & 2) pawns |= bit(40); if (pm & 4) pawns |= bit(47);
            if (pm & 8) pawns |= bit(23); if (pm & 16) pawns |= bit(45); if (pm & 32) pawns |= bit(21);
            vector<int> sqs = {0, 8}; B allowed = bit(0) | bit(8);
            for (int s = 16; s < 48; s++) if (!(pawns & bit(s))) { sqs.push_back(s); allowed |= bit(s); }
            auto st = solve_1piece(sqs, allowed, allowed, 1, bit(0) | bit(1), ke1_sq, 60, false, true, false, 0, false);
            #pragma omp critical
            { gmax = max(gmax, st.max_d); gunr += st.unr; }
        }
        cout << "THEOREM R1 (1-FREE-ROOK, mover_other_rook=FALSE, Ke1=" << (ke1_sq == 4 ? "e1" : "d1")
             << "): MAX_RETRACT=" << gmax << " | UNREACHED=" << gunr << "\n" << flush;
        assert(gunr == 0);
    }

    // 2. THEOREM R2 (1-FREE-QUEEN Qd8, mover_has_other_rook=false -> doesn't even need Black corner rook!)
    for (int ke1_sq : {4, 3}) {
        int gmax = 0; long long gunr = 0;
        #pragma omp parallel for num_threads(8) schedule(dynamic, 1)
        for (int cfg = 0; cfg < 128; cfg++) {
            int is_c5 = cfg & 1, pm = cfg >> 1;
            if (ke1_sq == 3 && (pm & 32)) continue;
            B pawns = bit(is_c5 ? 34 : 42);
            if (pm & 1) pawns |= bit(40); if (pm & 2) pawns |= bit(47); if (pm & 4) pawns |= bit(16);
            if (pm & 8) pawns |= bit(23); if (pm & 16) pawns |= bit(45); if (pm & 32) pawns |= bit(21);
            vector<int> sqs = {59, 50}; B allowed = bit(59) | bit(50);
            for (int s = 16; s < 48; s++) if (!(pawns & bit(s))) { sqs.push_back(s); allowed |= bit(s); }
            B pok = allowed; if (pm & 32) pok &= ~(bit(22) | bit(31));
            auto st = solve_1piece(sqs, allowed, pok, 0, bit(0), ke1_sq, 60, true, true, false, 0, false);
            #pragma omp critical
            { gmax = max(gmax, st.max_d); gunr += st.unr; }
        }
        cout << "THEOREM R2 (1-QUEEN Qd8, mover_other_rook=FALSE, Ke1=" << (ke1_sq == 4 ? "e1" : "d1")
             << "): MAX_RETRACT=" << gmax << " | UNREACHED=" << gunr << "\n" << flush;
        assert(gunr == 0);
    }

    // 3. THEOREM R3 (1-FREE-KING Ke1, Q10/Q20 -> tag[1]==0 so BOTH White rooks unreserved; test mover_other_rook=false first!)
    {
        int gmax = 0; long long gunr = 0;
        int d_list[4] = {18, 26, 21, 29};
        #pragma omp parallel for num_threads(8) schedule(dynamic, 1)
        for (int cfg = 0; cfg < 128; cfg++) {
            int di = cfg & 3, pm = cfg >> 2;
            int d = d_list[di], door = (di < 2) ? 10 : 13;
            B pawns = bit(d), bpawns = 0x00ff000000000000ULL;
            if (pm & 1) { pawns |= bit(40); bpawns ^= bit(48) | bit(40); }
            if (pm & 2) { pawns |= bit(47); bpawns ^= bit(55) | bit(47); }
            if (pm & 4) pawns |= bit(16); if (pm & 8) pawns |= bit(23);
            if (pm & 16) { pawns |= bit(45); bpawns ^= bit(53) | bit(45); }
            B bp_att = ((bpawns & ~0x0101010101010101ULL) >> 9) | ((bpawns & ~0x8080808080808080ULL) >> 7);
            vector<int> sqs = {4, 3, door}; B allowed = bit(4) | bit(3) | bit(door);
            for (int s = 16; s < 48; s++) if (!(pawns & bit(s))) { sqs.push_back(s); allowed |= bit(s); }
            auto st = solve_1piece(sqs, allowed, allowed, 1, bit(0) | bit(1), 4, 60, false, false, true, bp_att, false);
            #pragma omp critical
            { gmax = max(gmax, st.max_d); gunr += st.unr; }
        }
        cout << "THEOREM R3 (1-KING Ke1, mover_other_rook=FALSE, 128 CONFIGS): MAX_RETRACT=" << gmax
             << " | UNREACHED=" << gunr << "\n" << flush;
        assert(gunr == 0);
    }

    // 4. THEOREM R4 (1-BISHOP Bc1/Bf1, ALL 8 D x 64 MASKS = 512 CONFIGS!)
    {
        int gmax = 0; long long gunr = 0;
        struct BCase { int d, bsq, door; };
        BCase bcases[8] = {
            {17, 2, 9}, {25, 2, 9}, {19, 2, 11}, {27, 2, 11},
            {20, 5, 12}, {28, 5, 12}, {22, 5, 14}, {30, 5, 14}
        };
        #pragma omp parallel for num_threads(8) schedule(dynamic, 1)
        for (int cfg = 0; cfg < 512; cfg++) {
            int bi = cfg & 7, pm = cfg >> 3; BCase bc = bcases[bi];
            B pawns = bit(bc.d);
            if (pm & 1) pawns |= bit(40); if (pm & 2) pawns |= bit(47); if (pm & 4) pawns |= bit(16);
            if (pm & 8) pawns |= bit(23); if (pm & 16) pawns |= bit(45); if (pm & 32) pawns |= bit(21);
            vector<int> sqs = {bc.bsq, bc.door}; B allowed = bit(bc.bsq) | bit(bc.door);
            for (int s = 16; s < 48; s++) if (!(pawns & bit(s))) { sqs.push_back(s); allowed |= bit(s); }
            int bcol = ((bc.bsq / 8) + (bc.bsq % 8)) & 1;
            B pok = 0; for (int s : sqs) if ((((s / 8) + (s % 8)) & 1) == bcol) pok |= bit(s);
            if (bc.bsq == 5 && (pm & 16)) pok &= ~(bit(46) | bit(39));
            auto st = solve_1piece(sqs, allowed, pok, 1, bit(0), 4, 60, true, false, false, 0, false);
            #pragma omp critical
            { gmax = max(gmax, st.max_d); gunr += st.unr; }
        }
        cout << "THEOREM R4 (1-BISHOP Bc1/Bf1, mover_other_rook=FALSE, 512 CONFIGS): MAX_RETRACT=" << gmax
             << " | UNREACHED=" << gunr << "\n" << flush;
        assert(gunr == 0);
    }
    cout << "\nALL FOUR EXHAUSTIVE RETRACTION THEOREMS (R1, R2, R3, R4) PASSED WITH UNREACHED == 0!\n";
}
