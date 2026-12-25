// Fast C++20 + OpenMP enumerator & retrograde analyzer for Nv0 pawn checkmates (5v0 sanity check + 6v0 analysis).
// Checks geometric candidates, 1/2/3/4-ply retractions, greedy origin-file assignments,
// and exact capture-budget bounds for 6v0.
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;

using u64 = uint64_t;

static u64 KING_ATT[64];
static u64 WPAWN_ATT[64]; // squares attacked BY a White pawn on sq
static u64 BPAWN_ATT[64]; // squares attacked BY a Black pawn on sq
static u64 KNIGHT_ATT[64];
static u64 RAY_ATT[64][8]; // 0..3 rook (N,S,E,W), 4..7 bishop (NE,NW,SE,SW)

static inline int file_of(int s) { return s & 7; }
static inline int rank_of(int s) { return s >> 3; }
static inline int make_sq(int f, int r) { return (r << 3) | f; }
static inline u64 bit(int s) { return 1ULL << s; }

void init_tables() {
    for (int s = 0; s < 64; s++) {
        int f = file_of(s), r = rank_of(s);
        u64 ka = 0, na = 0, wpa = 0, bpa = 0;
        for (int df = -1; df <= 1; df++)
            for (int dr = -1; dr <= 1; dr++)
                if ((df || dr) && f + df >= 0 && f + df < 8 && r + dr >= 0 && r + dr < 8)
                    ka |= bit(make_sq(f + df, r + dr));
        KING_ATT[s] = ka;
        const int kn[8][2] = {{1,2},{2,1},{-1,2},{-2,1},{1,-2},{2,-1},{-1,-2},{-2,-1}};
        for (auto &d : kn)
            if (f + d[0] >= 0 && f + d[0] < 8 && r + d[1] >= 0 && r + d[1] < 8)
                na |= bit(make_sq(f + d[0], r + d[1]));
        KNIGHT_ATT[s] = na;
        if (r + 1 < 8) {
            if (f > 0) wpa |= bit(make_sq(f - 1, r + 1));
            if (f < 7) wpa |= bit(make_sq(f + 1, r + 1));
        }
        if (r - 1 >= 0) {
            if (f > 0) bpa |= bit(make_sq(f - 1, r - 1));
            if (f < 7) bpa |= bit(make_sq(f + 1, r - 1));
        }
        WPAWN_ATT[s] = wpa;
        BPAWN_ATT[s] = bpa;
    }
}

// Check if White pawns bitmask wp has a valid injective home-file assignment (each White pawn at (f,r) advanced d = r-1 ranks, interval [max(0,f-d), min(7,f+d)])
static inline bool white_origins_ok(u64 wp) {
    pair<int,int> iv[8];
    int n = 0;
    u64 tmp = wp;
    while (tmp) {
        int s = __builtin_ctzll(tmp);
        tmp &= tmp - 1;
        int f = file_of(s), r = rank_of(s);
        int d = r - 1; // home rank is r=1 (rank 2)
        int lo = max(0, f - d), hi = min(7, f + d);
        iv[n++] = {hi, lo};
    }
    // Sort by right endpoint hi ascending (small n <= 6: insertion sort)
    for (int i = 1; i < n; i++) {
        auto x = iv[i];
        int j = i - 1;
        while (j >= 0 && iv[j] > x) { iv[j + 1] = iv[j]; j--; }
        iv[j + 1] = x;
    }
    int used = 0;
    for (int i = 0; i < n; i++) {
        int lo = iv[i].second, hi = iv[i].first;
        bool ok = false;
        for (int f = lo; f <= hi; f++) {
            if (!(used & (1 << f))) { used |= (1 << f); ok = true; break; }
        }
        if (!ok) return false;
    }
    return true;
}

// Minimum total file-shift captures needed by White pawns wp (with distinct home files)
static inline int min_white_pawn_captures(u64 wp) {
    int f_arr[8], d_arr[8], n = 0;
    u64 tmp = wp;
    while (tmp) {
        int s = __builtin_ctzll(tmp);
        tmp &= tmp - 1;
        f_arr[n] = file_of(s);
        d_arr[n] = rank_of(s) - 1;
        n++;
    }
    // DP over mask of assigned home files (2^8 = 256 states!)
    int dp[256];
    fill(dp, dp + 256, 99);
    dp[0] = 0;
    for (int i = 0; i < n; i++) {
        int ndp[256];
        fill(ndp, ndp + 256, 99);
        int lo = max(0, f_arr[i] - d_arr[i]), hi = min(7, f_arr[i] + d_arr[i]);
        for (int m = 0; m < 256; m++) {
            if (dp[m] >= 99) continue;
            for (int f = lo; f <= hi; f++) {
                if (!(m & (1 << f))) {
                    int c = dp[m] + abs(f_arr[i] - f);
                    if (c < ndp[m | (1 << f)]) ndp[m | (1 << f)] = c;
                }
            }
        }
        memcpy(dp, ndp, sizeof(dp));
    }
    int best = 99;
    for (int m = 0; m < 256; m++) best = min(best, dp[m]);
    return best;
}

