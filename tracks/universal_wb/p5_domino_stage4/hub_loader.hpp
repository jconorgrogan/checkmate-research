// Shared Clean-Room Hub Loader & Universal Constructive Seeder (`clean_chess.hpp`, -UNDEBUG)
// Fixes:
//   - Step 0: Evacuates ALL home knights (b1,g1,b8,g8) to central squares BEFORE any pawn pushes/rook moves
//     so pawns like a2-a3/f2-f3/h2-h3/a7-a6/f7-f6/h7-h6 NEVER entomb a knight on rank 1/8!
//   - Strict `pre_ct <-> alt_ct` 2-square shuttle while routing final survivors, guaranteeing exact parity alignment!
//   - Universal 4-ply interleaved opposite-color capture finale for 0-free-knight and 3-cap targets!
#ifdef NDEBUG
#error Assertions required
#endif

#pragma once
#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <bits/stdc++.h>

namespace stage4 {

using namespace std;
using namespace clean_chess;

struct HubEntry {
    string name;
    Color end_turn;
    uint8_t req_cr;
    string bfen;
    vector<string> w_ucis;
    vector<string> b_ucis;
    Position pos;
};

struct HubLibrary {
    unordered_map<string, HubEntry> entries;

    static vector<string> split_ws(const string& s) {
        vector<string> out;
        istringstream is(s);
        string tok;
        while (is >> tok) out.push_back(tok);
        return out;
    }

    static Position replay_startpos(Color starter, const vector<string>& ucis) {
        Position p = Position::startpos();
        p.turn = starter;
        for (const string& u : ucis) {
            Move m = Move::from_uci(u);
            assert(p.is_legal(m));
            p = p.push(m);
            assert(p.halfmove_clock < 150);
        }
        return p;
    }

    static string board_fen_only(const Position& p) {
        string f = p.fen();
        return f.substr(0, f.find(' '));
    }

    void load_and_verify(const string& path) {
        ifstream in(path);
        assert(in && "Cannot open hubs_stage4.txt");
        string line;
        int cnt = 0;
        while (getline(in, line)) {
            if (line.empty()) continue;
            vector<string> parts;
            size_t i = 0;
            while (true) {
                size_t j = line.find('|', i);
                if (j == string::npos) { parts.push_back(line.substr(i)); break; }
                parts.push_back(line.substr(i, j - i));
                i = j + 1;
            }
            assert(parts.size() == 6);
            HubEntry e;
            e.name = parts[0];
            assert(parts[1] == "w" || parts[1] == "b");
            e.end_turn = (parts[1] == "w") ? WHITE : BLACK;
            e.req_cr = (uint8_t)stoi(parts[2]);
            e.bfen = parts[3];
            e.w_ucis = split_ws(parts[4]);
            e.b_ucis = split_ws(parts[5]);

            Position pw = replay_startpos(WHITE, e.w_ucis);
            Position pb = replay_startpos(BLACK, e.b_ucis);
            assert(board_fen_only(pw) == e.bfen);
            assert(board_fen_only(pb) == e.bfen);
            assert(pw.turn == e.end_turn && pb.turn == e.end_turn);
            assert((pw.castling & e.req_cr) == e.req_cr);
            assert((pb.castling & e.req_cr) == e.req_cr);
            assert(!pw.has_legal_en_passant() && !pb.has_legal_en_passant());
            e.pos = pw;
            e.pos.castling = (pw.castling & pb.castling);
            assert((e.pos.castling & e.req_cr) == e.req_cr);
            entries[e.name + "|" + parts[1]] = std::move(e);
            cnt++;
        }
        assert(cnt == 180);
    }

    const HubEntry& get(const string& name, Color et) const {
        string k = name + "|" + (et == WHITE ? "w" : "b");
        auto it = entries.find(k);
        assert(it != entries.end() && "Missing hub entry");
        return it->second;
    }

    bool has(const string& name, Color et) const {
        string k = name + "|" + (et == WHITE ? "w" : "b");
        return entries.find(k) != entries.end();
    }
};

inline vector<int> knight_path(uint64_t occ, uint64_t forb, int src, int dst) {
    if (src == dst) return {src};
    int par[64];
    memset(par, -1, sizeof(par));
    int q[64], qh = 0, qt = 0;
    q[qt++] = src;
    par[src] = src;
    while (qh < qt) {
        int u = q[qh++];
        uint64_t atk = knight_attacks(u);
        while (atk) {
            int v = std::countr_zero(atk); atk &= atk - 1;
            if (par[v] != -1) continue;
            if (v != dst && ((occ | forb) & (1ULL << v))) continue;
            par[v] = u;
            if (v == dst) {
                vector<int> path;
                for (int x = dst; x != src; x = par[x]) path.push_back(x);
                path.push_back(src);
                reverse(path.begin(), path.end());
                return path;
            }
            q[qt++] = v;
        }
    }
    return {};
}

// Elementary 100% sound retrograde-impossibility check (covers ALL legal FIDE moves incl. captures, EP, castling, promotions):
// Returns true ONLY IF NO piece of `last_mover = 1 - T.turn` on board `T` has ANY empty origin square `u`
// from which a legal move could have reached its current square while preserving `req` castling rights.
// If true, T has 0 legal predecessors in the entire chess move graph => T not in W and T not in B => W(T) == B(T) trivially!
inline bool is_retrograde_impossible(const Position& T, uint8_t req) {
    Color lm = (Color)(1 - (int)T.turn);
    int home_r = (lm == WHITE) ? 1 : 6;
    int back_r = (lm == WHITE) ? 0 : 7;
    int dir = (lm == WHITE) ? 1 : -1;
    uint64_t m = T.pieces(lm, PAWN);
    while (m) {
        int v = std::countr_zero(m); m &= m - 1;
        int vr = sq_rank(v), vf = sq_file(v);
        if (vr == home_r) continue;
        int pr = vr - dir;
        if (pr >= 0 && pr <= 7) {
            for (int df : {-1, 0, 1}) {
                int pf = vf + df;
                if (pf >= 0 && pf <= 7 && !T.has_piece(make_sq(pf, pr))) return false;
            }
        }
    }
    m = T.pieces(lm, KNIGHT);
    while (m) {
        int v = std::countr_zero(m); m &= m - 1;
        if (knight_attacks(v) & ~T.occ_all) return false;
    }
    m = T.pieces(lm, ROOK);
    while (m) {
        int v = std::countr_zero(m); m &= m - 1;
        if (lm == WHITE && v == A1 && (req & CR_WQ)) continue;
        if (lm == WHITE && v == H1 && (req & CR_WK)) continue;
        if (lm == BLACK && v == A8 && (req & CR_BQ)) continue;
        if (lm == BLACK && v == H8 && (req & CR_BK)) continue;
        int vr = sq_rank(v), vf = sq_file(v);
        static const int OD[4][2] = {{1,0},{-1,0},{0,1},{0,-1}};
        for (auto& d : OD) {
            int uf = vf + d[0], ur = vr + d[1];
            if (uf >= 0 && uf <= 7 && ur >= 0 && ur <= 7 && !T.has_piece(make_sq(uf, ur))) return false;
        }
    }
    m = T.pieces(lm, BISHOP);
    while (m) {
        int v = std::countr_zero(m); m &= m - 1;
        int vr = sq_rank(v), vf = sq_file(v);
        static const int DD[4][2] = {{1,1},{1,-1},{-1,1},{-1,-1}};
        for (auto& d : DD) {
            int uf = vf + d[0], ur = vr + d[1];
            if (uf >= 0 && uf <= 7 && ur >= 0 && ur <= 7 && !T.has_piece(make_sq(uf, ur))) return false;
        }
    }
    m = T.pieces(lm, QUEEN);
    while (m) {
        int v = std::countr_zero(m); m &= m - 1;
        int vr = sq_rank(v), vf = sq_file(v);
        for (int df = -1; df <= 1; df++) for (int dr = -1; dr <= 1; dr++) {
            if (!df && !dr) continue;
            int uf = vf + df, ur = vr + dr;
            if (uf >= 0 && uf <= 7 && ur >= 0 && ur <= 7 && !T.has_piece(make_sq(uf, ur))) return false;
        }
    }
    m = T.pieces(lm, KING);
    while (m) {
        int v = std::countr_zero(m); m &= m - 1;
        if (lm == WHITE && v == E1 && (req & (CR_WK | CR_WQ))) continue;
        if (lm == BLACK && v == E8 && (req & (CR_BK | CR_BQ))) continue;
        if (sq_rank(v) == back_r && (sq_file(v) == 2 || sq_file(v) == 6) && !T.has_piece(make_sq(4, back_r))) return false;
        int vr = sq_rank(v), vf = sq_file(v);
        for (int df = -1; df <= 1; df++) for (int dr = -1; dr <= 1; dr++) {
            if (!df && !dr) continue;
            int uf = vf + df, ur = vr + dr;
            if (uf >= 0 && uf <= 7 && ur >= 0 && ur <= 7 && !T.has_piece(make_sq(uf, ur))) return false;
        }
    }
    int prom_r = (lm == WHITE) ? 7 : 0;
    int pre_r  = (lm == WHITE) ? 6 : 1;
    uint64_t nonp = T.occ[(int)lm] & ~T.pieces(lm, PAWN) & ~T.pieces(lm, KING);
    while (nonp) {
        int v = std::countr_zero(nonp); nonp &= nonp - 1;
        if (sq_rank(v) != prom_r) continue;
        int vf = sq_file(v);
        for (int df : {-1, 0, 1}) {
            int pf = vf + df;
            if (pf >= 0 && pf <= 7 && !T.has_piece(make_sq(pf, pre_r))) return false;
        }
    }
    return true;
}

inline bool boards_equal(const Position& a, const Position& b) {
    for (int c = 0; c < 2; c++)
        for (int pt = PAWN; pt <= KING; pt++)
            if (a.pieces((Color)c, (PieceType)pt) != b.pieces((Color)c, (PieceType)pt)) return false;
    return true;
}

struct SimplePlanTask {
    string hub_name;
    Position target;
    uint8_t req_cr;
    vector<tuple<int,int,Color>> pxn_caps;
    vector<tuple<int,int,Color>> pawn_pushes;
    vector<tuple<int,int,Color>> rook_moves;
    vector<pair<int,Color>> corner_kns;
};

struct PlanCtx {
    Position cur;
    uint8_t req_cr;
    vector<string> mvs;
    vector<pair<int, bool>> wn, bn;
    // Optional strict 2-square shuttle pin for one knight of each color: (ki, sqA, sqB)
    int pin_ki[2] = {-1, -1};
    int pin_a[2] = {-1, -1};
    int pin_b[2] = {-1, -1};
    // Optional reversible 1-step non-knight shuttle per color (when 0 free knights remain!)
    int sh_u[2] = {-1, -1};
    int sh_v[2] = {-1, -1};
    bool sh_at_v[2] = {false, false};
    uint64_t forbid_shuttle[2] = {0, 0};

