#pragma once
#include "chess_engine.h"
#include <bits/stdc++.h>
using namespace std;

namespace pl {

using namespace ce;

static constexpr U PAWNS_MASK = 0x00ffffffffffff00ULL;

static int assign_home_files(U pm, int c, int sqs[8], int home_f[8], int &cnt, unsigned forbid_mask = 0) {
    cnt = 0;
    int f[8], d[8];
    U tmp = pm;
    while (tmp) {
        int s = pop_lsb(tmp);
        sqs[cnt] = s;
        f[cnt] = s & 7;
        int rk = s >> 3;
        d[cnt] = c ? (6 - rk) : (rk - 1);
        if (d[cnt] < 0) return 99;
        cnt++;
    }
    if (cnt == 0) return 0;
    int best = 99;
    int best_pen = 999999;
    int cur_h[8], best_h[8];
    auto dfs = [&](auto &&self, int idx, unsigned used, int cost, int pen) -> void {
        if (cost > best || (cost == best && pen >= best_pen)) return;
        if (idx == cnt) {
            best = cost;
            best_pen = pen;
            memcpy(best_h, cur_h, cnt * sizeof(int));
            return;
        }
        int lo = max(0, f[idx] - d[idx]), hi = min(7, f[idx] + d[idx]);
        for (int dist = 0; dist <= d[idx]; dist++) {
            if (cost + dist > best) break;
            int cand[2] = { f[idx] - dist, f[idx] + dist };
            int ncand = (dist == 0) ? 1 : 2;
            for (int k = 0; k < ncand; k++) {
                int h = cand[k];
                if (h < lo || h > hi || (used & (1u << h)) || (forbid_mask & (1u << h))) continue;
                cur_h[idx] = h;
                int p = pen + ((h == f[idx]) ? d[idx] : 0);
                self(self, idx + 1, used | (1u << h), cost + dist, p);
            }
        }
    };
    dfs(dfs, 0, 0, 0, 0);
    if (best < 99) memcpy(home_f, best_h, cnt * sizeof(int));
    return best;
}

static inline bool origins_ok_mask(U pm, int c) {
    int cnt = 0;
    uint8_t L[9], R_[9];
    while (pm) {
        int sq = pop_lsb(pm);
        int f = sq & 7, rk = sq >> 3;
        int d = c ? (6 - rk) : (rk - 1);
        if (d < 0) return false;
        int lo = max(0, f - d), hi = min(7, f + d);
        int i = cnt++;
        if (cnt > 8) return false;
        while (i > 0 && (R_[i - 1] > hi || (R_[i - 1] == hi && L[i - 1] > lo))) {
            L[i] = L[i - 1]; R_[i] = R_[i - 1]; i--;
        }
        L[i] = (uint8_t)lo; R_[i] = (uint8_t)hi;
    }
    unsigned used = 0;
    for (int i = 0; i < cnt; i++) {
        unsigned mask = ((1u << (R_[i] + 1)) - 1u) & ~((1u << L[i]) - 1u);
        unsigned avail = mask & ~used;
        if (!avail) return false;
        used |= (avail & (~avail + 1u));
    }
    return true;
}

struct BaseSpec {
    uint8_t hw = 0, hb = 0;
    uint8_t offW = 0, offB = 0;
    uint8_t extra_wp = 0, extra_bp = 0; // extra doomed pawns on rank 2 / rank 7 for >7 captures!
    uint64_t code() const {
        return (uint64_t)hw | ((uint64_t)hb << 8) | ((uint64_t)offW << 16) | ((uint64_t)offB << 24)
             | ((uint64_t)extra_wp << 32) | ((uint64_t)extra_bp << 40);
    }
    static BaseSpec from_code(uint64_t c) {
        BaseSpec bs;
        bs.hw = c & 0xFF; bs.hb = (c >> 8) & 0xFF;
        bs.offW = (c >> 16) & 0xFF; bs.offB = (c >> 24) & 0xFF;
        bs.extra_wp = (c >> 32) & 0xFF; bs.extra_bp = (c >> 40) & 0xFF;
        return bs;
    }
};

static inline bool is_valid_base(const BaseSpec &bs) {
    uint8_t wp = bs.hw | bs.extra_wp;
    uint8_t bp = bs.hb | bs.extra_bp;
    if (wp == 0xFF || bp == 0xFF) return false;
    if ((bs.offW & 0x64) == 0x64 && (wp & 0x5A) == 0x5A) return false;
    if ((bs.offB & 0x64) == 0x64 && (bp & 0x5A) == 0x5A) return false;
    return true;
}

static const int OFF_FILE[7] = { 1, 6, 3, 0, 7, 2, 5 };
static const int OFF_TYP[7]  = { 2, 2, 5, 4, 4, 3, 3 }; // N, N, Q, R, R, B, B

static Board make_base_board(const BaseSpec &bs) {
    Board bd;
    bd.clear();
    bd.put(4, WK);
    bd.put(60, BK);
    for (int f = 0; f < 8; f++) {
        if ((bs.hw | bs.extra_wp) & (1u << f)) bd.put(8 + f, WP);
        if ((bs.hb | bs.extra_bp) & (1u << f)) bd.put(48 + f, BP);
    }
    for (int i = 0; i < 7; i++) {
        if (bs.offW & (1u << i)) bd.put(OFF_FILE[i], make_piece(0, OFF_TYP[i]));
        if (bs.offB & (1u << i)) bd.put(56 + OFF_FILE[i], make_piece(1, OFF_TYP[i]));
    }
    bd.stm = 0; bd.cr = 0; bd.ep = -1; bd.halfmove = 0;
    return bd;
}

static uint8_t pick_officers_for(int need, int req_N, int req_Q, int req_R, int req_Bl, int req_Bd, int color, bool swap_bishop = false) {
    int idx_Bl = color ? 5 : 6;
    int idx_Bd = color ? 6 : 5;
    uint8_t m = 0;
    if (req_N >= 1) m |= (1u << 0);
    if (req_N >= 2) m |= (1u << 1);
    if (req_Q >= 1) m |= (1u << 2);
    if (req_R >= 1) m |= (1u << 3);
    if (req_R >= 2) m |= (1u << 4);
    if (req_Bl >= 1) m |= (1u << idx_Bl);
    if (req_Bd >= 1) m |= (1u << idx_Bd);
    static const int ord0[7] = {0, 1, 2, 3, 4, 5, 6};
    static const int ord1[7] = {0, 1, 2, 3, 4, 6, 5};
    const int *ord = swap_bishop ? ord1 : ord0;
    for (int i = 0; i < 7 && __builtin_popcount(m) < need; i++) {
        m |= (1u << ord[i]);
    }
    return m;
}

// Zero-heap constructive driver!
struct Driver {
    Board b;
    Move moves[512];
    int n_moves = 0;
    SmallSeen seen;
    int res_sq[3] = {-1, -1, -1};
    int n_res = 0;
    U doomed_pawns[2] = {0, 0}; // bitmasks of doomed pawns (available to walk into captures or promote to N!)
    int max_moves = 480;

    void init(const Board &start, const int *res_init, int nr, U doomed_w = 0, U doomed_b = 0) {
        b = start;
        n_moves = 0;
        seen.clear();
        seen.add(b.key());
        n_res = nr;
        for (int i = 0; i < nr; i++) res_sq[i] = res_init[i];
        for (int i = nr; i < 3; i++) res_sq[i] = -1;
        doomed_pawns[0] = doomed_w;
        doomed_pawns[1] = doomed_b;
    }

    inline bool is_reserved(int s) const {
        for (int i = 0; i < n_res; i++) if (res_sq[i] == s) return true;
        return false;
    }

    bool play(Move m) {
        if (n_moves >= max_moves) return false;
        Board next = b;
        if (!next.try_move(m, false)) return false;
        if (next.halfmove >= 146) return false;
        U k = next.key();
        if (next.halfmove > 0 && seen.count(k) >= 3) return false;
        for (int i = 0; i < n_res; i++) {
            if (res_sq[i] == m.from) res_sq[i] = m.to;
            else if (res_sq[i] == m.to) res_sq[i] = -1;
        }
        for (int c = 0; c < 2; c++) {
            if (doomed_pawns[c] & bit(m.from)) {
                doomed_pawns[c] ^= bit(m.from);
                if (!m.promo) doomed_pawns[c] |= bit(m.to);
            }
            if (doomed_pawns[c] & bit(m.to)) {
                doomed_pawns[c] ^= bit(m.to);
            }
        }
        b = next;
        moves[n_moves++] = m;
        if (b.halfmove == 0) seen.clear();
        seen.add(k);
        return true;
    }

    bool wait_move(U lock_mask, U avoid_dest = 0, bool allow_touch_lock = false, U prefer_dest = 0) {
        if (b.halfmove >= 145) return false;
        int c = b.stm;
        int opp = 1 - c;
        int my_k0 = b.king_sq[c], opp_k = b.king_sq[opp];
        Move best_m{255, 255, 0};
        int best_score = 1e9;

        U mine = b.occ_c[c];
        bool has_officer = false;
        { U t = mine; while (t) { int s = pop_lsb(t); int pt = ptyp(b.sq[s]); if (pt != 1 && pt != 6 && (allow_touch_lock || !(lock_mask & bit(s)))) { has_officer = true; break; } } }
        int good_enough = has_officer ? 0 : 250;

        // Precompute my sliders aligned with opp_k (for fast discovered-check test!)
        U my_aligned = 0;
        {
            U cand = mine & T.att[WQ][opp_k];
            while (cand) {
                int s = pop_lsb(cand);
                if (T.att[b.sq[s]][s] & bit(opp_k)) my_aligned |= bit(s);
            }
        }
        U base_key_next = b.zob_pieces ^ (c ? 0ULL : T.zob_stm) ^ T.zob_cr[b.cr] ^ T.zob_ep[64];

        while (mine) {
            int f = pop_lsb(mine);
            uint8_t p = b.sq[f];
            int pt = ptyp(p);
            if (pt == 1) continue;
            if (!allow_touch_lock && (lock_mask & bit(f))) continue;

            U occ_nf = b.occ_all ^ bit(f);
            U disc_cands = my_aligned & ~bit(f);
            U dests = T.att[p][f] & ~b.occ_all;
            while (dests) {
                int t = pop_lsb(dests);
                if (T.lineTo[f][t] & b.occ_all) continue;
                U new_occ = occ_nf | bit(t);
                int my_k = (pt == 6) ? t : my_k0;
                if (b.attacked_by_mask(my_k, b.occ_c[opp], new_occ)) continue;
                // Check if this move checks opp_k (direct or discovered)
                if ((T.att[p][t] & bit(opp_k)) && !(T.lineTo[t][opp_k] & new_occ)) continue;
                if (disc_cands) {
                    bool disc = false;
                    U dc = disc_cands;
                    while (dc) {
                        int ms = pop_lsb(dc);
                        if (!(T.lineTo[ms][opp_k] & new_occ)) { disc = true; break; }
                    }
                    if (disc) continue;
                }
                U nk = base_key_next ^ T.zob_sq[p][f] ^ T.zob_sq[p][t];
                int rep = seen.count(nk);
                if (rep >= 3) continue;

                int sc = rep * 1000;
                if (avoid_dest & bit(t)) sc += 500;
                if (prefer_dest && !(prefer_dest & bit(t))) sc += 300;
                if (pt == 6) sc += 250;
                if (lock_mask & bit(f)) sc += 400;
                if (sc < best_score) {
                    best_score = sc;
                    best_m = {(uint8_t)f, (uint8_t)t, 0};
                    if (sc <= good_enough) break;
                }
            }
            if (best_score <= good_enough) break;
        }
        if (best_m.from == 255) return false;
        return play(best_m);
    }

    bool ensure_turn(int target_stm, U lock_mask, U avoid_dest = 0, U prefer_dest = 0) {
        if (b.stm == target_stm) return true;
        if (wait_move(lock_mask, avoid_dest, false, prefer_dest)) return true;
        return wait_move(lock_mask, avoid_dest, true, prefer_dest);
    }

