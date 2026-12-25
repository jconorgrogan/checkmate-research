// SA-62 Cold Adversarial Red-Team Probe for `Rook falls after C` (`audit_rook_after_c.cpp`)
// Tests:
//  1. Fix BUG R-A: `stage_b4` line 218 allowed BOTH d4 and e4 regardless of J (e4 does NOT jump to b5 for J=0,
//     d4 does NOT jump to g5 for J=1!). Re-runs exact BFS with `stage_b4 = (J == 0) ? bit(27) : bit(28)`.
//  2. Inspects ALL unreached states (esp. the 380 with `prev_has_quiet == true`) and checks whether ANY
//     edge (quiet or pawn push) crosses between reached and unreached!
//  3. Clean-room `clean_chess.hpp` verification of EVERY Bullet 1-4 seed move sequence on random sample +
//     full mobility verification (confirming kings, queens, bishops, trapped C-knight, C-rook truly have 0 quiet moves)!
#ifdef NDEBUG
#error Assertions must stay enabled!
#endif
#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <bits/stdc++.h>
using namespace std;
using namespace clean_chess;
using B = uint64_t;
inline B bit(int s) { return 1ULL << s; }
inline int pop(B &x) { int i = __builtin_ctzll(x); x &= x - 1; return i; }

int H[4] = {56, 63, 0, 7};
int MULT[4] = {1, 5, 25, 125};
B jump[64];

inline int dig(int r, int j) { return r / MULT[j] % 5; }
inline int rook_sq_of(int j, int v) {
    return H[j] ^ (v == 4 ? 8 : (v == 1 || v == 3) ? 1 : 0);
}

struct WingCfg {
    int raw = -1, mask = 0;
    B occ_fixed = 0, room = 0, safe[2] = {0, 0}, land = 0;
    struct Edge { int to; int block_sq; bool is_pawn; };
    vector<Edge> edges[2];
};

Position build_pos(int J, int j_miss, int z, int raw, int t, int x, int y) {
    int C = H[J], X = C ^ 8, Y = C ^ 17;
    Position p = Position::empty();
    p.put_piece(E1, WHITE, KING); p.put_piece(D1, WHITE, QUEEN);
    p.put_piece(C1, WHITE, BISHOP); p.put_piece(F1, WHITE, BISHOP);
    p.put_piece(E8, BLACK, KING); p.put_piece(D8, BLACK, QUEEN);
    p.put_piece(C8, BLACK, BISHOP); p.put_piece(F8, BLACK, BISHOP);
    p.put_piece(C, z ? WHITE : BLACK, KNIGHT);
    for (int f = 0; f < 8; f++) {
        p.put_piece(8 + f, WHITE, PAWN);
        p.put_piece(48 + f, BLACK, PAWN);
    }
    p.remove_piece(X);
    p.put_piece(Y, BLACK, PAWN);
    for (int j = 0; j < 4; j++) {
        int d = dig(raw, j), h = H[j];
        Color col = (j < 2) ? BLACK : WHITE;
        if (j == J) {
            if (j_miss != J) p.put_piece(h ^ 1, BLACK, ROOK);
            continue;
        }
        if (d >= 2) { p.remove_piece(h ^ 8); p.put_piece(h ^ 16, col, PAWN); }
        if (j == j_miss) continue;
        p.put_piece(rook_sq_of(j, d), col, ROOK);
    }
    p.put_piece(x, BLACK, KNIGHT);
    p.put_piece(y, z ? BLACK : WHITE, KNIGHT);
    p.turn = (t == 0) ? BLACK : WHITE;
    p.castling = CR_NONE;
    return p;
}

