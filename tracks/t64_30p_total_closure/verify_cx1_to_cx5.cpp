// SA-64 Explicit Clean-Room Witness Closure of ALL 5 SA-63 Counterexamples (CX1..CX5)!
// Directly takes the EXACT legal UCI sequences of CX1..CX5 from t63_qc_t48/audit1_qb_home_and_tdd.py,
// locates the exact Nh8-f7 / Nh1-f2 pre-D join state along each counterexample's trajectory,
// extracts its explicit single-turn-seeded pawn31 -> capture -> BFS witness from SA-64's
// clean-room unlock prover, AND replays the full alternative trajectory INCLUDING CX1..CX5's
// post-unlock tail (d7-d5, occ_org==true, B12 pre-D O-O e1g1, J-mirrored d2-d4, and Rh8-h7 dig[1]==4)
// inside clean_chess::Position, asserting exact terminal board, turn, rights, and 0-EP equality!

#ifdef NDEBUG
#error Enable assertions
#endif

#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <bits/stdc++.h>
using namespace std;
using namespace clean_chess;

using B = uint64_t;
static inline B bit(int i) { return 1ULL << i; }
static inline int pop_lsb(B& z) { int i = std::countr_zero(z); z &= z - 1; return i; }
static inline B jflip(B bb) { return __builtin_bswap64(bb); }

static const int K = 666;
static const int64_t V = (int64_t)K * 37 * 2;
static B pairmask[K], jump_sq[64];
static int pa[K], pb[K], pid[37][37];
static const int HOME[4] = {56, 63, 0, 7};
static const int MULT[4] = {1, 5, 25, 125};
static inline int dig(int r, int j) { return (r / MULT[j]) % 5; }
static inline int rook_sq(int j, int v) { return HOME[j] ^ (v == 4 ? 8 : (v == 1 || v == 3) ? 1 : 0); }
static inline int jflip_raw(int r) {
    assert(r < 2500);
    int d0 = r % 5, d1 = (r / 5) % 5, d2 = (r / 25) % 5, d3 = (r / 125) % 5;
    int fu = (r / 625) & 1, fl = (r / 1250) & 1;
    return d2 + 5 * d3 + 25 * d0 + 125 * d1 + 625 * fl + 1250 * fu;
}
static inline uint8_t req_cr(int tu, int tl) {
    uint8_t cr = CR_NONE;
    if (tu == 1) cr |= CR_BQ;
    if (tu == 2) cr |= CR_BK;
    if (tl == 1) cr |= CR_WQ;
    if (tl == 2) cr |= CR_WK;
    return cr;
}
static inline uint16_t enc_mv(int fr, int to) { return (uint16_t)((fr << 6) | to); }
static inline string uci_mv(uint16_t mv) { return square_name(mv >> 6) + square_name(mv & 63); }

struct BadKey {
    int raw; B up, lo;
    bool operator==(const BadKey& o) const { return raw == o.raw && up == o.up && lo == o.lo; }
};
struct BadHash {
    size_t operator()(const BadKey& k) const {
        uint64_t h = (uint64_t)k.raw * 0x9e3779b97f4a7c15ULL;
        h ^= k.up * 0xbf58476d1ce4e5b9ULL;
        h ^= k.lo * 0x94d049bb133111ebULL;
        return (size_t)(h ^ (h >> 30));
    }
};
struct FamKey {
    int tu, tl, src, land;
    bool operator<(const FamKey& o) const { return tie(tu, tl, src, land) < tie(o.tu, o.tl, o.src, o.land); }
    bool operator==(const FamKey& o) const = default;
};
static set<FamKey> P31_FAMS;
static map<FamKey, unordered_set<BadKey, BadHash>> P31_BAD;