    int find_piece_path(int start_sq, int dest_sq, U avoid_mid, bool allow_check_dest,
                        int path_out[64], bool allow_capture_dest = false) const {
        if (start_sq == dest_sq) return 0;
        uint8_t p = b.sq[start_sq];
        if (!p || ptyp(p) == 1) return -1;
        int c = pcol(p), opp = 1 - c;
        int opp_k = b.king_sq[opp], my_k = b.king_sq[c];
        U base_occ = b.occ_all ^ bit(start_sq);

        // Precompute potential discovered-check pieces aligned with opp_k ONCE before BFS!
        U my_disc_aligned = 0;
        if (ptyp(p) != 6) {
            U cand = (b.occ_c[c] ^ bit(start_sq)) & T.att[WQ][opp_k];
            while (cand) {
                int ms = pop_lsb(cand);
                if (T.att[b.sq[ms]][ms] & bit(opp_k)) my_disc_aligned |= bit(ms);
            }
        }
        U opp_myk_cands = (ptyp(p) != 6) ? (b.occ_c[opp] & T.any_att[my_k]) : 0ULL;

        int8_t parent[64];
        memset(parent, -1, sizeof(parent));
        uint8_t q[64];
        int qh = 0, qt = 0;
        parent[start_sq] = (int8_t)start_sq;
        q[qt++] = (uint8_t)start_sq;

        while (qh < qt) {
            int u = q[qh++];
            U dests = T.att[p][u];
            while (dests) {
                int v = pop_lsb(dests);
                if (parent[v] != -1) continue;
                if (T.lineTo[u][v] & base_occ) continue;
                bool is_dest = (v == dest_sq);
                if (!is_dest) {
                    if (base_occ & bit(v)) continue;
                    if (avoid_mid & bit(v)) continue;
                } else {
                    if (base_occ & bit(v)) {
                        if (!allow_capture_dest || pcol(b.sq[v]) == c || ptyp(b.sq[v]) == 6) continue;
                    }
                }
                U occ_v = base_occ | bit(v);
                if (ptyp(p) == 6) {
                    if (b.attacked_by_mask(v, b.occ_c[opp] & ~bit(v), occ_v)) continue;
                } else {
                    if (opp_myk_cands && b.attacked_by_mask(my_k, opp_myk_cands & ~bit(v), occ_v)) continue;
                    if (!is_dest || !allow_check_dest) {
                        if ((T.att[p][v] & bit(opp_k)) && !(T.lineTo[v][opp_k] & occ_v)) continue;
                        if (my_disc_aligned) {
                            bool disc = false;
                            U dc = my_disc_aligned;
                            while (dc) {
                                int ms = pop_lsb(dc);
                                if (!(T.lineTo[ms][opp_k] & occ_v)) { disc = true; break; }
                            }
                            if (disc) continue;
                        }
                    }
                }
                parent[v] = (int8_t)u;
                if (is_dest) {
                    int len = 0, cur = dest_sq;
                    while (cur != start_sq) { path_out[len++] = cur; cur = parent[cur]; }
                    reverse(path_out, path_out + len);
                    return len;
                }
                q[qt++] = (uint8_t)v;
            }
        }
        return -1;
    }

    bool route_piece(int cur_sq, int dest_sq, U lock_mask, U avoid_mid, bool allow_check_dest = false, bool allow_capture_dest = false, int depth = 0, U opp_prefer = 0) {
        if (cur_sq == dest_sq) return true;
        if (depth > 6) return false;
        uint8_t p = b.sq[cur_sq];
        if (!p) return false;
        int c = pcol(p);
        int path[64];
        int plen = find_piece_path(cur_sq, dest_sq, avoid_mid, allow_check_dest, path, allow_capture_dest);
        if (plen < 0) return false;

        int pos = cur_sq;
        for (int i = 0; i < plen; i++) {
            int nxt = path[i];
            if (!ensure_turn(c, lock_mask | bit(pos), bit(nxt), opp_prefer)) return false;
            if (b.sq[pos] != p) return false;
            if ((b.occ_all & bit(nxt)) && !(i + 1 == plen && allow_capture_dest)) {
                return route_piece(pos, dest_sq, lock_mask, avoid_mid, allow_check_dest, allow_capture_dest, depth + 1, opp_prefer);
            }
            if (!play({(uint8_t)pos, (uint8_t)nxt, 0})) {
                return route_piece(pos, dest_sq, lock_mask, avoid_mid, allow_check_dest, allow_capture_dest, depth + 1, opp_prefer);
            }
            pos = nxt;
        }
        return true;
    }

    bool clear_blocker(int sq, U lock_mask, U avoid_dest) {
        uint8_t p = b.sq[sq];
        if (!p) return true;
        int pt = ptyp(p);
        if (pt == 1) return false;
        int c = pcol(p);
        if (!ensure_turn(c, lock_mask | bit(sq), avoid_dest)) return false;
        if (!b.sq[sq]) return true;
        U dests = T.att[p][sq] & ~b.occ_all;
        for (int pass = 0; pass < 2; pass++) {
            U m = dests;
            while (m) {
                int t = pop_lsb(m);
                if (pass == 0 && (avoid_dest & bit(t))) continue;
                if (T.lineTo[sq][t] & b.occ_all) continue;
                Board next = b;
                if (!next.try_move({(uint8_t)sq, (uint8_t)t, 0}, false)) continue;
                if (next.in_check(1 - c)) continue;
                if (play({(uint8_t)sq, (uint8_t)t, 0})) return true;
            }
        }
        return false;
    }

    bool move_opp_king_away(int c, U danger_sqs, U lock_mask) {
        int opp = 1 - c;
        int ok = b.king_sq[opp];
        if (!(danger_sqs & bit(ok))) return true;
        if (ensure_turn(opp, lock_mask, 0)) {
            U nbrs = T.att[WK][ok] & ~b.occ_all;
            while (nbrs) {
                int t = pop_lsb(nbrs);
                if (danger_sqs & bit(t)) continue;
                Board next = b;
                if (!next.try_move({(uint8_t)ok, (uint8_t)t, 0}, false)) continue;
                if (next.in_check(c)) continue;
                if (play({(uint8_t)ok, (uint8_t)t, 0})) return true;
            }
        }
        int path[64];
        for (int s = 0; s < 64; s++) {
            if ((danger_sqs & bit(s)) || b.sq[s]) continue;
            if (find_piece_path(ok, s, 0, false, path) >= 0) {
                return route_piece(ok, s, lock_mask, 0, false, false);
            }
        }
        return false;
    }

    // Walk a doomed pawn of color `dc` straight down/up its own file from `dp_sq` to `dest_sq` (optionally promoting to Knight if on back rank!).
    bool walk_doomed_pawn(int dp_sq, int dest_sq, int dc, U lock_mask) {
        int dir = dc ? -8 : 8;
        int promo_r = dc ? 0 : 7;
        int cur = dp_sq;
        while (cur != dest_sq) {
            int nxt = cur + dir;
            if (nxt < 0 || nxt >= 64) return false;
            // Clear non-pawn blocker if any
            if (b.sq[nxt]) {
                if (ptyp(b.sq[nxt]) == 1) return false;
                if (!clear_blocker(nxt, lock_mask | bit(cur), bit(nxt))) return false;
            }
            if (b.sq[nxt]) return false;
            // Move opp king if stepping onto nxt would check opp king (unless nxt == dest_sq and not promo, where opp pawn immediately captures!)
            uint8_t pr = ((nxt >> 3) == promo_r) ? 2 : 0; // promote to Knight!
            U atk = pr ? T.att[make_piece(dc, 2)][nxt] : T.att[make_piece(dc, 1)][nxt];
            if ((nxt != dest_sq || pr) && (atk & bit(b.king_sq[1 - dc]))) {
                if (!move_opp_king_away(dc, atk | bit(nxt), lock_mask | bit(cur))) return false;
            }
            if (!ensure_turn(dc, lock_mask | bit(cur), bit(nxt))) return false;
            if (b.sq[nxt]) {
                if (!clear_blocker(nxt, lock_mask | bit(cur), bit(nxt))) return false;
                if (!ensure_turn(dc, lock_mask | bit(cur), bit(nxt))) return false;
            }
            if (!play({(uint8_t)cur, (uint8_t)nxt, pr})) return false;
            cur = nxt;
        }
        return true;
    }

    // Try promoting any unobstructed doomed pawn of color `dc` to a Knight (returning new knight square, or -1).
    int promote_one_doomed_pawn(int dc, U lock_mask) {
        U dp = doomed_pawns[dc];
        int dir = dc ? -8 : 8;
        int promo_r = dc ? 0 : 7;
        while (dp) {
            int s = pop_lsb(dp);
            int f = s & 7;
            int end_sq = promo_r * 8 + f;
            // Check no pawns block the path from s to end_sq!
            bool blocked = false;
            for (int q = s + dir; ; q += dir) {
                if (b.sq[q] && ptyp(b.sq[q]) == 1) { blocked = true; break; }
                if (q == end_sq) break;
            }
            if (!blocked) {
                if (walk_doomed_pawn(s, end_sq, dc, lock_mask)) return end_sq;
            }
        }
        return -1;
    }