// Attack checks on a small board (for retractions!)
// Pieces: 0=empty, 1=WP, 2=WN, 3=WB, 4=WR, 5=WQ, 6=WK, 7=BP, 8=BN, 9=BB, 10=BR, 11=BQ, 12=BK
static inline bool sq_attacked_by_white(int sq, int wk, u64 wp, u64 wpieces_mask, const uint8_t board[64]) {
    if (KING_ATT[sq] & bit(wk)) return true;
    // White pawns attacking sq sit on BPAWN_ATT[sq]
    if (BPAWN_ATT[sq] & wp) return true;
    // Any extra restored White pieces? (During retractions we may restore White victims!)
    if (!wpieces_mask) return false;
    u64 occ = 0;
    for (int s = 0; s < 64; s++) if (board[s]) occ |= bit(s);
    u64 tmp = wpieces_mask;
    while (tmp) {
        int s = __builtin_ctzll(tmp); tmp &= tmp - 1;
        uint8_t p = board[s];
        if (p == 2) { if (KNIGHT_ATT[s] & bit(sq)) return true; }
        else if (p == 3 || p == 5) {
            int f1 = file_of(s), r1 = rank_of(s), f2 = file_of(sq), r2 = rank_of(sq);
            if (abs(f1 - f2) == abs(r1 - r2)) {
                int df = (f2 > f1) ? 1 : -1, dr = (r2 > r1) ? 1 : -1;
                bool blk = false;
                for (int ff = f1 + df, rr = r1 + dr; ff != f2; ff += df, rr += dr)
                    if (occ & bit(make_sq(ff, rr))) { blk = true; break; }
                if (!blk) return true;
            }
        }
        if (p == 4 || p == 5) {
            int f1 = file_of(s), r1 = rank_of(s), f2 = file_of(sq), r2 = rank_of(sq);
            if (f1 == f2 || r1 == r2) {
                int df = (f2 > f1) ? 1 : (f2 < f1 ? -1 : 0);
                int dr = (r2 > r1) ? 1 : (r2 < r1 ? -1 : 0);
                bool blk = false;
                for (int ff = f1 + df, rr = r1 + dr; ff != f2 || rr != r2; ff += df, rr += dr)
                    if (occ & bit(make_sq(ff, rr))) { blk = true; break; }
                if (!blk) return true;
            }
        }
    }
    return false;
}

