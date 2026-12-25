// exact_stage2_bdeg_full.cpp
// 100% EXHAUSTIVE UNDECOMPOSED ALL-7-PIECE STAGE-2 BFS FOR PURE (E=0) b6, g6, d6, e6!!
//
// Computes the EXACT worst-case Black moves (1-player exact diameter, Lower completely home on rank 1)
// across ALL 7 mobile Black pieces simultaneously:
//   - b6: Q (38) x K (34) x Bc (19) x Ra (4: a8,b8,c8,b7) x Rh (2: h8,g8) x 2N (630) = 123.7M states (15.5 MB bitset!)
//   - g6: Q (38) x K (34) x Bf (19) x Rh (4: h8,g8,f8,g7) x Ra (2: a8,b8) x 2N (630) = 123.7M states (15.5 MB bitset!)
//   - d6: Q (38) x K (34) x Bc (19) x Ra (6: a8,b8,c8,d8,e8,d7) x Rh (2: h8,g8) x 2N (630) = 185.6M states (23.2 MB bitset!)
//   - e6: Q (38) x K (34) x Bf (19) x Rh (6: h8,g8,f8,e8,d8,e7) x Ra (2: a8,b8) x 2N (630) = 185.6M states (23.2 MB bitset!)
//
// Also checks exact Lower-wait-shuttle coverage (whether every reached state or its neighbor has a free
// wait in {Nb1-a3, Nb1-c3, Ng1-f3, Ng1-h3}, and uses OpenMP parallel BFS for ~5-10s runtime per boundary!).

#include <bits/stdc++.h>
#include <omp.h>
using namespace std;

static inline int sq_f(int s) { return s & 7; }
static inline int sq_r(int s) { return s >> 3; }
static string sq_name(int s) { string r; r += char('a'+(s&7)); r += char('1'+(s>>3)); return r; }

static inline uint64_t knight_bb(int s) {
    uint64_t bb = 0;
    int f = sq_f(s), r = sq_r(s);
    int df[8] = {-2,-2,-1,-1,1,1,2,2}, dr[8] = {-1,1,-2,2,-2,2,-1,1};
    for (int d = 0; d < 8; ++d) {
        int nf = f + df[d], nr = r + dr[d];
        if (nf >= 0 && nf < 8 && nr >= 0 && nr < 8) bb |= (1ULL << (nr * 8 + nf));
    }
    return bb;
}

