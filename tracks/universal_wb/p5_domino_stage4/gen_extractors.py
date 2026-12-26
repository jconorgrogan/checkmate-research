#!/usr/bin/env python3
"""
Stage-4 Clean-Room Extractor for ALL Post-D nb=5 (lp >= 11) Exits from:
  1. C47_PRE42 (30)
  2. T31 (237)
  3. T32_LPXN1715 (948)
  4. T48_B2_286 (1,586)
  5. T48_3E_UL (5,083)
  6. T48_3C_UU (17,918)
Total = 25,802 raw exits (strictly read-only on upstream tracks!).

Writes:
  - p5_domino_stage4/extract_py_nb5.py (runs directly for C47, T31, T32)
  - p5_domino_stage4/dump_t48_{b2,3c,3e}.cpp (instrumented copies of t48 solvers dumping all nb=5 exits!)
"""
assert __debug__, "Run without -O!"
import os
import subprocess
import sys
import time
from collections import Counter
from pathlib import Path

P5 = Path("/Users/computer/checkmate-work/tracks/universal_wb/p5_domino_stage4")
T48 = Path("/Users/computer/checkmate-work/tracks/t48_30p_15_16_closer")
S3 = Path("/Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3")

HDR = '''#include "/Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3/audit_stats.hpp"
using namespace stage3_audit;

struct Nb5Dumper {
    ExitAudit aud;
    vector<string> nb5_rows;

    void record_capture(const Position& before, const Move& mv, uint8_t req, const string& ctx) {
        aud.record_capture(before, mv, ctx);
        Position after = before.push(mv);
        PawnSig sig = compute_pawn_sig(after);
        if (sig.nb == 5 && sig.lp >= 11) {
            // Canonicalize castling rights to required mask req (assert after.castling & req == req? No, capture may lose tag! Wait: check!)
            // Actually record BOTH exact after.castling AND req so we NEVER weaken castling requirements!
            uint8_t eff_cr = after.castling & req;
            // Wait: if a capture loses a required castling right (eff_cr != req), that exit loses the tag -> still record actual after.castling!
            // Actually record exact after.fen() AND req mask!
            ostringstream os;
            os << (int)sig.nb << "|" << (int)sig.lp << "|" << (int)sig.blocked_mask << "|"
               << (int)sig.triple_mask << "|" << (int)sig.quad_mask << "|"
               << (int)sig.w_single_mask << "|" << (int)sig.b_single_mask << "|"
               << (int)req << "|" << (int)after.castling << "|"
               << (after.in_check() ? 1 : 0) << "|"
               << (after.has_legal_en_passant() ? 1 : 0) << "|"
               << mv.to_uci() << "|" << ctx << "|"
               << before.fen() << "|" << after.fen();
            nb5_rows.push_back(os.str());
        }
    }

    void record_forced_check(const Position& chk_pos, uint8_t req, const string& ctx) {
        assert(chk_pos.in_check() && !chk_pos.is_checkmate());
        for (const Move& mr : chk_pos.legal_moves()) {
            Position q = chk_pos.push(mr);
            if (chk_pos.is_castling(mr)) { aud.lose_castles++; continue; }
            if ((q.castling & req) != req) continue;
            assert(chk_pos.is_capture(mr));
            record_capture(chk_pos, mr, req, ctx + "+chk:" + mr.to_uci());
        }
    }

    void merge(const Nb5Dumper& o) {
        aud.merge(o.aud);
        nb5_rows.insert(nb5_rows.end(), o.nb5_rows.begin(), o.nb5_rows.end());
    }
};
'''

def must_replace(txt: str, old: str, new: str, tag: str) -> str:
    cnt = txt.count(old)
    assert cnt == 1, f"[{tag}] expected 1 match, got {cnt}:\n{old[:160]}"
    return txt.replace(old, new, 1)

