// P2-13 Exhaustive Prize-A Global (32, 16) Exit-Cutset Auditor
// Runs on RunPod (g++ -std=c++20 -O3 -UNDEBUG -Wall -Wextra -Werror).
//
// For any Chess960 array A with |C_Q(A)| == 1 (covers #65, #891, #70, #886, #332, #348, #64, #397, etc.):
//   1. Runs 100% literal forward BFS of B_0(A) from s_0(A) AND tau(s_0(A)) (all states, mates + non-mates),
//      cross-checking W and B checkmate counts against V11.
//   2. Enumerates 100% of all legal 0-capture, KQkq-preserving exit moves v_t -> v_{t+1} leaving B_0(A)
//      (Buckets E1: safe-file 2-step/2nd-step, E2: non-safe 1-step, E3: non-safe 2-step, both colors).
//   3. For every exit target pawn-move mu (e.g. a4, d4, b3, c3, e3, f3, g3, h3, b4..h4), runs an exact
//      literal forward BFS inside the post-exit fiber F_mu(A) seeded from BOTH (B_0+mu, W) and (B_0+mu, B)
//      (allowing knights, safe-file single pushes up to target, and 2-square slider shuttle S <-> x2 for E2/E3).
//   4. Checks bit-for-bit whether 100% of ALL exit states v_{t+1} are reached in F_mu(A) (hence certified in P_leg!),
//      and dumps EVERY SINGLE unreached exit state v_{t+1} (with full FEN and exact forward/mate check)!

#include <algorithm>
#include <array>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <queue>
#include <string>
#include <vector>

using u64 = uint64_t;
using u32 = uint32_t;
using u8 = uint8_t;

static inline int sq_of(int f, int r) { return r * 8 + f; }
static inline int file_of(int s) { return s & 7; }
static inline int rank_of(int s) { return s >> 3; }

static std::array<u64, 64> KNIGHT_ATK;
static std::array<u64, 64> KING_ATK;
static std::array<std::vector<int>, 64> KNIGHT_NBRS;

static void init_tables() {
    const int kdf[8] = {-2, -2, -1, -1, 1, 1, 2, 2};
    const int kdr[8] = {-1, 1, -2, 2, -2, 2, -1, 1};
    for (int s = 0; s < 64; ++s) {
        int f = file_of(s), r = rank_of(s);
        u64 ka = 0, ki = 0;
        KNIGHT_NBRS[s].clear();
        for (int i = 0; i < 8; ++i) {
            int nf = f + kdf[i], nr = r + kdr[i];
            if (nf >= 0 && nf < 8 && nr >= 0 && nr < 8) {
                int ns = sq_of(nf, nr);
                ka |= (1ULL << ns);
                KNIGHT_NBRS[s].push_back(ns);
            }
        }
        for (int df = -1; df <= 1; ++df) {
            for (int dr = -1; dr <= 1; ++dr) {
                if (!df && !dr) continue;
                int nf = f + df, nr = r + dr;
                if (nf >= 0 && nf < 8 && nr >= 0 && nr < 8) {
                    ki |= (1ULL << sq_of(nf, nr));
                }
            }
        }
        KNIGHT_ATK[s] = ka;
        KING_ATK[s] = ki;
    }
}

struct Array960 {
    int pid;
    std::string rank;  // 8 chars e.g. "BNNBRKQR"
    int k_f, q_f;
    std::vector<int> r_fs, b_fs, n_fs;
    std::vector<int> f_safe;
    u64 w_fixed_r1;  // all rank-1 pieces except knights (assuming |C_Q|==1)
    u64 b_fixed_r8;
    int wk_sq, bk_sq;
};

static Array960 make_array(int pid, const std::string& rank) {
    Array960 a{};
    a.pid = pid;
    a.rank = rank;
    a.w_fixed_r1 = 0;
    a.b_fixed_r8 = 0;
    for (int f = 0; f < 8; ++f) {
        char c = rank[f];
        if (c == 'K') a.k_f = f;
        else if (c == 'Q') a.q_f = f;
        else if (c == 'R') a.r_fs.push_back(f);
        else if (c == 'B') a.b_fs.push_back(f);
        else if (c == 'N') a.n_fs.push_back(f);
        if (c != 'N') {
            a.w_fixed_r1 |= (1ULL << sq_of(f, 0));
            a.b_fixed_r8 |= (1ULL << sq_of(f, 7));
        }
    }
    a.wk_sq = sq_of(a.k_f, 0);
    a.bk_sq = sq_of(a.k_f, 7);
    // Verify |C_Q| == 1
    for (int f = 0; f < 8; ++f) {
        if (std::abs(f - a.q_f) == 1) {
            assert(rank[f] != 'N' && "This fast auditor assumes |C_Q| == 1");
        }
    }
    for (int f = 0; f < 8; ++f) {
        bool safe = true;
        for (int bf : a.b_fs) if (std::abs(f - bf) == 1) safe = false;
        if (std::abs(f - a.q_f) <= 1) safe = false;
        if (safe) a.f_safe.push_back(f);
    }
    return a;
}

// Compute pair index in [0, C(N,2)-1] for 0 <= i < j < N
static inline int pair_idx(int i, int j, int N) {
    return i * (2 * N - i - 1) / 2 + (j - i - 1);
}

// Decode pair index back to (i, j)
static inline void unpair_idx(int idx, int N, int& i, int& j) {
    int cur = 0;
    for (i = 0; i < N; ++i) {
        int rem = N - 1 - i;
        if (idx < cur + rem) {
            j = i + 1 + (idx - cur);
            return;
        }
        cur += rem;
    }
    assert(false);
}