    bool pawn_step(int from_sq, int to_sq, int c, U lock_mask) {
        int opp = 1 - c;
        bool is_cap = ((from_sq & 7) != (to_sq & 7));
        U pawn_atk = T.att[make_piece(c, 1)][to_sq];

        if (!move_opp_king_away(c, pawn_atk | bit(to_sq), lock_mask | bit(from_sq))) return false;

        if (!is_cap) {
            if (b.sq[to_sq]) {
                if (!clear_blocker(to_sq, lock_mask | bit(from_sq), bit(to_sq))) return false;
            }
            if (b.sq[to_sq]) return false;
            if (!ensure_turn(c, lock_mask | bit(from_sq), bit(to_sq))) return false;
            if (b.sq[to_sq]) {
                if (!clear_blocker(to_sq, lock_mask | bit(from_sq), bit(to_sq))) return false;
                if (!ensure_turn(c, lock_mask | bit(from_sq), bit(to_sq))) return false;
            }
            if (pawn_atk & bit(b.king_sq[opp])) {
                if (!move_opp_king_away(c, pawn_atk | bit(to_sq), lock_mask | bit(from_sq))) return false;
                if (!ensure_turn(c, lock_mask | bit(from_sq), bit(to_sq))) return false;
            }
            if (play({(uint8_t)from_sq, (uint8_t)to_sq, 0})) return true;
            if (clear_blocker(b.king_sq[c], lock_mask | bit(from_sq), bit(to_sq))) {
                if (ensure_turn(c, lock_mask | bit(from_sq), bit(to_sq)) && !b.sq[to_sq]) {
                    return play({(uint8_t)from_sq, (uint8_t)to_sq, 0});
                }
            }
            return false;
        } else {
            auto is_capturable_fodder = [&](int s) -> bool {
                uint8_t p = b.sq[s];
                if (!p || pcol(p) != opp || ptyp(p) == 6 || is_reserved(s)) return false;
                if (ptyp(p) == 1) return (doomed_pawns[opp] & bit(s)) != 0;
                return true;
            };
            if (b.sq[to_sq] && !is_capturable_fodder(to_sq)) {
                if (!clear_blocker(to_sq, lock_mask | bit(from_sq), bit(to_sq))) return false;
            }
            if (!is_capturable_fodder(to_sq)) {
                bool delivered = false;
                // 1) If a doomed enemy pawn sits on file (to_sq & 7) upstream of to_sq with no pawn blocking, walk it straight to to_sq!
                if (doomed_pawns[opp]) {
                    int tf = to_sq & 7, tr = to_sq >> 3;
                    int dir = opp ? -8 : 8;
                    U dm = doomed_pawns[opp];
                    while (dm && !delivered) {
                        int ds = pop_lsb(dm);
                        if ((ds & 7) != tf) continue;
                        int dr = ds >> 3;
                        if ((opp == 1 && dr > tr) || (opp == 0 && dr < tr)) {
                            bool blk = false;
                            for (int q = ds + dir; ; q += dir) {
                                if (b.sq[q] && ptyp(b.sq[q]) == 1) { blk = true; break; }
                                if (q == to_sq) break;
                            }
                            if (!blk && walk_doomed_pawn(ds, to_sq, opp, lock_mask | bit(from_sq))) {
                                delivered = true;
                            }
                        }
                    }
                }
                // 2) Else route an existing enemy officer to to_sq!
                if (!delivered) {
                    int best_f = -1, best_prio = 999;
                    int to_color = ((to_sq & 7) + (to_sq >> 3)) & 1;
                    int path[64];
                    U en = b.occ_c[opp];
                    while (en) {
                        int s = pop_lsb(en);
                        uint8_t p = b.sq[s];
                        int pt = ptyp(p);
                        if (pt == 1 || pt == 6 || is_reserved(s)) continue;
                        if (pt == 3 && ((((s & 7) + (s >> 3)) & 1) != to_color)) continue;
                        int plen = find_piece_path(s, to_sq, 0, true, path);
                        if (plen < 0) continue;
                        int pr = (pt == 3 ? 0 : (pt == 4 ? 1 : (pt == 5 ? 2 : 3))) * 20 + plen;
                        if (pr < best_prio) { best_prio = pr; best_f = s; }
                    }
                    if (best_f != -1) {
                        delivered = route_piece(best_f, to_sq, lock_mask | bit(from_sq), 0, true, false);
                    }
                }
                // 3) Else promote a doomed enemy pawn on an empty file to a Knight, then route it to to_sq!
                if (!delivered && doomed_pawns[opp]) {
                    int n_sq = promote_one_doomed_pawn(opp, lock_mask | bit(from_sq));
                    if (n_sq >= 0) {
                        delivered = route_piece(n_sq, to_sq, lock_mask | bit(from_sq), 0, true, false);
                    }
                }
                if (!delivered) return false;
            }
            if (b.stm != c) {
                if (!ensure_turn(c, lock_mask | bit(from_sq) | bit(to_sq), 0)) return false;
            }
            if (pawn_atk & bit(b.king_sq[opp])) {
                if (!move_opp_king_away(c, pawn_atk, lock_mask | bit(from_sq) | bit(to_sq))) return false;
                if (!ensure_turn(c, lock_mask | bit(from_sq) | bit(to_sq), 0)) return false;
            }
            if (play({(uint8_t)from_sq, (uint8_t)to_sq, 0})) return true;
            if (clear_blocker(b.king_sq[c], lock_mask | bit(from_sq) | bit(to_sq), bit(to_sq))) {
                if (ensure_turn(c, lock_mask | bit(from_sq) | bit(to_sq), 0) && is_capturable_fodder(to_sq)) {
                    return play({(uint8_t)from_sq, (uint8_t)to_sq, 0});
                }
            }
            return false;
        }
    }
};

struct ExtraPiece { int sq; uint8_t piece; };

struct TargetPre {
    int wk, bk;
    U wp, bp;
    ExtraPiece extras[3];
    int n_extras = 0;
    int stm = 0;
    Move tail[4];
    int n_tail = 0;
};

static bool king_free_with_pawns(int k_tgt, int c, U wp, U bp, int opp_k = -1) {
    U my_p = c ? bp : wp;
    U opp_p = c ? wp : bp;
    U opp_atk = 0;
    U tmp = opp_p;
    while (tmp) { int s = pop_lsb(tmp); opp_atk |= T.att[make_piece(1 - c, 1)][s]; }
    U blocked = my_p | opp_p | opp_atk;
    if (opp_k >= 0) blocked |= T.att[WK][opp_k] | bit(opp_k);
    if (blocked & bit(k_tgt)) return false;
    U vis = bit(k_tgt);
    uint8_t q[64]; int qh = 0, qt = 0;
    q[qt++] = (uint8_t)k_tgt;
    while (qh < qt) {
        int u = q[qh++];
        U nb = T.att[WK][u] & ~blocked & ~vis;
        while (nb) { int v = pop_lsb(nb); vis |= bit(v); q[qt++] = (uint8_t)v; }
    }
    // A king is truly "free" only if it can reach its start square AND isn't sealed inside a tiny pocket (like e8 walled off by e7/d6/e6)!
    return (vis & bit(c ? 60 : 4)) != 0 && __builtin_popcountll(vis) >= 12;
}

static bool synchronize_final_pieces(Driver &drv, const TargetPre &tp, bool allow_bfs = true) {
    auto try_flip_parity = [&]() -> bool {
        if (drv.b.stm == tp.stm) return true;
        int A = drv.b.stm, B = 1 - A;
        int a_cands[4], na = 0, b_cands[4], nb = 0;
        for (int i = 0; i < tp.n_extras; i++) {
            int s = drv.res_sq[i];
            if (s < 0) continue;
            if (pcol(tp.extras[i].piece) == A) a_cands[na++] = s;
            else b_cands[nb++] = s;
        }
        a_cands[na++] = drv.b.king_sq[A];
        b_cands[nb++] = drv.b.king_sq[B];

        // 5-ply triangle: test on 120-byte Board first (ZERO Driver copy!), commit only if valid!
        for (int ia = 0; ia < na; ia++) {
            int ua = a_cands[ia];
            uint8_t pa = drv.b.sq[ua];
            if (ptyp(pa) == 2 || ptyp(pa) == 3) continue;
            U destA = T.att[pa][ua] & ~drv.b.occ_all;
            for (int ib = 0; ib < nb; ib++) {
                int vb = b_cands[ib];
                uint8_t pb = drv.b.sq[vb];
                U destB = T.att[pb][vb] & ~drv.b.occ_all;
                U m1 = destA;
                while (m1) {
                    int u1 = pop_lsb(m1);
                    if (T.lineTo[ua][u1] & drv.b.occ_all) continue;
                    U m2 = T.att[pa][u1] & destA & ~bit(u1);
                    while (m2) {
                        int u2 = pop_lsb(m2);
                        if ((T.lineTo[u1][u2] | T.lineTo[u2][ua]) & (drv.b.occ_all ^ bit(ua))) continue;
                        U mb = destB & ~bit(u1) & ~bit(u2);
                        while (mb) {
                            int v1 = pop_lsb(mb);
                            if (T.lineTo[vb][v1] & drv.b.occ_all) continue;
                            Board tb = drv.b;
                            Move seq[5] = {{(uint8_t)ua,(uint8_t)u1,0},{(uint8_t)vb,(uint8_t)v1,0},{(uint8_t)u1,(uint8_t)u2,0},{(uint8_t)v1,(uint8_t)vb,0},{(uint8_t)u2,(uint8_t)ua,0}};
                            if (tb.try_move(seq[0], false) && !tb.in_check(B) &&
                                tb.try_move(seq[1], false) && !tb.in_check(A) &&
                                tb.try_move(seq[2], false) && !tb.in_check(B) &&
                                tb.try_move(seq[3], false) && !tb.in_check(A) &&
                                tb.try_move(seq[4], false) && !tb.in_check(B)) {
                                Driver test = drv;
                                bool ok = true;
                                for (int k = 0; k < 5 && ok; k++) ok = test.play(seq[k]);
                                if (ok) { drv = test; return true; }
                            }
                        }
                    }
                }
            }
        }
        // 7-ply hold-out triangle: test on 120-byte Board first!
        for (int ib = 0; ib < nb; ib++) {
            int vb = b_cands[ib];
            uint8_t pb = drv.b.sq[vb];
            if (ptyp(pb) == 2 || ptyp(pb) == 3) continue;
            U destB = T.att[pb][vb] & ~drv.b.occ_all;
            for (int ia = 0; ia < na; ia++) {
                int ua = a_cands[ia];
                uint8_t pa = drv.b.sq[ua];
                U destA = T.att[pa][ua] & ~drv.b.occ_all;
                U ma = destA;
                while (ma) {
                    int u1 = pop_lsb(ma);
                    if (T.lineTo[ua][u1] & drv.b.occ_all) continue;
                    Board tb1 = drv.b;
                    if (!tb1.try_move({(uint8_t)ua, (uint8_t)u1, 0}, false) || tb1.in_check(B)) continue;
                    int u2_list[6], n_u2 = 0;
                    U tmp_a2 = (T.att[pa][u1] & ~tb1.occ_all) & ~bit(ua);
                    while (tmp_a2 && n_u2 < 3) {
                        int cand_u2 = pop_lsb(tmp_a2);
                        if (!(T.lineTo[u1][cand_u2] & tb1.occ_all)) u2_list[n_u2++] = cand_u2;
                    }
                    u2_list[n_u2++] = ua;

                    U mb1 = destB & ~bit(u1);
                    while (mb1) {
                        int v1 = pop_lsb(mb1);
                        if (T.lineTo[vb][v1] & tb1.occ_all) continue;
                        U mb2 = T.att[pb][v1] & destB & ~bit(v1) & ~bit(u1);
                        while (mb2) {
                            int v2 = pop_lsb(mb2);
                            for (int ui = 0; ui < n_u2; ui++) {
                                int u2 = u2_list[ui];
                                if (u2 == v1 || u2 == v2) continue;
                                Board tb = tb1;
                                Move seq[7] = {
                                    {(uint8_t)ua,(uint8_t)u1,0},{(uint8_t)vb,(uint8_t)v1,0},
                                    {(uint8_t)u1,(uint8_t)u2,0},{(uint8_t)v1,(uint8_t)v2,0},
                                    {(uint8_t)u2,(uint8_t)u1,0},{(uint8_t)v2,(uint8_t)vb,0},
                                    {(uint8_t)u1,(uint8_t)ua,0}
                                };
                                if (tb.try_move(seq[1], false) && !tb.in_check(A) &&
                                    tb.try_move(seq[2], false) && !tb.in_check(B) &&
                                    tb.try_move(seq[3], false) && !tb.in_check(A) &&
                                    tb.try_move(seq[4], false) && !tb.in_check(B) &&
                                    tb.try_move(seq[5], false) && !tb.in_check(A) &&
                                    tb.try_move(seq[6], false) && !tb.in_check(B)) {
                                    Driver test = drv;
                                    bool ok = true;
                                    for (int k = 0; k < 7 && ok; k++) ok = test.play(seq[k]);
                                    if (ok) { drv = test; return true; }
                                }
                            }
                        }
                    }
                }
            }
        }
        return false;
    };

    // Method 1: Direct routing (try bK-first and wK-first!)
    for (int kord = 0; kord < 2; kord++) {
        Driver d1 = drv;
        for (int round = 0; round < 3; round++) {
            int first_c = kord ? 0 : 1, second_c = 1 - first_c;
            int first_k = first_c ? tp.bk : tp.wk, second_k = second_c ? tp.bk : tp.wk;
            if (d1.b.king_sq[first_c] != first_k) {
                if (d1.b.sq[first_k] && first_k != d1.b.king_sq[first_c]) d1.clear_blocker(first_k, 0, bit(first_k));
                d1.route_piece(d1.b.king_sq[first_c], first_k, 0, 0, false, false);
            }
            if (d1.b.king_sq[second_c] != second_k) {
                if (d1.b.sq[second_k] && second_k != d1.b.king_sq[second_c]) d1.clear_blocker(second_k, bit(first_k), bit(second_k));
                d1.route_piece(d1.b.king_sq[second_c], second_k, bit(first_k), 0, false, false);
            }
            for (int i = 0; i < tp.n_extras; i++) {
                if (d1.res_sq[i] >= 0 && d1.res_sq[i] != tp.extras[i].sq) {
                    int ts = tp.extras[i].sq;
                    if (d1.b.sq[ts]) d1.clear_blocker(ts, bit(tp.wk) | bit(tp.bk), bit(ts));
                    d1.route_piece(d1.res_sq[i], ts, bit(tp.wk) | bit(tp.bk), 0, true, false);
                }
            }
            if (d1.b.king_sq[0] == tp.wk && d1.b.king_sq[1] == tp.bk) {
                bool ok = true;
                for (int i = 0; i < tp.n_extras; i++) if (d1.res_sq[i] != tp.extras[i].sq) ok = false;
                if (ok) break;
            }
        }
        if (d1.b.king_sq[0] == tp.wk && d1.b.king_sq[1] == tp.bk) {
            bool ok = true;
            for (int i = 0; i < tp.n_extras; i++) if (d1.res_sq[i] != tp.extras[i].sq) ok = false;
            if (ok) {
                drv = d1;
                if (drv.b.stm == tp.stm || try_flip_parity()) return true;
            }
        }
    }

    // Method 2/3: Last-Step Synchronization!
    int mover = 1 - tp.stm;
    Board tgt_b; tgt_b.clear();
    tgt_b.put(tp.wk, WK); tgt_b.put(tp.bk, BK);
    U t1 = tp.wp; while (t1) tgt_b.put(pop_lsb(t1), WP);
    U t2 = tp.bp; while (t2) tgt_b.put(pop_lsb(t2), BP);
    for (int i = 0; i < tp.n_extras; i++) tgt_b.put(tp.extras[i].sq, tp.extras[i].piece);

    struct HoldCand { int kind; int tgt_sq; uint8_t piece; };
    HoldCand holds[4]; int n_holds = 0;
    holds[n_holds++] = {-1, mover ? tp.bk : tp.wk, make_piece(mover, 6)};
    for (int i = 0; i < tp.n_extras; i++) {
        if (pcol(tp.extras[i].piece) == mover) holds[n_holds++] = {i, tp.extras[i].sq, tp.extras[i].piece};
    }

    for (int hi = 0; hi < n_holds; hi++) {
        auto &hc = holds[hi];
        U pre_sqs = T.att[hc.piece][hc.tgt_sq] & ~tgt_b.occ_all;
        int tried = 0;
        while (pre_sqs && tried < 6) {
            int pre_s = pop_lsb(pre_sqs);
            if (T.lineTo[pre_s][hc.tgt_sq] & tgt_b.occ_all) continue;
            Board chk_b = tgt_b;
            chk_b.remove(hc.tgt_sq); chk_b.put(pre_s, hc.piece); chk_b.stm = mover;
            if (chk_b.in_check(tp.stm)) continue;
            if (!chk_b.try_move({(uint8_t)pre_s, (uint8_t)hc.tgt_sq, 0}, false)) continue;
            tried++;

            Driver d3 = drv;
            bool ok = true;
            U lockM = 0;
            int hc_cur = (hc.kind == -1) ? d3.b.king_sq[mover] : d3.res_sq[hc.kind];
            if (hc_cur < 0) continue;
            if (hc_cur != pre_s) {
                if (d3.b.sq[pre_s]) d3.clear_blocker(pre_s, 0, bit(pre_s));
                ok = d3.route_piece(hc_cur, pre_s, 0, 0, false, false);
            }
            lockM |= bit(pre_s);
            if (ok && hc.kind != -1) {
                int mk_tgt = mover ? tp.bk : tp.wk;
                if (d3.b.king_sq[mover] != mk_tgt) {
                    if (d3.b.sq[mk_tgt]) d3.clear_blocker(mk_tgt, lockM, bit(mk_tgt));
                    ok = d3.route_piece(d3.b.king_sq[mover], mk_tgt, lockM, 0, false, false);
                }
                lockM |= bit(mk_tgt);
            }
            for (int i = 0; ok && i < tp.n_extras; i++) {
                if (pcol(tp.extras[i].piece) != mover || i == hc.kind) continue;
                int ts = tp.extras[i].sq;
                if (d3.res_sq[i] < 0) { ok = false; break; }
                if (d3.res_sq[i] != ts) {
                    if (d3.b.sq[ts]) d3.clear_blocker(ts, lockM, bit(ts));
                    ok = d3.route_piece(d3.res_sq[i], ts, lockM, 0, true, false);
                }
                lockM |= bit(ts);
            }
            if (!ok) continue;

            U hc_zone = T.att[hc.piece][hc.tgt_sq] & ~tgt_b.occ_all;
            int opp_k_tgt = tp.stm ? tp.bk : tp.wk;
            for (int r = 0; r < 2 && ok; r++) {
                if (d3.b.king_sq[tp.stm] != opp_k_tgt) {
                    if (d3.b.sq[opp_k_tgt]) d3.clear_blocker(opp_k_tgt, lockM, bit(opp_k_tgt));
                    ok = d3.route_piece(d3.b.king_sq[tp.stm], opp_k_tgt, lockM, 0, false, false, 0, hc_zone);
                }
                U lockAll = lockM | bit(opp_k_tgt);
                for (int i = 0; ok && i < tp.n_extras; i++) {
                    if (pcol(tp.extras[i].piece) != tp.stm) continue;
                    int ts = tp.extras[i].sq;
                    if (d3.res_sq[i] < 0) { ok = false; break; }
                    if (d3.res_sq[i] != ts) {
                        if (d3.b.sq[ts]) d3.clear_blocker(ts, lockAll, bit(ts));
                        ok = d3.route_piece(d3.res_sq[i], ts, lockAll, 0, true, false, 0, hc_zone);
                    }
                    lockAll |= bit(ts);
                }
                int cur_hc0 = (hc.kind == -1) ? d3.b.king_sq[mover] : d3.res_sq[hc.kind];
                if (ok && cur_hc0 >= 0 && !(hc_zone & bit(cur_hc0))) {
                    ok = d3.route_piece(cur_hc0, pre_s, bit(opp_k_tgt), 0, false, false, 0, T.att[WK][opp_k_tgt]);
                } else break;
            }
            if (!ok) continue;

            int cur_hc = (hc.kind == -1) ? d3.b.king_sq[mover] : d3.res_sq[hc.kind];
            if (d3.b.stm != mover && cur_hc >= 0 && cur_hc != hc.tgt_sq) {
                bool adj_ok = false;
                int v_list[4], nv = 0;
                for (int i = 0; i < tp.n_extras; i++)
                    if (pcol(tp.extras[i].piece) == tp.stm && d3.res_sq[i] >= 0) v_list[nv++] = d3.res_sq[i];
                v_list[nv++] = d3.b.king_sq[tp.stm];
                for (int vi = 0; vi < nv && !adj_ok; vi++) {
                    int v0 = v_list[vi];
                    uint8_t pv = d3.b.sq[v0];
                    U vdest = T.att[pv][v0] & ~d3.b.occ_all;
                    while (vdest && !adj_ok) {
                        int v1 = pop_lsb(vdest);
                        if (T.lineTo[v0][v1] & d3.b.occ_all) continue;
                        Driver t1d = d3;
                        if (!t1d.play({(uint8_t)v0, (uint8_t)v1, 0}) || t1d.b.in_check(mover)) continue;
                        U h2s = T.att[hc.piece][cur_hc] & T.att[hc.piece][hc.tgt_sq] & ~t1d.b.occ_all & ~bit(v0);
                        while (h2s && !adj_ok) {
                            int ps2 = pop_lsb(h2s);
                            if (T.lineTo[cur_hc][ps2] & t1d.b.occ_all) continue;
                            Driver t2d = t1d;
                            if (t2d.play({(uint8_t)cur_hc, (uint8_t)ps2, 0}) && !t2d.b.in_check(tp.stm) &&
                                t2d.play({(uint8_t)v1, (uint8_t)v0, 0}) && !t2d.b.in_check(mover)) {
                                d3 = t2d; cur_hc = ps2; adj_ok = true;
                            }
                        }
                    }
                }
            }
            if (d3.b.stm == mover && cur_hc >= 0 && cur_hc != hc.tgt_sq) {
                if (d3.play({(uint8_t)cur_hc, (uint8_t)hc.tgt_sq, 0})) {
                    if (d3.b.king_sq[0] == tp.wk && d3.b.king_sq[1] == tp.bk && d3.b.stm == tp.stm) {
                        bool ex_ok = true;
                        for (int i = 0; i < tp.n_extras; i++) if (d3.res_sq[i] != tp.extras[i].sq) ex_ok = false;
                        if (ex_ok) { drv = d3; return true; }
                    }
                }
            }
        }
    }
    // Method 4: Exact 8,192-state 2-King Joint BFS over (wk_sq, bk_sq, stm) for tunnel-swap dances (e.g. wK/bK passing through a6-b7)!
    // Runs ONLY if Methods 1-3 failed AND allow_bfs is enabled (Pass-2 rescue!), so ZERO cost on Pass 1!
    if (allow_bfs && tp.n_extras <= 1) {
        Driver d4 = drv;
        // If there is 1 extra piece, route it to its target square first (if not already there)
        bool ex_ready = true;
        if (tp.n_extras == 1) {
            if (d4.res_sq[0] < 0) ex_ready = false;
            else if (d4.res_sq[0] != tp.extras[0].sq) {
                int ts = tp.extras[0].sq;
                if (d4.b.sq[ts]) d4.clear_blocker(ts, 0, bit(ts));
                ex_ready = d4.route_piece(d4.res_sq[0], ts, 0, 0, true, false);
            }
        }
        if (ex_ready) {
            int wk0 = d4.b.king_sq[0], bk0 = d4.b.king_sq[1];
            Board stat = d4.b;
            stat.remove(wk0);
            stat.remove(bk0);
            // Precompute static-safe squares for wK and bK (not occupied by pawns/extra and not attacked by enemy static pieces)
            U wk_ok = 0, bk_ok = 0;
            for (int s = 0; s < 64; s++) {
                if (stat.occ_all & bit(s)) continue;
                if (!stat.attacked_by_occ(s, 1, stat.occ_all)) wk_ok |= bit(s);
                if (!stat.attacked_by_occ(s, 0, stat.occ_all)) bk_ok |= bit(s);
            }
            if ((wk_ok & bit(tp.wk)) && (bk_ok & bit(tp.bk))) {
                auto id_of = [](int w, int b, int st) { return ((w << 6) | b) * 2 + st; };
                static constexpr int NST = 64 * 64 * 2;
                int par[NST];
                Move pmov[NST];
                memset(par, -1, sizeof(par));
                int q[NST]; int qh = 0, qt = 0;
                int sid = id_of(wk0, bk0, d4.b.stm);
                int gid = id_of(tp.wk, tp.bk, tp.stm);
                par[sid] = sid;
                q[qt++] = sid;
                bool found = false;
                // Note: if n_extras == 1 and extra is a slider, moving a king might unblock a ray onto the other king,
                // so check exact attacked_by_occ when n_extras > 0!
                bool has_slider_ex = (tp.n_extras == 1 && ptyp(tp.extras[0].piece) >= 3);
                while (qh < qt) {
                    int cid = q[qh++];
                    if (cid == gid) { found = true; break; }
                    int st = cid & 1;
                    int tmp = cid >> 1;
                    int bk = tmp & 63, wk = tmp >> 6;
                    if (st == 0) {
                        U dests = T.att[WK][wk] & wk_ok & ~T.att[BK][bk] & ~bit(bk);
                        while (dests) {
                            int nw = pop_lsb(dests);
                            int nid = id_of(nw, bk, 1);
                            if (par[nid] != -1) continue;
                            if (has_slider_ex) {
                                U o = stat.occ_all | bit(nw) | bit(bk);
                                if (stat.attacked_by_occ(nw, 1, o) || stat.attacked_by_occ(bk, 0, o)) continue;
                            }
                            par[nid] = cid; pmov[nid] = {(uint8_t)wk, (uint8_t)nw, 0}; q[qt++] = nid;
                        }
                    } else {
                        U dests = T.att[BK][bk] & bk_ok & ~T.att[WK][wk] & ~bit(wk);
                        while (dests) {
                            int nb = pop_lsb(dests);
                            int nid = id_of(wk, nb, 0);
                            if (par[nid] != -1) continue;
                            if (has_slider_ex) {
                                U o = stat.occ_all | bit(wk) | bit(nb);
                                if (stat.attacked_by_occ(nb, 0, o) || stat.attacked_by_occ(wk, 1, o)) continue;
                            }
                            par[nid] = cid; pmov[nid] = {(uint8_t)bk, (uint8_t)nb, 0}; q[qt++] = nid;
                        }
                    }
                }
                if (found) {
                    Move seq[256]; int slen = 0;
                    for (int cur = gid; cur != sid && slen < 250; cur = par[cur]) seq[slen++] = pmov[cur];
                    bool ok = (slen < 250);
                    for (int k = slen - 1; k >= 0 && ok; k--) ok = d4.play(seq[k]);
                    if (ok && d4.b.king_sq[0] == tp.wk && d4.b.king_sq[1] == tp.bk && d4.b.stm == tp.stm) {
                        drv = d4;
                        return true;
                    }
                }
            }
        }
        // Method 4b: When tp.n_extras == 1 and parking `ex` at `tp.extras[0].sq` FIRST blocked the king tunnel (e.g. Nd6 blocking a6-b7-c8-e8),
        // park `ex` on a harmless corner (h1/a1/h8/g1) FIRST, run 2-King Joint BFS to (tp.wk, tp.bk), THEN route `ex` to tp.extras[0].sq!
        if (tp.n_extras == 1 && drv.res_sq[0] >= 0) {
            static const int safe_parks[8] = { 7, 0, 63, 6, 1, 15, 55, 8 };
            int ex_c = pcol(tp.extras[0].piece);
            int ex_tgt = tp.extras[0].sq;
            for (int pk : safe_parks) {
                if (pk == tp.wk || pk == tp.bk || pk == ex_tgt) continue;
                Driver d5 = drv;
                if (d5.res_sq[0] != pk) {
                    if (d5.b.sq[pk]) continue;
                    if (!d5.route_piece(d5.res_sq[0], pk, 0, 0, false, false)) continue;
                }
                int wk0 = d5.b.king_sq[0], bk0 = d5.b.king_sq[1];
                Board stat = d5.b;
                stat.remove(wk0); stat.remove(bk0);
                U wk_ok = 0, bk_ok = 0;
                for (int s = 0; s < 64; s++) {
                    if (stat.occ_all & bit(s)) continue;
                    if (!stat.attacked_by_occ(s, 1, stat.occ_all)) wk_ok |= bit(s);
                    if (!stat.attacked_by_occ(s, 0, stat.occ_all)) bk_ok |= bit(s);
                }
                if (!(wk_ok & bit(tp.wk)) || !(bk_ok & bit(tp.bk))) continue;
                auto id_of = [](int w, int b, int st) { return ((w << 6) | b) * 2 + st; };
                static constexpr int NST = 64 * 64 * 2;
                int par[NST]; Move pmov[NST]; memset(par, -1, sizeof(par));
                int q[NST]; int qh = 0, qt = 0;
                int sid = id_of(wk0, bk0, d5.b.stm);
                par[sid] = sid; q[qt++] = sid;
                int found_id = -1;
                bool has_sl = (ptyp(tp.extras[0].piece) >= 3);
                while (qh < qt) {
                    int cid = q[qh++];
                    int st = cid & 1, tmp = cid >> 1, bk = tmp & 63, wk = tmp >> 6;
                    if (wk == tp.wk && bk == tp.bk) { found_id = cid; break; }
                    if (st == 0) {
                        U dests = T.att[WK][wk] & wk_ok & ~T.att[BK][bk] & ~bit(bk);
                        while (dests) {
                            int nw = pop_lsb(dests);
                            int nid = id_of(nw, bk, 1);
                            if (par[nid] != -1) continue;
                            if (has_sl) {
                                U o = stat.occ_all | bit(nw) | bit(bk);
                                if (stat.attacked_by_occ(nw, 1, o) || stat.attacked_by_occ(bk, 0, o)) continue;
                            }
                            par[nid] = cid; pmov[nid] = {(uint8_t)wk, (uint8_t)nw, 0}; q[qt++] = nid;
                        }
                    } else {
                        U dests = T.att[BK][bk] & bk_ok & ~T.att[WK][wk] & ~bit(wk);
                        while (dests) {
                            int nb = pop_lsb(dests);
                            int nid = id_of(wk, nb, 0);
                            if (par[nid] != -1) continue;
                            if (has_sl) {
                                U o = stat.occ_all | bit(wk) | bit(nb);
                                if (stat.attacked_by_occ(nb, 0, o) || stat.attacked_by_occ(wk, 1, o)) continue;
                            }
                            par[nid] = cid; pmov[nid] = {(uint8_t)bk, (uint8_t)nb, 0}; q[qt++] = nid;
                        }
                    }
                }
                if (found_id < 0) continue;
                Move seq[256]; int slen = 0;
                for (int cur = found_id; cur != sid && slen < 250; cur = par[cur]) seq[slen++] = pmov[cur];
                bool ok = (slen < 250);
                for (int k = slen - 1; k >= 0 && ok; k--) ok = d5.play(seq[k]);
                if (!ok) continue;
                // Now BOTH kings are in place (tp.wk, tp.bk)! Route `ex` to `ex_tgt`, keeping ex_c's king locked and letting opp king wiggle near its target!
                int my_k_tgt = ex_c ? tp.bk : tp.wk;
                int opp_k_tgt = ex_c ? tp.wk : tp.bk;
                if (!d5.route_piece(d5.res_sq[0], ex_tgt, bit(my_k_tgt), 0, true, false, 0, T.att[WK][opp_k_tgt] | bit(opp_k_tgt))) continue;
                if (d5.b.king_sq[1 - ex_c] != opp_k_tgt) {
                    if (!d5.route_piece(d5.b.king_sq[1 - ex_c], opp_k_tgt, bit(my_k_tgt) | bit(ex_tgt), 0, false, false)) continue;
                }
                if (d5.b.king_sq[0] == tp.wk && d5.b.king_sq[1] == tp.bk && d5.res_sq[0] == ex_tgt) {
                    drv = d5;
                    if (drv.b.stm == tp.stm || try_flip_parity()) return true;
                }
            }
        }
    }
    return false;
}

static bool solve_via_target(
    const TargetPre &tp,
    int mate_wk, int mate_bk, U mate_wp, U mate_bp,
    BaseSpec &out_bs, int &out_max_quiet, int &out_plies,
    int strategy = 0, vector<Move> *save_moves = nullptr, bool allow_bfs = false
) {
    int w_sqs[8], w_hf[8], w_cnt = 0;
    int b_sqs[8], b_hf[8], b_cnt = 0;
    int cW = assign_home_files(tp.wp, 0, w_sqs, w_hf, w_cnt);
    int cB = assign_home_files(tp.bp, 1, b_sqs, b_hf, b_cnt);
    if (cW >= 99 || cB >= 99) return false;

    // Resolve shared-file passing conflicts!
    // In rescue mode (strategy >= 6), also try forcing completely disjoint home files for White or Black!
    unsigned pass_files = 0, all_w_files = 0, all_b_files = 0;
    for (int i = 0; i < w_cnt; i++) all_w_files |= (1u << w_hf[i]) | (1u << (w_sqs[i] & 7));
    for (int j = 0; j < b_cnt; j++) all_b_files |= (1u << b_hf[j]) | (1u << (b_sqs[j] & 7));
    for (int i = 0; i < w_cnt; i++) {
        for (int j = 0; j < b_cnt; j++) {
            if (w_hf[i] == b_hf[j] && (w_sqs[i] >> 3) >= (b_sqs[j] >> 3)) {
                pass_files |= (1u << w_hf[i]);
            }
        }
    }
    if (pass_files || (strategy >= 6 && (strategy % 4 == 2 || strategy % 4 == 3))) {
        int b_hf2[8], w_hf2[8];
        bool only_pass = (pass_files && strategy >= 8 && (strategy % 4 == 1));
        unsigned maskW = only_pass ? pass_files : all_b_files;
        unsigned maskB = only_pass ? pass_files : all_w_files;
        int cB_disj = assign_home_files(tp.bp, 1, b_sqs, b_hf2, b_cnt, maskB);
        int cW_disj = assign_home_files(tp.wp, 0, w_sqs, w_hf2, w_cnt, maskW);
        bool force_w = (strategy >= 6 && (strategy % 4 == 2));
        bool force_b = (strategy >= 6 && (strategy % 4 == 3));
        if (force_w && cW_disj < 99 && cW_disj <= 14 - b_cnt) {
            memcpy(w_hf, w_hf2, sizeof(w_hf)); cW = cW_disj;
        } else if (force_b && cB_disj < 99 && cB_disj <= 14 - w_cnt) {
            memcpy(b_hf, b_hf2, sizeof(b_hf)); cB = cB_disj;
        } else if (cB_disj < 99 && cB_disj <= 14 - w_cnt && (cW_disj >= 99 || cB_disj - cB <= cW_disj - cW)) {
            memcpy(b_hf, b_hf2, sizeof(b_hf)); cB = cB_disj;
        } else if (cW_disj < 99 && cW_disj <= 14 - b_cnt) {
            memcpy(w_hf, w_hf2, sizeof(w_hf)); cW = cW_disj;
        } else if (pass_files) {
            int cB2 = assign_home_files(tp.bp, 1, b_sqs, b_hf2, b_cnt, pass_files);
            int cW2 = assign_home_files(tp.wp, 0, w_sqs, w_hf2, w_cnt, pass_files);
            if (force_w && cW2 < 99 && cW2 <= 14 - b_cnt) {
                memcpy(w_hf, w_hf2, sizeof(w_hf)); cW = cW2;
            } else if (cB2 < 99 && cB2 <= 14 - w_cnt && (cW2 >= 99 || cB2 - cB <= cW2 - cW)) {
                memcpy(b_hf, b_hf2, sizeof(b_hf)); cB = cB2;
            } else if (cW2 < 99 && cW2 <= 14 - b_cnt) {
                memcpy(w_hf, w_hf2, sizeof(w_hf)); cW = cW2;
            }
        }
    }

    int reqW[5] = {}, reqB[5] = {};
    int exW = 0, exB = 0;
    for (int i = 0; i < tp.n_extras; i++) {
        auto &ex = tp.extras[i];
        int ec = pcol(ex.piece), et = ptyp(ex.piece);
        int *arr = ec ? reqB : reqW;
        if (ec) exB++; else exW++;
        if (et == 2) arr[0]++;
        else if (et == 5) arr[1]++;
        else if (et == 4) arr[2]++;
        else if (et == 3) { if (((ex.sq & 7) + (ex.sq >> 3)) & 1) arr[3]++; else arr[4]++; }
    }
    if (reqW[0] > 2 || reqW[1] > 1 || reqW[2] > 2 || reqW[3] > 1 || reqW[4] > 1) return false;
    if (reqB[0] > 2 || reqB[1] > 1 || reqB[2] > 2 || reqB[3] > 1 || reqB[4] > 1) return false;

    // Balanced disjoint split fallback: if unilateral pass_files avoidance pushed either side over `14 - opp_cnt`,
    // split the home files cleanly between White and Black (e.g. hw={a,e,f}, hb={b,c,d}) so BOTH stay <= 14 - opp_cnt!
    if (pass_files && (cW + exB > 14 - b_cnt || cB + exW > 14 - w_cnt || (strategy >= 10 && (strategy % 4 == 0)))) {
        int best_sum = 999;
        int best_w[8], best_b[8], best_cw = 99, best_cb = 99;
        // Try splitting by forbidding subsets of {0..7} containing pass_files or shifted ranges
        unsigned cand_forbid_w[16]; int ncf = 0;
        for (unsigned sub = pass_files; sub; sub = (sub - 1) & pass_files) {
            if (ncf < 12) cand_forbid_w[ncf++] = sub;
        }
        cand_forbid_w[ncf++] = 0x0E; // forbid {b,c,d} -> White takes {a,e,f}, Black takes {b,c,d}!
        cand_forbid_w[ncf++] = 0x70; // mirror: forbid {e,f,g} -> White takes {h,c,d}, Black takes {e,f,g}!
        cand_forbid_w[ncf++] = 0x06; // forbid {b,c}
        cand_forbid_w[ncf++] = 0x60; // forbid {f,g}
        for (int ci = 0; ci < ncf; ci++) {
            int wh[8], bh[8];
            int cw2 = assign_home_files(tp.wp, 0, w_sqs, wh, w_cnt, cand_forbid_w[ci]);
            if (cw2 >= 99 || cw2 + exB > 14 - b_cnt) continue;
            unsigned wm = 0; for (int i = 0; i < w_cnt; i++) wm |= (1u << wh[i]);
            int cb2 = assign_home_files(tp.bp, 1, b_sqs, bh, b_cnt, wm);
            if (cb2 >= 99 || cb2 + exW > 14 - w_cnt) continue;
            if (cw2 + cb2 < best_sum) {
                best_sum = cw2 + cb2; best_cw = cw2; best_cb = cb2;
                memcpy(best_w, wh, sizeof(best_w)); memcpy(best_b, bh, sizeof(best_b));
            }
        }
        if (best_sum < 999) {
            memcpy(w_hf, best_w, sizeof(w_hf)); memcpy(b_hf, best_b, sizeof(b_hf));
            cW = best_cw; cB = best_cb;
        }
    }

    int need_B = cW + exB;
    int need_W = cB + exW;

    // Support multiple same-file passing detours if any remain!
    int detour_w[8], detour_b[8];
    for (int i = 0; i < 8; i++) { detour_w[i] = -1; detour_b[i] = -1; }
    for (int i = 0; i < w_cnt; i++) {
        for (int j = 0; j < b_cnt; j++) {
            if (w_hf[i] == b_hf[j] && (w_sqs[i] & 7) == w_hf[i] && (b_sqs[j] & 7) == b_hf[j] && (w_sqs[i] >> 3) > (b_sqs[j] >> 3)) {
                if (detour_w[i] >= 0 || detour_b[j] >= 0) continue;
                if ((w_sqs[i] >> 3) - 1 >= 2 && need_B + 2 <= 14 - b_cnt) {
                    detour_w[i] = (w_hf[i] > 0) ? (w_hf[i] - 1) : (w_hf[i] + 1);
                    need_B += 2;
                } else if (6 - (b_sqs[j] >> 3) >= 2 && need_W + 2 <= 14 - w_cnt) {
                    detour_b[j] = (b_hf[j] > 0) ? (b_hf[j] - 1) : (b_hf[j] + 1);
                    need_W += 2;
                } else return false;
            }
        }
    }

    if (need_B > 14 - b_cnt || need_W > 14 - w_cnt) return false;

    BaseSpec bs;
    for (int i = 0; i < w_cnt; i++) bs.hw |= (1u << w_hf[i]);
    for (int j = 0; j < b_cnt; j++) bs.hb |= (1u << b_hf[j]);

    int off_need_W = min(need_W, 7);
    int off_need_B = min(need_B, 7);
    // Monochrome Bishop-Color Parity Fix: drop unrequired Bishop(s) and replace with doomed enemy pawns (universal Knights!)
    if (strategy >= 4 && (strategy % 3 != 0)) {
        if (need_B >= 6 && reqB[3] == 0 && reqB[4] == 0 && b_cnt + (need_B - 5) <= 7) off_need_B = 5;
        else if (need_B >= 7 && (reqB[3] == 0 || reqB[4] == 0) && b_cnt + (need_B - 6) <= 7) off_need_B = 6;
        if (need_W >= 6 && reqW[3] == 0 && reqW[4] == 0 && w_cnt + (need_W - 5) <= 7) off_need_W = 5;
        else if (need_W >= 7 && (reqW[3] == 0 || reqW[4] == 0) && w_cnt + (need_W - 6) <= 7) off_need_W = 6;
    }
    int dp_need_W = max(0, need_W - off_need_W);
    int dp_need_B = max(0, need_B - off_need_B);

    bs.offW = pick_officers_for(off_need_W, reqW[0], reqW[1], reqW[2], reqW[3], reqW[4], 0, strategy % 2 == 1);
    bs.offB = pick_officers_for(off_need_B, reqB[0], reqB[1], reqB[2], reqB[3], reqB[4], 1, strategy % 2 == 1);

    // Choose doomed enemy pawn files smartly:
    // Priority 1: files where friendly pawns need diagonal captures (so doomed pawn walks straight down its file!)
    // Priority 2: completely empty files (~hw & ~hb) so doomed pawn walks straight to promotion rank!
    // Priority 3: any remaining free home file (~hb or ~hw)
    auto pick_doomed = [&](int k_need, uint8_t opp_h, uint8_t my_h, const int *my_sqs, const int *my_hf, int my_cnt) -> uint8_t {
        if (k_need <= 0) return 0;
        uint8_t avail = (uint8_t)((~opp_h) & 0xFF);
        if (__builtin_popcount(avail) < k_need) return 0;
        // Reserve one escape file from {d(3), e(4), b(1), g(6)} so {b,d,e,g} are NEVER all sealed (guarantees mirror Qd1<->Ke1 swap!)
        int reserve_f = -1;
        for (int rf : {3, 4, 1, 6}) {
            if (avail & (1u << rf)) { reserve_f = rf; break; }
        }
        uint8_t safe_avail = (reserve_f >= 0 && __builtin_popcount(avail) > k_need) ? (uint8_t)(avail & ~(1u << reserve_f)) : avail;
        uint8_t cap_files = 0;
        for (int i = 0; i < my_cnt; i++) {
            int f1 = my_hf[i], f2 = my_sqs[i] & 7;
            if (f1 != f2) {
                int step = (f2 > f1) ? 1 : -1;
                for (int f = f1 + step; ; f += step) {
                    cap_files |= (1u << f);
                    if (f == f2) break;
                }
            }
        }
        uint8_t chosen = 0;
        // Pass 1: empty files (can ALWAYS promote to Knight OR feed captures!)
        uint8_t empty_f = safe_avail & (uint8_t)(~my_h);
        for (int f = 0; f < 8 && __builtin_popcount(chosen) < k_need; f++)
            if (empty_f & (1u << f)) chosen |= (1u << f);
        // Pass 2: files where friendly pawns capture
        uint8_t p2 = safe_avail & cap_files & (uint8_t)(~chosen);
        for (int f = 0; f < 8 && __builtin_popcount(chosen) < k_need; f++)
            if (p2 & (1u << f)) chosen |= (1u << f);
        // Pass 3: any remaining safe_avail
        uint8_t p3 = safe_avail & (uint8_t)(~chosen);
        for (int f = 0; f < 8 && __builtin_popcount(chosen) < k_need; f++)
            if (p3 & (1u << f)) chosen |= (1u << f);
        // Pass 4: fallback to avail if ever needed
        uint8_t p4 = avail & (uint8_t)(~chosen);
        for (int f = 0; f < 8 && __builtin_popcount(chosen) < k_need; f++)
            if (p4 & (1u << f)) chosen |= (1u << f);
        return chosen;
    };

    if (dp_need_B > 0) {
        bs.extra_bp = pick_doomed(dp_need_B, bs.hb, bs.hw, w_sqs, w_hf, w_cnt);
        if (__builtin_popcount(bs.extra_bp) < dp_need_B) return false;
    }
    if (dp_need_W > 0) {
        bs.extra_wp = pick_doomed(dp_need_W, bs.hw, bs.hb, b_sqs, b_hf, b_cnt);
        if (__builtin_popcount(bs.extra_wp) < dp_need_W) return false;
    }
    if (!is_valid_base(bs)) return false;

    Board base = make_base_board(bs);

    int res_init[3] = {-1, -1, -1};
    U used_res = 0;
    for (int ei = 0; ei < tp.n_extras; ei++) {
        auto &ex = tp.extras[ei];
        int ec = pcol(ex.piece), et = ptyp(ex.piece);
        int found = -1;
        for (int i = 0; i < 7; i++) {
            uint8_t om = ec ? bs.offB : bs.offW;
            if (!(om & (1u << i))) continue;
            if (OFF_TYP[i] != et) continue;
            int s = (ec ? 56 : 0) + OFF_FILE[i];
            if (used_res & bit(s)) continue;
            if (et == 3 && ((((s & 7) + (s >> 3)) & 1) != (((ex.sq & 7) + (ex.sq >> 3)) & 1))) continue;
            found = s; break;
        }
        if (found == -1) return false;
        used_res |= bit(found);
        res_init[ei] = found;
    }

    U doomed_w_mask = 0, doomed_b_mask = 0;
    for (int f = 0; f < 8; f++) {
        if (bs.extra_wp & (1u << f)) doomed_w_mask |= bit(8 + f);
        if (bs.extra_bp & (1u << f)) doomed_b_mask |= bit(48 + f);
    }

    Driver drv;
    drv.init(base, res_init, tp.n_extras, doomed_w_mask, doomed_b_mask);

    struct PawnState { int col, cur, tgt, detour_f; bool detoured; };
    PawnState pawns[12];
    int n_pawns = 0;
    for (int i = 0; i < w_cnt; i++) pawns[n_pawns++] = {0, 8 + w_hf[i], w_sqs[i], detour_w[i], false};
    for (int j = 0; j < b_cnt; j++) pawns[n_pawns++] = {1, 48 + b_hf[j], b_sqs[j], detour_b[j], false};

    mt19937 rng(0x1234567u + (uint32_t)strategy * 2654435761u);
    bool rand_mode = (strategy >= 6);
    bool bk_free = king_free_with_pawns(tp.bk, 1, tp.wp, tp.bp, tp.wk);
    bool wk_free = king_free_with_pawns(tp.wk, 0, tp.wp, tp.bp, tp.bk);
    bool move_bk_early = !bk_free || (strategy == 2 || strategy == 4) || (rand_mode && (rng() & 1));
    bool move_wk_early = !wk_free || (strategy == 3 || strategy == 4) || (rand_mode && (rng() & 1));
    int bk_delay = rand_mode ? (int)(rng() % 8) : 0;
    int wk_delay = rand_mode ? (int)(rng() % 8) : 0;
    bool use_chk_rule = !rand_mode || (rng() & 1);
    if (strategy == 4) use_chk_rule = false;

    auto pawn_must_pass_before_king = [&](const PawnState &ps, int ktgt, int kcol) -> bool {
        if (ps.cur == ps.tgt) return false;
        int kf = ktgt & 7, kr = ktgt >> 3;
        int pf = ps.cur & 7, pr = ps.cur >> 3;
        int tf = ps.tgt & 7, tr = ps.tgt >> 3;
        if (ps.cur == ktgt) return true;
        if (pf == kf && tf == kf) {
            if (ps.col == 0 && pr <= kr && tr >= kr) return true;
            if (ps.col == 1 && pr >= kr && tr <= kr) return true;
        }
        if (use_chk_rule && ps.col != kcol) {
            int chk_r = (kcol == 1) ? (kr - 1) : (kr + 1);
            if (chk_r >= 1 && chk_r <= 6) {
                for (int df = -1; df <= 1; df += 2) {
                    int cf = kf + df;
                    if (cf < 0 || cf > 7) continue;
                    int d1 = abs(chk_r - pr), d2 = abs(tr - chk_r);
                    if (abs(cf - pf) <= d1 && abs(tf - cf) <= d2) {
                        if (ps.col == 0 && pr <= chk_r && tr > chk_r) return true;
                        if (ps.col == 1 && pr >= chk_r && tr < chk_r) return true;
                    }
                }
            }
        }
        return false;
    };

    auto king_blocks_unfinished_pawn = [&](int ktgt, int kcol) -> bool {
        for (int i = 0; i < n_pawns; i++) if (pawn_must_pass_before_king(pawns[i], ktgt, kcol)) return true;
        return false;
    };

    auto try_place_king_early = [&](int c, int ktgt, int iter_now) {
        if (drv.b.king_sq[c] == ktgt) return;
        if ((c ? bk_delay : wk_delay) > iter_now) return;
        if (!rand_mode && king_blocks_unfinished_pawn(ktgt, c)) return;
        if (drv.b.sq[ktgt] && ptyp(drv.b.sq[ktgt]) != 1) {
            drv.clear_blocker(ktgt, 0, bit(ktgt));
        }
        if (drv.b.sq[ktgt] == EMPTY && !drv.b.attacked_by(ktgt, 1 - c)) {
            drv.route_piece(drv.b.king_sq[c], ktgt, 0, 0, false, false);
        }
    };

    // 2-King Joint BFS helper to place BOTH kings into cages simultaneously (e.g., bK steps off e8 -> wK passes d8->c8->b8->a8->a7 -> bK enters c8!)
    auto try_place_both_kings_bfs = [&](bool want_w, bool want_b) -> bool {
        if (!allow_bfs) return false;
        int wk0 = drv.b.king_sq[0], bk0 = drv.b.king_sq[1];
        int wt = want_w ? tp.wk : -1;
        int bt = want_b ? tp.bk : -1;
        if ((wt < 0 || wk0 == wt) && (bt < 0 || bk0 == bt)) return true;
        if (wt >= 0 && drv.b.sq[wt] && wt != wk0 && ptyp(drv.b.sq[wt]) != 1) drv.clear_blocker(wt, 0, bit(wt));
        if (bt >= 0 && drv.b.sq[bt] && bt != bk0 && ptyp(drv.b.sq[bt]) != 1) drv.clear_blocker(bt, 0, bit(bt));
        wk0 = drv.b.king_sq[0]; bk0 = drv.b.king_sq[1];
        if (wt >= 0 && (drv.b.sq[wt] && wt != wk0)) return false;
        if (bt >= 0 && (drv.b.sq[bt] && bt != bk0)) return false;

        Board stat = drv.b;
        stat.remove(wk0); stat.remove(bk0);
        // Check if any static non-king sliders exist (we must check exact occupancy if so)
        bool has_sl = false;
        U o_stat = stat.occ_all;
        { U t = o_stat; while (t) { int pt = ptyp(stat.sq[pop_lsb(t)]); if (pt >= 3 && pt <= 5) { has_sl = true; break; } } }
        U wk_ok = 0, bk_ok = 0;
        for (int s = 0; s < 64; s++) {
            if (o_stat & bit(s)) continue;
            if (!stat.attacked_by_occ(s, 1, o_stat)) wk_ok |= bit(s);
            if (!stat.attacked_by_occ(s, 0, o_stat)) bk_ok |= bit(s);
        }
        if (wt >= 0 && !(wk_ok & bit(wt))) return false;
        if (bt >= 0 && !(bk_ok & bit(bt))) return false;

        auto id_of = [](int w, int b, int st) { return ((w << 6) | b) * 2 + st; };
        static constexpr int NST = 64 * 64 * 2;
        int par[NST]; Move pmov[NST]; memset(par, -1, sizeof(par));
        int q[NST]; int qh = 0, qt = 0;
        int sid = id_of(wk0, bk0, drv.b.stm);
        par[sid] = sid; q[qt++] = sid;
        int goal = -1;
        while (qh < qt) {
            int cid = q[qh++];
            int st = cid & 1, tmp = cid >> 1, bk = tmp & 63, wk = tmp >> 6;
            if ((wt < 0 || wk == wt) && (bt < 0 || bk == bt)) { goal = cid; break; }
            if (st == 0) {
                U dests = T.att[WK][wk] & wk_ok & ~T.att[BK][bk] & ~bit(bk);
                while (dests) {
                    int nw = pop_lsb(dests);
                    int nid = id_of(nw, bk, 1);
                    if (par[nid] != -1) continue;
                    if (has_sl) {
                        U o = o_stat | bit(nw) | bit(bk);
                        if (stat.attacked_by_occ(nw, 1, o) || stat.attacked_by_occ(bk, 0, o)) continue;
                    }
                    par[nid] = cid; pmov[nid] = {(uint8_t)wk, (uint8_t)nw, 0}; q[qt++] = nid;
                }
            } else {
                U dests = T.att[BK][bk] & bk_ok & ~T.att[WK][wk] & ~bit(wk);
                while (dests) {
                    int nb = pop_lsb(dests);
                    int nid = id_of(wk, nb, 0);
                    if (par[nid] != -1) continue;
                    if (has_sl) {
                        U o = o_stat | bit(wk) | bit(nb);
                        if (stat.attacked_by_occ(nb, 0, o) || stat.attacked_by_occ(wk, 1, o)) continue;
                    }
                    par[nid] = cid; pmov[nid] = {(uint8_t)bk, (uint8_t)nb, 0}; q[qt++] = nid;
                }
            }
        }
        if (goal < 0) return false;
        Move seq[256]; int slen = 0;
        for (int cur = goal; cur != sid && slen < 200; cur = par[cur]) seq[slen++] = pmov[cur];
        if (slen >= 200) return false;
        Driver test = drv;
        for (int k = slen - 1; k >= 0; k--) if (!test.play(seq[k])) return false;
        drv = test;
        return true;
    };

    if (allow_bfs && (move_bk_early || move_wk_early)) {
        bool ok_w = move_wk_early && !king_blocks_unfinished_pawn(tp.wk, 0);
        bool ok_b = move_bk_early && !king_blocks_unfinished_pawn(tp.bk, 1);
        if (ok_w || ok_b) try_place_both_kings_bfs(ok_w, ok_b);
    }
    if (move_bk_early) try_place_king_early(1, tp.bk, 0);
    if (move_wk_early) try_place_king_early(0, tp.wk, 0);

    auto next_sq_for = [&](const PawnState &ps, bool prefer_diag) -> int {
        if (ps.cur == ps.tgt) return -1;
        int f = ps.cur & 7, r = ps.cur >> 3;
        int tf = ps.tgt & 7, tr = ps.tgt >> 3;
        int dir = ps.col ? -1 : 1;
        int nr = r + dir;
        if (ps.detour_f >= 0 && !ps.detoured) return nr * 8 + ps.detour_f;
        int df = tf - f, dr = abs(tr - r);
        if (abs(df) == dr) return nr * 8 + (f + (df > 0 ? 1 : -1));
        if (df == 0) return nr * 8 + f;
        int sq_diag = nr * 8 + (f + (df > 0 ? 1 : -1));
        int sq_str = nr * 8 + f;
        // For diagonal move, doomed enemy pawn on sq_diag is GOOD (not a blocker)!
        bool diag_blk = (drv.b.sq[sq_diag] == WP || drv.b.sq[sq_diag] == BP) && !(drv.doomed_pawns[1 - ps.col] & bit(sq_diag));
        bool str_blk = (drv.b.sq[sq_str] == WP || drv.b.sq[sq_str] == BP);
        if (str_blk && !diag_blk) return sq_diag;
        if (diag_blk && !str_blk) return sq_str;
        return prefer_diag ? sq_diag : sq_str;
    };

    auto has_headon = [&](const PawnState &ps) -> bool {
        int f = ps.cur & 7, r = ps.cur >> 3;
        for (int j = 0; j < n_pawns; j++) {
            auto &o = pawns[j];
            if (o.col != ps.col && (o.cur & 7) == f) {
                if (ps.col == 0 && (o.cur >> 3) > r) return true;
                if (ps.col == 1 && (o.cur >> 3) < r) return true;
            }
        }
        return false;
    };

    auto blocks_other_pawn_passage = [&](int idx, int nxt) -> bool {
        if (nxt != pawns[idx].tgt) return false;
        int nf = nxt & 7, nr = nxt >> 3;
        for (int j = 0; j < n_pawns; j++) {
            if (j == idx || pawns[j].cur == pawns[j].tgt) continue;
            auto &o = pawns[j];
            int of = o.cur & 7, or_ = o.cur >> 3;
            int otf = o.tgt & 7, otr = o.tgt >> 3;
            // Check if nxt lies on o's target file between o's current rank and target rank!
            if (otf == nf) {
                if (o.col == 0 && or_ < nr && otr >= nr && abs(nf - of) <= (nr - or_)) return true;
                if (o.col == 1 && or_ > nr && otr <= nr && abs(nf - of) <= (or_ - nr)) return true;
            }
            if (of == nf && otf == nf) {
                if (o.col == 0 && or_ < nr && otr >= nr) return true;
                if (o.col == 1 && or_ > nr && otr <= nr) return true;
            }
            // Edge-file mandatory diagonal entry square (e.g. d7 -> b3 x a2 when a-file is blocked!)
            if (of != otf && abs(otf - nf) == 1) {
                if (o.col == 1 && nr == otr + 1 && or_ > nr && abs(nf - of) <= (or_ - nr)) return true;
                if (o.col == 0 && nr == otr - 1 && or_ < nr && abs(nf - of) <= (nr - or_)) return true;
            }
        }
        return false;
    };

    for (int iter = 0; iter < 70; iter++) {
        bool all_done = true;
        for (int i = 0; i < n_pawns; i++) if (pawns[i].cur != pawns[i].tgt) { all_done = false; break; }
        if (all_done) break;

        if (allow_bfs && ((move_bk_early && drv.b.king_sq[1] != tp.bk) || (move_wk_early && drv.b.king_sq[0] != tp.wk))) {
            bool ok_w = move_wk_early && drv.b.king_sq[0] != tp.wk && !king_blocks_unfinished_pawn(tp.wk, 0);
            bool ok_b = move_bk_early && drv.b.king_sq[1] != tp.bk && !king_blocks_unfinished_pawn(tp.bk, 1);
            if (ok_w || ok_b) try_place_both_kings_bfs(ok_w || (move_wk_early && drv.b.king_sq[0] == tp.wk), ok_b || (move_bk_early && drv.b.king_sq[1] == tp.bk));
            // Check-Step Into Pocket maneuver (e.g., wK parks on a5 while Pb7 guards a6, Black plays b7-b6+, wK evades Ka5-a6!):
            for (int kc = 0; kc < 2; kc++) {
                int ktgt = kc ? tp.bk : tp.wk;
                if (!(kc ? move_bk_early : move_wk_early) || drv.b.king_sq[kc] == ktgt) continue;
                if (drv.b.sq[ktgt] || king_blocks_unfinished_pawn(ktgt, kc)) continue;
                int opp = 1 - kc;
                if (!drv.b.attacked_by(ktgt, opp)) continue;
                // Find an unfinished enemy pawn `pi` currently attacking `ktgt` whose straight step vacates the attack on `ktgt`!
                for (int pi = 0; pi < n_pawns; pi++) {
                    auto &ep = pawns[pi];
                    if (ep.col != opp || ep.cur == ep.tgt) continue;
                    uint8_t ep_p = make_piece(opp, 1);
                    if (!(T.att[ep_p][ep.cur] & bit(ktgt))) continue;
                    int nxt = next_sq_for(ep, false);
                    if (nxt < 0 || (nxt & 7) != (ep.cur & 7) || drv.b.sq[nxt]) continue; // straight step
                    if (T.att[ep_p][nxt] & bit(ktgt)) continue;
                    // Check if ktgt is safe after ep.cur -> nxt!
                    Board tb = drv.b;
                    tb.remove(ep.cur); tb.put(nxt, ep_p);
                    if (tb.attacked_by(ktgt, opp)) continue;
                    // Find an empty neighbor `k_wait` of ktgt reachable right now by king `kc`!
                    U nbrs = T.att[WK][ktgt] & ~drv.b.occ_all;
                    bool entered = false;
                    while (nbrs && !entered) {
                        int kw = pop_lsb(nbrs);
                        if (drv.b.attacked_by(kw, opp)) continue;
                        Driver d_try = drv;
                        U lk = (kc == 0 && move_bk_early && d_try.b.king_sq[1] == tp.bk) ? bit(tp.bk) :
                               (kc == 1 && move_wk_early && d_try.b.king_sq[0] == tp.wk) ? bit(tp.wk) : 0ULL;
                        if (d_try.b.king_sq[kc] != kw) {
                            if (!d_try.route_piece(d_try.b.king_sq[kc], kw, lk | bit(ep.cur), 0, false, false)) continue;
                        }
                        if (d_try.b.king_sq[kc] != kw || d_try.b.sq[ep.cur] != ep_p || d_try.b.sq[nxt]) continue;
                        if (!d_try.ensure_turn(opp, lk | bit(kw) | bit(ep.cur), bit(nxt))) continue;
                        if (d_try.b.king_sq[kc] != kw || d_try.b.sq[ep.cur] != ep_p || d_try.b.sq[nxt]) continue;
                        if (d_try.play({(uint8_t)ep.cur, (uint8_t)nxt, 0}) &&
                            d_try.play({(uint8_t)kw, (uint8_t)ktgt, 0})) {
                            drv = d_try;
                            ep.cur = nxt;
                            entered = true;
                        }
                    }
                    if (entered) break;
                }
            }
        }
        if (move_bk_early && drv.b.king_sq[1] != tp.bk) try_place_king_early(1, tp.bk, iter);
        if (move_wk_early && drv.b.king_sq[0] != tp.wk) try_place_king_early(0, tp.wk, iter);

        int best_idx = -1, best_nxt = -1, best_prio = -100000;
        for (int i = 0; i < n_pawns; i++) {
            auto &ps = pawns[i];
            if (ps.cur == ps.tgt) continue;
            bool ho = has_headon(ps);
            for (int pref = 0; pref < 2; pref++) {
                int nxt = next_sq_for(ps, pref == 1);
                if (nxt < 0) continue;
                bool is_diag = ((ps.cur & 7) != (nxt & 7));
                if (!is_diag && (drv.b.sq[nxt] == WP || drv.b.sq[nxt] == BP)) continue;
                if (is_diag && (drv.b.sq[nxt] == WP || drv.b.sq[nxt] == BP) && !(drv.doomed_pawns[1 - ps.col] & bit(nxt))) continue;

                int pr = abs((ps.tgt >> 3) - (ps.cur >> 3)) * 10;
                if (rand_mode) pr += (int)(rng() % 500) - 250;
                for (int j = 0; j < n_pawns; j++) {
                    if (j != i && pawns[j].tgt == ps.cur) pr += 120;
                }
                if (ps.cur == tp.bk || ps.cur == tp.wk) pr += 100;
                if (move_bk_early && drv.b.king_sq[1] != tp.bk && pawn_must_pass_before_king(ps, tp.bk, 1)) pr += 600;
                if (move_wk_early && drv.b.king_sq[0] != tp.wk && pawn_must_pass_before_king(ps, tp.wk, 0)) pr += 600;
                if (ho && is_diag) pr += 200;
                if (is_diag) {
                    // Never capture early onto our TARGET file if an enemy pawn sits STRICTLY BETWEEN nxt and ps.tgt (traps us behind it!)
                    int nf = nxt & 7, nr = nxt >> 3;
                    int tf = ps.tgt & 7, tr = ps.tgt >> 3;
                    if (nf == tf) {
                        for (int j = 0; j < n_pawns; j++) {
                            auto &o = pawns[j];
                            if (o.col != ps.col && (o.cur & 7) == nf) {
                                int or_ = o.cur >> 3;
                                if ((ps.col == 0 && or_ > nr && or_ <= tr) || (ps.col == 1 && or_ < nr && or_ >= tr)) {
                                    pr -= 800; break;
                                }
                            }
                        }
                    }
                }
                if (blocks_other_pawn_passage(i, nxt)) pr -= 400;
                if (strategy == 5 && is_diag) pr += 30;
                if (ps.col == 0 && (T.att[WP][nxt] & T.att[BK][tp.bk])) pr -= 60;
                if (ps.col == 1 && (T.att[BK][tp.bk] & bit(nxt))) pr -= 60;
                if (move_bk_early && drv.b.king_sq[1] == tp.bk && ps.col == 0 && (T.att[WP][nxt] & bit(tp.bk))) pr -= 500;
                if (move_wk_early && drv.b.king_sq[0] == tp.wk && ps.col == 1 && (T.att[BP][nxt] & bit(tp.wk))) pr -= 500;
                if (move_bk_early && drv.b.king_sq[1] != tp.bk) {
                    if (ps.col == 0 && (T.att[WP][nxt] & (T.att[BK][tp.bk] | bit(tp.bk)))) pr -= 300;
                    if (ps.col == 1 && (T.att[BK][tp.bk] & bit(nxt))) pr -= 300;
                    // Hold-all-enemy-pawns mode until bK enters pocket (e.g. a3/a2 finish before b5/b4 seal a4!)
                    if (allow_bfs && strategy >= 8 && (strategy % 4 == 0) && ps.col == 0 && !pawn_must_pass_before_king(ps, tp.bk, 1)) pr -= 500;
                }
                if (move_wk_early && drv.b.king_sq[0] != tp.wk) {
                    if (ps.col == 1 && (T.att[BP][nxt] & (T.att[WK][tp.wk] | bit(tp.wk)))) pr -= 300;
                    if (ps.col == 0 && (T.att[WK][tp.wk] & bit(nxt))) pr -= 300;
                    // Hold-all-enemy-pawns mode until wK enters pocket via Check-Step (e.g. b5 waits until a2->a7 & Ka5 -> b7-b6+ -> Ka6!)
                    if (allow_bfs && strategy >= 8 && (strategy % 4 == 0) && ps.col == 1 && !pawn_must_pass_before_king(ps, tp.wk, 0)) pr -= 500;
                }
                if (pr > best_prio) { best_prio = pr; best_idx = i; best_nxt = nxt; }
            }
        }
        if (best_idx == -1) return false;

        auto &ps = pawns[best_idx];
        U lock_k = 0;
        if (move_bk_early && drv.b.king_sq[1] == tp.bk) lock_k |= bit(tp.bk);
        if (move_wk_early && drv.b.king_sq[0] == tp.wk) lock_k |= bit(tp.wk);

        if (!drv.pawn_step(ps.cur, best_nxt, ps.col, lock_k)) return false;
        if (ps.detour_f >= 0 && !ps.detoured && (best_nxt & 7) == ps.detour_f) ps.detoured = true;
        ps.cur = best_nxt;
    }

    for (int i = 0; i < n_pawns; i++) if (pawns[i].cur != pawns[i].tgt) return false;

    if (!synchronize_final_pieces(drv, tp, allow_bfs)) return false;

    for (int i = 0; i < tp.n_tail; i++) {
        if (!drv.play(tp.tail[i])) return false;
    }

    VerifyResult vr = verify_continuation(base, drv.moves, drv.n_moves, mate_wk, mate_bk, mate_wp, mate_bp, true);
    if (!vr.ok) return false;

    out_bs = bs;
    out_max_quiet = vr.max_quiet;
    out_plies = vr.plies;
    if (save_moves) save_moves->assign(drv.moves, drv.moves + drv.n_moves);
    return true;
}

static void collect_retro_tails(int wk, int bk, int chkp, U wp_other, U bp, vector<TargetPre> &out, int max_tails = 24) {
    U wp_all = wp_other | bit(chkp);
    Board m_b; m_b.clear();
    m_b.put(wk, WK); m_b.put(bk, BK);
    U t1 = wp_all; while (t1) m_b.put(pop_lsb(t1), WP);
    U t2 = bp; while (t2) m_b.put(pop_lsb(t2), BP);
    m_b.stm = 1;

    auto unmove_one = [&](const Board &cur, bool first_ply, auto &&cb) {
        int mover = 1 - cur.stm, opp = cur.stm;
        U o = cur.occ_all;
        U checkers = 0;
        U mm = cur.occ_c[mover];
        while (mm) {
            int s = pop_lsb(mm);
            uint8_t p = cur.sq[s];
            if ((T.att[p][s] & bit(cur.king_sq[opp])) && !(T.lineTo[s][cur.king_sq[opp]] & o)) checkers |= bit(s);
        }
        if (__builtin_popcountll(checkers) > 2) return;

        mm = cur.occ_c[mover];
        while (mm) {
            int end = pop_lsb(mm);
            uint8_t p = cur.sq[end];
            int pt = ptyp(p);
            U other_chk = checkers & ~bit(end);
            U good = ~o;
            while (other_chk) {
                int cs = pop_lsb(other_chk);
                good &= T.lineTo[cs][cur.king_sq[opp]];
            }
            if (!good) continue;

            int back = mover ? 8 : -8;
            U froms = T.att[p][end];
            if (pt == 1) {
                froms = T.att[make_piece(opp, 1)][end] | bit(end + back);
                if (end / 8 == (mover ? 4 : 3)) froms |= bit(end + 2 * back);
                froms &= PAWNS_MASK;
            }
            froms &= good;
            while (froms) {
                int a = pop_lsb(froms);
                if (T.lineTo[end][a] & o) continue;
                if (first_ply && pt == 1 && end - a == 16) {
                    int fl = end & 7;
                    U adj = (fl > 0 ? bit(end - 1) : 0) | (fl < 7 ? bit(end + 1) : 0);
                    if (bp & adj) continue;
                }
                if (pt != 1 || (a & 7) == (end & 7)) {
                    Board prev = cur;
                    prev.remove(end); prev.put(a, p); prev.stm = mover;
                    if (!prev.in_check(opp)) {
                        if (cb(prev, Move{(uint8_t)a, (uint8_t)end, 0})) return;
                    }
                    if (pt == 1) continue;
                }
                static const int cap_types[4] = { 2, 4, 3, 5 }; // N, R, B, Q
                for (int ct : cap_types) {
                    Board prev = cur;
                    prev.remove(end); prev.put(a, p);
                    prev.put(end, make_piece(opp, ct));
                    prev.stm = mover;
                    if (!prev.in_check(opp)) {
                        if (cb(prev, Move{(uint8_t)a, (uint8_t)end, 0})) return;
                    }
                }
            }
        }
    };

    auto to_target = [&](const Board &b0, const Move *tail, int nt) -> bool {
        if (b0.in_check(0) || b0.in_check(1)) return false;
        U wp0 = 0, bp0 = 0;
        TargetPre tp;
        tp.wk = b0.king_sq[0]; tp.bk = b0.king_sq[1];
        tp.n_extras = 0;
        for (int s = 0; s < 64; s++) {
            uint8_t p = b0.sq[s];
            if (!p || p == WK || p == BK) continue;
            if (p == WP) wp0 |= bit(s);
            else if (p == BP) bp0 |= bit(s);
            else {
                if (tp.n_extras >= 3) return false;
                tp.extras[tp.n_extras++] = {s, p};
            }
        }
        if (!origins_ok_mask(wp0, 0) || !origins_ok_mask(bp0, 1)) return false;
        tp.wp = wp0; tp.bp = bp0; tp.stm = b0.stm;
        tp.n_tail = nt;
        for (int i = 0; i < nt; i++) tp.tail[i] = tail[i];
        out.push_back(tp);
        return (int)out.size() >= max_tails;
    };

    unmove_one(m_b, true, [&](const Board &p1, Move m1) {
        unmove_one(p1, false, [&](const Board &p2, Move m2) {
            if (!p2.in_check(0) && !p2.in_check(1)) {
                Move t2[2] = {m2, m1};
                if (to_target(p2, t2, 2)) return true;
                if (p2.stm == 1 && (int)out.size() < max_tails) {
                    int wks = p2.king_sq[0];
                    U adj = T.att[WK][wks] & ~p2.occ_all;
                    while (adj) {
                        int wk3 = pop_lsb(adj);
                        Board p3 = p2; p3.remove(wks); p3.put(wk3, WK); p3.put(wks, BN); p3.stm = 0;
                        if (!p3.in_check(0) && !p3.in_check(1)) {
                            Move t3[3] = {Move{(uint8_t)wk3, (uint8_t)wks, 0}, m2, m1};
                            if (to_target(p3, t3, 3)) return true;
                            break;
                        }
                    }
                }
            }
            if (p2.in_check(1)) {
                bool done = false;
                unmove_one(p2, false, [&](const Board &p3, Move m3) {
                    Move t3[3] = {m3, m2, m1};
                    if (to_target(p3, t3, 3)) { done = true; return true; }
                    return false;
                });
                return done;
            }
            return false;
        });
        return (int)out.size() >= max_tails;
    });
}

// Fast Pass (smart ordering: quiet1 first ONLY when bK is free, else diagN1 first! Solves 99.6%+ in ~3-6us!)
static bool solve_mate_fast(
    int wk, int bk, int chkp, U wp_other, U bp,
    BaseSpec &out_bs, int &out_max_quiet, int &out_plies, vector<Move> *save_moves = nullptr
) {
    U wp_all = wp_other | bit(chkp);
    U occ = bit(wk) | bit(bk) | wp_all | bp;

    int src1 = chkp - 8;
    bool q1_valid = (src1 >= 8 && !(occ & bit(src1)) && origins_ok_mask(wp_other | bit(src1), 0));
    bool q1_free = q1_valid && king_free_with_pawns(bk, 1, wp_other | bit(src1), bp, wk);

    auto try_q1 = [&]() -> bool {
        if (!q1_valid) return false;
        TargetPre tp;
        tp.wk = wk; tp.bk = bk; tp.wp = wp_other | bit(src1); tp.bp = bp;
        tp.n_extras = 0; tp.stm = 0;
        tp.tail[0] = {(uint8_t)src1, (uint8_t)chkp, 0}; tp.n_tail = 1;
        return solve_via_target(tp, wk, bk, wp_all, bp, out_bs, out_max_quiet, out_plies, 0, save_moves);
    };

    auto try_diagN = [&]() -> bool {
        U diag = T.att[BP][chkp] & PAWNS_MASK & ~occ;
        while (diag) {
            int a = pop_lsb(diag);
            U wp1 = wp_other | bit(a);
            if (!origins_ok_mask(wp1, 0)) continue;
            U n_froms = T.att[BN][chkp] & ~occ & ~bit(a) & ~T.att[WN][wk];
            int tried = 0;
            while (n_froms && tried < 2) {
                int nsq = pop_lsb(n_froms);
                tried++;
                TargetPre tp;
                tp.wk = wk; tp.bk = bk; tp.wp = wp1; tp.bp = bp;
                tp.extras[0] = {nsq, BN}; tp.n_extras = 1; tp.stm = 1;
                tp.tail[0] = {(uint8_t)nsq, (uint8_t)chkp, 0};
                tp.tail[1] = {(uint8_t)a, (uint8_t)chkp, 0}; tp.n_tail = 2;
                if (solve_via_target(tp, wk, bk, wp_all, bp, out_bs, out_max_quiet, out_plies, 0, save_moves)) return true;
            }
        }
        return false;
    };

    if (q1_free) {
        if (try_q1()) return true;
        if (try_diagN()) return true;
    } else {
        if (try_diagN()) return true;
        if (try_q1()) return true;
    }
    return false;
}

// Full Rescue Pass (does NOT re-call solve_mate_fast; configurable max_strat and retro_cap!)
static bool solve_mate_full(
    int wk, int bk, int chkp, U wp_other, U bp,
    BaseSpec &out_bs, int &out_max_quiet, int &out_plies, vector<Move> *save_moves = nullptr,
    int max_strat = 25, int retro_cap = 24
) {
    U wp_all = wp_other | bit(chkp);
    U occ = bit(wk) | bit(bk) | wp_all | bp;
    vector<TargetPre> cands;
    cands.reserve(32);

    // All knight & queen diagonal captures
    U diag = T.att[BP][chkp] & PAWNS_MASK & ~occ;
    while (diag) {
        int a = pop_lsb(diag);
        U wp1 = wp_other | bit(a);
        if (!origins_ok_mask(wp1, 0)) continue;
        U n_froms = T.att[BN][chkp] & ~occ & ~bit(a) & ~T.att[WN][wk];
        while (n_froms) {
            int nsq = pop_lsb(n_froms);
            TargetPre tp;
            tp.wk = wk; tp.bk = bk; tp.wp = wp1; tp.bp = bp;
            tp.extras[0] = {nsq, BN}; tp.n_extras = 1; tp.stm = 1;
            tp.tail[0] = {(uint8_t)nsq, (uint8_t)chkp, 0};
            tp.tail[1] = {(uint8_t)a, (uint8_t)chkp, 0}; tp.n_tail = 2;
            cands.push_back(tp);
        }
        U occ_p1 = (occ ^ bit(chkp)) | bit(a);
        U q_froms = T.att[BQ][chkp] & ~occ_p1;
        int qcnt = 0;
        while (q_froms && qcnt < 4) {
            int qsq = pop_lsb(q_froms);
            if (T.lineTo[qsq][chkp] & occ_p1) continue;
            if ((T.att[BQ][qsq] & bit(wk)) && !(T.lineTo[qsq][wk] & occ_p1)) continue;
            TargetPre tp;
            tp.wk = wk; tp.bk = bk; tp.wp = wp1; tp.bp = bp;
            tp.extras[0] = {qsq, BQ}; tp.n_extras = 1; tp.stm = 1;
            tp.tail[0] = {(uint8_t)qsq, (uint8_t)chkp, 0};
            tp.tail[1] = {(uint8_t)a, (uint8_t)chkp, 0}; tp.n_tail = 2;
            cands.push_back(tp);
            qcnt++;
        }
    }
    int src1 = chkp - 8;
    if (src1 >= 8 && !(occ & bit(src1))) {
        U wp1 = wp_other | bit(src1);
        if (origins_ok_mask(wp1, 0)) {
            TargetPre tp;
            tp.wk = wk; tp.bk = bk; tp.wp = wp1; tp.bp = bp;
            tp.n_extras = 0; tp.stm = 0;
            tp.tail[0] = {(uint8_t)src1, (uint8_t)chkp, 0}; tp.n_tail = 1;
            cands.push_back(tp);
        }
    }
    if (chkp / 8 == 3 && !(occ & (bit(chkp - 8) | bit(chkp - 16)))) {
        int fl = chkp & 7;
        U adj = (fl > 0 ? bit(chkp - 1) : 0) | (fl < 7 ? bit(chkp + 1) : 0);
        if (!(bp & adj)) {
            U wp1 = wp_other | bit(chkp - 16);
            if (origins_ok_mask(wp1, 0)) {
                TargetPre tp;
                tp.wk = wk; tp.bk = bk; tp.wp = wp1; tp.bp = bp;
                tp.n_extras = 0; tp.stm = 0;
                tp.tail[0] = {(uint8_t)(chkp - 16), (uint8_t)chkp, 0}; tp.n_tail = 1;
                cands.push_back(tp);
            }
        }
    }
    collect_retro_tails(wk, bk, chkp, wp_other, bp, cands, retro_cap);

    for (int strat = 0; strat <= max_strat; strat++) {
        for (auto &tp : cands) {
            if (solve_via_target(tp, wk, bk, wp_all, bp, out_bs, out_max_quiet, out_plies, strat, save_moves)) return true;
        }
    }
    return false;
}

} // namespace pl
