// P2-13 Prize A Expanded Closure Auditor:
// Tests:
//   - V3 Hard-Board-Only (r1=1, cr=0): #332 NBRQKRBN & #348 NBRKQRBN (Delta=-16)
//     by checking E1 dual-predecessor pairing (pred_dbl in vis0 & pred_sgl in vis1 or vice versa!)
//   - V1 Odd-Total (cr=KQkq): #64 BBNNRKQR (Delta=-23, W+B=59807 ODD!),
//     #398 QRNNKBBR (Delta=-3, W+B=5541 ODD!), #448 BBRNNKQR (Delta=-3, W+B=5541 ODD!),
//     #493 QRNBKNBR (Delta=-3, W+B=5793 ODD!)
//     by adding the verified paired Check-Moat trapped-knight seed (e.g. bn@d1 for #64/#448 W:c3,
//     bn@c1 for #398/#493 W:b3) to F_sp, PLUS E1 dual-predecessor pairing!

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
using u8 = uint8_t;

static inline int sq_of(int f, int r) { return r * 8 + f; }
static inline int file_of(int s) { return s & 7; }
static inline int rank_of(int s) { return s >> 3; }

static std::array<u64, 64> KNIGHT_ATK;
static std::array<std::vector<int>, 64> KNIGHT_NBRS;

static void init_tables() {
    const int kdf[8] = {-2, -2, -1, -1, 1, 1, 2, 2};
    const int kdr[8] = {-1, 1, -2, 2, -2, 2, -1, 1};
    for (int s = 0; s < 64; ++s) {
        int f = file_of(s), r = rank_of(s);
        u64 ka = 0;
        for (int i = 0; i < 8; ++i) {
            int nf = f + kdf[i], nr = r + kdr[i];
            if (nf >= 0 && nf < 8 && nr >= 0 && nr < 8) {
                int ns = sq_of(nf, nr);
                ka |= (1ULL << ns);
                KNIGHT_NBRS[s].push_back(ns);
            }
        }
        KNIGHT_ATK[s] = ka;
    }
}

struct Array960 {
    int pid;
    std::string rank;
    int k_f, q_f;
    std::vector<int> r_fs, b_fs, n_fs, f_safe;
    u64 w_fixed_r1, b_fixed_r8;
    int wk_sq, bk_sq;
};

static Array960 make_array(int pid, const std::string& rank) {
    Array960 a{};
    a.pid = pid; a.rank = rank; a.w_fixed_r1 = 0; a.b_fixed_r8 = 0;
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
    a.wk_sq = sq_of(a.k_f, 0); a.bk_sq = sq_of(a.k_f, 7);
    for (int f = 0; f < 8; ++f) {
        bool safe = true;
        for (int bf : a.b_fs) if (std::abs(f - bf) == 1) safe = false;
        if (std::abs(f - a.q_f) <= 1) safe = false;
        if (safe) a.f_safe.push_back(f);
    }
    return a;
}

static inline int pair_idx(int i, int j, int N) { return i * (2 * N - i - 1) / 2 + (j - i - 1); }
static inline void unpair_idx(int idx, int N, int& i, int& j) {
    int cur = 0;
    for (i = 0; i < N; ++i) {
        int rem = N - 1 - i;
        if (idx < cur + rem) { j = i + 1 + (idx - cur); return; }
        cur += rem;
    }
    assert(false);
}

