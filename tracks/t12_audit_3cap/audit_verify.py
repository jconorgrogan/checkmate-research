"""Deep audit of Three-Captures/Verify.py and extraction of all 44 handoff shapes."""
import sys
import collections
import json
import time
import chess as c
import multiprocessing as mp

sys.path.insert(0, "/Users/computer/checkmate-work/extracted/Three-Captures")
import Verify as V

M = c.Move.from_uci
S = c.parse_square


def audit_start(start):
    b = c.Board()
    if start != '-':
        b.turn = False
        b.push_uci(start)
    seen = 0
    tally = collections.Counter()
    shapes = {}  # (r, desc) -> dict with count, sample_moves, sample_fen, black_occ_union_r14, castling_union, black_pieces_counts
    att3_mates = 0
    att3_mate_examples = []
    att3_pieces_hist = collections.Counter()
    white3_mates = 0
    white_in_check_nodes = 0
    max_depth = 0
    white_checkmated_at_ge30 = 0

    def visit():
        nonlocal seen, att3_mates, white3_mates, white_in_check_nodes, max_depth, white_checkmated_at_ge30
        assert b.turn and len(b.move_stack) <= 16
        seen += 1
        if len(b.move_stack) > max_depth:
            max_depth = len(b.move_stack)
        cnt = b.occupied.bit_count()
        if cnt <= 29:
            tally['attacker third'] += 1
            att3_pieces_hist[cnt] += 1
            if b.is_checkmate():
                att3_mates += 1
                if len(att3_mate_examples) < 5:
                    att3_mate_examples.append((start, [m.uci() for m in b.move_stack], b.fen()))
            return
        if b.is_checkmate():
            white_checkmated_at_ge30 += 1
        if b.is_check():
            white_in_check_nodes += 1
        for s in V.opts(b):
            m = M(s)
            if b.is_legal(m):
                break
        else:
            raise RuntimeError(b.fen(), b.move_stack)
        b.push(m)
        r = V.end(b)
        if r:
            V.check(b, r)
            tally[r] += 1
            if r == '3':
                if b.is_checkmate():
                    white3_mates += 1
            else:
                key = (r, V.desc(b))
                d = shapes.get(key)
                b_occ_r14 = b.occupied_co[0] & 0x00000000FFFFFFFF
                b_knights_r14 = (b.occupied_co[0] & b.knights) & 0x00000000FFFFFFFF
                b_sliders_r14 = (b.occupied_co[0] & (b.queens | b.rooks | b.bishops)) & 0x00000000FFFFFFFF
                b_pawns_r14 = (b.occupied_co[0] & b.pawns) & 0x00000000FFFFFFFF
                b_king_r14 = (b.occupied_co[0] & b.kings) & 0x00000000FFFFFFFF
                if d is None:
                    shapes[key] = {
                        'count': 1,
                        'sample_start': start,
                        'sample_moves': [mv.uci() for mv in b.move_stack],
                        'sample_fen': b.fen(),
                        'b_occ_r14_union': b_occ_r14,
                        'b_knights_r14_union': b_knights_r14,
                        'b_sliders_r14_union': b_sliders_r14,
                        'b_pawns_r14_union': b_pawns_r14,
                        'b_king_r14_union': b_king_r14,
                        'b_occ_r12_union': b.occupied_co[0] & 0xFFFF,
                        'b_occ_r14_samples': [(start, [mv.uci() for mv in b.move_stack], b.fen())],
                        'starts': {start},
                        'black_mat_set': {tuple(sorted(
                            (c.piece_symbol(b.piece_type_at(sq)) for sq in c.scan_forward(b.occupied_co[0]))
                        ))},
                        'max_plies': len(b.move_stack),
                        'min_plies': len(b.move_stack),
                    }
                else:
                    d['count'] += 1
                    d['b_occ_r14_union'] |= b_occ_r14
                    d['b_knights_r14_union'] |= b_knights_r14
                    d['b_sliders_r14_union'] |= b_sliders_r14
                    d['b_pawns_r14_union'] |= b_pawns_r14
                    d['b_king_r14_union'] |= b_king_r14
                    d['b_occ_r12_union'] |= (b.occupied_co[0] & 0xFFFF)
                    d['starts'].add(start)
                    d['black_mat_set'].add(tuple(sorted(
                        (c.piece_symbol(b.piece_type_at(sq)) for sq in c.scan_forward(b.occupied_co[0]))
                    )))
                    if len(b.move_stack) > d['max_plies']:
                        d['max_plies'] = len(b.move_stack)
                    if len(b.move_stack) < d['min_plies']:
                        d['min_plies'] = len(b.move_stack)
                    if len(d['b_occ_r14_samples']) < 3 and b_occ_r14 != 0:
                        d['b_occ_r14_samples'].append((start, [mv.uci() for mv in b.move_stack], b.fen()))
        else:
            replies = list(b.legal_moves)
            assert replies
            for a in replies:
                b.push(a)
                visit()
                b.pop()
        b.pop()

    visit()
    # convert sets to lists for pickling
    for d in shapes.values():
        d['starts'] = sorted(d['starts'])
        d['black_mat_set'] = sorted(d['black_mat_set'])
    return {
        'start': start,
        'seen': seen,
        'tally': dict(tally),
        'shapes': shapes,
        'att3_mates': att3_mates,
        'att3_mate_examples': att3_mate_examples,
        'att3_pieces_hist': dict(att3_pieces_hist),
        'white3_mates': white3_mates,
        'white_in_check_nodes': white_in_check_nodes,
        'max_depth': max_depth,
        'white_checkmated_at_ge30': white_checkmated_at_ge30,
    }