    bool init(const Position& start, uint8_t req, int kn_swap) {
        if ((start.castling & req) != req) return false;
        cur = start;
        req_cr = req;
        mvs.clear();
        wn.clear(); bn.clear();
        for (int c = 0; c < 2; c++) {
            pin_ki[c] = pin_a[c] = pin_b[c] = -1;
            sh_u[c] = sh_v[c] = -1;
            sh_at_v[c] = false;
            forbid_shuttle[c] = 0;
        }
        uint64_t m = cur.pieces(WHITE, KNIGHT);
        while (m) { int s = std::countr_zero(m); m &= m - 1; wn.push_back({s, false}); }
        m = cur.pieces(BLACK, KNIGHT);
        while (m) { int s = std::countr_zero(m); m &= m - 1; bn.push_back({s, false}); }
        if (kn_swap & 1) reverse(wn.begin(), wn.end());
        if (kn_swap & 2) reverse(bn.begin(), bn.end());
        return true;
    }

    uint64_t sh_home_mask() const {
        uint64_t m = 0;
        if (sh_at_v[0]) m |= (1ULL << sh_u[0]) | (1ULL << sh_v[0]);
        if (sh_at_v[1]) m |= (1ULL << sh_u[1]) | (1ULL << sh_v[1]);
        return m;
    }

    bool push_mv(int u, int v, bool allow_chk = false) {
        Move mv(u, v);
        if (!cur.is_legal(mv)) return false;
        Position nxt = cur.push(mv);
        if ((nxt.castling & req_cr) != req_cr) return false;
        if (!allow_chk && nxt.in_check()) return false;
        cur = nxt;
        mvs.push_back(mv.to_uci());
        return mvs.size() < 160;
    }

    bool try_non_knight_shuttle(Color col, uint64_t avoid_mask) {
        int ci = (int)col;
        uint64_t shm = sh_home_mask();
        if (sh_at_v[ci]) {
            int u = sh_u[ci], v = sh_v[ci];
            if ((avoid_mask & (1ULL << u)) || cur.has_piece(u)) return false;
            if (!push_mv(v, u)) return false;
            sh_at_v[ci] = false;
            return true;
        }
        // Try previously chosen pair first if still valid!
        if (sh_u[ci] >= 0 && sh_v[ci] >= 0 && !(forbid_shuttle[ci] & (1ULL << sh_u[ci])) &&
            !(avoid_mask & (1ULL << sh_v[ci])) && !(shm & (1ULL << sh_v[ci])) &&
            cur.has_piece(sh_u[ci]) && (cur.occ[ci] & (1ULL << sh_u[ci])) && !cur.has_piece(sh_v[ci])) {
            PieceType pt = cur.piece_type_at(sh_u[ci]);
            if (pt != PAWN && pt != KNIGHT && push_mv(sh_u[ci], sh_v[ci])) {
                sh_at_v[ci] = true;
                return true;
            }
        }
        // Scan non-pawn, non-knight pieces of color `col` for any legal 1-step reversible move!
        static const PieceType PTYPES[4] = {ROOK, BISHOP, QUEEN, KING};
        static const int ORTH[4][2] = {{1,0},{-1,0},{0,1},{0,-1}};
        static const int DIAG[4][2] = {{1,1},{1,-1},{-1,1},{-1,-1}};
        for (PieceType pt : PTYPES) {
            uint64_t pm = cur.pieces(col, pt);
            while (pm) {
                int u = std::countr_zero(pm); pm &= pm - 1;
                if (forbid_shuttle[ci] & (1ULL << u)) continue;
                int uf = sq_file(u), ur = sq_rank(u);
                auto try_dirs = [&](const int dirs[4][2]) -> bool {
                    for (int d = 0; d < 4; d++) {
                        int vf = uf + dirs[d][0], vr = ur + dirs[d][1];
                        if (vf < 0 || vf > 7 || vr < 0 || vr > 7) continue;
                        int v = make_sq(vf, vr);
                        if (cur.has_piece(v) || (avoid_mask & (1ULL << v)) || (shm & (1ULL << v))) continue;
                        if (push_mv(u, v)) {
                            sh_u[ci] = u; sh_v[ci] = v; sh_at_v[ci] = true;
                            return true;
                        }
                    }
                    return false;
                };
                if ((pt == ROOK || pt == QUEEN || pt == KING) && try_dirs(ORTH)) return true;
                if ((pt == BISHOP || pt == QUEEN || pt == KING) && try_dirs(DIAG)) return true;
            }
        }
        return false;
    }

    bool shuttle_color(Color col, uint64_t avoid_mask) {
        auto& kvec = (col == WHITE) ? wn : bn;
        int ci = (int)col;
        // If a non-knight shuttle is currently displaced, always restore it home first!
        if (sh_at_v[ci]) {
            if (try_non_knight_shuttle(col, avoid_mask)) return true;
        }
        if (pin_ki[ci] >= 0) {
            int ki = pin_ki[ci];
            int u = kvec[ki].first;
            int nxt = (u == pin_a[ci]) ? pin_b[ci] : pin_a[ci];
            if (cur.has_piece(nxt)) return false;
            if (!push_mv(u, nxt)) return false;
            kvec[ki].first = nxt;
            return true;
        }
        int ek = (col == WHITE) ? E8 : E1;
        uint64_t chk_forb = knight_attacks(ek);
        uint64_t shm = sh_home_mask();
        for (int ki = (int)kvec.size() - 1; ki >= 0; ki--) {
            if (kvec[ki].second || kvec[ki].first < 0) continue;
            int u = kvec[ki].first;
            uint64_t atk = knight_attacks(u);
            int best = -1; double best_sc = 1e9;
            while (atk) {
                int v = std::countr_zero(atk); atk &= atk - 1;
                if (cur.has_piece(v) || (chk_forb & (1ULL << v)) || (avoid_mask & (1ULL << v)) || (shm & (1ULL << v))) continue;
                double sc = abs(sq_rank(v) - 3.5) + 0.3 * abs(sq_file(v) - 3.5);
                if (sc < best_sc) { best_sc = sc; best = v; }
            }
            if (best != -1) {
                if (!push_mv(u, best)) return false;
                kvec[ki].first = best;
                return true;
            }
        }
        return try_non_knight_shuttle(col, avoid_mask);
    }

    bool restore_shuttle(Color col, uint64_t avoid = 0) {
        int ci = (int)col;
        if (!sh_at_v[ci]) return true;
        if (cur.turn != col) {
            if (!shuttle_color(cur.turn, avoid | (1ULL << sh_u[ci]) | (1ULL << sh_v[ci]))) return false;
        }
        if (cur.has_piece(sh_u[ci])) return false;
        if (!push_mv(sh_v[ci], sh_u[ci])) return false;
        sh_at_v[ci] = false;
        return true;
    }

    bool do_as(Color col, int u, int v, uint64_t avoid = 0, bool allow_chk = false) {
        for (int c2 = 0; c2 < 2; c2++) {
            if (sh_at_v[c2] && (sh_u[c2] == u || sh_u[c2] == v || sh_v[c2] == u || sh_v[c2] == v)) {
                if (!restore_shuttle((Color)c2, avoid)) return false;
            }
        }
        if (cur.turn != col) {
            if (!shuttle_color(cur.turn, avoid | (1ULL << u) | (1ULL << v))) return false;
        }
        return push_mv(u, v, allow_chk);
    }