static void init_global() {
    for (int i = 0; i < 64; i++) {
        assert(jflip(bit(i)) == bit(i ^ 56));
        for (int j = 0; j < 64; j++)
            if (abs(i / 8 - j / 8) * abs(i % 8 - j % 8) == 2) jump_sq[i] |= bit(j);
    }
    int z = 0;
    for (int i = 0; i < 37; i++) for (int j = 0; j < 37; j++) pid[i][j] = -1;
    for (int i = 0; i < 37; i++) for (int j = i + 1; j < 37; j++) {
        pid[i][j] = pid[j][i] = z;
        pairmask[z] = bit(i) | bit(j);
        pa[z] = i; pb[z] = j;
        z++;
    }
    ifstream in("/Users/computer/checkmate-work/tracks/t30_branchI_close/pawn31_meta.txt");
    assert(in);
    int nf, nb; in >> nf >> nb;
    assert(nf == 138 && nb == 1075);
    for (int i = 0; i < nf; i++) {
        char typ; string tag; int src, land; in >> typ >> tag >> src >> land;
        P31_FAMS.insert({tag[0] - '0', tag[1] - '0', src, land});
    }
    for (int i = 0; i < nb; i++) {
        char typ; string tag; int src, land, raw; B up, lo; in >> typ >> tag >> src >> land >> raw >> up >> lo;
        P31_BAD[{tag[0] - '0', tag[1] - '0', src, land}].insert({raw, up, lo});
    }
}

struct Config {
    int slot[37], sq2slot[64];
    int n[2], next[2][10], mask;
    int edge_from[2][10], edge_to[2][10];
    B adj[37], ok[2], block[2][10], land;
    int kd1_partner;
    B board(int u) const { return bit(slot[pa[u]]) | bit(slot[pb[u]]); }
};
struct SeedDesc { int r31; B u31, l31; uint16_t mv1, mv2; };

struct SolvedGraph {
    char kind; int tu, tl, d, s, l;
    int M;
    int indexof[5000], raw[5000];
    vector<Config> w;
    vector<int32_t> parent;
    vector<uint16_t> pmove;
    unordered_map<int32_t, SeedDesc> seed_map;

    int32_t pos_id(int m, int t, int u, int v) const {
        return (int32_t)((int64_t)m * V + (int64_t)t * K * 37 + (int64_t)u * 37 + v);
    }