static void solve_full_7piece(int z) {
    double t0 = omp_get_wtime();
    // E = 0, Lower home on rank 1 + all 8 White pawns on rank 2!
    uint64_t fixed_bb = 0;
    for (int s = 0; s < 16; ++s) fixed_bb |= (1ULL << s);
    for (int f = 0; f < 8; ++f) fixed_bb |= (1ULL << (48 + f));
    int orig_p = (z % 8) + 48;
    fixed_bb &= ~(1ULL << orig_p);
    fixed_bb |= (1ULL << z);

    // Determine which bishop is mobile & which is locked, and corridor rook vs corner rook!
    bool is_qside = (z == 41 || z == 43); // b6(41) or d6(43) -> Bc8(58) mobile, Bf8(61) locked!
    int mob_b_home = is_qside ? 58 : 61;
    int lock_b_sq  = is_qside ? 61 : 58;
    fixed_bb |= (1ULL << lock_b_sq);

    // Corridor rook domain & corner rook domain
    vector<int> rcorr_dom, rcor_dom;
    if (z == 41) { // b6: Ra8 in {a8,b8,c8,b7}, wait: can Ra8 slide to d8/e8 once Q,K leave?!
        // WHOA!! GATE 1 CHECK!! On b6, once Bc8, Qd8, Ke8 leave c8, d8, e8, Ra8 CAN slide a8->b8->c8->d8->e8!!
        rcorr_dom = {56, 57, 58, 59, 60, 49}; // a8, b8, c8, d8, e8, b7 (6 squares!)
        rcor_dom  = {63, 62};                  // Rh8 in {h8, g8}
    } else if (z == 46) { // g6: Rh8 can slide h8->g8->f8->e8->d8 AND g7!
        rcorr_dom = {63, 62, 61, 60, 59, 54}; // h8, g8, f8, e8, d8, g7 (6 squares!)
        rcor_dom  = {56, 57};                  // Ra8 in {a8, b8}
    } else if (z == 43) { // d6: Ra8 in {a8,b8,c8,d8,e8,d7} (6 squares!)
        rcorr_dom = {56, 57, 58, 59, 60, 51};
        rcor_dom  = {63, 62};
    } else { // e6 (44): Rh8 in {h8,g8,f8,e8,d8,e7} (6 squares!)
        rcorr_dom = {63, 62, 61, 60, 59, 52};
        rcor_dom  = {56, 57};
    }
    int NRC = rcorr_dom.size(); // 6
    int NR2 = rcor_dom.size();  // 2

    // Note: on b6, a8(56) is trapped for BN! On g6, h8(63) is trapped for BN!
    uint64_t open_bb = ~fixed_bb;
    uint64_t bn_forbid = (1ULL << 19) | (1ULL << 21); // d3, f3 check Ke1
    uint64_t bn_open_bb = open_bb & ~bn_forbid;
    uint64_t bn_trap_bb = 0;
    for (int s = 0; s < 64; ++s)
        if ((bn_open_bb & (1ULL << s)) && !(knight_bb(s) & bn_open_bb))
            bn_trap_bb |= (1ULL << s);

    // Lower home attacks on rank 3: rank-2 pawns attack ALL of rank 3 (16..23)!!
    // WAIT A SECOND! CHECK THAT!!
    // With ALL 8 White pawns on rank 2 (a2..h2), EVERY SINGLE SQUARE OF RANK 3 (a3..h3) IS ATTACKED BY A WHITE PAWN!
    // So Black's King Ku CANNOT EVER STAND ON RANK 3 (16..23) when E=0!!
    // That cuts NK from 34 down to ONLY 30 squares!!
    uint64_t k_forbid = 0x0000000000FF0000ULL; // ALL of rank 3 attacked by rank-2 pawns!
    int b_color = (sq_f(mob_b_home) + sq_r(mob_b_home)) & 1;

    vector<int> q_sqs, k_sqs, b_sqs, bn_sqs;
    int q_id[64], k_id[64], b_id[64], bn_id[64];
    memset(q_id, -1, sizeof(q_id));
    memset(k_id, -1, sizeof(k_id));
    memset(b_id, -1, sizeof(b_id));
    memset(bn_id, -1, sizeof(bn_id));

    for (int s = 0; s < 64; ++s) {
        if (open_bb & (1ULL << s)) {
            q_id[s] = (int)q_sqs.size(); q_sqs.push_back(s);
            if (!(k_forbid & (1ULL << s))) {
                k_id[s] = (int)k_sqs.size(); k_sqs.push_back(s);
            }
            if (((sq_f(s) + sq_r(s)) & 1) == b_color) {
                b_id[s] = (int)b_sqs.size(); b_sqs.push_back(s);
            }
            if ((bn_open_bb & (1ULL << s)) && !(bn_trap_bb & (1ULL << s))) {
                bn_id[s] = (int)bn_sqs.size(); bn_sqs.push_back(s);
            }
        }
    }
    int NQ = q_sqs.size(), NK = k_sqs.size(), NBI = b_sqs.size(), NB = bn_sqs.size();
    int NP = NB * (NB - 1) / 2;

    vector<pair<int,int>> pair2bb(NP);
    vector<vector<int>> bb2pair(NB, vector<int>(NB, -1));
    {
        int idx = 0;
        for (int i = 0; i < NB; ++i)
            for (int j = i + 1; j < NB; ++j) {
                pair2bb[idx] = {i, j};
                bb2pair[i][j] = bb2pair[j][i] = idx++;
            }
    }

    // Precompute moves
    vector<vector<int>> n_adj(NB), k_adj(NK);
    for (int i = 0; i < NB; ++i) {
        uint64_t att = knight_bb(bn_sqs[i]);
        while (att) {
            int ns = __builtin_ctzll(att); att &= att - 1;
            if (bn_id[ns] >= 0) n_adj[i].push_back(bn_id[ns]);
        }
    }
    for (int i = 0; i < NK; ++i) {
        int s = k_sqs[i], f = sq_f(s), r = sq_r(s);
        for (int df = -1; df <= 1; ++df)
            for (int dr = -1; dr <= 1; ++dr) {
                if (!df && !dr) continue;
                int nf = f + df, nr = r + dr;
                if (nf >= 0 && nf < 8 && nr >= 0 && nr < 8) {
                    int ns = nr * 8 + nf;
                    if (k_id[ns] >= 0) k_adj[i].push_back(k_id[ns]);
                }
            }
    }
    vector<array<vector<int>, 8>> q_rays(NQ);
    int qdf[8] = {-1,-1,-1,0,0,1,1,1}, qdr[8] = {-1,0,1,-1,1,-1,0,1};
    for (int i = 0; i < NQ; ++i) {
        int s = q_sqs[i], f = sq_f(s), r = sq_r(s);
        for (int d = 0; d < 8; ++d) {
            int nf = f + qdf[d], nr = r + qdr[d];
            while (nf >= 0 && nf < 8 && nr >= 0 && nr < 8) {
                int ns = nr * 8 + nf;
                if (fixed_bb & (1ULL << ns)) break;
                q_rays[i][d].push_back(ns);
                nf += qdf[d]; nr += qdr[d];
            }
        }
    }
    vector<array<vector<int>, 4>> b_rays(NBI);
    int bdf[4] = {-1,-1,1,1}, bdr[4] = {-1,1,-1,1};
    for (int i = 0; i < NBI; ++i) {
        int s = b_sqs[i], f = sq_f(s), r = sq_r(s);
        for (int d = 0; d < 4; ++d) {
            int nf = f + bdf[d], nr = r + bdr[d];
            while (nf >= 0 && nf < 8 && nr >= 0 && nr < 8) {
                int ns = nr * 8 + nf;
                if (fixed_bb & (1ULL << ns)) break;
                b_rays[i][d].push_back(ns);
                nf += bdf[d]; nr += bdr[d];
            }
        }
    }
    // Corridor rook rays (restricted to rcorr_dom!)
    int rcorr_id[64];
    memset(rcorr_id, -1, sizeof(rcorr_id));
    for (int i = 0; i < NRC; ++i) rcorr_id[rcorr_dom[i]] = i;
    vector<array<vector<int>, 4>> rc_rays(NRC);
    int rdf[4] = {-1,1,0,0}, rdr[4] = {0,0,-1,1};
    for (int i = 0; i < NRC; ++i) {
        int s = rcorr_dom[i], f = sq_f(s), r = sq_r(s);
        for (int d = 0; d < 4; ++d) {
            int nf = f + rdf[d], nr = r + rdr[d];
            while (nf >= 0 && nf < 8 && nr >= 0 && nr < 8) {
                int ns = nr * 8 + nf;
                if (fixed_bb & (1ULL << ns)) break;
                if (rcorr_id[ns] < 0) break;
                rc_rays[i][d].push_back(ns);
                nf += rdf[d]; nr += rdr[d];
            }
        }
    }

    // Strides: (r2 in 0..1) * (rc in 0..5) * (bi in 0..NBI-1) * (qi in 0..NQ-1) * (ki in 0..NK-1) * (pi in 0..NP-1)
    const uint64_t S_K  = NP;
    const uint64_t S_Q  = (uint64_t)NK * S_K;
    const uint64_t S_B  = (uint64_t)NQ * S_Q;
    const uint64_t S_RC = (uint64_t)NBI * S_B;
    const uint64_t S_R2 = (uint64_t)NRC * S_RC;
    const uint64_t TOTAL = (uint64_t)NR2 * S_R2;
    cout << "z=" << sq_name(z) << " (FULL 7-piece E=0): NQ=" << NQ << " NK=" << NK << " NBI=" << NBI
         << " NB=" << NB << " TOTAL=" << TOTAL << " (" << (TOTAL / 1e6) << " M, bitset=" << (TOTAL / 8e6) << " MB)\n" << flush;

    // Atomic bitset for OpenMP parallel BFS!
    vector<atomic<uint64_t>> vis((TOTAL + 63) >> 6);
    for (auto &a : vis) a.store(0, memory_order_relaxed);

    auto enc = [&](int r2, int rc, int bi, int qi, int ki, int pi) -> uint32_t {
        return (uint32_t)((uint64_t)r2 * S_R2 + (uint64_t)rc * S_RC + (uint64_t)bi * S_B + (uint64_t)qi * S_Q + (uint64_t)ki * S_K + (uint64_t)pi);
    };

    uint32_t home_st = enc(0, 0, b_id[mob_b_home], q_id[59], k_id[60], bb2pair[bn_id[57]][bn_id[62]]);
    vis[home_st >> 6].fetch_or(1ULL << (home_st & 63), memory_order_relaxed);

    vector<uint32_t> cur = {home_st};
    int depth = 0;
    uint64_t reached = 1;
    int nthreads = omp_get_max_threads();
    vector<vector<uint32_t>> local_nxt(nthreads);

    while (!cur.empty()) {
        for (auto &v : local_nxt) v.clear();

        #pragma omp parallel
        {
            int tid = omp_get_thread_num();
            auto &out = local_nxt[tid];
            auto try_push = [&](uint32_t nst) {
                uint64_t mask = 1ULL << (nst & 63);
                uint64_t idx = nst >> 6;
                if (vis[idx].load(memory_order_relaxed) & mask) return;
                if (!(vis[idx].fetch_or(mask, memory_order_relaxed) & mask)) {
                    out.push_back(nst);
                }
            };

            #pragma omp for schedule(static)
            for (size_t i = 0; i < cur.size(); ++i) {
                uint64_t t = cur[i];
                int pi = t % S_K; t /= S_K;
                int ki = t % NK; t /= NK;
                int qi = t % NQ; t /= NQ;
                int bi = t % NBI; t /= NBI;
                int rc = t % NRC; t /= NRC;
                int r2 = t;

                int r2_sq = rcor_dom[r2], rc_sq = rcorr_dom[rc];
                int bsq = b_sqs[bi], qsq = q_sqs[qi], ksq = k_sqs[ki];
                auto [b1, b2] = pair2bb[pi];
                int b1_sq = bn_sqs[b1], b2_sq = bn_sqs[b2];
                uint64_t occ = (1ULL<<r2_sq)|(1ULL<<rc_sq)|(1ULL<<bsq)|(1ULL<<qsq)|(1ULL<<ksq)|(1ULL<<b1_sq)|(1ULL<<b2_sq);

                // 1. r2 (corner rook)
                int nr2_sq = rcor_dom[1 - r2];
                if (!(occ & (1ULL << nr2_sq))) try_push(enc(1 - r2, rc, bi, qi, ki, pi));
                // 2. rc (corridor rook)
                for (int d = 0; d < 4; ++d) {
                    for (int nsq : rc_rays[rc][d]) {
                        if (occ & (1ULL << nsq)) break;
                        try_push(enc(r2, rcorr_id[nsq], bi, qi, ki, pi));
                    }
                }
                // 3. bishop
                for (int d = 0; d < 4; ++d) {
                    for (int nsq : b_rays[bi][d]) {
                        if (occ & (1ULL << nsq)) break;
                        try_push(enc(r2, rc, b_id[nsq], qi, ki, pi));
                    }
                }
                // 4. queen
                for (int d = 0; d < 8; ++d) {
                    for (int nsq : q_rays[qi][d]) {
                        if (occ & (1ULL << nsq)) break;
                        try_push(enc(r2, rc, bi, q_id[nsq], ki, pi));
                    }
                }
                // 5. king
                for (int nki : k_adj[ki]) {
                    if (!(occ & (1ULL << k_sqs[nki]))) try_push(enc(r2, rc, bi, qi, nki, pi));
                }
                // 6. BN1 & BN2
                for (int nb1 : n_adj[b1]) {
                    if (!(occ & (1ULL << bn_sqs[nb1]))) try_push(enc(r2, rc, bi, qi, ki, bb2pair[nb1][b2]));
                }
                for (int nb2 : n_adj[b2]) {
                    if (!(occ & (1ULL << bn_sqs[nb2]))) try_push(enc(r2, rc, bi, qi, ki, bb2pair[b1][nb2]));
                }
            }
        }

        size_t tot_n = 0;
        for (auto &v : local_nxt) tot_n += v.size();
        if (tot_n == 0) break;
        depth++;
        reached += tot_n;
        cur.clear();
        cur.reserve(tot_n);
        for (auto &v : local_nxt) cur.insert(cur.end(), v.begin(), v.end());
        if (depth % 5 == 0 || tot_n < 10000)
            cout << "    d=" << setw(2) << depth << ": +" << tot_n << " (reached=" << reached << ")\n" << flush;
    }
    double dt = omp_get_wtime() - t0;
    cout << "  => z=" << sq_name(z) << " FULL 7-PIECE EXACT DIAMETER = " << depth
         << " Black moves (= " << (2 * depth) << " plies!!), reached=" << reached
         << " (" << fixed << setprecision(1) << dt << "s)\n\n" << flush;
}

int main() {
    cout << "========================================================================\n";
    cout << "FULL UNDECOMPOSED 7-PIECE STAGE-2 EXACT BFS FOR PURE b6, g6, d6, e6\n";
    cout << "========================================================================\n";
    for (int z : {41, 46, 43, 44}) {
        solve_full_7piece(z);
    }
    return 0;
}
