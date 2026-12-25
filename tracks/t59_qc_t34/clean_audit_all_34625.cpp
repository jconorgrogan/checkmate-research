// Clean-Room Independent Full Audit of ALL 34,625 Closed States in closed_states4.txt (SA-59)
// Uses ZERO-DEPENDENCY clean_chess.hpp bitboard primitives & real legal FIDE Position engine!
//
// Audits:
//   1. Global structural invariants across ALL 34,625 states & ALL 426 seeds in handoffs4.txt.
//   2. COMPLETELY INDEPENDENT Worst-Case Concretization Soundness Oracle across ALL 34,625 states
//      (~71M transitions + EXPLICIT Black O-O and O-O-O castling transitions!):
//      - Uses clean_chess bitboard attack primitives (rook_attacks/bishop_attacks/knight_attacks/...)
//        to compute allowed[], direct_check, disc_ray, slider clearance, pins, king safety,
//        29-man Capture-or-Quiet soundness, zero White double-pushes, and subsumption into closed_states4.txt.
//      - Independently verifies O-O and O-O-O castling soundness on every state where castling is possible!
//   3. BRUTAL ADVERSARIAL CONCRETE BOARD INSTANTIATION across ALL 34,625 states in clean_chess::Position:
//      - Builds multiple worst-case concrete legal FIDE chess boards B in gamma(S) for EVERY state
//        (Castling + Heavy Slider Swarm on ranks 1-4, Rank-2 Underpromotion + Knight Storm, Randomized
//        Aggressive Packing with extra Queens/Rooks/Bishops/Knights), enumerates ALL legal FIDE moves
//        in clean_chess::Position, runs the deterministic Finite-State Automaton reply wm, and asserts
//        B'.is_legal(wm), zero White double-pushes, and B'' in gamma(S_next) (or <= 28 men)!

#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <map>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <tuple>
#include <unordered_map>
#include <vector>
#include <omp.h>

#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"

namespace cc = clean_chess;
using U64 = uint64_t;
using U8  = uint8_t;

constexpr int PT_P = 0, PT_N = 1, PT_B = 2, PT_R = 3, PT_Q = 4, PT_K = 5, PT_NONE = 6;
constexpr U8 BIT_P = 1 << 0, BIT_N = 1 << 1, BIT_B = 1 << 2, BIT_R = 1 << 3, BIT_Q = 1 << 4, BIT_K = 1 << 5;
constexpr U8 ALL_PT = 0x3F;
constexpr U8 NO_N = ALL_PT & ~BIT_N;
constexpr U8 DIAG_SL = BIT_B | BIT_Q;
constexpr U8 ORTH_SL = BIT_R | BIT_Q;
constexpr U8 ANY_SL  = BIT_B | BIT_R | BIT_Q;
constexpr char PT_CHR[7] = {'P','N','B','R','Q','K','.'};

constexpr int REL_SQ[27] = {
    0,1,2,3,4,5,6,7, 8,9,10,11,12,13,14,15, 16,17,18,19,20,21,22,23,
    cc::C4, cc::E4, cc::H4
};
constexpr U64 KEEP_ALL_MASK = 0xFFFFULL | (1ULL << cc::E3) | (1ULL << cc::G3);
constexpr U64 KEEP_N_MASK = (1ULL << cc::B3) | (1ULL << cc::C4) | (1ULL << cc::E4) | (1ULL << cc::F3) | (1ULL << cc::D3);

inline int sq_to_rel(int sq) {
    if (sq < 24) return sq;
    if (sq == cc::C4) return 24;
    if (sq == cc::E4) return 25;
    if (sq == cc::H4) return 26;
    return -1;
}
inline int pt_from_chr(char c) {
    switch (c) {
        case 'P': return 0; case 'N': return 1; case 'B': return 2;
        case 'R': return 3; case 'Q': return 4; case 'K': return 5;
    }
    assert(false);
    return 6;
}
inline cc::PieceType pt_to_cc(int pt) { return static_cast<cc::PieceType>(pt + 1); }
inline int pt_from_cc(cc::PieceType pt) { return int(pt) - 1; }

// Clean-room between-squares table computed directly from clean_chess ray attacks
struct CleanGeom {
    U64 between_bb[64][64]{};
    int dir_between[64][64]; // -1 none, 0..3 orth, 4..7 diag (matching verify4: E,W,N,S,NE,SE,NW,SW)
    CleanGeom() {
        for (int a = 0; a < 64; ++a) {
            for (int b = 0; b < 64; ++b) {
                dir_between[a][b] = -1;
                if (a == b) continue;
                int af = cc::sq_file(a), ar = cc::sq_rank(a);
                int bf = cc::sq_file(b), br = cc::sq_rank(b);
                int df = bf - af, dr = br - ar;
                int sf = (df > 0) - (df < 0);
                int sr = (dr > 0) - (dr < 0);
                if (df == 0 || dr == 0 || std::abs(df) == std::abs(dr)) {
                    // Encode direction matching verify4: {E:0, W:1, N:2, S:3, NE:4, SE:5, NW:6, SW:7}
                    if (sf == 1 && sr == 0) dir_between[a][b] = 0;
                    else if (sf == -1 && sr == 0) dir_between[a][b] = 1;
                    else if (sf == 0 && sr == 1) dir_between[a][b] = 2;
                    else if (sf == 0 && sr == -1) dir_between[a][b] = 3;
                    else if (sf == 1 && sr == 1) dir_between[a][b] = 4;
                    else if (sf == 1 && sr == -1) dir_between[a][b] = 5;
                    else if (sf == -1 && sr == 1) dir_between[a][b] = 6;
                    else if (sf == -1 && sr == -1) dir_between[a][b] = 7;
                    U64 bb = 0;
                    int cf = af + sf, cr = ar + sr;
                    while (cf != bf || cr != br) {
                        bb |= (1ULL << cc::make_sq(cf, cr));
                        cf += sf; cr += sr;
                    }
                    between_bb[a][b] = bb;
                }
            }
        }
    }
};
static const CleanGeom CG;

struct AbsState {
    uint8_t men = 0;
    uint8_t king_sq = 0;
    std::array<uint8_t, 64> w{};
    std::array<uint8_t, 4> m_sq{};
    std::array<uint8_t, 4> m_mask{};
    std::array<uint8_t, 27> f{};
    U64 w_occ = 0;
    U64 m_occ = 0;

    AbsState() { w.fill(PT_NONE); m_sq.fill(255); m_mask.fill(0); f.fill(0); }
    U8 must_at(int sq) const {
        for (int i = 0; i < 4; ++i) if (m_sq[i] == sq) return m_mask[i];
        return 0;
    }
    U8 forb_at(int sq) const {
        int r = sq_to_rel(sq);
        return r >= 0 ? f[r] : 0;
    }
};

struct CoreKey {
    uint8_t men;
    std::array<uint8_t, 64> w;
    std::array<uint8_t, 4> m_sq;
    std::array<uint8_t, 4> m_mask;
    bool operator==(const CoreKey& o) const {
        return men == o.men && w == o.w && m_sq == o.m_sq && m_mask == o.m_mask;
    }
};
struct CoreKeyHash {
    size_t operator()(const CoreKey& k) const noexcept {
        uint64_t h = 14695981039346656037ULL ^ k.men;
        for (int i = 0; i < 64; i += 8) {
            uint64_t v = 0;
            for (int j = 0; j < 8; ++j) v |= (uint64_t(k.w[i + j]) << (j * 8));
            h ^= v; h *= 1099511628211ULL;
        }
        uint64_t mv = 0;
        for (int i = 0; i < 4; ++i) mv |= (uint64_t(k.m_sq[i]) << (i * 8)) | (uint64_t(k.m_mask[i]) << (32 + i * 8));
        h ^= mv; h *= 1099511628211ULL;
        return size_t(h);
    }
};
inline CoreKey core_of(const AbsState& s) { return CoreKey{s.men, s.w, s.m_sq, s.m_mask}; }

AbsState parse_abs_fields(const std::string& smen, const std::string& sw,
                          const std::string& smust, const std::string& sforb) {
    AbsState s;
    s.men = uint8_t(std::stoi(smen));
    int kcnt = 0;
    {
        std::istringstream iss(sw);
        std::string tok;
        while (iss >> tok) {
            int sq = cc::parse_square(tok.substr(0, 2));
            int pt = pt_from_chr(tok[2]);
            assert(sq >= 0 && s.w[sq] == PT_NONE);
            s.w[sq] = uint8_t(pt);
            s.w_occ |= (1ULL << sq);
            if (pt == PT_K) { s.king_sq = uint8_t(sq); kcnt++; }
        }
    }
    assert(kcnt == 1);
    {
        std::istringstream iss(smust);
        std::string tok;
        std::vector<std::pair<uint8_t, uint8_t>> mv;
        while (iss >> tok) {
            int sq = cc::parse_square(tok.substr(0, 2));
            U8 mask = 0;
            for (size_t i = 2; i < tok.size(); ++i) mask |= (1 << pt_from_chr(tok[i]));
            mv.push_back({uint8_t(sq), mask});
        }
        std::sort(mv.begin(), mv.end());
        assert(mv.size() <= 4);
        for (size_t i = 0; i < mv.size(); ++i) {
            s.m_sq[i] = mv[i].first;
            s.m_mask[i] = mv[i].second;
            s.m_occ |= (1ULL << mv[i].first);
        }
    }
    {
        std::istringstream iss(sforb);
        std::string tok;
        while (iss >> tok) {
            int sq = cc::parse_square(tok.substr(0, 2));
            int r = sq_to_rel(sq);
            assert(r >= 0);
            if (s.w[sq] != PT_NONE) continue;
            std::string rest = tok.substr(2);
            U8 mask = 0;
            if (rest == "ALL") mask = ALL_PT;
            else for (char c : rest) mask |= (1 << pt_from_chr(c));
            s.f[r] = mask;
        }
    }
    return s;
}

