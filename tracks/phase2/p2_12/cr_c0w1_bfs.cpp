// Clean-Room Zero-Shared-Code Independent Replication #1 & #2
// Targets:
//   1. Exact C_0^{W1} (cr = 0) vampire cage: 480 strata, 16,875 frames, 2,327,464,500 boards
//      Literal directed forward topological BFS + independent __int128 closed-form cross-check
//      + exact InDeg0 GoE dump + depth >= 2 GoE check
//   2. Exact V_FEN raw-EP vs effective-EP fiber differential on R3 = C_0^{W1}:
//      Literal brute-force double-push sum over all reached states
//      + dual-scan exact A_+(R3), U_FEN^{ph,*}(R3), A_-(R3), and Theorem 3 bijection check
//
// Written 100% from scratch from mathematical specifications only.

#include <algorithm>
#include <array>
#include <atomic>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iostream>
#include <omp.h>
#include <string>
#include <vector>

using u8 = uint8_t;
using u32 = uint32_t;
using u64 = uint64_t;
using i64 = int64_t;

static inline int sq_of(int f, int r) { return (r << 3) | f; }
static inline int sq_file(int s) { return s & 7; }
static inline int sq_rank(int s) { return s >> 3; }
static inline int sq_color(int s) { return ((s >> 3) + (s & 7)) & 1; }
static inline int sq_flip(int s) { return s ^ 56; }

static std::string sq_name(int s) {
    std::string out;
    out.push_back(char('a' + sq_file(s)));
    out.push_back(char('1' + sq_rank(s)));
    return out;
}

static u64 KNIGHT_ATK[64];
static u8 KNIGHT_NBR[64][8];
static u8 KNIGHT_DEG[64];

static void init_knight_tables() {
    static const int df[8] = {-2, -2, -1, -1, 1, 1, 2, 2};
    static const int dr[8] = {-1, 1, -2, 2, -2, 2, -1, 1};
    for (int s = 0; s < 64; ++s) {
        int f = sq_file(s), r = sq_rank(s);
        u64 m = 0;
        u8 d = 0;
        for (int i = 0; i < 8; ++i) {
            int nf = f + df[i], nr = r + dr[i];
            if (nf >= 0 && nf < 8 && nr >= 0 && nr < 8) {
                int ns = sq_of(nf, nr);
                m |= (1ULL << ns);
                KNIGHT_NBR[s][d++] = u8(ns);
            }
        }
        KNIGHT_ATK[s] = m;
        KNIGHT_DEG[s] = d;
    }
}

// Four corner wings: 0=Wa1, 1=Wh1, 2=Ba8, 3=Bh8
struct WingSpec {
    int color;   // 0=W, 1=B
    int corner;  // a1, h1, a8, h8
    int adj;     // b1, g1, b8, g8
    int p_home;  // a2, h2, a7, h7
    int p_push;  // a3, h3, a6, h6
    int p_seal;  // b3, g3, b6, g6
    int p_rank4; // a4, h4, a5, h5
};

static const WingSpec WINGS[4] = {
    {0, sq_of(0, 0), sq_of(1, 0), sq_of(0, 1), sq_of(0, 2), sq_of(1, 2), sq_of(0, 3)}, // Wa1
    {0, sq_of(7, 0), sq_of(6, 0), sq_of(7, 1), sq_of(7, 2), sq_of(6, 2), sq_of(7, 3)}, // Wh1
    {1, sq_of(0, 7), sq_of(1, 7), sq_of(0, 6), sq_of(0, 5), sq_of(1, 5), sq_of(0, 4)}, // Ba8
    {1, sq_of(7, 7), sq_of(6, 7), sq_of(7, 6), sq_of(7, 5), sq_of(6, 5), sq_of(7, 4)}  // Bh8
};

static inline int wing_rook_count(int p) {
    if (p == 0) return 2;
    if (p == 1) return 3;
    return 1;
}

static inline int wing_rook_sq(int w, int p, int r) {
    if (p == 0) return (r == 0) ? WINGS[w].corner : WINGS[w].adj;
    if (p == 1) {
        if (r == 0) return WINGS[w].corner;
        if (r == 1) return WINGS[w].adj;
        return WINGS[w].p_home;
    }
    return WINGS[w].adj;
}

static inline int wing_parity(int p, int r) {
    if (p == 0) return (r == 1) ? 1 : 0;
    if (p == 1) return (r == 0) ? 1 : 0;
    return 0;
}

static inline int wing_pawn_sq(int w, int p) {
    if (p == 0) return WINGS[w].p_home;
    if (p == 1) return WINGS[w].p_push;
    return WINGS[w].p_seal;
}

// Binomial helper for small n <= 40, k <= 2
static inline u32 comb2(int n, int k) {
    if (k == 0) return 1;
    if (k == 1) return u32(n);
    if (k == 2) return u32(n * (n - 1) / 2);
    return 0;
}

// Encode sorted slots (0..n-1) of size k in {0,1,2} -> dense index
static inline u32 enc_slots(int k, int s0, int s1, int n) {
    if (k == 0) return 0;
    if (k == 1) return u32(s0);
    // s0 < s1
    return u32(s0 * n - (s0 * (s0 + 1)) / 2 + (s1 - s0 - 1));
}

// Precomputed pair decode tables for n <= 40
static u8 PAIR_S0[41][800];
static u8 PAIR_S1[41][800];

static void init_pair_tables() {
    for (int n = 0; n <= 40; ++n) {
        u32 idx = 0;
        for (int a = 0; a < n; ++a) {
            for (int b = a + 1; b < n; ++b) {
                PAIR_S0[n][idx] = u8(a);
                PAIR_S1[n][idx] = u8(b);
                assert(enc_slots(2, a, b, n) == idx);
                ++idx;
            }
        }
    }
}

struct Frame {
    u8 kW, kB;       // 0=e, 1=d
    u8 r[4];         // rook local index per wing
    u8 wk_sq, bk_sq; // king squares
    u8 mW_base;      // base parity for W (excluding free W knights)
    u8 mB_base;      // base parity for B (excluding free B knights)
    u8 n_empty;      // S
    u64 occ;         // occupied squares in frame (all pawns, bishops, queens, kings, rooks, trapped knights)
    u64 w_occ;       // white pieces in frame
    u64 b_occ;       // black pieces in frame
    u8 empty_sq[40]; // sorted empty squares
    int8_t slot_of_sq[64];
};

struct Stratum {
    int id;
    int qW, qB;
    int p[4];
    int cW, cB, tW, tB, fW, fB;
    int lvl;
    int S;
    int n_pieces; // total pieces on board
    u32 n_w_comb, n_b_comb, k_stride;
    u64 total_states; // n_frames * k_stride
    int tau_sid;
    std::vector<Frame> frames;
    // Frame index map: (kW, kB, r0, r1, r2, r3) -> frame_idx
    int frame_id_map[2][2][3][3][3][3];
    std::vector<int> tau_frame_id;
};

static std::vector<Stratum> STRATA;
static int STRAT_ID[2][2][4][4][4][4];

static u64 FIXED_BASE_W_OCC = 0;
static u64 FIXED_BASE_B_OCC = 0;

static void init_fixed_occ() {
    // 6 W interior pawns b2..g2 + 2 W bishops c1, f1
    for (int f = 1; f <= 6; ++f) FIXED_BASE_W_OCC |= (1ULL << sq_of(f, 1));
    FIXED_BASE_W_OCC |= (1ULL << sq_of(2, 0)) | (1ULL << sq_of(5, 0));
    // 6 B interior pawns b7..g7 + 2 B bishops c8, f8
    for (int f = 1; f <= 6; ++f) FIXED_BASE_B_OCC |= (1ULL << sq_of(f, 6));
    FIXED_BASE_B_OCC |= (1ULL << sq_of(2, 7)) | (1ULL << sq_of(5, 7));
}

