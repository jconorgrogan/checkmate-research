#!/usr/bin/env python3
"""Replay M_KQkq_30 and prove the exclusions. Use --pgn for all games."""
import argparse
from itertools import combinations
from pathlib import Path

import chess

BLACK_WIN = chess.Board("r1b1kb1r/npp1pppp/1pp5/1n6/8/5PqP/PPPPP1P1/R1BQKB1R w KQkq -")
WHITE_WIN = BLACK_WIN.mirror()
BLACK_GAME = "Na3 Nf6 Nc4 Ne4 Nb6 axb6 Nf3 Nc6 Ne5 Na7 Nc4 Nc3 Na5 Ncb5 Nc6 dxc6 f3 Qd6 h3 Qg3#"
PREFIX = "Nf3 Na6 Ne5 Nc5 Nd3 Nb3 axb3 "
ALTERNATIVE = PREFIX + "Nf6 Nc3 Ne4 Na2 f6 Ndb4 Nc3 dxc3 h6 Qd3 Kf7 Qf5 Ke8 Qg6#"
TRIANGLE = PREFIX + "Nf6 Ra3 Ng8 Ra2 Nf6 Ra1 Ng8 Nc3 Nf6 Na2 Ne4 Ndb4 Nc3 dxc3 f6 Qd3 h6 Qg6#"


def witness(target, mask):
    lost = set("KQkq") - set(mask)
    if target is BLACK_WIN:
        game = BLACK_GAME
    elif 'Q' in lost:
        game = TRIANGLE
        lost.remove('Q')
    elif 'k' in lost or 'q' in lost:
        right = 'k' if 'k' in lost else 'q'
        out, back = ('Rg8', 'Rh8') if right == 'k' else ('Rb8', 'Ra8')
        game = ALTERNATIVE.replace('Kf7', out).replace('Ke8', back)
        lost.remove(right)
    else:
        return None

    # Each module restores placement and turn while clearing one right.
    modules = dict(K="Nf3 Nf6 Rg1 Ng8 Rh1 Nf6 Ng1 Ng8",
                   Q="Nc3 Nc6 Rb1 Nb8 Ra1 Nc6 Nb1 Nb8",
                   k="Nf3 Nf6 Ng1 Rg8 Nf3 Rh8 Ng1 Ng8",
                   q="Nc3 Nc6 Nb1 Rb8 Nc3 Ra8 Nb1 Nb8")
    return ' '.join([modules[r] for r in sorted(lost)] + [game])


def replay(game, target, mask, emit):
    board = chess.Board()
    moves = []
    for san in game.split():
        move = board.parse_san(san)
        assert board.is_legal(move) and board.san(move) == san, san
        if board.turn:
            moves.append(f"{board.fullmove_number}.")
        moves.append(san)
        board.push(move)
    assert board.is_checkmate()
    assert board.epd() == f"{target.board_fen()} {'w' if target.turn else 'b'} {mask} -"
    if emit:
        result = "0-1" if board.turn else "1-0"
        print(f'[Event "M_KQkq_30 {mask}"]\n[Result "{result}"]\n')
        print(*moves, result, end="\n\n")


def predecessors(board):
    # Undo a quiet White move or restore the last captured Black knight.
    for dst, piece in board.piece_map().items():
        if not piece.color:
            continue
        if piece.piece_type == chess.PAWN:
            origins = {'b3': 'a2', 'c3': 'd2'}
            if chess.square_name(dst) not in origins:
                continue
            sources = [chess.parse_square(origins[chess.square_name(dst)])]
        else:
            sources = board.attacks(dst) & ~chess.SquareSet(board.occupied)
        for src in sources:
            if board.piece_at(src):
                continue
            prev = board.copy(stack=False)
            prev.turn = chess.WHITE
            prev.remove_piece_at(dst)
            prev.set_piece_at(src, piece)
            capture = piece.piece_type == chess.PAWN
            if capture:
                prev.set_piece_at(dst, chess.Piece(chess.KNIGHT, chess.BLACK))
            if prev.is_valid() and prev.is_legal(chess.Move(src, dst)):
                yield prev, capture