def gen_dump_3c():
    txt = (T48 / "prove_3c_dbl_home_uu.cpp").read_text()
    txt = must_replace(txt, '#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"\n',
                       '#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"\n' + HDR, "3c_inc")
    txt = must_replace(txt, '    vector<string> fail_lines;\n};',
                       '    vector<string> fail_lines;\n    Nb5Dumper dumper;\n};', "3c_out")
    # Phase 0 Imm-C2
    txt = must_replace(txt,
        '                if (pos.is_capture(mv)) { gs.d1_cap++; continue; }\n'
        '                Position nxt = pos.push(mv);\n'
        '                if ((nxt.castling & req) != req) { gs.d1_lose++; continue; }\n'
        '                assert(!nxt.is_checkmate());\n'
        '                bool closed = false;\n'
        '                for (auto [nfi, sl] : f.next[1]) {',
        '                if (pos.is_capture(mv)) { gs.d1_cap++; gs.dumper.record_capture(pos, mv, req, "3c_imm:" + J.name); continue; }\n'
        '                Position nxt = pos.push(mv);\n'
        '                if ((nxt.castling & req) != req) { gs.d1_lose++; continue; }\n'
        '                assert(!nxt.is_checkmate());\n'
        '                bool closed = false;\n'
        '                for (auto [nfi, sl] : f.next[1]) {',
        "3c_p0")
    # Phase 1 Unlock
    txt = must_replace(txt,
        '                if (pos.is_capture(mv)) { gs.d1_cap++; continue; }\n'
        '                Position nxt = pos.push(mv);\n'
        '                if ((nxt.castling & req) != req) { gs.d1_lose++; continue; }\n'
        '                assert(!nxt.is_checkmate());\n'
        '                bool closed = false;\n'
        '                // (A) Direct BFS hit at turn=0 (Lower rook/opening step)',
        '                if (pos.is_capture(mv)) { gs.d1_cap++; gs.dumper.record_capture(pos, mv, req, "3c_unl:" + J.name); continue; }\n'
        '                Position nxt = pos.push(mv);\n'
        '                if ((nxt.castling & req) != req) { gs.d1_lose++; continue; }\n'
        '                assert(!nxt.is_checkmate());\n'
        '                bool closed = false;\n'
        '                // (A) Direct BFS hit at turn=0 (Lower rook/opening step)',
        "3c_p1")
    # Phase 2 D1
    txt = must_replace(txt,
        '                if (pos.is_capture(mv)) { gs.d1_cap++; continue; }\n'
        '                Position nxt = pos.push(mv);\n'
        '                if ((nxt.castling & req) != req) { gs.d1_lose++; continue; }\n'
        '                assert(!nxt.is_checkmate());\n'
        '                if (nxt.in_check()) {\n'
        '                    bool has_q = false;\n'
        '                    for (const Move& mr : nxt.legal_moves()) {\n'
        '                        if (nxt.is_capture(mr)) continue;\n'
        '                        if ((nxt.push(mr).castling & req) == req) { has_q = true; break; }\n'
        '                    }\n'
        '                    if (!has_q) { gs.d1_chk++; continue; }\n'
        '                }',
        '                if (pos.is_capture(mv)) { gs.d1_cap++; gs.dumper.record_capture(pos, mv, req, "3c_d1:" + J.name + ":d" + to_string(d)); continue; }\n'
        '                Position nxt = pos.push(mv);\n'
        '                if ((nxt.castling & req) != req) { gs.d1_lose++; continue; }\n'
        '                assert(!nxt.is_checkmate());\n'
        '                if (nxt.in_check()) {\n'
        '                    bool has_q = false;\n'
        '                    for (const Move& mr : nxt.legal_moves()) {\n'
        '                        if (nxt.is_capture(mr)) continue;\n'
        '                        if ((nxt.push(mr).castling & req) == req) { has_q = true; break; }\n'
        '                    }\n'
        '                    if (!has_q) { gs.d1_chk++; gs.dumper.record_forced_check(nxt, req, "3c_d1:" + J.name + ":d" + to_string(d)); continue; }\n'
        '                }',
        "3c_d1")
    # Phase 2 D2
    txt = must_replace(txt,
        '                        if (nxt.is_capture(m2)) { gs.d2_cap++; continue; }\n'
        '                        Position nxt2 = nxt.push(m2);\n'
        '                        if ((nxt2.castling & req) != req) { gs.d2_lose++; continue; }\n'
        '                        assert(!nxt2.is_checkmate());\n'
        '                        if (nxt2.in_check()) {\n'
        '                            bool has_q = false;\n'
        '                            for (const Move& mr : nxt2.legal_moves()) {\n'
        '                                if (nxt2.is_capture(mr)) continue;\n'
        '                                if ((nxt2.push(mr).castling & req) == req) { has_q = true; break; }\n'
        '                            }\n'
        '                            if (!has_q) { gs.d2_chk++; continue; }\n'
        '                        }',
        '                        if (nxt.is_capture(m2)) { gs.d2_cap++; gs.dumper.record_capture(nxt, m2, req, "3c_d2:" + J.name + ":d" + to_string(d)); continue; }\n'
        '                        Position nxt2 = nxt.push(m2);\n'
        '                        if ((nxt2.castling & req) != req) { gs.d2_lose++; continue; }\n'
        '                        assert(!nxt2.is_checkmate());\n'
        '                        if (nxt2.in_check()) {\n'
        '                            bool has_q = false;\n'
        '                            for (const Move& mr : nxt2.legal_moves()) {\n'
        '                                if (nxt2.is_capture(mr)) continue;\n'
        '                                if ((nxt2.push(mr).castling & req) == req) { has_q = true; break; }\n'
        '                            }\n'
        '                            if (!has_q) { gs.d2_chk++; gs.dumper.record_forced_check(nxt2, req, "3c_d2:" + J.name + ":d" + to_string(d)); continue; }\n'
        '                        }',
        "3c_d2")
    txt = must_replace(txt,
        '    return (ifail + ufail + t_fail) == 0 ? 0 : 1;\n}',
        '    Nb5Dumper gd;\n'
        '    for (const auto& o : i_outs) gd.merge(o.dumper);\n'
        '    for (const auto& o : u_outs) gd.merge(o.dumper);\n'
        '    for (const auto& o : outs) gd.merge(o.dumper);\n'
        '    ofstream fout("' + str(P5 / "exits_t48_3c.txt") + '");\n'
        '    assert(fout);\n'
        '    for (const auto& s : gd.nb5_rows) fout << "T48_3C_UU|" << s << "\\n";\n'
        '    cout << "DUMPED T48_3C_UU nb5_rows=" << gd.nb5_rows.size() << " total_caps=" << gd.aud.total_caps << "\\n";\n'
        '    return (ifail + ufail + t_fail) == 0 ? 0 : 1;\n}',
        "3c_end")
    (P5 / "dump_t48_3c.cpp").write_text(txt)