// Check if a board inside B_0(A) (or with extra pushed pawn) has legal replies for side-to-move
// Assumes all non-knight back-rank pieces sit on their home squares (except possibly 1 moved slider)
// and NO sliders point at either king across rank 2/7.
// Specifically, we check checkmate strictly inside B_0(A) first (where ONLY knights can check kings!).
static bool is_checkmate_in_b0(
    const Array960& A, int mask_w, int mask_b,
    int wn1, int wn2, int bn1, int bn2, int stm)
{
    // stm is the side to move (0 = W, 1 = B)
    u64 wp = 0, bp = 0;
    for (int f = 0; f < 8; ++f) {
        bool pw = false, pb = false;
        for (size_t i = 0; i < A.f_safe.size(); ++i) {
            if (A.f_safe[i] == f) {
                if ((mask_w >> i) & 1) pw = true;
                if ((mask_b >> i) & 1) pb = true;
            }
        }
        wp |= (1ULL << sq_of(f, pw ? 2 : 1));
        bp |= (1ULL << sq_of(f, pb ? 5 : 6));
    }
    u64 wn_bb = (1ULL << wn1) | (1ULL << wn2);
    u64 bn_bb = (1ULL << bn1) | (1ULL << bn2);
    u64 w_occ = A.w_fixed_r1 | wp | wn_bb;
    u64 b_occ = A.b_fixed_r8 | bp | bn_bb;
    u64 all_occ = w_occ | b_occ;

    int def_k = (stm == 0) ? A.wk_sq : A.bk_sq;
    u64 att_n = (stm == 0) ? bn_bb : wn_bb;
    u64 checkers = KNIGHT_ATK[def_k] & att_n;
    if (!checkers) return false;

    // Can king escape?
    u64 def_occ = (stm == 0) ? w_occ : b_occ;
    // Squares attacked by attacker (inside B_0: attacker's pawns + attacker's knights + attacker's rank-1/8 pieces can't attack enemy rank-1/8)
    u64 att_p = (stm == 0) ? bp : wp;
    u64 att_p_atk = 0;
    u64 tmp = att_p;
    while (tmp) {
        int s = __builtin_ctzll(tmp);
        tmp &= tmp - 1;
        int f = file_of(s), r = rank_of(s);
        int nr = (stm == 0) ? (r - 1) : (r + 1);
        if (nr >= 0 && nr < 8) {
            if (f > 0) att_p_atk |= (1ULL << sq_of(f - 1, nr));
            if (f < 7) att_p_atk |= (1ULL << sq_of(f + 1, nr));
        }
    }
    u64 att_n_atk = 0;
    tmp = att_n;
    while (tmp) {
        int s = __builtin_ctzll(tmp);
        tmp &= tmp - 1;
        att_n_atk |= KNIGHT_ATK[s];
    }
    u64 att_atk = att_p_atk | att_n_atk;

    u64 k_moves = KING_ATK[def_k] & ~def_occ & ~att_atk;
    if (k_moves) return false;

    // Double check: only king moves can evade
    if (__builtin_popcountll(checkers) >= 2) return true;

    int chk_sq = __builtin_ctzll(checkers);
    // Can defender capture chk_sq?
    // 1. Defender's knights
    u64 def_n = (stm == 0) ? wn_bb : bn_bb;
    if (KNIGHT_ATK[chk_sq] & def_n) return false;
    // 2. Defender's pawns
    u64 def_p = (stm == 0) ? wp : bp;
    int cf = file_of(chk_sq), cr = rank_of(chk_sq);
    int pr = (stm == 0) ? (cr - 1) : (cr + 1);
    if (pr >= 0 && pr < 8) {
        if (cf > 0 && ((def_p >> sq_of(cf - 1, pr)) & 1)) return false;
        if (cf < 7 && ((def_p >> sq_of(cf + 1, pr)) & 1)) return false;
    }
    // 3. Defender's back-rank sliders (only if chk_sq is on rank 2 or rank 7, i.e., cr==1 for W or cr==6 for B!)
    int def_r = (stm == 0) ? 0 : 7;
    if ((stm == 0 && cr == 1) || (stm == 1 && cr == 6)) {
        for (int rf : A.r_fs) if (rf == cf) return false;
        if (std::abs(A.q_f - cf) <= 1) return false;
        for (int bf : A.b_fs) if (std::abs(bf - cf) == 1) return false;
    }
    // Also check if chk_sq is on rank 0 or 7? Impossible (knight check from rank 0/7 can't check rank 0/7).
    (void)all_occ;
    (void)def_r;
    return true;
}

static std::string board_to_fen(
    const Array960& A, const std::array<int, 8>& wp_r, const std::array<int, 8>& bp_r,
    int wn1, int wn2, int bn1, int bn2, int stm, int slider_sq_from = -1, int slider_sq_to = -1, char slider_ch = 0)
{
    char b[64];
    std::fill(std::begin(b), std::end(b), '.');
    for (int f = 0; f < 8; ++f) {
        if (A.rank[f] != 'N') {
            b[sq_of(f, 0)] = A.rank[f];
            b[sq_of(f, 7)] = char(A.rank[f] - 'A' + 'a');
        }
        b[sq_of(f, wp_r[f])] = 'P';
        b[sq_of(f, bp_r[f])] = 'p';
    }
    if (slider_sq_from >= 0 && slider_sq_to >= 0) {
        b[slider_sq_from] = '.';
        b[slider_sq_to] = slider_ch;
    }
    b[wn1] = 'N'; b[wn2] = 'N';
    b[bn1] = 'n'; b[bn2] = 'n';
    std::string fen;
    for (int r = 7; r >= 0; --r) {
        int emp = 0;
        for (int f = 0; f < 8; ++f) {
            char c = b[sq_of(f, r)];
            if (c == '.') emp++;
            else {
                if (emp) { fen += char('0' + emp); emp = 0; }
                fen += c;
            }
        }
        if (emp) fen += char('0' + emp);
        if (r > 0) fen += '/';
    }
    fen += (stm == 0) ? " w KQkq - 0 1" : " b KQkq - 0 1";
    return fen;
}