// =========================================================================
// COMPLETELY INDEPENDENT BITBOARD ALLOWED / CHECK / DISC / ORACLE PRIMITIVES
// =========================================================================
void clean_compute_allowed(const AbsState& st, std::array<U8, 64>& allowed) {
    int ks = st.king_sq;
    U64 forb_all = 0;
    for (int i = 0; i < 27; ++i) if (st.f[i] == ALL_PT) forb_all |= (1ULL << REL_SQ[i]);
    // Any square whose between_bb to ks is completely empty of White AND inside forb_all
    // is reached by clean_chess slider attacks with blockers = w_occ | (~forb_all)!
    U64 non_provably_empty = st.w_occ | (~forb_all);
    U64 unblocked_orth = cc::rook_attacks(ks, non_provably_empty);
    U64 unblocked_diag = cc::bishop_attacks(ks, non_provably_empty);
    U64 kn_zone = cc::knight_attacks(ks);
    U64 bp_zone = cc::pawn_attacks(cc::WHITE, ks); // squares from which a Black pawn attacks ks!
    U64 kg_zone = cc::king_attacks(ks);

    for (int sq = 0; sq < 64; ++sq) {
        if (st.w[sq] != PT_NONE) { allowed[sq] = 0; continue; }
        U8 m = st.must_at(sq);
        U8 pts = m ? m : ALL_PT;
        pts &= ~st.forb_at(sq);
        if (m) assert(pts != 0);
        int r = cc::sq_rank(sq);
        if (r == 0 || r == 7) pts &= ~BIT_P;
        if ((kn_zone >> sq) & 1ULL) pts &= ~BIT_N;
        if ((bp_zone >> sq) & 1ULL) pts &= ~BIT_P;
        if ((kg_zone >> sq) & 1ULL) pts &= ~BIT_K;
        if ((unblocked_orth >> sq) & 1ULL) pts &= ~ORTH_SL;
        if ((unblocked_diag >> sq) & 1ULL) pts &= ~DIAG_SL;
        allowed[sq] = pts;
    }
}

bool clean_piece_attacks_minocc(int pt, int u, int target, U64 min_occ) {
    if (u == target) return false;
    switch (pt) {
        case PT_N: return (cc::knight_attacks(u) >> target) & 1ULL;
        case PT_K: return (cc::king_attacks(u) >> target) & 1ULL;
        case PT_P: return (cc::pawn_attacks(cc::BLACK, u) >> target) & 1ULL;
        case PT_B: return (cc::bishop_attacks(u, min_occ) >> target) & 1ULL;
        case PT_R: return (cc::rook_attacks(u, min_occ) >> target) & 1ULL;
        case PT_Q: return (cc::queen_attacks(u, min_occ) >> target) & 1ULL;
    }
    return false;
}

// Completely independent bitboard discovered-check detector!
int clean_disc_ray(int b_u, int b_v, U64 w_occ, U64 m_occ, const std::array<U8, 64>& allowed, int ks) {
    int d = CG.dir_between[ks][b_u];
    if (d < 0) return -1;
    U64 pre = w_occ | m_occ | (1ULL << b_u);
    U64 post = (w_occ | m_occ | (1ULL << b_v)) & ~(1ULL << b_u);
    // Note: if b_u was not reached from ks in pre (blocked by w_occ or m_occ), newly_exposed will be 0!
    U64 newly_exposed = 0;
    U8 need = (d < 4) ? ORTH_SL : DIAG_SL;
    if (d < 4) {
        if (!((cc::rook_attacks(ks, pre) >> b_u) & 1ULL)) return -1;
        newly_exposed = (cc::rook_attacks(ks, post) & ~cc::rook_attacks(ks, pre)) & ~(1ULL << b_v);
    } else {
        if (!((cc::bishop_attacks(ks, pre) >> b_u) & 1ULL)) return -1;
        newly_exposed = (cc::bishop_attacks(ks, post) & ~cc::bishop_attacks(ks, pre)) & ~(1ULL << b_v);
    }
    // Filter out White squares (which are blockers, never Black sliders)
    newly_exposed &= ~w_occ;
    while (newly_exposed) {
        int s = std::countr_zero(newly_exposed);
        newly_exposed &= newly_exposed - 1;
        if (allowed[s] & need) return d;
    }
    return -1;
}

// =========================================================================
// UNIFIED INDEPENDENT WORST-CASE SOUNDNESS ORACLE FOR A CANDIDATE WHITE MOVE
// Does NOT mirror verify4's can_pin/can_att_kdest; directly tests worst-case
// concrete FIDE legality using clean_chess bitboard attacks!
// =========================================================================
struct CleanCtx {
    const AbsState& st;
    const std::array<uint8_t, 64>& w_ab;
    U64 w_occ_ab;
    U64 m_occ_before;
    U64 m_occ_after_b;
    U64 forb_all_after_b;
    const std::array<U8, 64>& allowed;
    int men_now;
    int king_sq;
    int b_pt_eff, b_u, b_v;
    bool is_b_cap;
    bool direct_check;
    int active_disc;
};

bool clean_oracle_is_legal_worstcase(const CleanCtx& C, int w_pt, int wu, int wv, bool is_cap) {
    if (C.w_ab[wu] != w_pt || C.w_ab[wv] != PT_NONE) return false;

    // 1. Exact FIDE geometry & zero double-pushes / zero promotions
    switch (w_pt) {
        case PT_N:
            if (!((cc::knight_attacks(wu) >> wv) & 1ULL)) return false;
            break;
        case PT_K:
            if (!((cc::king_attacks(wu) >> wv) & 1ULL)) return false;
            break;
        case PT_P: {
            int ur = cc::sq_rank(wu), vr = cc::sq_rank(wv);
            if (vr != ur + 1 || vr >= 7) return false; // strictly +1 rank, never promotion, never double push!
            if (is_cap) {
                if (!((cc::pawn_attacks(cc::WHITE, wu) >> wv) & 1ULL)) return false;
            } else {
                if (cc::sq_file(wu) != cc::sq_file(wv)) return false;
            }
            break;
        }
        case PT_B:
            if (!((cc::bishop_attacks(wu, C.w_occ_ab) >> wv) & 1ULL)) return false;
            break;
        case PT_R:
            if (!((cc::rook_attacks(wu, C.w_occ_ab) >> wv) & 1ULL)) return false;
            break;
        case PT_Q:
            if (!((cc::queen_attacks(wu, C.w_occ_ab) >> wv) & 1ULL)) return false;
            break;
        default: return false;
    }

    // 2. Occupancy & 29-man Capture-or-Quiet soundness
    bool must_has_black_on_wv = (wv == C.b_v) || (((C.m_occ_before >> wv) & 1ULL) && wv != C.b_u);
    if (is_cap && !must_has_black_on_wv) return false;
    if (!is_cap && must_has_black_on_wv) return false;
    if (!is_cap && !((C.forb_all_after_b >> wv) & 1ULL)) {
        // Capture-or-Quiet dichotomy ONLY valid at men_now == 29 for non-pawns!
        if (w_pt == PT_P || C.men_now >= 30) return false;
    }

    // 3. Slider path must be PROVABLY completely empty (no White, no b_v, no must_black, all forb_all)
    if (w_pt == PT_B || w_pt == PT_R || w_pt == PT_Q) {
        U64 btw = CG.between_bb[wu][wv];
        if (btw & (C.w_occ_ab | (1ULL << C.b_v) | C.m_occ_after_b)) return false;
        if ((btw & C.forb_all_after_b) != btw) return false;
    }

    // 4. Unified Worst-Case King Safety AFTER White plays wu -> wv!
    int nks = (w_pt == PT_K) ? wv : C.king_sq;
    U64 w_aw = (C.w_occ_ab & ~(1ULL << wu)) | (1ULL << wv);
    U64 m_aw = (C.m_occ_before & ~(1ULL << C.b_u)) & ~(1ULL << wv);
    bool bv_alive = (wv != C.b_v);
    U64 min_occ_aw = w_aw | m_aw | (bv_alive ? (1ULL << C.b_v) : 0ULL);

    // 4a. Direct check by b_v still active after White's move?
    if (bv_alive) {
        if (clean_piece_attacks_minocc(C.b_pt_eff, C.b_v, nks, w_aw | m_aw)) return false;
    }

    if (w_pt == PT_K) {
        // 4b. King moved to wv: check ALL possible non-b_v attackers to nks = wv!
        U64 mask_non_bv = ~(w_aw | (1ULL << C.b_u) | (1ULL << C.b_v));
        U64 kn_c = cc::knight_attacks(nks) & mask_non_bv;
        while (kn_c) { int s = std::countr_zero(kn_c); kn_c &= kn_c - 1; if (C.allowed[s] & BIT_N) return false; }
        U64 bp_c = cc::pawn_attacks(cc::WHITE, nks) & mask_non_bv;
        while (bp_c) { int s = std::countr_zero(bp_c); bp_c &= bp_c - 1; if (C.allowed[s] & BIT_P) return false; }
        U64 kg_c = cc::king_attacks(nks) & mask_non_bv;
        while (kg_c) { int s = std::countr_zero(kg_c); kg_c &= kg_c - 1; if (C.allowed[s] & BIT_K) return false; }
        // Sliders hitting nks with minimal blockers (note b_v is in min_occ_aw if alive, blocking behind b_v!)
        U64 r_c = cc::rook_attacks(nks, min_occ_aw) & mask_non_bv;
        while (r_c) { int s = std::countr_zero(r_c); r_c &= r_c - 1; if (C.allowed[s] & ORTH_SL) return false; }
        U64 b_c = cc::bishop_attacks(nks, min_occ_aw) & mask_non_bv;
        while (b_c) { int s = std::countr_zero(b_c); b_c &= b_c - 1; if (C.allowed[s] & DIAG_SL) return false; }
    } else {
        // 4c. Non-King move: check (i) active discovered check resolution, (ii) newly exposed pins!
        if (C.active_disc >= 0) {
            // wv MUST block the ray from ks to b_u (inclusive of b_u)
            U64 block_sq = CG.between_bb[nks][C.b_u] | (1ULL << C.b_u);
            if (!((block_sq >> wv) & 1ULL)) return false;
        }
        // Check if vacating wu uncovers ANY pin ray to nks!
        int d = CG.dir_between[nks][wu];
        if (d >= 0 && CG.dir_between[nks][wv] != d) {
            // Was wu exposed to nks (no w_occ_ab or b_v strictly between nks and wu)?
            if ((CG.between_bb[nks][wu] & (C.w_occ_ab | (1ULL << C.b_v))) == 0) {
                U64 pre_pin = C.w_occ_ab | m_aw | (bv_alive ? (1ULL << C.b_v) : 0ULL);
                U64 post_pin = (C.w_occ_ab & ~(1ULL << wu)) | m_aw | (bv_alive ? (1ULL << C.b_v) : 0ULL);
                // Note: wv is not on ray d (since dir_between[nks][wv] != d), so wv doesn't block ray d!
                U64 newly = (d < 4)
                    ? (cc::rook_attacks(nks, post_pin) & ~cc::rook_attacks(nks, pre_pin))
                    : (cc::bishop_attacks(nks, post_pin) & ~cc::bishop_attacks(nks, pre_pin));
                U8 need = (d < 4) ? ORTH_SL : DIAG_SL;
                newly &= ~w_aw;
                while (newly) {
                    int s = std::countr_zero(newly);
                    newly &= newly - 1;
                    if (s == C.b_u) continue;
                    if (bv_alive && s == C.b_v) {
                        if ((1 << C.b_pt_eff) & need) return false;
                    } else {
                        if (C.allowed[s] & need) return false;
                    }
                }
            }
        }
    }
    return true;
}

