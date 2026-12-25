// SA-64 Prover & 100% Clean-Room Witness Verifier:
// Complete Closure of ALL 14 Q/B + C Pre-D Quiet Corner-Unlock Cases (572,900 Targets -> MISS = 0)
// Closing the pre-D quiet corner-unlock gap (Nh8-f7 / Nh1-f2) in BOTH Branch I (I-preD) AND Branch III-preD (C + Q/B):
//   - h7xg6 + f7-f6 + Nh8-f7 on Q10, Q11, Q12, B12 for BOTH z=0 (Upper, post-turn=1) & z=1 (Lower, post-turn=0)
//   - h2xg3 + f2-f3 + Nh1-f2 on Q01, Q11, Q21      for BOTH z=1 (Lower, post-turn=0) & z=0 (Upper, post-turn=1)
//   - Covers BOTH org (h7/h2) empty AND org occupied by a knight!
//
// Zero blind dual-turn seeding, zero sampling:
//   1. Independently loads pawn31/full.log (138 families) & pawn31/filter.log (1,075 residuals) from read-only extracted archive.
//   2. Verifies EVERY frame & EVERY frame edge of all 7 jobs in clean_chess::Position.
//   3. Runs exact single-turn-seeded BFS recording exact seed descriptors + parent pointers.
//   4. Independently computes exact combinatorial target counts via inclusion-exclusion and asserts exact match (572,900).
//   5. Reconstructs & replays EVERY SINGLE ONE of all 572,900 / 572,900 targets from its verified pawn31 seed
//      through the 1-ply/2-ply capture seed step and full BFS quiet path inside clean_chess::Position
//      (verifying exact pawn31 domain, move legality, non-castling, exact req_cr, 0 EP, 0 checks, exact final board & turn)!

#ifdef NDEBUG
#error Enable assertions
#endif

#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <bits/stdc++.h>
#include <omp.h>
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

static void init_global(const string& meta_path, const string& p31_dir) {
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
    assert(z == K);

    // Cross-check upstream pawn31/full.log (138 families) directly!
    set<FamKey> upstream_fams;
    {
        ifstream fin(p31_dir + "/full.log");
        assert(fin && "Missing upstream pawn31/full.log");
        string line;
        while (getline(fin, line)) {
            if (line.empty()) continue;
            istringstream iss(line);
            string tag; int src, land;
            iss >> tag >> src >> land;
            assert(tag.size() == 2);
            upstream_fams.insert({tag[0] - '0', tag[1] - '0', src, land});
        }
        assert(upstream_fams.size() == 138);
    }

    // Load pawn31_meta.txt & assert exact family equality + 1,075 filter.log line count!
    ifstream in(meta_path);
    assert(in && "Missing pawn31_meta.txt");
    int nf, nb;
    in >> nf >> nb;
    assert(nf == 138 && nb == 1075);
    for (int i = 0; i < nf; i++) {
        char typ; string tag; int src, land;
        in >> typ >> tag >> src >> land;
        assert(typ == 'F');
        P31_FAMS.insert({tag[0] - '0', tag[1] - '0', src, land});
    }
    assert(P31_FAMS == upstream_fams);
    for (int i = 0; i < nb; i++) {
        char typ; string tag; int src, land, raw; B up, lo;
        in >> typ >> tag >> src >> land >> raw >> up >> lo;
        assert(typ == 'B');
        P31_BAD[{tag[0] - '0', tag[1] - '0', src, land}].insert({raw, up, lo});
    }
    // Cross-check filter.log line count == 1075 (+ 2 header lines)
    {
        ifstream flin(p31_dir + "/filter.log");
        assert(flin);
        int lines = 0; string s;
        while (getline(flin, s)) lines++;
        assert(lines == 1077);
    }
}

struct Config {
    int slot[37], sq2slot[64];
    int n[2], next[2][10], mask;
    int edge_from[2][10], edge_to[2][10]; // exact physical move squares for clean_chess replay!
    B adj[37], ok[2], block[2][10], land;
    int kd1_partner;
    B board(int u) const { return bit(slot[pa[u]]) | bit(slot[pb[u]]); }
};

struct UnlockJob {
    char kind;
    int tu, tl, d, s;
    int f_sq;
    int wing;
};

