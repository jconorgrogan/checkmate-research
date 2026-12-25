#include "planner_fast.h"
#include <omp.h>
using namespace std;
using namespace ce;
using namespace pl;

static inline int mir_sq(int s) { return (s & ~7) | (7 - (s & 7)); }

static Board make_target_base(const BaseSpec &bs, bool mirrored) {
    Board b = make_base_board(bs);
    if (!mirrored) return b;
    Board mb; mb.clear();
    for (int s = 0; s < 64; s++) if (b.sq[s]) mb.put(mir_sq(s), b.sq[s]);
    mb.stm = 0; mb.cr = 0; mb.ep = -1; mb.halfmove = 0;
    return mb;
}

static bool verify_base_prefix(const vector<Move> &moves, const Board &tgt, int max_hm = 0) {
    if (moves.empty()) return false;
    Move m0 = moves[0];
    if ((m0.from >> 3) != 1 || (m0.to >> 3) != 3 || (m0.from & 7) != (m0.to & 7) || m0.promo != 0) return false;

    Board b; b.set_start();
    SmallSeen seen; seen.clear(); seen.add(b.key());
    for (size_t i = 0; i < moves.size(); i++) {
        int prev_cr = b.cr;
        if (!b.try_move(moves[i], true)) return false;
        if (b.halfmove == 0 || b.cr != prev_cr) seen.clear();
        if (b.halfmove >= 150) return false;
        if (seen.add(b.key()) >= 5) return false;
        if (i == 0) {
            Board bf; bf.set_start(); bf.stm = 1;
            int f = m0.from & 7;
            Move twin[4] = {
                {62, 45, 0},
                {(uint8_t)(8 + f), (uint8_t)(16 + f), 0},
                {45, 62, 0},
                {(uint8_t)(16 + f), (uint8_t)(24 + f), 0}
            };
            for (int k = 0; k < 4; k++) if (!bf.try_move(twin[k], true)) return false;
            if (memcmp(bf.sq, b.sq, 64) != 0 || bf.stm != b.stm || bf.cr != b.cr || bf.halfmove != b.halfmove) return false;
            if (bf.has_legal_ep() || b.has_legal_ep()) return false;
        }
    }
    if (memcmp(b.sq, tgt.sq, 64) != 0) return false;
    if (b.stm != 0 || b.cr != 0 || b.has_legal_ep() || b.halfmove > max_hm) return false;
    return true;
}

struct BaseBuilder {
    Board tgt;
    int wk_t, bk_t;
    uint8_t wp_keep, bp_keep;
    uint8_t w_off_tgt[8], b_off_tgt[8];
    int fail_stage = 0;

