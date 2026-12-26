# C1 handoff to C6

Use the effective-EP ledger. The literal per-clan files and the combined file are two views of the same rows. Use either one. All keys are clockless. Text is ASCII, tab-delimited, with LF endings. FEN4 contains placement, side to move, castling rights, and either a strictly legal EP target or a dash.

| File | Contents |
|---|---|
| mixed.bin | Original S03 normalized format, both starters in Kq. All supplemental rows are merged in depth order. Do not append another file. |
| Kq.bin, Qk.bin | Already literal White-only endpoints, filtered in mixed order, one file per rights mask. |
| Kq.tsv, Qk.tsv | Literal binary order with a header. Columns are depth, fen, parent, uci. The last two are a verified incoming edge. Depth zero comes from the dense core or a V5 meeting, subsequent parents are in the same file at depth one less. |
| castle_sources.tsv | All legal castles from these sparse endpoints. Columns are cr, depth, fen, uci, child. Rights drop on this move. This table makes no claim about pairing at the destination. |
| summary.tsv | cr, group, W, B, T, parity. W and B are literal turns, not starters. |
| raw-edits.tsv | Headerless. Normalized starter mask 1 or 2, then normalized FEN4. These are the added raw empty-field keys. |
| raw-minus.tsv | Headerless. One literal FEN4 per effective empty-field key lost when only double-push arrivals exist. |

## Binary

No header or trailer. Each record has five little-endian unsigned 64-bit words, 40 bytes in all. Python unpack format is <5Q. Bit 0 is a1 and bit 63 is h8. For the first three words a, b, c, the square's type code is its a bit plus twice its b bit plus four times its c bit. Codes 0 through 6 denote empty, pawn, knight, bishop, rook, queen, king. Code 7 is invalid. In word four w, bit 4 indicates White to move when set. Restore White occupancy as w OR 16. Black occupancy is (a OR b OR c) XOR White occupancy. The e1 king is always White.

Word five is (depth << 9) | (s << 8) | (ep + 1). A zero low byte means no EP, otherwise subtract one. In mixed.bin, s=0 means literal Kq. For s=1 convert the stored Black-only Kq to White-only Qk by mapping every square i to i XOR 56, including EP if present, exchanging piece colours and flipping turn. In the literal files s is always zero and the file name fixes rights. Never reflect a literal Qk row again.

## Census boundary

The sparse ledger includes the historical Fam1 effective EP keys. Add it once to v4 + patch + v5. When using the A7 core sum instead, omit the overlapping Fam1 rows. The effective sparse tables do not enumerate the raw double-push targets. For a full castle-source audit also use the dense 16-pawn core and V5. C1 counts only histories retaining the endpoint rights. C6 evaluates exits after rights loss.