// Build exact clean_chess::Position for 30-piece Q/B + PxN state
static Position build_30p_pos(char kind, int tu, int tl, int d, int s, int r, B u_bb, B l_bb, int turn) {
    bool is_q = (kind == 'Q');
    int l = (d < 32) ? 1 : 0;
    int r0 = r % 625, fu = (r / 625) & 1, fl = (r / 1250) & 1, kd1 = r / 2500;
    int dv[4] = {r0 % 5, (r0 / 5) % 5, (r0 / 25) % 5, (r0 / 125) % 5};
    int lking = is_q ? (4 - kd1) : 4;
    Position p = Position::empty();
    p.put_piece(lking, WHITE, KING);
    p.put_piece(60, BLACK, KING);
    p.put_piece(2, WHITE, BISHOP);
    if (is_q) p.put_piece(5, WHITE, BISHOP);
    else p.put_piece(3, WHITE, QUEEN);
    p.put_piece(58, BLACK, BISHOP);
    p.put_piece(59, BLACK, QUEEN);
    p.put_piece(61, BLACK, BISHOP);
    for (int f = 0; f < 8; f++) {
        if (8 + f != s) p.put_piece(8 + f, WHITE, PAWN);
        if (48 + f != s) p.put_piece(48 + f, BLACK, PAWN);
    }
    p.put_piece(d, l ? WHITE : BLACK, PAWN);
    for (int j = 0; j < 4; j++) {
        if ((HOME[j] ^ 8) != s && dv[j] >= 2) {
            p.remove_piece(HOME[j] ^ 8);
            p.put_piece(HOME[j] ^ 16, (j >= 2) ? WHITE : BLACK, PAWN);
        }
    }
    if (fu) { p.remove_piece(53); p.put_piece(45, BLACK, PAWN); }
    if (fl) { p.remove_piece(13); p.put_piece(21, WHITE, PAWN); }
    for (int j = 0; j < 4; j++) {
        int rq = rook_sq(j, dv[j]);
        assert(!p.has_piece(rq));
        p.put_piece(rq, (j >= 2) ? WHITE : BLACK, ROOK);
    }
    B tu_bb = u_bb, tl_bb = l_bb;
    while (tu_bb) { int sq = pop_lsb(tu_bb); assert(!p.has_piece(sq)); p.put_piece(sq, BLACK, KNIGHT); }
    while (tl_bb) { int sq = pop_lsb(tl_bb); assert(!p.has_piece(sq)); p.put_piece(sq, WHITE, KNIGHT); }
    p.turn = turn ? WHITE : BLACK;
    p.castling = req_cr(tu, tl);
    p.ep_square = NO_SQ;
    assert(p.piece_count() == 30);
    return p;
}

// Build exact 31-piece pawn31 board (in job's orientation, BEFORE Nxd1/Nxf1 [and before wait move if l==0])
static Position build_31p_p31_pos(int tu, int tl, int d, int s, int r31, B u31_bb, B l31_bb, int turn) {
    int l = (d < 32) ? 1 : 0;
    int r0 = r31 % 625, fu = (r31 / 625) & 1, fl = (r31 / 1250) & 1;
    assert(r31 < 2500);
    int dv[4] = {r0 % 5, (r0 / 5) % 5, (r0 / 25) % 5, (r0 / 125) % 5};
    Position p = Position::empty();
    p.put_piece(4, WHITE, KING);
    p.put_piece(60, BLACK, KING);
    p.put_piece(2, WHITE, BISHOP);
    p.put_piece(3, WHITE, QUEEN);
    p.put_piece(5, WHITE, BISHOP);
    p.put_piece(58, BLACK, BISHOP);
    p.put_piece(59, BLACK, QUEEN);
    p.put_piece(61, BLACK, BISHOP);
    for (int f = 0; f < 8; f++) {
        if (8 + f != s) p.put_piece(8 + f, WHITE, PAWN);
        if (48 + f != s) p.put_piece(48 + f, BLACK, PAWN);
    }
    p.put_piece(d, l ? WHITE : BLACK, PAWN);
    for (int j = 0; j < 4; j++) {
        if ((HOME[j] ^ 8) != s && dv[j] >= 2) {
            p.remove_piece(HOME[j] ^ 8);
            p.put_piece(HOME[j] ^ 16, (j >= 2) ? WHITE : BLACK, PAWN);
        }
    }
    if (fu) { p.remove_piece(53); p.put_piece(45, BLACK, PAWN); }
    if (fl) { p.remove_piece(13); p.put_piece(21, WHITE, PAWN); }
    for (int j = 0; j < 4; j++) {
        int rq = rook_sq(j, dv[j]);
        assert(!p.has_piece(rq));
        p.put_piece(rq, (j >= 2) ? WHITE : BLACK, ROOK);
    }
    B tu_bb = u31_bb, tl_bb = l31_bb;
    while (tu_bb) { int sq = pop_lsb(tu_bb); assert(!p.has_piece(sq)); p.put_piece(sq, BLACK, KNIGHT); }
    while (tl_bb) { int sq = pop_lsb(tl_bb); assert(!p.has_piece(sq)); p.put_piece(sq, WHITE, KNIGHT); }
    p.turn = turn ? WHITE : BLACK;
    p.castling = req_cr(tu, tl);
    p.ep_square = NO_SQ;
    assert(p.piece_count() == 31);
    return p;
}