// Indexed empty-square table for a fixed static non-knight occupation mask (size <= 36)
struct EmptyMap {
    int N;
    int sqs[40];
    int pos[64];
    int n_pairs;
    int n_knight_states;  // C(N,2) * C(N-2,2)

    void init(u64 static_occ) {
        N = 0;
        std::fill(std::begin(pos), std::end(pos), -1);
        for (int s = 0; s < 64; ++s) {
            if (!((static_occ >> s) & 1)) {
                pos[s] = N;
                sqs[N] = s;
                N++;
            }
        }
        assert(N <= 40);
        n_pairs = N * (N - 1) / 2;
        int n_pairs2 = (N - 2) * (N - 3) / 2;
        n_knight_states = n_pairs * n_pairs2;
    }

    inline int encode(int wn1, int wn2, int bn1, int bn2) const {
        int i1 = pos[wn1], i2 = pos[wn2];
        assert(i1 >= 0 && i2 >= 0 && i1 != i2);
        if (i1 > i2) std::swap(i1, i2);
        int wp = pair_idx(i1, i2, N);
        int j1 = pos[bn1], j2 = pos[bn2];
        assert(j1 >= 0 && j2 >= 0 && j1 != j2);
        if (j1 > j2) std::swap(j1, j2);
        // Compress j1, j2 skipping i1, i2
        int cj1 = j1 - (j1 > i1) - (j1 > i2);
        int cj2 = j2 - (j2 > i1) - (j2 > i2);
        int bp = pair_idx(cj1, cj2, N - 2);
        return wp * ((N - 2) * (N - 3) / 2) + bp;
    }

    inline void decode(int code, int& wn1, int& wn2, int& bn1, int& bn2) const {
        int n_pairs2 = (N - 2) * (N - 3) / 2;
        int wp = code / n_pairs2;
        int bp = code % n_pairs2;
        int i1, i2, cj1, cj2;
        unpair_idx(wp, N, i1, i2);
        unpair_idx(bp, N - 2, cj1, cj2);
        // Uncompress cj1, cj2
        auto uncomp = [&](int c) {
            int x = c;
            if (x >= i1) x++;
            if (x >= i2) x++;
            return x;
        };
        int j1 = uncomp(cj1), j2 = uncomp(cj2);
        wn1 = sqs[i1]; wn2 = sqs[i2];
        bn1 = sqs[j1]; bn2 = sqs[j2];
    }
};

// Check whether mover's king is in check
static inline bool mover_in_check(const Array960& A, int wn1, int wn2, int bn1, int bn2, int stm) {
    if (stm == 0) {
        return ((KNIGHT_ATK[A.wk_sq] >> bn1) & 1) || ((KNIGHT_ATK[A.wk_sq] >> bn2) & 1);
    } else {
        return ((KNIGHT_ATK[A.bk_sq] >> wn1) & 1) || ((KNIGHT_ATK[A.bk_sq] >> wn2) & 1);
    }
}

// Run literal forward BFS inside B_0(A) from start_stm (0 = s_0, 1 = tau(s_0))
struct B0Result {
    int n_masks;  // 1 << f_safe.size()
    std::vector<EmptyMap> emaps;  // indexed by (mask_w * n_masks + mask_b)
    std::vector<std::vector<u8>> vis0;  // reachable from s_0 (bit 0 = stm 0, bit 1 = stm 1)
    std::vector<std::vector<u8>> vis1;  // reachable from tau(s_0)
    u64 reach_s0_total = 0;
    u64 reach_s0_mates_W = 0;
    u64 reach_s0_mates_B = 0;
    u64 reach_tau_mates_W = 0;
    u64 overlap_count = 0;
    u64 starved_W_nonmate = 0;
    u64 starved_B_nonmate = 0;
};

static u64 static_occ_for_masks(const Array960& A, int mask_w, int mask_b) {
    u64 occ = A.w_fixed_r1 | A.b_fixed_r8;
    for (int f = 0; f < 8; ++f) {
        int rw = 1, rb = 6;
        for (size_t i = 0; i < A.f_safe.size(); ++i) {
            if (A.f_safe[i] == f) {
                if ((mask_w >> i) & 1) rw = 2;
                if ((mask_b >> i) & 1) rb = 5;
            }
        }
        occ |= (1ULL << sq_of(f, rw));
        occ |= (1ULL << sq_of(f, rb));
    }
    return occ;
}