def sq_list(bb):
    return [c.square_name(sq) for sq in c.scan_forward(bb)]


if __name__ == '__main__':
    t0 = time.time()
    b0 = c.Board()
    b0.turn = False
    starts = ['-'] + [m.uci() for m in b0.legal_moves]
    print(f"Total starts: {len(starts)} -> {starts}")
    assert len(starts) == 21

    with mp.Pool(8) as pool:
        results = list(pool.imap(audit_start, starts))

    total_seen = sum(r['seen'] for r in results)
    total_tally = collections.Counter()
    all_shapes = {}
    total_att3_mates = 0
    att3_mate_examples = []
    att3_pieces_hist = collections.Counter()
    total_white3_mates = 0
    total_white_checkmated = 0
    max_depth = 0

    for r in results:
        total_tally.update(r['tally'])
        total_att3_mates += r['att3_mates']
        att3_mate_examples.extend(r['att3_mate_examples'])
        att3_pieces_hist.update(r['att3_pieces_hist'])
        total_white3_mates += r['white3_mates']
        total_white_checkmated += r['white_checkmated_at_ge30']
        max_depth = max(max_depth, r['max_depth'])
        for k, d in r['shapes'].items():
            if k not in all_shapes:
                all_shapes[k] = dict(d)
                all_shapes[k]['starts'] = set(d['starts'])
                all_shapes[k]['black_mat_set'] = set(d['black_mat_set'])
            else:
                a = all_shapes[k]
                a['count'] += d['count']
                a['b_occ_r14_union'] |= d['b_occ_r14_union']
                a['b_knights_r14_union'] |= d['b_knights_r14_union']
                a['b_sliders_r14_union'] |= d['b_sliders_r14_union']
                a['b_pawns_r14_union'] |= d['b_pawns_r14_union']
                a['b_king_r14_union'] |= d['b_king_r14_union']
                a['b_occ_r12_union'] |= d['b_occ_r12_union']
                a['starts'].update(d['starts'])
                a['black_mat_set'].update(d['black_mat_set'])
                a['max_plies'] = max(a['max_plies'], d['max_plies'])
                a['min_plies'] = min(a['min_plies'], d['min_plies'])
                if len(a['b_occ_r14_samples']) < 3:
                    a['b_occ_r14_samples'].extend(d['b_occ_r14_samples'][:3 - len(a['b_occ_r14_samples'])])

    print(f"Elapsed: {time.time() - t0:.2f}s")
    print(f"Total seen: {total_seen}")
    print(f"Total tally: {sorted(total_tally.items())}")
    print(f"Distinct shapes: {len(all_shapes)}")
    print(f"White checkmated at >=30 pieces: {total_white_checkmated}")
    print(f"Max ply depth: {max_depth}")
    print(f"Attacker-third piece counts: {dict(att3_pieces_hist)}")
    print(f"Attacker-third CHECKMATES (at 29 pieces!): {total_att3_mates} / {total_tally['attacker third']}")
    for ex in att3_mate_examples[:10]:
        print("  ATT3 MATE:", ex)
    print(f"White-third CHECKMATES: {total_white3_mates}")

    out_json = {}
    print("\n=== ALL 44 HANDOFF SHAPES ===")
    for idx, (k, d) in enumerate(sorted(all_shapes.items())):
        r_cat, desc_str = k
        print(f"[{idx:02d}] cat={r_cat} count={d['count']:6d} plies={d['min_plies']}..{d['max_plies']} | {desc_str}")
        print(f"     B_r12={sq_list(d['b_occ_r12_union'])} B_N_r14={sq_list(d['b_knights_r14_union'])} B_S_r14={sq_list(d['b_sliders_r14_union'])} B_P_r14={sq_list(d['b_pawns_r14_union'])}")
        print(f"     sample({d['sample_start']}): {' '.join(d['sample_moves'])}")
        out_json[f"{idx:02d}_{r_cat}"] = {
            'idx': idx,
            'cat': r_cat,
            'desc': desc_str,
            'count': d['count'],
            'min_plies': d['min_plies'],
            'max_plies': d['max_plies'],
            'sample_start': d['sample_start'],
            'sample_moves': d['sample_moves'],
            'sample_fen': d['sample_fen'],
            'b_occ_r12_union': sq_list(d['b_occ_r12_union']),
            'b_occ_r14_union': sq_list(d['b_occ_r14_union']),
            'b_knights_r14_union': sq_list(d['b_knights_r14_union']),
            'b_sliders_r14_union': sq_list(d['b_sliders_r14_union']),
            'b_pawns_r14_union': sq_list(d['b_pawns_r14_union']),
            'starts': sorted(d['starts']),
            'black_mat_variants': len(d['black_mat_set']),
        }

    with open("/Users/computer/checkmate-work/tracks/t12_audit_3cap/shapes_44.json", "w") as f:
        json.dump(out_json, f, indent=2)
    print("\nSaved shapes_44.json")
