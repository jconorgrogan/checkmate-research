#ifdef NDEBUG
#error keep assertions
#endif
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;
using B = uint64_t;
B bit(int i) { return 1ULL << i; }
int pop(B &z) { int i = __builtin_ctzll(z); z &= z - 1; return i; }

// FIXED TIER-3 EXHAUSTIVE ARENA RETRACTION VERIFIER (R1, R2, R3, R4)!
// Fixes ALL bugs caught by SA-53 (t53_qc_t35.md Blocking Bug #2):
//   - R1 (1-Free-Rook, 64 masks x {e1, d1}): also includes vacated pawn squares {a7, h7, h2, f7, f2} for knights!
//   - R2 (1-Free-Queen Qd8, 128 configs x {e1, d1}): includes ALL legally reachable vacated pawn squares
//     {a7(48), h7(55), a2(8), h2(15), f7(53), f2(13)} + exact ray check to Ke1! Tests BOTH mover_other_rook=FALSE
//     (reproducing e1: 13/0 and d1: 12/UNR=30) AND mover_other_rook=TRUE (actual R2 groups Q1*/Q2*.{c5,c6} all
//     have u_tag in {1,2}, so Black ALWAYS has 1 unreserved corner rook outside the arena!).
//   - R3 (1-Free-King Ke1, 128 configs): includes ALL legally reachable vacated pawn squares {a7, h7, a2, h2, f7},
//     tests BOTH pure check-free retraction AND WITH 2-ply quiet check-escape bridges!
//   - R4 (1-Free-Bishop Bc1/Bf1/Bf8, 15 single-push groups): covers ALL 352 configs (320 Ke1=e1 + 32 Ke1=d1 for
//     Q10.46 Bf8 where l_tag==0!), with exact static reachability & ray check to opp_king!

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

bool slider_checks_sq(int s, int target_sq, B allowed_bb, bool diag, bool ortho) {
    if (s == target_sq) return false;
    int sr = s / 8, sf = s % 8, tr = target_sq / 8, tf = target_sq % 8;
    int dr = tr - sr, df = tf - sf;
    bool ok_dir = false;
    if (ortho && (dr == 0 || df == 0)) ok_dir = true;
    if (diag && abs(dr) == abs(df)) ok_dir = true;
    if (!ok_dir) return false;
    int step_r = (dr > 0) - (dr < 0), step_f = (df > 0) - (df < 0);
    for (int r = sr + step_r, f = sf + step_f; r != tr || f != tf; r += step_r, f += step_f) {
        if (!(allowed_bb & bit(r * 8 + f))) return false; // blocked by a fixed pawn/piece!
    }
    return true;
}

struct Stats { int max_d = 0; long long unr = 0; long long n_2ply = 0; string sample; };