    void build(char knd, int tu_, int tl_, int d_, int s_) {
        kind = knd; tu = tu_; tl = tl_; d = d_; s = s_; l = (d < 32) ? 1 : 0;
        bool is_q = (kind == 'Q');
        int cap1_sq = is_q ? 3 : 5;
        bool allow_kd1 = is_q && (tl == 0);
        bool allow_fu = (tu != 0), allow_fl = (tl != 0);
        int org = s;
        FamKey fk = l ? FamKey{tl, tu, s % 8, d ^ 56} : FamKey{tu, tl, s % 8, d};
        assert(P31_FAMS.count(fk));
        const unordered_set<BadKey, BadHash>* bad_p31 = P31_BAD.count(fk) ? &P31_BAD.at(fk) : nullptr;
        int p31_org = 48 + fk.src;
        auto is_paired_p31 = [&](int raw_p31, B up_p31, B lo_p31) -> bool {
            B occ31 = up_p31 | lo_p31;
            if (occ31 & bit(p31_org)) return false;
            if (dig(raw_p31, 1) < 2 || dig(raw_p31, 1) == 4) return false;
            if (occ31 & bit(63)) return false;
            if ((up_p31 & jump_sq[4]) || (lo_p31 & jump_sq[60])) return false;
            if (bad_p31 && bad_p31->count({raw_p31, up_p31, lo_p31})) return false;
            return true;
        };

        fill(indexof, indexof + 5000, -1); M = 0;
        for (int kd1 = 0; kd1 < (allow_kd1 ? 2 : 1); kd1++)
        for (int fl = 0; fl < (allow_fl ? 2 : 1); fl++)
        for (int fu = 0; fu < (allow_fu ? 2 : 1); fu++)
        for (int r0 = 0; r0 < 625; r0++) {
            int dv[4] = {r0 % 5, (r0 / 5) % 5, (r0 / 25) % 5, (r0 / 125) % 5};
            if (tu == 1 && dv[0] != 0 && dv[0] != 2) continue;
            if (tu == 2 && dv[1] != 0 && dv[1] != 2) continue;
            if (tl == 1 && dv[2] != 0 && dv[2] != 2) continue;
            if (tl == 2 && dv[3] != 0 && dv[3] != 2) continue;
            bool ok = true;
            for (int j = 0; j < 4; j++) {
                if ((HOME[j] ^ 8) == s && dv[j] < 2) ok = false;
                if ((HOME[j] ^ 16) == d && dv[j] >= 2) ok = false;
            }
            if (fu && (s == 53 || d == 45)) ok = false;
            if (fl && (s == 13 || d == 21)) ok = false;
            if (!ok) continue;
            int r = r0 + 625 * fu + 1250 * fl + 2500 * kd1;
            indexof[r] = M; raw[M++] = r;
        }
        w.resize(M);
        for (int m = 0; m < M; m++) {
            Config& o = w[m]; memset(&o, 0, sizeof(o)); fill(o.sq2slot, o.sq2slot + 64, -1); o.kd1_partner = -1;
            int r = raw[m], r0 = r % 625, fu = (r / 625) & 1, fl = (r / 1250) & 1, kd1 = r / 2500;
            int dv[4] = {r0 % 5, (r0 / 5) % 5, (r0 / 25) % 5, (r0 / 125) % 5};
            auto edge = [&](int t, int rr, int x, int mfr, int mto) {
                int di = indexof[rr]; assert(di >= 0);
                int k = o.n[t]++; o.next[t][k] = di; o.block[t][k] = bit(x); o.edge_from[t][k] = mfr; o.edge_to[t][k] = mto;
            };
            for (int i = 0; i < 32; i++) o.slot[i] = i + 16;
            o.slot[36] = is_q ? (3 + kd1) : 5;
            o.slot[d - 16] = s; o.land = bit(d - 16);
            for (int j = 0; j < 4; j++) {
                int h = HOME[j], x = h ^ 16, v = dv[j], k = MULT[j], side = j / 2;
                int f_slot = ((h ^ 8) == s) ? (d - 16) : (x - 16);
                o.slot[32 + j] = h ^ 1;
                if ((h ^ 8) == s) assert(v >= 2);
                else if (v >= 2) { o.slot[f_slot] = h ^ 8; o.mask |= 1 << j; }
                else if (x != d) edge(side, r + 2 * k, f_slot, h ^ 8, h ^ 16);
                bool reserved = (side == 0 && tu == j + 1) || (side == 1 && tl == (j - 2) + 1);
                if (!reserved) {
                    if (v == 0 || v == 2) edge(side, r + k, 32 + j, h, h ^ 1);
                    if (v == 1 || v == 3) { o.slot[32 + j] = h; edge(side, r - k, 32 + j, h ^ 1, h); }
                    if (v == 2) edge(side, r + 2 * k, f_slot, h, h ^ 8);
                    if (v == 4) { o.slot[f_slot] = h; edge(side, r - 2 * k, f_slot, h ^ 8, h); }
                }
            }
            if (fu) { o.slot[45 - 16] = 53; o.mask |= 1 << 4; }
            else if (allow_fu && s != 53 && d != 45) edge(0, r + 625, 45 - 16, 53, 45);
            if (fl) { o.slot[21 - 16] = 13; o.mask |= 1 << 5; }
            else if (allow_fl && s != 13 && d != 21) edge(1, r + 1250, 21 - 16, 13, 21);
            if (allow_kd1) o.kd1_partner = indexof[kd1 ? r - 2500 : r + 2500];
            int lking = is_q ? (4 - kd1) : 4;
            for (int i = 0; i < 37; i++) {
                int sq = o.slot[i]; o.sq2slot[sq] = i;
                for (int j = 0; j < 37; j++) if (jump_sq[sq] & bit(o.slot[j])) o.adj[i] |= bit(j);
                if (!(jump_sq[lking] & bit(sq))) o.ok[0] |= bit(i);
                if (!(jump_sq[60] & bit(sq))) o.ok[1] |= bit(i);
            }
        }

        parent.assign((int64_t)M * V, -1);
        pmove.assign((int64_t)M * V, 0);
        for (int m = 0; m < M; m++) {
            const Config& o = w[m]; int r = raw[m];
            if (r >= 2500) continue;
            bool rook_on_org = false;
            for (int k = 0; k < 4; k++) if ((HOME[k] ^ 8) == org && dig(r, k) == 4) rook_on_org = true;
            if (rook_on_org) continue;
            int z_slots[8], nz = 0; B zmask = jump_sq[cap1_sq];
            while (zmask) {
                int zsq = pop_lsb(zmask); int zs = o.sq2slot[zsq];
                if (zs >= 0 && zs < 36 && !(jump_sq[4] & bit(zsq)) && zsq != org) z_slots[nz++] = zs;
            }
            if (!nz) continue;
            int lrook_prev_r[4], lrook_prev_sq[4], lrook_cur_sq[4], nlr = 0;
            if (!l) {
                for (int j = 2; j <= 3; j++) {
                    if (tl == (j - 2) + 1) continue;
                    int h = HOME[j], v = dig(r, j), k = MULT[j], cur_rq = rook_sq(j, v);
                    if (v == 0) { lrook_prev_r[nlr] = r + k; lrook_prev_sq[nlr] = h ^ 1; lrook_cur_sq[nlr] = cur_rq; nlr++; }
                    else if (v == 1) { lrook_prev_r[nlr] = r - k; lrook_prev_sq[nlr] = h; lrook_cur_sq[nlr] = cur_rq; nlr++; }
                    else if (v == 2) {
                        lrook_prev_r[nlr] = r + k; lrook_prev_sq[nlr] = h ^ 1; lrook_cur_sq[nlr] = cur_rq; nlr++;
                        lrook_prev_r[nlr] = r + 2 * k; lrook_prev_sq[nlr] = h ^ 8; lrook_cur_sq[nlr] = cur_rq; nlr++;
                    }
                    else if (v == 3) { lrook_prev_r[nlr] = r - k; lrook_prev_sq[nlr] = h; lrook_cur_sq[nlr] = cur_rq; nlr++; }
                    else if (v == 4) { lrook_prev_r[nlr] = r - 2 * k; lrook_prev_sq[nlr] = h; lrook_cur_sq[nlr] = cur_rq; nlr++; }
                }
            }
            if (l == 1) {
                int v = 36; if (!(o.ok[0] & bit(36))) continue;
                int raw_p31 = jflip_raw(r);
                for (int u = 0; u < K; u++) {
                    B L = pairmask[u];
                    if ((L & bit(36)) || (L & ~o.ok[1]) || (L & o.land)) continue;
                    B L_bb = o.board(u), up_p31 = jflip(L_bb);
                    for (int zi = 0; zi < nz; zi++) {
                        int zs = z_slots[zi]; if (L & bit(zs)) continue;
                        int zsq = o.slot[zs];
                        if (is_paired_p31(raw_p31, up_p31, jflip(bit(zsq)))) {
                            int32_t id = pos_id(m, 1, u, v);
                            if (parent[id] == -1) { parent[id] = -2; seed_map[id] = {r, bit(zsq), L_bb, enc_mv(zsq, cap1_sq), 0xFFFF}; }
                            break;
                        }
                    }
                }
            } else {
                for (int other = 0; other < 36; other++) {
                    if (!(o.ok[0] & bit(other))) continue;
                    int u = pid[other][36]; B U = pairmask[u]; if (U & o.land) continue;
                    int other_sq = o.slot[other];
                    for (int v = 0; v < 36; v++) {
                        if (v == other || !(o.ok[1] & bit(v)) || (bit(v) & o.land)) continue;
                        int vsq = o.slot[v]; B occ_sl = U | bit(v), L_bb = bit(vsq);
                        bool seeded = false; SeedDesc sd{};
                        for (int zi = 0; zi < nz && !seeded; zi++) {
                            int zs = z_slots[zi]; if (occ_sl & bit(zs)) continue;
                            int zsq = o.slot[zs]; B U_pre = bit(other_sq) | bit(zsq);
                            for (int ri = 0; ri < nlr; ri++) {
                                if ((U_pre | L_bb) & bit(lrook_prev_sq[ri])) continue;
                                if (is_paired_p31(lrook_prev_r[ri], U_pre, L_bb)) {
                                    sd = {lrook_prev_r[ri], U_pre, L_bb, enc_mv(lrook_prev_sq[ri], lrook_cur_sq[ri]), enc_mv(zsq, cap1_sq)};
                                    seeded = true; break;
                                }
                            }
                            if (seeded) break;
                            B w_cands = o.adj[v] & o.ok[1] & ~(occ_sl | bit(zs) | o.land | bit(36));
                            while (w_cands) {
                                int ws = pop_lsb(w_cands), wsq = o.slot[ws];
                                if (is_paired_p31(r, U_pre, bit(wsq))) {
                                    sd = {r, U_pre, bit(wsq), enc_mv(wsq, vsq), enc_mv(zsq, cap1_sq)};
                                    seeded = true; break;
                                }
                            }
                        }
                        if (seeded) { int32_t id = pos_id(m, 1, u, v); if (parent[id] == -1) { parent[id] = -2; seed_map[id] = sd; } }
                    }
                }
            }
        }
        for (int mask = 0; mask < 64; mask++) {
            deque<int32_t> q;
            for (int m = 0; m < M; m++) if (w[m].mask == mask) {
                int32_t base = (int32_t)((int64_t)m * V), end = (int32_t)(base + V);
                for (int32_t p = base; p < end; p++) if (parent[p] != -1) q.push_back(p);
            }
            while (!q.empty()) {
                int32_t p = q.front(); q.pop_front();
                int m = (int)((int64_t)p / V), rem = (int)((int64_t)p - (int64_t)m * V);
                int t = rem / (K * 37), rem2 = rem - t * (K * 37);
                int u = rem2 / 37, v = rem2 % 37;
                const Config& o = w[m]; B occ = pairmask[u] | bit(v);
                if (t == l) {
                    for (int x : {pa[u], pb[u]}) {
                        B dest = o.adj[x] & o.ok[t] & ~occ; int other = x ^ pa[u] ^ pb[u];
                        while (dest) {
                            int ds = pop_lsb(dest); int32_t np = pos_id(m, 1 - t, pid[other][ds], v);
                            if (parent[np] == -1) { parent[np] = p; pmove[np] = enc_mv(o.slot[x], o.slot[ds]); q.push_back(np); }
                        }
                    }
                } else {
                    B dest = o.adj[v] & o.ok[t] & ~occ;
                    while (dest) {
                        int ds = pop_lsb(dest); int32_t np = pos_id(m, 1 - t, u, ds);
                        if (parent[np] == -1) { parent[np] = p; pmove[np] = enc_mv(o.slot[v], o.slot[ds]); q.push_back(np); }
                    }
                }
                if (t == 1 && o.kd1_partner >= 0 && !(occ & bit(36))) {
                    int mm = o.kd1_partner; B U = l ? bit(v) : pairmask[u];
                    if (!(U & ~w[mm].ok[0])) {
                        int32_t np = pos_id(mm, 0, u, v);
                        if (parent[np] == -1) {
                            int kd1 = raw[m] / 2500; parent[np] = p; pmove[np] = enc_mv(4 - kd1, 4 - (1 - kd1)); q.push_back(np);
                        }
                    }
                }
                for (int j = 0; j < o.n[t]; j++) if (!(occ & o.block[t][j])) {
                    int mm = o.next[t][j]; int32_t np = pos_id(mm, 1 - t, u, v);
                    if (parent[np] == -1) {
                        parent[np] = p; pmove[np] = enc_mv(o.edge_from[t][j], o.edge_to[t][j]);
                        if (w[mm].mask == mask) q.push_back(np);
                    }
                }
            }
        }
    }

