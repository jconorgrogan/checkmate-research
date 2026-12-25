import chess
from concurrent.futures import ProcessPoolExecutor
from verify_witnesses import verify_prefix_line

assert __debug__

def check_one(item):
    idx, ln = item
    try:
        verify_prefix_line(ln)
        return None
    except AssertionError:
        toks = ln.strip().split()
        b = chess.Board()
        for u in toks[1:]: b.push_uci(u.lower())
        return (idx, toks[0], b.fen(), str(b.outcome(claim_draw=False)), b.halfmove_clock, b.has_legal_en_passant(), len(b.piece_map()))

if __name__ == "__main__":
    lines = [ln.strip() for ln in open("audit_all_book_prefixes.txt") if ln.strip()]
    with ProcessPoolExecutor(max_workers=6) as ex:
        bad = [r for r in ex.map(check_one, enumerate(lines), chunksize=128) if r is not None]
    print(f"Total checked: {len(lines)}, failed: {len(bad)}")
    for item in bad[:30]:
        print("  BAD:", item)
