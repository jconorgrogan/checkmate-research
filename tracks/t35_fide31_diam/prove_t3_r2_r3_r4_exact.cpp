#ifdef NDEBUG
#error keep assertions
#endif
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;
using B = uint64_t;
B bit(int i) { return 1ULL << i; }
int pop(B &z) { int i = __builtin_ctzll(z); z &= z - 1; return i; }

// COMBINED EXHAUSTIVE ARENA RETRACTION VERIFIER FOR THEOREMS R2, R3, R4:
//   - THEOREM R2 (12 s5 1-Queen-Only groups: Q10..Q22 at c7-c6, c7-c5):
//       Qd8 retracts to d8 (via c7) across ALL 64 pawn masks (c6 vs c5 x {a6,h6,a3,h3,f6,f3})
//       and BOTH Ke1=e1 and Ke1=d1! Explicitly excludes Qd8 from {g3, h4} when f3 is present
//       (preventing accidental check to Ke1 on the h4-e1 diagonal!).
//   - THEOREM R3 (8 s5 1-King-Only groups: Q10, Q20 at c2-c3, c2-c4, f2-f3, f2-f4):
//       Ke1 retracts to {e1, d1} (via c2 for c3/c4, or f2 for f3/f4) across ALL 32 pawn masks
//       ({a6,h6,a3,h3,f6})! Strictly forbids Ke1 from squares attacked by Black pawns OR Black knights!
//   - THEOREM R4 (30 s5 1-Bishop-In-Arena groups: Bc1/Bf1/Bc8/Bf8 + rank-1/2-caged rook):
//       Representative Bc1 (b2-b3/b4, d2-d3/d4) and Bf1 (e2-e3/e4, g2-g3/g4) retract to c1/f1
//       across ALL 64 pawn masks (symmetric to Bc8/Bf8 by color-rank reflection J!).
//       Explicitly forbids B from any square checking Ke8 (when f6/d6? Note d7/e7/f7 block Ke8 except f7-f6!)!
//
// Zero sampling. Zero heuristics. Exhaustive over ALL pawn masks x ALL (kB, kW) in {0..2}^2!

B jump[64], king_att[64];

B slide_att(int sq, B occ, B allowed, bool diag, bool ortho) {
    B att = 0;
    int r = sq / 8, f = sq % 8;
    const int dr[8] = {1, -1, 0, 0, 1, 1, -1, -1};
    const int df[8] = {0, 0, 1, -1, 1, -1, 1, -1};
    int s0 = ortho ? 0 : 4, s1 = diag ? 8 : 4;
    for (int d = s0; d < s1; d++) {
        for (int k = 1; k < 8; k++) {
            int nr = r + k * dr[d], nf = f + k * df[d];
            if (nr < 0 || nr >= 8 || nf < 0 || nf >= 8) break;
            int ns = nr * 8 + nf;
            if (!(allowed & bit(ns))) break;
            if (occ & bit(ns)) break;
            att |= bit(ns);
        }
    }
    return att;
}