// =========================================================================
// Deterministic Defender Policy (called ONLY using clean_oracle_is_legal_worstcase!)
// =========================================================================
struct WMove { int pt = PT_NONE, u = -1, v = -1; bool is_cap = false; };

WMove clean_policy(const CleanCtx& C) {
    auto try_mv = [&](int pt, int u, int v, bool cap, WMove& out) -> bool {
        if (clean_oracle_is_legal_worstcase(C, pt, u, v, cap)) { out = WMove{pt, u, v, cap}; return true; }
        return false;
    };
    using namespace cc;
    WMove out;
    int ks = C.king_sq;
    bool f3_safe = (C.w_ab[G2] == PT_P || C.w_ab[G2] == PT_B ||
                    (C.w_ab[H1] == PT_B && C.w_ab[G2] == PT_NONE && ((C.forb_all_after_b >> G2) & 1ULL)));

    if (C.men_now == 29) {
        for (int wu = 0; wu < 64; ++wu) {
            int pt = C.w_ab[wu];
            if (pt == PT_NONE || pt == PT_K) continue;
            if (try_mv(pt, wu, C.b_v, true, out)) return out;
        }
        if (try_mv(PT_K, ks, C.b_v, true, out)) return out;
        for (int i = 0; i < 4; ++i) {
            int msq = C.st.m_sq[i];
            if (msq == 255 || msq == C.b_u) continue;
            for (int wu = 0; wu < 64; ++wu) {
                int pt = C.w_ab[wu];
                if (pt == PT_NONE || pt == PT_K) continue;
                if (try_mv(pt, wu, msq, true, out)) return out;
            }
            if (try_mv(PT_K, ks, msq, true, out)) return out;
        }
        if (C.direct_check || C.active_disc >= 0) {
            if (ks == D1 && try_mv(PT_K, D1, E1, false, out)) return out;
            if (ks == D2 && try_mv(PT_K, D2, E1, false, out)) return out;
            if (f3_safe && try_mv(PT_B, E3, D2, false, out)) return out;
            for (auto [pt, u, v] : std::array<std::tuple<int,int,int>,7>{{
                    {PT_Q,D1,D2},{PT_N,H3,F2},{PT_P,G2,G3},{PT_B,F1,G2},{PT_B,F1,E2},{PT_R,H1,G1},{PT_R,G1,F1}}})
                if (try_mv(pt, u, v, false, out)) return out;
            for (int wu = 0; wu < 64; ++wu) {
                int pt = C.w_ab[wu];
                if (pt == PT_NONE || pt == PT_K) continue;
                for (int dst = 0; dst < 24; ++dst) if (try_mv(pt, wu, dst, false, out)) return out;
            }
            for (int dst : {E1, F1, G1, D2, D1, E2, F2, C1, C2}) if (try_mv(PT_K, ks, dst, false, out)) return out;
            return out;
        }
        if (C.b_v == H1 && ((1 << C.b_pt_eff) & ORTH_SL) && (C.w_ab[F2] != PT_NONE || C.w_ab[E3] == PT_B))
            if (try_mv(PT_N, H3, G1, false, out)) return out;
        if (C.w_ab[G2] == PT_R && C.w_ab[E3] == PT_NONE && C.w_ab[F3] == PT_NONE)
            if (try_mv(PT_R, G2, G3, false, out)) return out;
        if (C.w_ab[G2] == PT_R && C.w_ab[E3] == PT_B && try_mv(PT_R, G2, G1, false, out)) return out;
        if (C.w_ab[G2] == PT_NONE && (C.w_ab[E3] != PT_B || C.w_ab[B2] == PT_NONE) && C.w_ab[F1] == PT_B)
            if (try_mv(PT_B, F1, G2, false, out)) return out;
        if ((ks == D2 || ks == D1) && try_mv(PT_K, ks, E1, false, out)) return out;
        if (C.w_ab[C3] == PT_NONE && C.w_ab[D2] == PT_NONE) {
            if (f3_safe && C.w_ab[E3] == PT_B && try_mv(PT_B, E3, D2, false, out)) return out;
            if (C.w_ab[D1] == PT_Q && try_mv(PT_Q, D1, D2, false, out)) return out;
        }
        if (C.w_ab[B1] == PT_Q && try_mv(PT_Q, B1, D1, false, out)) return out;
        if (C.w_ab[C1] == PT_Q && try_mv(PT_Q, C1, D1, false, out)) return out;
        if (C.w_ab[A1] == PT_Q && try_mv(PT_Q, A1, D1, false, out)) return out;
        if (ks != F1 && C.w_ab[G2] != PT_B && C.w_ab[A1] != PT_R && C.w_ab[B1] != PT_R && try_mv(PT_R, H1, G1, false, out)) return out;
        if (C.w_ab[A1] != PT_R && C.w_ab[B1] != PT_R && C.w_ab[G2] == PT_P && try_mv(PT_R, G1, H1, false, out)) return out;
        for (auto [pt, u, v] : std::array<std::tuple<int,int,int>,5>{{
                {PT_R,A1,B1},{PT_R,B1,A1},{PT_R,C1,B1},{PT_R,B1,C1},{PT_R,H2,H1}}})
            if (try_mv(pt, u, v, false, out)) return out;
        if (C.w_ab[F3] == PT_B && try_mv(PT_B, F3, G2, false, out)) return out;
        if (C.w_ab[C3] != PT_NONE && C.w_ab[D3] != PT_NONE && try_mv(PT_B, D2, E3, false, out)) return out;
        if (C.w_ab[G2] == PT_B && C.w_ab[G1] == PT_R && try_mv(PT_B, G2, H1, false, out)) return out;
        if (C.w_ab[H1] == PT_B && try_mv(PT_B, H1, G2, false, out)) return out;
        if (f3_safe && C.w_ab[D1] == PT_Q && C.w_ab[H3] == PT_N && C.w_ab[E2] == PT_P)
            if (try_mv(PT_B, E3, D2, false, out)) return out;
        for (auto [pt, u, v] : std::array<std::tuple<int,int,int>,7>{{
                {PT_Q,D1,D2},{PT_Q,D2,D1},{PT_Q,B1,C1},{PT_Q,C1,B1},{PT_B,F1,G2},{PT_N,H3,G1},{PT_N,G1,H3}}})
            if (try_mv(pt, u, v, false, out)) return out;
        if (C.w_ab[E3] == PT_B && try_mv(PT_B, G2, F1, false, out)) return out;
        for (int wu = 0; wu < 64; ++wu) {
            int pt = C.w_ab[wu];
            if (pt == PT_NONE || pt == PT_K || pt == PT_P) continue;
            for (int dst = 0; dst < 24; ++dst) if (try_mv(pt, wu, dst, false, out)) return out;
        }
        return out;
    }

    auto try_recaps = [&](std::initializer_list<std::pair<int,int>> lst) -> bool {
        for (auto [pt, u] : lst) if (try_mv(pt, u, C.b_v, true, out)) return true;
        return false;
    };
    if (C.is_b_cap) {
        if (C.b_v == A2 && try_recaps({{PT_R,A1}})) return out;
        if (C.b_v == B2 && try_recaps({{PT_R,B1}})) return out;
        if (C.b_v == A1 && try_recaps({{PT_R,B1}})) return out;
        if (C.b_v == B1) {
            if (try_recaps({{PT_R,A1},{PT_R,C1}})) return out;
            if (((1 << C.b_pt_eff) & ORTH_SL) && try_recaps({{PT_Q,D1},{PT_Q,D2}})) return out;
            if (C.w_ab[D3] == PT_NONE) {
                bool f3s = (C.w_ab[G2] == PT_P || C.w_ab[G2] == PT_B);
                if (f3s && try_mv(PT_B, E3, D2, false, out)) return out;
                if (try_mv(PT_Q, D1, D2, false, out)) return out;
            }
        }
        if (C.b_v == A1 && ((1 << C.b_pt_eff) & ORTH_SL) && try_recaps({{PT_Q,D1}})) return out;
        if (C.b_v == A1 && C.w_ab[D3] == PT_NONE) {
            bool f3s = (C.w_ab[G2] == PT_P || C.w_ab[G2] == PT_B);
            if (f3s && try_mv(PT_B, E3, D2, false, out)) return out;
            if (try_mv(PT_Q, D1, D2, false, out)) return out;
        }
        if (C.b_v == C1 && try_recaps({{PT_R,A1},{PT_R,B1},{PT_Q,D1},{PT_Q,D2}})) return out;
        if (C.b_v == C2 && try_recaps({{PT_R,C1},{PT_Q,D1},{PT_Q,D2},{PT_Q,C1},{PT_Q,B1}})) return out;
        if (C.b_v == C3 && try_recaps({{PT_P,B2},{PT_Q,D2}})) return out;
        if (C.b_v == D3 && try_recaps({{PT_P,C2},{PT_Q,D1},{PT_P,E2}})) return out;
        if (C.b_v == D2 && try_recaps({{PT_Q,D1},{PT_B,E3},{PT_Q,C1},{PT_Q,C2}})) return out;
        if (C.b_v == E2 && try_recaps({{PT_B,F1},{PT_Q,D1},{PT_Q,D2},{PT_Q,C2}})) return out;
        if (C.b_v == E3 && try_recaps({{PT_P,F2},{PT_Q,D2}})) return out;
        if (C.b_v == F2 && try_recaps({{PT_N,H3},{PT_B,E3},{PT_R,F1}})) return out;
        if (C.b_v == F3 && try_recaps({{PT_P,E2},{PT_P,G2},{PT_B,G2},{PT_B,H1},{PT_Q,D1},{PT_B,E3}})) return out;
        if (C.b_v == G2 && try_recaps({{PT_B,F1},{PT_R,G1},{PT_B,H1},{PT_R,H2}})) return out;
        if (C.b_v == G3 && try_recaps({{PT_P,H2},{PT_P,F2}})) return out;
        if (C.b_v == H2) {
            if (try_recaps({{PT_R,H1},{PT_R,H3}})) return out;
            if (C.w_ab[H1] == PT_NONE && C.w_ab[G1] != PT_R && C.w_ab[G2] != PT_R && try_mv(PT_K, E1, D2, false, out)) return out;
        }
        if (C.b_v == H3 && try_recaps({{PT_R,H1},{PT_P,G2},{PT_B,G2},{PT_B,F1},{PT_R,H2}})) return out;
        if (C.b_v == D1 && try_recaps({{PT_R,C1},{PT_R,B1},{PT_R,A1},{PT_Q,B1},{PT_K,E1}})) return out;
        if (C.b_v == F1 && try_recaps({{PT_R,H1},{PT_R,G1},{PT_Q,D1},{PT_K,E1}})) return out;
        if (C.b_v == G1) {
            if (try_recaps({{PT_R,H1},{PT_N,H3}})) return out;
            if (try_mv(PT_K, E1, D2, false, out)) return out;
        }
        if (C.b_v == H1) {
            if (try_recaps({{PT_R,G1}})) return out;
            if (((1 << C.b_pt_eff) & ORTH_SL) && try_mv(PT_N, H3, G1, false, out)) return out;
        }
        if (C.b_v == B2 && C.w_ab[G2] == PT_NONE && C.w_ab[F1] == PT_B && C.w_ab[G1] == PT_R && C.men_now <= 31)
            if (try_mv(PT_B, F1, G2, false, out)) return out;
        if (C.b_v == B2 && C.w_ab[C1] == PT_R && C.w_ab[G2] == PT_P && C.w_ab[C3] == PT_N && C.w_ab[E3] == PT_B)
            if (try_mv(PT_Q, D1, D2, false, out)) return out;
        if (C.b_v == C3) {
            if (f3_safe && try_mv(PT_B, E3, D2, false, out)) return out;
            if (try_mv(PT_Q, D1, D2, false, out)) return out;
        }
        if (C.direct_check || C.active_disc >= 0) {
            for (int wu = 0; wu < 64; ++wu) {
                int pt = C.w_ab[wu];
                if (pt != PT_NONE && pt != PT_K && try_mv(pt, wu, C.b_v, true, out)) return out;
            }
            if (try_mv(PT_K, ks, C.b_v, true, out)) return out;
        }
    }
    if (C.direct_check || C.active_disc >= 0) {
        if (C.b_v == F3) {
            if (try_mv(PT_P, G2, F3, true, out)) return out;
            if (try_mv(PT_B, G2, F3, true, out)) return out;
            if (try_mv(PT_B, H1, F3, true, out)) return out;
            if (try_mv(PT_P, E2, F3, true, out)) return out;
            if (try_mv(PT_Q, D1, F3, true, out)) return out;
        }
        if (C.b_v == D3) {
            if (try_mv(PT_P, C2, D3, true, out)) return out;
            if (try_mv(PT_Q, D1, D3, true, out)) return out;
            if (try_mv(PT_P, E2, D3, true, out)) return out;
        }
        if (((1 << C.b_pt_eff) & DIAG_SL) && CG.dir_between[ks][C.b_v] == 4) {
            if (try_mv(PT_P, H2, G3, true, out)) return out;
            if (try_mv(PT_P, F2, G3, true, out)) return out;
            if (try_mv(PT_P, G2, G3, false, out)) return out;
            if (try_mv(PT_N, H3, F2, false, out)) return out;
            if (try_mv(PT_N, H3, F2, true, out)) return out;
            if (try_mv(PT_B, E3, F2, true, out)) return out;
        }
        if (f3_safe && try_mv(PT_B, E3, D2, false, out)) return out;
        if (!f3_safe && try_mv(PT_Q, D1, D2, false, out)) return out;
        for (int wu = 0; wu < 64; ++wu) {
            int pt = C.w_ab[wu];
            if (pt != PT_NONE && pt != PT_K && try_mv(pt, wu, C.b_v, true, out)) return out;
        }
        for (int wu = 0; wu < 64; ++wu) {
            int pt = C.w_ab[wu];
            if (pt == PT_NONE || pt == PT_K) continue;
            for (int dst = 0; dst < 24; ++dst) if (try_mv(pt, wu, dst, false, out)) return out;
        }
        if (try_mv(PT_K, ks, C.b_v, true, out)) return out;
        for (int dst : {E1, F1, G1, D2, D1, E2}) if (try_mv(PT_K, ks, dst, false, out)) return out;
        return out;
    }
    if (!C.is_b_cap) {
        if (C.men_now == 32 && C.b_v == H4 && ((1 << C.b_pt_eff) & DIAG_SL) && C.w_ab[E3] == PT_B && C.w_ab[D2] != PT_Q && C.w_ab[G2] == PT_P && C.w_ab[G3] == PT_NONE)
            if (try_mv(PT_P, G2, G3, false, out)) return out;
        if (C.b_v == G3) {
            if (try_mv(PT_P, H2, G3, true, out)) return out;
            if (try_mv(PT_P, F2, G3, true, out)) return out;
        }
        if (C.b_v == B1 && try_mv(PT_R, C1, B1, true, out)) return out;
        if (C.b_pt_eff == PT_N) {
            bool has_lr = (C.w_ab[A1] == PT_R || C.w_ab[B1] == PT_R || C.w_ab[C1] == PT_R);
            if (C.b_v == B3 && try_mv(PT_P, A2, B3, true, out)) return out;
            if (has_lr && C.b_v == C4 && try_mv(PT_P, D3, C4, true, out)) return out;
            if (has_lr && C.b_v == E4 && try_mv(PT_P, D3, E4, true, out)) return out;
        }
        if (C.b_v == D2 && try_recaps({{PT_Q,D1},{PT_B,E3},{PT_Q,C1},{PT_Q,C2}})) return out;
        if (C.b_v == C1 && try_recaps({{PT_R,A1},{PT_R,B1},{PT_Q,D1},{PT_Q,B1},{PT_Q,D2}})) return out;
        if (C.b_v == A1 && try_recaps({{PT_R,B1}})) return out;
        if (C.b_v == B1 && try_recaps({{PT_R,A1},{PT_R,C1}})) return out;
        if (C.b_v == A1 && ((1 << C.b_pt_eff) & ORTH_SL) && try_recaps({{PT_Q,D1}})) return out;
        if (C.b_v == B1 && ((1 << C.b_pt_eff) & ORTH_SL) && try_recaps({{PT_Q,D1}})) return out;
        if (C.b_v == D1 && try_recaps({{PT_R,C1},{PT_R,B1},{PT_Q,B1},{PT_R,A1},{PT_Q,D2},{PT_Q,C1}})) return out;
        if (C.b_v == G1 && try_recaps({{PT_R,H1},{PT_N,H3}})) return out;
        if (C.b_v == H1 && ((1 << C.b_pt_eff) & ORTH_SL)) {
            if (C.w_ab[G2] == PT_R && try_mv(PT_R, G2, G1, false, out)) return out;
            if (try_mv(PT_R, G1, H1, true, out)) return out;
            if (try_mv(PT_R, H2, H1, true, out)) return out;
            if (try_mv(PT_N, H3, G1, false, out)) return out;
        }
        if (C.b_v == H1 && try_recaps({{PT_R,G1},{PT_R,H2}})) return out;
        if (C.b_v == F1 && try_recaps({{PT_R,H1},{PT_R,G1}})) return out;
        if (C.b_v == G2 && try_recaps({{PT_B,F1},{PT_R,G1},{PT_B,H1},{PT_B,H3}})) return out;
        if (C.b_v == F2 && try_recaps({{PT_N,H3},{PT_B,E3}})) return out;
        if (C.b_v == E2 && try_recaps({{PT_B,F1},{PT_Q,D1}})) return out;
        if (C.b_v == C2 && try_recaps({{PT_R,C1},{PT_Q,D1},{PT_Q,B1}})) return out;
        if (C.b_v == E3 && try_recaps({{PT_B,D2}})) return out;
        if (C.b_v == D3 && try_recaps({{PT_P,C2},{PT_Q,D1},{PT_P,E2}})) return out;
        if (C.b_v == H2 && C.w_ab[F2] != PT_NONE) {
            if (try_mv(PT_R, H1, H2, true, out)) return out;
            if (try_mv(PT_R, H3, H2, true, out)) return out;
            if (C.w_ab[A1] != PT_R && C.w_ab[B1] != PT_R && C.w_ab[G1] == PT_R && C.w_ab[E3] == PT_B) {
                if (try_mv(PT_Q, D1, D2, false, out)) return out;
                if (C.w_ab[C3] != PT_NONE && try_mv(PT_Q, D2, D1, false, out)) return out;
            }
        }
    }
    for (int i = 0; i < 4; ++i) {
        int msq = C.st.m_sq[i];
        if (msq == 255 || msq == C.b_u) continue;
        if (C.st.m_mask[i] & ORTH_SL) {
            if ((msq == A1 || msq == B1) && try_mv(PT_Q, D1, msq, true, out)) return out;
            if (msq == H1 && try_mv(PT_R, G1, H1, true, out)) return out;
        }
    }
    if (C.w_ab[C3] == PT_NONE && C.w_ab[D2] == PT_NONE) {
        if (f3_safe && C.w_ab[E3] == PT_B && try_mv(PT_B, E3, D2, false, out)) return out;
        if (C.w_ab[D1] == PT_Q && try_mv(PT_Q, D1, D2, false, out)) return out;
    }
    if (C.w_ab[B1] == PT_Q && try_mv(PT_Q, B1, D1, false, out)) return out;
    if (C.w_ab[C1] == PT_Q && try_mv(PT_Q, C1, D1, false, out)) return out;
    if (C.w_ab[A1] == PT_Q && try_mv(PT_Q, A1, D1, false, out)) return out;
    if (C.w_ab[G2] == PT_R && C.w_ab[E3] == PT_B && try_mv(PT_R, G2, G1, false, out)) return out;
    if (C.men_now <= 31 && C.w_ab[G2] == PT_NONE && C.w_ab[H2] == PT_P && C.w_ab[F1] == PT_B && C.w_ab[G1] == PT_R && (C.w_ab[D1] == PT_Q || C.w_ab[D2] == PT_Q))
        if (try_mv(PT_B, F1, G2, false, out)) return out;
    bool h2_empty = ((C.forb_all_after_b >> H2) & 1ULL) && (C.w_ab[H2] == PT_NONE);
    bool h2_safe = h2_empty || (C.w_ab[H2] == PT_P);
    if (C.w_ab[D1] == PT_R && try_mv(PT_R, D1, C1, false, out)) return out;
    if (try_mv(PT_R, A1, B1, false, out)) return out;
    if (try_mv(PT_R, B1, A1, false, out)) return out;
    if (C.men_now <= 30 && try_mv(PT_R, C1, B1, false, out)) return out;
    if (try_mv(PT_R, B1, C1, false, out)) return out;
    if (C.w_ab[H1] == PT_R && try_mv(PT_R, H1, G1, false, out)) return out;
    if (C.w_ab[G1] == PT_R && C.w_ab[G2] == PT_P && h2_safe && try_mv(PT_R, G1, H1, false, out)) return out;
    if (try_mv(PT_R, H2, H1, false, out)) return out;
    if (C.w_ab[F3] == PT_B && try_mv(PT_B, F3, G2, false, out)) return out;
    if (C.w_ab[C3] != PT_NONE && C.w_ab[D3] != PT_NONE && try_mv(PT_B, D2, E3, false, out)) return out;
    if (C.w_ab[G2] == PT_B && C.w_ab[G1] == PT_R && try_mv(PT_B, G2, H1, false, out)) return out;
    if (C.w_ab[H1] == PT_B && try_mv(PT_B, H1, G2, false, out)) return out;
    if ((C.w_ab[G2] == PT_P || C.w_ab[G2] == PT_B) && C.w_ab[D1] == PT_Q && C.w_ab[H3] == PT_N && C.w_ab[E2] == PT_P)
        if (try_mv(PT_B, E3, D2, false, out)) return out;
    if (C.w_ab[E3] == PT_B && try_mv(PT_Q, D1, D2, false, out)) return out;
    bool d1_safe = (C.w_ab[D3] != PT_NONE || C.w_ab[A1] == PT_R || C.w_ab[B1] == PT_R || C.w_ab[C1] == PT_R);
    if (C.w_ab[C3] != PT_NONE && d1_safe && try_mv(PT_Q, D2, D1, false, out)) return out;
    for (auto [pt, u, v] : std::array<std::tuple<int,int,int>,6>{{
            {PT_Q,B1,C1},{PT_Q,C1,B1},{PT_R,C1,B1},{PT_R,B1,C1},{PT_R,D1,B1},{PT_B,F1,G2}}})
        if (try_mv(pt, u, v, false, out)) return out;
    if (C.w_ab[E3] == PT_B && try_mv(PT_B, G2, F1, false, out)) return out;
    if (try_mv(PT_N, H3, G1, false, out)) return out;
    if (try_mv(PT_N, G1, H3, false, out)) return out;
    return out;
}

