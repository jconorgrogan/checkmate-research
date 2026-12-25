#!/usr/bin/env python3
"""Generate clean-room instrumented copies (strictly inside stage3/) of t48's 4 BFS/tree C++20 solvers:
  - prove_3c_dbl_home_uu.cpp -> stage3/audit_t48_3c.cpp
  - prove_3e_dbl_home_ul.cpp -> stage3/audit_t48_3e.cpp
  - prove_3b_postd_v2.cpp    -> stage3/audit_t48_3b.cpp
  - close_b2_286.cpp         -> stage3/audit_t48_b2_286.cpp
so that EVERY SINGLE capture, forced-check, EP, and lose-tag prune site in t48 is audited with 100%
exact traversal fidelity inside clean_chess.hpp!
"""
assert __debug__, "Must run WITHOUT -O!"
from pathlib import Path

T48 = Path("/Users/computer/checkmate-work/tracks/t48_30p_15_16_closer")
S3 = Path("/Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3")

HDR_INC = '#include "/Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3/audit_stats.hpp"\nusing namespace stage3_audit;\n'

def must_replace(txt: str, old: str, new: str, tag: str) -> str:
    cnt = txt.count(old)
    assert cnt == 1, f"[{tag}] expected 1 match for snippet, got {cnt}:\n{old[:160]}"
    return txt.replace(old, new, 1)