static void build_strata_and_frames() {
    std::memset(STRAT_ID, -1, sizeof(STRAT_ID));
    STRATA.clear();

    for (int qW = 0; qW <= 1; ++qW)
    for (int qB = 0; qB <= 1; ++qB)
    for (int p0 = 0; p0 < 4; ++p0)
    for (int p1 = 0; p1 < 4; ++p1)
    for (int p2 = 0; p2 < 4; ++p2)
    for (int p3 = 0; p3 < 4; ++p3) {
        int pp[4] = {p0, p1, p2, p3};
        int cW = (p0 >= 2) + (p1 >= 2);
        int cB = (p2 >= 2) + (p3 >= 2);
        int tW = (p0 == 2) + (p1 == 2) + (p2 == 2) + (p3 == 2);
        int tB = (p0 == 3) + (p1 == 3) + (p2 == 3) + (p3 == 3);
        int nW = 2 - cB;
        int nB = 2 - cW;
        int fW = nW - tW;
        int fB = nB - tB;
        if (fW < 0 || fB < 0) continue;
        assert(cW + cB <= 2);
        assert(fW + fB == 4 - 2 * (cW + cB));

        Stratum st;
        st.id = int(STRATA.size());
        st.qW = qW; st.qB = qB;
        for (int w = 0; w < 4; ++w) st.p[w] = pp[w];
        st.cW = cW; st.cB = cB; st.tW = tW; st.tB = tB; st.fW = fW; st.fB = fB;
        st.lvl = qW + qB;
        for (int w = 0; w < 4; ++w) st.lvl += (pp[w] == 0 ? 0 : (pp[w] == 1 ? 1 : 2));
        st.S = 36 - (cW + cB) + qW + qB;
        st.n_pieces = 32 - qW - qB - cW - cB;
        st.n_w_comb = comb2(st.S, fW);
        st.n_b_comb = comb2(st.S - fW, fB);
        st.k_stride = st.n_w_comb * st.n_b_comb;

        std::memset(st.frame_id_map, -1, sizeof(st.frame_id_map));

        int trapped_W_col = 0, trapped_B_col = 0;
        for (int w = 0; w < 4; ++w) {
            if (pp[w] == 2) trapped_W_col ^= sq_color(WINGS[w].corner);
            if (pp[w] == 3) trapped_B_col ^= sq_color(WINGS[w].corner);
        }

        for (int kW = 0; kW <= qW; ++kW)
        for (int kB = 0; kB <= qB; ++kB)
        for (int r0 = 0; r0 < wing_rook_count(p0); ++r0)
        for (int r1 = 0; r1 < wing_rook_count(p1); ++r1)
        for (int r2 = 0; r2 < wing_rook_count(p2); ++r2)
        for (int r3 = 0; r3 < wing_rook_count(p3); ++r3) {
            Frame fr{};
            fr.kW = u8(kW); fr.kB = u8(kB);
            fr.r[0] = u8(r0); fr.r[1] = u8(r1); fr.r[2] = u8(r2); fr.r[3] = u8(r3);
            fr.wk_sq = u8(kW ? sq_of(3, 0) : sq_of(4, 0));
            fr.bk_sq = u8(kB ? sq_of(3, 7) : sq_of(4, 7));

            u64 wo = FIXED_BASE_W_OCC | (1ULL << fr.wk_sq);
            u64 bo = FIXED_BASE_B_OCC | (1ULL << fr.bk_sq);
            if (qW == 0) wo |= (1ULL << sq_of(3, 0));
            if (qB == 0) bo |= (1ULL << sq_of(3, 7));

            for (int w = 0; w < 4; ++w) {
                int psq = wing_pawn_sq(w, pp[w]);
                int rsq = wing_rook_sq(w, pp[w], fr.r[w]);
                if (WINGS[w].color == 0) {
                    assert(!((wo >> psq) & 1) && !((wo >> rsq) & 1));
                    wo |= (1ULL << psq) | (1ULL << rsq);
                } else {
                    assert(!((bo >> psq) & 1) && !((bo >> rsq) & 1));
                    bo |= (1ULL << psq) | (1ULL << rsq);
                }
                if (pp[w] == 2) {
                    assert(!((wo >> WINGS[w].corner) & 1) && !((bo >> WINGS[w].corner) & 1));
                    wo |= (1ULL << WINGS[w].corner);
                } else if (pp[w] == 3) {
                    assert(!((wo >> WINGS[w].corner) & 1) && !((bo >> WINGS[w].corner) & 1));
                    bo |= (1ULL << WINGS[w].corner);
                }
            }
            assert((wo & bo) == 0);
            fr.w_occ = wo;
            fr.b_occ = bo;
            fr.occ = wo | bo;

            fr.mW_base = u8(wing_parity(p0, r0) ^ wing_parity(p1, r1) ^ kW ^ trapped_W_col ^ (p3 >= 2 ? 1 : 0) ^ 1);
            fr.mB_base = u8(wing_parity(p2, r2) ^ wing_parity(p3, r3) ^ kB ^ trapped_B_col ^ (p0 >= 2 ? 1 : 0) ^ 1);

            int cnt = 0;
            for (int s = 0; s < 64; ++s) {
                if (!((fr.occ >> s) & 1)) {
                    fr.slot_of_sq[s] = int8_t(cnt);
                    fr.empty_sq[cnt++] = u8(s);
                } else {
                    fr.slot_of_sq[s] = -1;
                }
            }
            assert(cnt == st.S);
            fr.n_empty = u8(cnt);

            int fi = int(st.frames.size());
            st.frame_id_map[kW][kB][r0][r1][r2][r3] = fi;
            st.frames.push_back(fr);
        }

        st.total_states = u64(st.frames.size()) * u64(st.k_stride);
        STRAT_ID[qW][qB][p0][p1][p2][p3] = st.id;
        STRATA.push_back(std::move(st));
    }

    // Build tau_board mirrors and assert parity symmetry
    auto flip_p = [](int p) { return (p == 2) ? 3 : (p == 3 ? 2 : p); };
    u64 total_frames = 0, total_boards = 0;
    for (auto &st : STRATA) {
        total_frames += st.frames.size();
        total_boards += st.total_states;
        int tsid = STRAT_ID[st.qB][st.qW][flip_p(st.p[2])][flip_p(st.p[3])][flip_p(st.p[0])][flip_p(st.p[1])];
        assert(tsid >= 0);
        st.tau_sid = tsid;
        st.tau_frame_id.resize(st.frames.size());
        const auto &tst = STRATA[tsid];
        for (size_t fi = 0; fi < st.frames.size(); ++fi) {
            const Frame &fr = st.frames[fi];
            int tfi = tst.frame_id_map[fr.kB][fr.kW][fr.r[2]][fr.r[3]][fr.r[0]][fr.r[1]];
            assert(tfi >= 0);
            st.tau_frame_id[fi] = tfi;
            const Frame &tfr = tst.frames[tfi];
            // Check tau_board parity identity: mW(tau(B)) == mB(B)
            // Note free knights flip color by fB mod 2 for W' (= B flipped) and fW mod 2 for B' (= W flipped)
            assert((tfr.mW_base ^ (st.fB & 1)) == fr.mB_base);
            assert((tfr.mB_base ^ (st.fW & 1)) == fr.mW_base);
        }
    }

    assert(STRATA.size() == 480);
    assert(total_frames == 16875);
    assert(total_boards == 2327464500ULL);
    std::printf("Initialized C_0^{W1}: %zu strata, %llu frames, %llu candidate boards.\n",
                STRATA.size(), (unsigned long long)total_frames, (unsigned long long)total_boards);
}

// Encode free knight squares (sorted or unsorted) into dense index within frame
static inline u64 encode_state(const Stratum &st, int fi, int fW, const int *wq, int fB, const int *bq) {
    const Frame &fr = st.frames[fi];
    int ws0 = 0, ws1 = 0;
    if (fW == 1) {
        ws0 = fr.slot_of_sq[wq[0]];
        assert(ws0 >= 0);
    } else if (fW == 2) {
        ws0 = fr.slot_of_sq[wq[0]];
        ws1 = fr.slot_of_sq[wq[1]];
        assert(ws0 >= 0 && ws1 >= 0 && ws0 != ws1);
        if (ws0 > ws1) std::swap(ws0, ws1);
    }
    int bs0 = 0, bs1 = 0;
    if (fB == 1) {
        bs0 = fr.slot_of_sq[bq[0]];
        assert(bs0 >= 0);
        if (fW >= 1 && bs0 > ws0) --bs0;
        if (fW == 2 && bs0 > ws1 - 1) --bs0;
    } else if (fB == 2) {
        int a = fr.slot_of_sq[bq[0]];
        int b = fr.slot_of_sq[bq[1]];
        assert(a >= 0 && b >= 0 && a != b);
        if (a > b) std::swap(a, b);
        int ca = a - (fW >= 1 && a > ws0) - (fW == 2 && a > ws1);
        int cb = b - (fW >= 1 && b > ws0) - (fW == 2 && b > ws1);
        bs0 = ca; bs1 = cb;
    }
    u32 wi = enc_slots(fW, ws0, ws1, st.S);
    u32 bi = enc_slots(fB, bs0, bs1, st.S - fW);
    return u64(fi) * u64(st.k_stride) + u64(wi) * u64(st.n_b_comb) + u64(bi);
}

static inline void decode_state(const Stratum &st, u64 idx, int &fi, int *wq, int *bq) {
    fi = int(idx / st.k_stride);
    u32 rem = u32(idx % st.k_stride);
    u32 wi = rem / st.n_b_comb;
    u32 bi = rem % st.n_b_comb;
    const Frame &fr = st.frames[fi];
    int ws0 = 99, ws1 = 99;
    if (st.fW == 1) {
        ws0 = int(wi);
        wq[0] = fr.empty_sq[ws0];
    } else if (st.fW == 2) {
        ws0 = PAIR_S0[st.S][wi];
        ws1 = PAIR_S1[st.S][wi];
        wq[0] = fr.empty_sq[ws0];
        wq[1] = fr.empty_sq[ws1];
    }
    if (st.fB == 1) {
        int b0 = int(bi);
        if (st.fW >= 1 && b0 >= ws0) ++b0;
        if (st.fW == 2 && b0 >= ws1) ++b0;
        bq[0] = fr.empty_sq[b0];
    } else if (st.fB == 2) {
        int b0 = PAIR_S0[st.S - st.fW][bi];
        int b1 = PAIR_S1[st.S - st.fW][bi];
        if (st.fW >= 1 && b0 >= ws0) ++b0;
        if (st.fW == 2 && b0 >= ws1) ++b0;
        if (st.fW >= 1 && b1 >= ws0) ++b1;
        if (st.fW == 2 && b1 >= ws1) ++b1;
        bq[0] = fr.empty_sq[b0];
        bq[1] = fr.empty_sq[b1];
    }
}

static inline int state_stm(const Stratum &st, int fi, const int *wq, const int *bq) {
    const Frame &fr = st.frames[fi];
    int mW = fr.mW_base;
    int mB = fr.mB_base;
    for (int i = 0; i < st.fW; ++i) mW ^= sq_color(wq[i]);
    for (int i = 0; i < st.fB; ++i) mB ^= sq_color(bq[i]);
    return mW ^ mB;
}

static inline bool is_legal_and_chk(const Stratum &st, int fi, const int *wq, const int *bq, int &stm, int &chk_cnt) {
    const Frame &fr = st.frames[fi];
    stm = state_stm(st, fi, wq, bq);
    int w_on_bk = 0, b_on_wk = 0;
    u64 bk_atk = KNIGHT_ATK[fr.bk_sq];
    u64 wk_atk = KNIGHT_ATK[fr.wk_sq];
    for (int i = 0; i < st.fW; ++i) w_on_bk += int((bk_atk >> wq[i]) & 1);
    for (int i = 0; i < st.fB; ++i) b_on_wk += int((wk_atk >> bq[i]) & 1);
    if (stm == 0) {
        if (w_on_bk != 0) return false;
        chk_cnt = b_on_wk;
        return true;
    } else {
        if (b_on_wk != 0) return false;
        chk_cnt = w_on_bk;
        return true;
    }
}