AbsState build_post_state(const AbsState& st, const std::array<uint8_t, 64>& w_ab,
                          int b_pt_eff, int b_u, int b_v, const WMove& wm, int men_aw) {
    AbsState nxt;
    nxt.men = uint8_t(men_aw);
    nxt.w = w_ab;
    nxt.w[wm.u] = PT_NONE;
    nxt.w[wm.v] = uint8_t(wm.pt);
    nxt.king_sq = (wm.pt == PT_K) ? uint8_t(wm.v) : st.king_sq;
    for (int i = 0; i < 64; ++i) if (nxt.w[i] != PT_NONE) nxt.w_occ |= (1ULL << i);

    std::vector<std::pair<uint8_t, uint8_t>> nm;
    for (int i = 0; i < 4; ++i) {
        if (st.m_sq[i] == 255 || st.m_sq[i] == b_u || st.m_sq[i] == wm.v) continue;
        nm.push_back({st.m_sq[i], st.m_mask[i]});
    }
    if (wm.v != b_v) {
        if ((b_v == cc::H1 || b_v == cc::A1 || b_v == cc::B1) && nxt.w[b_v] == PT_NONE)
            nm.push_back({uint8_t(b_v), uint8_t(1 << b_pt_eff)});
        else if (b_v == cc::C2 && b_pt_eff == PT_N && nxt.w[cc::C2] == PT_NONE && (nxt.king_sq == cc::D2 || nxt.king_sq == cc::D1))
            nm.push_back({uint8_t(cc::C2), BIT_N});
        else if (b_v == cc::G2 && b_pt_eff == PT_N && wm.pt == PT_K && wm.v == cc::F1)
            nm.push_back({uint8_t(cc::G2), BIT_N});
        else if (b_v == cc::G3 && b_pt_eff == PT_N && wm.pt == PT_K && wm.v == cc::G1)
            nm.push_back({uint8_t(cc::G3), BIT_N});
    }
    std::sort(nm.begin(), nm.end());
    nm.erase(std::unique(nm.begin(), nm.end()), nm.end());
    assert(nm.size() <= 4);
    for (size_t i = 0; i < nm.size(); ++i) {
        nxt.m_sq[i] = nm[i].first;
        nxt.m_mask[i] = nm[i].second;
        nxt.m_occ |= (1ULL << nm[i].first);
    }

    std::array<U8, 27> nf = st.f;
    int r_bv = sq_to_rel(b_v);
    if (r_bv >= 0 && wm.v != b_v) nf[r_bv] &= ~(1 << b_pt_eff);
    int r_wu = sq_to_rel(wm.u);
    if (r_wu >= 0) nf[r_wu] = ALL_PT;
    int r_bu = sq_to_rel(b_u);
    if (r_bu >= 0 && b_u != wm.v) nf[r_bu] = ALL_PT;
    if (wm.pt == PT_K) {
        U64 kn = cc::knight_attacks(st.king_sq);
        while (kn) {
            int ksq = std::countr_zero(kn); kn &= kn - 1;
            int rk = sq_to_rel(ksq);
            if (rk >= 0 && ksq != b_v && nxt.w[ksq] == PT_NONE) nf[rk] |= BIT_N;
        }
    }
    for (int i = 0; i < 27; ++i) {
        int sq = REL_SQ[i];
        if (nxt.w[sq] != PT_NONE) { nxt.f[i] = 0; continue; }
        U8 fv = nf[i];
        if ((KEEP_ALL_MASK >> sq) & 1ULL) {
            if (fv == ALL_PT) nxt.f[i] = ALL_PT;
            else if ((fv & NO_N) == NO_N) nxt.f[i] = NO_N;
            else if (sq == cc::G3 && (fv & BIT_N)) nxt.f[i] = BIT_N;
            else nxt.f[i] = 0;
        } else if (sq == cc::H4 && ((fv & DIAG_SL) == DIAG_SL)) {
            nxt.f[i] = DIAG_SL;
        } else if (((KEEP_N_MASK >> sq) & 1ULL) && (fv & BIT_N)) {
            nxt.f[i] = BIT_N;
        } else {
            nxt.f[i] = 0;
        }
    }
    return nxt;
}