    // Encode a clean_chess::Position into (m, t, u, v) and reconstruct + replay its witness + tail!
    void verify_cx(const string& name, const Position& join_pos, const vector<string>& tail_ucis, const Position& expected_end) const {
        uint8_t cr = req_cr(tu, tl);
        assert((join_pos.castling & cr) == cr);
        // Decode raw r from join_pos
        int dv[4] = {};
        for (int j = 0; j < 4; j++) {
            int h = HOME[j], p_home = h ^ 8, p_step = h ^ 16;
            bool p_moved = (p_home == s) ? true : (join_pos.piece_type_at(p_step) == PAWN);
            bool r_corner = (join_pos.piece_type_at(h) == ROOK);
            bool r_horiz  = (join_pos.piece_type_at(h ^ 1) == ROOK);
            bool r_vert   = (join_pos.piece_type_at(p_home) == ROOK);
            if (!p_moved) dv[j] = r_corner ? 0 : 1;
            else dv[j] = r_corner ? 2 : r_horiz ? 3 : 4;
            assert(r_corner + r_horiz + r_vert == 1);
        }
        int fu = (join_pos.piece_type_at(45) == PAWN && join_pos.color_at(45) == BLACK) ? 1 : 0;
        int fl = (join_pos.piece_type_at(21) == PAWN && join_pos.color_at(21) == WHITE) ? 1 : 0;
        int kd1 = (join_pos.king_square(WHITE) == 3) ? 1 : 0;
        int r = dv[0] + 5 * dv[1] + 25 * dv[2] + 125 * dv[3] + 625 * fu + 1250 * fl + 2500 * kd1;
        int m = indexof[r];
        assert(m >= 0);
        const Config& o = w[m];
        B u_bb = join_pos.pieces(BLACK, KNIGHT), l_bb = join_pos.pieces(WHITE, KNIGHT);
        B pair_bb = l ? l_bb : u_bb, sing_bb = l ? u_bb : l_bb;
        int s1 = std::countr_zero(pair_bb), s2 = std::countr_zero(pair_bb ^ bit(s1)), sv = std::countr_zero(sing_bb);
        int u = pid[o.sq2slot[s1]][o.sq2slot[s2]], v = o.sq2slot[sv];
        int t = (join_pos.turn == WHITE) ? 1 : 0;
        int32_t tid = pos_id(m, t, u, v);
        assert(parent[tid] != -1 && "CX JOIN STATE NOT REACHED!");

        // Reconstruct path from pawn31 seed -> capture -> BFS -> join_pos!
        vector<uint16_t> bfs_mvs;
        int32_t cur = tid;
        while (parent[cur] >= 0) { bfs_mvs.push_back(pmove[cur]); cur = parent[cur]; }
        assert(parent[cur] == -2);
        const SeedDesc& sd = seed_map.at(cur);

        // Build verified 31-piece pawn31 starting position in clean_chess::Position!
        int r0 = sd.r31 % 625, sfu = (sd.r31 / 625) & 1, sfl = (sd.r31 / 1250) & 1;
        int sdv[4] = {r0 % 5, (r0 / 5) % 5, (r0 / 25) % 5, (r0 / 125) % 5};
        Position bp = Position::empty();
        bp.put_piece(4, WHITE, KING); bp.put_piece(60, BLACK, KING);
        bp.put_piece(2, WHITE, BISHOP); bp.put_piece(3, WHITE, QUEEN); bp.put_piece(5, WHITE, BISHOP);
        bp.put_piece(58, BLACK, BISHOP); bp.put_piece(59, BLACK, QUEEN); bp.put_piece(61, BLACK, BISHOP);
        for (int f = 0; f < 8; f++) {
            if (8 + f != s) bp.put_piece(8 + f, WHITE, PAWN);
            if (48 + f != s) bp.put_piece(48 + f, BLACK, PAWN);
        }
        bp.put_piece(d, l ? WHITE : BLACK, PAWN);
        for (int j = 0; j < 4; j++) if ((HOME[j] ^ 8) != s && sdv[j] >= 2) {
            bp.remove_piece(HOME[j] ^ 8); bp.put_piece(HOME[j] ^ 16, (j >= 2) ? WHITE : BLACK, PAWN);
        }
        if (sfu) { bp.remove_piece(53); bp.put_piece(45, BLACK, PAWN); }
        if (sfl) { bp.remove_piece(13); bp.put_piece(21, WHITE, PAWN); }
        for (int j = 0; j < 4; j++) bp.put_piece(rook_sq(j, sdv[j]), (j >= 2) ? WHITE : BLACK, ROOK);
        B tu_bb = sd.u31, tl_bb = sd.l31;
        while (tu_bb) bp.put_piece(pop_lsb(tu_bb), BLACK, KNIGHT);
        while (tl_bb) bp.put_piece(pop_lsb(tl_bb), WHITE, KNIGHT);
        bp.turn = (l == 1) ? BLACK : WHITE;
        bp.castling = cr;
        bp.ep_square = NO_SQ;
        assert(bp.piece_count() == 31 && !bp.in_check(WHITE) && !bp.in_check(BLACK));
        string seed_fen = bp.fen4();

        auto push_uci_strict = [&](const string& uci) {
            vector<Move> mvs; bp.generate_legal_moves(mvs);
            int fr = parse_square(uci.substr(0, 2)), to = parse_square(uci.substr(2, 2));
            bool found = false;
            for (Move mv : mvs) if (mv.from == fr && mv.to == to && mv.promo == NONE) {
                bp = bp.make_move_unchecked(mv); found = true; break;
            }
            assert(found && "Illegal move in CX witness replay!");
        };

        vector<string> wit_seq;
        if (l == 1) { wit_seq.push_back(uci_mv(sd.mv1)); }
        else { wit_seq.push_back(uci_mv(sd.mv1)); wit_seq.push_back(uci_mv(sd.mv2)); }
        for (int i = (int)bfs_mvs.size() - 1; i >= 0; i--) wit_seq.push_back(uci_mv(bfs_mvs[i]));

        for (const auto& uci : wit_seq) push_uci_strict(uci);
        assert(bp.bb == join_pos.bb && bp.turn == join_pos.turn && bp.castling == cr && !bp.has_legal_en_passant());

        // Now replay the ENTIRE post-unlock tail of CXk right on top of the paired join!
        for (const auto& uci : tail_ucis) push_uci_strict(uci);
        assert(bp.bb == expected_end.bb && bp.turn == expected_end.turn);
        assert(bp.castling == (expected_end.castling & cr) && !bp.has_legal_en_passant());

        cout << "[" << name << "] CLOSED & CLEAN-ROOM VERIFIED!\n";
        cout << "  Join FEN (at Nh8-f7/Nh1-f2) : " << join_pos.fen4() << "\n";
        cout << "  Verified pawn31 Seed FEN    : " << seed_fen << "\n";
        cout << "  Witness (" << wit_seq.size() << " plies)         :";
        for (const auto& uci : wit_seq) cout << " " << uci;
        cout << "\n";
        cout << "  Appended CX tail (" << tail_ucis.size() << " plies) :";
        for (const auto& uci : tail_ucis) cout << " " << uci;
        cout << "\n";
        cout << "  Matched Terminal FEN        : " << bp.fen4() << "\n\n";
    }
};