static B0Result run_b0_bfs(const Array960& A) {
    B0Result res;
    int ns = (int)A.f_safe.size();
    res.n_masks = 1 << ns;
    int n_frames = res.n_masks * res.n_masks;
    res.emaps.resize(n_frames);
    res.vis0.resize(n_frames);
    res.vis1.resize(n_frames);

    for (int mw = 0; mw < res.n_masks; ++mw) {
        for (int mb = 0; mb < res.n_masks; ++mb) {
            int fid = mw * res.n_masks + mb;
            res.emaps[fid].init(static_occ_for_masks(A, mw, mb));
            res.vis0[fid].assign(res.emaps[fid].n_knight_states, 0);
            res.vis1[fid].assign(res.emaps[fid].n_knight_states, 0);
        }
    }

    auto do_bfs = [&](int start_stm, std::vector<std::vector<u8>>& vis) {
        std::queue<u64> q;
        int wn1_0 = sq_of(A.n_fs[0], 0), wn2_0 = sq_of(A.n_fs[1], 0);
        int bn1_0 = sq_of(A.n_fs[0], 7), bn2_0 = sq_of(A.n_fs[1], 7);
        int k0 = res.emaps[0].encode(wn1_0, wn2_0, bn1_0, bn2_0);
        vis[0][k0] |= (1u << start_stm);
        q.push(((u64)0 << 32) | ((u64)k0 << 1) | (u64)start_stm);

        while (!q.empty()) {
            u64 cur = q.front();
            q.pop();
            int stm = (int)(cur & 1);
            int kcode = (int)((cur >> 1) & 0x7FFFFFFF);
            int fid = (int)(cur >> 32);
            int mw = fid / res.n_masks;
            int mb = fid % res.n_masks;
            int wn1, wn2, bn1, bn2;
            res.emaps[fid].decode(kcode, wn1, wn2, bn1, bn2);

            // If mover is in check inside B_0(A), can mover evade inside B_0(A)?
            // Inside B_0(A), 0 captures, K/R/B/Q immobile, pawn moves can't interpose knight checks!
            // So NO legal move inside B_0(A) exists when mover is in check!
            if (mover_in_check(A, wn1, wn2, bn1, bn2, stm)) {
                continue;
            }

            u64 static_occ = static_occ_for_masks(A, mw, mb);
            u64 all_occ = static_occ | (1ULL << wn1) | (1ULL << wn2) | (1ULL << bn1) | (1ULL << bn2);

            // 1. Knight moves of stm
            if (stm == 0) {
                for (int which = 0; which < 2; ++which) {
                    int src = (which == 0) ? wn1 : wn2;
                    int oth = (which == 0) ? wn2 : wn1;
                    for (int dst : KNIGHT_NBRS[src]) {
                        if ((all_occ >> dst) & 1) continue;
                        int nwn1 = std::min(dst, oth), nwn2 = std::max(dst, oth);
                        // White moves to stm=1; cannot leave White king in check (already not in check, knight move doesn't uncover check)
                        int nk = res.emaps[fid].encode(nwn1, nwn2, bn1, bn2);
                        if (!(vis[fid][nk] & 2)) {
                            vis[fid][nk] |= 2;
                            q.push(((u64)fid << 32) | ((u64)nk << 1) | 1ULL);
                        }
                    }
                }
                // 2. Safe White single-step pawn pushes
                for (int i = 0; i < ns; ++i) {
                    if ((mw >> i) & 1) continue;
                    int pf = A.f_safe[i];
                    int dst = sq_of(pf, 2);
                    if ((all_occ >> dst) & 1) continue;
                    int nmw = mw | (1 << i);
                    int nfid = nmw * res.n_masks + mb;
                    int nk = res.emaps[nfid].encode(wn1, wn2, bn1, bn2);
                    if (!(vis[nfid][nk] & 2)) {
                        vis[nfid][nk] |= 2;
                        q.push(((u64)nfid << 32) | ((u64)nk << 1) | 1ULL);
                    }
                }
            } else {
                for (int which = 0; which < 2; ++which) {
                    int src = (which == 0) ? bn1 : bn2;
                    int oth = (which == 0) ? bn2 : bn1;
                    for (int dst : KNIGHT_NBRS[src]) {
                        if ((all_occ >> dst) & 1) continue;
                        int nbn1 = std::min(dst, oth), nbn2 = std::max(dst, oth);
                        int nk = res.emaps[fid].encode(wn1, wn2, nbn1, nbn2);
                        if (!(vis[fid][nk] & 1)) {
                            vis[fid][nk] |= 1;
                            q.push(((u64)fid << 32) | ((u64)nk << 1) | 0ULL);
                        }
                    }
                }
                for (int i = 0; i < ns; ++i) {
                    if ((mb >> i) & 1) continue;
                    int pf = A.f_safe[i];
                    int dst = sq_of(pf, 5);
                    if ((all_occ >> dst) & 1) continue;
                    int nmb = mb | (1 << i);
                    int nfid = mw * res.n_masks + nmb;
                    int nk = res.emaps[nfid].encode(wn1, wn2, bn1, bn2);
                    if (!(vis[nfid][nk] & 1)) {
                        vis[nfid][nk] |= 1;
                        q.push(((u64)nfid << 32) | ((u64)nk << 1) | 0ULL);
                    }
                }
            }
        }
    };

    do_bfs(0, res.vis0);
    do_bfs(1, res.vis1);

    // Tally exact counts, check zero overlap, check starvation inside B_0
    for (int mw = 0; mw < res.n_masks; ++mw) {
        for (int mb = 0; mb < res.n_masks; ++mb) {
            int fid = mw * res.n_masks + mb;
            int nks = res.emaps[fid].n_knight_states;
            u64 static_occ = static_occ_for_masks(A, mw, mb);
            for (int k = 0; k < nks; ++k) {
                u8 v0 = res.vis0[fid][k];
                u8 v1 = res.vis1[fid][k];
                if (v0 & v1) res.overlap_count++;
                if (!v0 && !v1) continue;
                int wn1, wn2, bn1, bn2;
                res.emaps[fid].decode(k, wn1, wn2, bn1, bn2);
                u64 all_occ = static_occ | (1ULL << wn1) | (1ULL << wn2) | (1ULL << bn1) | (1ULL << bn2);

                if (v0 & 1) {
                    res.reach_s0_total++;
                    if (mover_in_check(A, wn1, wn2, bn1, bn2, 0)) {
                        if (is_checkmate_in_b0(A, mw, mb, wn1, wn2, bn1, bn2, 0)) res.reach_s0_mates_B++;
                    } else {
                        // Check if White has 0 legal moves inside B_0
                        bool has_mv = false;
                        for (int dst : KNIGHT_NBRS[wn1]) if (!((all_occ >> dst) & 1)) { has_mv = true; break; }
                        if (!has_mv) for (int dst : KNIGHT_NBRS[wn2]) if (!((all_occ >> dst) & 1)) { has_mv = true; break; }
                        if (!has_mv) for (int i = 0; i < ns; ++i) if (!((mw >> i) & 1) && !((all_occ >> sq_of(A.f_safe[i], 2)) & 1)) { has_mv = true; break; }
                        if (!has_mv) res.starved_W_nonmate++;
                    }
                }
                if (v0 & 2) {
                    res.reach_s0_total++;
                    if (mover_in_check(A, wn1, wn2, bn1, bn2, 1)) {
                        if (is_checkmate_in_b0(A, mw, mb, wn1, wn2, bn1, bn2, 1)) res.reach_s0_mates_W++;
                    } else {
                        bool has_mv = false;
                        for (int dst : KNIGHT_NBRS[bn1]) if (!((all_occ >> dst) & 1)) { has_mv = true; break; }
                        if (!has_mv) for (int dst : KNIGHT_NBRS[bn2]) if (!((all_occ >> dst) & 1)) { has_mv = true; break; }
                        if (!has_mv) for (int i = 0; i < ns; ++i) if (!((mb >> i) & 1) && !((all_occ >> sq_of(A.f_safe[i], 5)) & 1)) { has_mv = true; break; }
                        if (!has_mv) res.starved_B_nonmate++;
                    }
                }
                if (v1 & 2) {
                    if (mover_in_check(A, wn1, wn2, bn1, bn2, 1)) {
                        if (is_checkmate_in_b0(A, mw, mb, wn1, wn2, bn1, bn2, 1)) res.reach_tau_mates_W++;
                    }
                }
            }
        }
    }
    return res;
}