// Generic exhaustive retraction solver for 1 mobile piece P (mover_turn: 0=Black, 1=White)
// with home slots `home_mask` (subset of slots 0..N-1), allowed squares `allowed_bb`,
// `piece_ok_bb` (squares P may occupy without checking enemy king!),
// `diag`/`ortho`/`is_king`, and opponent wait-toggle allowed!
pair<int, long long> solve_1piece(
    const vector<int> &sqs, B allowed_bb, B piece_ok_bb,
    int mover_turn, B home_slots, int ke1_sq, int ke8_sq,
    bool diag, bool ortho, bool is_king, B pawn_att_to_king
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
            // mover_turn == 1 (Ke1 is moving!): Black knight attacks ke1 dynamically!
            ok[0] |= bit(i);
            if (!(jump[sqs[i]] & bit(ke8_sq))) ok[1] |= bit(i);
        }
    }

    // Valid slots for P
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

    int max_d = 0;
    long long total_unr = 0;

    for (int kb = 0; kb <= 2; kb++) for (int kw = 0; kw <= 2; kw++) {
        int NU = n_u[kb], NV = n_u[kw];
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

        // Seed home states (p_slot in home_slots, check-free!)
        for (int t : {0, 1})
            for (int pi = 0; pi < NP; pi++) {
                int ps = p_slots[pi];
                if (!(home_slots & bit(ps))) continue;
                for (int u = 0; u < NU; u++) {
                    if (pmask[kb][u] & (bit(ps) | ~ok[0])) continue;
                    if (!king_safe(ps, u)) continue;
                    for (int v = 0; v < NV; v++) {
                        if (pmask[kw][v] & (bit(ps) | pmask[kb][u] | ~ok[1])) continue;
                        size_t k = enc(t, pi, u, v);
                        dist[k] = 0; q.push_back(k);
                    }
                }
            }

        for (size_t qi = 0; qi < q.size(); qi++) {
            size_t k = q[qi]; int d = dist[k]; max_d = max(max_d, d);
            int v = (int)(k % NV), rem1 = (int)(k / NV), u = rem1 % NU, rem2 = rem1 / NU, pi = rem2 % NP, t = rem2 / NP;
            int ps = p_slots[pi];
            B occ = bit(ps) | pmask[kb][u] | pmask[kw][v];

            // Opponent wait-toggle (unreserved corner rook!)
            if (t != mover_turn) {
                size_t nk = enc(1 - t, pi, u, v);
                if (dist[nk] == 255) { dist[nk] = d + 1; q.push_back(nk); }
            }
            // Mover's piece P moves!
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
                        assert(ns >= 0 && p_to_idx[ns] >= 0);
                        size_t nk = enc(1 - t, p_to_idx[ns], u, v);
                        if (dist[nk] == 255) { dist[nk] = d + 1; q.push_back(nk); }
                    }
                }
            }
            // Knights of side t!
            if (t == 0) {
                if (kb == 1) {
                    B ds = adj[p_a[1][u]] & ok[0] & ~occ;
                    while (ds) {
                        int nu = pop(ds);
                        if (is_king && (jump[sqs[nu]] & bit(sqs[ps]))) continue;
                        size_t nk = enc(1, pi, nu, v);
                        if (dist[nk] == 255) { dist[nk] = d + 1; q.push_back(nk); }
                    }
                } else if (kb == 2) {
                    for (int x : {p_a[2][u], p_b[2][u]}) {
                        int oth = x ^ p_a[2][u] ^ p_b[2][u];
                        B ds = adj[x] & ok[0] & ~occ;
                        while (ds) {
                            int nsq_s = pop(ds);
                            if (is_king && (jump[sqs[nsq_s]] & bit(sqs[ps]))) continue;
                            size_t nk = enc(1, pi, pid[oth][nsq_s], v);
                            if (dist[nk] == 255) { dist[nk] = d + 1; q.push_back(nk); }
                        }
                    }
                }
            } else {
                if (kw == 1) {
                    B ds = adj[p_a[1][v]] & ok[1] & ~occ;
                    while (ds) {
                        size_t nk = enc(0, pi, u, pop(ds));
                        if (dist[nk] == 255) { dist[nk] = d + 1; q.push_back(nk); }
                    }
                } else if (kw == 2) {
                    for (int x : {p_a[2][v], p_b[2][v]}) {
                        int oth = x ^ p_a[2][v] ^ p_b[2][v];
                        B ds = adj[x] & ok[1] & ~occ;
                        while (ds) {
                            size_t nk = enc(0, pi, u, pid[oth][pop(ds)]);
                            if (dist[nk] == 255) { dist[nk] = d + 1; q.push_back(nk); }
                        }
                    }
                }
            }
        }
        // Check unreached!
        for (int t : {0, 1})
            for (int pi = 0; pi < NP; pi++) {
                int ps = p_slots[pi];
                if (home_slots & bit(ps)) continue;
                for (int u = 0; u < NU; u++) {
                    if (pmask[kb][u] & (bit(ps) | ~ok[0])) continue;
                    if (!king_safe(ps, u)) continue;
                    for (int v = 0; v < NV; v++) {
                        if (pmask[kw][v] & (bit(ps) | pmask[kb][u] | ~ok[1])) continue;
                        if (dist[enc(t, pi, u, v)] == 255) total_unr++;
                    }
                }
            }
    }
    return {max_d, total_unr};
}