def gen_dump_3e():
    txt = (T48 / "prove_3e_dbl_home_ul.cpp").read_text()
    txt = must_replace(txt, '#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"\n',
                       '#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"\n' + HDR, "3e_inc")
    txt = must_replace(txt, '    vector<string> fail_lines;\n};',
                       '    vector<string> fail_lines;\n    Nb5Dumper dumper;\n};', "3e_out")
    # Phase 0
    txt = must_replace(txt,
        '                    if (pos.is_capture(mv)) { gs.d1_cap++; continue; }\n'
        '                    Position nxt = pos.push(mv);\n'
        '                    if ((nxt.castling & req) != req) { gs.d1_lose++; continue; }\n'
        '                    assert(!nxt.is_checkmate());\n'
        '                    if (nxt.in_check()) {\n'
        '                        bool has_q = false;\n'
        '                        for (const Move& mr : nxt.legal_moves()) {\n'
        '                            if (nxt.is_capture(mr)) continue;\n'
        '                            if ((nxt.push(mr).castling & req) == req) { has_q = true; break; }\n'
        '                        }\n'
        '                        if (!has_q) { gs.d1_chk++; continue; }\n'
        '                    }\n'
        '                    bool closed = false;\n'
        '                    if (pos.piece_type_at(mv.from) == KNIGHT) {',
        '                    if (pos.is_capture(mv)) { gs.d1_cap++; gs.dumper.record_capture(pos, mv, req, "3e_imm:" + J.name); continue; }\n'
        '                    Position nxt = pos.push(mv);\n'
        '                    if ((nxt.castling & req) != req) { gs.d1_lose++; continue; }\n'
        '                    assert(!nxt.is_checkmate());\n'
        '                    if (nxt.in_check()) {\n'
        '                        bool has_q = false;\n'
        '                        for (const Move& mr : nxt.legal_moves()) {\n'
        '                            if (nxt.is_capture(mr)) continue;\n'
        '                            if ((nxt.push(mr).castling & req) == req) { has_q = true; break; }\n'
        '                        }\n'
        '                        if (!has_q) { gs.d1_chk++; gs.dumper.record_forced_check(nxt, req, "3e_imm:" + J.name); continue; }\n'
        '                    }\n'
        '                    bool closed = false;\n'
        '                    if (pos.piece_type_at(mv.from) == KNIGHT) {',
        "3e_p0")
    # Phase 2 D1
    txt = must_replace(txt,
        '                    if (pos.is_capture(mv)) { gs.d1_cap++; continue; }\n'
        '                    Position nxt = pos.push(mv);\n'
        '                    if ((nxt.castling & req) != req) { gs.d1_lose++; continue; }\n'
        '                    assert(!nxt.is_checkmate());\n'
        '                    if (nxt.in_check()) {\n'
        '                        bool has_q = false;\n'
        '                        for (const Move& mr : nxt.legal_moves()) {\n'
        '                            if (nxt.is_capture(mr)) continue;\n'
        '                            if ((nxt.push(mr).castling & req) == req) { has_q = true; break; }\n'
        '                        }\n'
        '                        if (!has_q) { gs.d1_chk++; continue; }\n'
        '                    }\n'
        '                    bool closed = false;\n'
        '                    PieceType pt = pos.piece_type_at(mv.from);',
        '                    if (pos.is_capture(mv)) { gs.d1_cap++; gs.dumper.record_capture(pos, mv, req, "3e_d1:" + J.name + ":m" + to_string(J.mode) + ":d" + to_string(d)); continue; }\n'
        '                    Position nxt = pos.push(mv);\n'
        '                    if ((nxt.castling & req) != req) { gs.d1_lose++; continue; }\n'
        '                    assert(!nxt.is_checkmate());\n'
        '                    if (nxt.in_check()) {\n'
        '                        bool has_q = false;\n'
        '                        for (const Move& mr : nxt.legal_moves()) {\n'
        '                            if (nxt.is_capture(mr)) continue;\n'
        '                            if ((nxt.push(mr).castling & req) == req) { has_q = true; break; }\n'
        '                        }\n'
        '                        if (!has_q) { gs.d1_chk++; gs.dumper.record_forced_check(nxt, req, "3e_d1:" + J.name + ":m" + to_string(J.mode) + ":d" + to_string(d)); continue; }\n'
        '                    }\n'
        '                    bool closed = false;\n'
        '                    PieceType pt = pos.piece_type_at(mv.from);',
        "3e_d1")
    # Phase 2 D2
    txt = must_replace(txt,
        '                            if (nxt.is_capture(m2)) { gs.d2_cap++; continue; }\n'
        '                            Position nxt2 = nxt.push(m2);\n'
        '                            if ((nxt2.castling & req) != req) { gs.d2_lose++; continue; }\n'
        '                            assert(!nxt2.is_checkmate());\n'
        '                            if (nxt2.in_check()) {\n'
        '                                bool has_q = false;\n'
        '                                for (const Move& mr : nxt2.legal_moves()) {\n'
        '                                    if (nxt2.is_capture(mr)) continue;\n'
        '                                    if ((nxt2.push(mr).castling & req) == req) { has_q = true; break; }\n'
        '                                }\n'
        '                                if (!has_q) { gs.d2_chk++; continue; }\n'
        '                            }',
        '                            if (nxt.is_capture(m2)) { gs.d2_cap++; gs.dumper.record_capture(nxt, m2, req, "3e_d2:" + J.name + ":m" + to_string(J.mode) + ":d" + to_string(d) + ":mv=" + mv.to_uci()); continue; }\n'
        '                            Position nxt2 = nxt.push(m2);\n'
        '                            if ((nxt2.castling & req) != req) { gs.d2_lose++; continue; }\n'
        '                            assert(!nxt2.is_checkmate());\n'
        '                            if (nxt2.in_check()) {\n'
        '                                bool has_q = false;\n'
        '                                for (const Move& mr : nxt2.legal_moves()) {\n'
        '                                    if (nxt2.is_capture(mr)) continue;\n'
        '                                    if ((nxt2.push(mr).castling & req) == req) { has_q = true; break; }\n'
        '                                }\n'
        '                                if (!has_q) { gs.d2_chk++; gs.dumper.record_forced_check(nxt2, req, "3e_d2:" + J.name + ":m" + to_string(J.mode) + ":d" + to_string(d)); continue; }\n'
        '                            }',
        "3e_d2")
    txt = must_replace(txt,
        '    return (ifail + ufail + pfail) == 0 ? 0 : 1;\n}',
        '    Nb5Dumper gd;\n'
        '    for (const auto& o : i_outs) gd.merge(o.dumper);\n'
        '    for (const auto& o : u_outs) gd.merge(o.dumper);\n'
        '    for (const auto& o : p_outs) gd.merge(o.dumper);\n'
        '    ofstream fout("' + str(P5 / "exits_t48_3e.txt") + '");\n'
        '    assert(fout);\n'
        '    for (const auto& s : gd.nb5_rows) fout << "T48_3E_UL|" << s << "\\n";\n'
        '    cout << "DUMPED T48_3E_UL nb5_rows=" << gd.nb5_rows.size() << " total_caps=" << gd.aud.total_caps << "\\n";\n'
        '    return (ifail + ufail + pfail) == 0 ? 0 : 1;\n}',
        "3e_end")
    (P5 / "dump_t48_3e.cpp").write_text(txt)