int main() {
    for (int i = 0; i < 64; i++)
        for (int j = 0; j < 64; j++)
            if (abs(i / 8 - j / 8) * abs(i % 8 - j % 8) == 2) jump[i] |= bit(j);

    int global_max_clk = 0;
    long long tot_seeds_fixed = 0, tot_unr_entry_fixed = 0, tot_cross_edges = 0;
    long long tot_reached = 0, tot_clean_checked = 0;
    mt19937 rng(12345);

    cout << "=== PROBE: Rook falls after C with FIXED stage_b4 + cross-edge & clean_chess.hpp audit ===\n";
    for (int J : {0, 1}) {
        int C = H[J], X = C ^ 8, Y = C ^ 17, Z = C ^ 25;
        B stage_b1 = (J == 0) ? (bit(24) | bit(26) | bit(35)) : (bit(31) | bit(29) | bit(36));
        B stage_b4 = (J == 0) ? bit(27) : bit(28); // FIXED: ONLY d4 for J=0 (b5), ONLY e4 for J=1 (g5)!
        assert((jump[Z] & stage_b4) == stage_b4);
        assert((jump[Y] & stage_b1) == stage_b1);

        for (int j_miss = 0; j_miss < 4; j_miss++) {
            for (int z : {0, 1}) {
                if (z == 1 && j_miss < 2) continue;
                int vic_col = j_miss / 2, cap_col = 1 - vic_col;

                int idx[625]; fill(idx, idx + 625, -1);
                vector<WingCfg> W;
                for (int r = 0; r < 625; r++) {
                    bool ok = true;
                    for (int j = 0; j < 4; j++) {
                        int d = dig(r, j);
                        if (j == J) { if (j_miss == J ? (d != 0) : (d != 3)) ok = false; }
                        else if (j == j_miss) { if (d != 0 && d != 2) ok = false; }
                    }
                    if (ok) { idx[r] = (int)W.size(); WingCfg cfg; cfg.raw = r; W.push_back(cfg); }
                }
                int M = (int)W.size();
                B base_fixed = bit(4) | bit(3) | bit(2) | bit(5) | bit(60) | bit(59) | bit(58) | bit(61) | bit(C);
                B base_pawns = (0x00FF00000000FF00ULL ^ bit(X)) | bit(Y);

                for (int m = 0; m < M; m++) {
                    auto &o = W[m]; int r = o.raw; B fixed = base_fixed, pawns = base_pawns; o.mask = 0;
                    for (int j = 0; j < 4; j++) {
                        int d = dig(r, j), h = H[j], p_home = h ^ 8, p_push = h ^ 16, col = j / 2;
                        if (j == J) { if (j_miss != J) fixed |= bit(h ^ 1); else o.land = bit(h ^ 1); continue; }
                        if (d >= 2) { pawns ^= bit(p_home); pawns |= bit(p_push); o.mask |= (1 << j); }
                        else { int nr = r + 2 * MULT[j]; o.edges[col].push_back({idx[nr], p_push, true}); }
                        if (j == j_miss) { o.land = bit(h) | bit(h ^ 1) | (d >= 2 ? bit(p_home) : 0ULL); continue; }
                        int rsq = rook_sq_of(j, d); fixed |= bit(rsq);
                        auto add_rm = [&](int nd) { o.edges[col].push_back({idx[r + (nd - d) * MULT[j]], rook_sq_of(j, nd), false}); };
                        if (d == 0 || d == 2) add_rm(d + 1);
                        if (d == 1 || d == 3) add_rm(d - 1);
                        if (d == 2) add_rm(4);
                        if (d == 4) add_rm(2);
                    }
                    o.occ_fixed = fixed | pawns; o.room = ~o.occ_fixed;
                    o.safe[0] = o.room & ~jump[4]; o.safe[1] = o.room & ~jump[60];
                }

                const size_t V = 2ULL * 64 * 64;
                auto enc = [&](int m, int t, int x, int y) -> size_t {
                    if (z == 1 && x > y) swap(x, y);
                    return ((size_t)m * 2 + t) * 4096 + x * 64 + y;
                };
                vector<uint8_t> dist((size_t)M * V, 255);
                auto has_free_rook_alt = [&](const WingCfg &o, int r_col, B forbid_sqs) -> bool {
                    int r = o.raw;
                    for (int j = 2 * r_col; j < 2 * r_col + 2; j++) {
                        if (j == J || j == j_miss) continue;
                        int d = dig(r, j);
                        int alt_d = (d == 0 ? 1 : d == 1 ? 0 : d == 2 ? 3 : d == 3 ? 2 : 2);
                        int alt_sq = (d == 4) ? H[j] : rook_sq_of(j, alt_d);
                        if ((o.room & bit(alt_sq)) && !(forbid_sqs & bit(alt_sq))) return true;
                    }
                    return false;
                };

                long long seeds = 0, legal_entries = 0, b4_seeds = 0;
                for (int m = 0; m < M; m++) {
                    auto &o = W[m];
                    B x_set = o.safe[0], y_set = (z == 0) ? o.safe[1] : o.safe[0];
                    for (B xs = x_set; xs; ) {
                        int x = pop(xs);
                        for (B ys = y_set; ys; ) {
                            int y = pop(ys);
                            if (x == y || (z == 1 && x > y)) continue;
                            int cands[2][2]; int nc = 0;
                            if (cap_col == 0) {
                                if (o.land & bit(x)) { cands[nc][0] = x; cands[nc][1] = y; nc++; }
                                if (z == 1 && (o.land & bit(y))) { cands[nc][0] = y; cands[nc][1] = x; nc++; }
                            } else {
                                if (o.land & bit(y)) { cands[nc][0] = y; cands[nc][1] = x; nc++; }
                            }
                            int best = 255; bool used_b4 = false;
                            for (int ci = 0; ci < nc; ci++) {
                                int cap_sq = cands[ci][0], oth_sq = cands[ci][1];
                                int oth_col = (z == 1) ? 0 : (1 - cap_col);
                                B origs = jump[cap_sq] & o.safe[cap_col] & ~bit(oth_sq) & ~bit(X) & ~bit(Y);
                                while (origs) {
                                    int orig = pop(origs);
                                    B occ_pre = bit(cap_sq) | bit(oth_sq) | bit(orig);
                                    if (oth_sq != X && cap_sq != X) {
                                        if (cap_col == 0) { if (stage_b1 & o.safe[1] & ~occ_pre) best = min(best, 0); }
                                        else { if (has_free_rook_alt(o, 1, occ_pre)) best = min(best, 1); }
                                    } else if (oth_sq == X && oth_col == 0) {
                                        if ((o.safe[0] & bit(Z)) && !(occ_pre & bit(Z)) && has_free_rook_alt(o, 1, occ_pre | bit(Z)))
                                            best = min(best, cap_col == 0 ? 2 : 3);
                                    } else if (oth_sq == X && oth_col == 1) {
                                        if ((o.safe[1] & bit(Z)) && !(occ_pre & bit(Z))) {
                                            B s4 = stage_b4 & o.safe[1] & ~(occ_pre | bit(Z));
                                            while (s4) {
                                                int st = pop(s4);
                                                if (has_free_rook_alt(o, 0, occ_pre | bit(Z) | bit(st))) { best = min(best, 2); used_b4 = true; break; }
                                            }
                                        }
                                    }
                                }
                            }
                            bool is_le = false;
                            for (int ci = 0; ci < nc; ci++) if (jump[cands[ci][0]] & o.safe[cap_col] & ~bit(cands[ci][1])) is_le = true;
                            if (is_le) legal_entries++;
                            if (best < 255) {
                                size_t k = enc(m, vic_col, x, y);
                                if (dist[k] == 255) seeds++;
                                dist[k] = min(dist[k], (uint8_t)best);
                                if (used_b4) b4_seeds++;
                            }
                        }
                    }
                }

                long long reached = 0; int max_clk = 0;
                for (int mask = 0; mask < 16; mask++) {
                    vector<vector<size_t>> buckets(128); int cur = 128;
                    for (int m = 0; m < M; m++) if (W[m].mask == mask) {
                        size_t base = (size_t)m * V;
                        for (size_t j = 0; j < V; j++) if (dist[base + j] != 255) { buckets[dist[base + j]].push_back(base + j); cur = min(cur, (int)dist[base + j]); }
                    }
                    for (; cur < 128; cur++) {
                        for (size_t qi = 0; qi < buckets[cur].size(); qi++) {
                            size_t p = buckets[cur][qi];
                            if (dist[p] != cur) continue;
                            reached++; max_clk = max(max_clk, cur);
                            int y = (int)(p & 63), x = (int)((p >> 6) & 63), t = (int)((p >> 12) & 1), m = (int)(p >> 13);
                            auto &o = W[m]; B occ = bit(x) | bit(y);
                            auto relax = [&](size_t nk, int nd, bool sm) {
                                if (nd < dist[nk]) { dist[nk] = (uint8_t)nd; if (sm) buckets[nd].push_back(nk); }
                            };
                            if (z == 0) {
                                if (t == 0) { B ds = jump[x] & o.safe[0] & ~occ; while (ds) relax(enc(m, 1, pop(ds), y), cur + 1, true); }
                                else { B ds = jump[y] & o.safe[1] & ~occ; while (ds) relax(enc(m, 0, x, pop(ds)), cur + 1, true); }
                            } else if (t == 0) {
                                B dx = jump[x] & o.safe[0] & ~occ; while (dx) relax(enc(m, 1, pop(dx), y), cur + 1, true);
                                B dy = jump[y] & o.safe[0] & ~occ; while (dy) relax(enc(m, 1, x, pop(dy)), cur + 1, true);
                            }
                            for (const auto &e : o.edges[t]) {
                                if (occ & bit(e.block_sq)) continue;
                                relax(enc(e.to, 1 - t, x, y), e.is_pawn ? 0 : (cur + 1), !e.is_pawn);
                            }
                        }
                        buckets[cur].clear();
                    }
                }

                // Check: ZERO legal entries unreached, ZERO edges from reached -> unreached, AND spot-check 500 states in clean_chess.hpp!
                long long unr_le = 0, cross = 0;
                vector<array<int,4>> sample_states;
                for (int m = 0; m < M; m++) {
                    auto &o = W[m];
                    B x_set = o.safe[0], y_set = (z == 0) ? o.safe[1] : o.safe[0];
                    for (B xs = x_set; xs; ) {
                        int x = pop(xs);
                        for (B ys = y_set; ys; ) {
                            int y = pop(ys);
                            if (x == y || (z == 1 && x > y)) continue;
                            for (int t : {0, 1}) {
                                size_t k = enc(m, t, x, y);
                                if (dist[k] != 255) {
                                    if (rng() % 500 == 0) sample_states.push_back({m, t, x, y});
                                    // Verify ALL quiet/edge neighbors are reached!
                                    B occ = bit(x) | bit(y);
                                    if (z == 0) {
                                        if (t == 0) { B ds = jump[x] & o.safe[0] & ~occ; while (ds) if (dist[enc(m, 1, pop(ds), y)] == 255) cross++; }
                                        else { B ds = jump[y] & o.safe[1] & ~occ; while (ds) if (dist[enc(m, 0, x, pop(ds))] == 255) cross++; }
                                    } else if (t == 0) {
                                        B dx = jump[x] & o.safe[0] & ~occ; while (dx) if (dist[enc(m, 1, pop(dx), y)] == 255) cross++;
                                        B dy = jump[y] & o.safe[0] & ~occ; while (dy) if (dist[enc(m, 1, x, pop(dy))] == 255) cross++;
                                    }
                                    for (const auto &e : o.edges[t]) if (!(occ & bit(e.block_sq)) && dist[enc(e.to, 1 - t, x, y)] == 255) cross++;
                                } else if (t == vic_col) {
                                    bool is_le = false;
                                    if (cap_col == 0) {
                                        if ((o.land & bit(x)) && (jump[x] & o.safe[0] & ~bit(y))) is_le = true;
                                        if (z == 1 && (o.land & bit(y)) && (jump[y] & o.safe[0] & ~bit(x))) is_le = true;
                                    } else {
                                        if ((o.land & bit(y)) && (jump[y] & o.safe[1] & ~bit(x))) is_le = true;
                                    }
                                    if (is_le) unr_le++;
                                }
                            }
                        }
                    }
                }
                // Verify sample_states in clean_chess.hpp: ZERO unexpected quiet non-pawn moves & ZERO quiet check escapes!
                for (auto &st : sample_states) {
                    Position p = build_pos(J, j_miss, z, W[st[0]].raw, st[1], st[2], st[3]);
                    assert(!p.in_check(WHITE) && !p.in_check(BLACK));
                    assert(p.piece_count() == 30);
                    auto lm = p.legal_moves();
                    for (Move mv : lm) {
                        if (p.is_capture(mv) || p.piece_type_at(mv.from) == PAWN) continue;
                        PieceType pt = p.piece_type_at(mv.from);
                        assert(pt == KNIGHT || pt == ROOK);
                        assert(mv.from != C); // trapped knight on C cannot move quietly!
                        if (j_miss != J) assert(mv.from != (C ^ 1)); // trapped C-rook cannot move quietly!
                        // Check if quiet check has ANY quiet escape!
                        Position np = p.push(mv);
                        if (np.in_check()) {
                            for (Move em : np.legal_moves()) {
                                assert(np.is_capture(em) || np.piece_type_at(em.from) == PAWN);
                            }
                        }
                    }
                    tot_clean_checked++;
                }
                tot_seeds_fixed += seeds; tot_unr_entry_fixed += unr_le; tot_cross_edges += cross;
                tot_reached += reached; global_max_clk = max(global_max_clk, max_clk);
                cout << "  J=" << J << " j_miss=" << j_miss << " z=" << z
                     << " | fixed_seeds=" << seeds << "/" << legal_entries << " (b4=" << b4_seeds
                     << ") unr_entry=" << unr_le << " cross=" << cross << " reached=" << reached << " MAX_CLK=" << max_clk << "\n";
            }
        }
    }
    cout << "SUMMARY FIXED stage_b4: tot_seeds=" << tot_seeds_fixed << " unr_entry=" << tot_unr_entry_fixed
         << " cross=" << tot_cross_edges << " reached=" << tot_reached << " GLOBAL_MAX_CLK=" << global_max_clk
         << " clean_chess_checked=" << tot_clean_checked << "\n";
    return 0;
}