// Build FEN string for any state in C_0^{W1} (or modified board)
static std::string make_fen_from_board(const char board[64], int stm, const std::string &ep = "-") {
    std::string fen;
    for (int r = 7; r >= 0; --r) {
        int empty = 0;
        for (int f = 0; f < 8; ++f) {
            char c = board[sq_of(f, r)];
            if (c == '.') {
                ++empty;
            } else {
                if (empty) { fen.push_back(char('0' + empty)); empty = 0; }
                fen.push_back(c);
            }
        }
        if (empty) fen.push_back(char('0' + empty));
        if (r > 0) fen.push_back('/');
    }
    fen += (stm == 0) ? " w - " : " b - ";
    fen += ep;
    return fen;
}

static void fill_board_chars(const Stratum &st, int fi, const int *wq, const int *bq, char board[64]) {
    std::memset(board, '.', 64);
    const Frame &fr = st.frames[fi];
    for (int f = 1; f <= 6; ++f) {
        board[sq_of(f, 1)] = 'P';
        board[sq_of(f, 6)] = 'p';
    }
    board[sq_of(2, 0)] = 'B'; board[sq_of(5, 0)] = 'B';
    board[sq_of(2, 7)] = 'b'; board[sq_of(5, 7)] = 'b';
    if (st.qW == 0) board[sq_of(3, 0)] = 'Q';
    if (st.qB == 0) board[sq_of(3, 7)] = 'q';
    board[fr.wk_sq] = 'K';
    board[fr.bk_sq] = 'k';
    for (int w = 0; w < 4; ++w) {
        board[wing_pawn_sq(w, st.p[w])] = (WINGS[w].color == 0) ? 'P' : 'p';
        board[wing_rook_sq(w, st.p[w], fr.r[w])] = (WINGS[w].color == 0) ? 'R' : 'r';
        if (st.p[w] == 2) board[WINGS[w].corner] = 'N';
        if (st.p[w] == 3) board[WINGS[w].corner] = 'n';
    }
    for (int i = 0; i < st.fW; ++i) board[wq[i]] = 'N';
    for (int i = 0; i < st.fB; ++i) board[bq[i]] = 'n';
}

static std::string state_to_fen(const Stratum &st, int fi, const int *wq, const int *bq, int stm) {
    char board[64];
    fill_board_chars(st, fi, wq, bq, board);
    return make_fen_from_board(board, stm);
}

// Global reached bitsets across all 480 strata (~291 MB total)
static std::vector<std::vector<u64>> REACHED;

static inline bool get_bit(const std::vector<u64> &bs, u64 idx) {
    return (bs[idx >> 6] >> (idx & 63)) & 1ULL;
}

static inline bool set_bit_non_atomic(std::vector<u64> &bs, u64 idx) {
    u64 &w = bs[idx >> 6];
    u64 mask = 1ULL << (idx & 63);
    if (w & mask) return false;
    w |= mask;
    return true;
}

static inline void set_bit_atomic(std::vector<u64> &bs, u64 idx) {
    std::atomic_ref<u64> w(bs[idx >> 6]);
    u64 mask = 1ULL << (idx & 63);
    if (!(w.load(std::memory_order_relaxed) & mask)) {
        w.fetch_or(mask, std::memory_order_relaxed);
    }
}

// Check if a legal state in C_0^{W1} has AT LEAST ONE legal predecessor inside C_0^{W1}
static bool has_in_cage_predecessor(const Stratum &st, int fi, const int *wq, const int *bq, int stm) {
    const Frame &fr = st.frames[fi];
    int pm = stm ^ 1; // previous mover
    u64 w_mask = 0, b_mask = 0;
    for (int i = 0; i < st.fW; ++i) w_mask |= (1ULL << wq[i]);
    for (int i = 0; i < st.fB; ++i) b_mask |= (1ULL << bq[i]);
    u64 occ = fr.occ | w_mask | b_mask;

    // 1. In-stratum free knight retraction (pm moves a free knight back to an empty square not checking opp king)
    // Wait: if stm's king is currently in check (chk_cnt == 1), ONLY the checking pm knight could have moved!
    int opp_k = (pm == 0) ? fr.bk_sq : fr.wk_sq;
    int my_k = (pm == 0) ? fr.wk_sq : fr.bk_sq;
    u64 opp_k_atk = KNIGHT_ATK[opp_k];
    u64 my_k_atk = KNIGHT_ATK[my_k];
    const int *pm_q = (pm == 0) ? wq : bq;
    int pm_f = (pm == 0) ? st.fW : st.fB;
    const int *stm_q = (stm == 0) ? wq : bq;
    int stm_f = (stm == 0) ? st.fW : st.fB;
    u64 stm_n_mask = (stm == 0) ? w_mask : b_mask;

    int chk_idx = -1;
    int chk_cnt = 0;
    for (int i = 0; i < pm_f; ++i) {
        if ((opp_k_atk >> pm_q[i]) & 1) {
            chk_idx = i;
            ++chk_cnt;
        }
    }
    if (chk_cnt >= 2) return false; // double knight check has 0 legal predecessors!

    if (chk_cnt == 1) {
        // Only the checking knight pm_q[chk_idx] could have moved (quietly, or capturing enemy queen on d8/d1? Wait: d8/d1 NEVER checks e8/d8 or e1/d1!)
        int from = pm_q[chk_idx];
        for (int j = 0; j < KNIGHT_DEG[from]; ++j) {
            int to = KNIGHT_NBR[from][j];
            if (!((occ >> to) & 1) && !((opp_k_atk >> to) & 1)) {
                return true;
            }
        }
        return false;
    }

    // Check-free (chk_cnt == 0):
    // 1a. Free knight quiet retraction OR queen-uncapture retraction (same empty-non-checking neighbor test!)
    for (int i = 0; i < pm_f; ++i) {
        int from = pm_q[i];
        for (int j = 0; j < KNIGHT_DEG[from]; ++j) {
            int to = KNIGHT_NBR[from][j];
            if (!((occ >> to) & 1) && !((opp_k_atk >> to) & 1)) {
                return true;
            }
        }
    }
    // 1b. Unsealed rook retraction of pm
    int w0 = (pm == 0) ? 0 : 2;
    for (int w = w0; w < w0 + 2; ++w) {
        int pw = st.p[w];
        int rw = fr.r[w];
        if (pw == 0) {
            int dest = (rw == 0) ? WINGS[w].adj : WINGS[w].corner;
            if (!((occ >> dest) & 1)) return true;
        } else if (pw == 1) {
            if (rw == 0) {
                if (!((occ >> WINGS[w].adj) & 1) || !((occ >> WINGS[w].p_home) & 1)) return true;
            } else {
                if (!((occ >> WINGS[w].corner) & 1)) return true;
            }
        }
    }
    // 1c. King retraction of pm (if pm's queen is dead)
    int pm_qdead = (pm == 0) ? st.qW : st.qB;
    if (pm_qdead == 1) {
        int pm_k = (pm == 0) ? fr.kW : fr.kB;
        int other_k = (pm == 0) ? (pm_k ? sq_of(4, 0) : sq_of(3, 0)) : (pm_k ? sq_of(4, 7) : sq_of(3, 7));
        if (!((occ >> other_k) & 1) && !(KNIGHT_ATK[other_k] & stm_n_mask)) {
            return true;
        }
    }
    // 1d. Edge pawn unpush (p == 1 -> 0) for pm
    for (int w = w0; w < w0 + 2; ++w) {
        if (st.p[w] == 1 && !((occ >> WINGS[w].p_home) & 1)) {
            return true;
        }
    }
    // 1e. Unsealing G3-Seal (p >= 2 -> 0) for pm
    // In v, pawn is on p_seal, rook on adj, trapped knight on corner.
    // Unsealing moves pawn p_seal -> p_home (requires p_home empty in occ!), and restores enemy knight on p_seal.
    // Enemy knight on p_seal (b3/g3/b6/g6) NEVER attacks my_k ({e1,d1}/{e8,d8})!
    for (int w = w0; w < w0 + 2; ++w) {
        if (st.p[w] >= 2 && !((occ >> WINGS[w].p_home) & 1)) {
            return true;
        }
    }
    (void)my_k_atk; (void)stm_q; (void)stm_f;
    return false;
}

// Per-stratum statistics
struct StratumStats {
    u64 legal_W = 0, legal_B = 0;
    u64 reach_W = 0, reach_B = 0;
    u64 chk_W = 0, chk_B = 0;
    u64 dbl_W = 0, dbl_B = 0;
    u64 i0_W = 0, i0_B = 0;
    u64 other_W = 0, other_B = 0;
    u64 raw_ep_W_children = 0; // WTM children (from BTM parents)
    u64 raw_ep_B_children = 0; // BTM children (from WTM parents)
    u64 eff_ep = 0;
    // Closed-form cross-check
    u64 cf_legal_W = 0, cf_legal_B = 0;
    u64 cf_chk_W = 0, cf_chk_B = 0;
    u64 cf_dbl_W = 0, cf_dbl_B = 0;
};

static std::vector<StratumStats> STATS;