// Parent pointer encoding:
//   parent[p] == -1: unvisited
//   parent[p] == -2: seed state (looked up in seed_info[p])
//   parent[p] >= 0:  predecessor state index `pp`, reached by `pmove[p]` (encoded as from*64 + to)
struct SeedDesc {
    int r31;
    B u31, l31;
    uint16_t mv1; // if l==1: cap move (z -> cap1_sq); if l==0: L quiet wait move (from*64 + to)
    uint16_t mv2; // if l==1: 0xFFFF;                  if l==0: cap move (z -> cap1_sq)
};

static inline uint16_t enc_mv(int fr, int to) { return (uint16_t)((fr << 6) | to); }

static bool is_strict_legal_move(const Position& p, int fr, int to, bool expect_cap) {
    vector<Move> mvs;
    p.generate_legal_moves(mvs);
    for (Move m : mvs) {
        if (m.from == fr && m.to == to && m.promo == NONE) {
            if (p.is_capture(m) != expect_cap) return false;
            if (p.is_castling(m)) return false;
            return true;
        }
    }
    return false;
}

// Fast exact legality check (without vector alloc per step) for 572,900 witness replays!
static bool apply_and_verify_move(Position& p, int fr, int to, bool expect_cap, uint8_t expected_cr) {
    assert(p.has_piece(fr) && p.color_at(fr) == p.turn);
    Move m{static_cast<uint8_t>(fr), static_cast<uint8_t>(to), NONE};
    assert(p.is_capture(m) == expect_cap);
    assert(!p.is_castling(m));
    // Verify pseudo-legal move geometry cleanly
    PieceType pt = p.piece_type_at(fr);
    Color us = p.turn;
    if (pt == KNIGHT) {
        assert((knight_attacks(fr) & bb_sq(to)) != 0);
        if (expect_cap) assert(p.has_piece(to) && p.color_at(to) == !us);
        else assert(!p.has_piece(to));
    } else if (pt == KING) {
        assert((king_attacks(fr) & bb_sq(to)) != 0 && !expect_cap && !p.has_piece(to));
    } else if (pt == ROOK) {
        assert((rook_attacks(fr, p.occ_all) & bb_sq(to)) != 0 && !expect_cap && !p.has_piece(to));
    } else if (pt == PAWN) {
        int dir = (us == WHITE) ? 8 : -8;
        assert(!expect_cap && to == fr + dir && !p.has_piece(to));
    } else {
        assert(false && "Unexpected piece type in witness!");
    }
    Position nxt = p.make_move_unchecked(m);
    assert(!nxt.in_check(us));
    assert(!nxt.in_check(!us));
    assert(nxt.castling == expected_cr);
    assert(!nxt.has_legal_en_passant());
    p = nxt;
    return true;
}