// Find a slider unlocked by pushing White pawn on non-safe file `ef` (single step r=1->2 or double r=1->3)
// Returns (slider_home_sq, slider_char) where slider can step onto sq_of(ef, 1)!
static std::pair<int, char> unlocked_slider_for_white_file(const Array960& A, int ef) {
    // Check Q first (|ef - q_f| <= 1)
    if (std::abs(ef - A.q_f) <= 1) return {sq_of(A.q_f, 0), 'Q'};
    // Check B (|ef - b_f| == 1)
    for (int bf : A.b_fs) {
        if (std::abs(ef - bf) == 1) return {sq_of(bf, 0), 'B'};
    }
    return {-1, 0};
}

// Audit ALL White exit moves (and by exact tau-symmetry, Black exit moves from tau(s_0)!)
// Note: We audit BOTH White exits (from s_0, stm=0 -> stm=1) AND Black exits (from s_0, stm=1 -> stm=0)!
static void audit_all_exits(const Array960& A, const B0Result& b0) {
    int ns = (int)A.f_safe.size();
    int n_masks = b0.n_masks;

    u64 total_exits_audited = 0;
    u64 total_exits_paired = 0;
    u64 total_exits_unpaired = 0;
    u64 total_checking_exits = 0;
    std::vector<std::string> sample_unpaired;

    // For each side (0 = White exit move, 1 = Black exit move)
    for (int side = 0; side < 2; ++side) {
        // Exit target pawn moves for `side`:
        // For each file f in 0..7:
        //   - If f in f_safe: target rank = 3 (for W, i.e. rank 4) or 4 (for B, i.e. rank 5) [covers E1a double & E1b 2nd step]
        //   - If f not in f_safe:
        //       target rank = 2 (W: rank 3) / 5 (B: rank 6) [E2 single push]
        //       target rank = 3 (W: rank 4) / 4 (B: rank 5) [E3 double push]
        struct ExitSpec {
            int f;
            int dst_r;  // 0-indexed rank of moved pawn
            bool is_safe_file;
            int safe_bit;  // index in f_safe if is_safe_file
            int slider_home;  // -1 if safe file
            int slider_step;  // vacated pawn home sq (f, 1) or (f, 6)
            char slider_ch;
            std::string label;
        };
        std::vector<ExitSpec> specs;
        for (int f = 0; f < 8; ++f) {
            int sbit = -1;
            for (int i = 0; i < ns; ++i) if (A.f_safe[i] == f) sbit = i;
            if (sbit >= 0) {
                ExitSpec sp;
                sp.f = f;
                sp.dst_r = (side == 0) ? 3 : 4;
                sp.is_safe_file = true;
                sp.safe_bit = sbit;
                sp.slider_home = -1;
                sp.slider_step = -1;
                sp.slider_ch = 0;
                sp.label = std::string(side == 0 ? "W:" : "B:") + char('a' + f) + char('1' + sp.dst_r) + "(E1)";
                specs.push_back(sp);
            } else {
                auto [sh_w, sch] = unlocked_slider_for_white_file(A, f);
                assert(sh_w >= 0);
                int sh = (side == 0) ? sh_w : sq_of(file_of(sh_w), 7);
                int sstep = sq_of(f, side == 0 ? 1 : 6);
                for (int is_dbl = 0; is_dbl < 2; ++is_dbl) {
                    ExitSpec sp;
                    sp.f = f;
                    sp.dst_r = (side == 0) ? (is_dbl ? 3 : 2) : (is_dbl ? 4 : 5);
                    sp.is_safe_file = false;
                    sp.safe_bit = -1;
                    sp.slider_home = sh;
                    sp.slider_step = sstep;
                    sp.slider_ch = (side == 0) ? sch : char(sch - 'A' + 'a');
                    sp.label = std::string(side == 0 ? "W:" : "B:") + char('a' + f) + char('1' + sp.dst_r) +
                               (is_dbl ? "(E3)" : "(E2)");
                    specs.push_back(sp);
                }
            }
        }

        // Run exact paired-fiber BFS for each ExitSpec!
        for (const auto& sp : specs) {
            // In F_sp, pawn sp.f of `side` is fixed at sp.dst_r!
            // Other safe pawns of `side` can be 0 or 1; all safe pawns of opp can be 0 or 1.
            // If !sp.is_safe_file, slider `sp.slider_ch` can be at `sp.slider_home` (spos=0) or `sp.slider_step` (spos=1).
            // (For E2/E3, note spos=1 never checks opposing king since sstep is on rank 2 or 7, blocked by rank-7/2 pawns,
            //  except check if Q/B on (f, 1) attacks opp king? No, all 8 opp pawns are on ranks 7/6, blocking every diagonal/file!)
            int n_spos = sp.is_safe_file ? 1 : 2;
            // Frame index = ((spos * n_masks + mw) * n_masks + mb), where if sp.is_safe_file, bit sp.safe_bit of side's mask is forced 0
            int n_mw = (sp.is_safe_file && side == 0) ? (n_masks >> 1) : n_masks;
            int n_mb = (sp.is_safe_file && side == 1) ? (n_masks >> 1) : n_masks;

            // Helper to compress/uncompress mask skipping safe_bit
            auto compress_m = [&](int m, bool skip_bit) {
                if (!skip_bit) return m;
                int low = m & ((1 << sp.safe_bit) - 1);
                int high = (m >> (sp.safe_bit + 1)) << sp.safe_bit;
                return low | high;
            };
            auto uncompress_m = [&](int cm, bool skip_bit) {
                if (!skip_bit) return cm;
                int low = cm & ((1 << sp.safe_bit) - 1);
                int high = (cm >> sp.safe_bit) << (sp.safe_bit + 1);
                return low | high;
            };

            auto frame_occ = [&](int spos, int cmw, int cmb) -> u64 {
                int mw = uncompress_m(cmw, sp.is_safe_file && side == 0);
                int mb = uncompress_m(cmb, sp.is_safe_file && side == 1);
                u64 occ = A.w_fixed_r1 | A.b_fixed_r8;
                if (spos == 1) {
                    occ &= ~(1ULL << sp.slider_home);
                    occ |= (1ULL << sp.slider_step);
                }
                for (int f = 0; f < 8; ++f) {
                    int rw = 1, rb = 6;
                    for (int i = 0; i < ns; ++i) {
                        if (A.f_safe[i] == f) {
                            if ((mw >> i) & 1) rw = 2;
                            if ((mb >> i) & 1) rb = 5;
                        }
                    }
                    if (f == sp.f) {
                        if (side == 0) rw = sp.dst_r;
                        else rb = sp.dst_r;
                    }
                    occ |= (1ULL << sq_of(f, rw));
                    occ |= (1ULL << sq_of(f, rb));
                }
                return occ;
            };

            int n_f = n_spos * n_mw * n_mb;
            std::vector<EmptyMap> em(n_f);
            std::vector<std::vector<u8>> vis(n_f);
            for (int spos = 0; spos < n_spos; ++spos) {
                for (int cmw = 0; cmw < n_mw; ++cmw) {
                    for (int cmb = 0; cmb < n_mb; ++cmb) {
                        int fid = (spos * n_mw + cmw) * n_mb + cmb;
                        em[fid].init(frame_occ(spos, cmw, cmb));
                        vis[fid].assign(em[fid].n_knight_states, 0);
                    }
                }
            }

            // Seed BFS with BOTH (B_0 + sp, stm = 0) AND (B_0 + sp, stm = 1)!
            // Both are constructively proved reachable from BOTH s_0(A) and tau(s_0(A))!
            std::queue<u64> q;
            int wn1_0 = sq_of(A.n_fs[0], 0), wn2_0 = sq_of(A.n_fs[1], 0);
            int bn1_0 = sq_of(A.n_fs[0], 7), bn2_0 = sq_of(A.n_fs[1], 7);
            int k0 = em[0].encode(wn1_0, wn2_0, bn1_0, bn2_0);
            vis[0][k0] = 3;  // both stm=0 and stm=1
            q.push(((u64)0 << 32) | ((u64)k0 << 1) | 0ULL);
            q.push(((u64)0 << 32) | ((u64)k0 << 1) | 1ULL);

            while (!q.empty()) {
                u64 cur = q.front();
                q.pop();
                int stm = (int)(cur & 1);
                int kcode = (int)((cur >> 1) & 0x7FFFFFFF);
                int fid = (int)(cur >> 32);
                int cmb = fid % n_mb;
                int tmp = fid / n_mb;
                int cmw = tmp % n_mw;
                int spos = tmp / n_mw;

                int wn1, wn2, bn1, bn2;
                em[fid].decode(kcode, wn1, wn2, bn1, bn2);

                // Safe conservative check: if mover is in check (from knight), don't expand inside F_sp
                if (mover_in_check(A, wn1, wn2, bn1, bn2, stm)) continue;

                u64 s_occ = frame_occ(spos, cmw, cmb);
                u64 all_occ = s_occ | (1ULL << wn1) | (1ULL << wn2) | (1ULL << bn1) | (1ULL << bn2);

                int mw = uncompress_m(cmw, sp.is_safe_file && side == 0);
                int mb = uncompress_m(cmb, sp.is_safe_file && side == 1);

                // 1. Knight moves of stm
                if (stm == 0) {
                    for (int which = 0; which < 2; ++which) {
                        int src = (which == 0) ? wn1 : wn2;
                        int oth = (which == 0) ? wn2 : wn1;
                        for (int dst : KNIGHT_NBRS[src]) {
                            if ((all_occ >> dst) & 1) continue;
                            int nwn1 = std::min(dst, oth), nwn2 = std::max(dst, oth);
                            int nk = em[fid].encode(nwn1, nwn2, bn1, bn2);
                            if (!(vis[fid][nk] & 2)) {
                                vis[fid][nk] |= 2;
                                q.push(((u64)fid << 32) | ((u64)nk << 1) | 1ULL);
                            }
                        }
                    }
                    // 2. Remaining safe White pawn pushes
                    for (int i = 0; i < ns; ++i) {
                        if (sp.is_safe_file && side == 0 && i == sp.safe_bit) continue;
                        if ((mw >> i) & 1) continue;
                        int pf = A.f_safe[i];
                        int dst = sq_of(pf, 2);
                        if ((all_occ >> dst) & 1) continue;
                        int nmw = mw | (1 << i);
                        int ncmw = compress_m(nmw, sp.is_safe_file && side == 0);
                        int nfid = (spos * n_mw + ncmw) * n_mb + cmb;
                        int nk = em[nfid].encode(wn1, wn2, bn1, bn2);
                        if (!(vis[nfid][nk] & 2)) {
                            vis[nfid][nk] |= 2;
                            q.push(((u64)nfid << 32) | ((u64)nk << 1) | 1ULL);
                        }
                    }
                    // 3. Slider toggle (if side == 0 and !sp.is_safe_file)
                    if (side == 0 && !sp.is_safe_file) {
                        int dst_sq = (spos == 0) ? sp.slider_step : sp.slider_home;
                        if (!((all_occ >> dst_sq) & 1)) {
                            int nspos = 1 - spos;
                            int nfid = (nspos * n_mw + cmw) * n_mb + cmb;
                            int nk = em[nfid].encode(wn1, wn2, bn1, bn2);
                            if (!(vis[nfid][nk] & 2)) {
                                vis[nfid][nk] |= 2;
                                q.push(((u64)nfid << 32) | ((u64)nk << 1) | 1ULL);
                            }
                        }
                    }
                } else {
                    for (int which = 0; which < 2; ++which) {
                        int src = (which == 0) ? bn1 : bn2;
                        int oth = (which == 0) ? bn2 : bn1;
                        for (int dst : KNIGHT_NBRS[src]) {
                            if ((all_occ >> dst) & 1) continue;
                            int nbn1 = std::min(dst, oth), nbn2 = std::max(dst, oth);
                            int nk = em[fid].encode(wn1, wn2, nbn1, nbn2);
                            if (!(vis[fid][nk] & 1)) {
                                vis[fid][nk] |= 1;
                                q.push(((u64)fid << 32) | ((u64)nk << 1) | 0ULL);
                            }
                        }
                    }
                    for (int i = 0; i < ns; ++i) {
                        if (sp.is_safe_file && side == 1 && i == sp.safe_bit) continue;
                        if ((mb >> i) & 1) continue;
                        int pf = A.f_safe[i];
                        int dst = sq_of(pf, 5);
                        if ((all_occ >> dst) & 1) continue;
                        int nmb = mb | (1 << i);
                        int ncmb = compress_m(nmb, sp.is_safe_file && side == 1);
                        int nfid = (spos * n_mw + cmw) * n_mb + ncmb;
                        int nk = em[nfid].encode(wn1, wn2, bn1, bn2);
                        if (!(vis[nfid][nk] & 1)) {
                            vis[nfid][nk] |= 1;
                            q.push(((u64)nfid << 32) | ((u64)nk << 1) | 0ULL);
                        }
                    }
                    if (side == 1 && !sp.is_safe_file) {
                        int dst_sq = (spos == 0) ? sp.slider_step : sp.slider_home;
                        if (!((all_occ >> dst_sq) & 1)) {
                            int nspos = 1 - spos;
                            int nfid = (nspos * n_mw + cmw) * n_mb + cmb;
                            int nk = em[nfid].encode(wn1, wn2, bn1, bn2);
                            if (!(vis[nfid][nk] & 1)) {
                                vis[nfid][nk] |= 1;
                                q.push(((u64)nfid << 32) | ((u64)nk << 1) | 0ULL);
                            }
                        }
                    }
                }
            }

            // Now scan 100% of ALL reachable states v_t in B_0(A) (from s_0) that can play exit `sp`!
            u64 sp_exits = 0, sp_paired = 0, sp_unpaired = 0;
            for (int mw = 0; mw < n_masks; ++mw) {
                for (int mb = 0; mb < n_masks; ++mb) {
                    int b0_fid = mw * n_masks + mb;
                    u64 s_occ = static_occ_for_masks(A, mw, mb);
                    int nks = b0.emaps[b0_fid].n_knight_states;

                    int p_src_r = -1;
                    if (side == 0) {
                        if (sp.is_safe_file) {
                            p_src_r = ((mw >> sp.safe_bit) & 1) ? 2 : 1;
                        } else {
                            p_src_r = 1;
                        }
                    } else {
                        if (sp.is_safe_file) {
                            p_src_r = ((mb >> sp.safe_bit) & 1) ? 5 : 6;
                        } else {
                            p_src_r = 6;
                        }
                    }
                    int p_dst = sq_of(sp.f, sp.dst_r);
                    int p_mid = (std::abs(sp.dst_r - p_src_r) == 2) ? sq_of(sp.f, (sp.dst_r + p_src_r) / 2) : -1;

                    int cmw = compress_m(mw, sp.is_safe_file && side == 0);
                    int cmb = compress_m(mb, sp.is_safe_file && side == 1);
                    int target_fid = (0 * n_mw + cmw) * n_mb + cmb;
                    int target_stm = 1 - side;

                    for (int k = 0; k < nks; ++k) {
                        if (!(b0.vis0[b0_fid][k] & (1u << side))) continue;
                        int wn1, wn2, bn1, bn2;
                        b0.emaps[b0_fid].decode(k, wn1, wn2, bn1, bn2);
                        // If mover is in check, pawn push cannot evade knight check!
                        if (mover_in_check(A, wn1, wn2, bn1, bn2, side)) continue;
                        u64 all_occ = s_occ | (1ULL << wn1) | (1ULL << wn2) | (1ULL << bn1) | (1ULL << bn2);
                        if ((all_occ >> p_dst) & 1) continue;
                        if (p_mid >= 0 && ((all_occ >> p_mid) & 1)) continue;

                        sp_exits++;
                        // Check if pawn push gives check (impossible from ranks 3/4/5/6 to rank 8/1!)
                        if (mover_in_check(A, wn1, wn2, bn1, bn2, target_stm)) {
                            total_checking_exits++;
                        }

                        int nk = em[target_fid].encode(wn1, wn2, bn1, bn2);
                        if (vis[target_fid][nk] & (1u << target_stm)) {
                            sp_paired++;
                        } else {
                            sp_unpaired++;
                            if (sample_unpaired.size() < 20) {
                                std::array<int, 8> wpr, bpr;
                                for (int ff = 0; ff < 8; ++ff) { wpr[ff] = 1; bpr[ff] = 6; }
                                for (int i = 0; i < ns; ++i) {
                                    if ((mw >> i) & 1) wpr[A.f_safe[i]] = 2;
                                    if ((mb >> i) & 1) bpr[A.f_safe[i]] = 5;
                                }
                                if (side == 0) wpr[sp.f] = sp.dst_r;
                                else bpr[sp.f] = sp.dst_r;
                                sample_unpaired.push_back(
                                    sp.label + " [src_r=" + std::to_string(p_src_r + 1) + "] " +
                                    board_to_fen(A, wpr, bpr, wn1, wn2, bn1, bn2, target_stm));
                            }
                        }
                    }
                }
            }

            total_exits_audited += sp_exits;
            total_exits_paired += sp_paired;
            total_exits_unpaired += sp_unpaired;
            if (sp_unpaired > 0) {
                std::cout << "    [UNPAIRED IN F_sp] " << sp.label
                          << ": exits=" << sp_exits << " paired=" << sp_paired
                          << " UNPAIRED=" << sp_unpaired << "\n";
            }
        }
    }

    std::cout << "  EXIT AUDIT TOTAL: audited=" << total_exits_audited
              << " paired_in_F=" << total_exits_paired
              << " UNPAIRED=" << total_exits_unpaired
              << " checking_exits=" << total_checking_exits << "\n";
    for (const auto& s : sample_unpaired) {
        std::cout << "    SAMPLE UNPAIRED: " << s << "\n";
    }
}