// Independent O(1) per-frame closed-form combinatorial check (pure math from v06 §4.1)
static void compute_closed_form() {
    auto C = [](int n, int k) -> u64 {
        if (k < 0 || k > n) return 0;
        if (k == 0) return 1;
        if (k == 1) return u64(n);
        if (k == 2) return u64(n) * u64(n - 1) / 2;
        return 0;
    };

    for (size_t sid = 0; sid < STRATA.size(); ++sid) {
        const Stratum &st = STRATA[sid];
        StratumStats &ss = STATS[sid];
        for (size_t fi = 0; fi < st.frames.size(); ++fi) {
            const Frame &fr = st.frames[fi];
            // WK_chk and BK_chk squares
            int wk_chk[2] = {fr.kW ? sq_of(2, 2) : sq_of(3, 2), fr.kW ? sq_of(4, 2) : sq_of(5, 2)};
            int bk_chk[2] = {fr.kB ? sq_of(2, 5) : sq_of(3, 5), fr.kB ? sq_of(4, 5) : sq_of(5, 5)};
            int c_wk = sq_color(wk_chk[0]);
            int c_bk = sq_color(bk_chk[0]);
            assert(c_wk == sq_color(wk_chk[1]) && c_bk == sq_color(bk_chk[1]));
            assert(fr.slot_of_sq[wk_chk[0]] >= 0 && fr.slot_of_sq[wk_chk[1]] >= 0);
            assert(fr.slot_of_sq[bk_chk[0]] >= 0 && fr.slot_of_sq[bk_chk[1]] >= 0);

            int nD = 0, nL = 0;
            for (int i = 0; i < fr.n_empty; ++i) {
                int s = fr.empty_sq[i];
                if (s == wk_chk[0] || s == wk_chk[1] || s == bk_chk[0] || s == bk_chk[1]) continue;
                if (sq_color(s) == 0) ++nD; else ++nL;
            }
            assert(nD + nL + 4 == st.S);

            for (int w_bk = 0; w_bk <= std::min(2, st.fW); ++w_bk)
            for (int w_wk = 0; w_wk <= std::min(2, st.fW - w_bk); ++w_wk)
            for (int w_D = 0; w_D <= st.fW - w_bk - w_wk; ++w_D) {
                int w_L = st.fW - w_bk - w_wk - w_D;
                for (int b_bk = 0; b_bk <= std::min(2 - w_bk, st.fB); ++b_bk)
                for (int b_wk = 0; b_wk <= std::min(2 - w_wk, st.fB - b_bk); ++b_wk)
                for (int b_D = 0; b_D <= st.fB - b_bk - b_wk; ++b_D) {
                    int b_L = st.fB - b_bk - b_wk - b_D;
                    int mW = fr.mW_base ^ ((w_bk & 1) ? c_bk : 0) ^ ((w_wk & 1) ? c_wk : 0) ^ (w_L & 1);
                    int mB = fr.mB_base ^ ((b_bk & 1) ? c_bk : 0) ^ ((b_wk & 1) ? c_wk : 0) ^ (b_L & 1);
                    int stm = mW ^ mB;
                    if (stm == 0 && w_bk > 0) continue;
                    if (stm == 1 && b_wk > 0) continue;
                    u64 ways = C(2, w_bk) * C(2 - w_bk, b_bk)
                             * C(2, w_wk) * C(2 - w_wk, b_wk)
                             * C(nD, w_D) * C(nD - w_D, b_D)
                             * C(nL, w_L) * C(nL - w_L, b_L);
                    if (ways == 0) continue;
                    if (stm == 0) {
                        ss.cf_legal_W += ways;
                        if (b_wk == 1) ss.cf_chk_W += ways;
                        if (b_wk == 2) ss.cf_dbl_W += ways;
                    } else {
                        ss.cf_legal_B += ways;
                        if (w_bk == 1) ss.cf_chk_B += ways;
                        if (w_bk == 2) ss.cf_dbl_B += ways;
                    }
                }
            }
        }
    }
}

// Run literal directed BFS for a single stratum sid (assuming its seeds in REACHED[sid] are already set)
static void process_stratum_bfs(int sid) {
    const Stratum &st = STRATA[sid];
    auto &reached = REACHED[sid];
    const u64 n_words = (st.total_states + 63) >> 6;

    std::vector<u64> frontier = reached;
    std::vector<u64> next_frontier(n_words, 0);

    // Precompute in-stratum frame transitions for fast expansion
    // Rook moves: for each fi, color (0/1), up to 4 moves (wing, new_fi, dest_sq)
    struct RookMove { int new_fi; int dest_sq; };
    std::vector<std::array<std::vector<RookMove>, 2>> rook_moves(st.frames.size());
    std::vector<std::array<std::pair<int, int>, 2>> king_move(st.frames.size()); // (new_fi, dest_sq) or (-1,-1)

    for (size_t fi = 0; fi < st.frames.size(); ++fi) {
        const Frame &fr = st.frames[fi];
        for (int w = 0; w < 4; ++w) {
            int pw = st.p[w];
            if (pw >= 2) continue;
            int col = WINGS[w].color;
            int rw = fr.r[w];
            auto add_rm = [&](int new_r) {
                int nr[4] = {fr.r[0], fr.r[1], fr.r[2], fr.r[3]};
                nr[w] = new_r;
                int nfi = st.frame_id_map[fr.kW][fr.kB][nr[0]][nr[1]][nr[2]][nr[3]];
                assert(nfi >= 0);
                rook_moves[fi][col].push_back({nfi, wing_rook_sq(w, pw, new_r)});
            };
            if (pw == 0) {
                add_rm(rw ^ 1);
            } else { // pw == 1
                if (rw == 0) { add_rm(1); add_rm(2); }
                else { add_rm(0); }
            }
        }
        king_move[fi][0] = {-1, -1};
        king_move[fi][1] = {-1, -1};
        if (st.qW == 1) {
            int nfi = st.frame_id_map[fr.kW ^ 1][fr.kB][fr.r[0]][fr.r[1]][fr.r[2]][fr.r[3]];
            int dest = fr.kW ? sq_of(4, 0) : sq_of(3, 0);
            king_move[fi][0] = {nfi, dest};
        }
        if (st.qB == 1) {
            int nfi = st.frame_id_map[fr.kW][fr.kB ^ 1][fr.r[0]][fr.r[1]][fr.r[2]][fr.r[3]];
            int dest = fr.kB ? sq_of(4, 7) : sq_of(3, 7);
            king_move[fi][1] = {nfi, dest};
        }
    }

    // Precompute cross-stratum targets
    // 1. Edge pawn pushes p[w]: 0 -> 1
    int push_tsid[4] = {-1, -1, -1, -1};
    for (int w = 0; w < 4; ++w) {
        if (st.p[w] == 0) {
            int np[4] = {st.p[0], st.p[1], st.p[2], st.p[3]};
            np[w] = 1;
            push_tsid[w] = STRAT_ID[st.qW][st.qB][np[0]][np[1]][np[2]][np[3]];
            assert(push_tsid[w] >= 0);
        }
    }
    // 2. Queen captures qB: 0 -> 1 (by W), qW: 0 -> 1 (by B)
    int qcap_tsid[2] = {-1, -1};
    if (st.qB == 0) qcap_tsid[0] = STRAT_ID[st.qW][1][st.p[0]][st.p[1]][st.p[2]][st.p[3]];
    if (st.qW == 0) qcap_tsid[1] = STRAT_ID[1][st.qB][st.p[0]][st.p[1]][st.p[2]][st.p[3]];
    // 3. G3-Seal p[w]: 0 -> 2 (W_N trapped) or 3 (B_N trapped)
    int seal_tsid[4][2];
    for (int w = 0; w < 4; ++w) {
        seal_tsid[w][0] = seal_tsid[w][1] = -1;
        if (st.p[w] == 0) {
            int np[4] = {st.p[0], st.p[1], st.p[2], st.p[3]};
            np[w] = 2;
            seal_tsid[w][0] = STRAT_ID[st.qW][st.qB][np[0]][np[1]][np[2]][np[3]];
            np[w] = 3;
            seal_tsid[w][1] = STRAT_ID[st.qW][st.qB][np[0]][np[1]][np[2]][np[3]];
        }
    }

    int wq[2], bq[2], nwq[2], nbq[2];

    while (true) {
        bool any = false;
        std::fill(next_frontier.begin(), next_frontier.end(), 0);

        for (u64 wi = 0; wi < n_words; ++wi) {
            u64 word = frontier[wi];
            while (word) {
                int bit = __builtin_ctzll(word);
                word &= word - 1;
                u64 idx = (wi << 6) | u64(bit);
                int fi;
                decode_state(st, idx, fi, wq, bq);
                const Frame &fr = st.frames[fi];

                int stm, chk_cnt;
                bool leg = is_legal_and_chk(st, fi, wq, bq, stm, chk_cnt);
                assert(leg);
                assert(chk_cnt <= 1); // double-check can never be reached!

                u64 w_mask = 0, b_mask = 0;
                for (int i = 0; i < st.fW; ++i) w_mask |= (1ULL << wq[i]);
                for (int i = 0; i < st.fB; ++i) b_mask |= (1ULL << bq[i]);
                u64 occ = fr.occ | w_mask | b_mask;

                // --- In-stratum moves ---
                // 1. King move (legal even when chk_cnt == 1!)
                if (king_move[fi][stm].first >= 0) {
                    int nfi = king_move[fi][stm].first;
                    int dest = king_move[fi][stm].second;
                    u64 enemy_n = (stm == 0) ? b_mask : w_mask;
                    if (!((occ >> dest) & 1) && !(KNIGHT_ATK[dest] & enemy_n)) {
                        u64 nidx = encode_state(st, nfi, st.fW, wq, st.fB, bq);
                        if (set_bit_non_atomic(reached, nidx)) {
                            next_frontier[nidx >> 6] |= (1ULL << (nidx & 63));
                            any = true;
                        }
                    }
                }

                if (chk_cnt == 0) {
                    // 2. Free knight quiet moves
                    if (stm == 0) {
                        for (int i = 0; i < st.fW; ++i) {
                            int from = wq[i];
                            nwq[0] = wq[0]; nwq[1] = wq[1];
                            for (int j = 0; j < KNIGHT_DEG[from]; ++j) {
                                int to = KNIGHT_NBR[from][j];
                                if ((occ >> to) & 1) continue;
                                nwq[i] = to;
                                u64 nidx = encode_state(st, fi, st.fW, nwq, st.fB, bq);
                                if (set_bit_non_atomic(reached, nidx)) {
                                    next_frontier[nidx >> 6] |= (1ULL << (nidx & 63));
                                    any = true;
                                }
                            }
                        }
                    } else {
                        for (int i = 0; i < st.fB; ++i) {
                            int from = bq[i];
                            nbq[0] = bq[0]; nbq[1] = bq[1];
                            for (int j = 0; j < KNIGHT_DEG[from]; ++j) {
                                int to = KNIGHT_NBR[from][j];
                                if ((occ >> to) & 1) continue;
                                nbq[i] = to;
                                u64 nidx = encode_state(st, fi, st.fW, wq, st.fB, nbq);
                                if (set_bit_non_atomic(reached, nidx)) {
                                    next_frontier[nidx >> 6] |= (1ULL << (nidx & 63));
                                    any = true;
                                }
                            }
                        }
                    }

                    // 3. Unsealed rook moves
                    for (const auto &rm : rook_moves[fi][stm]) {
                        if ((occ >> rm.dest_sq) & 1) continue;
                        u64 nidx = encode_state(st, rm.new_fi, st.fW, wq, st.fB, bq);
                        if (set_bit_non_atomic(reached, nidx)) {
                            next_frontier[nidx >> 6] |= (1ULL << (nidx & 63));
                            any = true;
                        }
                    }

                    // --- Cross-stratum irreversible moves ---
                    int w_start = (stm == 0) ? 0 : 2;
                    for (int w = w_start; w < w_start + 2; ++w) {
                        if (st.p[w] != 0) continue;
                        // 4. Single edge pawn push
                        if (!((occ >> WINGS[w].p_push) & 1)) {
                            int tsid = push_tsid[w];
                            const Stratum &tst = STRATA[tsid];
                            int tfi = tst.frame_id_map[fr.kW][fr.kB][fr.r[0]][fr.r[1]][fr.r[2]][fr.r[3]];
                            assert(tfi >= 0);
                            u64 tidx = encode_state(tst, tfi, tst.fW, wq, tst.fB, bq);
                            set_bit_atomic(REACHED[tsid], tidx);
                        }
                        // 5. G3-Seal
                        if (fr.r[w] == 1) {
                            int cap_sq = WINGS[w].p_seal;
                            int cnr_sq = WINGS[w].corner;
                            u64 enemy_n = (stm == 0) ? b_mask : w_mask;
                            if ((enemy_n >> cap_sq) & 1) {
                                int trap_col = -1;
                                if ((w_mask >> cnr_sq) & 1) trap_col = 0;
                                else if ((b_mask >> cnr_sq) & 1) trap_col = 1;
                                if (trap_col >= 0) {
                                    int tsid = seal_tsid[w][trap_col];
                                    assert(tsid >= 0);
                                    const Stratum &tst = STRATA[tsid];
                                    int nr[4] = {fr.r[0], fr.r[1], fr.r[2], fr.r[3]};
                                    nr[w] = 0;
                                    int tfi = tst.frame_id_map[fr.kW][fr.kB][nr[0]][nr[1]][nr[2]][nr[3]];
                                    assert(tfi >= 0);
                                    int nw_cnt = 0, nb_cnt = 0;
                                    for (int i = 0; i < st.fW; ++i) {
                                        if (wq[i] == cnr_sq || (stm == 1 && wq[i] == cap_sq)) continue;
                                        nwq[nw_cnt++] = wq[i];
                                    }
                                    for (int i = 0; i < st.fB; ++i) {
                                        if (bq[i] == cnr_sq || (stm == 0 && bq[i] == cap_sq)) continue;
                                        nbq[nb_cnt++] = bq[i];
                                    }
                                    assert(nw_cnt == tst.fW && nb_cnt == tst.fB);
                                    u64 tidx = encode_state(tst, tfi, tst.fW, nwq, tst.fB, nbq);
                                    set_bit_atomic(REACHED[tsid], tidx);
                                }
                            }
                        }
                    }

                    // 6. Queen capture
                    if (qcap_tsid[stm] >= 0) {
                        int tsid = qcap_tsid[stm];
                        const Stratum &tst = STRATA[tsid];
                        int tfi = tst.frame_id_map[fr.kW][fr.kB][fr.r[0]][fr.r[1]][fr.r[2]][fr.r[3]];
                        assert(tfi >= 0);
                        int qsq = (stm == 0) ? sq_of(3, 7) : sq_of(3, 0);
                        if (stm == 0) {
                            for (int i = 0; i < st.fW; ++i) {
                                if ((KNIGHT_ATK[wq[i]] >> qsq) & 1) {
                                    nwq[0] = wq[0]; nwq[1] = wq[1];
                                    nwq[i] = qsq;
                                    u64 tidx = encode_state(tst, tfi, tst.fW, nwq, tst.fB, bq);
                                    set_bit_atomic(REACHED[tsid], tidx);
                                }
                            }
                        } else {
                            for (int i = 0; i < st.fB; ++i) {
                                if ((KNIGHT_ATK[bq[i]] >> qsq) & 1) {
                                    nbq[0] = bq[0]; nbq[1] = bq[1];
                                    nbq[i] = qsq;
                                    u64 tidx = encode_state(tst, tfi, tst.fW, wq, tst.fB, nbq);
                                    set_bit_atomic(REACHED[tsid], tidx);
                                }
                            }
                        }
                    }
                }
            }
        }
        if (!any) break;
        frontier.swap(next_frontier);
    }
}