struct EmptyMap {
    int N; int sqs[40]; int pos[64]; int n_pairs2; int n_knight_states;
    void init(u64 static_occ) {
        N = 0; std::fill(std::begin(pos), std::end(pos), -1);
        for (int s = 0; s < 64; ++s) if (!((static_occ >> s) & 1)) { pos[s] = N; sqs[N] = s; N++; }
        n_pairs2 = (N - 2) * (N - 3) / 2;
        n_knight_states = (N * (N - 1) / 2) * n_pairs2;
    }
    inline int encode(int wn1, int wn2, int bn1, int bn2) const {
        int i1 = pos[wn1], i2 = pos[wn2]; if (i1 > i2) std::swap(i1, i2);
        int wp = pair_idx(i1, i2, N);
        int j1 = pos[bn1], j2 = pos[bn2]; if (j1 > j2) std::swap(j1, j2);
        int cj1 = j1 - (j1 > i1) - (j1 > i2);
        int cj2 = j2 - (j2 > i1) - (j2 > i2);
        return wp * n_pairs2 + pair_idx(cj1, cj2, N - 2);
    }
    inline void decode(int code, int& wn1, int& wn2, int& bn1, int& bn2) const {
        int wp = code / n_pairs2, bp = code % n_pairs2;
        int i1, i2, cj1, cj2;
        unpair_idx(wp, N, i1, i2); unpair_idx(bp, N - 2, cj1, cj2);
        int j1 = cj1 + (cj1 >= i1); if (j1 >= i2) j1++;
        int j2 = cj2 + (cj2 >= i1); if (j2 >= i2) j2++;
        wn1 = sqs[i1]; wn2 = sqs[i2]; bn1 = sqs[j1]; bn2 = sqs[j2];
    }
};

static inline bool mover_in_check(const Array960& A, int wn1, int wn2, int bn1, int bn2, int stm) {
    if (stm == 0) return ((KNIGHT_ATK[A.wk_sq] >> bn1) & 1) || ((KNIGHT_ATK[A.wk_sq] >> bn2) & 1);
    return ((KNIGHT_ATK[A.bk_sq] >> wn1) & 1) || ((KNIGHT_ATK[A.bk_sq] >> wn2) & 1);
}

static u64 static_occ_for_masks(const Array960& A, int mw, int mb) {
    u64 occ = A.w_fixed_r1 | A.b_fixed_r8;
    for (int f = 0; f < 8; ++f) {
        int rw = 1, rb = 6;
        for (size_t i = 0; i < A.f_safe.size(); ++i) {
            if (A.f_safe[i] == f) {
                if ((mw >> i) & 1) rw = 2;
                if ((mb >> i) & 1) rb = 5;
            }
        }
        occ |= (1ULL << sq_of(f, rw)) | (1ULL << sq_of(f, rb));
    }
    return occ;
}

static std::string board_to_fen(
    const Array960& A, const std::array<int, 8>& wp_r, const std::array<int, 8>& bp_r,
    int wn1, int wn2, int bn1, int bn2, int stm)
{
    char b[64]; std::fill(std::begin(b), std::end(b), '.');
    for (int f = 0; f < 8; ++f) {
        if (A.rank[f] != 'N') {
            b[sq_of(f, 0)] = A.rank[f];
            b[sq_of(f, 7)] = char(A.rank[f] - 'A' + 'a');
        }
        b[sq_of(f, wp_r[f])] = 'P';
        b[sq_of(f, bp_r[f])] = 'p';
    }
    b[wn1] = 'N'; b[wn2] = 'N'; b[bn1] = 'n'; b[bn2] = 'n';
    std::string fen;
    for (int r = 7; r >= 0; --r) {
        int emp = 0;
        for (int f = 0; f < 8; ++f) {
            char c = b[sq_of(f, r)];
            if (c == '.') emp++;
            else { if (emp) { fen += char('0' + emp); emp = 0; } fen += c; }
        }
        if (emp) fen += char('0' + emp);
        if (r > 0) fen += '/';
    }
    fen += (stm == 0) ? " w KQkq - 0 1" : " b KQkq - 0 1";
    return fen;
}

static std::pair<int, char> unlocked_slider_for_white_file(const Array960& A, int ef) {
    if (std::abs(ef - A.q_f) <= 1) return {sq_of(A.q_f, 0), 'Q'};
    for (int bf : A.b_fs) if (std::abs(ef - bf) == 1) return {sq_of(bf, 0), 'B'};
    return {-1, 0};
}