    bool build(const BaseSpec &bs, bool mirrored, vector<Move> &out_moves, int attempt = 0) {
        fail_stage = 0;
        tgt = make_target_base(bs, mirrored);
        wk_t = tgt.king_sq[0];
        bk_t = tgt.king_sq[1];
        wp_keep = 0; bp_keep = 0;
        memset(w_off_tgt, 0, 8);
        memset(b_off_tgt, 0, 8);
        for (int f = 0; f < 8; f++) {
            if (tgt.sq[8 + f] == WP) wp_keep |= (1u << f);
            if (tgt.sq[48 + f] == BP) bp_keep |= (1u << f);
            if (tgt.sq[f] && tgt.sq[f] != WK) w_off_tgt[f] = tgt.sq[f];
            if (tgt.sq[56 + f] && tgt.sq[56 + f] != BK) b_off_tgt[f] = tgt.sq[56 + f];
        }

        // Helper: is Black's rank-8 square `f` occupied by a kept piece permanently trapped behind kept Black pawns?
        auto rank8_trapped = [&](int f) -> bool {
            if (b_off_tgt[f] == BB && ((f == 2 && (bp_keep & 2) && (bp_keep & 8)) || (f == 5 && (bp_keep & 16) && (bp_keep & 64)))) return true;
            if (b_off_tgt[f] == BR && ((f == 0 && (bp_keep & 1) && (bp_keep & 2)) || (f == 7 && (bp_keep & 128) && (bp_keep & 64)))) return true;
            return false;
        };

        bool avoid_br = (attempt >= 14);
        int eff_att = avoid_br ? (attempt - 14) : attempt;
        // Pick move-1 double pawn push file f0 NOT in wp_keep!
        int f0 = -1;
        {
            int cands[8], nc = 0;
            for (int f = 0; f < 8; f++) if (!(wp_keep & (1u << f))) cands[nc++] = f;
            if (nc == 0) { fail_stage = 10; return false; }
            auto file_score = [&](int f) {
                int md = 99;
                for (int g = 0; g < 8; g++) if (!(bp_keep & (1u << g)) && !rank8_trapped(g)) md = min(md, abs(g - f));
                if (eff_att >= 8) {
                    // For sac_is_pawn attempts, strongly prefer f0 closest to a non-trapped empty Black pawn file!
                    return md * 10 + (f == 4 ? 3 : 0);
                }
                if (!(bp_keep & (1u << f)) && !rank8_trapped(f)) {
                    if (f == 4) return 2;
                    return (f == 6 || f == 7 || f == 0 || f == 1) ? 0 : 1;
                }
                return 10 + md;
            };
            sort(cands, cands + nc, [&](int a, int b) {
                int sa = file_score(a), sb = file_score(b);
                if (sa != sb) return sa < sb;
                return abs(a - 3) < abs(b - 3);
            });
            f0 = cands[(eff_att >= 8 ? (eff_att - 8) : eff_att) % nc];
        }

        Board start; start.set_start();
        Driver drv;
        drv.init(start, nullptr, 0);
        drv.max_moves = 500;

        if (!drv.play({(uint8_t)(8 + f0), (uint8_t)(24 + f0), 0})) { fail_stage = 11; return false; }

        int8_t role[64];
        memset(role, 0, sizeof(role));
        role[4] = (int8_t)(wk_t + 1);
        role[60] = (int8_t)(bk_t + 1);
        for (int f = 0; f < 8; f++) {
            if (wp_keep & (1u << f)) role[8 + f] = (int8_t)(8 + f + 1);
            if (bp_keep & (1u << f)) role[48 + f] = (int8_t)(48 + f + 1);
        }
        auto assign_off_roles = [&](int c) {
            int rank_off = c ? 56 : 0;
            const uint8_t *tarr = c ? b_off_tgt : w_off_tgt;
            bool used_src[8] = {};
            for (int tf = 0; tf < 8; tf++) {
                uint8_t tp = tarr[tf];
                if (!tp) continue;
                int t_sq = rank_off + tf;
                int t_col_sq = ((tf + (c ? 7 : 0)) & 1);
                int best_sf = -1;
                for (int sf = 0; sf < 8; sf++) {
                    if (used_src[sf]) continue;
                    int s_sq = rank_off + sf;
                    if (drv.b.sq[s_sq] != tp) continue;
                    if (ptyp(tp) == 3 && ((((sf + (c ? 7 : 0)) & 1) != t_col_sq))) continue;
                    if (sf == tf) { best_sf = sf; break; }
                    if (best_sf < 0) best_sf = sf;
                }
                if (best_sf < 0) return false;
                used_src[best_sf] = true;
                role[rank_off + best_sf] = (int8_t)(t_sq + 1);
            }
            return true;
        };
        if (!assign_off_roles(0) || !assign_off_roles(1)) { fail_stage = 12; return false; }

        // Pick sac_W: prioritize free Knights (trying multiple f0s!), then ALL free unblocked sliders (including BOTH bishops!), then promoted Knight!
        int sac_sq = -1;
        bool sac_is_pawn = false;
        int bk_t_col = ((bk_t & 7) + (bk_t >> 3)) & 1;
        int match_bish = bk_t_col ? 5 : 2;
        int other_bish = 7 - match_bish;
        if (eff_att < 8) {
            int free_knights[2], nkn = 0;
            if (role[1] == 0) free_knights[nkn++] = 1;
            if (role[6] == 0) free_knights[nkn++] = 6;
            int sac_pref[7] = { 1, 6, 3, 0, 7, match_bish, other_bish };
            int avail_sac[7], nsac = 0;
            for (int sf : sac_pref) {
                if (role[sf] == 0) {
                    if (sf == 0 && (wp_keep & 1) && (wp_keep & 2) && role[1] != 0) continue;
                    if (sf == 7 && (wp_keep & 128) && (wp_keep & 64) && role[6] != 0) continue;
                    if (sf == 2 && (wp_keep & 2) && (wp_keep & 8)) continue;
                    if (sf == 5 && (wp_keep & 16) && (wp_keep & 64)) continue;
                    avail_sac[nsac++] = sf;
                }
            }
            if (nkn > 0 && eff_att < 4) {
                sac_sq = free_knights[eff_att % nkn];
                role[sac_sq] = 100;
            } else if (nsac > 0) {
                sac_sq = avail_sac[eff_att % nsac];
                role[sac_sq] = 100;
            }
        }
        if (sac_sq < 0) {
            sac_sq = 24 + f0;
            role[sac_sq] = 100;
            sac_is_pawn = true;
        }

        // Compute distance of each rank-1/8 square from the nearest EMPTY rank-2/7 pawn file!
        auto dist_from_gap = [&](int sq, int c) {
            uint8_t keep = c ? bp_keep : wp_keep;
            int f = sq & 7, md = 99;
            for (int g = 0; g < 8; g++) if (!(keep & (1u << g))) md = min(md, abs(f - g));
            return md;
        };

        // Pick Step-4 Black capturer target square `cap_t`:
        // Default is `bk_t` when `bk_t` is right at a Rank-7 gap (`dgap == 0`), OR when Black has no shallower kept officer.
        // Whenever `bk_t` is walled deep behind kept pawns (`dgap >= 2`, or on odd attempts when `dgap >= 1`), pick a
        // shallower kept Black officer (`dgap == 0` slider/knight or Knight on b8/g8) so `Step 3b` parks `bK` FIRST deep inside the cave!
        int cap_t = bk_t;
        {
            int d_bk = dist_from_gap(bk_t, 1);
            vector<pair<int, int>> cap_cands;
            for (int f = 0; f < 8; f++) {
                int s = 56 + f;
                if (s == bk_t || !b_off_tgt[f]) continue;
                uint8_t p = b_off_tgt[f];
                int pt = ptyp(p);
                int dg = dist_from_gap(s, 1);
                // Skip trapped bishops behind 2 pawns
                if (pt == 3 && ((f == 2 && (bp_keep & 2) && (bp_keep & 8)) || (f == 5 && (bp_keep & 16) && (bp_keep & 64)))) continue;
                int sc = dg * 20 + (pt == 2 ? 5 : (pt == 5 ? 0 : (pt == 4 ? 10 : 12)));
                cap_cands.push_back({sc, s});
            }
            sort(cap_cands.begin(), cap_cands.end());
            if (!cap_cands.empty()) {
                if (d_bk >= 2) {
                    cap_t = cap_cands[eff_att % cap_cands.size()].second;
                } else if (d_bk == 1 && (eff_att % 2 == 1)) {
                    cap_t = cap_cands[(eff_att / 2) % cap_cands.size()].second;
                }
            }
        }

        auto has_any_legal = [&](const Board &bd, int moved_from, int moved_to) -> bool {
            int c = bd.stm;
            U mine = bd.occ_c[c];
            while (mine) {
                int f = pop_lsb(mine);
                uint8_t p = bd.sq[f]; int pt = ptyp(p);
                // Ignore kept pawns (which wait_r is forbidden to move) so we never freeze the opponent's king!
                int8_t rf = (f == moved_to) ? role[moved_from] : ((f == moved_from) ? 0 : role[f]);
                if (pt == 1) {
                    if (rf != 0) continue;
                    int dir = c ? -8 : 8;
                    int t1 = f + dir;
                    if (t1 >= 0 && t1 < 64 && !bd.sq[t1]) {
                        Board nx = bd;
                        uint8_t pr = ((t1 >> 3) == 0 || (t1 >> 3) == 7) ? 5 : 0;
                        if (nx.try_move({(uint8_t)f, (uint8_t)t1, pr}, false)) return true;
                    }
                    U caps = T.att[p][f] & bd.occ_c[1 - c];
                    while (caps) {
                        int t = pop_lsb(caps);
                        int8_t rt = (t == moved_to) ? role[moved_from] : ((t == moved_from) ? 0 : role[t]);
                        if (rt != 0) continue;
                        Board nx = bd;
                        uint8_t pr = ((t >> 3) == 0 || (t >> 3) == 7) ? 5 : 0;
                        if (nx.try_move({(uint8_t)f, (uint8_t)t, pr}, false)) return true;
                    }
                } else {
                    U ds = T.att[p][f] & ~bd.occ_c[c];
                    while (ds) {
                        int t = pop_lsb(ds);
                        if (T.lineTo[f][t] & bd.occ_all) continue;
                        if (bd.sq[t]) {
                            int8_t rt = (t == moved_to) ? role[moved_from] : ((t == moved_from) ? 0 : role[t]);
                            if (rt != 0) continue;
                        }
                        Board nx = bd;
                        if (nx.try_move({(uint8_t)f, (uint8_t)t, 0}, false)) return true;
                    }
                }
            }
            return false;
        };

        auto play_r = [&](Move m) -> bool {
            int8_t r = role[m.from];
            Board chk_b = drv.b;
            if (!chk_b.try_move(m, false)) return false;
            if (!has_any_legal(chk_b, m.from, m.to)) return false; // NEVER freeze opponent's non-kept-pawn pieces!
            if (!drv.play(m)) return false;
            role[m.from] = 0;
            role[m.to] = r;
            return true;
        };

        bool keep_bk_near = false;
        auto wait_r = [&](U lock_mask, U avoid_dest, bool allow_lock) -> bool {
            int c = drv.b.stm, opp = 1 - c;
            bool chk = drv.b.in_check(c);
            Move best_m{255, 255, 0}; int best_sc = 1e9;
            U mine = drv.b.occ_c[c];
            while (mine) {
                int f = pop_lsb(mine);
                uint8_t p = drv.b.sq[f]; int pt = ptyp(p);
                if (pt == 1) {
                    if (role[f] != 0 || (!chk && (lock_mask & bit(f)))) continue;
                    int dir = c ? -8 : 8;
                    int t1 = f + dir;
                    if (t1 >= 8 && t1 < 56 && !drv.b.sq[t1]) {
                        Board next = drv.b;
                        Move m{(uint8_t)f, (uint8_t)t1, 0};
                        if (next.try_move(m, false) && !next.in_check(opp) && next.halfmove < 145) {
                            int sc = (chk ? 100 : 800) + ((avoid_dest & bit(t1)) ? 500 : 0);
                            if (sc < best_sc) { best_sc = sc; best_m = m; }
                        }
                    }
                    continue;
                }
                if (!chk && !allow_lock && (lock_mask & bit(f))) continue;
                U dests = T.att[p][f] & ~drv.b.occ_c[c];
                while (dests) {
                    int t = pop_lsb(dests);
                    if (T.lineTo[f][t] & drv.b.occ_all) continue;
                    if (drv.b.sq[t]) {
                        if (!chk || role[t] != 0) continue;
                    }
                    Board next = drv.b;
                    Move m{(uint8_t)f, (uint8_t)t, 0};
                    if (!next.try_move(m, false) || next.in_check(opp) || next.halfmove >= 145) continue;
                    int rep = drv.seen.count(next.key());
                    if (rep >= 3) continue;
                    int sc = rep * 1000 + ((avoid_dest & bit(t)) ? 500 : 0) + (pt == 6 ? 250 : 0)
                           + ((role[f] > 0 && role[f] < 100 && role[f] - 1 == f) ? 200 : 0)
                           + ((lock_mask & bit(f)) ? 400 : 0);
                    // On retry attempts (>= 14), avoid stuffing unparked pieces into back-rank dungeons!
                    if (attempt >= 14 && (t < 8 || t >= 56) && !(role[f] > 0 && role[f] < 100 && role[f] - 1 == t)) sc += 1200;
                    if (role[f] == 100) {
                        sc -= 50;
                        int tr = t >> 3;
                        if (tr <= 1 || tr >= 6) sc += 1500; // NEVER plug rank-2/7 pawn doorways with sac_W!
                    }
                    if (p == BK) {
                        if ((t >> 3) < 4) sc += 300;
                        if (keep_bk_near) sc += (abs((t & 7) - (bk_t & 7)) + abs((t >> 3) - (bk_t >> 3))) * 80;
                    }
                    if (sc < best_sc) { best_sc = sc; best_m = m; if (sc <= 0) break; }
                }
                if (best_sc <= 0) break;
            }
            if (best_m.from == 255) return false;
            return play_r(best_m);
        };

        auto ensure_r = [&](int stm, U lock_mask, U avoid_dest = 0) -> bool {
            if (drv.b.stm == stm) return true;
            if (wait_r(lock_mask, avoid_dest, false)) return true;
            return wait_r(lock_mask, avoid_dest, true);
        };

        auto route_r = [&](auto &&self, int cur_sq, int dest_sq, U lock_mask, bool allow_chk_dest, bool allow_cap_dest, int depth = 0) -> bool {
            if (cur_sq == dest_sq) return true;
            if (depth > 8) return false;
            uint8_t p = drv.b.sq[cur_sq];
            if (!p) return false;
            int c = pcol(p);
            int path[64];
            int plen = drv.find_piece_path(cur_sq, dest_sq, 0, allow_chk_dest, path, allow_cap_dest);
            if (plen < 0) return false;
            int pos = cur_sq;
            for (int i = 0; i < plen; i++) {
                int nxt = path[i];
                if (!ensure_r(c, lock_mask | bit(pos), bit(nxt))) return false;
                if (drv.b.sq[pos] != p) return false;
                if ((drv.b.occ_all & bit(nxt)) && !(i + 1 == plen && allow_cap_dest)) {
                    return self(self, pos, dest_sq, lock_mask, allow_chk_dest, allow_cap_dest, depth + 1);
                }
                if (!play_r({(uint8_t)pos, (uint8_t)nxt, 0})) {
                    return self(self, pos, dest_sq, lock_mask, allow_chk_dest, allow_cap_dest, depth + 1);
                }
                pos = nxt;
            }
            return true;
        };

        auto step_piece_away = [&](int s, U avoid_sq, U lock_mask) -> bool {
            uint8_t p = drv.b.sq[s]; if (!p) return true;
            int c = pcol(p);
            if (!ensure_r(c, lock_mask | bit(s), avoid_sq)) return false;
            if (drv.b.sq[s] != p) return true;
            U ds = T.att[p][s] & ~drv.b.occ_all;
            for (int pass = 0; pass < 2; pass++) {
                U m = ds;
                while (m) {
                    int t = pop_lsb(m);
                    if (pass == 0 && (avoid_sq & bit(t))) continue;
                    if (T.lineTo[s][t] & drv.b.occ_all) continue;
                    Board nx = drv.b;
                    if (nx.try_move({(uint8_t)s, (uint8_t)t, 0}, false) && !nx.in_check(1 - c)) {
                        if (play_r({(uint8_t)s, (uint8_t)t, 0})) return true;
                    }
                }
            }
            return false;
        };

        auto capture_target = [&](int target_sq, U lock_mask) -> bool {
            uint8_t tp = drv.b.sq[target_sq];
            if (!tp) return true;
            int hc = 1 - pcol(tp);
            int opp_k = drv.b.king_sq[1 - hc];
            // If unwanted pawn on knight-check square (c7/g7/c2/g2), push it 1 rank forward first!
            if (ptyp(tp) == 1 && role[target_sq] == 0) {
                int dir = pcol(tp) ? -8 : 8;
                int push_sq = target_sq + dir;
                if ((target_sq == 50 || target_sq == 54 || target_sq == 10 || target_sq == 14) && !drv.b.sq[push_sq]) {
                    if (ensure_r(pcol(tp), lock_mask | bit(target_sq), bit(push_sq))) {
                        Board nx = drv.b;
                        if (nx.try_move({(uint8_t)target_sq, (uint8_t)push_sq, 0}, false) && !nx.in_check(hc)) {
                            if (play_r({(uint8_t)target_sq, (uint8_t)push_sq, 0})) target_sq = push_sq;
                        }
                    }
                }
            }
            // Try ALL eligible hunters (sorted by score!), not just the first one!
            for (int chk_pass = 0; chk_pass < 2; chk_pass++) {
                bool allow_chk = (chk_pass == 1);
                vector<pair<int, int>> cands;
                int path[64];
                U mine = drv.b.occ_c[hc];
                while (mine) {
                    int s = pop_lsb(mine);
                    uint8_t p = drv.b.sq[s];
                    int pt = ptyp(p);
                    if (pt == 1) continue;
                    if (!allow_chk && (T.att[p][target_sq] & bit(opp_k)) && !(T.lineTo[target_sq][opp_k] & (drv.b.occ_all ^ bit(s)))) continue;
                    int plen = drv.find_piece_path(s, target_sq, 0, allow_chk, path, true);
                    if (plen < 0) continue;
                    int sc = plen * 10 + (pt == 2 ? 0 : (pt == 5 ? 20 : (pt == 4 ? 30 : (pt == 3 ? 40 : 60))));
                    if (role[s] > 0 && role[s] < 100 && role[s] - 1 == s && pt != 2) sc += 180;
                    if (role[s] > 0 && role[s] < 100 && pt == 4) sc += 120; // strongly prefer keeping kept Rooks home!
                    cands.push_back({sc, s});
                }
                sort(cands.begin(), cands.end());
                for (auto &[sc, hs] : cands) {
                    if (!drv.b.sq[target_sq] || pcol(drv.b.sq[target_sq]) == hc) return true;
                    if (!drv.b.sq[hs] || pcol(drv.b.sq[hs]) != hc) continue;
                    if (route_r(route_r, hs, target_sq, lock_mask | bit(target_sq), allow_chk, true)) {
                        if (!drv.b.sq[target_sq] || pcol(drv.b.sq[target_sq]) == hc) return true;
                    }
                }
            }
            // If failed on an unwanted pawn, push it 1 square forward and retry!
            if (drv.b.sq[target_sq] && ptyp(drv.b.sq[target_sq]) == 1 && role[target_sq] == 0) {
                int pc = pcol(drv.b.sq[target_sq]);
                int push_sq = target_sq + (pc ? -8 : 8);
                if (push_sq >= 8 && push_sq < 56 && !drv.b.sq[push_sq]) {
                    if (ensure_r(pc, lock_mask | bit(target_sq), bit(push_sq))) {
                        Board nx = drv.b;
                        if (nx.try_move({(uint8_t)target_sq, (uint8_t)push_sq, 0}, false) && !nx.in_check(1 - pc)) {
                            if (play_r({(uint8_t)target_sq, (uint8_t)push_sq, 0})) {
                                target_sq = push_sq;
                                for (int chk_pass = 0; chk_pass < 2; chk_pass++) {
                                    bool allow_chk = (chk_pass == 1);
                                    int path[64];
                                    U mine = drv.b.occ_c[hc];
                                    while (mine) {
                                        int s = pop_lsb(mine);
                                        if (ptyp(drv.b.sq[s]) == 1) continue;
                                        if (drv.find_piece_path(s, target_sq, 0, allow_chk, path, true) >= 0) {
                                            if (route_r(route_r, s, target_sq, lock_mask | bit(target_sq), allow_chk, true)) {
                                                if (!drv.b.sq[target_sq] || pcol(drv.b.sq[target_sq]) == hc) return true;
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
            return false;
        };

        // Step 2.0 (Early Pawn-for-Pawn Capture for sac_is_pawn):
        // If sac_is_pawn needs to shift onto an adjacent empty Black pawn file nf (where Black STILL has an unwanted pawn on nf7!),
        // push nf7->nf5 on move 1... and capture f0,4 x nf,5 immediately BEFORE Step 2a kills Black's unwanted pawns!
        int sac_pawn_cur = sac_is_pawn ? (24 + f0) : -1;
        if (sac_is_pawn) {
            int best_f = -1, best_sc = 999;
            for (int f = 0; f < 8; f++) {
                if (!(bp_keep & (1u << f)) && !rank8_trapped(f) && abs(f - f0) <= 4) {
                    int sc = abs(f - f0) * 10 + ((f == 4) ? 4 : ((f == 3 || f == 5) ? 2 : 0));
                    if (sc < best_sc) { best_sc = sc; best_f = f; }
                }
            }
            if (best_f >= 0 && best_f != f0) {
                int step_dir = (best_f > f0) ? 1 : -1;
                int nf = f0 + step_dir;
                if (!(bp_keep & (1u << nf)) && drv.b.sq[48 + nf] == BP && role[48 + nf] == 0) {
                    if (play_r({(uint8_t)(48 + nf), (uint8_t)(32 + nf), 0})) {
                        if (play_r({(uint8_t)(24 + f0), (uint8_t)(32 + nf), 0})) {
                            sac_pawn_cur = 32 + nf;
                        }
                    }
                }
            }
        }

        // Step 2a: Capture unwanted Black pawns
        static const int p_ord[8] = { 4, 3, 5, 0, 1, 7, 2, 6 };
        for (int k = 0; k < 8; k++) {
            int s = 48 + p_ord[k];
            if (drv.b.sq[s] == BP && role[s] == 0) {
                if (!capture_target(s, 0)) { fail_stage = 21; return false; }
            }
        }
        // Step 2c: Capture unwanted White pawns (BEFORE Step 2b so Black keeps BOTH Knights for jumping over kept pawns!)
        for (int k = 0; k < 8; k++) {
            int s = 8 + p_ord[k];
            if (drv.b.sq[s] == WP && role[s] == 0) {
                if (!capture_target(s, 0)) { fail_stage = 23; return false; }
            }
        }
        for (int s = 8; s < 56; s++) {
            if (drv.b.sq[s] == WP && role[s] == 0) {
                if (!capture_target(s, 0)) { fail_stage = 23; return false; }
            }
        }
        // Helper to clear ALL unwanted officers of color `vc`
        auto clear_unwanted_officers = [&](int vc) -> bool {
            for (int iter = 0; iter < 40; iter++) {
                vector<int> vics;
                for (int s = 0; s < 64; s++) {
                    if (drv.b.sq[s] && pcol(drv.b.sq[s]) == vc && role[s] == 0) vics.push_back(s);
                }
                if (vics.empty()) return true;
                bool progress = false;
                for (int v : vics) {
                    if (!drv.b.sq[v] || pcol(drv.b.sq[v]) != vc || role[v] != 0) continue;
                    if (capture_target(v, 0)) { progress = true; break; }
                }
                if (!progress) {
                    for (int v : vics) {
                        if (step_piece_away(v, 0, 0)) { progress = true; break; }
                    }
                    if (!progress) {
                        int ek = drv.b.king_sq[vc];
                        U ek_zone = T.att[WK][ek] | bit(ek);
                        U hunters = drv.b.occ_c[1 - vc];
                        while (hunters && !progress) {
                            int h = pop_lsb(hunters);
                            if (ptyp(drv.b.sq[h]) != 1 && (T.att[drv.b.sq[h]][h] & ek_zone)) {
                                if (step_piece_away(h, ek_zone, 0)) progress = true;
                            }
                        }
                    }
                }
                if (!progress) return false;
            }
            for (int s = 0; s < 64; s++) if (drv.b.sq[s] && pcol(drv.b.sq[s]) == vc && role[s] == 0) return false;
            return true;
        };

        // Step 2d: Capture ALL unwanted White officers FIRST (Black still has both Knights!)
        if (!clear_unwanted_officers(0)) { fail_stage = 24; return false; }

        // Step 2b: Promote sac_W pawn (AFTER Step 2d, BEFORE Step 2e so unwanted Black officers are still available as diagonal fodder!)
        if (sac_is_pawn) {
            int cur = sac_pawn_cur;
            int cur_f0 = cur & 7;
            // Choose target promotion file `f_promo` where bp_keep does NOT have a kept pawn (rotate across attempts!)
            int f_cands[8], nfc = 0;
            for (int f = 0; f < 8; f++) {
                if (!(bp_keep & (1u << f)) && !rank8_trapped(f) && abs(f - cur_f0) <= (7 - (cur >> 3))) f_cands[nfc++] = f;
            }
            if (nfc == 0) { fail_stage = 22; return false; }
            sort(f_cands, f_cands + nfc, [&](int a, int b) {
                int sa = abs(a - cur_f0) * 10 + ((a == 4) ? 4 : ((a == 3 || a == 5) ? 2 : 0));
                int sb = abs(b - cur_f0) * 10 + ((b == 4) ? 4 : ((b == 3 || b == 5) ? 2 : 0));
                return sa < sb;
            });
            int f_promo = f_cands[(eff_att / 2) % nfc];
            if (f_promo >= 3 && f_promo <= 5) {
                for (int s8 : {59, 61}) {
                    if (drv.b.sq[s8] && pcol(drv.b.sq[s8]) == 1 && role[s8] == 0) capture_target(s8, bit(cur));
                }
            }

            while ((cur >> 3) < 7) {
                int cf = cur & 7, cr_ = cur >> 3;
                int dist_f = abs(f_promo - cf);
                int rem_r = 7 - cr_;
                bool want_diag = (cf != f_promo);
                int nf = want_diag ? (cf + ((f_promo > cf) ? 1 : -1)) : cf;
                int nxt = (cr_ + 1) * 8 + nf;
                bool is_cap = (nf != cf);

                if (is_cap) {
                    auto find_fodder = [&](int sq_t) {
                        int path[64];
                        for (int s = 0; s < 64; s++) {
                            if (drv.b.sq[s] && pcol(drv.b.sq[s]) == 1 && role[s] == 0 && ptyp(drv.b.sq[s]) != 1) {
                                if (drv.find_piece_path(s, sq_t, 0, true, path) >= 0) return s;
                            }
                        }
                        return -1;
                    };
                    bool has_on = (drv.b.sq[nxt] && pcol(drv.b.sq[nxt]) == 1 && role[nxt] == 0);
                    if (!has_on && find_fodder(nxt) < 0 && rem_r > dist_f) {
                        int str_nxt = (cr_ + 1) * 8 + cf;
                        if (!(drv.b.sq[str_nxt] && ptyp(drv.b.sq[str_nxt]) == 1 && role[str_nxt] != 0)) {
                            nf = cf; nxt = str_nxt; is_cap = false;
                        }
                    }
                }
                uint8_t pr = ((nxt >> 3) == 7) ? 2 : 0;

                // Before stepping our promoting pawn onto Rank 7 (`nxt >> 3 == 6`) directly in front of a boxed Rank-8 piece
                // (e.g. Ke8 boxed by qd8/bf8/d7/f7 while e7 is its ONLY exit, OR qd8 + Ke8 boxed while d7 is their ONLY exit!),
                // evacuate both `promo_sq` AND `bK` (if adjacent on Rank 8) out through `nxt` FIRST!
                if (!is_cap && (nxt >> 3) == 6) {
                    int promo_sq = nxt + 8;
                    if (drv.b.sq[promo_sq] && pcol(drv.b.sq[promo_sq]) == 1 && role[promo_sq] != 0) {
                        int path[64], park = -1;
                        for (int cand = 32; cand < 48; cand++) {
                            if (cand != cur && !drv.b.sq[cand] && drv.find_piece_path(promo_sq, cand, 0, false, path) >= 0) { park = cand; break; }
                        }
                        if (park >= 0) route_r(route_r, promo_sq, park, bit(cur), false, false);
                    }
                    int bk_s = drv.b.king_sq[1];
                    if ((bk_s >> 3) == 7 && abs((bk_s & 7) - (promo_sq & 7)) == 1) {
                        int path[64], park = -1;
                        for (int cand = 32; cand < 48; cand++) {
                            if (cand != cur && !drv.b.sq[cand] && drv.find_piece_path(bk_s, cand, 0, false, path) >= 0) { park = cand; break; }
                        }
                        if (park >= 0) route_r(route_r, bk_s, park, bit(cur), false, false);
                        else step_piece_away(bk_s, bit(promo_sq) | T.att[WP][nxt], bit(cur));
                    }
                }

                if (!is_cap) {
                    if (pr == 2 && drv.b.sq[nxt]) {
                        for (int df : {-1, 1}) {
                            int df_f = cf + df;
                            if (df_f < 0 || df_f > 7) continue;
                            int dsq = 56 + df_f;
                            if (drv.b.sq[dsq] && pcol(drv.b.sq[dsq]) == 1 && role[dsq] == 0 && ptyp(drv.b.sq[dsq]) != 6) {
                                nxt = dsq; is_cap = true; break;
                            }
                        }
                    }
                }
                if (!is_cap) {
                    if (drv.b.sq[nxt]) {
                        if (role[nxt] == 0 && pcol(drv.b.sq[nxt]) == 1) {
                            if (!capture_target(nxt, bit(cur))) { fail_stage = 22; return false; }
                        }
                        if (drv.b.sq[nxt]) {
                            if (!step_piece_away(nxt, bit(nxt), bit(cur))) {
                                for (int s8 : {59, 61, 58, 62}) {
                                    if (drv.b.sq[s8] && pcol(drv.b.sq[s8]) == 1 && role[s8] == 0) capture_target(s8, bit(cur));
                                }
                                if (!step_piece_away(nxt, bit(nxt), bit(cur))) { fail_stage = 22; return false; }
                            }
                        }
                    }
                    if (drv.b.sq[nxt]) { fail_stage = 22; return false; }
                } else {
                    if (drv.b.sq[nxt] && !(pcol(drv.b.sq[nxt]) == 1 && role[nxt] == 0)) {
                        if (!step_piece_away(nxt, bit(nxt), bit(cur))) { fail_stage = 22; return false; }
                    }
                    if (!drv.b.sq[nxt]) {
                        bool placed = false;
                        // Try ALL unwanted Black officers as fodder (stepping aside blocking kept pieces if needed!)
                        for (int pass = 0; pass < 2 && !placed; pass++) {
                            if (pass == 1) {
                                // Free rank-8 Black Knights/pieces or White pieces blocking center diagonals!
                                for (int s = 0; s < 64; s++) {
                                    if (drv.b.sq[s] && ptyp(drv.b.sq[s]) == 2 && (s == 57 || s == 62 || ((s >> 3) >= 2 && (s >> 3) <= 5 && pcol(drv.b.sq[s]) == 0))) {
                                        step_piece_away(s, bit(nxt) | bit(cur), bit(cur));
                                    }
                                }
                            }
                            int path[64];
                            for (int s = 0; s < 64 && !placed; s++) {
                                if (drv.b.sq[s] && pcol(drv.b.sq[s]) == 1 && role[s] == 0 && ptyp(drv.b.sq[s]) != 1) {
                                    if (drv.find_piece_path(s, nxt, 0, true, path) >= 0) {
                                        if (route_r(route_r, s, nxt, bit(cur), true, false)) placed = true;
                                    }
                                }
                            }
                        }
                        if (!placed) { fail_stage = 22; return false; }
                    }
                    if (!drv.b.sq[nxt] || pcol(drv.b.sq[nxt]) != 1 || role[nxt] != 0) { fail_stage = 22; return false; }
                }

                U atk = pr ? T.att[WN][nxt] : T.att[WP][nxt];
                if ((atk | bit(nxt)) & bit(drv.b.king_sq[1])) {
                    if (drv.b.king_sq[1] == 60 && ((atk | bit(nxt)) & bit(60))) {
                        for (int s8 : {59, 61, 58, 62}) {
                            if (drv.b.sq[s8] && pcol(drv.b.sq[s8]) == 1 && role[s8] == 0) {
                                capture_target(s8, bit(cur));
                                if (drv.b.sq[s8] && pcol(drv.b.sq[s8]) == 0) step_piece_away(s8, bit(s8) | bit(nxt), bit(cur));
                            } else if (drv.b.sq[s8] && pcol(drv.b.sq[s8]) == 1 && ptyp(drv.b.sq[s8]) != 1) {
                                step_piece_away(s8, bit(nxt), bit(cur));
                            }
                        }
                    }
                    if (!step_piece_away(drv.b.king_sq[1], atk | bit(nxt), bit(cur) | (is_cap ? bit(nxt) : 0ULL))) {
                        fail_stage = 22; return false;
                    }
                }
                if (!ensure_r(0, bit(cur) | (is_cap ? bit(nxt) : 0ULL), is_cap ? 0ULL : bit(nxt))) { fail_stage = 22; return false; }
                if (!is_cap && drv.b.sq[nxt]) {
                    if (!step_piece_away(nxt, bit(nxt), bit(cur))) { fail_stage = 22; return false; }
                    if (!ensure_r(0, bit(cur), bit(nxt))) { fail_stage = 22; return false; }
                }
                if (!play_r({(uint8_t)cur, (uint8_t)nxt, pr})) { fail_stage = 22; return false; }
                cur = nxt;
            }
            sac_sq = cur;
        }
        // Step 2e: Capture ALL remaining unwanted Black officers!
        if (!clear_unwanted_officers(1)) { fail_stage = 25; return false; }

        // Step 3a: Destroy castling rights (move king off e1/e8, or if boxed, step adjacent/attacker pieces first!)
        auto destroy_cr = [&](int c) -> bool {
            int mask = c ? 12 : 3;
            if (!(drv.b.cr & mask)) return true;
            int ks = drv.b.king_sq[c];
            if (step_piece_away(ks, 0, 0) && !(drv.b.cr & mask)) return true;
            U nbrs = T.att[WK][ks];
            while (nbrs && (drv.b.cr & mask)) {
                int adj = pop_lsb(nbrs);
                if (drv.b.sq[adj] && ptyp(drv.b.sq[adj]) != 1) step_piece_away(adj, 0, 0);
                // Clear enemy attackers of adj!
                if (!drv.b.sq[adj] && drv.b.attacked_by(adj, 1 - c)) {
                    U en = drv.b.occ_c[1 - c];
                    while (en) {
                        int e = pop_lsb(en);
                        if ((T.att[drv.b.sq[e]][e] & bit(adj)) && !(T.lineTo[e][adj] & drv.b.occ_all)) step_piece_away(e, 0, 0);
                    }
                }
                if (step_piece_away(drv.b.king_sq[c], 0, 0) && !(drv.b.cr & mask)) return true;
            }
            // Fallback: if king truly sealed by pawns/bishops (only L non-mirrored with 7 kept pawns!), step both Rooks 1 square!
            int r_lo = c ? 56 : 0, r_hi = c ? 63 : 7;
            if (drv.b.cr & (c ? 4 : 1)) {
                if (drv.b.sq[r_lo + 1] && ptyp(drv.b.sq[r_lo + 1]) != 1) step_piece_away(r_lo + 1, 0, 0);
                step_piece_away(r_lo, 0, 0);
            }
            if (drv.b.cr & (c ? 8 : 2)) {
                if (drv.b.sq[r_hi - 1] && ptyp(drv.b.sq[r_hi - 1]) != 1) step_piece_away(r_hi - 1, 0, 0);
                step_piece_away(r_hi, 0, 0);
            }
            return !(drv.b.cr & mask);
        };
        if (!destroy_cr(0)) { fail_stage = 31; return false; }
        if (!destroy_cr(1)) { fail_stage = 32; return false; }

        // Step 3a.5: Move sac_W to center (ranks 4..5) and bK to UPPER board (ranks 6..8, near bk_t!)
        // BEFORE parking White's rank-1 sliders so bK is NEVER trapped behind a laser grid or on a1/a2!
        auto park_to_zone = [&](int s_find_role, int r_lo, int r_hi) {
            int cs = -1;
            for (int s = 0; s < 64; s++) if (role[s] == s_find_role) { cs = s; break; }
            if (cs < 0 || ((cs >> 3) >= r_lo && (cs >> 3) <= r_hi)) return;
            int path[64];
            for (int r = r_hi; r >= r_lo; r--) {
                for (int f = 0; f < 8; f++) {
                    int cand = r * 8 + f;
                    if (drv.b.sq[cand]) continue;
                    if (drv.find_piece_path(cs, cand, 0, false, path) >= 0) {
                        route_r(route_r, cs, cand, 0, false, false);
                        return;
                    }
                }
            }
            if (cs == 0 && drv.b.sq[1] && ptyp(drv.b.sq[1]) != 1) step_piece_away(1, bit(0), 0);
            if (cs == 7 && drv.b.sq[6] && ptyp(drv.b.sq[6]) != 1) step_piece_away(6, bit(7), 0);
            for (int cand = 16; cand < 48; cand++) {
                if (drv.b.sq[cand]) continue;
                if (drv.find_piece_path(cs, cand, 0, false, path) >= 0) {
                    route_r(route_r, cs, cand, 0, false, false);
                    return;
                }
            }
        };
        park_to_zone(100, 3, 4);
        // Move cap_t piece UP to rank 5..6 (near cap_t!) if cap_t == bk_t
        if (cap_t == bk_t) park_to_zone((int8_t)(bk_t + 1), 5, 6);

        // Step 3a.6: Evacuate ALL unparked (or doorway-blocking) back-rank non-Knight pieces out to ranks 3..5!
        // Order by INCREASING dist_from_gap so doorway pieces escape FIRST, opening the cave for inner pieces!
        for (int pass = 0; pass < 8; pass++) {
            bool moved_any = false;
            for (int c = 0; c < 2; c++) {
                int r_off = c ? 56 : 0;
                int max_unp_d = -1;
                for (int s = 0; s < 64; s++) {
                    if (role[s] > 0 && role[s] < 100) {
                        int tsq = role[s] - 1;
                        if (tsq != cap_t && tsq >= r_off && tsq < r_off + 8 && s != tsq) {
                            max_unp_d = max(max_unp_d, dist_from_gap(tsq, c));
                            if (s >= r_off && s < r_off + 8) max_unp_d = max(max_unp_d, dist_from_gap(s, c));
                        }
                    }
                }
                if (max_unp_d < 0) continue;
                int f_ord[8] = {0,1,2,3,4,5,6,7};
                sort(f_ord, f_ord + 8, [&](int a, int b) {
                    return dist_from_gap(r_off + a, c) < dist_from_gap(r_off + b, c);
                });
                for (int f : f_ord) {
                    int s = r_off + f;
                    if (!drv.b.sq[s] || pcol(drv.b.sq[s]) != c || ptyp(drv.b.sq[s]) == 1) continue;
                    if (role[s] <= 0 || role[s] >= 100) continue;
                    int tsq = role[s] - 1;
                    bool need_evac = (s != tsq) || (dist_from_gap(s, c) <= max_unp_d);
                    if (!need_evac) continue;
                    int path[64], park = -1;
                    for (int cand = 24; cand < 40; cand++) {
                        if (!drv.b.sq[cand] && drv.find_piece_path(s, cand, 0, false, path) >= 0) { park = cand; break; }
                    }
                    if (park < 0) {
                        for (int cand = 16; cand < 48; cand++) {
                            if (!drv.b.sq[cand] && drv.find_piece_path(s, cand, 0, false, path) >= 0) { park = cand; break; }
                        }
                    }
                    if (park >= 0 && route_r(route_r, s, park, 0, false, false)) moved_any = true;
                }
            }
            if (!moved_any) break;
        }

        // Step 3b: Park ALL kept pieces (role 1..64 except cap_t) in topological order:
        //   1. Black kept pieces FIRST (furthest from gap first, Knights last — including bK if cap_t != bk_t!),
        //   2. Route cap_t piece near cap_t BEFORE locking White's sliders (if cap_t == bk_t)!
        //   3. White kept non-Knight pieces (furthest from gap first),
        //   4. White kept Knights LAST!
        bool bk_parked_high = (cap_t != bk_t);
        for (int round = 0; round < 32; round++) {
            // Keep sac_W off ranks 1, 2, 7, 8 so it NEVER plugs a rank-2/7 pawn doorway!
            for (int s = 0; s < 64; s++) {
                if (role[s] == 100 && ((s >> 3) <= 1 || (s >> 3) >= 6)) {
                    park_to_zone(100, 3, 4);
                    break;
                }
            }
            U lock_done = 0;
            vector<pair<int, int>> todo;
            int black_todo = 0;
            for (int s = 0; s < 64; s++) {
                if (role[s] > 0 && role[s] < 100) {
                    int tsq = role[s] - 1;
                    if (tsq == cap_t) continue;
                    if (s == tsq) {
                        if (ptyp(drv.b.sq[s]) != 1) lock_done |= bit(s);
                    } else {
                        int pc = pcol(drv.b.sq[s]);
                        int pt = ptyp(drv.b.sq[s]);
                        if (pc == 1) black_todo++;
                        int dgap = dist_from_gap(tsq, pc);
                        int r_off = pc ? 56 : 0;
                        bool on_back = (s >= r_off && s < r_off + 8 && pt != 2);
                        int prio = (pc == 1 ? 0 : 20) + (pt == 2 ? 15 : (on_back ? 0 : 5) + (8 - min(8, dgap)));
                        todo.push_back({prio, s});
                    }
                }
            }
            // Once Black officers are parked, ALWAYS route bK right onto a neighbor of bk_t (or bk_t itself!)
            // BEFORE locking White's rank-1 sliders (so White's Queen/Rooks/Bishops can NEVER cut bK off from bk_t)!
            if (black_todo == 0 && !bk_parked_high) {
                bk_parked_high = true;
                int cbk = drv.b.king_sq[1];
                // Prefer side away from White's Queen file (f8/f7 for e8; c8/c7 for d8) so bK never blocks Qd1/Qe1!
                int pref_bk[6] = { bk_t == 59 ? 58 : 61, bk_t == 59 ? 50 : 53, bk_t == 59 ? 51 : 52, bk_t, bk_t == 59 ? 60 : 59, bk_t == 59 ? 52 : 51 };
                bool moved_bk = false;
                for (int cand : pref_bk) {
                    if (drv.b.sq[cand] && cand != cbk) continue;
                    if (cand == cbk) { moved_bk = true; break; }
                    if (route_r(route_r, cbk, cand, lock_done, false, false)) { moved_bk = true; break; }
                }
                if (!moved_bk) {
                    for (int ws = 0; ws < 8; ws++) {
                        if (drv.b.sq[ws] && pcol(drv.b.sq[ws]) == 0 && ptyp(drv.b.sq[ws]) >= 3 && ptyp(drv.b.sq[ws]) <= 5) {
                            step_piece_away(ws, 0, 0);
                        }
                    }
                    cbk = drv.b.king_sq[1];
                    for (int cand : pref_bk) {
                        if (drv.b.sq[cand] && cand != cbk) continue;
                        if (cand == cbk || route_r(route_r, cbk, cand, lock_done & ~0xFFULL, false, false)) { moved_bk = true; break; }
                    }
                }
                if (moved_bk) keep_bk_near = true;
            }
            if (todo.empty()) break;
            sort(todo.begin(), todo.end());
            bool any_progress = false;
            // Never re-park a back-rank piece `s` while another unparked non-Knight piece of the same color has LARGER dist_from_gap
            // (prevents Ke1/Ng1 from re-plugging the rank-1 corridor before Rh1/Ra1 reaches h1/a1!)
            for (auto &[pr, s] : todo) {
                if (!drv.b.sq[s] || role[s] <= 0 || role[s] >= 100) continue;
                int tsq = role[s] - 1;
                if (s == tsq) continue;
                int pc = pcol(drv.b.sq[s]);
                int r_off = pc ? 56 : 0;
                if (tsq >= r_off && tsq < r_off + 8) {
                    int ds = dist_from_gap(tsq, pc);
                    bool wait_for_deeper = false;
                    for (auto &[pr2, s2] : todo) {
                        if (s2 == s || !drv.b.sq[s2] || pcol(drv.b.sq[s2]) != pc || ptyp(drv.b.sq[s2]) == 2) continue;
                        int t2 = role[s2] - 1;
                        // Never wait for s2 if s is currently on the back rank and t2 lies directly on s's path (avoids mutual deadlock!)
                        bool s_blocks_s2 = (s >= r_off && s < r_off + 8 && (s == t2 || (T.lineTo[s][tsq] & bit(t2))));
                        if (!s_blocks_s2 && t2 >= r_off && t2 < r_off + 8 && dist_from_gap(t2, pc) > ds) { wait_for_deeper = true; break; }
                        // Wait if s2 is currently trapped on the back rank and tsq lies directly between s2 and t2!
                        if (s2 >= r_off && s2 < r_off + 8 && t2 >= r_off && t2 < r_off + 8 && (T.lineTo[s2][t2] & bit(tsq))) { wait_for_deeper = true; break; }
                    }
                    if (wait_for_deeper) continue;
                }
                if (drv.b.sq[tsq]) {
                    int occ_s = tsq, park = -1; int path[64];
                    for (int cand = 16; cand < 48; cand++) {
                        if (drv.b.sq[cand]) continue;
                        if (drv.find_piece_path(occ_s, cand, 0, false, path) >= 0) { park = cand; break; }
                    }
                    if (park >= 0 && route_r(route_r, occ_s, park, lock_done & ~bit(occ_s), false, false)) any_progress = true;
                    else if (step_piece_away(occ_s, bit(tsq), lock_done & ~bit(occ_s))) any_progress = true;
                }
                if (ptyp(drv.b.sq[s]) == 6 && drv.b.attacked_by(tsq, 1 - pc)) {
                    U en = drv.b.occ_c[1 - pc];
                    while (en) {
                        int e = pop_lsb(en);
                        if ((T.att[drv.b.sq[e]][e] & bit(tsq)) && !(T.lineTo[e][tsq] & drv.b.occ_all)) {
                            if (step_piece_away(e, 0, lock_done & ~bit(e))) { any_progress = true; break; }
                        }
                    }
                }
                // If placing piece `s` on `tsq` would check the opponent king, step the opponent king off the attack ray FIRST!
                if (drv.b.sq[s] && ptyp(drv.b.sq[s]) != 6) {
                    uint8_t ps = drv.b.sq[s];
                    int opp_k = drv.b.king_sq[1 - pc];
                    if ((T.att[ps][tsq] & bit(opp_k)) && !(T.lineTo[tsq][opp_k] & (drv.b.occ_all ^ bit(s)))) {
                        if (step_piece_away(opp_k, T.att[ps][tsq] | bit(tsq), lock_done & ~bit(opp_k))) any_progress = true;
                    }
                }
                if (!drv.b.sq[tsq] && drv.b.sq[s] && role[s] == tsq + 1) {
                    if (route_r(route_r, s, tsq, lock_done & ~bit(s), false, false)) {
                        any_progress = true;
                        break;
                    }
                    // Allow check en route (e.g. trapped na1 jumping via b3+ past Kb4!)
                    if (drv.b.sq[s] && role[s] == tsq + 1 && !drv.b.sq[tsq]) {
                        if (route_r(route_r, s, tsq, lock_done & ~bit(s), true, false)) {
                            any_progress = true;
                            break;
                        }
                    }
                    // If blocked by 3-fold repetition hash, nudge sac_W or bK once and retry!
                    if (wait_r(lock_done | bit(s), bit(tsq), false) && drv.b.sq[s] && role[s] == tsq + 1 && !drv.b.sq[tsq]) {
                        if (route_r(route_r, s, tsq, lock_done & ~bit(s), false, false)) {
                            any_progress = true;
                            break;
                        }
                    }
                }
            }
            if (!any_progress) {
                bool unstuck = false;
                // First: if any UNPARKED piece is sitting on its own back rank (e.g. Kd1/Qe1 swap deadlock!), evacuate the one closest to a gap out to ranks 3..5!
                for (int c = 0; c < 2 && !unstuck; c++) {
                    int r_off = c ? 56 : 0;
                    vector<pair<int, int>> on_br;
                    for (int f = 0; f < 8; f++) {
                        int s = r_off + f;
                        if (drv.b.sq[s] && pcol(drv.b.sq[s]) == c && ptyp(drv.b.sq[s]) != 1 && role[s] > 0 && role[s] < 100 && role[s] - 1 != s && role[s] - 1 != cap_t) {
                            on_br.push_back({dist_from_gap(s, c), s});
                        }
                    }
                    sort(on_br.begin(), on_br.end());
                    for (auto &[ds, s] : on_br) {
                        int path[64], park = -1;
                        for (int cand = 16; cand < 48; cand++) {
                            if (!drv.b.sq[cand] && drv.find_piece_path(s, cand, 0, false, path) >= 0) { park = cand; break; }
                        }
                        if (park >= 0 && route_r(route_r, s, park, 0, false, false)) { unstuck = true; break; }
                    }
                }
                for (int s = 0; s < 64 && !unstuck; s++) {
                    if (role[s] > 0 && role[s] < 100 && role[s] - 1 != s && (role[s] - 1) != cap_t) {
                        int tsq = role[s] - 1;
                        int pc = pcol(drv.b.sq[s]);
                        int r_off = (tsq >= 56) ? 56 : 0;
                        int d_tsq = dist_from_gap(tsq, pc);
                        // Evacuate pieces strictly between s and tsq on the back rank FIRST, then adjacent blockers, then smaller/equal dist_from_gap!
                        vector<pair<int, int>> blk;
                        for (int f = 0; f < 8; f++) {
                            int q = r_off + f;
                            if (q != s && drv.b.sq[q] && ptyp(drv.b.sq[q]) != 1 && (lock_done & bit(q))) {
                                int dq = dist_from_gap(q, pc);
                                bool on_ray = (s >= r_off && s < r_off + 8 && (T.lineTo[s][tsq] & bit(q)));
                                bool adj_s = (s >= r_off && s < r_off + 8 && abs(q - s) == 1);
                                blk.push_back({(on_ray ? -20 : (adj_s ? -10 : (dq <= d_tsq ? 0 : 10))) + dq, q});
                            }
                        }
                        sort(blk.begin(), blk.end());
                        for (auto &[sc_q, q] : blk) {
                            int path[64], park = -1;
                            for (int cand = 16; cand < 48; cand++) {
                                if (!drv.b.sq[cand] && drv.find_piece_path(q, cand, 0, false, path) >= 0) { park = cand; break; }
                            }
                            if (park >= 0 && route_r(route_r, q, park, 0, false, false)) { unstuck = true; break; }
                            else if (step_piece_away(q, bit(tsq), 0)) { unstuck = true; break; }
                        }
                        // Also if `s` is a King cut off by a locked enemy slider (e.g. qe8 laser-beaming the e-file!), step that enemy slider aside!
                        if (!unstuck && ptyp(drv.b.sq[s]) == 6) {
                            U en = drv.b.occ_c[1 - pc] & lock_done;
                            while (en && !unstuck) {
                                int e = pop_lsb(en);
                                int ept = ptyp(drv.b.sq[e]);
                                if (ept >= 3 && ept <= 5) {
                                    if (step_piece_away(e, 0, 0)) unstuck = true;
                                }
                            }
                        }
                    }
                }
                if (!unstuck) break;
            }
        }

        U lock_final = 0;
        int cap_cur_sq = -1;
        for (int s = 0; s < 64; s++) {
            if (role[s] > 0 && role[s] < 100) {
                int tsq = role[s] - 1;
                if (tsq == cap_t) {
                    cap_cur_sq = s;
                } else {
                    if (s != tsq) { fail_stage = 33; return false; }
                    lock_final |= bit(s);
                }
            }
        }
        if (cap_cur_sq < 0) { fail_stage = 33; return false; }

        // Step 4: EXACT 8,192-state shortest-path BFS over (sac_sq, cap_sq, stm) with all other pieces frozen!
        // Generalized to ANY kept Black capturer piece `cap_sq` (`bK` on `bk_t`, OR `qd8/bf8/bc8/nb8/ng8/ra8/rh8` on its target square!)
        auto run_bfs_step4_for = [&](int cap_sq_cur, int cap_tgt) -> bool {
            int cs = -1;
            for (int s = 0; s < 64; s++) if (role[s] == 100) { cs = s; break; }
            if (cs < 0 || cap_sq_cur < 0) return false;
            uint8_t sac_p = drv.b.sq[cs];
            uint8_t cap_p = drv.b.sq[cap_sq_cur];
            if (!sac_p || !cap_p || pcol(cap_p) != 1 || ptyp(cap_p) == 1) return false;

            Board stat_b = drv.b;
            stat_b.remove(cs);
            stat_b.remove(cap_sq_cur);

            auto id_of = [](int sq_s, int sq_c, int st) -> int { return ((sq_s << 6) | sq_c) * 2 + st; };
            static constexpr int NST = 64 * 64 * 2;
            vector<int> par(NST, -1);
            vector<Move> pmove(NST);
            vector<int> q;
            q.reserve(1024);

            int start_id = id_of(cs, cap_sq_cur, drv.b.stm);
            par[start_id] = start_id;
            q.push_back(start_id);

            auto make_state_board = [&](int sq_s, int sq_c, int st) {
                Board b = stat_b;
                b.put(sq_s, sac_p);
                b.put(sq_c, cap_p);
                b.stm = st;
                return b;
            };

            int goal_id = -1;
            Move fin1{0,0,0}, fin2{0,0,0};

            for (size_t qh = 0; qh < q.size(); qh++) {
                int cid = q[qh];
                int st = cid & 1;
                int tmp = cid >> 1;
                int sq_c = tmp & 63;
                int sq_s = tmp >> 6;

                if (st == 0 && sq_c != cap_tgt && (T.att[cap_p][sq_c] & bit(cap_tgt)) && (T.att[sac_p][sq_s] & bit(cap_tgt))) {
                    Board b = make_state_board(sq_s, sq_c, 0);
                    if (!(T.lineTo[sq_s][cap_tgt] & b.occ_all) && !(T.lineTo[sq_c][cap_tgt] & (b.occ_all ^ bit(sq_s)))) {
                        Move m1{(uint8_t)sq_s, (uint8_t)cap_tgt, 0};
                        Move m2{(uint8_t)sq_c, (uint8_t)cap_tgt, 0};
                        if (b.try_move(m1, false) && b.try_move(m2, false)) {
                            goal_id = cid; fin1 = m1; fin2 = m2; break;
                        }
                    }
                }

                Board cur_b = make_state_board(sq_s, sq_c, st);
                if (st == 0) {
                    U dests = T.att[sac_p][sq_s] & ~cur_b.occ_all;
                    while (dests) {
                        int ns = pop_lsb(dests);
                        if (T.lineTo[sq_s][ns] & cur_b.occ_all) continue;
                        int nid = id_of(ns, sq_c, 1);
                        if (par[nid] != -1) continue;
                        Board nx = cur_b;
                        Move m{(uint8_t)sq_s, (uint8_t)ns, 0};
                        if (!nx.try_move(m, false)) continue;
                        par[nid] = cid; pmove[nid] = m; q.push_back(nid);
                    }
                } else {
                    U dests = T.att[cap_p][sq_c] & ~cur_b.occ_all;
                    while (dests) {
                        int nc = pop_lsb(dests);
                        if (T.lineTo[sq_c][nc] & cur_b.occ_all) continue;
                        int nid = id_of(sq_s, nc, 0);
                        if (par[nid] != -1) continue;
                        Board nx = cur_b;
                        Move m{(uint8_t)sq_c, (uint8_t)nc, 0};
                        if (!nx.try_move(m, false) || nx.in_check(0)) continue;
                        par[nid] = cid; pmove[nid] = m; q.push_back(nid);
                    }
                }
            }
            if (goal_id < 0) return false;

            vector<Move> cand_mv(drv.moves, drv.moves + drv.n_moves);
            vector<Move> tail;
            for (int cur = goal_id; cur != start_id; cur = par[cur]) tail.push_back(pmove[cur]);
            reverse(tail.begin(), tail.end());
            tail.push_back(fin1);
            tail.push_back(fin2);
            for (Move m : tail) cand_mv.push_back(m);
            if (!verify_base_prefix(cand_mv, tgt, 0)) return false;
            out_moves = std::move(cand_mv);
            return true;
        };

        auto run_bfs_step4 = [&]() -> bool {
            if (run_bfs_step4_for(cap_cur_sq, cap_t)) return true;
            // Fallback: park cap_cur_sq onto cap_t, then try EVERY OTHER kept Black piece (bK or officer) as the final capturer!
            Driver d_bak = drv;
            int8_t r_bak[64]; memcpy(r_bak, role, 64);
            bool c_ok = (cap_cur_sq == cap_t);
            if (!c_ok) c_ok = route_r(route_r, cap_cur_sq, cap_t, lock_final, false, false);
            if (c_ok && drv.b.sq[cap_t] && role[cap_t] == cap_t + 1) {
                for (int s = 56; s < 64; s++) {
                    if (s == cap_t || !drv.b.sq[s] || pcol(drv.b.sq[s]) != 1 || ptyp(drv.b.sq[s]) == 1) continue;
                    if (role[s] != s + 1) continue;
                    if (run_bfs_step4_for(s, s)) return true;
                }
            }
            drv = d_bak;
            memcpy(role, r_bak, 64);
            return false;
        };

        if (run_bfs_step4()) return true;

        // If bipartite parity blocked, flip parity with ANY kept piece (wK or kept Q/R) triangle!
        for (int s = 0; s < 64; s++) {
            if (!(lock_final & bit(s))) continue;
            uint8_t p = drv.b.sq[s];
            int pt = ptyp(p);
            if (pt == 1 || pt == 2 || pt == 3) continue;
            int pc = pcol(p);
            U d1 = T.att[p][s] & ~drv.b.occ_all;
            while (d1) {
                int s1 = pop_lsb(d1);
                if (T.lineTo[s][s1] & drv.b.occ_all) continue;
                U d2 = T.att[p][s1] & d1 & ~bit(s1);
                while (d2) {
                    int s2 = pop_lsb(d2);
                    if ((T.lineTo[s1][s2] | T.lineTo[s2][s]) & (drv.b.occ_all ^ bit(s))) continue;
                    Driver d_bak = drv;
                    int8_t r_bak[64]; memcpy(r_bak, role, 64);
                    bool ok = true;
                    if (drv.b.stm != pc) ok = wait_r(lock_final, bit(s1) | bit(s2), false);
                    if (ok) ok = play_r({(uint8_t)s, (uint8_t)s1, 0}) && !drv.b.in_check(1 - pc);
                    if (ok) ok = wait_r(lock_final | bit(s1), bit(s2) | bit(s), false);
                    if (ok) ok = play_r({(uint8_t)s1, (uint8_t)s2, 0}) && !drv.b.in_check(1 - pc);
                    if (ok) ok = wait_r(lock_final | bit(s2), bit(s), false);
                    if (ok) ok = play_r({(uint8_t)s2, (uint8_t)s, 0}) && !drv.b.in_check(1 - pc);
                    if (ok && run_bfs_step4()) return true;
                    drv = d_bak;
                    memcpy(role, r_bak, 64);
                }
            }
        }

        fail_stage = 49;
        return false;
    }
};

int main(int argc, char **argv) {
    string in_file = (argc > 1) ? argv[1] : "bases_4p.txt";
    string out_file = (argc > 2) ? argv[2] : "base_games_4p.txt";
    vector<uint64_t> codes;
    {
        ifstream f(in_file);
        uint64_t c; int a1, a2, a3, a4, a5, a6;
        while (f >> c >> a1 >> a2 >> a3 >> a4 >> a5 >> a6) codes.push_back(c);
    }
    cout << "Building & verifying standard-start -> BASE AND mirror(BASE) for " << codes.size()
         << " BaseSpecs (threads=" << omp_get_max_threads() << ")...\n";

    double t0 = omp_get_wtime();
    uint64_t ok_L = 0, ok_R = 0, fail_L = 0, fail_R = 0;
    vector<string> out_lines(codes.size() * 2);
    vector<string> fails;

    #pragma omp parallel for schedule(dynamic, 8)
    for (size_t i = 0; i < codes.size(); i++) {
        BaseSpec bs = BaseSpec::from_code(codes[i]);
        for (int mir = 0; mir < 2; mir++) {
            vector<Move> mv;
            bool ok = false;
            int last_st = 0;
            for (int att = 0; att < 28 && !ok; att++) {
                BaseBuilder bb;
                ok = bb.build(bs, mir != 0, mv, att);
                last_st = bb.fail_stage;
            }
            if (ok) {
                string uci;
                for (size_t k = 0; k < mv.size(); k++) { if (k) uci += ' '; uci += mv[k].uci(); }
                out_lines[i * 2 + mir] = to_string(codes[i]) + " " + to_string(mir) + " " + uci;
                #pragma omp atomic
                (mir ? ok_R : ok_L)++;
            } else {
                #pragma omp atomic
                (mir ? fail_R : fail_L)++;
                #pragma omp critical
                if (fails.size() < 20) {
                    fails.push_back("st=" + to_string(last_st) + " code=" + to_string(codes[i]) + " mir=" + to_string(mir) + " tgt=" + make_target_base(bs, mir != 0).fen());
                }
            }
        }
    }
    double t1 = omp_get_wtime();
    cout << "Done in " << fixed << setprecision(2) << (t1 - t0) << "s: "
         << "L=" << ok_L << "/" << codes.size() << " (fail=" << fail_L << "), "
         << "R=" << ok_R << "/" << codes.size() << " (fail=" << fail_R << ")\n";
    for (auto &s : fails) cout << "  FAIL: " << s << "\n";

    ofstream of(out_file);
    for (auto &ln : out_lines) if (!ln.empty()) of << ln << "\n";
    return (fail_L + fail_R) ? 1 : 0;
}