// Fast exact check: for Nv0 mate (wk, bk, chk, wp_all), check retractions up to depth 3 and depth 4!
// Wait: On ply -1 (White's last move = checking pawn chk!):
//   Possible origins of chk (at (fc, rc)):
//     1) Quiet 1-step: (fc, rc-1) must be empty. (If rc >= 2, i.e., rank 3..7).
//     2) Quiet 2-step: (fc, 1) and (fc, 2) must BOTH be empty (only when rc == 3, i.e. rank 4!).
//     3) Capture: (fc-1, rc-1) or (fc+1, rc-1) must be empty (and we restore ANY Black non-king piece on chk: P/N/B/R/Q — note if P, rc must be in 1..6!).
//     4) En passant: (fc-1, rc-1) or (fc+1, rc-1) empty AND rc == 5 (rank 6!), restoring Black pawn on (fc, 4) which MUST have just moved from (fc, 6) -> BOTH (fc, 5) and (fc, 6) empty! Wait: (fc, 5) is chk's square (empty before move!), (fc, 4) must be empty in mate board!
//   In ALL cases, before White's last move, Black was NOT in check from White!
//     (Because White's other pieces are ONLY wk and wp_other, NEITHER attacks bk anyway! Unless chk was moved off a square? No, only pawns and wk exist, so moving chk back NEVER uncovers a check on bk!)
//     Wait: what about restoring a Black victim on chk? Could the restored Black victim check wk?
//     YES! Before White's last move, it was White's turn, so White's king COULD be in check! (Wait: White's king CAN be in check before White's move, as long as White's move resolves it — which capturing the checking Black piece on chk DOES! Wait: if the Black victim on chk is a KNIGHT or BISHOP/ROOK/QUEEN/PAWN that checks wk, capturing it on chk resolves the check! What if we just check: after undoing White's last move (ply -1), is Black's king safe? ALWAYS YES because wp_other never attacks bk and wk is non-adjacent to bk!)
//     HOLD ON! That's why in 5v0, ply-1 failure is ONLY when ALL origins of chk are blocked! (Wait: let's verify against 5v0's 11,792!)
//
// NOW CHECK PLY -2 (Black's preceding move before White's last move!):
//   After undoing White's last move (ply -1):
//     Board has: wk, bk, wp_prev (with chk moved back to src), and optionally a restored Black victim V on chk (if capture) or on (fc, 4) (if EP, where ply -2 is FORCED to be (fc,6)->(fc,4)!).
//     Now we undo Black's move (ply -2)!
//     Before ply -2 (so at ply -2 state, when it was Black's turn -> White JUST moved at ply -3!):
//     White's king wk MUST NOT BE IN CHECK at the state BEFORE ply -2!!
//     What Black piece could have moved at ply -2?
//     (A) Black's king bk moved from some empty neighbor bk0 of bk (possibly capturing a restored White victim Wv on bk!).
//         Requirements on bk0:
//         - bk0 is empty (in ply -1 board) and not adjacent to wk.
//         - If we restore a Black victim V on chk (from ply -1 capture): V MUST NOT attack wk (since V didn't move at ply -2, V was ALREADY on chk before ply -2 when White finished ply -3!!).
//           Wait: Can we ALWAYS choose V = a Black piece on chk that does NOT attack wk?!
//           Let's check! If chk is NOT attacking wk as a knight AND NOT on a rank/file/diag of wk: any V works. Even if chk IS on a rank/file of wk, choose V = BISHOP or KNIGHT! If chk is on a diagonal of wk, choose V = ROOK or KNIGHT! If chk is a knight-jump from wk, choose V = BISHOP or ROOK!
//           WAIT A SECOND! Can a square chk be SIMULTANEOUSLY a rook, bishop, AND knight attack from wk?! NO! Every square on the chessboard has at least one of {N, B, R} that does NOT attack wk!!
//           So if we only need V not to attack wk (and V is stationary at ply -2), choosing V wisely ALWAYS avoids checking wk!
//         - Wait: When bk moves back to bk0, **bk0 MUST BE IN CHECK ONLY FROM AT MOST ONE/TWO LEGAL WHITE PIECES** — actually, BEFORE ply -2, it was Black's turn, so bk0 CAN be in check!
//         - THEN AT PLY -3 (White's preceding move!):
//           White's move at ply -3 MUST RESOLVE ALL CHECKS ON bk0 (i.e. leave bk0 SAFE at ply -3!!)!
//           HOLD EVERYTHING!! THAT IS WHY `5v0` HAD **`0` FAILURES AT PLY 2 AND `4,564` FAILURES AT PLY 3**!!
//           Because at ply -2, bk ALWAYS has some empty neighbor (wait: unless ALL neighbors of bk are occupied by White pawns/wk? Even then, if ply -1 was a capture, V could have moved at ply -2!!)!
//           WAIT: What if V moved at ply -2 (from some empty square v0 to chk)?!
//           Then before ply -2, bk was STILL on bk! And bk was NOT in check from wp_prev (except wait: if ply -1 was a capture, chk moved back to src, so wp_prev doesn't attack bk!), AND V moved from v0 to chk (possibly capturing a White victim on chk? No, chk is where V was!).
//           Wait: If V moved from v0 to chk at ply -2, then BEFORE ply -2, bk is STILL on bk (SAFE!), and at ply -3 White can just retract wk or a pawn (wait: unless ALL White pawns are on rank 2 AND wk has no safe origin?! OR wait: if V moved to chk from v0, we STILL need wk to be safe from V at v0 AND White must have a legal ply -3 move!).

// Let's write an EXACT, FULL-GENERALITY 3-ply (and 4-ply!) retraction solver for Nv0!
// Since Nv0 has ONLY wk, bk, and N White pawns, we can represent the ply-0, ply-1, ply-2, ply-3 states cleanly!

struct Candidate {
    uint8_t wk, bk, chk;
    u64 wp; // includes chk
};

// Check if at ply -1 (after retracting chk -> src, with optional Black victim at v_sq),
// there exists a valid ply -2 (Black move) and ply -3 (White move) [and optionally ply -4 (Black move)].
// Let's represent Black victim type carefully:
//   v_type: 0=none, 1=P(only r in 1..6), 2=N, 3=B, 4=R, 5=Q
// Wait: in Five-Pawn-Proof.md, on ply -2 Black may ALSO capture a restored White victim on bk or on v_sq!
// And on ply -3 White may retract a pawn (1-step, 2-step, capture restoring a Black piece, or even promotion? Wait: White has only pawns+K unless a White victim was restored at ply -2!! If a White victim Wv was restored on bk or v_sq at ply -2, then at ply -3 White could retract Wv!!).
// Let's implement this cleanly and test it on 5v0 FIRST to verify we match 477,746 / 11,792 / 0 / 4,564 / 536 / 2 / 460,852 EXACTLY!