def gen_audit_3c():
    txt = (T48 / "prove_3c_dbl_home_uu.cpp").read_text()
    txt = must_replace(txt, '#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"\n',
                       '#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"\n' + HDR_INC, "3c_inc")
    txt = must_replace(txt, '    vector<string> fail_lines;\n};',
                       '    vector<string> fail_lines;\n    ExitAudit aud;\n};', "3c_out")
    # Phase 0 Imm-C2:
    txt = must_replace(txt,
        '                if (pos.is_capture(mv)) { gs.d1_cap++; continue; }\n'
        '                Position nxt = pos.push(mv);\n'
        '                if ((nxt.castling & req) != req) { gs.d1_lose++; continue; }\n'
        '                assert(!nxt.is_checkmate());\n'
        '                bool closed = false;\n'
        '                for (auto [nfi, sl] : f.next[1]) {',
        '                if (pos.is_capture(mv)) { gs.d1_cap++; gs.aud.record_capture(pos, mv, "3c_imm:" + J.name); continue; }\n'
        '                if (pos.is_castling(mv)) { gs.aud.lose_castles++; }\n'
        '                Position nxt = pos.push(mv);\n'
        '                if ((nxt.castling & req) != req) { gs.d1_lose++; continue; }\n'
        '                assert(!nxt.is_checkmate());\n'
        '                if (nxt.has_legal_en_passant()) gs.aud.ep_on_quiet++;\n'
        '                bool closed = false;\n'
        '                for (auto [nfi, sl] : f.next[1]) {',
        "3c_p0")
    # Phase 1 Unlock:
    txt = must_replace(txt,
        '                if (pos.is_capture(mv)) { gs.d1_cap++; continue; }\n'
        '                Position nxt = pos.push(mv);\n'
        '                if ((nxt.castling & req) != req) { gs.d1_lose++; continue; }\n'
        '                assert(!nxt.is_checkmate());\n'
        '                bool closed = false;\n'
        '                // (A) Direct BFS hit at turn=0 (Lower rook/opening step)',
        '                if (pos.is_capture(mv)) { gs.d1_cap++; gs.aud.record_capture(pos, mv, "3c_unl:" + J.name); continue; }\n'
        '                if (pos.is_castling(mv)) { gs.aud.lose_castles++; }\n'
        '                Position nxt = pos.push(mv);\n'
        '                if ((nxt.castling & req) != req) { gs.d1_lose++; continue; }\n'
        '                assert(!nxt.is_checkmate());\n'
        '                if (nxt.has_legal_en_passant()) gs.aud.ep_on_quiet++;\n'
        '                bool closed = false;\n'
        '                // (A) Direct BFS hit at turn=0 (Lower rook/opening step)',
        "3c_p1")
    # Phase 2 D1:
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
        '                if (pos.is_capture(mv)) { gs.d1_cap++; gs.aud.record_capture(pos, mv, "3c_d1:" + J.name + ":d" + to_string(d)); continue; }\n'
        '                if (pos.is_castling(mv)) { gs.aud.lose_castles++; }\n'
        '                Position nxt = pos.push(mv);\n'
        '                if ((nxt.castling & req) != req) { gs.d1_lose++; continue; }\n'
        '                assert(!nxt.is_checkmate());\n'
        '                if (nxt.in_check()) {\n'
        '                    bool has_q = false;\n'
        '                    for (const Move& mr : nxt.legal_moves()) {\n'
        '                        if (nxt.is_capture(mr)) continue;\n'
        '                        if ((nxt.push(mr).castling & req) == req) { has_q = true; break; }\n'
        '                    }\n'
        '                    if (!has_q) { gs.d1_chk++; gs.aud.record_forced_check(nxt, req, "3c_d1:" + J.name + ":d" + to_string(d)); continue; }\n'
        '                }\n'
        '                if (nxt.has_legal_en_passant()) gs.aud.ep_on_quiet++;',
        "3c_d1")
    # Phase 2 D2:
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
        '                        if (nxt.is_capture(m2)) { gs.d2_cap++; gs.aud.record_capture(nxt, m2, "3c_d2:" + J.name + ":d" + to_string(d)); continue; }\n'
        '                        if (nxt.is_castling(m2)) { gs.aud.lose_castles++; }\n'
        '                        Position nxt2 = nxt.push(m2);\n'
        '                        if ((nxt2.castling & req) != req) { gs.d2_lose++; continue; }\n'
        '                        assert(!nxt2.is_checkmate());\n'
        '                        if (nxt2.in_check()) {\n'
        '                            bool has_q = false;\n'
        '                            for (const Move& mr : nxt2.legal_moves()) {\n'
        '                                if (nxt2.is_capture(mr)) continue;\n'
        '                                if ((nxt2.push(mr).castling & req) == req) { has_q = true; break; }\n'
        '                            }\n'
        '                            if (!has_q) { gs.d2_chk++; gs.aud.record_forced_check(nxt2, req, "3c_d2:" + J.name + ":d" + to_string(d)); continue; }\n'
        '                        }\n'
        '                        if (nxt2.has_legal_en_passant()) gs.aud.ep_on_quiet++;',
        "3c_d2")
    # Print merged audit at end of main:
    txt = must_replace(txt,
        '    return (ifail + ufail + t_fail) == 0 ? 0 : 1;\n}',
        '    ExitAudit ga;\n'
        '    for (const auto& o : i_outs) ga.merge(o.aud);\n'
        '    for (const auto& o : u_outs) ga.merge(o.aud);\n'
        '    for (const auto& o : outs) ga.merge(o.aud);\n'
        '    ga.print_summary("T48_3C_UU", "/Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3/sigs_t48_3c.txt");\n'
        '    assert(ga.lose_castles == 0);\n'
        '    return (ifail + ufail + t_fail) == 0 ? 0 : 1;\n}',
        "3c_end")
    (S3 / "audit_t48_3c.cpp").write_text(txt)

