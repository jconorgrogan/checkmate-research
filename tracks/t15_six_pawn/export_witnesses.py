#!/usr/bin/env python3
"""
Exports verified full standard-chess PGN games (start -> BASE -> checkmate)
for all 6 splits of 2K+6P (both White-winner and Black-winner!) + boundary archetypes,
independently verifying every single ply via python-chess (chess==2.0.0, no -O).
"""
import sys
import chess
import chess.pgn

assert __debug__, "NEVER run with -O!"


def flip_rank_uci(u: str) -> str:
    r1 = chr(ord('1') + (7 - (ord(u[1]) - ord('1'))))
    r2 = chr(ord('1') + (7 - (ord(u[3]) - ord('1'))))
    return u[0] + r1 + u[2] + r2 + u[4:]


def mir_uci(u: str) -> str:
    f1 = chr(ord('a') + (7 - (ord(u[0]) - ord('a'))))
    f2 = chr(ord('a') + (7 - (ord(u[2]) - ord('a'))))
    return f1 + u[1] + f2 + u[3] + u[4:]


def make_pgn_game(event_name, ucis, expected_result):
    game = chess.pgn.Game()
    game.headers["Event"] = event_name
    game.headers["Site"] = "2K+6P Exact Checkmate Census Proof"
    game.headers["White"] = "Constructive Proof (W)"
    game.headers["Black"] = "Constructive Proof (B)"
    game.headers["Result"] = expected_result

    b = chess.Board()
    node = game
    max_hm = 0
    for idx, u in enumerate(ucis):
        mv = chess.Move.from_uci(u)
        assert mv in b.legal_moves, f"Illegal move {u} at ply {idx} in {event_name}"
        b.push(mv)
        if b.halfmove_clock > max_hm:
            max_hm = b.halfmove_clock
        if idx + 1 < len(ucis):
            assert not b.is_seventyfive_moves()
            assert not b.is_fivefold_repetition()
            assert not b.is_insufficient_material()
        else:
            assert b.is_checkmate(), f"Not checkmate at end of {event_name}: {b.fen()}"
        node = node.add_variation(mv)
    game.headers["PlyCount"] = str(len(ucis))
    game.headers["MaxHalfmoveClock"] = str(max_hm)
    game.headers["FinalFEN"] = b.fen()
    return game


def main():
    base_file = sys.argv[1]
    out_pgn = sys.argv[2]
    sample_files = sys.argv[3:]

    base_map = {}
    with open(base_file) as f:
        for ln in f:
            p = ln.strip().split()
            if len(p) >= 3:
                base_map[(int(p[0]), int(p[1]))] = p[2:]

    games = []
    for sf in sample_files:
        seen_in_file = 0
        with open(sf) as f:
            for ln in f:
                if not ln.strip():
                    continue
                parts = ln.strip().split(" | ")
                if len(parts) == 2:
                    # Direct standard-start full game (e.g. extreme 15-capture 6v0 stacks!)
                    full = parts[1].split()
                    f0 = full[0][0]
                    bf = ["g1f3", f"{f0}7{f0}6", "f3g1", f"{f0}6{f0}5"] + [flip_rank_uci(u) for u in full[1:]]
                    games.append(make_pgn_game(f"2K+6P 6v0 15-cap extreme White wins ({parts[0].split()[0]})", full, "1-0"))
                    games.append(make_pgn_game(f"2K+6P 6v0 15-cap extreme Black wins ({parts[0].split()[0]})", bf, "0-1"))
                    continue
                hdr = parts[0].split()
                w, b_cnt, code = int(hdr[0]), int(hdr[1]), int(hdr[2])
                split = f"{w}v{b_cnt}"
                seen_in_file += 1
                is_special = ("finalboss" in sf) or ("5v1_e" in sf) or ("rescue_3" in sf)
                if not is_special and seen_in_file > 2:
                    continue
                cont = parts[2].split()
                pL = base_map[(code, 0)]
                # White wins M
                games.append(make_pgn_game(f"2K+6P {split} White wins ({sf})", pL + cont, "1-0"))
                # Black wins J(M)
                f0_L = pL[0][0]
                pL_bf = ["g1f3", f"{f0_L}7{f0_L}6", "f3g1", f"{f0_L}6{f0_L}5"] + [flip_rank_uci(u) for u in pL[1:]]
                cont_bf = [flip_rank_uci(u) for u in cont]
                games.append(make_pgn_game(f"2K+6P {split} Black wins ({sf})", pL_bf + cont_bf, "0-1"))

    with open(out_pgn, "w") as out:
        for g in games:
            print(g, file=out)
            print("", file=out)
    print(f"Exported and verified {len(games)} full PGN games to {out_pgn}")


if __name__ == "__main__":
    main()