static inline u64 slider_att(int s, u64 occ, bool diag, bool ortho) {
    u64 res = 0;
    int f = file_of(s), r = rank_of(s);
    const int d_diag[4][2] = {{1,1},{1,-1},{-1,1},{-1,-1}};
    const int d_orth[4][2] = {{1,0},{-1,0},{0,1},{0,-1}};
    if (diag) {
        for (auto &d : d_diag) {
            int ff = f + d[0], rr = r + d[1];
            while (ff >= 0 && ff < 8 && rr >= 0 && rr < 8) {
                int ns = make_sq(ff, rr);
                res |= bit(ns);
                if (occ & bit(ns)) break;
                ff += d[0]; rr += d[1];
            }
        }
    }
    if (ortho) {
        for (auto &d : d_orth) {
            int ff = f + d[0], rr = r + d[1];
            while (ff >= 0 && ff < 8 && rr >= 0 && rr < 8) {
                int ns = make_sq(ff, rr);
                res |= bit(ns);
                if (occ & bit(ns)) break;
                ff += d[0]; rr += d[1];
            }
        }
    }
    return res;
}

static inline u64 piece_att(int ptype, int s, u64 occ, bool is_white) {
    // ptype: 1=P, 2=N, 3=B, 4=R, 5=Q, 6=K
    if (ptype == 1) return is_white ? WPAWN_ATT[s] : BPAWN_ATT[s];
    if (ptype == 2) return KNIGHT_ATT[s];
    if (ptype == 3) return slider_att(s, occ, true, false);
    if (ptype == 4) return slider_att(s, occ, false, true);
    if (ptype == 5) return slider_att(s, occ, true, true);
    return KING_ATT[s];
}

// General compact board for retractions (up to 4 plies deep from Nv0)
struct MiniBoard {
    uint8_t wk, bk;
    u64 wp; // white pawns
    // Up to 4 extra pieces (restored victims / moved pieces)
    struct Extra { uint8_t sq, ptype; bool white; };
    Extra ex[4];
    int nex;

    u64 occupied() const {
        u64 o = wp | bit(wk) | bit(bk);
        for (int i = 0; i < nex; i++) o |= bit(ex[i].sq);
        return o;
    }

    bool attacked_by(int sq, bool by_white) const {
        u64 occ = occupied();
        if (by_white) {
            if (KING_ATT[sq] & bit(wk)) return true;
            if (BPAWN_ATT[sq] & wp) return true;
        } else {
            if (KING_ATT[sq] & bit(bk)) return true;
        }
        for (int i = 0; i < nex; i++) {
            if (ex[i].white == by_white) {
                if (piece_att(ex[i].ptype, ex[i].sq, occ, by_white) & bit(sq)) return true;
            }
        }
        return false;
    }
};