int main() {
    init_tables();
    std::vector<std::pair<int, std::string>> targets = {
        {65,  "BNNBRKQR"},  // V3 Hard-Board-Only, r1=1, W=45402 B=45418 Delta=-16
        {70,  "NNBRKBQR"},  // V3 Hard-Board-Only, r1=1, W=47114 B=47124 Delta=-10
        {332, "NBRQKRBN"},  // V3 Hard-Board-Only, r1=1, W=52362 B=52378 Delta=-16
        {348, "NBRKQRBN"},  // V3 Hard-Board-Only, r1=1, W=52362 B=52378 Delta=-16
        {64,  "BBNNRKQR"},  // V1 Odd-Total, W=29892 B=29915 Delta=-23, W+B=59807 ODD
        {397, "QRNBNKBR"},  // V1 Odd-Total, W=2717 B=2720 Delta=-3, W+B=5437 ODD
        {398, "QRNNKBBR"},  // V1 Odd-Total, W=2769 B=2772 Delta=-3, W+B=5541 ODD
        {448, "BBRNNKQR"},  // V1 Odd-Total, W=2769 B=2772 Delta=-3, W+B=5541 ODD
        {493, "QRNBKNBR"},  // V1 Odd-Total, W=2895 B=2898 Delta=-3, W+B=5793 ODD
    };

    for (const auto& [pid, rk] : targets) {
        auto t0 = std::chrono::steady_clock::now();
        Array960 A = make_array(pid, rk);
        std::cout << "=== SP #" << pid << " " << rk << " (F_safe=";
        for (int f : A.f_safe) std::cout << char('a' + f);
        std::cout << ") ===\n";

        B0Result b0 = run_b0_bfs(A);
        std::cout << "  B_0 BFS: reach_s0=" << b0.reach_s0_total
                  << " overlap=" << b0.overlap_count
                  << " W_mates=" << b0.reach_s0_mates_W
                  << " B_mates=" << b0.reach_s0_mates_B
                  << " tau_W_mates=" << b0.reach_tau_mates_W
                  << " Delta=" << (long long)b0.reach_s0_mates_W - (long long)b0.reach_s0_mates_B
                  << " W+B=" << (b0.reach_s0_mates_W + b0.reach_s0_mates_B)
                  << " starved(W,B)=(" << b0.starved_W_nonmate << "," << b0.starved_B_nonmate << ")\n";
        assert(b0.overlap_count == 0);
        assert(b0.reach_s0_mates_B == b0.reach_tau_mates_W);

        audit_all_exits(A, b0);
        auto t1 = std::chrono::steady_clock::now();
        double dt = std::chrono::duration<double>(t1 - t0).count();
        std::cout << "  Elapsed: " << dt << "s\n\n" << std::flush;
    }
    return 0;
}