def gen_dump_b2():
    txt = (T48 / "close_b2_286.cpp").read_text()
    txt = must_replace(txt, '#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"\n',
                       '#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"\n' + HDR, "b2_inc")
    txt = must_replace(txt,
        '    map<string, long long> stats;',
        '    map<string, long long> stats;\n    Nb5Dumper dumper;',
        "b2_decl")
    txt = must_replace(txt,
        '            if (b0.is_capture(m1)) { stats["D1_CAP"]++; continue; }\n'
        '            Position b1 = b0.push(m1);\n'
        '            if ((b1.castling & req) != req) { stats["D1_LOSE_TAG"]++; continue; }\n'
        '            assert(!b1.is_checkmate());\n'
        '            if (b1.in_check()) {\n'
        '                bool has_q = false;\n'
        '                for (const Move& mr : b1.legal_moves()) {\n'
        '                    if (b1.is_capture(mr)) continue;\n'
        '                    if ((b1.push(mr).castling & req) == req) { has_q = true; break; }\n'
        '                }\n'
        '                if (!has_q) { stats["D1_CHK_FORCED"]++; continue; }\n'
        '            }',
        '            if (b0.is_capture(m1)) { stats["D1_CAP"]++; dumper.record_capture(b0, m1, req, "b2_d1:" + to_string(r.id) + ":" + r.cap1 + "_" + r.cap2); continue; }\n'
        '            Position b1 = b0.push(m1);\n'
        '            if ((b1.castling & req) != req) { stats["D1_LOSE_TAG"]++; continue; }\n'
        '            assert(!b1.is_checkmate());\n'
        '            if (b1.in_check()) {\n'
        '                bool has_q = false;\n'
        '                for (const Move& mr : b1.legal_moves()) {\n'
        '                    if (b1.is_capture(mr)) continue;\n'
        '                    if ((b1.push(mr).castling & req) == req) { has_q = true; break; }\n'
        '                }\n'
        '                if (!has_q) { stats["D1_CHK_FORCED"]++; dumper.record_forced_check(b1, req, "b2_d1:" + to_string(r.id)); continue; }\n'
        '            }',
        "b2_d1")
    txt = must_replace(txt,
        '                if (b1.is_capture(m2)) { stats["D2_CAP"]++; continue; }\n'
        '                Position b2 = b1.push(m2);\n'
        '                if ((b2.castling & req) != req) { stats["D2_LOSE_TAG"]++; continue; }\n'
        '                assert(!b2.is_checkmate());\n'
        '                if (b2.in_check()) {\n'
        '                    bool has_q = false;\n'
        '                    for (const Move& mr : b2.legal_moves()) {\n'
        '                        if (b2.is_capture(mr)) continue;\n'
        '                        if ((b2.push(mr).castling & req) == req) { has_q = true; break; }\n'
        '                    }\n'
        '                    if (!has_q) { stats["D2_CHK_FORCED"]++; continue; }\n'
        '                }',
        '                if (b1.is_capture(m2)) { stats["D2_CAP"]++; dumper.record_capture(b1, m2, req, "b2_d2:" + to_string(r.id) + ":" + r.cap1 + "_" + r.cap2 + ":m1=" + m1.to_uci()); continue; }\n'
        '                Position b2 = b1.push(m2);\n'
        '                if ((b2.castling & req) != req) { stats["D2_LOSE_TAG"]++; continue; }\n'
        '                assert(!b2.is_checkmate());\n'
        '                if (b2.in_check()) {\n'
        '                    bool has_q = false;\n'
        '                    for (const Move& mr : b2.legal_moves()) {\n'
        '                        if (b2.is_capture(mr)) continue;\n'
        '                        if ((b2.push(mr).castling & req) == req) { has_q = true; break; }\n'
        '                    }\n'
        '                    if (!has_q) { stats["D2_CHK_FORCED"]++; dumper.record_forced_check(b2, req, "b2_d2:" + to_string(r.id) + ":m1=" + m1.to_uci()); continue; }\n'
        '                }',
        "b2_d2")
    txt = must_replace(txt,
        '                            if (b2.is_capture(m3)) { stats["D3_R222_CAP"]++; continue; }\n'
        '                            Position b3 = b2.push(m3);\n'
        '                            if ((b3.castling & req) != req) { stats["D3_R222_LOSE"]++; continue; }',
        '                            if (b2.is_capture(m3)) { stats["D3_R222_CAP"]++; dumper.record_capture(b2, m3, req, "b2_d3_r222"); continue; }\n'
        '                            Position b3 = b2.push(m3);\n'
        '                            if ((b3.castling & req) != req) { stats["D3_R222_LOSE"]++; continue; }',
        "b2_d3")
    txt = must_replace(txt,
        '    return (closed_roots == 286 && fail_leaves == 0) ? 0 : 1;\n}',
        '    ofstream fout("' + str(P5 / "exits_t48_b2.txt") + '");\n'
        '    assert(fout);\n'
        '    for (const auto& s : dumper.nb5_rows) fout << "T48_B2_286|" << s << "\\n";\n'
        '    cout << "DUMPED T48_B2_286 nb5_rows=" << dumper.nb5_rows.size() << " total_caps=" << dumper.aud.total_caps << "\\n";\n'
        '    return (closed_roots == 286 && fail_leaves == 0) ? 0 : 1;\n}',
        "b2_end")
    (P5 / "dump_t48_b2.cpp").write_text(txt)

if __name__ == "__main__":
    gen_dump_3c()
    gen_dump_3e()
    gen_dump_b2()
    print("Generated dump_t48_{3c,3e,b2}.cpp in p5_domino_stage4/!")