static void audit_array(int pid, const std::string& rk, int extra_e2_file_w, int extra_bn_trap_sq_w) {
    auto t0 = std::chrono::steady_clock::now();
    Array960 A = make_array(pid, rk);
    int ns = (int)A.f_safe.size();
    int n_masks = 1 << ns;
    int n_frames = n_masks * n_masks;

    std::vector<EmptyMap> b0_em(n_frames);
    std::vector<std::vector<u8>> vis0(n_frames), vis1(n_frames);
    for (int mw = 0; mw < n_masks; ++mw)
        for (int mb = 0; mb < n_masks; ++mb) {
            int fid = mw * n_masks + mb;
            b0_em[fid].init(static_occ_for_masks(A, mw, mb));
            vis0[fid].assign(b0_em[fid].n_knight_states, 0);
            vis1[fid].assign(b0_em[fid].n_knight_states, 0);
        }

    auto run_b0 = [&](int sstm, std::vector<std::vector<u8>>& vis) {
        std::queue<u64> q;
        int k0 = b0_em[0].encode(sq_of(A.n_fs[0], 0), sq_of(A.n_fs[1], 0), sq_of(A.n_fs[0], 7), sq_of(A.n_fs[1], 7));
        vis[0][k0] |= (1u << sstm);
        q.push(((u64)0 << 32) | ((u64)k0 << 1) | (u64)sstm);
        while (!q.empty()) {
            u64 cur = q.front(); q.pop();
            int stm = (int)(cur & 1), kc = (int)((cur >> 1) & 0x7FFFFFFF), fid = (int)(cur >> 32);
            int mw = fid / n_masks, mb = fid % n_masks;
            int wn1, wn2, bn1, bn2; b0_em[fid].decode(kc, wn1, wn2, bn1, bn2);
            if (mover_in_check(A, wn1, wn2, bn1, bn2, stm)) continue;
            u64 all_occ = static_occ_for_masks(A, mw, mb) | (1ULL << wn1) | (1ULL << wn2) | (1ULL << bn1) | (1ULL << bn2);
            if (stm == 0) {
                for (int w = 0; w < 2; ++w) {
                    int src = (w == 0) ? wn1 : wn2, oth = (w == 0) ? wn2 : wn1;
                    for (int dst : KNIGHT_NBRS[src]) {
                        if ((all_occ >> dst) & 1) continue;
                        int nk = b0_em[fid].encode(std::min(dst, oth), std::max(dst, oth), bn1, bn2);
                        if (!(vis[fid][nk] & 2)) { vis[fid][nk] |= 2; q.push(((u64)fid << 32) | ((u64)nk << 1) | 1ULL); }
                    }
                }
                for (int i = 0; i < ns; ++i) {
                    if ((mw >> i) & 1) continue;
                    if ((all_occ >> sq_of(A.f_safe[i], 2)) & 1) continue;
                    int nfid = (mw | (1 << i)) * n_masks + mb;
                    int nk = b0_em[nfid].encode(wn1, wn2, bn1, bn2);
                    if (!(vis[nfid][nk] & 2)) { vis[nfid][nk] |= 2; q.push(((u64)nfid << 32) | ((u64)nk << 1) | 1ULL); }
                }
            } else {
                for (int w = 0; w < 2; ++w) {
                    int src = (w == 0) ? bn1 : bn2, oth = (w == 0) ? bn2 : bn1;
                    for (int dst : KNIGHT_NBRS[src]) {
                        if ((all_occ >> dst) & 1) continue;
                        int nk = b0_em[fid].encode(wn1, wn2, std::min(dst, oth), std::max(dst, oth));
                        if (!(vis[fid][nk] & 1)) { vis[fid][nk] |= 1; q.push(((u64)fid << 32) | ((u64)nk << 1) | 0ULL); }
                    }
                }
                for (int i = 0; i < ns; ++i) {
                    if ((mb >> i) & 1) continue;
                    if ((all_occ >> sq_of(A.f_safe[i], 5)) & 1) continue;
                    int nfid = mw * n_masks + (mb | (1 << i));
                    int nk = b0_em[nfid].encode(wn1, wn2, bn1, bn2);
                    if (!(vis[nfid][nk] & 1)) { vis[nfid][nk] |= 1; q.push(((u64)nfid << 32) | ((u64)nk << 1) | 0ULL); }
                }
            }
        }
    };
    run_b0(0, vis0);
    run_b0(1, vis1);

    u64 tot_exits = 0, paired_F = 0, paired_E1_dual = 0, still_unpaired = 0;
    std::vector<std::string> residual_fens;

    for (int side = 0; side < 2; ++side) {
        struct ExitSpec {
            int f, dst_r, safe_bit, slider_home, slider_step;
            bool is_safe_file;
            std::string label;
        };
        std::vector<ExitSpec> specs;
        for (int f = 0; f < 8; ++f) {
            int sbit = -1;
            for (int i = 0; i < ns; ++i) if (A.f_safe[i] == f) sbit = i;
            if (sbit >= 0) {
                specs.push_back({f, side == 0 ? 3 : 4, sbit, -1, -1, true,
                    std::string(side == 0 ? "W:" : "B:") + char('a' + f) + char('1' + (side == 0 ? 3 : 4)) + "(E1)"});
            } else {
                auto [sh_w, sch] = unlocked_slider_for_white_file(A, f);
                (void)sch;
                int sh = (side == 0) ? sh_w : sq_of(file_of(sh_w), 7);
                int sstep = sq_of(f, side == 0 ? 1 : 6);
                for (int is_dbl = 0; is_dbl < 2; ++is_dbl) {
                    int dr = (side == 0) ? (is_dbl ? 3 : 2) : (is_dbl ? 4 : 5);
                    specs.push_back({f, dr, -1, sh, sstep, false,
                        std::string(side == 0 ? "W:" : "B:") + char('a' + f) + char('1' + dr) + (is_dbl ? "(E3)" : "(E2)")});
                }
            }
        }

        for (const auto& sp : specs) {
            int n_spos = sp.is_safe_file ? 1 : 2;
            int n_mw = (sp.is_safe_file && side == 0) ? (n_masks >> 1) : n_masks;
            int n_mb = (sp.is_safe_file && side == 1) ? (n_masks >> 1) : n_masks;
            auto comp = [&](int m, bool skip) { return !skip ? m : ((m & ((1 << sp.safe_bit) - 1)) | ((m >> (sp.safe_bit + 1)) << sp.safe_bit)); };
            auto uncomp = [&](int cm, bool skip) { return !skip ? cm : ((cm & ((1 << sp.safe_bit) - 1)) | ((cm >> sp.safe_bit) << (sp.safe_bit + 1))); };
            auto focc = [&](int spos, int cmw, int cmb) -> u64 {
                int mw = uncomp(cmw, sp.is_safe_file && side == 0);
                int mb = uncomp(cmb, sp.is_safe_file && side == 1);
                u64 occ = A.w_fixed_r1 | A.b_fixed_r8;
                if (spos == 1) { occ &= ~(1ULL << sp.slider_home); occ |= (1ULL << sp.slider_step); }
                for (int f = 0; f < 8; ++f) {
                    int rw = 1, rb = 6;
                    for (int i = 0; i < ns; ++i) if (A.f_safe[i] == f) { if ((mw >> i) & 1) rw = 2; if ((mb >> i) & 1) rb = 5; }
                    if (f == sp.f) { if (side == 0) rw = sp.dst_r; else rb = sp.dst_r; }
                    occ |= (1ULL << sq_of(f, rw)) | (1ULL << sq_of(f, rb));
                }
                return occ;
            };

            int n_f = n_spos * n_mw * n_mb;
            std::vector<EmptyMap> em(n_f);
            std::vector<std::vector<u8>> vis(n_f);
            for (int spos = 0; spos < n_spos; ++spos)
                for (int cmw = 0; cmw < n_mw; ++cmw)
                    for (int cmb = 0; cmb < n_mb; ++cmb) {
                        int fid = (spos * n_mw + cmw) * n_mb + cmb;
                        em[fid].init(focc(spos, cmw, cmb));
                        vis[fid].assign(em[fid].n_knight_states, 0);
                    }

            std::queue<u64> q;
            auto seed = [&](int wn1, int wn2, int bn1, int bn2) {
                int kc = em[0].encode(wn1, wn2, bn1, bn2);
                if (vis[0][kc] != 3) {
                    vis[0][kc] = 3;
                    q.push(((u64)0 << 32) | ((u64)kc << 1) | 0ULL);
                    q.push(((u64)0 << 32) | ((u64)kc << 1) | 1ULL);
                }
            };
            seed(sq_of(A.n_fs[0], 0), sq_of(A.n_fs[1], 0), sq_of(A.n_fs[0], 7), sq_of(A.n_fs[1], 7));

            // Extra paired seed for Check-Moat-trapped enemy knight on E2 (e.g. bn@d1 for #64 W:c3):
            if (!sp.is_safe_file && sp.f == extra_e2_file_w && extra_bn_trap_sq_w >= 0) {
                if (side == 0 && sp.dst_r == 2) {
                    // Put bn1 at extra_bn_trap_sq_w, wn1/wn2 away on a3/h3 (free), bn2 at home (other knight)
                    int w1 = sq_of(0, 2), w2 = sq_of(7, 2);
                    // Wait: make sure w1, w2 don't collide with sp.f (which is c or b)! a3 and h3 are clear!
                    int b1 = extra_bn_trap_sq_w;
                    int b2 = sq_of(A.n_fs[0], 7);
                    seed(w1, w2, b1, b2);
                } else if (side == 1 && sp.dst_r == 5) {
                    int b1 = sq_of(0, 5), b2 = sq_of(7, 5);
                    int w1 = sq_of(file_of(extra_bn_trap_sq_w), 7);
                    int w2 = sq_of(A.n_fs[0], 0);
                    seed(w1, w2, b1, b2);
                }
            }

            while (!q.empty()) {
                u64 cur = q.front(); q.pop();
                int stm = (int)(cur & 1), kc = (int)((cur >> 1) & 0x7FFFFFFF), fid = (int)(cur >> 32);
                int cmb = fid % n_mb, tmp = fid / n_mb, cmw = tmp % n_mw, spos = tmp / n_mw;
                int wn1, wn2, bn1, bn2; em[fid].decode(kc, wn1, wn2, bn1, bn2);
                if (mover_in_check(A, wn1, wn2, bn1, bn2, stm)) continue;
                u64 all_occ = focc(spos, cmw, cmb) | (1ULL << wn1) | (1ULL << wn2) | (1ULL << bn1) | (1ULL << bn2);
                int mw = uncomp(cmw, sp.is_safe_file && side == 0);
                int mb = uncomp(cmb, sp.is_safe_file && side == 1);
                if (stm == 0) {
                    for (int w = 0; w < 2; ++w) {
                        int src = (w == 0) ? wn1 : wn2, oth = (w == 0) ? wn2 : wn1;
                        for (int dst : KNIGHT_NBRS[src]) {
                            if ((all_occ >> dst) & 1) continue;
                            int nk = em[fid].encode(std::min(dst, oth), std::max(dst, oth), bn1, bn2);
                            if (!(vis[fid][nk] & 2)) { vis[fid][nk] |= 2; q.push(((u64)fid << 32) | ((u64)nk << 1) | 1ULL); }
                        }
                    }
                    for (int i = 0; i < ns; ++i) {
                        if ((sp.is_safe_file && side == 0 && i == sp.safe_bit) || ((mw >> i) & 1)) continue;
                        if ((all_occ >> sq_of(A.f_safe[i], 2)) & 1) continue;
                        int nfid = (spos * n_mw + comp(mw | (1 << i), sp.is_safe_file && side == 0)) * n_mb + cmb;
                        int nk = em[nfid].encode(wn1, wn2, bn1, bn2);
                        if (!(vis[nfid][nk] & 2)) { vis[nfid][nk] |= 2; q.push(((u64)nfid << 32) | ((u64)nk << 1) | 1ULL); }
                    }
                    if (side == 0 && !sp.is_safe_file) {
                        int dsq = (spos == 0) ? sp.slider_step : sp.slider_home;
                        if (!((all_occ >> dsq) & 1)) {
                            int nfid = ((1 - spos) * n_mw + cmw) * n_mb + cmb;
                            int nk = em[nfid].encode(wn1, wn2, bn1, bn2);
                            if (!(vis[nfid][nk] & 2)) { vis[nfid][nk] |= 2; q.push(((u64)nfid << 32) | ((u64)nk << 1) | 1ULL); }
                        }
                    }
                } else {
                    for (int w = 0; w < 2; ++w) {
                        int src = (w == 0) ? bn1 : bn2, oth = (w == 0) ? bn2 : bn1;
                        for (int dst : KNIGHT_NBRS[src]) {
                            if ((all_occ >> dst) & 1) continue;
                            int nk = em[fid].encode(wn1, wn2, std::min(dst, oth), std::max(dst, oth));
                            if (!(vis[fid][nk] & 1)) { vis[fid][nk] |= 1; q.push(((u64)fid << 32) | ((u64)nk << 1) | 0ULL); }
                        }
                    }
                    for (int i = 0; i < ns; ++i) {
                        if ((sp.is_safe_file && side == 1 && i == sp.safe_bit) || ((mb >> i) & 1)) continue;
                        if ((all_occ >> sq_of(A.f_safe[i], 5)) & 1) continue;
                        int nfid = (spos * n_mw + cmw) * n_mb + comp(mb | (1 << i), sp.is_safe_file && side == 1);
                        int nk = em[nfid].encode(wn1, wn2, bn1, bn2);
                        if (!(vis[nfid][nk] & 1)) { vis[nfid][nk] |= 1; q.push(((u64)nfid << 32) | ((u64)nk << 1) | 0ULL); }
                    }
                    if (side == 1 && !sp.is_safe_file) {
                        int dsq = (spos == 0) ? sp.slider_step : sp.slider_home;
                        if (!((all_occ >> dsq) & 1)) {
                            int nfid = ((1 - spos) * n_mw + cmw) * n_mb + cmb;
                            int nk = em[nfid].encode(wn1, wn2, bn1, bn2);
                            if (!(vis[nfid][nk] & 1)) { vis[nfid][nk] |= 1; q.push(((u64)nfid << 32) | ((u64)nk << 1) | 0ULL); }
                        }
                    }
                }
            }

            // Scan all exits
            u64 sp_unp = 0;
            for (int mw = 0; mw < n_masks; ++mw) {
                for (int mb = 0; mb < n_masks; ++mb) {
                    int b0_fid = mw * n_masks + mb;
                    u64 s_occ = static_occ_for_masks(A, mw, mb);
                    int nks = b0_em[b0_fid].n_knight_states;
                    int p_src_r = (side == 0)
                        ? (sp.is_safe_file ? (((mw >> sp.safe_bit) & 1) ? 2 : 1) : 1)
                        : (sp.is_safe_file ? (((mb >> sp.safe_bit) & 1) ? 5 : 6) : 6);
                    int p_dst = sq_of(sp.f, sp.dst_r);
                    int p_mid = (std::abs(sp.dst_r - p_src_r) == 2) ? sq_of(sp.f, (sp.dst_r + p_src_r) / 2) : -1;
                    int cmw = comp(mw, sp.is_safe_file && side == 0);
                    int cmb = comp(mb, sp.is_safe_file && side == 1);
                    int target_fid = (0 * n_mw + cmw) * n_mb + cmb;
                    int target_stm = 1 - side;

                    for (int k = 0; k < nks; ++k) {
                        if (!(vis0[b0_fid][k] & (1u << side))) continue;
                        int wn1, wn2, bn1, bn2; b0_em[b0_fid].decode(k, wn1, wn2, bn1, bn2);
                        if (mover_in_check(A, wn1, wn2, bn1, bn2, side)) continue;
                        u64 all_occ = s_occ | (1ULL << wn1) | (1ULL << wn2) | (1ULL << bn1) | (1ULL << bn2);
                        if ((all_occ >> p_dst) & 1) continue;
                        if (p_mid >= 0 && ((all_occ >> p_mid) & 1)) continue;

                        tot_exits++;
                        int nk = em[target_fid].encode(wn1, wn2, bn1, bn2);
                        if (vis[target_fid][nk] & (1u << target_stm)) {
                            paired_F++;
                            continue;
                        }
                        // Check E1 dual-predecessor pairing!
                        // If sp.is_safe_file AND the alternate source square (rank 2 vs rank 3 for W; rank 7 vs rank 6 for B) is EMPTY,
                        // check if the alternate predecessor inside B_0 is in vis1 (reachable from tau(s_0))!
                        bool dual_ok = false;
                        if (sp.is_safe_file) {
                            int alt_r = (side == 0) ? (3 - p_src_r) : (11 - p_src_r);  // 1<->2 for W; 6<->5 for B!
                            int alt_sq = sq_of(sp.f, alt_r);
                            if (!((all_occ >> alt_sq) & 1)) {
                                // Alternate predecessor flips bit sp.safe_bit of side's mask!
                                int alt_mw = (side == 0) ? (mw ^ (1 << sp.safe_bit)) : mw;
                                int alt_mb = (side == 1) ? (mb ^ (1 << sp.safe_bit)) : mb;
                                int alt_fid = alt_mw * n_masks + alt_mb;
                                int alt_k = b0_em[alt_fid].encode(wn1, wn2, bn1, bn2);
                                if (vis1[alt_fid][alt_k] & (1u << side)) {
                                    dual_ok = true;
                                }
                            }
                        }
                        if (dual_ok) {
                            paired_E1_dual++;
                        } else {
                            still_unpaired++;
                            sp_unp++;
                            if (residual_fens.size() < 15) {
                                std::array<int, 8> wpr, bpr;
                                for (int ff = 0; ff < 8; ++ff) { wpr[ff] = 1; bpr[ff] = 6; }
                                for (int i = 0; i < ns; ++i) {
                                    if ((mw >> i) & 1) wpr[A.f_safe[i]] = 2;
                                    if ((mb >> i) & 1) bpr[A.f_safe[i]] = 5;
                                }
                                if (side == 0) wpr[sp.f] = sp.dst_r; else bpr[sp.f] = sp.dst_r;
                                residual_fens.push_back(sp.label + " [src_r=" + std::to_string(p_src_r + 1) + "] " +
                                    board_to_fen(A, wpr, bpr, wn1, wn2, bn1, bn2, target_stm));
                            }
                        }
                    }
                }
            }
            if (sp_unp > 0) {
                std::cout << "    [RESIDUAL] " << sp.label << ": unp=" << sp_unp << "\n";
            }
        }
    }

    auto t1 = std::chrono::steady_clock::now();
    std::cout << "SP #" << pid << " " << rk << ": tot_exits=" << tot_exits
              << " paired_F=" << paired_F << " paired_E1_dual=" << paired_E1_dual
              << " STILL_UNPAIRED=" << still_unpaired
              << " (" << std::chrono::duration<double>(t1 - t0).count() << "s)\n";
    for (const auto& s : residual_fens) std::cout << "    RESIDUAL: " << s << "\n";
    std::cout << std::flush;
}

int main() {
    init_tables();
    // V3 Hard-Board-Only (r1=1, cr=0):
    audit_array(332, "NBRQKRBN", -1, -1);
    audit_array(348, "NBRKQRBN", -1, -1);
    // V1 Odd-Total (cr=KQkq):
    audit_array(64,  "BBNNRKQR", 2, sq_of(3, 0));  // W:c3 traps bn@d1!
    audit_array(398, "QRNNKBBR", 1, sq_of(2, 0));  // W:b3 traps bn@c1!
    audit_array(448, "BBRNNKQR", 2, sq_of(3, 0));  // W:c3 traps bn@d1!
    audit_array(493, "QRNBKNBR", 1, sq_of(2, 0));  // W:b3 traps bn@c1!
    return 0;
}