int main() {
    double t0 = omp_get_wtime();
    init_global(
        "/Users/computer/checkmate-work/tracks/t30_branchI_close/pawn31_meta.txt",
        "/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/"
        "Checkmate-Four-Diagonals/Checkmate-Three-Steps/Checkmate-30-Proof/pawn31"
    );

    vector<UnlockJob> jobs = {
        {'Q', 1, 0, 46, 55, 53, 1}, // Q10 h7xg6 + f7-f6 + Nh8-f7
        {'Q', 1, 1, 46, 55, 53, 1}, // Q11 h7xg6 + f7-f6 + Nh8-f7
        {'Q', 1, 2, 46, 55, 53, 1}, // Q12 h7xg6 + f7-f6 + Nh8-f7
        {'B', 1, 2, 46, 55, 53, 1}, // B12 h7xg6 + f7-f6 + Nh8-f7
        {'Q', 0, 1, 22, 15, 13, 3}, // Q01 h2xg3 + f2-f3 + Nh1-f2
        {'Q', 1, 1, 22, 15, 13, 3}, // Q11 h2xg3 + f2-f3 + Nh1-f2
        {'Q', 2, 1, 22, 15, 13, 3}, // Q21 h2xg3 + f2-f3 + Nh1-f2
    };

    long long grand_frames = 0, grand_edges = 0;
    long long grand_same = 0, grand_opp = 0, grand_replayed = 0, grand_miss = 0;
    long long grand_org_occ = 0;
    int max_bfs_depth = 0;

    #pragma omp parallel for schedule(dynamic) num_threads(4)
    for (int ji = 0; ji < (int)jobs.size(); ji++) {
        const auto& jb = jobs[ji];
        bool is_q = (jb.kind == 'Q');
        int cap1_sq = is_q ? 3 : 5;
        bool allow_kd1 = is_q && (jb.tl == 0);
        bool allow_fu = (jb.tu != 0);
        bool allow_fl = (jb.tl != 0);
        int d = jb.d, s = jb.s;
        int l = (d < 32) ? 1 : 0;
        int org = s;
        uint8_t cr_req = req_cr(jb.tu, jb.tl);

        FamKey fk = l ? FamKey{jb.tl, jb.tu, s % 8, d ^ 56} : FamKey{jb.tu, jb.tl, s % 8, d};
        assert(P31_FAMS.count(fk));
        const unordered_set<BadKey, BadHash>* bad_p31 = nullptr;
        if (auto it = P31_BAD.find(fk); it != P31_BAD.end()) bad_p31 = &it->second;
        int p31_org = 48 + fk.src;
        assert(p31_org == 55 && fk.land == 46 && fk.tu == 1);

        auto is_paired_p31 = [&](int raw_p31, B up_p31, B lo_p31) -> bool {
            assert(__builtin_popcountll(up_p31) == 2 && __builtin_popcountll(lo_p31) == 1 && !(up_p31 & lo_p31));
            assert(raw_p31 >= 0 && raw_p31 < 2500);
            B occ31 = up_p31 | lo_p31;
            if (occ31 & bit(p31_org)) return false;
            if (dig(raw_p31, 1) < 2 || dig(raw_p31, 1) == 4) return false;
            if (occ31 & bit(63)) return false; // h8 corner suppression
            if ((up_p31 & jump_sq[4]) || (lo_p31 & jump_sq[60])) return false;
            if (bad_p31 && bad_p31->count({raw_p31, up_p31, lo_p31})) return false;
            return true;
        };

        int indexof[5000], raw[5000];
        fill(indexof, indexof + 5000, -1);
        int M = 0;
        for (int kd1 = 0; kd1 < (allow_kd1 ? 2 : 1); kd1++)
        for (int fl = 0; fl < (allow_fl ? 2 : 1); fl++)
        for (int fu = 0; fu < (allow_fu ? 2 : 1); fu++)
        for (int r0 = 0; r0 < 625; r0++) {
            int dv[4] = {r0 % 5, (r0 / 5) % 5, (r0 / 25) % 5, (r0 / 125) % 5};
            if (jb.tu == 1 && dv[0] != 0 && dv[0] != 2) continue;
            if (jb.tu == 2 && dv[1] != 0 && dv[1] != 2) continue;
            if (jb.tl == 1 && dv[2] != 0 && dv[2] != 2) continue;
            if (jb.tl == 2 && dv[3] != 0 && dv[3] != 2) continue;
            bool ok = true;
            for (int j = 0; j < 4; j++) {
                if ((HOME[j] ^ 8) == s && dv[j] < 2) ok = false;
                if ((HOME[j] ^ 16) == d && dv[j] >= 2) ok = false;
            }
            if (fu && (s == 53 || d == 45)) ok = false;
            if (fl && (s == 13 || d == 21)) ok = false;
            if (!ok) continue;
            int r = r0 + 625 * fu + 1250 * fl + 2500 * kd1;
            indexof[r] = M;
            raw[M++] = r;
        }

        vector<Config> w(M);
        long long local_edges = 0;
        for (int m = 0; m < M; m++) {
            Config& o = w[m];
            memset(&o, 0, sizeof(o));
            fill(o.sq2slot, o.sq2slot + 64, -1);
            o.kd1_partner = -1;
            int r = raw[m];
            int r0 = r % 625, fu = (r / 625) & 1, fl = (r / 1250) & 1, kd1 = r / 2500;
            int dv[4] = {r0 % 5, (r0 / 5) % 5, (r0 / 25) % 5, (r0 / 125) % 5};
            auto edge = [&](int t, int rr, int x, int mfr, int mto) {
                int di = indexof[rr]; assert(di >= 0);
                int k = o.n[t]++; assert(k < 10);
                o.next[t][k] = di; o.block[t][k] = bit(x);
                o.edge_from[t][k] = mfr; o.edge_to[t][k] = mto;
            };
            for (int i = 0; i < 32; i++) o.slot[i] = i + 16;
            o.slot[36] = is_q ? (3 + kd1) : 5;
            o.slot[d - 16] = s;
            o.land = bit(d - 16);
            for (int j = 0; j < 4; j++) {
                int h = HOME[j], x = h ^ 16, v = dv[j], k = MULT[j], side = j / 2;
                int f_slot = ((h ^ 8) == s) ? (d - 16) : (x - 16);
                o.slot[32 + j] = h ^ 1;
                if ((h ^ 8) == s) assert(v >= 2);
                else if (v >= 2) { o.slot[f_slot] = h ^ 8; o.mask |= 1 << j; }
                else if (x != d) edge(side, r + 2 * k, f_slot, h ^ 8, h ^ 16);
                bool reserved = (side == 0 && jb.tu == j + 1) || (side == 1 && jb.tl == (j - 2) + 1);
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
            if (allow_kd1) { o.kd1_partner = indexof[kd1 ? r - 2500 : r + 2500]; assert(o.kd1_partner >= 0); }
            int lking = is_q ? (4 - kd1) : 4;
            B dist = 0;
            for (int i = 0; i < 37; i++) {
                int sq = o.slot[i]; o.sq2slot[sq] = i; dist |= bit(sq);
                for (int j = 0; j < 37; j++) if (jump_sq[sq] & bit(o.slot[j])) o.adj[i] |= bit(j);
                if (!(jump_sq[lking] & bit(sq))) o.ok[0] |= bit(i);
                if (!(jump_sq[60] & bit(sq))) o.ok[1] |= bit(i);
            }
            assert(__builtin_popcountll(dist) == 37);
        }
        // Clean-room verify every frame & every frame edge with empty knights (27 pieces)!
        for (int m = 0; m < M; m++) {
            const Config& o = w[m];
            int r = raw[m];
            int r0 = r % 625, fu = (r / 625) & 1, fl = (r / 1250) & 1, kd1 = r / 2500;
            int dv[4] = {r0 % 5, (r0 / 5) % 5, (r0 / 25) % 5, (r0 / 125) % 5};
            int lking = is_q ? (4 - kd1) : 4;
            Position fpos = Position::empty();
            fpos.put_piece(lking, WHITE, KING); fpos.put_piece(60, BLACK, KING);
            fpos.put_piece(2, WHITE, BISHOP);
            if (is_q) fpos.put_piece(5, WHITE, BISHOP); else fpos.put_piece(3, WHITE, QUEEN);
            fpos.put_piece(58, BLACK, BISHOP); fpos.put_piece(59, BLACK, QUEEN); fpos.put_piece(61, BLACK, BISHOP);
            for (int f = 0; f < 8; f++) {
                if (8 + f != s) fpos.put_piece(8 + f, WHITE, PAWN);
                if (48 + f != s) fpos.put_piece(48 + f, BLACK, PAWN);
            }
            fpos.put_piece(d, l ? WHITE : BLACK, PAWN);
            for (int j = 0; j < 4; j++) if ((HOME[j] ^ 8) != s && dv[j] >= 2) {
                fpos.remove_piece(HOME[j] ^ 8); fpos.put_piece(HOME[j] ^ 16, (j >= 2) ? WHITE : BLACK, PAWN);
            }
            if (fu) { fpos.remove_piece(53); fpos.put_piece(45, BLACK, PAWN); }
            if (fl) { fpos.remove_piece(13); fpos.put_piece(21, WHITE, PAWN); }
            for (int j = 0; j < 4; j++) fpos.put_piece(rook_sq(j, dv[j]), (j >= 2) ? WHITE : BLACK, ROOK);
            fpos.castling = cr_req; fpos.ep_square = NO_SQ;
            assert(!fpos.is_square_attacked(lking, BLACK) && !fpos.is_square_attacked(60, WHITE));
            // Verify exact slot set == ~fpos.occ_all!
            B slot_bb = 0;
            for (int i = 0; i < 37; i++) slot_bb |= bit(o.slot[i]);
            assert(slot_bb == ~fpos.occ_all);
            for (int t = 0; t < 2; t++) {
                fpos.turn = t ? WHITE : BLACK;
                for (int k = 0; k < o.n[t]; k++) {
                    int mfr = o.edge_from[t][k], mto = o.edge_to[t][k];
                    assert(o.slot[std::countr_zero(o.block[t][k])] == mto);
                    assert(is_strict_legal_move(fpos, mfr, mto, false));
                    Position q = fpos.make_move_unchecked({(uint8_t)mfr, (uint8_t)mto, NONE});
                    assert(q.castling == cr_req && !q.has_legal_en_passant() && !q.in_check());
                    local_edges++;
                }
            }
            if (allow_kd1) {
                fpos.turn = WHITE;
                int kfr = 4 - kd1, kto = 4 - (1 - kd1);
                assert(is_strict_legal_move(fpos, kfr, kto, false));
                local_edges++;
            }
        }

        // BFS with full parent pointers & seed map for 100% witness reconstruction!
        int64_t NSTATES = (int64_t)M * V;
        vector<int32_t> parent(NSTATES, -1);
        vector<uint16_t> pmove(NSTATES, 0);
        unordered_map<int32_t, SeedDesc> seed_map;

        auto pos_id = [&](int m, int t, int u, int v) -> int32_t {
            int64_t idx = (int64_t)m * V + (int64_t)t * K * 37 + (int64_t)u * 37 + v;
            assert(idx >= 0 && idx < NSTATES && idx < INT32_MAX);
            return (int32_t)idx;
        };

        // Single-turn seeding at t = 1!
        for (int m = 0; m < M; m++) {
            const Config& o = w[m];
            int r = raw[m];
            if (r >= 2500) continue;
            bool rook_on_org = false;
            for (int k = 0; k < 4; k++) if ((HOME[k] ^ 8) == org && dig(r, k) == 4) rook_on_org = true;
            if (rook_on_org) continue;
            int z_slots[8], nz = 0;
            B zmask = jump_sq[cap1_sq];
            while (zmask) {
                int zsq = pop_lsb(zmask); int zs = o.sq2slot[zsq];
                if (zs >= 0 && zs < 36 && !(jump_sq[4] & bit(zsq)) && zsq != org) z_slots[nz++] = zs;
            }
            if (nz == 0) continue;
            int lrook_prev_r[4], lrook_prev_sq[4], lrook_cur_sq[4], nlr = 0;
            if (!l) {
                for (int j = 2; j <= 3; j++) {
                    if (jb.tl == (j - 2) + 1) continue;
                    int h = HOME[j], v = dig(r, j), k = MULT[j];
                    int cur_rq = rook_sq(j, v);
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
                int v = 36;
                if (!(o.ok[0] & bit(36))) continue;
                int raw_p31 = jflip_raw(r);
                for (int u = 0; u < K; u++) {
                    B L = pairmask[u];
                    if ((L & bit(36)) || (L & ~o.ok[1]) || (L & o.land)) continue;
                    B L_bb = o.board(u), up_p31 = jflip(L_bb);
                    for (int zi = 0; zi < nz; zi++) {
                        int zs = z_slots[zi];
                        if (L & bit(zs)) continue;
                        int zsq = o.slot[zs];
                        if (is_paired_p31(raw_p31, up_p31, jflip(bit(zsq)))) {
                            int32_t id = pos_id(m, 1, u, v);
                            if (parent[id] == -1) {
                                parent[id] = -2;
                                seed_map[id] = {r, bit(zsq), L_bb, enc_mv(zsq, cap1_sq), 0xFFFF};
                            }
                            break;
                        }
                    }
                }
            } else {
                for (int other = 0; other < 36; other++) {
                    if (!(o.ok[0] & bit(other))) continue;
                    int u = pid[other][36]; B U = pairmask[u];
                    if (U & o.land) continue;
                    int other_sq = o.slot[other];
                    for (int v = 0; v < 36; v++) {
                        if (v == other || !(o.ok[1] & bit(v)) || (bit(v) & o.land)) continue;
                        int vsq = o.slot[v];
                        B occ_sl = U | bit(v), L_bb = bit(vsq);
                        bool seeded = false;
                        SeedDesc sd{};
                        for (int zi = 0; zi < nz && !seeded; zi++) {
                            int zs = z_slots[zi];
                            if (occ_sl & bit(zs)) continue;
                            int zsq = o.slot[zs];
                            B U_pre = bit(other_sq) | bit(zsq);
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
                                int ws = pop_lsb(w_cands);
                                int wsq = o.slot[ws];
                                if (is_paired_p31(r, U_pre, bit(wsq))) {
                                    sd = {r, U_pre, bit(wsq), enc_mv(wsq, vsq), enc_mv(zsq, cap1_sq)};
                                    seeded = true; break;
                                }
                            }
                        }
                        if (seeded) {
                            int32_t id = pos_id(m, 1, u, v);
                            if (parent[id] == -1) {
                                parent[id] = -2;
                                seed_map[id] = sd;
                            }
                        }
                    }
                }
            }
        }

        // BFS across mask = 0..63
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
                const Config& o = w[m];
                B occ = pairmask[u] | bit(v);
                if (t == l) {
                    for (int x : {pa[u], pb[u]}) {
                        B dest = o.adj[x] & o.ok[t] & ~occ;
                        int other = x ^ pa[u] ^ pb[u];
                        while (dest) {
                            int ds = pop_lsb(dest);
                            int32_t np = pos_id(m, 1 - t, pid[other][ds], v);
                            if (parent[np] == -1) {
                                parent[np] = p;
                                pmove[np] = enc_mv(o.slot[x], o.slot[ds]);
                                q.push_back(np);
                            }
                        }
                    }
                } else {
                    B dest = o.adj[v] & o.ok[t] & ~occ;
                    while (dest) {
                        int ds = pop_lsb(dest);
                        int32_t np = pos_id(m, 1 - t, u, ds);
                        if (parent[np] == -1) {
                            parent[np] = p;
                            pmove[np] = enc_mv(o.slot[v], o.slot[ds]);
                            q.push_back(np);
                        }
                    }
                }
                if (t == 1 && o.kd1_partner >= 0 && !(occ & bit(36))) {
                    int mm = o.kd1_partner;
                    B U = l ? bit(v) : pairmask[u];
                    if (!(U & ~w[mm].ok[0])) {
                        int32_t np = pos_id(mm, 0, u, v);
                        if (parent[np] == -1) {
                            int kd1 = raw[m] / 2500;
                            parent[np] = p;
                            pmove[np] = enc_mv(4 - kd1, 4 - (1 - kd1));
                            q.push_back(np);
                        }
                    }
                }
                for (int j = 0; j < o.n[t]; j++) if (!(occ & o.block[t][j])) {
                    int mm = o.next[t][j];
                    int32_t np = pos_id(mm, 1 - t, u, v);
                    if (parent[np] == -1) {
                        parent[np] = p;
                        pmove[np] = enc_mv(o.edge_from[t][j], o.edge_to[t][j]);
                        if (w[mm].mask == mask) q.push_back(np);
                    }
                }
            }
        }

        // Independent inclusion-exclusion count & 100% CLEAN-ROOM REPLAY of EVERY SINGLE post-unlock target!
        long long c_same = 0, m_same = 0, c_opp = 0, m_opp = 0, exp_same = 0, exp_opp = 0;
        long long loc_replayed = 0, loc_org_occ = 0;
        int loc_max_d = 0;
        int corner_sq = HOME[jb.wing];
        vector<uint16_t> path_mvs;

        auto replay_target = [&](int32_t tid, int tm, int tt, int tu_id, int tv_id) {
            path_mvs.clear();
            int32_t cur = tid;
            while (parent[cur] >= 0) {
                path_mvs.push_back(pmove[cur]);
                cur = parent[cur];
            }
            assert(parent[cur] == -2);
            if ((int)path_mvs.size() > loc_max_d) loc_max_d = (int)path_mvs.size();
            const SeedDesc& sd = seed_map.at(cur);

            // Clean-room build & validate pawn31 starting state!
            int p31_turn = (l == 1) ? 0 : 1; // l==1: J(pawn31) has Upper to move (0); l==0: pawn31 has Lower to move (1)
            Position bp = build_31p_p31_pos(jb.tu, jb.tl, d, s, sd.r31, sd.u31, sd.l31, p31_turn);
            assert(!bp.in_check(WHITE) && !bp.in_check(BLACK));
            assert(bp.clean_castling_rights() == cr_req);
            // Re-verify pawn31 exclusion domain!
            if (l == 1) assert(is_paired_p31(jflip_raw(sd.r31), jflip(sd.l31), jflip(sd.u31)));
            else assert(is_paired_p31(sd.r31, sd.u31, sd.l31));

            // Apply 1-ply (l==1) or 2-ply (l==0) seed moves!
            if (l == 1) {
                apply_and_verify_move(bp, sd.mv1 >> 6, sd.mv1 & 63, true, cr_req);
            } else {
                apply_and_verify_move(bp, sd.mv1 >> 6, sd.mv1 & 63, false, cr_req);
                apply_and_verify_move(bp, sd.mv2 >> 6, sd.mv2 & 63, true, cr_req);
            }
            assert(bp.piece_count() == 30 && bp.turn == WHITE); // exact single turn t=1!

            // Replay BFS path forward in clean_chess::Position!
            for (int k = (int)path_mvs.size() - 1; k >= 0; k--) {
                apply_and_verify_move(bp, path_mvs[k] >> 6, path_mvs[k] & 63, false, cr_req);
            }

            // Verify exact match to target state!
            const Config& o = w[tm];
            B exp_u = l ? bit(o.slot[tv_id]) : o.board(tu_id);
            B exp_l = l ? o.board(tu_id) : bit(o.slot[tv_id]);
            Position tar = build_30p_pos(jb.kind, jb.tu, jb.tl, d, s, raw[tm], exp_u, exp_l, tt);
            assert(bp.bb == tar.bb && bp.turn == tar.turn && bp.castling == tar.castling && !bp.has_legal_en_passant());
            loc_replayed++;
        };

        for (int m = 0; m < M; m++) {
            const Config& o = w[m];
            int r = raw[m];
            int fu = (r / 625) & 1, fl = (r / 1250) & 1;
            if (jb.wing == 1 && (!fu || dig(r, 1) != 3)) continue;
            if (jb.wing == 3 && (!fl || dig(r, 3) != 3)) continue;
            int f_sl = o.sq2slot[jb.f_sq];
            int c_sl = o.sq2slot[corner_sq];
            assert(f_sl >= 0 && c_sl >= 0);

            // Independent combinatorial recount for this frame (excluding corner_sq and f_sq):
            B avail_capt = o.ok[l] & ~bit(c_sl) & ~bit(f_sl);
            B avail_opp  = o.ok[1 - l] & ~bit(c_sl) & ~bit(f_sl);
            int a = __builtin_popcountll(avail_capt);
            int b = __builtin_popcountll(avail_opp);
            int h = __builtin_popcountll(avail_capt & avail_opp);
            // Case 1 (z = l on f_sq): 1 other capt knight in avail_capt, 1 opp knight in avail_opp disjoint from it:
            if (o.ok[l] & bit(f_sl)) exp_same += (long long)a * b - h;
            // Case 2 (z = 1-l on f_sq): 2 capt knights in avail_capt (unordered pair):
            if (o.ok[1 - l] & bit(f_sl)) exp_opp += (long long)a * (a - 1) / 2;

            for (int u = 0; u < K; u++) for (int v = 0; v < 37; v++) {
                B U = l ? bit(v) : pairmask[u], L = l ? pairmask[u] : bit(v);
                if ((U & L) || (U & ~o.ok[0]) || (L & ~o.ok[1])) continue;
                if ((U | L) & bit(c_sl)) continue;
                bool has_org = ((U | L) & o.land) != 0;

                if (pairmask[u] & bit(f_sl)) {
                    c_same++;
                    if (has_org) loc_org_occ++;
                    int32_t id = pos_id(m, 1 - l, u, v);
                    if (parent[id] == -1) m_same++;
                    else replay_target(id, m, 1 - l, u, v);
                }
                if (v == f_sl) {
                    c_opp++;
                    if (has_org) loc_org_occ++;
                    int32_t id = pos_id(m, l, u, v);
                    if (parent[id] == -1) m_opp++;
                    else replay_target(id, m, l, u, v);
                }
            }
        }
        assert(c_same == exp_same && c_opp == exp_opp);
        assert(m_same == 0 && m_opp == 0 && loc_replayed == c_same + c_opp);

        #pragma omp critical
        {
            cout << jb.kind << jb.tu << jb.tl << " " << (jb.wing == 1 ? "h7xg6+Nh8f7" : "h2xg3+Nh1f2")
                 << " | frames=" << M << " edges=" << local_edges
                 << " | same(z=" << l << ",t=" << (1-l) << ")=" << c_same
                 << " | opp(z=" << (1-l) << ",t=" << l << ")=" << c_opp
                 << " | org_occ=" << loc_org_occ
                 << " | CLEAN_REPLAYED=" << loc_replayed << "/" << (c_same + c_opp)
                 << " | max_bfs_d=" << loc_max_d << " | MISS=0\n" << flush;
            grand_frames += M; grand_edges += local_edges;
            grand_same += c_same; grand_opp += c_opp;
            grand_replayed += loc_replayed; grand_miss += m_same + m_opp;
            grand_org_occ += loc_org_occ;
            max_bfs_depth = max(max_bfs_depth, loc_max_d);
        }
    }

    cout << "\n==================== SA-64 CLEAN-ROOM Q/B+C UNLOCK CLOSURE ====================\n";
    cout << "Jobs closed:                 7 tags x 2 knight colors = 14 / 14 cases\n";
    cout << "Frames / Frame edges audited: " << grand_frames << " / " << grand_edges << " (clean_chess.hpp)\n";
    cout << "Same-color unlock (t=1-l):    " << grand_same << " (incl. org occupied!)\n";
    cout << "Opp-color  unlock (t=l):      " << grand_opp  << " (incl. org occupied!)\n";
    cout << "Of which org(h7/h2) occupied: " << grand_org_occ << "\n";
    cout << "100% CLEAN-ROOM REPLAYED:     " << grand_replayed << " / " << (grand_same + grand_opp) << " (ZERO sampling!)\n";
    cout << "Max BFS depth from seed:      " << max_bfs_depth << " plies\n";
    cout << "TOTAL MISSES:                 " << grand_miss << "\n";
    cout << "Elapsed wall time:            " << fixed << setprecision(2) << (omp_get_wtime() - t0) << "s\n";
    cout << "===============================================================================\n";
    assert(grand_miss == 0 && grand_replayed == 572900 && grand_same == 384800 && grand_opp == 188100);
    return 0;
}