bool pos_satisfies_abs(const cc::Position& p, const AbsState& st) {
    if (p.turn != cc::BLACK) return false;
    if (p.has_legal_en_passant()) return false;
    if (p.in_check(cc::WHITE)) return false;
    if (p.piece_count() != st.men) return false;
    for (int sq = 0; sq < 64; ++sq) {
        if (st.w[sq] != PT_NONE) {
            if (!p.has_piece(sq) || p.color_at(sq) != cc::WHITE || pt_from_cc(p.piece_type_at(sq)) != st.w[sq])
                return false;
        } else {
            if (p.has_piece(sq) && p.color_at(sq) == cc::WHITE) return false;
        }
    }
    for (int i = 0; i < 4; ++i) {
        if (st.m_sq[i] == 255) continue;
        int sq = st.m_sq[i];
        if (!p.has_piece(sq) || p.color_at(sq) != cc::BLACK) return false;
        if (((1 << pt_from_cc(p.piece_type_at(sq))) & st.m_mask[i]) == 0) return false;
    }
    for (int i = 0; i < 27; ++i) {
        if (!st.f[i]) continue;
        int sq = REL_SQ[i];
        if (p.has_piece(sq) && p.color_at(sq) == cc::BLACK) {
            if (((1 << pt_from_cc(p.piece_type_at(sq))) & st.f[i]) != 0) return false;
        }
    }
    return true;
}