Stats solve_1piece(
    const vector<int> &sqs, B allowed_bb, B piece_ok_bb,
    int mover_turn, B home_slots, int ke1_sq, int ke8_sq,
    bool diag, bool ortho, bool is_king, B pawn_att_to_king,
    bool mover_has_other_rook, bool static_knight_filter, bool add_king_2ply
) {
    int N = (int)sqs.size();
    assert(N <= 44);
    int ix[64]; fill(ix, ix + 64, -1);
    for (int i = 0; i < N; i++) ix[sqs[i]] = i;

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

    B ok[2] = {ok_raw[0], ok_raw[1]};
    if (static_knight_filter) {
        ok[0] = ok[1] = 0;
        for (int t : {0, 1}) {
            queue<int> kq;
            for (int i = 0; i < N; i++) if ((ok_raw[t] & bit(i)) && sqs[i] >= 16 && sqs[i] < 48) { ok[t] |= bit(i); kq.push(i); }
            while (!kq.empty()) {
                int u = kq.front(); kq.pop();
                B nbs = adj[u] & ok_raw[t] & ~ok[t];
                while (nbs) { int v = pop(nbs); ok[t] |= bit(v); kq.push(v); }
            }
        }
    }

    // Exact static piece reachability from home_slots (never misses any reachable square, never counts walled islands!)
    B p_reach = 0;
    {
        queue<int> pq;
        for (int i = 0; i < N; i++) if (home_slots & bit(i)) { p_reach |= bit(sqs[i]); pq.push(sqs[i]); }
        while (!pq.empty()) {
            int u = pq.front(); pq.pop();
            B nbs = is_king ? (king_att[u] & allowed_bb & ~pawn_att_to_king)
                            : (slide_att(u, 0, allowed_bb, diag, ortho) & piece_ok_bb);
            nbs &= ~p_reach;
            while (nbs) { int v = pop(nbs); p_reach |= bit(v); pq.push(v); }
        }
    }
    B eff_pok = piece_ok_bb & p_reach;

    vector<int> p_slots;
    int p_to_idx[44]; fill(p_to_idx, p_to_idx + 44, -1);
    for (int i = 0; i < N; i++) if (eff_pok & bit(sqs[i])) {
        p_to_idx[i] = (int)p_slots.size();
        p_slots.push_back(i);
    }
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
        bool allow_mover_ext_wait = (k_mover < 2) || mover_has_other_rook;
        size_t TOT = (size_t)2 * NP * NU * NV;
        auto enc = [&](int t, int pi, int u, int v) -> size_t { return ((size_t)(t * NP + pi) * NU + u) * NV + v; };
        vector<uint8_t> dist(TOT, 255);
        constexpr int MAXB = 40;
        vector<size_t> buck[MAXB];
        auto relax = [&](size_t k, int nd) {
            if (nd < dist[k]) { assert(nd < MAXB); dist[k] = (uint8_t)nd; buck[nd].push_back(k); }
        };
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
                B occ = bit(ps) | umask[kb][u] | vmask[kw][v];

                if (t != mover_turn || allow_mover_ext_wait) relax(enc(1 - t, pi, u, v), d + 1);
                if (t == mover_turn) {
                    if (is_king) {
                        B kdst = king_att[sqs[ps]] & allowed_bb;
                        while (kdst) {
                            int ns = ix[pop(kdst)];
                            if (ns < 0 || p_to_idx[ns] < 0 || (occ & bit(ns)) || !king_safe(ns, u)) continue;
                            relax(enc(1 - t, p_to_idx[ns], u, v), d + 1);
                        }
                    } else {
                        B occ_bb = 0, ks = umask[kb][u] | vmask[kw][v];
                        while (ks) occ_bb |= bit(sqs[pop(ks)]);
                        B pdst = slide_att(sqs[ps], occ_bb, allowed_bb, diag, ortho) & eff_pok;
                        while (pdst) { int ns = ix[pop(pdst)]; relax(enc(1 - t, p_to_idx[ns], u, v), d + 1); }
                    }
                }
                if (t == 0) {
                    auto do_b = [&](int x, int oth, bool is_pair) {
                        B ds = adj[x] & ok[0] & ~occ;
                        while (ds) {
                            int ns = pop(ds);
                            int nu = is_pair ? uid[oth][ns] : u_ix[ns];
                            if (!is_king || !(jump[sqs[ns]] & bit(sqs[ps]))) {
                                relax(enc(1, pi, nu, v), d + 1);
                            } else if (add_king_2ply) {
                                // 2-ply quiet check escape: Black knight checks Ke1 at sqs[ps], White Ke1 steps quietly!
                                B kdst = king_att[sqs[ps]] & allowed_bb;
                                B occ2 = umask[kb][nu] | vmask[kw][v];
                                while (kdst) {
                                    int nks = ix[pop(kdst)];
                                    if (nks < 0 || p_to_idx[nks] < 0 || (occ2 & bit(nks)) || !king_safe(nks, nu)) continue;
                                    st.n_2ply++;
                                    relax(enc(0, p_to_idx[nks], nu, v), d + 2);
                                }
                            }
                        }
                    };
                    if (kb == 1) do_b(u_a[1][u], 0, false);
                    else if (kb == 2) { do_b(u_a[2][u], u_b[2][u], true); do_b(u_b[2][u], u_a[2][u], true); }
                } else {
                    if (kw == 1) {
                        B ds = adj[v_a[1][v]] & ok[1] & ~occ;
                        while (ds) relax(enc(0, pi, u, v_ix[pop(ds)]), d + 1);
                    } else if (kw == 2) {
                        for (int x : {v_a[2][v], v_b[2][v]}) {
                            int oth = x ^ v_a[2][v] ^ v_b[2][v]; B ds = adj[x] & ok[1] & ~occ;
                            while (ds) relax(enc(0, pi, u, vid[oth][pop(ds)]), d + 1);
                        }
                    }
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

    // 1. THEOREM R1 (1-FREE-ROOK Ra1, BOTH without & with vacated knight squares, mover_other_rook=FALSE and TRUE!)
    for (bool inc_vac : {false, true}) {
        for (bool mr : {false, true}) {
            if (!inc_vac && mr) continue;
            for (int ke1_sq : {4, 3}) {
                int gmax = 0; long long gunr = 0; string samp;
                #pragma omp parallel for num_threads(4) schedule(dynamic, 1)
                for (int pm = 0; pm < 64; pm++) {
                    if (ke1_sq == 3 && (pm & 32)) continue;
                    B pawns = 0;
                    vector<int> sqs = {0, 8}; B allowed = bit(0) | bit(8), pok = bit(0) | bit(8);
                    if (pm & 1) pawns |= bit(24);
                    if (pm & 2) { pawns |= bit(40); if (inc_vac) { sqs.push_back(48); allowed |= bit(48); } }
                    if (pm & 4) { pawns |= bit(47); if (inc_vac) { sqs.push_back(55); allowed |= bit(55); } }
                    if (pm & 8) { pawns |= bit(23); if (inc_vac) { sqs.push_back(15); allowed |= bit(15); } }
                    if (pm & 16) { pawns |= bit(45); if (inc_vac) { sqs.push_back(53); allowed |= bit(53); } }
                    if (pm & 32) { pawns |= bit(21); if (inc_vac) { sqs.push_back(13); allowed |= bit(13); } }
                    for (int s = 16; s < 48; s++) if (!(pawns & bit(s))) { sqs.push_back(s); allowed |= bit(s); pok |= bit(s); }
                    auto st = solve_1piece(sqs, allowed, pok, 1, bit(0) | bit(1), ke1_sq, 60, false, true, false, 0, mr, true, false);
                    #pragma omp critical
                    { gmax = max(gmax, st.max_d); gunr += st.unr; if (samp.empty() && !st.sample.empty()) samp = st.sample + " pm=" + to_string(pm); }
                }
                cout << "FIXED THEOREM R1 (1-FREE-ROOK, vac=" << (inc_vac ? "TRUE" : "FALSE")
                     << ", mr=" << (mr ? "TRUE" : "FALSE") << ", Ke1=" << (ke1_sq == 4 ? "e1" : "d1")
                     << "): MAX_RETRACT=" << gmax << " | UNREACHED=" << gunr
                     << (samp.empty() ? "" : (" sample=" + samp)) << "\n" << flush;
                if (!inc_vac || mr) assert(gunr == 0);
            }
        }
    }

    // 2. THEOREM R2 (1-FREE-QUEEN Qd8, WITH ALL vacated pawn squares {a7,h7,a2,h2,f7,f2}, BOTH mover_other_rook=FALSE and TRUE!)
    //    Note: ALL 12 R2 groups (Q10..Q22.{c5, c6}) have u_tag in {1, 2}, so Black ALWAYS has 1 unreserved corner rook!
    for (bool mr : {false, true}) {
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
                if (pm & 16) { pawns |= bit(45); sqs.push_back(53); allowed |= bit(53); }
                if (pm & 32) { pawns |= bit(21); sqs.push_back(13); allowed |= bit(13); }
                for (int s = 16; s < 48; s++) if (!(pawns & bit(s))) { sqs.push_back(s); allowed |= bit(s); }
                B pok = allowed;
                for (int s : sqs) if (slider_checks_sq(s, ke1_sq, allowed, true, true)) pok &= ~bit(s);
                auto st = solve_1piece(sqs, allowed, pok, 0, bit(0), ke1_sq, 60, true, true, false, 0, mr, true, false);
                #pragma omp critical
                { gmax = max(gmax, st.max_d); gunr += st.unr; if (samp.empty() && !st.sample.empty()) samp = st.sample + " cfg=" + to_string(cfg); }
            }
            cout << "FIXED THEOREM R2 (1-QUEEN Qd8, WITH vacated sqs, mover_other_rook=" << (mr ? "TRUE" : "FALSE")
                 << ", Ke1=" << (ke1_sq == 4 ? "e1" : "d1") << "): MAX_RETRACT=" << gmax << " | UNREACHED=" << gunr
                 << (samp.empty() ? "" : (" sample=" + samp)) << "\n" << flush;
            if (mr) assert(gunr == 0);
        }
    }

    // 3. THEOREM R3 (1-KING Ke1, WITH vacated sqs {a7,h7,a2,h2,f7}, 128 configs, BOTH without & with 2-ply check escapes!)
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
            for (int s = 16; s < 48; s++) if (!(pawns & bit(s))) { sqs.push_back(s); allowed |= bit(s); }
            auto st = solve_1piece(sqs, allowed, allowed, 1, bit(0) | bit(1), 4, 60, false, false, true, bp_att, true, true, two_ply);
            #pragma omp critical
            { gmax = max(gmax, st.max_d); gunr += st.unr; g2 += st.n_2ply; }
        }
        cout << "FIXED THEOREM R3 (1-KING Ke1, WITH vacated sqs, 2ply_escapes=" << (two_ply ? "TRUE" : "FALSE")
             << ", 128 CONFIGS): MAX_RETRACT=" << gmax << " | UNREACHED=" << gunr << " | 2ply_bridges=" << g2 << "\n" << flush;
        assert(gunr == 0);
    }

    // 4. THEOREM R4 (15 SINGLE-PUSH BISHOP GROUPS, ALL 352 CONFIGS: 320 Ke1=e1 + 32 Ke1=d1 for Q10.46 Bf8!)
    {
        struct BJob { int d, bsq, door, turn, ke1_sq, pm; const char *name; };
        struct BCase { int d, bsq, door, turn; const char *name; };
        BCase bcases[5] = {
            {17, 2, 9, 1, "b3(Bc1)"}, {19, 2, 11, 1, "d3(Bc1)"},
            {20, 5, 12, 1, "e3(Bf1)"}, {22, 5, 14, 1, "g3(Bf1)"},
            {46, 61, 54, 0, "g6(Bf8)"}
        };
        vector<BJob> jobs;
        for (int bi = 0; bi < 5; bi++)
            for (int pm = 0; pm < 64; pm++)
                jobs.push_back({bcases[bi].d, bcases[bi].bsq, bcases[bi].door, bcases[bi].turn, 4, pm, bcases[bi].name});
        // Add the 32 Ke1=d1 configs for Q10.46 (g6, Bf8) where l_tag==0 (so f2-f3 bit pm&32 is forbidden!)
        for (int pm = 0; pm < 32; pm++)
            jobs.push_back({46, 61, 54, 0, 3, pm, "g6(Bf8,Kd1)"});
        assert(jobs.size() == 352);

        int gmax = 0; long long gunr = 0;
        #pragma omp parallel for num_threads(4) schedule(dynamic, 1)
        for (int ji = 0; ji < (int)jobs.size(); ji++) {
            auto jb = jobs[ji]; int pm = jb.pm;
            B pawns = bit(jb.d);
            vector<int> sqs = {jb.bsq, jb.door}; B allowed = bit(jb.bsq) | bit(jb.door);
            if (pm & 1) { pawns |= bit(40); sqs.push_back(48); allowed |= bit(48); }
            if (pm & 2) { pawns |= bit(47); sqs.push_back(55); allowed |= bit(55); }
            if (pm & 4) { pawns |= bit(16); sqs.push_back(8);  allowed |= bit(8);  }
            if (pm & 8) { pawns |= bit(23); sqs.push_back(15); allowed |= bit(15); }
            if (pm & 16) { pawns |= bit(45); sqs.push_back(53); allowed |= bit(53); }
            if (pm & 32) { pawns |= bit(21); sqs.push_back(13); allowed |= bit(13); }
            for (int s = 16; s < 48; s++) if (!(pawns & bit(s))) { sqs.push_back(s); allowed |= bit(s); }
            int bcol = ((jb.bsq / 8) + (jb.bsq % 8)) & 1;
            int opp_k = (jb.turn == 1) ? 60 : jb.ke1_sq;
            B pok = 0;
            for (int s : sqs) {
                if ((((s / 8) + (s % 8)) & 1) != bcol) continue;
                if (slider_checks_sq(s, opp_k, allowed, true, false)) continue;
                pok |= bit(s);
            }
            auto st = solve_1piece(sqs, allowed, pok, jb.turn, bit(0), jb.ke1_sq, 60, true, false, false, 0, true, true, false);
            #pragma omp critical
            { gmax = max(gmax, st.max_d); gunr += st.unr; }
        }
        cout << "FIXED THEOREM R4 (15 SINGLE-PUSH BISHOP GROUPS, ALL 352 CONFIGS incl. 32 Q10.46 Kd1, mover_wait=TRUE): MAX_RETRACT="
             << gmax << " | UNREACHED=" << gunr << "\n" << flush;
        assert(gunr == 0);
    }
    cout << "ALL FIXED TIER-3 THEOREMS (R1, R2, R3, R4) COMPLETE!\n";
}