def gen_audit_3e():
    txt = (T48 / "prove_3e_dbl_home_ul.cpp").read_text()
    txt = must_replace(txt, '#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"\n',
                       '#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"\n' + HDR_INC, "3e_inc")
    txt = must_replace(txt, '    vector<string> fail_lines;\n};',
                       '    vector<string> fail_lines;\n    ExitAudit aud;\n};', "3e_out")
    # Phase 0 Imm-C2:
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
        '                    if (pos.is_capture(mv)) { gs.d1_cap++; gs.aud.record_capture(pos, mv, "3e_imm:" + J.name); continue; }\n'
        '                    if (pos.is_castling(mv)) { gs.aud.lose_castles++; }\n'
        '                    Position nxt = pos.push(mv);\n'
        '                    if ((nxt.castling & req) != req) { gs.d1_lose++; continue; }\n'
        '                    assert(!nxt.is_checkmate());\n'
        '                    if (nxt.in_check()) {\n'
        '                        bool has_q = false;\n'
        '                        for (const Move& mr : nxt.legal_moves()) {\n'
        '                            if (nxt.is_capture(mr)) continue;\n'
        '                            if ((nxt.push(mr).castling & req) == req) { has_q = true; break; }\n'
        '                        }\n'
        '                        if (!has_q) { gs.d1_chk++; gs.aud.record_forced_check(nxt, req, "3e_imm:" + J.name); continue; }\n'
        '                    }\n'
        '                    if (nxt.has_legal_en_passant()) gs.aud.ep_on_quiet++;\n'
        '                    bool closed = false;\n'
        '                    if (pos.piece_type_at(mv.from) == KNIGHT) {',
        "3e_p0")
    # Phase 2 D1:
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
        '                    if (pos.is_capture(mv)) { gs.d1_cap++; gs.aud.record_capture(pos, mv, "3e_d1:" + J.name + ":m" + to_string(J.mode) + ":d" + to_string(d)); continue; }\n'
        '                    if (pos.is_castling(mv)) { gs.aud.lose_castles++; }\n'
        '                    Position nxt = pos.push(mv);\n'
        '                    if ((nxt.castling & req) != req) { gs.d1_lose++; continue; }\n'
        '                    assert(!nxt.is_checkmate());\n'
        '                    if (nxt.in_check()) {\n'
        '                        bool has_q = false;\n'
        '                        for (const Move& mr : nxt.legal_moves()) {\n'
        '                            if (nxt.is_capture(mr)) continue;\n'
        '                            if ((nxt.push(mr).castling & req) == req) { has_q = true; break; }\n'
        '                        }\n'
        '                        if (!has_q) { gs.d1_chk++; gs.aud.record_forced_check(nxt, req, "3e_d1:" + J.name + ":m" + to_string(J.mode) + ":d" + to_string(d)); continue; }\n'
        '                    }\n'
        '                    if (nxt.has_legal_en_passant()) gs.aud.ep_on_quiet++;\n'
        '                    bool closed = false;\n'
        '                    PieceType pt = pos.piece_type_at(mv.from);',
        "3e_d1")
    # Phase 2 D2:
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
        '                            if (nxt.is_capture(m2)) { gs.d2_cap++; gs.aud.record_capture(nxt, m2, "3e_d2:" + J.name + ":m" + to_string(J.mode) + ":d" + to_string(d) + ":mv=" + mv.to_uci()); continue; }\n'
        '                            if (nxt.is_castling(m2)) { gs.aud.lose_castles++; }\n'
        '                            Position nxt2 = nxt.push(m2);\n'
        '                            if ((nxt2.castling & req) != req) { gs.d2_lose++; continue; }\n'
        '                            assert(!nxt2.is_checkmate());\n'
        '                            if (nxt2.in_check()) {\n'
        '                                bool has_q = false;\n'
        '                                for (const Move& mr : nxt2.legal_moves()) {\n'
        '                                    if (nxt2.is_capture(mr)) continue;\n'
        '                                    if ((nxt2.push(mr).castling & req) == req) { has_q = true; break; }\n'
        '                                }\n'
        '                                if (!has_q) { gs.d2_chk++; gs.aud.record_forced_check(nxt2, req, "3e_d2:" + J.name + ":m" + to_string(J.mode) + ":d" + to_string(d)); continue; }\n'
        '                            }\n'
        '                            if (nxt2.has_legal_en_passant()) gs.aud.ep_on_quiet++;',
        "3e_d2")
    txt = must_replace(txt,
        '    return (ifail + ufail + pfail) == 0 ? 0 : 1;\n}',
        '    ExitAudit ga;\n'
        '    for (const auto& o : i_outs) ga.merge(o.aud);\n'
        '    for (const auto& o : u_outs) ga.merge(o.aud);\n'
        '    for (const auto& o : p_outs) ga.merge(o.aud);\n'
        '    ga.print_summary("T48_3E_UL", "/Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3/sigs_t48_3e.txt");\n'
        '    assert(ga.lose_castles == 0);\n'
        '    return (ifail + ufail + pfail) == 0 ? 0 : 1;\n}',
        "3e_end")
    (S3 / "audit_t48_3e.cpp").write_text(txt)