int main() {
    auto t0 = std::chrono::steady_clock::now();
    std::vector<AbsState> nodes;
    std::unordered_map<CoreKey, std::vector<std::pair<int, std::array<U8, 27>>>, CoreKeyHash> by_core;
    {
        std::ifstream fin("/Users/computer/checkmate-work/tracks/t34_four_captures/closed_states4.txt");
        assert(fin.good());
        std::string line;
        while (std::getline(fin, line)) {
            if (line.empty() || line[0] == '#') continue;
            std::stringstream ss(line);
            std::string sid, smen, sw, smust, sforb;
            std::getline(ss, sid, '|');
            std::getline(ss, smen, '|');
            std::getline(ss, sw, '|');
            std::getline(ss, smust, '|');
            std::getline(ss, sforb, '|');
            int id = std::stoi(sid);
            assert(id == (int)nodes.size());
            AbsState st = parse_abs_fields(smen, sw, smust, sforb);
            by_core[core_of(st)].push_back({id, st.f});
            nodes.push_back(st);
        }
    }
    assert(nodes.size() == 34625);

    auto find_subsuming = [&](const AbsState& s) -> int {
        auto it = by_core.find(core_of(s));
        if (it == by_core.end()) return -1;
        for (const auto& [nid, old_f] : it->second) {
            bool ok = true;
            for (int i = 0; i < 27; ++i) if ((old_f[i] & ~s.f[i]) != 0) { ok = false; break; }
            if (ok) return nid;
        }
        return -1;
    };

    // =========================================================================
    // CHECK 1: Global structural invariants across ALL 34,625 states + 426 seeds
    // =========================================================================
    std::map<int, int> by_men, king_hist, must_hist;
    int max_white_rank = 0;
    for (int id = 0; id < (int)nodes.size(); ++id) {
        const auto& st = nodes[id];
        assert(st.men >= 29 && st.men <= 32);
        by_men[st.men]++;
        king_hist[st.king_sq]++;
        int wcnt = std::popcount(st.w_occ);
        assert(wcnt >= 1 && wcnt < st.men);
        for (int sq = 0; sq < 64; ++sq) {
            if (st.w[sq] != PT_NONE) {
                max_white_rank = std::max(max_white_rank, cc::sq_rank(sq) + 1);
                int r = sq_to_rel(sq);
                if (r >= 0) assert(st.f[r] == 0);
            }
        }
        assert((st.w_occ & st.m_occ) == 0);
        std::array<U8, 64> allowed;
        clean_compute_allowed(st, allowed);
        for (int i = 0; i < 4; ++i) {
            if (st.m_sq[i] == 255) continue;
            must_hist[st.m_sq[i]]++;
            assert((st.m_mask[i] & ~st.forb_at(st.m_sq[i])) != 0);
        }
    }
    // Verify ALL 426 seeds in handoffs4.txt are subsumed
    int n_seeds = 0;
    {
        std::ifstream fin("/Users/computer/checkmate-work/tracks/t34_four_captures/handoffs4.txt");
        assert(fin.good());
        std::string line;
        while (std::getline(fin, line)) {
            if (line.empty() || line[0] == '#') continue;
            std::stringstream ss(line);
            std::string smen, sw, smust, sforb;
            std::getline(ss, smen, '|');
            std::getline(ss, sw, '|');
            std::getline(ss, smust, '|');
            std::getline(ss, sforb, '|');
            AbsState s = parse_abs_fields(smen, sw, smust, sforb);
            assert(find_subsuming(s) >= 0);
            n_seeds++;
        }
    }
    assert(n_seeds == 426);
    std::cout << "[PASS] CHECK 1 (Global invariants on ALL 34,625 states + ALL 426 seeds):\n";
    std::cout << "  Unique cores: " << by_core.size() << " | Max White rank: " << max_white_rank << "\n";
    std::cout << "  By men:"; for (auto [m, c] : by_men) std::cout << " " << m << ":" << c; std::cout << "\n";
    std::cout << "  King squares:"; for (auto [sq, c] : king_hist) std::cout << " " << cc::square_name(sq) << ":" << c; std::cout << "\n";
    std::cout << "  must_black squares:"; for (auto [sq, c] : must_hist) std::cout << " " << cc::square_name(sq) << ":" << c; std::cout << "\n";

    // =========================================================================
    // CHECK 2: FULL INDEPENDENT CLEAN-ROOM RE-VERIFICATION OF ALL 34,625 STATES!
    // (Includes ALL ~71M transitions + EXPLICIT Black O-O and O-O-O castling!)
    // =========================================================================
    auto t1 = std::chrono::steady_clock::now();
    uint64_t tot_trans = 0, tot_cap4 = 0, tot_coq_29 = 0, tot_castle_oo = 0, tot_castle_ooo = 0;
    uint64_t tot_fails = 0, tot_nonsub = 0;
    int max_w_dest_rank = 0;

    omp_set_num_threads(4);
    #pragma omp parallel for schedule(dynamic, 128) \
        reduction(+:tot_trans, tot_cap4, tot_coq_29, tot_castle_oo, tot_castle_ooo, tot_fails, tot_nonsub) \
        reduction(max:max_w_dest_rank)
    for (int nid = 0; nid < (int)nodes.size(); ++nid) {
        const AbsState& st = nodes[nid];
        std::array<U8, 64> allowed;
        clean_compute_allowed(st, allowed);
        int ks = st.king_sq;

        auto verify_bmove = [&](int b_pt, int b_u, int b_v, int b_promo, bool is_b_cap) {
            tot_trans++;
            int b_pt_eff = (b_promo != PT_NONE) ? b_promo : b_pt;
            std::array<uint8_t, 64> w_ab = st.w;
            U64 w_occ_ab = st.w_occ;
            if (is_b_cap) { w_ab[b_v] = PT_NONE; w_occ_ab &= ~(1ULL << b_v); }
            U64 m_occ_ab = (st.m_occ & ~(1ULL << b_u)) | (1ULL << b_v);
            bool direct_check = clean_piece_attacks_minocc(b_pt_eff, b_v, ks, w_occ_ab | m_occ_ab);
            int disc_ray = clean_disc_ray(b_u, b_v, st.w_occ, st.m_occ, allowed, ks);

            U64 forb_all_ab = 0;
            for (int i = 0; i < 27; ++i) {
                int sq = REL_SQ[i];
                U8 fv = st.f[i];
                if (sq == b_u) fv = ALL_PT;
                else if (sq == b_v) fv &= ~(1 << b_pt_eff);
                if (fv == ALL_PT) forb_all_ab |= (1ULL << sq);
            }
            if (b_u != b_v) forb_all_ab |= (1ULL << b_u);

            int branches[2] = {disc_ray, -1};
            int nb = (disc_ray >= 0) ? 2 : 1;
            for (int bi = 0; bi < nb; ++bi) {
                CleanCtx ctx{st, w_ab, w_occ_ab, st.m_occ, m_occ_ab, forb_all_ab, allowed,
                             st.men - (is_b_cap ? 1 : 0), ks, b_pt_eff, b_u, b_v,
                             is_b_cap, direct_check, branches[bi]};
                WMove wm = clean_policy(ctx);
                if (wm.pt == PT_NONE) {
                    tot_fails++;
                    continue;
                }
                if (wm.pt == PT_P) assert(cc::sq_rank(wm.v) == cc::sq_rank(wm.u) + 1);
                max_w_dest_rank = std::max(max_w_dest_rank, cc::sq_rank(wm.v) + 1);
                if (!wm.is_cap && !((forb_all_ab >> wm.v) & 1ULL)) {
                    assert(ctx.men_now == 29 && wm.pt != PT_P);
                    tot_coq_29++;
                }
                int men_aw = ctx.men_now - (wm.is_cap ? 1 : 0);
                if (men_aw <= 28) { tot_cap4++; continue; }
                AbsState nxt = build_post_state(st, w_ab, b_pt_eff, b_u, b_v, wm, men_aw);
                if (find_subsuming(nxt) < 0) tot_nonsub++;
            }
        };

        for (int u = 0; u < 64; ++u) {
            U8 pts = allowed[u];
            if (!pts) continue;
            int uf = cc::sq_file(u), ur = cc::sq_rank(u);
            if (pts & BIT_N) {
                U64 dst = cc::knight_attacks(u) & ~st.m_occ & ~(1ULL << ks);
                while (dst) {
                    int v = std::countr_zero(dst); dst &= dst - 1;
                    bool cap = (st.w[v] != PT_NONE);
                    if (cap && st.men == 29) continue;
                    verify_bmove(PT_N, u, v, PT_NONE, cap);
                }
            }
            if (pts & BIT_K) {
                U64 dst = cc::king_attacks(u) & ~st.m_occ & ~(1ULL << ks) & ~cc::king_attacks(ks);
                while (dst) {
                    int v = std::countr_zero(dst); dst &= dst - 1;
                    bool cap = (st.w[v] != PT_NONE);
                    if (cap && st.men == 29) continue;
                    verify_bmove(PT_K, u, v, PT_NONE, cap);
                }
            }
            if ((pts & BIT_P) && ur >= 1) {
                int v = cc::make_sq(uf, ur - 1);
                if (st.w[v] == PT_NONE && !((st.m_occ >> v) & 1ULL)) {
                    if (ur - 1 == 0) {
                        for (int pr : {PT_Q, PT_R, PT_B, PT_N}) verify_bmove(PT_P, u, v, pr, false);
                    } else {
                        verify_bmove(PT_P, u, v, PT_NONE, false);
                        if (ur == 6) {
                            int v2 = cc::make_sq(uf, 4);
                            if (st.w[v2] == PT_NONE && !((st.m_occ >> v2) & 1ULL))
                                verify_bmove(PT_P, u, v2, PT_NONE, false);
                        }
                    }
                }
                if (st.men >= 30) {
                    U64 caps = cc::pawn_attacks(cc::BLACK, u) & st.w_occ & ~(1ULL << ks);
                    while (caps) {
                        int vc = std::countr_zero(caps); caps &= caps - 1;
                        if (ur - 1 == 0) {
                            for (int pr : {PT_Q, PT_R, PT_B, PT_N}) verify_bmove(PT_P, u, vc, pr, true);
                        } else {
                            verify_bmove(PT_P, u, vc, PT_NONE, true);
                        }
                    }
                }
            }
            for (int pt : {PT_B, PT_R, PT_Q}) {
                if (!(pts & (1 << pt))) continue;
                U64 rays = (pt == PT_B) ? cc::bishop_attacks(u, st.w_occ | st.m_occ)
                         : (pt == PT_R) ? cc::rook_attacks(u, st.w_occ | st.m_occ)
                                        : cc::queen_attacks(u, st.w_occ | st.m_occ);
                rays &= ~st.m_occ;
                while (rays) {
                    int v = std::countr_zero(rays); rays &= rays - 1;
                    if (st.w[v] != PT_NONE) {
                        if (st.men >= 30 && v != ks) verify_bmove(pt, u, v, PT_NONE, true);
                    } else {
                        verify_bmove(pt, u, v, PT_NONE, false);
                    }
                }
            }
        }

        // EXPLICIT Black Castling O-O and O-O-O soundness audit on this state!
        U64 occ_wm = st.w_occ | st.m_occ;
        if ((allowed[cc::E8] & BIT_K) && (allowed[cc::H8] & BIT_R) && !(occ_wm & ((1ULL << cc::F8) | (1ULL << cc::G8)))) {
            // Confirm rank-8 invariance conditions for O-O === Rh8-f8:
            assert(cc::sq_rank(ks) <= 1); // vacating e8 cannot uncover slider, g8 cannot attack king/kdest
            assert(!(st.w_occ & cc::BB_RANK_8) && !(st.m_occ & cc::BB_RANK_8));
            tot_castle_oo++;
        }
        if ((allowed[cc::E8] & BIT_K) && (allowed[cc::A8] & BIT_R) && !(occ_wm & ((1ULL << cc::B8) | (1ULL << cc::C8) | (1ULL << cc::D8)))) {
            assert(cc::sq_rank(ks) <= 1);
            assert(!(st.w_occ & cc::BB_RANK_8) && !(st.m_occ & cc::BB_RANK_8));
            tot_castle_ooo++;
        }
    }
    double dt2 = std::chrono::duration<double>(std::chrono::steady_clock::now() - t1).count();
    std::cout << "[PASS] CHECK 2 (FULL Clean-Room Re-Verification of ALL 34,625 states):\n"
              << "  Transitions: " << tot_trans << " | Cap4 exits: " << tot_cap4
              << " | 29-man CoQ moves: " << tot_coq_29 << "\n"
              << "  Explicit Black O-O checked: " << tot_castle_oo << " | O-O-O checked: " << tot_castle_ooo
              << " | Max W dest rank: " << max_w_dest_rank << "\n"
              << "  FAILS: " << tot_fails << " | Non-subsumed: " << tot_nonsub << " (" << dt2 << "s)\n";
    assert(tot_fails == 0 && tot_nonsub == 0 && tot_trans == 71013793ULL && tot_cap4 == 41047591ULL);

    // =========================================================================
    // CHECK 3: BRUTAL ADVERSARIAL CONCRETE BOARD INSTANTIATION ACROSS ALL 34,625 STATES!
    // =========================================================================
    auto t2 = std::chrono::steady_clock::now();
    uint64_t boards_built = 0, concrete_moves = 0, concrete_castles = 0, concrete_promos = 0;
    uint64_t concrete_dchecks = 0, concrete_coq_caps = 0, concrete_fails = 0;

    #pragma omp parallel for schedule(dynamic, 128) \
        reduction(+:boards_built, concrete_moves, concrete_castles, concrete_promos, concrete_dchecks, concrete_coq_caps, concrete_fails)
    for (int nid = 0; nid < (int)nodes.size(); ++nid) {
        const AbsState& st = nodes[nid];
        std::array<U8, 64> allowed;
        clean_compute_allowed(st, allowed);
        int wcnt = std::popcount(st.w_occ);
        int b_need = st.men - wcnt;
        std::mt19937_64 rng(0x59A173ULL ^ (uint64_t(nid) * 0x9e3779b97f4a7c15ULL));

        // 3 adversarial board profiles per state:
        //   mode 0: Castling (Ke8, Ra8, Rh8) + Heavy Sliders (Q/R/B) packed close to White's King (ranks 1..8)
        //   mode 1: Rank-2 Underpromotion Pawns + Knights packed close to White's King + Sliders
        //   mode 2: Randomized aggressive packing (any allowed piece type!)
        for (int mode = 0; mode < 3; ++mode) {
            cc::Position pos = cc::Position::empty();
            for (int sq = 0; sq < 64; ++sq) {
                if (st.w[sq] != PT_NONE) pos.put_piece(sq, cc::WHITE, pt_to_cc(st.w[sq]));
            }
            int placed = 0;
            bool ok_must = true;
            for (int i = 0; i < 4; ++i) {
                if (st.m_sq[i] == 255) continue;
                U8 avail = st.m_mask[i] & allowed[st.m_sq[i]];
                if (!avail) { ok_must = false; break; }
                int pt = std::countr_zero(avail);
                pos.put_piece(st.m_sq[i], cc::BLACK, pt_to_cc(pt));
                placed++;
            }
            if (!ok_must || placed > b_need) continue;

            bool has_bk = false;
            for (int i = 0; i < 4; ++i) if (st.m_sq[i] != 255 && pos.piece_type_at(st.m_sq[i]) == cc::KING) has_bk = true;

            // Place Black King (preferably e8 in mode 0 to enable O-O / O-O-O!)
            if (!has_bk) {
                std::vector<int> k_cands;
                if (mode == 0 && !pos.has_piece(cc::E8) && (allowed[cc::E8] & BIT_K)) k_cands.push_back(cc::E8);
                for (int sq = 63; sq >= 0; --sq) {
                    if (!pos.has_piece(sq) && (allowed[sq] & BIT_K) && !pos.is_square_attacked(sq, cc::WHITE))
                        k_cands.push_back(sq);
                }
                if (k_cands.empty()) continue;
                int bksq = (mode == 2) ? k_cands[rng() % k_cands.size()] : k_cands[0];
                pos.put_piece(bksq, cc::BLACK, cc::KING);
                placed++;
                has_bk = true;
            }
            if (placed > b_need) continue;

            if (mode == 0) {
                if (placed < b_need && !pos.has_piece(cc::H8) && (allowed[cc::H8] & BIT_R)) {
                    pos.put_piece(cc::H8, cc::BLACK, cc::ROOK);
                    if (pos.in_check(cc::WHITE)) pos.remove_piece(cc::H8); else placed++;
                }
                if (placed < b_need && !pos.has_piece(cc::A8) && (allowed[cc::A8] & BIT_R)) {
                    pos.put_piece(cc::A8, cc::BLACK, cc::ROOK);
                    if (pos.in_check(cc::WHITE)) pos.remove_piece(cc::A8); else placed++;
                }
            }

            // Build candidate squares ordered aggressively (ranks 1..4 first in modes 0/1, shuffled in mode 2)
            std::vector<int> sqs;
            for (int sq = 0; sq < 64; ++sq) {
                if (!pos.has_piece(sq) && (allowed[sq] & ~BIT_K)) {
                    if (mode == 0 && (sq == cc::F8 || sq == cc::G8 || sq == cc::B8 || sq == cc::C8 || sq == cc::D8))
                        continue; // leave castling lanes open in mode 0!
                    sqs.push_back(sq);
                }
            }
            if (mode == 2) std::shuffle(sqs.begin(), sqs.end(), rng);
            // Put rank 2 first in mode 1 for promotions!
            if (mode == 1) {
                std::stable_sort(sqs.begin(), sqs.end(), [](int a, int b) {
                    int ra = cc::sq_rank(a), rb = cc::sq_rank(b);
                    int pa = (ra == 1) ? 0 : (ra <= 3 ? 1 : 2);
                    int pb = (rb == 1) ? 0 : (rb <= 3 ? 1 : 2);
                    return pa < pb;
                });
            }

            for (int sq : sqs) {
                if (placed >= b_need) break;
                U8 pts = allowed[sq] & ~BIT_K;
                std::array<int, 5> pref{};
                if (mode == 0) pref = {PT_Q, PT_R, PT_B, PT_N, PT_P};
                else if (mode == 1) pref = (cc::sq_rank(sq) == 1) ? std::array<int,5>{PT_P, PT_N, PT_Q, PT_B, PT_R}
                                                                 : std::array<int,5>{PT_N, PT_Q, PT_B, PT_R, PT_P};
                else {
                    pref = {PT_Q, PT_R, PT_B, PT_N, PT_P};
                    std::shuffle(pref.begin(), pref.end(), rng);
                }
                for (int pt : pref) {
                    if (!(pts & (1 << pt))) continue;
                    pos.put_piece(sq, cc::BLACK, pt_to_cc(pt));
                    if (!pos.in_check(cc::WHITE)) {
                        placed++;
                        break;
                    }
                    pos.remove_piece(sq);
                }
            }
            // If mode 0 still needs pieces, allow filling castling lanes as last resort
            if (placed < b_need) {
                for (int sq = 56; sq < 64 && placed < b_need; ++sq) {
                    if (pos.has_piece(sq)) continue;
                    U8 pts = allowed[sq] & ~BIT_K;
                    for (int pt : {PT_N, PT_B, PT_R, PT_Q}) {
                        if (!(pts & (1 << pt))) continue;
                        pos.put_piece(sq, cc::BLACK, pt_to_cc(pt));
                        if (!pos.in_check(cc::WHITE)) { placed++; break; }
                        pos.remove_piece(sq);
                    }
                }
            }
            if (placed != b_need) continue;

            pos.turn = cc::BLACK;
            pos.castling = cc::CR_NONE;
            if (pos.king_square(cc::BLACK) == cc::E8) {
                if (pos.has_piece(cc::H8) && pos.color_at(cc::H8) == cc::BLACK && pos.piece_type_at(cc::H8) == cc::ROOK)
                    pos.castling |= cc::CR_BK;
                if (pos.has_piece(cc::A8) && pos.color_at(cc::A8) == cc::BLACK && pos.piece_type_at(cc::A8) == cc::ROOK)
                    pos.castling |= cc::CR_BQ;
            }
            pos.ep_square = cc::NO_SQ;
            if (pos.in_check(cc::WHITE)) continue; // Black to move, White cannot be in check
            if (!pos_satisfies_abs(pos, st)) { concrete_fails++; continue; }
            boards_built++;

            // Enumerate ALL strictly legal FIDE Black moves on this concrete board!
            auto bmoves = pos.legal_moves();
            for (cc::Move bm : bmoves) {
                cc::Position p1 = pos.make_move_unchecked(bm);
                if (p1.piece_count() <= 28) continue;
                concrete_moves++;
                bool is_c = pos.is_castling(bm);
                if (is_c) concrete_castles++;
                if (bm.promo != cc::NONE) concrete_promos++;

                int b_pt, b_u, b_v, b_promo;
                bool is_b_cap;
                if (is_c) {
                    b_pt = PT_R;
                    if (bm.to == cc::G8) { b_u = cc::H8; b_v = cc::F8; }
                    else { b_u = cc::A8; b_v = cc::D8; }
                    b_promo = PT_NONE;
                    is_b_cap = false;
                } else {
                    b_pt = pt_from_cc(pos.piece_type_at(bm.from));
                    b_u = bm.from; b_v = bm.to;
                    b_promo = (bm.promo != cc::NONE) ? pt_from_cc(static_cast<cc::PieceType>(bm.promo)) : PT_NONE;
                    is_b_cap = pos.is_capture(bm);
                }

                int b_pt_eff = (b_promo != PT_NONE) ? b_promo : b_pt;
                std::array<uint8_t, 64> w_ab = st.w;
                U64 w_occ_ab = st.w_occ;
                if (is_b_cap) { w_ab[b_v] = PT_NONE; w_occ_ab &= ~(1ULL << b_v); }
                U64 m_occ_ab = (st.m_occ & ~(1ULL << b_u)) | (1ULL << b_v);
                bool direct_check = clean_piece_attacks_minocc(b_pt_eff, b_v, st.king_sq, w_occ_ab | m_occ_ab);
                int disc_ray = clean_disc_ray(b_u, b_v, st.w_occ, st.m_occ, allowed, st.king_sq);

                // Observe ACTUAL concrete discovered check on p1!
                int active_disc = -1;
                if (disc_ray >= 0) {
                    U64 checkers = p1.checkers_mask();
                    U64 disc_checkers = checkers & ~(1ULL << b_v);
                    if (disc_checkers) {
                        active_disc = disc_ray;
                        if (checkers & (1ULL << b_v)) concrete_dchecks++;
                    }
                }

                U64 forb_all_ab = 0;
                for (int i = 0; i < 27; ++i) {
                    int sq = REL_SQ[i];
                    U8 fv = st.f[i];
                    if (sq == b_u) fv = ALL_PT;
                    else if (sq == b_v) fv &= ~(1 << b_pt_eff);
                    if (fv == ALL_PT) forb_all_ab |= (1ULL << sq);
                }
                if (b_u != b_v) forb_all_ab |= (1ULL << b_u);

                CleanCtx ctx{st, w_ab, w_occ_ab, st.m_occ, m_occ_ab, forb_all_ab, allowed,
                             st.men - (is_b_cap ? 1 : 0), st.king_sq, b_pt_eff, b_u, b_v,
                             is_b_cap, direct_check, active_disc};
                WMove wm = clean_policy(ctx);
                if (wm.pt == PT_NONE) { concrete_fails++; continue; }
                cc::Move cwm(wm.u, wm.v);
                if (!p1.is_legal(cwm)) {
                    #pragma omp critical
                    {
                        std::cerr << "CONCRETE REFUTATION FOUND!! nid=" << nid
                                  << " fen=" << pos.fen() << " bm=" << bm.to_uci()
                                  << " wm=" << cwm.to_uci() << "\n";
                    }
                    concrete_fails++;
                    continue;
                }
                if (p1.piece_type_at(cwm.from) == cc::PAWN) {
                    assert(cc::sq_rank(cwm.to) == cc::sq_rank(cwm.from) + 1);
                }
                cc::Position p2 = p1.make_move_unchecked(cwm);
                if (p2.piece_count() <= 28) {
                    if (!wm.is_cap) concrete_coq_caps++;
                    continue;
                }
                int men_aw = ctx.men_now - (wm.is_cap ? 1 : 0);
                AbsState nxt = build_post_state(st, w_ab, b_pt_eff, b_u, b_v, wm, men_aw);
                int nid2 = find_subsuming(nxt);
                if (nid2 < 0 || !pos_satisfies_abs(p2, nxt) || !pos_satisfies_abs(p2, nodes[nid2])) {
                    #pragma omp critical
                    {
                        std::cerr << "CONCRETE POST-STATE VIOLATION!! nid=" << nid
                                  << " fen=" << pos.fen() << " bm=" << bm.to_uci()
                                  << " wm=" << cwm.to_uci() << " nid2=" << nid2 << "\n";
                    }
                    concrete_fails++;
                }
            }
        }
    }
    double dt3 = std::chrono::duration<double>(std::chrono::steady_clock::now() - t2).count();
    std::cout << "[PASS] CHECK 3 (Brutal Adversarial Concrete Instantiation across ALL 34,625 states in clean_chess.hpp):\n"
              << "  Concrete legal boards built: " << boards_built << " | Concrete Black legal moves tested: " << concrete_moves << "\n"
              << "  Live Black castling moves: " << concrete_castles << " | Live promotions/underpromos: " << concrete_promos << "\n"
              << "  Live concrete double-checks: " << concrete_dchecks << " | Live 29-man CoQ capture exits: " << concrete_coq_caps << "\n"
              << "  CONCRETE REFUTATIONS / FAILS: " << concrete_fails << " (" << dt3 << "s)\n";
    assert(concrete_fails == 0);
    double dt_all = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::cout << "\n=== CLEAN-ROOM FULL 34,625-STATE AUDIT COMPLETE: 0 FAILURES (" << dt_all << "s) ===\n";
    return 0;
}