// Helper for Scan A & Scan B: check if mover `pm` has ANY legal non-double-push chess retraction
// in board `y_none` OTHER THAN single-pushing the pawn at `(pf, pr)` back 1 rank!
// Note: `occ_y` is full occupancy AFTER moving pawn `(pf, p_home_r) -> (pf, pr)`.
// `w_mask, b_mask` are free knights; `st, fr` describe the PRE-double-push state `u2` (where pawn `pf` was on home rank!).
static bool has_other_non_dp_retraction(
    const Stratum &st, const Frame &fr,
    const int *wq, const int *bq,
    u64 w_mask, u64 b_mask, u64 occ_y,
    int pm, int pf, bool &possible_uncap_pawn_flag)
{
    possible_uncap_pawn_flag = false;
    int opp_k = (pm == 0) ? fr.bk_sq : fr.wk_sq;
    u64 opp_k_atk = KNIGHT_ATK[opp_k];
    const int *pm_q = (pm == 0) ? wq : bq;
    int pm_f = (pm == 0) ? st.fW : st.fB;
    u64 opp_n_mask = (pm == 0) ? b_mask : w_mask;

    // 1. Free knight retraction of pm (any empty neighbor in occ_y not checking opp_k)
    for (int i = 0; i < pm_f; ++i) {
        int from = pm_q[i];
        for (int j = 0; j < KNIGHT_DEG[from]; ++j) {
            int to = KNIGHT_NBR[from][j];
            if (!((occ_y >> to) & 1) && !((opp_k_atk >> to) & 1)) {
                return true;
            }
        }
    }

    // 2. King retraction of pm (if pm's queen is dead)
    int pm_qdead = (pm == 0) ? st.qW : st.qB;
    if (pm_qdead == 1) {
        int pm_k = (pm == 0) ? fr.kW : fr.kB;
        int other_k = (pm == 0) ? (pm_k ? sq_of(4, 0) : sq_of(3, 0)) : (pm_k ? sq_of(4, 7) : sq_of(3, 7));
        if (!((occ_y >> other_k) & 1) && !(KNIGHT_ATK[other_k] & opp_n_mask)) {
            return true;
        }
    }

    // 3. Rook retractions of pm (BOTH wings of pm!)
    int w0 = (pm == 0) ? 0 : 2;
    for (int w = w0; w < w0 + 2; ++w) {
        int pw = st.p[w];
        int rw = fr.r[w];
        int rsq = wing_rook_sq(w, pw, rw);
        // Check all 4 orthogonal neighbors of rsq in occ_y!
        int rf = sq_file(rsq), rr = sq_rank(rsq);
        static const int odf[4] = {-1, 1, 0, 0};
        static const int odr[4] = {0, 0, -1, 1};
        for (int d = 0; d < 4; ++d) {
            int nf = rf + odf[d], nr = rr + odr[d];
            if (nf >= 0 && nf < 8 && nr >= 0 && nr < 8) {
                int nsq = sq_of(nf, nr);
                if (!((occ_y >> nsq) & 1)) {
                    // Could rook on nsq check opp_k? Impossible on ranks 1-3 (or 6-8) since inner pawns block!
                    // Wait: what if pf == 0 or 7 and rook moves up open a/h file? Still doesn't check e8/d8/e1/d1!
                    return true;
                }
            }
        }
    }

    // 4. Other pawn retractions of pm (not pawn pf):
    //    - If other edge wing has p == 1 (on rank 3/6): retracts to p_home if empty in occ_y!
    //    - If other edge wing has p >= 2 (sealed on b3/g3/b6/g6): uncaptures enemy knight on p_seal back to p_home if p_home empty in occ_y!
    for (int w = w0; w < w0 + 2; ++w) {
        int wf = (w == 0 || w == 2) ? 0 : 7;
        if (wf == pf) continue;
        if (st.p[w] >= 1 && !((occ_y >> WINGS[w].p_home) & 1)) {
            return true;
        }
    }

    // 5. Trapped pm-knight retraction?
    //    If pm has a knight trapped on corner[w] (p[w] == 2 for pm=W, or p[w] == 3 for pm=B),
    //    could vacating `(pf, p_home_r)` have UNTRAPPED that trapped knight?!
    //    Check! e.g. Wh1 sealed: corner = h1, knight neighbors = {f2, g3}! If pf == 5 (f2-f4), f2 IS NOW EMPTY in occ_y!!
    //    Then a White knight trapped on h1 CAN retract to f2!!
    for (int w = 0; w < 4; ++w) {
        if ((pm == 0 && st.p[w] == 2) || (pm == 1 && st.p[w] == 3)) {
            int cnr = WINGS[w].corner;
            for (int j = 0; j < KNIGHT_DEG[cnr]; ++j) {
                int to = KNIGHT_NBR[cnr][j];
                if (!((occ_y >> to) & 1) && !((opp_k_atk >> to) & 1)) {
                    return true;
                }
            }
        }
    }

    // 6. Could pawn at `(pf, pr)` itself uncapture a missing enemy piece from `(pf+-1, pr-+1)`?
    int opp_missing = (pm == 0) ? (st.qB + st.cW) : (st.qW + st.cB);
    if (opp_missing > 0) {
        int prev_r = (pm == 0) ? 2 : 5;
        if (pf > 0 && !((occ_y >> sq_of(pf - 1, prev_r)) & 1)) possible_uncap_pawn_flag = true;
        if (pf < 7 && !((occ_y >> sq_of(pf + 1, prev_r)) & 1)) possible_uncap_pawn_flag = true;
    }

    return false;
}