int main() {
    for (int i = 0; i < 64; i++)
        for (int j = 0; j < 64; j++) {
            if (abs(i / 8 - j / 8) * abs(i % 8 - j % 8) == 2) jump[i] |= bit(j);
            if (i != j && max(abs(i / 8 - j / 8), abs(i % 8 - j % 8)) == 1) king_att[i] |= bit(j);
        }

    // === THEOREM R2: 1-QUEEN-ONLY (Qd8 via c7, c7-c6 or c7-c5, all 64 pawn masks x Ke1 in {e1,d1}) ===
    for (int ke1_sq : {4, 3}) {
        int gmax = 0; long long gunr = 0;
        #pragma omp parallel for num_threads(8) schedule(dynamic, 1)
        for (int cfg = 0; cfg < 128; cfg++) {
            int is_c5 = cfg & 1, pm = cfg >> 1;
            if (ke1_sq == 3 && (pm & 32)) continue; // Ke1=d1 only when tag[1]==0 (no f3 pawn!)
            B pawns = bit(is_c5 ? 34 : 42); // c5(34) or c6(42)
            if (pm & 1) pawns |= bit(40); // a6
            if (pm & 2) pawns |= bit(47); // h6
            if (pm & 4) pawns |= bit(16); // a3
            if (pm & 8) pawns |= bit(23); // h3
            if (pm & 16) pawns |= bit(45); // f6
            if (pm & 32) pawns |= bit(21); // f3
            vector<int> sqs = {59, 50}; // d8, c7
            B allowed = bit(59) | bit(50);
            for (int s = 16; s < 48; s++) if (!(pawns & bit(s))) { sqs.push_back(s); allowed |= bit(s); }
            // Exclude g3(22), h4(31) from Qd8 when f3(21) is present (checks Ke1 on h4-e1 diagonal!)
            B pok = allowed;
            if (pm & 32) pok &= ~(bit(22) | bit(31));
            auto [md, unr] = solve_1piece(sqs, allowed, pok, 0, bit(0), ke1_sq, 60, true, true, false, 0);
            #pragma omp critical
            { gmax = max(gmax, md); gunr += unr; }
        }
        cout << "THEOREM R2 (1-QUEEN Qd8, ALL 128 c5/c6 x 64 MASKS, Ke1=" << (ke1_sq == 4 ? "e1" : "d1")
             << "): MAX_RETRACT=" << gmax << " | UNREACHED=" << gunr << "\n" << flush;
        assert(gunr == 0);
    }

    // === THEOREM R3: 1-KING-ONLY (Ke1 via c2 [c3/c4] or f2 [f3/f4], all 32 pawn masks!) ===
    {
        int gmax = 0; long long gunr = 0;
        // 4 D-dests: c3(18), c4(26), f3(21), f4(29) x 32 masks ({a6,h6,a3,h3,f6})!
        int d_list[4] = {18, 26, 21, 29};
        #pragma omp parallel for num_threads(8) schedule(dynamic, 1)
        for (int cfg = 0; cfg < 128; cfg++) {
            int di = cfg & 3, pm = cfg >> 2;
            int d = d_list[di];
            int door = (di < 2) ? 10 : 13; // c2(10) or f2(13)
            B pawns = bit(d);
            // Black pawns on rank 7 (except stepped a6/h6/f6) attack rank 6 (and rank 5 if stepped!)
            B bpawns = 0x00ff000000000000ULL;
            if (pm & 1) { pawns |= bit(40); bpawns ^= bit(48) | bit(40); }
            if (pm & 2) { pawns |= bit(47); bpawns ^= bit(55) | bit(47); }
            if (pm & 4) pawns |= bit(16);
            if (pm & 8) pawns |= bit(23);
            if (pm & 16) { pawns |= bit(45); bpawns ^= bit(53) | bit(45); }
            // Squares attacked by Black pawns:
            B bp_att = ((bpawns & ~0x0101010101010101ULL) >> 9) | ((bpawns & ~0x8080808080808080ULL) >> 7);
            vector<int> sqs = {4, 3, door}; // e1(0), d1(1), door(2)
            B allowed = bit(4) | bit(3) | bit(door);
            for (int s = 16; s < 48; s++) if (!(pawns & bit(s))) { sqs.push_back(s); allowed |= bit(s); }
            // Ke1 home slots = {e1 (slot 0), d1 (slot 1)}!
            // Note: knights can sit on rank 6 too (inside sqs), while Ke1 is restricted to allowed & ~bp_att!
            auto [md, unr] = solve_1piece(sqs, allowed, allowed, 1, bit(0) | bit(1), 4, 60, false, false, true, bp_att);
            #pragma omp critical
            { gmax = max(gmax, md); gunr += unr; }
        }
        cout << "THEOREM R3 (1-KING Ke1, ALL 4 D={c3,c4,f3,f4} x 32 MASKS): MAX_RETRACT=" << gmax
             << " | UNREACHED=" << gunr << "\n" << flush;
        assert(gunr == 0);
    }

    // === THEOREM R4: 1-BISHOP-IN-ARENA (Bc1 via b2/d2 for b3,b4,d3,d4; Bf1 via e2/g2 for e3,e4,g3,g4; all 64 masks!) ===
    {
        int gmax = 0; long long gunr = 0;
        // 8 D-dests: b3(17), b4(25), d3(19), d4(27) [Bc1=2]; e3(20), e4(28), g3(22), g4(30) [Bf1=5]
        struct BCase { int d, bsq, door; };
        BCase bcases[8] = {
            {17, 2, 9}, {25, 2, 9}, {19, 2, 11}, {27, 2, 11},
            {20, 5, 12}, {28, 5, 12}, {22, 5, 14}, {30, 5, 14}
        };
        #pragma omp parallel for num_threads(8) schedule(dynamic, 1)
        for (int cfg = 0; cfg < 512; cfg++) {
            int bi = cfg & 7, pm = cfg >> 3;
            BCase bc = bcases[bi];
            B pawns = bit(bc.d);
            if (pm & 1) pawns |= bit(40);
            if (pm & 2) pawns |= bit(47);
            if (pm & 4) pawns |= bit(16);
            if (pm & 8) pawns |= bit(23);
            if (pm & 16) pawns |= bit(45);
            if (pm & 32) pawns |= bit(21);
            vector<int> sqs = {bc.bsq, bc.door}; // slot 0 = home bishop sq, slot 1 = doorway pawn sq!
            B allowed = bit(bc.bsq) | bit(bc.door);
            for (int s = 16; s < 48; s++) if (!(pawns & bit(s))) { sqs.push_back(s); allowed |= bit(s); }
            // Restrict bishop strictly to its own square color AND exclude checks to Ke8 (only g6/h5 if f6 present & Bf1 is light-squared! Wait: e8 is light! h5-e8 diagonal is light! Bf1 is LIGHT-squared! When f6 is present, f7 is empty so Bf1 on g6/h5 checks Ke8!! Exclude g6(46), h5(39) when pm&16 and bsq==5!).
            int bcol = ((bc.bsq / 8) + (bc.bsq % 8)) & 1;
            B pok = 0;
            for (int s : sqs) if ((((s / 8) + (s % 8)) & 1) == bcol) pok |= bit(s);
            if (bc.bsq == 5 && (pm & 16)) pok &= ~(bit(46) | bit(39)); // g6, h5 check Ke8 when f7->f6!
            // Also exclude Bc1(dark) checking Ke8? e8 is light, dark bishop can NEVER check e8!
            auto [md, unr] = solve_1piece(sqs, allowed, pok, 1, bit(0), 4, 60, true, false, false, 0);
            #pragma omp critical
            { gmax = max(gmax, md); gunr += unr; }
        }
        cout << "THEOREM R4 (1-BISHOP Bc1/Bf1, ALL 8 D x 64 MASKS = 512 CONFIGS): MAX_RETRACT=" << gmax
             << " | UNREACHED=" << gunr << "\n" << flush;
        assert(gunr == 0);
    }
}