def gen_audit_3b():
    txt = (T48 / "prove_3b_postd_v2.cpp").read_text()
    txt = must_replace(txt, '#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"\n',
                       '#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"\n' + HDR_INC, "3b_inc")
    txt = must_replace(txt, '    vector<string> fail_lines;\n};',
                       '    vector<string> fail_lines;\n    ExitAudit aud;\n};', "3b_out")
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
        '                if (pos.is_capture(mv)) { gs.d1_cap++; gs.aud.record_capture(pos, mv, "3b_d1:" + J.name + ":d" + to_string(d)); continue; }\n'
        '                if (pos.is_castling(mv)) { gs.aud.lose_castles++; }\n'
        '                Position nxt = pos.push(mv);\n'
        '                if ((nxt.castling & req) != req) { gs.d1_lose++; continue; }\n'
        '                assert(!nxt.is_checkmate());\n'
        '                if (nxt.in_check()) {\n'
        '                    bool has_q = false;\n'
        '                    for (const Move& mr : nxt.legal_moves()) {\n'
        '                        if (nxt.is_capture(mr)) continue;\n'
        '                        if ((nxt.push(mr).castling & req) == req) { has_q = true; break; }\n'
        '                    }\n'
        '                    if (!has_q) { gs.d1_chk++; gs.aud.record_forced_check(nxt, req, "3b_d1:" + J.name + ":d" + to_string(d)); continue; }\n'
        '                }\n'
        '                if (nxt.has_legal_en_passant()) gs.aud.ep_on_quiet++;',
        "3b_d1")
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
        '                        if (nxt.is_capture(m2)) { gs.d2_cap++; gs.aud.record_capture(nxt, m2, "3b_d2:" + J.name + ":d" + to_string(d)); continue; }\n'
        '                        if (nxt.is_castling(m2)) { gs.aud.lose_castles++; }\n'
        '                        Position nxt2 = nxt.push(m2);\n'
        '                        if ((nxt2.castling & req) != req) { gs.d2_lose++; continue; }\n'
        '                        assert(!nxt2.is_checkmate());\n'
        '                        if (nxt2.in_check()) {\n'
        '                            bool has_q = false;\n'
        '                            for (const Move& mr : nxt2.legal_moves()) {\n'
        '                                if (nxt2.is_capture(mr)) continue;\n'
        '                                if ((nxt2.push(mr).castling & req) == req) { has_q = true; break; }\n'
        '                            }\n'
        '                            if (!has_q) { gs.d2_chk++; gs.aud.record_forced_check(nxt2, req, "3b_d2:" + J.name + ":d" + to_string(d)); continue; }\n'
        '                        }\n'
        '                        if (nxt2.has_legal_en_passant()) gs.aud.ep_on_quiet++;',
        "3b_d2")
    txt = must_replace(txt,
        '    return t_fail == 0 ? 0 : 1;\n}',
        '    ExitAudit ga;\n'
        '    for (const auto& o : m3_outs) ga.merge(o.aud);\n'
        '    for (const auto& o : outs) ga.merge(o.aud);\n'
        '    ga.print_summary("T48_3B", "/Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3/sigs_t48_3b.txt");\n'
        '    assert(ga.lose_castles == 0);\n'
        '    return t_fail == 0 ? 0 : 1;\n}',
        "3b_end")
    (S3 / "audit_t48_3b.cpp").write_text(txt)