def exclude(mask):
    # Both Black knights are gone. Only f7-f6 and h7-h6 can follow
    # the last capture for Black. Undo every interleaving up to that gate.
    end = WHITE_WIN.copy()
    end.set_castling_fen(mask)
    assert set('Qkq') <= set(mask)
    gates = set()

    def visit(board):
        for prev, capture in predecessors(board):
            if capture:
                # Before axb3, a2 is occupied by its pawn. Before dxc3,
                # Qd1 and Bc1 are still boxed in.
                if prev.piece_at(chess.D2) != chess.Piece(chess.PAWN, True):
                    # axb3 last would require Na2 after it. Retain this
                    # branch as a failure if the reverse search finds one.
                    raise AssertionError(prev.fen())
                if prev.king(True) != chess.E1 or prev.piece_at(chess.D1) != chess.Piece(chess.QUEEN, True):
                    continue
                if prev.piece_at(chess.C1) != chess.Piece(chess.BISHOP, True):
                    continue
                gates.add(prev.epd())
                continue
            for src, dst in [(chess.F7, chess.F6), (chess.H7, chess.H6)]:
                if prev.piece_at(dst) != chess.Piece(chess.PAWN, False) or prev.piece_at(src):
                    continue
                earlier = prev.copy(stack=False)
                earlier.turn = chess.BLACK
                earlier.set_piece_at(src, earlier.remove_piece_at(dst))
                if earlier.is_valid() and earlier.is_legal(chess.Move(src, dst)):
                    visit(earlier)

    visit(end)
    assert gates
    for epd in gates:
        gate = chess.Board(epd)
        # Count the dead knight on b3. Every knight move flips color.
        flips = ((gate.knights | chess.BB_B3) & chess.BB_DARK_SQUARES).bit_count()
        pushes = (gate.pawns & (chess.BB_F6 | chess.BB_H6)).bit_count()
        rook = int(gate.piece_at(chess.G1) == chess.Piece(chess.ROOK, True))
        assert (flips + pushes + rook + 1) % 2 == 1, epd  # + axb3, White to move
    return len(gates)


def audit():
    """Recompute A04 subtotals and check the disjointness of the exports."""
    root = Path(__file__).resolve().parents[1]
    report = (root / 'reports/phase3/a04_astra_psi_and_vleg_checkmate_audit.md').read_text()

    def clocks(section):
        body = report.split('## ' + section, 1)[1].split('| **Total', 1)[0]
        rows = [[v.strip() for v in line.strip('|').split('|')]
                for line in body.splitlines() if line.startswith('| ') and line[2].isdigit()]
        assert [int(row[0]) for row in rows] == list(range(13))
        return rows

    e31 = [0, 0]
    for row in clocks('3.1 All clocks'):
        arms = [list(map(int, cell.split('/'))) for cell in row[1:3]]
        for i in range(2):
            value = sum(arm[i+2] for arm in arms)
            assert value == int(row[i+5])
            e31[i] += value
    gx = clocks('5. Locked GX')
    assert all(row[-1] == '0' for row in gx)
    locked = [sum(int(row[i]) for row in gx) for i in (3, 4)]
    e30 = [sum(int(row[-2].split('/')[i]) for row in clocks('4. Locked E30'))
           for i in range(2)]
    assert (e31, locked, e30) == ([15170, 15167], [3017, 2914], [8, 8])

    seen = set()
    totals = []
    for name, men, pawns in [('31p_all_exact', 31, 16), ('30p', 30, 16),
                             ('30_15_gxf3', 30, 15)]:
        counts = [0, 0]
        path = root / f'tracks/phase2/p2_01/vampires_{name}.txt'
        for line in path.read_text().splitlines():
            fields = line.split()
            fen, side, rights, ep = fields[-4:]
            key = (fen, side, rights, ep)
            assert key not in seen and ep == '-'
            seen.add(key)
            assert fields[0] == {'b': 'W', 'w': 'B'}[side]
            counts[side == 'w'] += 1
            # Normalize the winner to White. Expand ranks from a1 upward.
            ranks = fen.split('/')
            ranks = ranks[::-1] if side == 'b' else [r.swapcase() for r in ranks]
            cells = ''.join('.' * int(c) if c.isdigit() else c for r in ranks for c in r)
            assert len(cells) == 64 and 64 - cells.count('.') == men
            assert cells.lower().count('p') == pawns
            if men == 31:
                assert cells[chess.B1] == 'R'  # already in A04's Rb1 arm
            elif pawns == 15:
                assert any('.' in (cells[f+8], cells[f+16]) for f in (0, 5, 7))
            else:
                assert cells[chess.A2] != 'R'  # locked E30 requires Ra2
        totals.append(counts)
    assert totals == [[7737, 7737], [2886, 2886], [190, 190]]
    union = [sum(column) for column in zip(e31, locked, e30, *totals[1:])]
    print('A04 E31, locked GX, locked E30:', e31, locked, e30)
    print('P2-01 (first already counted):', totals)
    print('Disjoint W/B:', union, 'total', sum(union))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--pgn', action='store_true')
    parser.add_argument('--audit', action='store_true', help='also check A04 repository data')
    args = parser.parse_args()
    if not __debug__:
        parser.error('verification requires assertions (disable -O)')
    if args.audit and args.pgn:
        parser.error('use --audit and --pgn separately')
    if args.audit:
        audit()
    replay(ALTERNATIVE, WHITE_WIN, 'KQ', args.pgn)
    for target in (BLACK_WIN, WHITE_WIN):
        count = 0
        for n in range(5):
            for rights in combinations('KQkq', n):
                mask = ''.join(rights) or '-'
                game = witness(target, mask)
                if game:
                    replay(game, target, mask, args.pgn)
                    count += 1
                else:
                    gates = exclude(mask)
                    if not args.pgn:
                        print(f"Excluded {mask} via {gates} gate(s)")
        assert count == (16 if target.turn else 14)
        if not args.pgn:
            print('Black' if target.turn else 'White', count)