    bool evacuate_sq(int sq, uint64_t avoid) {
        for (int c2 = 0; c2 < 2; c2++) {
            if (sh_at_v[c2] && (sh_v[c2] == sq || sh_u[c2] == sq)) {
                if (!restore_shuttle((Color)c2, avoid)) return false;
            }
        }
        uint64_t shm = sh_home_mask();
        for (int c2 = 0; c2 < 2; c2++) {
            auto& kv2 = (c2 == 0) ? wn : bn;
            for (int j = 0; j < (int)kv2.size(); j++) {
                if (kv2[j].first != sq) continue;
                if (kv2[j].second) return false;
                Color oc = (c2 == 0) ? WHITE : BLACK;
                int ek2 = (oc == WHITE) ? E8 : E1;
                if (cur.turn != oc) {
                    if (!shuttle_color(cur.turn, avoid | (1ULL << sq))) return false;
                }
                shm = sh_home_mask();
                uint64_t atk = knight_attacks(sq);
                int hop = -1; double best_sc = 1e9;
                while (atk) {
                    int vv = std::countr_zero(atk); atk &= atk - 1;
                    if (cur.has_piece(vv) || (knight_attacks(ek2) & (1ULL << vv)) || (avoid & (1ULL << vv)) || (shm & (1ULL << vv))) continue;
                    double sc = abs(sq_rank(vv) - 3.5) + 0.3 * abs(sq_file(vv) - 3.5);
                    if (sc < best_sc) { best_sc = sc; hop = vv; }
                }
                if (hop == -1) return false;
                if (!push_mv(sq, hop)) return false;
                kv2[j].first = hop;
                if (sq_rank(sq) == 0 || sq_rank(sq) == 7) {
                    uint64_t door = knight_attacks(sq) | (1ULL << sq);
                    uint64_t atk2 = knight_attacks(hop);
                    int hop2 = -1; best_sc = 1e9;
                    while (atk2) {
                        int vv = std::countr_zero(atk2); atk2 &= atk2 - 1;
                        if (cur.has_piece(vv) || (knight_attacks(ek2) & (1ULL << vv)) || (avoid & (1ULL << vv)) || (door & (1ULL << vv)) || (shm & (1ULL << vv))) continue;
                        double sc = abs(sq_rank(vv) - 3.5) + 0.3 * abs(sq_file(vv) - 3.5);
                        if (sc < best_sc) { best_sc = sc; hop2 = vv; }
                    }
                    if (hop2 != -1) {
                        if (cur.turn != oc) {
                            if (!shuttle_color(cur.turn, avoid | (1ULL << hop) | (1ULL << hop2))) return false;
                        }
                        if (!push_mv(hop, hop2)) return false;
                        kv2[j].first = hop2;
                    }
                }
            }
        }
        return true;
    }

    bool route_kn(Color col, int ki, int dst, uint64_t extra_avoid = 0, bool allow_last_chk = false) {
        auto& kvec = (col == WHITE) ? wn : bn;
        int ek = (col == WHITE) ? E8 : E1;
        uint64_t chk_forb = knight_attacks(ek);
        int guard = 0;
        while (kvec[ki].first != dst) {
            if (++guard > 35) return false;
            if (cur.has_piece(dst) && kvec[ki].first != dst) {
                if (!evacuate_sq(dst, extra_avoid | (1ULL << kvec[ki].first))) return false;
            }
            uint64_t shm = sh_home_mask();
            auto path = knight_path(cur.occ_all, chk_forb | extra_avoid | (shm & ~(1ULL << dst)), kvec[ki].first, dst);
            if (path.empty()) return false;
            if (cur.turn != col) {
                uint64_t ap = extra_avoid;
                for (int sq : path) ap |= (1ULL << sq);
                if (!shuttle_color(cur.turn, ap)) return false;
                continue;
            }
            int nxt = path[1];
            if (!push_mv(kvec[ki].first, nxt, (nxt == dst) && allow_last_chk)) return false;
            kvec[ki].first = nxt;
        }
        return true;
    }

    // Step 0: Evacuate ALL knights currently on rank 1 or rank 8 (b1, g1, b8, g8) to central squares
    // BEFORE any pawn pushes or rook moves so NO knight ever gets entombed on its home square!
    bool evacuate_home_knights() {
        const int CENTERS[8] = {D4, E4, D5, E5, C4, F4, C5, F5};
        for (int c2 = 0; c2 < 2; c2++) {
            Color col = (c2 == 0) ? WHITE : BLACK;
            auto& kv = (c2 == 0) ? wn : bn;
            for (int j = 0; j < (int)kv.size(); j++) {
                int s = kv[j].first;
                if (s < 0 || kv[j].second) continue;
                if (sq_rank(s) != 0 && sq_rank(s) != 7) continue;
                int dst = -1;
                for (int cs : CENTERS) {
                    if (!cur.has_piece(cs)) { dst = cs; break; }
                }
                if (dst == -1) return false;
                if (!route_kn(col, j, dst, 0)) return false;
            }
        }
        return true;
    }