// Recursively check if `b` admits `depth` retractions where `mover_white` JUST MOVED into `b`!
// Note: when entering retract(b, mover_white, depth), the OPPONENT of mover_white is to move in `b`,
// so `mover_white`'s king MUST ALREADY be safe in `b`.
// We undo a move by `mover_white` to produce `prev`, where `mover_white` is to move in `prev`,
// so the OPPONENT (`!mover_white`)'s king MUST be safe in `prev`!
// Optional forced_ep_sq: if >= 0, mover_white MUST undo a pawn double-step to forced_ep_sq!
bool can_retract(const MiniBoard &b, bool mover_white, int depth, int forced_ep_sq = -1) {
    if (depth == 0) return true;
    u64 occ = b.occupied();
    int opp_king = mover_white ? b.bk : b.wk;
    int my_king = mover_white ? b.wk : b.bk;

    // Helper: check if `prev` has opp_king safe and recurse!
    auto try_prev = [&](const MiniBoard &prev, int next_ep = -1) -> bool {
        if (prev.attacked_by(opp_king, mover_white)) return false;
        if (KING_ATT[prev.wk] & bit(prev.bk)) return false;
        return can_retract(prev, !mover_white, depth - 1, next_ep);
    };

    if (forced_ep_sq >= 0) {
        // mover_white (which is Black after White EP!) must undo double pawn push to forced_ep_sq!
        int f = file_of(forced_ep_sq), r = rank_of(forced_ep_sq);
        int dir = mover_white ? 1 : -1; // forward direction of mover_white
        int mid = make_sq(f, r - dir);
        int orig = make_sq(f, r - 2 * dir);
        if ((occ & (bit(mid) | bit(orig))) != 0) return false;
        // Find that pawn in b
        if (!mover_white) {
            for (int i = 0; i < b.nex; i++) {
                if (!b.ex[i].white && b.ex[i].ptype == 1 && b.ex[i].sq == forced_ep_sq) {
                    MiniBoard prev = b;
                    prev.ex[i].sq = orig;
                    return try_prev(prev);
                }
            }
        }
        return false;
    }

    // Wait: What if we don't try ALL 5 restored victim types when depth == 1?!
    // At depth == 1, we ONLY need opp_king NOT attacked by mover_white in prev!
    // Restoring an opponent victim on dst can ONLY BLOCK attacks on opp_king (it belongs to !mover_white, so it NEVER attacks opp_king)!
    // So at depth == 1, ANY restored victim on dst has IDENTICAL effect (just occupies dst)!
    // At depth >= 2, the restored victim on dst might have moved at the previous ply, OR might check my_king at the next retraction!
    // So at depth >= 2, try victim types {0 (none), 2 (N), 3 (B), 4 (R), 5 (Q), 1 (P if rank 1..6)} — actually {0, 1, 2, 3, 4, 5}, skipping redundant Q when B/R suffice? Just try all 5+1=6; branching is tiny!

    // 1. Try retracting my_king from any empty neighbor (no castling needed for 5v0/6v0? Wait: check castling if my_king is on g1/c1/g8/c8 and rook is on f1/d1/f8/d8 — include it for completeness? We have no rooks on board unless restored!).
    {
        u64 nbrs = KING_ATT[my_king] & ~occ & ~KING_ATT[opp_king];
        while (nbrs) {
            int orig = __builtin_ctzll(nbrs); nbrs &= nbrs - 1;
            // Quiet king move
            MiniBoard prev = b;
            if (mover_white) prev.wk = orig; else prev.bk = orig;
            if (try_prev(prev)) return true;
            // King capture (restore enemy piece on my_king)
            if (b.nex < 4) {
                int vmax = (depth == 1) ? 2 : 5;
                int vmin = (depth == 1) ? 2 : 1;
                for (int vt = vmin; vt <= vmax; vt++) {
                    if (vt == 1 && (rank_of(my_king) == 0 || rank_of(my_king) == 7)) continue;
                    MiniBoard p2 = prev;
                    p2.ex[p2.nex++] = { (uint8_t)my_king, (uint8_t)vt, !mover_white };
                    if (try_prev(p2)) return true;
                }
            }
        }
    }

    // 2. Try retracting White pawns (if mover_white)
    if (mover_white) {
        u64 tmp = b.wp;
        while (tmp) {
            int s = __builtin_ctzll(tmp); tmp &= tmp - 1;
            int f = file_of(s), r = rank_of(s);
            u64 wp_wo = b.wp ^ bit(s);
            // 2a. Quiet 1-step from (f, r-1)
            if (r >= 2) {
                int orig = make_sq(f, r - 1);
                if (!(occ & bit(orig))) {
                    MiniBoard prev = b;
                    prev.wp = wp_wo | bit(orig);
                    if (try_prev(prev)) return true;
                    // 2b. Quiet 2-step from (f, 1) when r == 3
                    if (r == 3) {
                        int orig2 = make_sq(f, 1);
                        if (!(occ & bit(orig2))) {
                            MiniBoard p2 = b;
                            p2.wp = wp_wo | bit(orig2);
                            if (try_prev(p2)) return true;
                        }
                    }
                }
            }
            // 2c. Diagonal capture from (f+-1, r-1)
            if (r >= 2 && b.nex < 4) {
                for (int df : {-1, 1}) {
                    int nf = f + df;
                    if (nf < 0 || nf >= 8) continue;
                    int orig = make_sq(nf, r - 1);
                    if (occ & bit(orig)) continue;
                    int vmax = (depth == 1) ? 2 : 5;
                    int vmin = (depth == 1) ? 2 : 1;
                    for (int vt = vmin; vt <= vmax; vt++) {
                        MiniBoard prev = b;
                        prev.wp = wp_wo | bit(orig);
                        prev.ex[prev.nex++] = { (uint8_t)s, (uint8_t)vt, false };
                        if (try_prev(prev)) return true;
                    }
                    // 2d. En passant capture if r == 5 (rank 6)
                    if (r == 5) {
                        int ep_cap = make_sq(f, 4);
                        if (!(occ & bit(ep_cap))) {
                            MiniBoard prev = b;
                            prev.wp = wp_wo | bit(orig);
                            prev.ex[prev.nex++] = { (uint8_t)ep_cap, 1, false };
                            if (try_prev(prev, ep_cap)) return true;
                        }
                    }
                }
            }
        }
    }

    // 3. Try retracting any extra piece of mover_white
    for (int i = 0; i < b.nex; i++) {
        if (b.ex[i].white != mover_white) continue;
        int s = b.ex[i].sq;
        int pt = b.ex[i].ptype;
        int f = file_of(s), r = rank_of(s);
        if (pt == 1) {
            // Pawn retraction (Black pawn, since White pawns are in wp)
            int dir = mover_white ? 1 : -1;
            int pr = r - dir;
            if (pr >= 1 && pr <= 6) {
                int orig = make_sq(f, pr);
                if (!(occ & bit(orig))) {
                    MiniBoard prev = b; prev.ex[i].sq = orig;
                    if (try_prev(prev)) return true;
                    if ((!mover_white && r == 4) || (mover_white && r == 3)) {
                        int orig2 = make_sq(f, r - 2 * dir);
                        if (!(occ & bit(orig2))) {
                            MiniBoard p2 = b; p2.ex[i].sq = orig2;
                            if (try_prev(p2)) return true;
                        }
                    }
                }
                if (b.nex < 4) {
                    for (int df : {-1, 1}) {
                        int nf = f + df;
                        if (nf < 0 || nf >= 8) continue;
                        int origc = make_sq(nf, pr);
                        if (occ & bit(origc)) continue;
                        int vmax = (depth == 1) ? 2 : 5;
                        int vmin = (depth == 1) ? 2 : 1;
                        for (int vt = vmin; vt <= vmax; vt++) {
                            MiniBoard prev = b; prev.ex[i].sq = origc;
                            prev.ex[prev.nex++] = { (uint8_t)s, (uint8_t)vt, !mover_white };
                            if (try_prev(prev)) return true;
                        }
                    }
                }
            }
        } else {
            // Piece move retraction (N, B, R, Q)
            u64 origs = piece_att(pt, s, occ, mover_white) & ~occ;
            while (origs) {
                int orig = __builtin_ctzll(origs); origs &= origs - 1;
                MiniBoard prev = b; prev.ex[i].sq = orig;
                if (try_prev(prev)) return true;
                if (b.nex < 4) {
                    int vmax = (depth == 1) ? 2 : 5;
                    int vmin = (depth == 1) ? 2 : 1;
                    for (int vt = vmin; vt <= vmax; vt++) {
                        if (vt == 1 && (rank_of(s) == 0 || rank_of(s) == 7)) continue;
                        MiniBoard p2 = prev;
                        p2.ex[p2.nex++] = { (uint8_t)s, (uint8_t)vt, !mover_white };
                        if (try_prev(p2)) return true;
                    }
                }
            }
            // Promotion retraction if piece is on promotion rank!
            int prom_r = mover_white ? 7 : 0;
            if (r == prom_r) {
                int pr = mover_white ? 6 : 1;
                int orig = make_sq(f, pr);
                if (!(occ & bit(orig))) {
                    MiniBoard prev = b;
                    if (mover_white) {
                        prev.ex[i] = prev.ex[--prev.nex];
                        prev.wp |= bit(orig);
                    } else {
                        prev.ex[i].sq = orig; prev.ex[i].ptype = 1;
                    }
                    if (try_prev(prev)) return true;
                }
                if (b.nex < 4) {
                    for (int df : {-1, 1}) {
                        int nf = f + df;
                        if (nf < 0 || nf >= 8) continue;
                        int origc = make_sq(nf, pr);
                        if (occ & bit(origc)) continue;
                        int vmax = (depth == 1) ? 2 : 5;
                        int vmin = (depth == 1) ? 2 : 1;
                        for (int vt = vmin; vt <= vmax; vt++) {
                            if (vt == 1) continue; // pawn cannot be on back rank!
                            MiniBoard prev = b;
                            if (mover_white) {
                                prev.ex[i] = { (uint8_t)s, (uint8_t)vt, false };
                                prev.wp |= bit(origc);
                            } else {
                                prev.ex[i].sq = origc; prev.ex[i].ptype = 1;
                                prev.ex[prev.nex++] = { (uint8_t)s, (uint8_t)vt, true };
                            }
                            if (try_prev(prev)) return true;
                        }
                    }
                }
            }
        }
    }
    return false;
}