def gen_audit_b2_286():
    txt = (T48 / "close_b2_286.cpp").read_text()
    txt = must_replace(txt, '#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"\n',
                       '#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"\n' + HDR_INC, "b2_inc")
    txt = must_replace(txt,
        '    map<string, long long> stats;',
        '    map<string, long long> stats;\n    ExitAudit aud;',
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
        '            if (b0.is_capture(m1)) { stats["D1_CAP"]++; aud.record_capture(b0, m1, "b2_d1:" + to_string(r.id) + ":" + r.cap1 + "_" + r.cap2); continue; }\n'
        '            if (b0.is_castling(m1)) { aud.lose_castles++; }\n'
        '            Position b1 = b0.push(m1);\n'
        '            if ((b1.castling & req) != req) { stats["D1_LOSE_TAG"]++; continue; }\n'
        '            assert(!b1.is_checkmate());\n'
        '            if (b1.in_check()) {\n'
        '                bool has_q = false;\n'
        '                for (const Move& mr : b1.legal_moves()) {\n'
        '                    if (b1.is_capture(mr)) continue;\n'
        '                    if ((b1.push(mr).castling & req) == req) { has_q = true; break; }\n'
        '                }\n'
        '                if (!has_q) { stats["D1_CHK_FORCED"]++; aud.record_forced_check(b1, req, "b2_d1:" + to_string(r.id)); continue; }\n'
        '            }\n'
        '            if (b1.has_legal_en_passant()) aud.ep_on_quiet++;',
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
        '                if (b1.is_capture(m2)) { stats["D2_CAP"]++; aud.record_capture(b1, m2, "b2_d2:" + to_string(r.id) + ":" + r.cap1 + "_" + r.cap2 + ":m1=" + m1.to_uci()); continue; }\n'
        '                if (b1.is_castling(m2)) { aud.lose_castles++; }\n'
        '                Position b2 = b1.push(m2);\n'
        '                if ((b2.castling & req) != req) { stats["D2_LOSE_TAG"]++; continue; }\n'
        '                assert(!b2.is_checkmate());\n'
        '                if (b2.in_check()) {\n'
        '                    bool has_q = false;\n'
        '                    for (const Move& mr : b2.legal_moves()) {\n'
        '                        if (b2.is_capture(mr)) continue;\n'
        '                        if ((b2.push(mr).castling & req) == req) { has_q = true; break; }\n'
        '                    }\n'
        '                    if (!has_q) { stats["D2_CHK_FORCED"]++; aud.record_forced_check(b2, req, "b2_d2:" + to_string(r.id) + ":m1=" + m1.to_uci()); continue; }\n'
        '                }\n'
        '                if (b2.has_legal_en_passant()) aud.ep_on_quiet++;',
        "b2_d2")
    txt = must_replace(txt,
        '                            if (b2.is_capture(m3)) { stats["D3_R222_CAP"]++; continue; }\n'
        '                            Position b3 = b2.push(m3);\n'
        '                            if ((b3.castling & req) != req) { stats["D3_R222_LOSE"]++; continue; }',
        '                            if (b2.is_capture(m3)) { stats["D3_R222_CAP"]++; aud.record_capture(b2, m3, "b2_d3_r222"); continue; }\n'
        '                            if (b2.is_castling(m3)) { aud.lose_castles++; }\n'
        '                            Position b3 = b2.push(m3);\n'
        '                            if ((b3.castling & req) != req) { stats["D3_R222_LOSE"]++; continue; }',
        "b2_d3")
    txt = must_replace(txt,
        '    return (closed_roots == 286 && fail_leaves == 0) ? 0 : 1;\n}',
        '    aud.print_summary("T48_B2_286", "/Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3/sigs_t48_b2.txt");\n'
        '    assert(aud.lose_castles == 0);\n'
        '    return (closed_roots == 286 && fail_leaves == 0) ? 0 : 1;\n}',
        "b2_end")
    (S3 / "audit_t48_b2_286.cpp").write_text(txt)

if __name__ == "__main__":
    gen_audit_3c()
    gen_audit_3e()
    gen_audit_3b()
    gen_audit_b2_286()
    print("Generated all 4 instrumented t48 clean-room audit C++20 sources inside stage3/!")