struct APlusRecord {
    std::string x_none_fen;
    std::string w_fen;
    std::string u2_fen;
    std::string single_uci;
    std::string dp_uci;
    int mover;       // 0=W moved (x_none is BTM), 1=B moved (x_none is WTM)
    int wing_pushed; // 0=a, 1=h (for W), 2=a, 3=h (for B)
    int seals;
    int qW, qB;
    bool rook_blocked; // whether opposite-side P_3 rook is on a7/h7/a2/h2
};

int main() {
    auto t0 = std::chrono::steady_clock::now();
    init_knight_tables();
    init_pair_tables();
    init_fixed_occ();
    build_strata_and_frames();

    STATS.assign(STRATA.size(), StratumStats{});
    compute_closed_form();

    // Allocate global reached bitsets
    REACHED.resize(STRATA.size());
    for (size_t sid = 0; sid < STRATA.size(); ++sid) {
        REACHED[sid].assign((STRATA[sid].total_states + 63) >> 6, 0ULL);
    }

    // Seed s_0^{(0)}: qW=0, qB=0, p=(0,0,0,0), r=(0,0,0,0), W_N={b1,g1}, B_N={b8,g8}
    {
        int s0_sid = STRAT_ID[0][0][0][0][0][0];
        assert(s0_sid >= 0);
        const Stratum &s0 = STRATA[s0_sid];
        int fi = s0.frame_id_map[0][0][0][0][0][0];
        assert(fi == 0);
        int wq[2] = {sq_of(1, 0), sq_of(6, 0)};
        int bq[2] = {sq_of(1, 7), sq_of(6, 7)};
        int stm, chk;
        assert(is_legal_and_chk(s0, fi, wq, bq, stm, chk));
        assert(stm == 0 && chk == 0);
        u64 idx = encode_state(s0, fi, 2, wq, 2, bq);
        set_bit_non_atomic(REACHED[s0_sid], idx);
    }

    // Group strata by topological level 0..8
    std::vector<int> by_level[9];
    for (const auto &st : STRATA) {
        assert(st.lvl >= 0 && st.lvl <= 8);
        by_level[st.lvl].push_back(st.id);
    }

    std::printf("Running literal 480-stratum directed BFS (OMP threads = %d)...\n", omp_get_max_threads());
    std::fflush(stdout);

    for (int lvl = 0; lvl <= 8; ++lvl) {
        auto tl0 = std::chrono::steady_clock::now();
        const auto &vec = by_level[lvl];
        #pragma omp parallel for schedule(dynamic, 1)
        for (size_t i = 0; i < vec.size(); ++i) {
            process_stratum_bfs(vec[i]);
        }
        auto tl1 = std::chrono::steady_clock::now();
        double sec = std::chrono::duration<double>(tl1 - tl0).count();
        std::printf("  Level %d (%zu strata) done in %.2fs\n", lvl, vec.size(), sec);
        std::fflush(stdout);
    }

    auto t_bfs = std::chrono::steady_clock::now();
    std::printf("BFS complete in %.2fs. Auditing reachability, GoEs, and literal raw-EP/A_+/A_-...\n",
                std::chrono::duration<double>(t_bfs - t0).count());
    std::fflush(stdout);

    // Audit all 480 strata in parallel:
    // 1. Exact legal / reach / chk / dbl / indeg0 / other counts + GoE FEN dump
    // 2. Literal raw-EP sum over all reached states
    // 3. Scan B: every double-push child y_e from reached u2 -> test for U_FEN^{ph,*} and A_-
    // 4. Scan A: every single outer push (a3-a4, h3-h4, a6-a5, h6-h5) from reached w -> test for A_+
    std::vector<std::string> goe_fens;
    std::vector<APlusRecord> a_plus_recs;
    u64 scanB_ph_star_W_moved = 0; // y_e where W played double push (BTM state) -> tau is B-moved A_+
    u64 scanB_ph_star_B_moved = 0; // y_e where B played double push (WTM state) -> tau is W-moved A_+
    u64 scanB_a_minus = 0;
    u64 scanB_interior_cand = 0;
    u64 scanB_uncap_flagged = 0;
    u64 scanA_a_plus_W_moved = 0;
    u64 scanA_a_plus_B_moved = 0;
    u64 scanA_uncap_flagged = 0;
    u64 scanA_u2_not_in_RB = 0;

    #pragma omp parallel
    {
        std::vector<std::string> local_goe;
        std::vector<APlusRecord> local_ap;
        u64 l_phW = 0, l_phB = 0, l_am = 0, l_int = 0, l_buncap = 0;
        u64 l_apW = 0, l_apB = 0, l_auncap = 0, l_u2miss = 0;

        #pragma omp for schedule(dynamic, 1)
        for (int sid = 0; sid < int(STRATA.size()); ++sid) {
            const Stratum &st = STRATA[sid];
            const auto &reached = REACHED[sid];
            StratumStats &ss = STATS[sid];

            int wq[2], bq[2];

            // Precompute mirror info for Scan A & Scan B
            // For each wing w with p[w] == 0, push target stratum (for Scan B outer w_3 lookup)
            int push_sid[4] = {-1, -1, -1, -1};
            int unpush_sid[4] = {-1, -1, -1, -1};
            for (int w = 0; w < 4; ++w) {
                if (st.p[w] == 0) {
                    int np[4] = {st.p[0], st.p[1], st.p[2], st.p[3]};
                    np[w] = 1;
                    push_sid[w] = STRAT_ID[st.qW][st.qB][np[0]][np[1]][np[2]][np[3]];
                } else if (st.p[w] == 1) {
                    int np[4] = {st.p[0], st.p[1], st.p[2], st.p[3]};
                    np[w] = 0;
                    unpush_sid[w] = STRAT_ID[st.qW][st.qB][np[0]][np[1]][np[2]][np[3]];
                }
            }

            // Helper: check if state (tsid, tfi, wq, bq) with Phi=1 is in R_B (equivalently tau(state) in REACHED)
            auto in_RB = [&](int tsid, int tfi, const int *twq, const int *tbq) -> bool {
                const Stratum &tst = STRATA[tsid];
                int msid = tst.tau_sid;
                int mfi = tst.tau_frame_id[tfi];
                const Stratum &mst = STRATA[msid];
                int mwq[2], mbq[2];
                for (int i = 0; i < tst.fB; ++i) mwq[i] = sq_flip(tbq[i]);
                for (int i = 0; i < tst.fW; ++i) mbq[i] = sq_flip(twq[i]);
                u64 midx = encode_state(mst, mfi, mst.fW, mwq, mst.fB, mbq);
                return get_bit(REACHED[msid], midx);
            };

            for (u64 idx = 0; idx < st.total_states; ++idx) {
                int fi;
                decode_state(st, idx, fi, wq, bq);
                int stm, chk_cnt;
                bool leg = is_legal_and_chk(st, fi, wq, bq, stm, chk_cnt);
                bool rch = get_bit(reached, idx);
                if (!leg) {
                    assert(!rch);
                    continue;
                }
                if (stm == 0) ++ss.legal_W; else ++ss.legal_B;

                if (!rch) {
                    if (chk_cnt == 2) {
                        if (stm == 0) ++ss.dbl_W; else ++ss.dbl_B;
                    } else {
                        if (!has_in_cage_predecessor(st, fi, wq, bq, stm)) {
                            if (stm == 0) ++ss.i0_W; else ++ss.i0_B;
                            local_goe.push_back(state_to_fen(st, fi, wq, bq, stm));
                        } else {
                            if (stm == 0) ++ss.other_W; else ++ss.other_B;
                        }
                    }
                    continue;
                }

                // Reached!
                assert(chk_cnt <= 1);
                if (stm == 0) {
                    ++ss.reach_W;
                    if (chk_cnt == 1) ++ss.chk_W;
                } else {
                    ++ss.reach_B;
                    if (chk_cnt == 1) ++ss.chk_B;
                }

                if (chk_cnt > 0) continue; // in-check states have 0 double pushes and cannot make pawn pushes!

                const Frame &fr = st.frames[fi];
                u64 w_mask = 0, b_mask = 0;
                for (int i = 0; i < st.fW; ++i) w_mask |= (1ULL << wq[i]);
                for (int i = 0; i < st.fB; ++i) b_mask |= (1ULL << bq[i]);
                u64 occ = fr.occ | w_mask | b_mask;

                // Precompute 100%-sound rook-mobility flag for Scan B:
                // Double push moves (f,1)->(f,3) [or (f,6)->(f,4)], which NEVER occupies any
                // orthogonal neighbor of pm's rooks (all on ranks 1-3 / 6-8)!
                auto pm_rook_already_mobile = [&](int pm_col) -> bool {
                    int w0 = (pm_col == 0) ? 0 : 2;
                    static const int odf[4] = {-1, 1, 0, 0};
                    static const int odr[4] = {0, 0, -1, 1};
                    for (int w = w0; w < w0 + 2; ++w) {
                        int rsq = wing_rook_sq(w, st.p[w], fr.r[w]);
                        int rf = sq_file(rsq), rr = sq_rank(rsq);
                        for (int d = 0; d < 4; ++d) {
                            int nf = rf + odf[d], nr = rr + odr[d];
                            if (nf >= 0 && nf < 8 && nr >= 0 && nr < 8) {
                                if (!((occ >> sq_of(nf, nr)) & 1)) return true;
                            }
                        }
                    }
                    return false;
                };

                // --- Part 2A: Literal Raw-EP count & Scan B (over all 8 files) ---
                if (stm == 0) {
                    bool w_rook_mob = pm_rook_already_mobile(0);
                    // White double pushes f2-f4
                    for (int f = 0; f < 8; ++f) {
                        if (f == 0 && st.p[0] != 0) continue;
                        if (f == 7 && st.p[1] != 0) continue;
                        int s2 = sq_of(f, 1), s3 = sq_of(f, 2), s4 = sq_of(f, 3);
                        if (((occ >> s3) & 1) || ((occ >> s4) & 1)) continue;
                        ++ss.raw_ep_B_children; // child is BTM!

                        if (w_rook_mob) continue;
                        u64 occ_y = (occ ^ (1ULL << s2)) | (1ULL << s4);
                        bool uncap_flag = false;
                        if (!has_other_non_dp_retraction(st, fr, wq, bq, w_mask, b_mask, occ_y, 0, f, uncap_flag)) {
                            if (uncap_flag) ++l_buncap;
                            if (f == 0 || f == 7) {
                                int w = (f == 0) ? 0 : 1;
                                int psid = push_sid[w];
                                const Stratum &pst = STRATA[psid];
                                int pfi = pst.frame_id_map[fr.kW][fr.kB][fr.r[0]][fr.r[1]][fr.r[2]][fr.r[3]];
                                assert(pfi >= 0);
                                if (in_RB(psid, pfi, wq, bq)) {
                                    ++l_phW;
                                } else {
                                    ++l_am;
                                }
                            } else {
                                ++l_int;
                            }
                        }
                    }
                } else {
                    bool b_rook_mob = pm_rook_already_mobile(1);
                    // Black double pushes f7-f5
                    for (int f = 0; f < 8; ++f) {
                        if (f == 0 && st.p[2] != 0) continue;
                        if (f == 7 && st.p[3] != 0) continue;
                        int s7 = sq_of(f, 6), s6 = sq_of(f, 5), s5 = sq_of(f, 4);
                        if (((occ >> s6) & 1) || ((occ >> s5) & 1)) continue;
                        ++ss.raw_ep_W_children; // child is WTM!

                        if (b_rook_mob) continue;
                        u64 occ_y = (occ ^ (1ULL << s7)) | (1ULL << s5);
                        bool uncap_flag = false;
                        if (!has_other_non_dp_retraction(st, fr, wq, bq, w_mask, b_mask, occ_y, 1, f, uncap_flag)) {
                            if (uncap_flag) ++l_buncap;
                            if (f == 0 || f == 7) {
                                int w = (f == 0) ? 2 : 3;
                                int psid = push_sid[w];
                                const Stratum &pst = STRATA[psid];
                                int pfi = pst.frame_id_map[fr.kW][fr.kB][fr.r[0]][fr.r[1]][fr.r[2]][fr.r[3]];
                                assert(pfi >= 0);
                                if (in_RB(psid, pfi, wq, bq)) {
                                    ++l_phB;
                                } else {
                                    ++l_am;
                                }
                            } else {
                                ++l_int;
                            }
                        }
                    }
                }

                // --- Part 2B: Direct Scan A for A_+(R3) via single outer push (a3-a4, h3-h4, a6-a5, h6-h5) ---
                int ws = (stm == 0) ? 0 : 2;
                for (int w = ws; w < ws + 2; ++w) {
                    if (st.p[w] != 1) continue;
                    // For u2 (p[w]=0) to exist, p_home must be empty (i.e. rook cannot be on p_home -> r[w] != 2!)
                    // AND no knight on p_home! AND p_rank4 must be empty!
                    if (fr.r[w] == 2) continue;
                    if ((occ >> WINGS[w].p_home) & 1) continue;
                    if ((occ >> WINGS[w].p_rank4) & 1) continue;

                    // Form x_none by pushing p_push -> p_rank4
                    u64 occ_x = (occ ^ (1ULL << WINGS[w].p_push)) | (1ULL << WINGS[w].p_rank4);
                    // Build u2's stratum/frame (p'[w] = 0, same r[w] in {0,1}!)
                    int usid = unpush_sid[w];
                    const Stratum &ust = STRATA[usid];
                    int ufi = ust.frame_id_map[fr.kW][fr.kB][fr.r[0]][fr.r[1]][fr.r[2]][fr.r[3]];
                    assert(ufi >= 0);
                    const Frame &ufr = ust.frames[ufi];

                    int pf = (w == 0 || w == 2) ? 0 : 7;
                    bool uncap_flag = false;
                    if (!has_other_non_dp_retraction(ust, ufr, wq, bq, w_mask, b_mask, occ_x, stm, pf, uncap_flag)) {
                        if (uncap_flag) ++l_auncap;
                        // Verify u2 in R_B
                        if (in_RB(usid, ufi, wq, bq)) {
                            if (stm == 0) ++l_apW; else ++l_apB;

                            // Build FEN record
                            char bchars[64];
                            fill_board_chars(st, fi, wq, bq, bchars);
                            std::string w_fen = make_fen_from_board(bchars, stm);
                            bchars[WINGS[w].p_push] = '.';
                            bchars[WINGS[w].p_rank4] = (stm == 0) ? 'P' : 'p';
                            std::string x_fen = make_fen_from_board(bchars, stm ^ 1);
                            bchars[WINGS[w].p_rank4] = '.';
                            bchars[WINGS[w].p_home] = (stm == 0) ? 'P' : 'p';
                            std::string u2_fen = make_fen_from_board(bchars, stm);

                            bool rblk = false;
                            if (stm == 0) rblk = (st.p[2] == 1 && fr.r[2] == 2) || (st.p[3] == 1 && fr.r[3] == 2);
                            else rblk = (st.p[0] == 1 && fr.r[0] == 2) || (st.p[1] == 1 && fr.r[1] == 2);

                            local_ap.push_back({
                                x_fen, w_fen, u2_fen,
                                sq_name(WINGS[w].p_push) + sq_name(WINGS[w].p_rank4),
                                sq_name(WINGS[w].p_home) + sq_name(WINGS[w].p_rank4),
                                stm, w, st.cW + st.cB, st.qW, st.qB, rblk
                            });
                        } else {
                            ++l_u2miss;
                        }
                    }
                }
            }
        }

        #pragma omp critical
        {
            goe_fens.insert(goe_fens.end(), local_goe.begin(), local_goe.end());
            a_plus_recs.insert(a_plus_recs.end(), local_ap.begin(), local_ap.end());
            scanB_ph_star_W_moved += l_phW;
            scanB_ph_star_B_moved += l_phB;
            scanB_a_minus += l_am;
            scanB_interior_cand += l_int;
            scanB_uncap_flagged += l_buncap;
            scanA_a_plus_W_moved += l_apW;
            scanA_a_plus_B_moved += l_apB;
            scanA_uncap_flagged += l_auncap;
            scanA_u2_not_in_RB += l_u2miss;
        }
    }

    auto t_end = std::chrono::steady_clock::now();
    std::printf("Full audit finished in %.2fs total.\n\n", std::chrono::duration<double>(t_end - t0).count());

    // Aggregate totals & verify closed-form match on EVERY stratum!
    u64 cf_mismatches = 0;
    u64 tot_legal_W = 0, tot_legal_B = 0;
    u64 tot_reach_W = 0, tot_reach_B = 0;
    u64 tot_chk_W = 0, tot_chk_B = 0;
    u64 tot_dbl_W = 0, tot_dbl_B = 0;
    u64 tot_i0_W = 0, tot_i0_B = 0;
    u64 tot_other_W = 0, tot_other_B = 0;
    u64 tot_raw_ep_W = 0, tot_raw_ep_B = 0;

    u64 by_n_reach_W[33] = {}, by_n_reach_B[33] = {};
    u64 by_n_dbl_W[33] = {}, by_n_dbl_B[33] = {};
    u64 by_n_i0_W[33] = {}, by_n_i0_B[33] = {};
    u64 by_n_ep_W[33] = {}, by_n_ep_B[33] = {};

    u64 by_br_reach_W[3][3] = {}, by_br_reach_B[3][3] = {};

    for (size_t sid = 0; sid < STRATA.size(); ++sid) {
        const Stratum &st = STRATA[sid];
        const StratumStats &ss = STATS[sid];
        if (ss.legal_W != ss.cf_legal_W) ++cf_mismatches;
        if (ss.legal_B != ss.cf_legal_B) ++cf_mismatches;
        if (ss.chk_W != ss.cf_chk_W) ++cf_mismatches;
        if (ss.chk_B != ss.cf_chk_B) ++cf_mismatches;
        if (ss.dbl_W != ss.cf_dbl_W) ++cf_mismatches;
        if (ss.dbl_B != ss.cf_dbl_B) ++cf_mismatches;
        assert(ss.reach_W + ss.dbl_W + ss.i0_W + ss.other_W == ss.legal_W);
        assert(ss.reach_B + ss.dbl_B + ss.i0_B + ss.other_B == ss.legal_B);

        tot_legal_W += ss.legal_W; tot_legal_B += ss.legal_B;
        tot_reach_W += ss.reach_W; tot_reach_B += ss.reach_B;
        tot_chk_W += ss.chk_W; tot_chk_B += ss.chk_B;
        tot_dbl_W += ss.dbl_W; tot_dbl_B += ss.dbl_B;
        tot_i0_W += ss.i0_W; tot_i0_B += ss.i0_B;
        tot_other_W += ss.other_W; tot_other_B += ss.other_B;
        tot_raw_ep_W += ss.raw_ep_W_children;
        tot_raw_ep_B += ss.raw_ep_B_children;

        int n = st.n_pieces;
        by_n_reach_W[n] += ss.reach_W; by_n_reach_B[n] += ss.reach_B;
        by_n_dbl_W[n] += ss.dbl_W; by_n_dbl_B[n] += ss.dbl_B;
        by_n_i0_W[n] += ss.i0_W; by_n_i0_B[n] += ss.i0_B;
        by_n_ep_W[n] += ss.raw_ep_W_children; by_n_ep_B[n] += ss.raw_ep_B_children;

        int seals = st.cW + st.cB;
        int qdead = st.qW + st.qB;
        by_br_reach_W[seals][qdead] += ss.reach_W;
        by_br_reach_B[seals][qdead] += ss.reach_B;
    }

    std::printf("=== CLEAN-ROOM REPLICATION #1: C_0^{W1} (cr = 0) ===\n");
    std::printf("Closed-form vs literal BFS mismatches (across 480 strata x 6 cols): %llu\n", (unsigned long long)cf_mismatches);
    std::printf("Legal Phi=0:  W=%llu  B=%llu  Tot=%llu\n",
                (unsigned long long)tot_legal_W, (unsigned long long)tot_legal_B, (unsigned long long)(tot_legal_W + tot_legal_B));
    std::printf("Reachable:    W=%llu  B=%llu  Tot=%llu  W-B=%+lld  mod2=%llu\n",
                (unsigned long long)tot_reach_W, (unsigned long long)tot_reach_B,
                (unsigned long long)(tot_reach_W + tot_reach_B),
                (long long)(i64(tot_reach_W) - i64(tot_reach_B)),
                (unsigned long long)((tot_reach_W + tot_reach_B) & 1ULL));
    std::printf("Check-free:   W=%llu  B=%llu  Tot=%llu\n",
                (unsigned long long)(tot_reach_W - tot_chk_W), (unsigned long long)(tot_reach_B - tot_chk_B),
                (unsigned long long)((tot_reach_W + tot_reach_B) - (tot_chk_W + tot_chk_B)));
    std::printf("Single-chk:   W=%llu  B=%llu  Tot=%llu\n",
                (unsigned long long)tot_chk_W, (unsigned long long)tot_chk_B, (unsigned long long)(tot_chk_W + tot_chk_B));
    std::printf("DblChk (unr): W=%llu  B=%llu  Tot=%llu\n",
                (unsigned long long)tot_dbl_W, (unsigned long long)tot_dbl_B, (unsigned long long)(tot_dbl_W + tot_dbl_B));
    std::printf("InDeg0 (GoE): W=%llu  B=%llu  Tot=%llu\n",
                (unsigned long long)tot_i0_W, (unsigned long long)tot_i0_B, (unsigned long long)(tot_i0_W + tot_i0_B));
    std::printf("Depth>=2 GoE: W=%llu  B=%llu  Tot=%llu\n",
                (unsigned long long)tot_other_W, (unsigned long long)tot_other_B, (unsigned long long)(tot_other_W + tot_other_B));

    std::printf("\nBy piece count n=28..32:\n");
    for (int n = 32; n >= 28; --n) {
        std::printf("  n=%2d: Reach W=%10llu B=%10llu Tot=%10llu W-B=%+6lld | Dbl=(%7llu,%7llu) InDeg0=(%3llu,%3llu) | RawEP W=%10llu B=%10llu Tot=%10llu\n",
                    n,
                    (unsigned long long)by_n_reach_W[n], (unsigned long long)by_n_reach_B[n],
                    (unsigned long long)(by_n_reach_W[n] + by_n_reach_B[n]),
                    (long long)(i64(by_n_reach_W[n]) - i64(by_n_reach_B[n])),
                    (unsigned long long)by_n_dbl_W[n], (unsigned long long)by_n_dbl_B[n],
                    (unsigned long long)by_n_i0_W[n], (unsigned long long)by_n_i0_B[n],
                    (unsigned long long)by_n_ep_W[n], (unsigned long long)by_n_ep_B[n],
                    (unsigned long long)(by_n_ep_W[n] + by_n_ep_B[n]));
    }

    std::printf("\nBy SA-19 branch (seals, qdead):\n");
    for (int s = 0; s <= 2; ++s) {
        for (int q = 0; q <= 2; ++q) {
            std::printf("  seals=%d q=%d: W=%10llu B=%10llu Tot=%10llu\n",
                        s, q,
                        (unsigned long long)by_br_reach_W[s][q], (unsigned long long)by_br_reach_B[s][q],
                        (unsigned long long)(by_br_reach_W[s][q] + by_br_reach_B[s][q]));
        }
    }

    u64 tot_raw_ep = tot_raw_ep_W + tot_raw_ep_B;
    u64 tot_a_plus = scanA_a_plus_W_moved + scanA_a_plus_B_moved;
    u64 u0_fen_W = tot_reach_W + tot_raw_ep_W + scanA_a_plus_B_moved; // B-moved A_+ are WTM!
    u64 u0_fen_B = tot_reach_B + tot_raw_ep_B + scanA_a_plus_W_moved; // W-moved A_+ are BTM!
    u64 u0_fen_tot = u0_fen_W + u0_fen_B;

    u64 a_plus_std = 0, a_plus_rblk = 0;
    for (const auto &rec : a_plus_recs) {
        if (rec.rook_blocked) ++a_plus_rblk; else ++a_plus_std;
    }

    std::printf("\n=== CLEAN-ROOM REPLICATION #2: U_{0,FEN} & A_+(R3) / A_-(R3) ===\n");
    std::printf("Raw-EP phantom fringe (literal sum over reached):\n");
    std::printf("  WTM=%llu  BTM=%llu  Tot=%llu  W-B=%+lld  mod2=%llu\n",
                (unsigned long long)tot_raw_ep_W, (unsigned long long)tot_raw_ep_B,
                (unsigned long long)tot_raw_ep,
                (long long)(i64(tot_raw_ep_W) - i64(tot_raw_ep_B)),
                (unsigned long long)(tot_raw_ep & 1ULL));
    std::printf("Scan A (direct A_+(R3)): W-moved(BTM)=%llu  B-moved(WTM)=%llu  Tot=%llu (std=%llu, rblk=%llu)\n",
                (unsigned long long)scanA_a_plus_W_moved, (unsigned long long)scanA_a_plus_B_moved,
                (unsigned long long)tot_a_plus, (unsigned long long)a_plus_std, (unsigned long long)a_plus_rblk);
    std::printf("Scan B (direct ph*(R3)): W-moved(BTM)=%llu  B-moved(WTM)=%llu  Tot=%llu\n",
                (unsigned long long)scanB_ph_star_W_moved, (unsigned long long)scanB_ph_star_B_moved,
                (unsigned long long)(scanB_ph_star_W_moved + scanB_ph_star_B_moved));
    std::printf("Theorem 3 bijection check: A_+(W-moved)==ph*(B-moved): %s | A_+(B-moved)==ph*(W-moved): %s\n",
                (scanA_a_plus_W_moved == scanB_ph_star_B_moved ? "EXACT MATCH" : "MISMATCH!"),
                (scanA_a_plus_B_moved == scanB_ph_star_W_moved ? "EXACT MATCH" : "MISMATCH!"));
    std::printf("Guardrails: A_-(R3)=%llu  scanB_interior_cand=%llu  scanB_uncap_flagged=%llu  scanA_uncap_flagged=%llu  scanA_u2_not_in_RB=%llu\n",
                (unsigned long long)scanB_a_minus, (unsigned long long)scanB_interior_cand,
                (unsigned long long)scanB_uncap_flagged, (unsigned long long)scanA_uncap_flagged,
                (unsigned long long)scanA_u2_not_in_RB);
    std::printf("Grand Total U_{0,FEN} = |C_0^{W1} cap R(s0)| + |Pi_0^{FEN}| + |A_+(R3)|:\n");
    std::printf("  WTM=%llu  BTM=%llu  Tot=%llu  W-B=%+lld  mod2=%llu\n",
                (unsigned long long)u0_fen_W, (unsigned long long)u0_fen_B,
                (unsigned long long)u0_fen_tot,
                (long long)(i64(u0_fen_W) - i64(u0_fen_B)),
                (unsigned long long)(u0_fen_tot & 1ULL));

    // Write GoE FEN dump & A_+(R3) dump for independent python-chess verification
    std::sort(goe_fens.begin(), goe_fens.end());
    {
        std::ofstream f("goe_cleanroom.txt");
        for (const auto &s : goe_fens) f << s << "\n";
    }
    std::sort(a_plus_recs.begin(), a_plus_recs.end(), [](const APlusRecord &a, const APlusRecord &b) {
        return a.x_none_fen < b.x_none_fen;
    });
    {
        std::ofstream f("a_plus_r3_cleanroom.tsv");
        f << "x_none_fen\tw_fen\tu2_fen\tsingle_uci\tdp_uci\tmover\twing\tseals\tqW\tqB\trook_blocked\n";
        for (const auto &r : a_plus_recs) {
            f << r.x_none_fen << "\t" << r.w_fen << "\t" << r.u2_fen << "\t"
              << r.single_uci << "\t" << r.dp_uci << "\t" << r.mover << "\t"
              << r.wing_pushed << "\t" << r.seals << "\t" << r.qW << "\t" << r.qB << "\t"
              << (r.rook_blocked ? 1 : 0) << "\n";
        }
    }

    assert(cf_mismatches == 0);
    assert(tot_other_W == 0 && tot_other_B == 0);
    assert(scanA_a_plus_W_moved == scanB_ph_star_B_moved);
    assert(scanA_a_plus_B_moved == scanB_ph_star_W_moved);
    return 0;
}