// Specialized ply-1 retraction from Nv0 checkmate (ONLY `chk` can be retracted on ply -1!)
// Returns bitmask of tests passed:
//   bit 0: passes ply 1
//   bit 1: passes ply 2
//   bit 2: passes ply 3
//   bit 3: passes origins at mate
//   bit 4: passes origins before mate (at least one ply-1 predecessor has valid White pawn origins)
//   bit 5: passes ply 4
//   bit 6: passes JOINT (same ply-1 predecessor has valid origins AND admits 3 more retractions -> total 4 plies)
//   bit 7: passes capture budget (<= 15 captures for White pawns!)
int analyze_candidate(int wk, int bk, int chk, u64 wp) {
    int flags = 0;
    bool orig_mate = white_origins_ok(wp);
    if (orig_mate) flags |= (1 << 3);
    if (min_white_pawn_captures(wp) <= 15) flags |= (1 << 7);

    u64 occ = wp | bit(wk) | bit(bk);
    int fc = file_of(chk), rc = rank_of(chk);
    u64 wp_wo = wp ^ bit(chk);

    // Enumerate all ply-1 predecessors of chk
    struct Pred1 { MiniBoard mb; int next_ep; bool orig_ok; };
    vector<Pred1> preds;
    preds.reserve(16);

    // 1-step quiet
    if (rc >= 2) {
        int orig = make_sq(fc, rc - 1);
        if (!(occ & bit(orig))) {
            MiniBoard mb{ (uint8_t)wk, (uint8_t)bk, wp_wo | bit(orig), {}, 0 };
            preds.push_back({mb, -1, white_origins_ok(mb.wp)});
            // 2-step quiet
            if (rc == 3) {
                int orig2 = make_sq(fc, 1);
                if (!(occ & bit(orig2))) {
                    MiniBoard mb2{ (uint8_t)wk, (uint8_t)bk, wp_wo | bit(orig2), {}, 0 };
                    preds.push_back({mb2, -1, white_origins_ok(mb2.wp)});
                }
            }
        }
    }
    // Capture & EP
    if (rc >= 2) {
        for (int df : {-1, 1}) {
            int nf = fc + df;
            if (nf < 0 || nf >= 8) continue;
            int orig = make_sq(nf, rc - 1);
            if (occ & bit(orig)) continue;
            bool ook = white_origins_ok(wp_wo | bit(orig));
            for (int vt = 1; vt <= 5; vt++) {
                MiniBoard mb{ (uint8_t)wk, (uint8_t)bk, wp_wo | bit(orig), { { (uint8_t)chk, (uint8_t)vt, false } }, 1 };
                preds.push_back({mb, -1, ook});
            }
            if (rc == 5) {
                int ep_cap = make_sq(fc, 4);
                if (!(occ & bit(ep_cap))) {
                    MiniBoard mb{ (uint8_t)wk, (uint8_t)bk, wp_wo | bit(orig), { { (uint8_t)ep_cap, 1, false } }, 1 };
                    preds.push_back({mb, ep_cap, ook});
                }
            }
        }
    }

    if (preds.empty()) return flags;
    flags |= (1 << 0);

    bool any_p2 = false, any_p3 = false, any_p4 = false, any_orig_pre = false, any_joint3 = false, any_joint4 = false;
    for (auto &pr : preds) {
        if (pr.orig_ok) any_orig_pre = true;
        if (!any_p2 && can_retract(pr.mb, false, 1, pr.next_ep)) any_p2 = true;
        if (!any_p3 && can_retract(pr.mb, false, 2, pr.next_ep)) any_p3 = true;
        if (pr.orig_ok && !any_joint3 && can_retract(pr.mb, false, 2, pr.next_ep)) any_joint3 = true;
    }
    if (any_p2) flags |= (1 << 1);
    if (any_p3) flags |= (1 << 2);
    if (any_orig_pre) flags |= (1 << 4);
    if (any_joint3) flags |= (1 << 8);

    // Only test depth 4 if it passed depth 3 AND origins!
    if (any_p3 && orig_mate && any_orig_pre) {
        for (auto &pr : preds) {
            if (!any_p4 && can_retract(pr.mb, false, 3, pr.next_ep)) any_p4 = true;
            if (pr.orig_ok && !any_joint4 && can_retract(pr.mb, false, 3, pr.next_ep)) { any_joint4 = true; any_p4 = true; break; }
        }
    }
    if (any_p4) flags |= (1 << 5);
    if (any_joint4) flags |= (1 << 6);
    return flags;
}