static Position play_game(bool white_start, const vector<string>& ucis) {
    Position p = Position::startpos();
    p.turn = white_start ? WHITE : BLACK;
    for (const auto& uci : ucis) {
        vector<Move> mvs; p.generate_legal_moves(mvs);
        int fr = parse_square(uci.substr(0, 2)), to = parse_square(uci.substr(2, 2));
        bool ok = false;
        for (Move mv : mvs) if (mv.from == fr && mv.to == to && mv.promo == NONE) {
            p = p.make_move_unchecked(mv); ok = true; break;
        }
        assert(ok);
    }
    return p;
}

int main() {
    init_global();
    SolvedGraph g_q11_h7, g_b12_h7, g_q11_h2;
    g_q11_h7.build('Q', 1, 1, 46, 55);
    g_b12_h7.build('B', 1, 2, 46, 55);
    g_q11_h2.build('Q', 1, 1, 22, 15);

    // Exact UCI sequences from t63_qc_t48/audit1_qb_home_and_tdd.py!
    vector<string> cx1_pre = {
        "g1f3","g8f6","f3h4","h8g8","h4g6","f6e4","g6h8","e4c3",
        "b1a3","b8c6","a3c4","c6b8","c4e5","b8c6","e5g6","h7g6",
        "h1g1","c3d1","g1h1","f7f6","h8f7"
    };
    vector<string> cx1_tail = {"d7d5"};
    {
        Position p_join = play_game(true, cx1_pre);
        vector<string> full = cx1_pre; full.insert(full.end(), cx1_tail.begin(), cx1_tail.end());
        Position p_end = play_game(true, full);
        g_q11_h7.verify_cx("CX1 (Q11 White Nh8-f7 [turn=B] + D=d7-d5)", p_join, cx1_tail, p_end);
    }

    vector<string> cx2_pre = {
        "g1f3","g8f6","f3h4","h8g8","h4f5","f6d5","f5g3","d5f4",
        "b1a3","f4g6","a3c4","g6h8","c4e5","b8a6","e5g6","h7g6",
        "g3f5","a6c5","f5h4","c5e4","h4f3","e4c3","f3g5","c3d1",
        "g5h7","f7f6","h1g1","h8f7"
    };
    {
        Position p_join = play_game(true, cx2_pre);
        vector<string> cx2_tail = {"d2d4"};
        vector<string> full = cx2_pre; full.insert(full.end(), cx2_tail.begin(), cx2_tail.end());
        Position p_end = play_game(true, full);
        g_q11_h7.verify_cx("CX2 (Q11 occ_org==true White N@h7 + Black Nh8-f7 + D=d2-d4)", p_join, cx2_tail, p_end);
    }

    vector<string> cx3_pre = {
        "g1f3","g8f6","f3h4","h8g8","h4f5","f6d5","f5g3","d5f4",
        "b1a3","f4g6","a3c4","g6h8","c4e5","b8c6","e5g6","h7g6",
        "g3h5","c6e5","h5f4","e5g4","f4d5","g4e3","d5b4","e3f1",
        "b4c6","f1e3","c6d4","e3c4","d4b5","f7f6","b5d4","h8f7"
    };
    vector<string> cx3_tail = {"e1g1"};
    {
        Position p_join = play_game(true, cx3_pre);
        vector<string> full = cx3_pre; full.insert(full.end(), cx3_tail.begin(), cx3_tail.end());
        Position p_end = play_game(true, full);
        g_b12_h7.verify_cx("CX3 (B12 Black Nh8-f7 + pre-D O-O e1g1)", p_join, cx3_tail, p_end);
    }

    // CX4: exact J-mirror of CX1 (Q11 h2xg3 + Black Nh1-f2 [turn=W] + D=d2-d4)!
    {
        vector<string> cx4_pre, cx4_tail;
        auto jmv = [](const string& u) {
            int fr = parse_square(u.substr(0,2)) ^ 56, to = parse_square(u.substr(2,2)) ^ 56;
            return square_name(fr) + square_name(to);
        };
        for (const auto& u : cx1_pre) cx4_pre.push_back(jmv(u));
        for (const auto& u : cx1_tail) cx4_tail.push_back(jmv(u));
        Position p_join = play_game(false, cx4_pre);
        vector<string> full = cx4_pre; full.insert(full.end(), cx4_tail.begin(), cx4_tail.end());
        Position p_end = play_game(false, full);
        // Apply J-mirror to orient Qd8->Qd1? Even better: verify DIRECTLY in Q11 h2xg3 (Qd1 lost -> wait: in CX4 Qd8 is lost, so apply J to orient Qd8->Qd1 = Q11 h7xg6, OR test Q11 h2xg3 on J(CX1) with Qd1 lost)!
        // Notice: in J(CX1), Black lost Qd8 (not Qd1), so J(J(CX1)) = CX1 has Qd1 lost!
        // Let's verify BOTH: (a) CX4 oriented via J -> Qd1 lost (Q11 h7xg6), AND (b) direct Q11 h2xg3 with Qd1 lost (C1=h2xg3 [White N@h1], C2=Nxd1, f2-f3, White/Black Nh1-f2)!
        Position p_join_J = p_join.mirror();
        Position p_end_J = p_end.mirror();
        g_q11_h7.verify_cx("CX4 (Q11 J-mirror of CX1: h2xg3+Nxd8+Nh1-f2+d2-d4, J-oriented to Qd1)", p_join_J, cx1_tail, p_end_J);
    }

    // CX4b: Direct Q11 h2xg3 + Nxd1 + White N@h2 (occ_org==true!) + f2-f3 + White Nh1-f2 (turn=B) + D=d7-d5!
    // Directly exercises g_q11_h2 (l == 1) with Qd1 lost, occ_org==true, and Nh1-f2!
    {
        vector<string> cx4b_pre = {
            "g1f3","g8f6","h1g1","f6e4","f3d4","e4c3","d4f5","b8a6",
            "f5g3","a6b4","g3h1","b4d5","b1a3","d5f6","a3c4","f6h5",
            "c4e5","h5g3","h2g3","c3d1","e5g4","h8g8","g4h2","g8h8",
            "f2f3","h8g8","h1f2"
        };
        vector<string> cx4b_tail = {"d7d5"};
        Position p_join = play_game(true, cx4b_pre);
        vector<string> full = cx4b_pre; full.insert(full.end(), cx4b_tail.begin(), cx4b_tail.end());
        Position p_end = play_game(true, full);
        g_q11_h2.verify_cx("CX4b (Direct Q11 h2xg3+Nxd1+White N@h2 [occ_org]+White Nh1-f2+d7-d5)", p_join, cx4b_tail, p_end);
    }

    // CX5: Q11 White Nh8-f7 + Rg8-h8 + h1g1 + Rh8-h7 (dig[1]==4 pre-D)!
    {
        vector<string> cx5_tail = {"g8h8", "h1g1", "h8h7"};
        Position p_join = play_game(true, cx1_pre);
        vector<string> full = cx1_pre; full.insert(full.end(), cx5_tail.begin(), cx5_tail.end());
        Position p_end = play_game(true, full);
        g_q11_h7.verify_cx("CX5 (Q11 White Nh8-f7 + Rg8-h8 + Rh8-h7 [dig[1]==4 pre-D])", p_join, cx5_tail, p_end);
    }

    cout << "ALL 6/6 SA-63 COUNTEREXAMPLES (CX1..CX5 + DIRECT CX4b) EXPLICITLY CLOSED & CLEAN-ROOM VERIFIED IN clean_chess.hpp!\n";
    return 0;
}
