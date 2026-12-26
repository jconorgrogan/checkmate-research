"""Check necessary EP geometry and a sufficient obstruction to incoming castles."""
import struct
from collections import Counter
from pathlib import Path

if not __debug__:
    raise RuntimeError("Enable assertions")

counts = Counter()
subset = ["index\tcr\tincoming_cr\tcastle_uci\n"]
for i,(a,b,c,w,flags) in enumerate(struct.iter_unpack("<5Q",Path("out/exterior.bin").read_bytes())):
    pawns = a & ~(b|c)
    black = pawns & ~w
    bishops = a & b & ~w
    assert black.bit_count()==8 and bishops.bit_count()==2
    # e1 in w means White to move, so an EP capture would start on rank 5.
    rank = 0xff << (32 if w&16 else 24)
    wp = pawns & w & rank
    assert not ((wp<<1 | wp>>1) & black & rank)
    # A bishop behind both original home pawns cannot vacate its square.
    left, right = [bool(bishops>>sq&1 and black>>(sq-9)&1 and black>>(sq-7)&1)
                   for sq in (58,61)]
    counts[left,right]+=1
    if not (left and right):
        s = (flags>>8)&1
        cr = 4 if s else 1
        incoming = (6 if s else 9) if not left else 5
        uci = ('e1' if s else 'e8') + ('c' if not left else 'g') + ('1' if s else '8')
        subset.append(f"{i}\t{cr}\t{incoming}\t{uci}\n")
assert counts == {(True,True):1179905,(False,True):1800,(True,False):1150}
print("No adjacent EP pawn pair on the required rank. Normalized c8/f8 barriers",counts)
assert len(subset)==2951
Path("incoming_review.tsv").write_text("".join(subset))