void run_nv0(int N) {
    double t0 = omp_get_wtime();
    // Use file-reflection symmetry on bk (file 0..3 -> multiply counts by 2!)
    // Collect all (bk, chk, wk) triples with bk on files 0..3!
    struct Task { int bk, chk, wk; };
    vector<Task> tasks;
    for (int bk = 0; bk < 64; bk++) {
        if (file_of(bk) >= 4) continue; // mirror symmetry!
        int br = rank_of(bk), bf = file_of(bk);
        if (br < 2) continue; // White pawn on rank >= 2 can only check bk on rank >= 3 (br >= 2)
        // Checking pawn sits on (bf+-1, br-1)
        for (int df : {-1, 1}) {
            int cf = bf + df, cr = br - 1;
            if (cf < 0 || cf >= 8 || cr < 1 || cr > 6) continue;
            int chk = make_sq(cf, cr);
            for (int wk = 0; wk < 64; wk++) {
                if (wk == bk || wk == chk || (KING_ATT[bk] & bit(wk))) continue;
                tasks.push_back({bk, chk, wk});
            }
        }
    }

    long long c_geo = 0, c_f1 = 0, c_f2 = 0, c_f3 = 0, c_om = 0, c_op = 0, c_surv3 = 0;
    long long c_f_joint3 = 0, c_f4 = 0, c_f_joint4 = 0, c_f_cap = 0;

    #pragma omp parallel for schedule(dynamic, 16) reduction(+:c_geo,c_f1,c_f2,c_f3,c_om,c_op,c_surv3,c_f_joint3,c_f4,c_f_joint4,c_f_cap)
    for (int ti = 0; ti < (int)tasks.size(); ti++) {
        int bk = tasks[ti].bk, chk = tasks[ti].chk, wk = tasks[ti].wk;
        // Forbidden squares for other White pawns:
        // - ranks 0 and 7 (only ranks 1..6 allowed!)
        // - wk, bk, chk
        // - the other checking square (2nd checking pawn forbidden!)
        u64 allowed = 0x00FFFFFFFFFFFF00ULL & ~(bit(wk) | bit(bk) | bit(chk) | BPAWN_ATT[bk]);
        u64 escapes = KING_ATT[bk] & ~KING_ATT[wk] & ~WPAWN_ATT[chk];
        // Note: chk itself is in KING_ATT[bk], NOT in WPAWN_ATT[chk]; if not defended by wk, chk MUST be defended!
        // Recursively cover all escapes using at most N-1 pawns, then place remaining pawns in square order.
        // To avoid duplicates, fix an ordering of squares and track excluded attacker squares for each escape.

        // Actually, for a given (bk, chk, wk), we can recursively branch on the lowest uncovered escape!
        // Let's write a clean recursive lambda:
        auto dfs = [&](auto &&self, u64 placed, int rem, u64 uncov, u64 avail, int min_sq) -> void {
            if (uncov == 0) {
                // Place `rem` more pawns from `avail` with sq >= min_sq
                if (rem == 0) {
                    u64 wp = placed | bit(chk);
                    c_geo += 2;
                    int fl = analyze_candidate(wk, bk, chk, wp);
                    if (!(fl & (1 << 0))) { c_f1 += 2; return; }
                    if (!(fl & (1 << 1))) { c_f2 += 2; return; }
                    if (!(fl & (1 << 2))) { c_f3 += 2; return; }
                    if (!(fl & (1 << 3))) { c_om += 2; return; }
                    if (!(fl & (1 << 4))) { c_op += 2; return; }
                    c_surv3 += 2;
                    if (!(fl & (1 << 8))) c_f_joint3 += 2;
                    if (!(fl & (1 << 5))) c_f4 += 2;
                    if (!(fl & (1 << 6))) c_f_joint4 += 2;
                    if (!(fl & (1 << 7))) c_f_cap += 2;
                    return;
                }
                // Enumerate combinations of `rem` bits from avail & (~0ULL << min_sq)
                u64 pool = (min_sq >= 64) ? 0ULL : (avail & (~0ULL << min_sq));
                if (__builtin_popcountll(pool) < rem) return;
                while (pool) {
                    int s = __builtin_ctzll(pool);
                    pool &= pool - 1;
                    self(self, placed | bit(s), rem - 1, 0, avail, s + 1);
                }
                return;
            }
            if (rem == 0) return;
            // Pruning: each remaining pawn can cover at most 2 escapes!
            if (__builtin_popcountll(uncov) > 2 * rem) return;
            int e = __builtin_ctzll(uncov);
            // Possible pawns that attack e: BPAWN_ATT[e] & avail
            u64 opts = BPAWN_ATT[e] & avail;
            u64 nav = avail;
            while (opts) {
                int s = __builtin_ctzll(opts);
                opts &= opts - 1;
                nav &= ~bit(s); // forbid s in subsequent branches (ensures each placement generated ONCE!)
                self(self, placed | bit(s), rem - 1, uncov & ~WPAWN_ATT[s], nav, 0);
            }
        };
        dfs(dfs, 0ULL, N - 1, escapes, allowed, 0);
    }
    double dt = omp_get_wtime() - t0;
    printf("=== %dv0 RESULTS (%.2fs, %d threads) ===\n", N, dt, omp_get_max_threads());
    printf("Geometric candidates  : %lld\n", c_geo);
    printf("Fail ply 1            : %lld\n", c_f1);
    printf("Fail ply 2            : %lld\n", c_f2);
    printf("Fail ply 3            : %lld\n", c_f3);
    printf("Fail origins at mate  : %lld\n", c_om);
    printf("Fail origins pre-mate : %lld\n", c_op);
    printf("Survivors (3-ret+orig): %lld\n", c_surv3);
    printf("  Extra fail joint-3  : %lld\n", c_f_joint3);
    printf("  Extra fail ply 4    : %lld\n", c_f4);
    printf("  Extra fail joint-4  : %lld\n", c_f_joint4);
    printf("  Extra fail cap>15   : %lld\n", c_f_cap);
}

int main() {
    init_tables();
    run_nv0(5);
    run_nv0(6);
    return 0;
}