    // Find (pre, alt) adjacent to `ct` for a knight of color `col` avoiding `avoid`
    // Strongly prefer central `pre` squares (ranks 2..7) over rank-1/8 squares so unreserved rook shuttles (a1/h1/a8/h8) stay free!
    bool find_pre_alt(Color col, int cur_sq, int ct, uint64_t avoid, int& out_pre, int& out_alt) const {
        int ek = (col == WHITE) ? E8 : E1;
        uint64_t chk = knight_attacks(ek);
        uint64_t atk = knight_attacks(ct);
        double best_sc = 1e9;
        int best_pre = -1, best_alt = -1;
        while (atk) {
            int s = std::countr_zero(atk); atk &= atk - 1;
            if ((cur.occ_all & (1ULL << s)) && s != cur_sq) continue;
            if ((chk & (1ULL << s)) || (avoid & (1ULL << s))) continue;
            double sc = abs(sq_rank(s) - 3.5) + 0.2 * abs(sq_file(s) - 3.5);
            if (sq_rank(s) == 0 || sq_rank(s) == 7) sc += 100.0;
            uint64_t a2 = knight_attacks(s);
            int cur_al = -1; double best_al_sc = 1e9;
            while (a2) {
                int al = std::countr_zero(a2); a2 &= a2 - 1;
                if ((cur.occ_all & (1ULL << al)) && al != cur_sq) continue;
                if ((chk & (1ULL << al)) || (avoid & (1ULL << al))) continue;
                double asc = abs(sq_rank(al) - 3.5) + 0.2 * abs(sq_file(al) - 3.5);
                if (sq_rank(al) == 0 || sq_rank(al) == 7) asc += 100.0;
                if (asc < best_al_sc) { best_al_sc = asc; cur_al = al; }
            }
            if (cur_al != -1 && sc < best_sc) {
                best_sc = sc; best_pre = s; best_alt = cur_al;
            }
        }
        if (best_pre != -1) { out_pre = best_pre; out_alt = best_alt; return true; }
        return false;
    }
};

inline bool execute_simple_plan(const HubLibrary& lib, const SimplePlanTask& task,
                                Color& out_init_turn, vector<string>& out_moves) {
    vector<vector<int>> cap_orders;
    if (task.pxn_caps.size() <= 1) {
        vector<int> o(task.pxn_caps.size()); iota(o.begin(), o.end(), 0);
        cap_orders.push_back(o);
    } else if (task.pxn_caps.size() == 2) {
        cap_orders = {{0, 1}, {1, 0}};
    } else {
        cap_orders = {{0,1,2},{0,2,1},{1,0,2},{1,2,0},{2,0,1},{2,1,0}};
    }

    Color want_last_mover = (task.target.turn == WHITE) ? BLACK : WHITE;

    auto finish_check = [&](PlanCtx& ctx, Color init_turn) -> bool {
        // If current side to move has a displaced non-knight shuttle, bounce it home as the final ply!
        if (ctx.sh_at_v[(int)ctx.cur.turn] && !ctx.sh_at_v[1 - (int)ctx.cur.turn] && ctx.cur.turn != task.target.turn) {
            int ci = (int)ctx.cur.turn;
            if (!ctx.cur.has_piece(ctx.sh_u[ci]) && ctx.push_mv(ctx.sh_v[ci], ctx.sh_u[ci])) {
                ctx.sh_at_v[ci] = false;
            }
        }
        if (ctx.cur.turn != task.target.turn) return false;
        if (!boards_equal(ctx.cur, task.target)) return false;
        if ((ctx.cur.castling & task.req_cr) != task.req_cr) return false;
        if (ctx.cur.has_legal_en_passant()) return false;
        out_init_turn = init_turn;
        out_moves = ctx.mvs;
        return true;
    };

    // Unified Attempt Runner:
    //   finale_mode:
    //     0 = last pxn_cap goes LAST (pc == want_last_mover)
    //     1 = free survivor hop goes LAST (surv_col == want_last_mover)
    //     2 = deferred pawn push or rook move goes LAST (mover == want_last_mover)
    //     3 = unreserved home rook plays home->shift before last cap, shift->home LAST
    //     4 = 4-ply interleaved 2-cap finale (`vicA->ctA, vicB->ctB, capB, capA` -> pcA == want_last_mover)
    auto run_attempt = [&](Color init_turn, const vector<int>& cap_ord, int kn_swap,
                           int finale_mode, int finale_idx, bool park_corners_early,
                           bool b_before_w, bool pushes_late) -> bool {
        if (!lib.has(task.hub_name, init_turn)) return false;
        const HubEntry& he = lib.get(task.hub_name, init_turn);
        PlanCtx ctx;
        if (!ctx.init(he.pos, task.req_cr, kn_swap)) return false;

        // Pre-check finale_mode compatibility
        if (finale_mode == 0 && !cap_ord.empty() && get<2>(task.pxn_caps[cap_ord.back()]) != want_last_mover) return false;
        if (finale_mode == 2 && !cap_ord.empty() && get<2>(task.pxn_caps[cap_ord.back()]) == want_last_mover) return false;
        if (finale_mode == 3) {
            // Any reversible 1-step piece bounce `u -> v` (before last cap) and `v -> u` (LAST!) of color `want_last_mover`!
            // Candidates (0..13):
            //   0..3: unreserved rooks (a8->b8, h8->g8, a1->b1, h1->g1)
            //   4..13: liberated home sliders (Bc1->b2/d2, Qd1->c2/d2/e2, Bf1->e2/g2, and Black mirrors!)
            static const tuple<int,int,Color,uint8_t> BOUNCE[18] = {
                {A8, B8, BLACK, CR_BQ}, {H8, G8, BLACK, CR_BK},
                {A1, B1, WHITE, CR_WQ}, {H1, G1, WHITE, CR_WK},
                {C1, B2, WHITE, 0}, {C1, D2, WHITE, 0}, {D1, C2, WHITE, 0}, {D1, D2, WHITE, 0}, {D1, E2, WHITE, 0},
                {F1, E2, WHITE, 0}, {F1, G2, WHITE, 0},
                {C8, B7, BLACK, 0}, {C8, D7, BLACK, 0}, {D8, C7, BLACK, 0}, {D8, D7, BLACK, 0}, {D8, E7, BLACK, 0},
                {F8, E7, BLACK, 0}, {F8, G7, BLACK, 0},
            };
            if (finale_idx < 0 || finale_idx >= 18) return false;
            auto [bu, bv, bcol, bcr] = BOUNCE[finale_idx];
            if (bcol != want_last_mover) return false;
            if (bcr && (task.req_cr & bcr)) return false;
            if (!task.target.has_piece(bu) || task.target.has_piece(bv)) return false;
            if (!(task.target.occ[bcol] & (1ULL << bu))) return false;
            if (cap_ord.empty() || get<2>(task.pxn_caps[cap_ord.back()]) == want_last_mover) return false;
        }
        if (finale_mode == 4) {
            if (cap_ord.size() < 2) return false;
            auto [cfA, ctA, pcA] = task.pxn_caps[cap_ord[cap_ord.size() - 2]];
            auto [cfB, ctB, pcB] = task.pxn_caps[cap_ord[cap_ord.size() - 1]];
            if (pcA == pcB || pcA != want_last_mover) return false;
            Color vicA_col = (pcA == WHITE) ? BLACK : WHITE;
            if (knight_attacks(vicA_col == WHITE ? E8 : E1) & (1ULL << ctA)) return false;
        }

        // Step 0: Evacuate ALL home knights to central squares BEFORE any pushes or rook moves!
        if (!ctx.evacuate_home_knights()) return false;

        // Deferred quiet move for finale_mode == 2 or 6
        int defer_push = -1, defer_rook = -1;
        if (finale_mode == 2) {
            if (finale_idx < (int)task.pawn_pushes.size()) {
                if (get<2>(task.pawn_pushes[finale_idx]) != want_last_mover) return false;
                defer_push = finale_idx;
                int pf = get<0>(task.pawn_pushes[defer_push]);
                for (auto [rf, rt, rc] : task.rook_moves) if (rt == pf) return false;
            } else {
                int ri = finale_idx - (int)task.pawn_pushes.size();
                if (ri < 0 || ri >= (int)task.rook_moves.size()) return false;
                if (get<2>(task.rook_moves[ri]) != want_last_mover) return false;
                int rf = get<0>(task.rook_moves[ri]);
                for (auto [csq, ccol] : task.corner_kns) if (csq == rf) return false;
                defer_rook = ri;
            }
        }
        Color opp_last = (want_last_mover == WHITE) ? BLACK : WHITE;
        if (finale_mode == 6) {
            // 4-ply check/survivor finale: `vic(opp)->ct, cap(want), defer_quiet(opp), surv(want)->fin_dst+`!
            if (cap_ord.empty() || get<2>(task.pxn_caps[cap_ord.back()]) != want_last_mover) return false;
            // Pick last eligible pawn push or rook move of `opp_last` to defer!
            for (int pi = (int)task.pawn_pushes.size() - 1; pi >= 0; pi--) {
                if (get<2>(task.pawn_pushes[pi]) != opp_last) continue;
                int pf = get<0>(task.pawn_pushes[pi]);
                bool blocks_rook = false;
                for (auto [rf, rt, rc] : task.rook_moves) if (rt == pf) blocks_rook = true;
                bool blocks_next_push = false;
                for (int pj = pi + 1; pj < (int)task.pawn_pushes.size(); pj++)
                    if (get<0>(task.pawn_pushes[pj]) == get<1>(task.pawn_pushes[pi])) blocks_next_push = true;
                if (!blocks_rook && !blocks_next_push) { defer_push = pi; break; }
            }
            if (defer_push < 0) {
                for (int ri = (int)task.rook_moves.size() - 1; ri >= 0; ri--) {
                    if (get<2>(task.rook_moves[ri]) != opp_last) continue;
                    int rf = get<0>(task.rook_moves[ri]);
                    bool is_c = false;
                    for (auto [csq, ccol] : task.corner_kns) if (csq == rf) is_c = true;
                    if (!is_c) { defer_rook = ri; break; }
                }
            }
            if (defer_push < 0 && defer_rook < 0) return false;
        }

        // Target knights
        vector<int> want_wn, want_bn;
        uint64_t corner_mask = 0;
        if (park_corners_early) for (auto [csq, ccol] : task.corner_kns) corner_mask |= (1ULL << csq);
        uint64_t m = task.target.pieces(WHITE, KNIGHT);
        while (m) { int s = std::countr_zero(m); m &= m - 1; if (!(corner_mask & (1ULL << s))) want_wn.push_back(s); }
        m = task.target.pieces(BLACK, KNIGHT);
        while (m) { int s = std::countr_zero(m); m &= m - 1; if (!(corner_mask & (1ULL << s))) want_bn.push_back(s); }

        // Step 1: Corner rook vacates (+ optional early knight park)
        vector<bool> rook_done(task.rook_moves.size(), false);
        vector<bool> push_done(task.pawn_pushes.size(), false);
        for (auto [csq, ccol] : task.corner_kns) {
            for (size_t ri = 0; ri < task.rook_moves.size(); ri++) {
                if (rook_done[ri]) continue;
                auto [rf, rt, rc] = task.rook_moves[ri];
                if (rf == csq) {
                    // If vertical rook lift (`Ra1->a2`/`Rh1->h2`/`Ra8->a7`/`Rh8->h7`), push the blocking pawn FIRST if scheduled!
                    if (abs(rt - rf) == 8 && ctx.cur.has_piece(rt) && ctx.cur.piece_type_at(rt) == PAWN) {
                        for (size_t pi = 0; pi < task.pawn_pushes.size(); pi++) {
                            if (push_done[pi]) continue;
                            auto [pf, pt, pc] = task.pawn_pushes[pi];
                            if (pf == rt && (int)pi != defer_push) {
                                if (!ctx.evacuate_sq(pt, 1ULL << pf)) return false;
                                if (!ctx.do_as(pc, pf, pt, (1ULL << pf) | (1ULL << pt))) return false;
                                push_done[pi] = true;
                                break;
                            }
                        }
                        if (ctx.cur.has_piece(rt) && !park_corners_early) continue;
                    }
                    if (!ctx.evacuate_sq(rt, 1ULL << rf)) return false;
                    if (!ctx.do_as(rc, rf, rt, (1ULL << rf) | (1ULL << rt))) return false;
                    rook_done[ri] = true;
                }
            }
            if (park_corners_early) {
                auto& kv = (ccol == WHITE) ? ctx.wn : ctx.bn;
                int pick = -1;
                for (int j = 0; j < (int)kv.size(); j++) if (!kv[j].second) { pick = j; break; }
                if (pick == -1) return false;
                if (!ctx.route_kn(ccol, pick, csq, 0)) return false;
                kv[pick].second = true;
            }
        }

        // Step 2 & Step 3: Non-deferred pawn pushes and rook moves.
        // When `pushes_late=true`, defer ALL non-corner rook lifts AND non-deferred pawn pushes until AFTER survivors enter pockets (e.g. g8 before h7-h6 + Rh8->h7)!
        if (!pushes_late) {
            for (int pi = 0; pi < (int)task.pawn_pushes.size(); pi++) {
                if (pi == defer_push || push_done[pi]) continue;
                auto [pf, pt, pc] = task.pawn_pushes[pi];
                if (!ctx.evacuate_sq(pt, 1ULL << pf)) return false;
                if (!ctx.do_as(pc, pf, pt, (1ULL << pf) | (1ULL << pt))) return false;
                push_done[pi] = true;
            }
        }

        // Step 3: Non-deferred rook moves (+ mode-3 temporary rook shift)
        for (int ri = 0; ri < (int)task.rook_moves.size(); ri++) {
            if (rook_done[ri] || ri == defer_rook) continue;
            auto [rf, rt, rc] = task.rook_moves[ri];
            if (pushes_late && abs(rt - rf) == 8) continue; // defer rook lift along with its opening step!
            if (!ctx.evacuate_sq(rt, 1ULL << rf)) return false;
            if (!ctx.do_as(rc, rf, rt, (1ULL << rf) | (1ULL << rt))) return false;
            rook_done[ri] = true;
        }

        int m3_rh = -1, m3_rs = -1;
        if (finale_mode == 3) {
            static const pair<int,int> BSQ[18] = {
                {A8,B8},{H8,G8},{A1,B1},{H1,G1},
                {C1,B2},{C1,D2},{D1,C2},{D1,D2},{D1,E2},{F1,E2},{F1,G2},
                {C8,B7},{C8,D7},{D8,C7},{D8,D7},{D8,E7},{F8,E7},{F8,G7},
            };
            m3_rh = BSQ[finale_idx].first; m3_rs = BSQ[finale_idx].second;
            if (!ctx.evacuate_sq(m3_rs, 1ULL << m3_rh)) return false;
            if (!ctx.do_as(want_last_mover, m3_rh, m3_rs, (1ULL << m3_rh) | (1ULL << m3_rs))) return false;
            ctx.forbid_shuttle[(int)want_last_mover] |= (1ULL << m3_rs);
        }

        // Split unlocked knights into survivors & victims
        vector<int> w_surv_idx, w_vic_idx, b_surv_idx, b_vic_idx;
        for (int j = 0; j < (int)ctx.wn.size(); j++) if (!ctx.wn[j].second) {
            if (w_surv_idx.size() < want_wn.size()) w_surv_idx.push_back(j); else w_vic_idx.push_back(j);
        }
        for (int j = 0; j < (int)ctx.bn.size(); j++) if (!ctx.bn[j].second) {
            if (b_surv_idx.size() < want_bn.size()) b_surv_idx.push_back(j); else b_vic_idx.push_back(j);
        }
        int need_w_die = 0, need_b_die = 0;
        for (auto [cf, ct, pc] : task.pxn_caps) { if (pc == BLACK) need_w_die++; else need_b_die++; }
        if ((int)w_vic_idx.size() != need_w_die || (int)b_vic_idx.size() != need_b_die) return false;

        int wv_pos = 0, bv_pos = 0;
        auto do_cap = [&](int cap_idx, uint64_t avoid) -> bool {
            auto [cf, ct, pc] = task.pxn_caps[cap_idx];
            Color vic_col = (pc == WHITE) ? BLACK : WHITE;
            int vi = (vic_col == WHITE) ? w_vic_idx[wv_pos++] : b_vic_idx[bv_pos++];
            if (!ctx.route_kn(vic_col, vi, ct, avoid, true)) return false;
            if (ctx.cur.turn != pc) {
                if (ctx.cur.in_check()) return false;
                if (!ctx.shuttle_color(ctx.cur.turn, avoid | (1ULL << cf) | (1ULL << ct))) return false;
            }
            if (!ctx.push_mv(cf, ct)) return false;
            auto& kv = (vic_col == WHITE) ? ctx.wn : ctx.bn;
            kv[vi] = {-1, true};
            return true;
        };

        if (finale_mode == 4) {
            // 4-ply interleaved capture finale
            for (size_t ci = 0; ci + 2 < cap_ord.size(); ci++) {
                if (!do_cap(cap_ord[ci], 0)) return false;
            }
            auto [cfA, ctA, pcA] = task.pxn_caps[cap_ord[cap_ord.size() - 2]];
            auto [cfB, ctB, pcB] = task.pxn_caps[cap_ord[cap_ord.size() - 1]];
            Color vicA_col = (pcA == WHITE) ? BLACK : WHITE;
            Color vicB_col = (pcB == WHITE) ? BLACK : WHITE;
            int viA = (vicA_col == WHITE) ? w_vic_idx[wv_pos++] : b_vic_idx[bv_pos++];
            int viB = (vicB_col == WHITE) ? w_vic_idx[wv_pos++] : b_vic_idx[bv_pos++];
            uint64_t cap_mask = (1ULL << cfA) | (1ULL << ctA) | (1ULL << cfB) | (1ULL << ctB);

            auto route_surv_pair = [&](uint64_t s_avoid) -> bool {
                if (!b_before_w) {
                    for (size_t si = 0; si < w_surv_idx.size(); si++) {
                        if (!ctx.route_kn(WHITE, w_surv_idx[si], want_wn[si], s_avoid & ~(1ULL << want_wn[si]))) return false;
                        ctx.wn[w_surv_idx[si]].second = true;
                    }
                    for (size_t si = 0; si < b_surv_idx.size(); si++) {
                        if (!ctx.route_kn(BLACK, b_surv_idx[si], want_bn[si], s_avoid & ~(1ULL << want_bn[si]))) return false;
                        ctx.bn[b_surv_idx[si]].second = true;
                    }
                } else {
                    for (size_t si = 0; si < b_surv_idx.size(); si++) {
                        if (!ctx.route_kn(BLACK, b_surv_idx[si], want_bn[si], s_avoid & ~(1ULL << want_bn[si]))) return false;
                        ctx.bn[b_surv_idx[si]].second = true;
                    }
                    for (size_t si = 0; si < w_surv_idx.size(); si++) {
                        if (!ctx.route_kn(WHITE, w_surv_idx[si], want_wn[si], s_avoid & ~(1ULL << want_wn[si]))) return false;
                        ctx.wn[w_surv_idx[si]].second = true;
                    }
                }
                // Execute any late non-deferred pushes & deferred rook lifts now!
                for (int pi = 0; pi < (int)task.pawn_pushes.size(); pi++) {
                    if (pi == defer_push || push_done[pi]) continue;
                    auto [pf, pt, pc] = task.pawn_pushes[pi];
                    if (!ctx.evacuate_sq(pt, 1ULL << pf)) return false;
                    if (!ctx.do_as(pc, pf, pt, (1ULL << pf) | (1ULL << pt))) return false;
                    push_done[pi] = true;
                }
                for (int ri = 0; ri < (int)task.rook_moves.size(); ri++) {
                    if (rook_done[ri] || ri == defer_rook) continue;
                    auto [rf, rt, rc] = task.rook_moves[ri];
                    if (!ctx.evacuate_sq(rt, 1ULL << rf)) return false;
                    if (!ctx.do_as(rc, rf, rt, (1ULL << rf) | (1ULL << rt))) return false;
                    rook_done[ri] = true;
                }
                return true;
            };
            // Do NOT forbid stepping *through* `ctA`/`ctB` (empty squares!) while routing survivors (e.g. g3->h1 before f2xg3!)
            uint64_t surv_avoid = (1ULL << cfA) | (1ULL << cfB);
            if (!route_surv_pair(surv_avoid)) return false;

            auto& kvA = (vicA_col == WHITE) ? ctx.wn : ctx.bn;
            auto& kvB = (vicB_col == WHITE) ? ctx.wn : ctx.bn;
            int preA = -1, altA = -1, preB = -1, altB = -1;
            if (!ctx.find_pre_alt(vicA_col, kvA[viA].first, ctA, cap_mask, preA, altA)) return false;
            if (!ctx.find_pre_alt(vicB_col, kvB[viB].first, ctB, cap_mask | (1ULL << preA) | (1ULL << altA), preB, altB)) return false;

            if (!ctx.route_kn(vicA_col, viA, preA, cap_mask)) return false;
            // Pin viA strictly to preA <-> altA while routing viB -> preB!
            ctx.pin_ki[(int)vicA_col] = viA;
            ctx.pin_a[(int)vicA_col] = preA;
            ctx.pin_b[(int)vicA_col] = altA;
            if (!ctx.route_kn(vicB_col, viB, preB, cap_mask | (1ULL << preA) | (1ULL << altA))) return false;
            ctx.pin_ki[(int)vicA_col] = -1;

            if (kvA[viA].first != preA || ctx.cur.turn != vicA_col) return false;
            if (!ctx.push_mv(preA, ctA, false)) return false;
            if (!ctx.push_mv(preB, ctB, true)) return false;
            if (!ctx.push_mv(cfB, ctB, false)) return false;
            if (!ctx.push_mv(cfA, ctA, false)) return false;
            return finish_check(ctx, init_turn);
        }

        if (finale_mode == 6) {
            // 4-ply finale when `cap_ord.back()` is by `want_last_mover` AND a survivor of `want_last_mover` moves LAST (e.g. chk=1, N0+2)!
            auto& wlist = (want_last_mover == WHITE) ? want_wn : want_bn;
            auto& slist = (want_last_mover == WHITE) ? w_surv_idx : b_surv_idx;
            if (finale_idx < 0 || finale_idx >= (int)wlist.size()) return false;
            int fin_ki = slist[finale_idx];
            int fin_dst = wlist[finale_idx];

            for (size_t ci = 0; ci + 1 < cap_ord.size(); ci++) {
                if (!do_cap(cap_ord[ci], 0)) return false;
            }
            auto [cf, ct, pc] = task.pxn_caps[cap_ord.back()];
            Color vic_col = opp_last;
            int vi = (vic_col == WHITE) ? w_vic_idx[wv_pos++] : b_vic_idx[bv_pos++];
            auto& kv_v = (vic_col == WHITE) ? ctx.wn : ctx.bn;
            auto& kv_f = (want_last_mover == WHITE) ? ctx.wn : ctx.bn;

            uint64_t def_mask = 0;
            if (defer_push >= 0) def_mask |= (1ULL << get<0>(task.pawn_pushes[defer_push])) | (1ULL << get<1>(task.pawn_pushes[defer_push]));
            if (defer_rook >= 0) def_mask |= (1ULL << get<0>(task.rook_moves[defer_rook])) | (1ULL << get<1>(task.rook_moves[defer_rook]));

            uint64_t base_avoid = def_mask | (1ULL << cf) | (1ULL << ct) | (1ULL << fin_dst);
            for (int s : want_wn) if (s != fin_dst) base_avoid |= (1ULL << s);
            for (int s : want_bn) if (s != fin_dst) base_avoid |= (1ULL << s);

            int pre_ct = -1, alt_ct = -1, pre_fin = -1, alt_fin = -1;
            if (!ctx.find_pre_alt(vic_col, kv_v[vi].first, ct, base_avoid, pre_ct, alt_ct)) return false;
            if (!ctx.find_pre_alt(want_last_mover, kv_f[fin_ki].first, fin_dst, base_avoid | (1ULL << pre_ct) | (1ULL << alt_ct), pre_fin, alt_fin)) return false;

            if (!ctx.route_kn(vic_col, vi, pre_ct, base_avoid)) return false;
            ctx.pin_ki[(int)vic_col] = vi;
            ctx.pin_a[(int)vic_col] = pre_ct;
            ctx.pin_b[(int)vic_col] = alt_ct;
            uint64_t s_av = (base_avoid & ~(1ULL << ct)) | (1ULL << pre_ct) | (1ULL << alt_ct) | (1ULL << pre_fin);
            for (size_t si = 0; si < w_surv_idx.size(); si++) {
                if (want_last_mover == WHITE && (int)si == finale_idx) continue;
                if (!ctx.route_kn(WHITE, w_surv_idx[si], want_wn[si], s_av & ~(1ULL << want_wn[si]))) return false;
                ctx.wn[w_surv_idx[si]].second = true;
            }
            for (size_t si = 0; si < b_surv_idx.size(); si++) {
                if (want_last_mover == BLACK && (int)si == finale_idx) continue;
                if (!ctx.route_kn(BLACK, b_surv_idx[si], want_bn[si], s_av & ~(1ULL << want_bn[si]))) return false;
                ctx.bn[b_surv_idx[si]].second = true;
            }
            if (!ctx.route_kn(want_last_mover, fin_ki, pre_fin, (base_avoid & ~(1ULL << ct)) | (1ULL << pre_ct) | (1ULL << alt_ct))) return false;
            ctx.pin_ki[(int)vic_col] = -1;

            if (kv_v[vi].first != pre_ct || ctx.cur.turn != vic_col) return false;
            if (!ctx.push_mv(pre_ct, ct, true)) return false;
            if (!ctx.push_mv(cf, ct, false)) return false;
            if (defer_push >= 0) {
                auto [pf, pt, pcol] = task.pawn_pushes[defer_push];
                if (!ctx.push_mv(pf, pt, false)) return false;
            } else {
                auto [rf, rt, rcol] = task.rook_moves[defer_rook];
                if (!ctx.push_mv(rf, rt, false)) return false;
            }
            if (!ctx.push_mv(pre_fin, fin_dst, true)) return false;
            return finish_check(ctx, init_turn);
        }

        if (finale_mode == 5) {
            // Mode 5 (ALL caps FIRST, THEN place ALL survivors! Essential when a survivor sits on a capture-origin square like a7, h7, f7, f2, OR when chk_col == last cap color!):
            for (size_t ci = 0; ci < cap_ord.size(); ci++) {
                if (!do_cap(cap_ord[ci], 0)) return false;
            }
            if (!pushes_late) {
                for (int pi = 0; pi < (int)task.pawn_pushes.size(); pi++) {
                    if (push_done[pi]) continue;
                    auto [pf, pt, pc] = task.pawn_pushes[pi];
                    if (!ctx.evacuate_sq(pt, 1ULL << pf)) return false;
                    if (!ctx.do_as(pc, pf, pt, (1ULL << pf) | (1ULL << pt))) return false;
                    push_done[pi] = true;
                }
                for (int ri = 0; ri < (int)task.rook_moves.size(); ri++) {
                    if (rook_done[ri]) continue;
                    auto [rf, rt, rc] = task.rook_moves[ri];
                    if (!ctx.evacuate_sq(rt, 1ULL << rf)) return false;
                    if (!ctx.do_as(rc, rf, rt, (1ULL << rf) | (1ULL << rt))) return false;
                    rook_done[ri] = true;
                }
            }
            if (finale_idx == -1) {
                // No designated last survivor (e.g. `want_last_mover` has 0 free survivors because all its knights are locked in corners or dead!):
                if (!b_before_w) {
                    for (size_t si = 0; si < w_surv_idx.size(); si++) {
                        if (!ctx.route_kn(WHITE, w_surv_idx[si], want_wn[si], 0)) return false;
                        ctx.wn[w_surv_idx[si]].second = true;
                    }
                    for (size_t si = 0; si < b_surv_idx.size(); si++) {
                        if (!ctx.route_kn(BLACK, b_surv_idx[si], want_bn[si], 0)) return false;
                        ctx.bn[b_surv_idx[si]].second = true;
                    }
                } else {
                    for (size_t si = 0; si < b_surv_idx.size(); si++) {
                        if (!ctx.route_kn(BLACK, b_surv_idx[si], want_bn[si], 0)) return false;
                        ctx.bn[b_surv_idx[si]].second = true;
                    }
                    for (size_t si = 0; si < w_surv_idx.size(); si++) {
                        if (!ctx.route_kn(WHITE, w_surv_idx[si], want_wn[si], 0)) return false;
                        ctx.wn[w_surv_idx[si]].second = true;
                    }
                }
                for (int pi = 0; pi < (int)task.pawn_pushes.size(); pi++) {
                    if (push_done[pi]) continue;
                    auto [pf, pt, pc] = task.pawn_pushes[pi];
                    if (!ctx.evacuate_sq(pt, 1ULL << pf)) return false;
                    if (!ctx.do_as(pc, pf, pt, (1ULL << pf) | (1ULL << pt))) return false;
                    push_done[pi] = true;
                }
                for (int ri = 0; ri < (int)task.rook_moves.size(); ri++) {
                    if (rook_done[ri]) continue;
                    auto [rf, rt, rc] = task.rook_moves[ri];
                    if (!ctx.evacuate_sq(rt, 1ULL << rf)) return false;
                    if (!ctx.do_as(rc, rf, rt, (1ULL << rf) | (1ULL << rt))) return false;
                    rook_done[ri] = true;
                }
                return finish_check(ctx, init_turn);
            }
            // Route all survivors (optionally holding one survivor of color `want_last_mover` for final hop!)
            auto& wlist = (want_last_mover == WHITE) ? want_wn : want_bn;
            auto& slist = (want_last_mover == WHITE) ? w_surv_idx : b_surv_idx;
            if (finale_idx < 0 || finale_idx >= (int)wlist.size()) return false;
            int fin_ki = slist[finale_idx];
            int fin_dst = wlist[finale_idx];
            int pre_fin = -1, alt_fin = -1;
            auto& kv_f = (want_last_mover == WHITE) ? ctx.wn : ctx.bn;
            uint64_t avoid_f = (1ULL << fin_dst);
            for (int s : want_wn) if (s != fin_dst) avoid_f |= (1ULL << s);
            for (int s : want_bn) if (s != fin_dst) avoid_f |= (1ULL << s);
            if (!ctx.find_pre_alt(want_last_mover, kv_f[fin_ki].first, fin_dst, avoid_f, pre_fin, alt_fin)) return false;

            if (!b_before_w) {
                for (size_t si = 0; si < w_surv_idx.size(); si++) {
                    if (want_last_mover == WHITE && (int)si == finale_idx) continue;
                    if (!ctx.route_kn(WHITE, w_surv_idx[si], want_wn[si], (1ULL << pre_fin) | (1ULL << fin_dst))) return false;
                    ctx.wn[w_surv_idx[si]].second = true;
                }
                for (size_t si = 0; si < b_surv_idx.size(); si++) {
                    if (want_last_mover == BLACK && (int)si == finale_idx) continue;
                    if (!ctx.route_kn(BLACK, b_surv_idx[si], want_bn[si], (1ULL << pre_fin) | (1ULL << fin_dst))) return false;
                    ctx.bn[b_surv_idx[si]].second = true;
                }
            } else {
                for (size_t si = 0; si < b_surv_idx.size(); si++) {
                    if (want_last_mover == BLACK && (int)si == finale_idx) continue;
                    if (!ctx.route_kn(BLACK, b_surv_idx[si], want_bn[si], (1ULL << pre_fin) | (1ULL << fin_dst))) return false;
                    ctx.bn[b_surv_idx[si]].second = true;
                }
                for (size_t si = 0; si < w_surv_idx.size(); si++) {
                    if (want_last_mover == WHITE && (int)si == finale_idx) continue;
                    if (!ctx.route_kn(WHITE, w_surv_idx[si], want_wn[si], (1ULL << pre_fin) | (1ULL << fin_dst))) return false;
                    ctx.wn[w_surv_idx[si]].second = true;
                }
            }
            for (int pi = 0; pi < (int)task.pawn_pushes.size(); pi++) {
                if (push_done[pi]) continue;
                auto [pf, pt, pc] = task.pawn_pushes[pi];
                if (!ctx.evacuate_sq(pt, 1ULL << pf)) return false;
                if (!ctx.do_as(pc, pf, pt, (1ULL << pf) | (1ULL << pt))) return false;
                push_done[pi] = true;
            }
            for (int ri = 0; ri < (int)task.rook_moves.size(); ri++) {
                if (rook_done[ri]) continue;
                auto [rf, rt, rc] = task.rook_moves[ri];
                if (!ctx.evacuate_sq(rt, 1ULL << rf)) return false;
                if (!ctx.do_as(rc, rf, rt, (1ULL << rf) | (1ULL << rt))) return false;
                rook_done[ri] = true;
            }
            if (!ctx.route_kn(want_last_mover, fin_ki, pre_fin, 1ULL << fin_dst)) return false;
            if (ctx.cur.turn != want_last_mover && ctx.sh_at_v[(int)ctx.cur.turn]) {
                int ci = (int)ctx.cur.turn;
                if (!ctx.cur.has_piece(ctx.sh_u[ci]) && ctx.push_mv(ctx.sh_v[ci], ctx.sh_u[ci])) {
                    ctx.sh_at_v[ci] = false;
                }
            }
            if (ctx.sh_at_v[0] || ctx.sh_at_v[1]) return false;
            if (ctx.cur.turn != want_last_mover) return false;
            if (!ctx.push_mv(pre_fin, fin_dst, true)) return false;
            return finish_check(ctx, init_turn);
        }

        if (finale_mode == 1) {
            auto& wlist = (want_last_mover == WHITE) ? want_wn : want_bn;
            auto& slist = (want_last_mover == WHITE) ? w_surv_idx : b_surv_idx;
            if (finale_idx < 0 || finale_idx >= (int)wlist.size()) return false;
            int fin_ki = slist[finale_idx];
            int fin_dst = wlist[finale_idx];

            for (size_t ci = 0; ci + 1 < cap_ord.size(); ci++) {
                if (!do_cap(cap_ord[ci], 0)) return false;
            }
            uint64_t avoid_st = (1ULL << fin_dst);
            if (!cap_ord.empty()) {
                auto [cf, ct, pc] = task.pxn_caps[cap_ord.back()];
                avoid_st |= (1ULL << cf) | (1ULL << ct);
            }
            for (int s : want_wn) if (s != fin_dst) avoid_st |= (1ULL << s);
            for (int s : want_bn) if (s != fin_dst) avoid_st |= (1ULL << s);

            int pre_fin = -1, alt_fin = -1;
            auto& kv_f = (want_last_mover == WHITE) ? ctx.wn : ctx.bn;
            if (!ctx.find_pre_alt(want_last_mover, kv_f[fin_ki].first, fin_dst, avoid_st, pre_fin, alt_fin)) return false;

            for (size_t si = 0; si < w_surv_idx.size(); si++) {
                if (want_last_mover == WHITE && (int)si == finale_idx) continue;
                if (!ctx.route_kn(WHITE, w_surv_idx[si], want_wn[si], avoid_st | (1ULL << pre_fin))) return false;
                ctx.wn[w_surv_idx[si]].second = true;
            }
            for (size_t si = 0; si < b_surv_idx.size(); si++) {
                if (want_last_mover == BLACK && (int)si == finale_idx) continue;
                if (!ctx.route_kn(BLACK, b_surv_idx[si], want_bn[si], avoid_st | (1ULL << pre_fin))) return false;
                ctx.bn[b_surv_idx[si]].second = true;
            }

            if (cap_ord.empty()) {
                if (!ctx.route_kn(want_last_mover, fin_ki, pre_fin, 1ULL << fin_dst)) return false;
                if (ctx.cur.turn != want_last_mover && ctx.sh_at_v[(int)ctx.cur.turn]) {
                    int ci = (int)ctx.cur.turn;
                    if (!ctx.cur.has_piece(ctx.sh_u[ci]) && ctx.push_mv(ctx.sh_v[ci], ctx.sh_u[ci])) {
                        ctx.sh_at_v[ci] = false;
                    }
                }
                if (ctx.sh_at_v[0] || ctx.sh_at_v[1]) return false;
                if (ctx.cur.turn != want_last_mover) return false;
                if (!ctx.push_mv(pre_fin, fin_dst, true)) return false;
                return finish_check(ctx, init_turn);
            } else {
                auto [cf, ct, pc] = task.pxn_caps[cap_ord.back()];
                if (pc == want_last_mover) return false;
                Color vic_col = want_last_mover;
                int vi = (vic_col == WHITE) ? w_vic_idx[wv_pos++] : b_vic_idx[bv_pos++];
                auto& kv_v = (vic_col == WHITE) ? ctx.wn : ctx.bn;
                int pre_ct = -1, alt_ct = -1;
                if (!ctx.find_pre_alt(vic_col, kv_v[vi].first, ct, avoid_st | (1ULL << pre_fin) | (1ULL << alt_fin), pre_ct, alt_ct)) return false;
                if (!ctx.route_kn(vic_col, vi, pre_ct, avoid_st | (1ULL << pre_fin))) return false;
                if (!ctx.route_kn(want_last_mover, fin_ki, pre_fin, avoid_st | (1ULL << pre_ct))) return false;
                if (ctx.cur.turn != want_last_mover) return false;
                if (!ctx.push_mv(pre_ct, ct, true)) return false;
                if (!ctx.push_mv(cf, ct, false)) return false;
                if (!ctx.push_mv(pre_fin, fin_dst, true)) return false;
                return finish_check(ctx, init_turn);
            }
        }

        // Modes 0, 2, 3: execute earlier captures, stage last victim strictly on `pre_ct <-> alt_ct`, place survivors, finale!
        uint64_t r_avoid = (m3_rh >= 0) ? ((1ULL << m3_rh) | (1ULL << m3_rs)) : 0;
        for (size_t ci = 0; ci + 1 < cap_ord.size(); ci++) {
            if (!do_cap(cap_ord[ci], r_avoid)) return false;
        }
        if (cap_ord.empty()) {
            for (size_t si = 0; si < w_surv_idx.size(); si++) {
                if (!ctx.route_kn(WHITE, w_surv_idx[si], want_wn[si], r_avoid)) return false;
                ctx.wn[w_surv_idx[si]].second = true;
            }
            for (size_t si = 0; si < b_surv_idx.size(); si++) {
                if (!ctx.route_kn(BLACK, b_surv_idx[si], want_bn[si], r_avoid)) return false;
                ctx.bn[b_surv_idx[si]].second = true;
            }
        } else {
            auto [cf, ct, pc] = task.pxn_caps[cap_ord.back()];
            Color vic_col = (pc == WHITE) ? BLACK : WHITE;
            int vi = (vic_col == WHITE) ? w_vic_idx[wv_pos++] : b_vic_idx[bv_pos++];
            auto& kv_v = (vic_col == WHITE) ? ctx.wn : ctx.bn;
            uint64_t want_mask = r_avoid | (1ULL << cf) | (1ULL << ct);
            for (int s : want_wn) want_mask |= (1ULL << s);
            for (int s : want_bn) want_mask |= (1ULL << s);
            if (defer_push >= 0) want_mask |= (1ULL << get<0>(task.pawn_pushes[defer_push])) | (1ULL << get<1>(task.pawn_pushes[defer_push]));
            if (defer_rook >= 0) want_mask |= (1ULL << get<0>(task.rook_moves[defer_rook])) | (1ULL << get<1>(task.rook_moves[defer_rook]));

            int pre_ct = -1, alt_ct = -1;
            if (!ctx.find_pre_alt(vic_col, kv_v[vi].first, ct, want_mask, pre_ct, alt_ct)) return false;
            if (!ctx.route_kn(vic_col, vi, pre_ct, want_mask)) return false;
            // Pin `vi` strictly to `pre_ct <-> alt_ct` while routing ALL survivors!
            // CRITICAL: do NOT put `ct` in `avoid_s` so survivors can transit through empty `ct` (e.g. g3->h1 before f2xg3, g6->h8 before f7xg6)!
            ctx.pin_ki[(int)vic_col] = vi;
            ctx.pin_a[(int)vic_col] = pre_ct;
            ctx.pin_b[(int)vic_col] = alt_ct;
            // Do NOT block unplaced survivor destinations (only `cf`, `pre_ct`, `alt_ct`, `r_avoid`, `defer_push/rook`) so e.g. n1 can transit empty h3->g1 before n2 lands on h3!
            uint64_t avoid_s = r_avoid | (1ULL << cf) | (1ULL << pre_ct) | (1ULL << alt_ct);
            if (defer_push >= 0) avoid_s |= (1ULL << get<0>(task.pawn_pushes[defer_push])) | (1ULL << get<1>(task.pawn_pushes[defer_push]));
            if (defer_rook >= 0) avoid_s |= (1ULL << get<0>(task.rook_moves[defer_rook])) | (1ULL << get<1>(task.rook_moves[defer_rook]));
            // Helper: flush ONLY non-check pushes that seal the just-parked pocket `sq` (e.g. h2-h3 seals g1, a2-a3 seals b1; NOT f2-f3 since f3 is already a check sq for Black!),
            // PLUS any vertical rook lift whose destination was just vacated by that sealing push (e.g. Rh1->h2 after h2-h3)!
            auto flush_sealing_push = [&](int parked_sq, Color pkn_col) -> bool {
                if (!pushes_late) return true;
                uint64_t p_chk = knight_attacks(pkn_col == WHITE ? E8 : E1);
                for (int pi = 0; pi < (int)task.pawn_pushes.size(); pi++) {
                    if (pi == defer_push || push_done[pi]) continue;
                    auto [pf, pt, pc] = task.pawn_pushes[pi];
                    if ((knight_attacks(parked_sq) & ~p_chk) & (1ULL << pt)) {
                        if (ctx.cur.turn == pc && ctx.push_mv(pf, pt)) {
                            push_done[pi] = true;
                            for (int ri = 0; ri < (int)task.rook_moves.size(); ri++) {
                                if (rook_done[ri] || ri == defer_rook) continue;
                                auto [rf, rt, rc] = task.rook_moves[ri];
                                if (rt == pf && !ctx.cur.has_piece(rt)) {
                                    if (!ctx.do_as(rc, rf, rt, avoid_s | (1ULL << rf) | (1ULL << rt))) return false;
                                    rook_done[ri] = true;
                                }
                            }
                        }
                    }
                }
                return true;
            };
            // When `pushes_late`, execute NON-sealing pushes AND their unlocked vertical rook lifts BEFORE routing survivors!
            if (pushes_late) {
                uint64_t surv_kn_nbrs = 0;
                uint64_t w_chk = knight_attacks(E8), b_chk = knight_attacks(E1);
                for (int s : want_wn) if (sq_rank(s) == 0 || sq_rank(s) == 7) surv_kn_nbrs |= (knight_attacks(s) & ~w_chk);
                for (int s : want_bn) if (sq_rank(s) == 0 || sq_rank(s) == 7) surv_kn_nbrs |= (knight_attacks(s) & ~b_chk);
                for (int pi = 0; pi < (int)task.pawn_pushes.size(); pi++) {
                    if (pi == defer_push || push_done[pi]) continue;
                    auto [pf, pt, pc] = task.pawn_pushes[pi];
                    if (!(surv_kn_nbrs & (1ULL << pt))) {
                        if (!ctx.evacuate_sq(pt, avoid_s | (1ULL << pf))) return false;
                        if (!ctx.do_as(pc, pf, pt, avoid_s | (1ULL << pf) | (1ULL << pt))) return false;
                        push_done[pi] = true;
                        for (int ri = 0; ri < (int)task.rook_moves.size(); ri++) {
                            if (rook_done[ri] || ri == defer_rook) continue;
                            auto [rf, rt, rc] = task.rook_moves[ri];
                            if (rt == pf && !ctx.cur.has_piece(rt)) {
                                if (!ctx.do_as(rc, rf, rt, avoid_s | (1ULL << rf) | (1ULL << rt))) return false;
                                rook_done[ri] = true;
                            }
                        }
                    }
                }
            }
            if (!b_before_w) {
                for (size_t si = 0; si < w_surv_idx.size(); si++) {
                    if (!ctx.route_kn(WHITE, w_surv_idx[si], want_wn[si], avoid_s & ~(1ULL << want_wn[si]))) return false;
                    ctx.wn[w_surv_idx[si]].second = true;
                    if (si + 1 < w_surv_idx.size() || !b_surv_idx.empty()) { if (!flush_sealing_push(want_wn[si], WHITE)) return false; }
                }
                for (size_t si = 0; si < b_surv_idx.size(); si++) {
                    if (!ctx.route_kn(BLACK, b_surv_idx[si], want_bn[si], avoid_s & ~(1ULL << want_bn[si]))) return false;
                    ctx.bn[b_surv_idx[si]].second = true;
                    if (si + 1 < b_surv_idx.size()) { if (!flush_sealing_push(want_bn[si], BLACK)) return false; }
                }
            } else {
                for (size_t si = 0; si < b_surv_idx.size(); si++) {
                    if (!ctx.route_kn(BLACK, b_surv_idx[si], want_bn[si], avoid_s & ~(1ULL << want_bn[si]))) return false;
                    ctx.bn[b_surv_idx[si]].second = true;
                    if (si + 1 < b_surv_idx.size() || !w_surv_idx.empty()) { if (!flush_sealing_push(want_bn[si], BLACK)) return false; }
                }
                for (size_t si = 0; si < w_surv_idx.size(); si++) {
                    if (!ctx.route_kn(WHITE, w_surv_idx[si], want_wn[si], avoid_s & ~(1ULL << want_wn[si]))) return false;
                    ctx.wn[w_surv_idx[si]].second = true;
                    if (si + 1 < w_surv_idx.size()) { if (!flush_sealing_push(want_wn[si], WHITE)) return false; }
                }
            }
            for (int pi = 0; pi < (int)task.pawn_pushes.size(); pi++) {
                if (pi == defer_push || push_done[pi]) continue;
                auto [pf, pt, pc] = task.pawn_pushes[pi];
                if (!ctx.do_as(pc, pf, pt, (1ULL << pf) | (1ULL << pt))) return false;
                push_done[pi] = true;
            }
            for (int ri = 0; ri < (int)task.rook_moves.size(); ri++) {
                if (rook_done[ri] || ri == defer_rook) continue;
                auto [rf, rt, rc] = task.rook_moves[ri];
                if (!ctx.do_as(rc, rf, rt, (1ULL << rf) | (1ULL << rt))) return false;
                rook_done[ri] = true;
            }
            ctx.pin_ki[(int)vic_col] = -1;

            if (kv_v[vi].first != pre_ct || ctx.cur.turn != vic_col) return false;
            if (!ctx.push_mv(pre_ct, ct, true)) return false;
            if (!ctx.push_mv(cf, ct, false)) return false;
            kv_v[vi] = {-1, true};
        }
        if (finale_mode == 2) {
            if (ctx.cur.turn != want_last_mover) return false;
            if (defer_push >= 0) {
                auto [pf, pt, pc] = task.pawn_pushes[defer_push];
                if (!ctx.push_mv(pf, pt)) return false;
            } else {
                auto [rf, rt, rc] = task.rook_moves[defer_rook];
                if (!ctx.push_mv(rf, rt)) return false;
            }
        } else if (finale_mode == 3) {
            if (ctx.cur.turn != want_last_mover) return false;
            if (!ctx.push_mv(m3_rs, m3_rh)) return false;
        }
        return finish_check(ctx, init_turn);
    };

    int n_surv_m = (want_last_mover == WHITE) ? (int)std::popcount(task.target.pieces(WHITE, KNIGHT))
                                              : (int)std::popcount(task.target.pieces(BLACK, KNIGHT));
    int n_quiet_m = (int)task.pawn_pushes.size() + (int)task.rook_moves.size();

    // Fast first pass (default flags), then fallback flags (b_before_w / pushes_late / park_corners_early=false)!
    for (int phase = 0; phase < 4; phase++) {
        bool bbw = (phase & 1) != 0;
        bool pl  = (phase & 2) != 0;
        if (pl && task.pawn_pushes.empty()) continue;
        for (const auto& co : cap_orders) {
            for (int sw = 0; sw < 4; sw++) {
                for (Color it : {WHITE, BLACK}) {
                    for (bool pce : {true, false}) {
                        if (!pce && task.corner_kns.empty()) continue;
                        if (run_attempt(it, co, sw, 0, 0, pce, bbw, pl)) return true;
                        if (run_attempt(it, co, sw, 4, 0, pce, bbw, pl)) return true;
                        if (run_attempt(it, co, sw, 5, -1, pce, bbw, pl)) return true;
                        for (int fi = 0; fi < n_surv_m; fi++) {
                            if (run_attempt(it, co, sw, 1, fi, pce, bbw, pl)) return true;
                            if (run_attempt(it, co, sw, 5, fi, pce, bbw, pl)) return true;
                            if (run_attempt(it, co, sw, 6, fi, pce, bbw, pl)) return true;
                        }
                        for (int fi = 0; fi < n_quiet_m; fi++)
                            if (run_attempt(it, co, sw, 2, fi, pce, bbw, pl)) return true;
                        for (int j = 0; j < 18; j++)
                            if (run_attempt(it, co, sw, 3, j, pce, bbw, pl)) return true;
                    }
                }
            }
        }
    }
    return false;
}

} // namespace stage4
