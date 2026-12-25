# Prior-Art & Literature Audit: Checkmate-Research (Through December 2026)

**Author:** Prior-Art & Literature Investigator (`SA-14`)  
**Date:** December 25, 2026  
**Scope:** Full literature, repository, OEIS, arXiv, StackExchange, and retrograde-composition audit through December 2026 across all major claims in `/Users/computer/checkmate-research/` (DT Kernel P6 Prior-Art Gate + Dec 2026 Freshness Check).

---

## Executive Verdict: Prior Art vs. Net-New Summary

| Checkmate-Research Area | Status vs. Literature (Dec 2026) | Key Prior Art Found | Net-New in Checkmate-Research |
|---|---|---|---|
| **Checkmate vampires / placement-only mirror asymmetry** | **NET-NEW** (zero published checkmate vampires!) | Buchanan (2000s–2024, `anselan.com`, Chess SE #29073) & Ambrona (2023–2026, Lichess *Vampires in Chess* I–V, *Hopper*, *Problemas* 48, `sherlock`) study **full-state intermediate** vampires (requiring castling/e.p./turn metadata). | First systematic attack on **placement-only checkmate vampires**; exact pairing theorems at **32p**, **31p**, **30p (no-castling)**, **30p (0–12 pawns)**, **3–5p**; 33-board continuation theorem under FIDE automatic draws. |
| **3-piece checkmate count (`580` = `364` KQK + `216` KRK)** | **PARTIAL PRIOR ART** (KQK `364` published; total `580` not in OEIS) | Wikibooks (*Analysis of KQK Endgame*) gives exact `364` KQK checkmates (`216 + 108 + 40`); 3-piece tablebases (Thompson, Nalimov, Syzygy, Pavlov 2026) seed from depth-0 mates. | Combined certified reachability count `580` per winner with explicit proof games and sharp 1-ply reachability criterion. |
| **4-piece (`711,326`/`711,348`) & 5-piece (`278,509,456`/`278,552,825`) exact reachable checkmates** | **NET-NEW** (not in OEIS, arXiv, or tablebase publications) | Endgame tablebases (Syzygy, Nalimov, Lomonosov; Pavlov `arXiv:2604.07907`, Apr 2026) index geometrically legal positions without full initial-array reachability or castling/retrograde exclusions. | First exhaustive **reachability-certified** checkmate censuses at 4–5 pieces, sharp 1-ply (3–4p) & 4-ply+corner (5p) criteria, and all restricted exact classes (6p Guard/Jump, 4–6 pawns, ≤6 knights, single-file formula). |
| **Global checkmate bounds (`1.10e31` to `5.75e41`)** | **NET-NEW** | Tromp & Österlund (`ChessPositionRanking`, updated Sep 2026) bound/estimate *all legal positions* ($N \approx 8.73\times 10^{45}$ upper bound; $L \approx (4.822\pm 0.028)\times 10^{44}$ Monte Carlo estimate). Steinerberger (2015) / Gourion (2020) bound no-promotion diagrams. Labelle (`wismuth.com`, OEIS `A079485`) counts *games* ending in mate by ply (plies 0–12). | First rigorous deterministic upper and constructive lower bounds specifically on **distinct reachable checkmate placements** (and 32-piece lower bound `146.17B` per winner). |
| **Retrograde depth upper bound (`D <= 17,698`)** | **EXACT PRIOR-ART OVERLAP ON `17,697`-PLY BOUND (MUST CITE!)** | **Junyeop Yim (Aug 14, 2026, `arXiv:2608.14762`)** proved the exact maximum legal chess game length under 2023 FIDE Laws is **$150 \times 118 - 3 = 17,697$ plies** via the **exact same 3-color-switch argument**, closing the gap between Labelle (2015/2020) / Murphy VII (2020) `17,697`-ply constructions and Murphy's `17,699` bound. | Applying the 17,697-ply bound to **arbitrary locally valid setups** (with/without the 32-man file condition) to bound false-positive retrograde depth $D \le 17,698$ (and $17,699$ without file condition). |
| **Retrograde depth lower bound (`D >= 11,530` via 11,529-ply impossible mate)** | **NET-NEW** | Brunner et al. (`arXiv:2010.09271`, 2020) proved generalized $n\times n$ retrograde reachability is PSPACE-complete; Hwa (`retractor-python`, `cages.pdf`) automated cage detection; *Peräkylän mahdoton pussiperähelvetti* (2,031 moves = 4,062 plies) is a *legal* extreme 75-move composition, not an illegal false positive. | Explicit verified **11,529-ply locally legal sequence** ending in an impossible checkmate (`rkb5/pppp4/N7/8/2n5/8/6K1/1R6 b - - 149 5765`), establishing $11,530 \le D \le 17,698$. |
| **Adversarial defense / 2- & 3-capture draw chess** | **NET-NEW** | Only informal community discussions of "no-capture / pacifist chess" (e.g., Reddit `r/chessvariants`, Chess.com forums) noting fortresses make captureless chess drawn; zero formal or computer-assisted strategy proofs found. | First formal/computer-verified perfect-play defensive strategies preventing mate before 2 captures (`Knight-Defense.md`) and before 3 captures (`Three-Captures.md`). |
| **AI Math Repositories (Dec 2026 Freshness Check)** | **ZERO OVERLAP CONFIRMED** | Checked `openai/math` (756 manuscripts, pushed Dec 20, 2026: **0** chess/checkmate/vampire/retrograde hits), `google-deepmind/formal-conjectures` (3,163 files, pushed Dec 25, 2026: **0** hits), `google-deepmind/superhuman` (185 files, Dec 12, 2026: **0** hits), `google-deepmind/alphaproof-nexus-results` (108 files, Jul 21, 2026: **0** hits). | No collision or scoop from OpenAI or Google DeepMind public math drops through December 25, 2026. |

---

## 1. Vampire Literature: Miguel Ambrona, Andrew Buchanan & Retrograde Parity

### 1.1 Historical Lineage & Andrew Buchanan's Work
- **Pre-vampire parity retro literature ("Mod 2" / *Thema Parität*):**
  - **Dr. Julio Sunyer** (1925; published in *Fairy Chess Review*, April 1946, problem 6724, in T.R. Dawson's *"Five Minute Papers" No. 99: "Knightly Opposition"*), alongside **H.H. Cross** (1941), **J.E.H. Creed** (1942), **R. Van den Bergh** (1945), and **Wladimir Korolkow** (problem 69–72, July 1960). Roughly 30 historical compositions are indexed under `k="Thema Parität"` on the Chess Problem Database Server (PDB, `pdb.dieschwalbe.de`).
  - **Michel Caillaud** & **Thierry Le Gleuher** (Messigny 1997–1998, *Phénix* 66, *Probleemblad* 1998): asymmetric proof games to symmetric diagrams in an odd number of plies (`anselan.com/SYM.html`) and "broken chains of proof" using castling/en passant (`anselan.com/PAR.html`).
- **Andrew Buchanan ("Laska")** — [MOD.html](https://anselan.com/MOD.html), [MODsols.html](https://anselan.com/MODsols.html), [chess.html](https://anselan.com/chess.html):
  - Coined the term **"vampires"** for legal full chess positions whose color-and-rank mirror image (flipping ranks $r \mapsto 9-r$, swapping colors, flipping turn, reflecting castling & en passant rights) is **illegal** ("they have no mirror image").
  - Observed the fundamental **genealogy theorem**: *"A vampire's ancestors (i.e. its prior positions) are also vampiric"* (in the move graph without automatic draws). The initial game array with White to move is the "Head Vampire."
  - Posed the open problem on `MODsols.html`: *"Is the total number of legal chess positions odd or even? Obviously, this reduces immediately to a question about vampires."*
  - Composed six Mod-2 helpmate parity problems `{A}`–`{F}` (`h#2.5`, `h#3`, `h#3*`, 24–28 pieces) showing parity outlawing castling (`O-O?`), including `{B}` (13+11, `h#2.5`) where White's en passant capture `1...dxe6 e.p.` is legal and Black loses castling by parity. **None of `{A}`–`{F}` is a terminal checkmate vampire.**
  - **Chess StackExchange #29073** (*"Is the number of legal chess positions odd or even?"*, asked Mar 30, 2020; [link](https://chess.stackexchange.com/questions/29073/is-the-number-of-legal-chess-positions-odd-or-even)):
    - Earlier answer `#29077` by Jannes Botis (Mar 30, 2020) claimed "Even" via an informal triangulation + castling-loss pairing; comments by `D M`, `Especially Lime`, `Remellion`, and `Evargalo` pointed out flaws (`a3/h3`, rook single steps, and non-bijective pairings).
    - **Authoritative update `#46329` by Laska (Andrew Buchanan)**, posted Oct 31, 2024 and edited Nov 11, 2024: outlines the **16 vampire clans** (partitioned by the 16 subsets of `{K, Q, k, q}` castling rights), notes they are first focusing on the `KQkq` clan (all 4 castling rights intact), and reports Ambrona's structural discovery: *"a vast cavern of simple vampires starting with the game array, depending upon parity, lead to a number of long narrower passages which remain vampiric due to one player being on the clock, and only having a limited number of retractions before being in retro-stalemate."* Notes that Ambrona's explorer (`https://chasolver.org/vampires/`) cautions: *"Do not trust the output after 8 plies on an 'on-the-clock' position, as that precomputation is not available yet."*

### 1.2 Miguel Ambrona's "Vampires in Chess" Series (2023–2026) & Published Compositions
Ambrona's research spans five Lichess blog posts, multiple peer-reviewed/magazine compositions in *The Hopper Magazine* and *Problemas*, the online explorer `chasolver.org/vampires/`, and his Rust retrograde library **`miguel-ambrona/sherlock`** (which contains dedicated vampire enumeration branches `ambrona@vampires`, `ambrona@vampires2`, `ambrona@vampires3`, plus 2026 retro-stalemate commits on `ambrona@retro-stalemate-test`).

1. **Part I — *Vampires in Chess*** (Lichess blog, Nov 1, 2023: `https://lichess.org/@/ambrona/blog/vampires-in-chess/3MOYWXZY`):
   - Formalizes Buchanan's definition of chess vampires, introduces the equivalent **"opposite starter" (Black-first)** characterization, proves the ancestor theorem ("every vampire comes from a vampire"), and identifies the simple parity-preserving opening moves (`1.f3`, `1.a3`, `1.h3`, knight jumps) where all four castling rights stay intact.
2. **Part II — *Vampires in Chess II – The Chase*** (Lichess blog, Nov 8, 2023: `https://lichess.org/@/ambrona/blog/vampires-in-chess-ii-the-chase/qvi2ztjt`):
   - Develops systematic enumeration of the `KQkq` clan via BFS from the Head Vampire's mirror (`rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR b KQkq -`, implemented in `sherlock/examples/vampires.rs` on branch `ambrona@vampires3` through depth 22) and introduces **"on-the-clock" limited-retraction passages** that keep a position vampiric even after lines open.
3. **Part III — *Vampires in Chess III – The Encounter*** (Lichess blog, Nov 2023) & **Hopper `OP033`** (Issue 4, Jul 13, 2023: `https://www.thehoppermagazine.com/OP033`):
   - Proves vampires can exist with **promoted pieces**, open lines, moved queens/bishops, and **en passant**.
   - **Exact FEN (`OP033`, 12+14 = 26 pieces, 3 castling rights `KQk`, White e.p. on `a6`):**
     `Nr1bk1Br/1p2pp1p/1p1p1p2/pP6/6n1/8/1PPPP1P1/RqB1K2R`
   - **Mechanism:** White has only `3 + 6 = 9` pawn retractions left; every triangulating Black piece (`Qb1`, `Bd8`, promoted `Bg8`, `bBb5`) is in a strict race to retreat home before White hits retro-stalemate. This forces the unique uncapture sequence (`1.a5-a7 b5-a4[+bBb5] 2.Bb5-d7 Bg8-g7=P 3.Bd7-c8 g7-g6 4.d6-d7 g6-h5[+bSg6] ... 9.f6-g7[+wPf6] ... 14.b6-c7[+wSb6]`), forcing the missing Black knight to reappear on a **light square (`g6`, not `g5`/`g7`)** so it doesn't obstruct `bBd8`'s path home — reducing to `Nrbqkb1r/pppppppp/1N4n1/8/6n1/8/PPPPPPPP/R1B1K2R b KQk -`, which is parity-illegal! Flipping the board (or letting Black start) makes it legal — hence a **26-piece promoted-piece en-passant vampire**.
   - Companion Hopper Issue 4 problem **`SS104`** (Jul 13, 2023: `https://www.thehoppermagazine.com/SS104`): `1rb1k1Nr/pppppp1p/7p/8/8/PP6/1P1PPPPP/nRB1K2R` (26p, WTM, both castling rights remain): uses knight non-triangulation parity to prove the White Queen was captured on `h6`.
4. **Part IV — *The Castle of Chess Vampires*** (Lichess blog, Nov 1, 2024: `https://lichess.org/@/ambrona/blog/the-castle-of-chess-vampires/iNHDhlxC`) & **Hopper `SS135`** (Issue 5, Dec 24, 2023: `https://www.thehoppermagazine.com/SS135`):
   - Resolves the open question: **"Do there exist vampires where a side has castled?"** (YES!).
   - **Exact FEN (`SS135`, 15+11 = 26 pieces, Black retains `kq`, White has ALREADY castled `O-O-O`):**
     `r1b1k2r/1pppppp1/7B/p7/1N6/1PP5/NPP1PPPP/2KR1B1R`
   - **Mechanism:** Assuming WTM, Black has at most 2 pawn retractions (`a6-a5`, `a7-a6`) unless White uncaptures a Black knight on `b3` (costs 3 White retractions — 1 too many!) or `c3`. Thus the unique forced retraction sequence is `1.a6-a5 O-O-O 2.a7-a6 Bc1xPh6 3.h7-h6 d2xNc3`, landing in `r1b1k2r/pppppppp/8/8/1N6/1Pn5/NPPPPPPP/R1B1KB1R w ?Qkq -`, which is parity-illegal (White odd moves, Black even moves, WTM). Hence WTM is illegal and BTM is legal; the **mirror of the WTM position** is a legal **castling vampire** (where Black has castled `O-O-O`!).
   - Also in Hopper Issue 7 (Oct 19, 2024): Ambrona's article ***"Red vs Blue!"*** (`https://www.thehoppermagazine.com/AA116`, PDF on Google Drive `1ATWCTll-Qnxzq7atrf5OT0mYK5eYL9aX`) poses color-identification ("Which side is White?") puzzles driven by vampire/castling asymmetry. And Hopper Issue 8 (Dec 31, 2024): **`AA150`** (`https://www.thehoppermagazine.com/AA150`, PG in 5.0, *"dedicated to all chess vampires"*).
5. **Part V — *Vampires in Chess V – Running Water*** (Lichess blog, **Oct 31, 2026**: `https://lichess.org/@/ambrona/blog/vampires-in-chess-v-running-water/pMvCqdPi`) & **Ambrona & Buchanan, *Problemas* 48 (2024, `P1423547`)**:
   - Explores **en passant vampires** ("running water" = folklore barrier vampires cannot cross): specifically whether a vampire can exist where **en passant is strictly mandatory** under full/near-full castling rights, featuring the **`c7xb6` knight trap** (also referenced in `Checkmate-Census.md` line 76).
   - Closely related published composition documented in Ambrona's **Sep 25, 2026** commit `49418f2c` on `miguel-ambrona/sherlock` (`branch ambrona@retro-stalemate-test`, `tests/legality.rs`):
     - **Ambrona & Buchanan, *Problemas* 48, 2024 (`P1423547`, 28 pieces):**
       - `N1b1kn1r/pp1pp1pp/1p6/5pP1/8/P6n/1PPPP1PP/R1B1K2R w KQk -` -> **Illegal** (currently `TBD` in `sherlock`)
       - `N1b1kn1r/pp1pp1pp/1p6/5pP1/8/P6n/1PPPP1PP/R1B1K2R w KQk f6` -> **Legal**
     - **Mechanism (CRITICAL — NO PARITY NEEDED!):** Without the `f6` en passant flag, Black's last move would have to be `f6-f5`, after which the Black queen captured on `g5` cannot return to `d8` before `c7xNb6` is retracted, because the tempo budget runs out (**pure retro-stalemate pressure** even though pieces are missing on both sides and parity cannot decide!).
6. **Zero-Castling-Rights (`-`) Vampires in `miguel-ambrona/sherlock/tests/legality.rs` (2024–2026):**
   - `sherlock/tests/legality.rs` contains **explicit zero-castling-rights (`-`) parity-illegal mirror positions**, demonstrating that castling rights are *not* always necessary for intermediate vampires when pawn cages restrict rooks/kings to bipartite graphs (trees):
     - `rnb1kbnr/pppppppp/8/8/8/8/PPPPPPPP/RNB1KBNR b - -` (30 pieces, both queens captured on `d1`/`d8` by knights; all 16 pawns home; kings confined to `e1<->d1`, `e8<->d8` and rooks to `a1<->b1`, `h1<->g1` -> every legal quiet move flips square color! Legal with `w - -`, **Illegal with `b - -`** -> a **30-piece zero-castling-rights self-mirror vampire**!).
     - `rnbqkbrn/ppppppp1/6p1/8/8/8/PPPPPPPP/RNBQKB1R b - -` (31 pieces, zero castling rights `-`; `bRh8` and `bNg8` swapped to `g8`/`h8` behind `g7-g6`, leaving `bRg8` trapped on the bipartite path `h8-g8-g7` so it cannot triangulate until `f7-f6` frees `h8`/`f7` -> **Illegal** with `b - -`, while `w - -` is reachable!).

### 1.3 Has Anyone Published a Checkmate Vampire or Checkmate-Parity Theorem?
- **NO.** Across all five of Ambrona's *Vampires in Chess* articles (through Oct 31, 2026), all Hopper Magazine issues (1–10), *Problemas* 48, `miguel-ambrona/sherlock` (all branches through Sep 25, 2026), `miguel-ambrona/chasolver` (through Dec 6, 2026), `anselan.com`, Chess SE #29073 (and full Chess SE search), arXiv, OEIS, and all four AI-math GitHub repositories (`openai/math`, `google-deepmind/formal-conjectures`, `google-deepmind/superhuman`, `google-deepmind/alphaproof-nexus-results`), **zero published checkmate vampires exist** (neither full-state nor placement-only), and **zero proofs of checkmate equality $W(n) = B(n)$ for 32, 31, 30, or 3–5 pieces exist in external literature.**
- **Why placement-only checkmate vampires are strictly harder than published vampires:**
  - Every published Ambrona/Buchanan vampire is an **intermediate (non-checkmate)** position, and almost all depend on preserving **castling rights** or **en passant flags** in the position key.
  - For `Checkmate-Research`'s placement-only census, the terminal key drops castling rights and en passant (the mated king cannot castle, and a legal mate cannot have an en passant reply). As `Checkmate-30.md` proved ($W_0(30) = B_0(30)$) and `Rights-Proof.md` / `Mirror-Proof.md` showed (all 41 full-state vampires among the 33 boards at 30p/12p vanish when rights are dropped or within 3 plies toward mate), a checkmate counterexample must survive **every** alternative castling-right assignment and **every** alternative capture/transposition history!

---

## 2. Actionable Counterexample Blueprints for the Vampire Hunter Subagent

Extracting the deepest mechanisms from Ambrona & Buchanan's published corpus yields **five concrete attack vectors** for hunting a **placement-only checkmate vampire** (both in the open 30p/13–16p castling frontier and in the wide-open 26–29p high-pawn / promoted-piece regime):

### Blueprint 1: Castling-Delivery or Post-Castling Retro-Stalemate Mate (Inspired by Ambrona `SS135` / *Castle of Chess Vampires*)
- **Why it hits the exact open frontier:** By `Checkmate-30.md`, any 30-piece counterexample **must** involve castling in every history. In `SS135` (`r1b1k2r/1pppppp1/7B/p7/1N6/1PP5/NPP1PPPP/2KR1B1R`), White has **already castled `O-O-O`** (so White's castling rights are ALREADY `-`, matching a placement-only key on White's side!), yet an **on-the-clock** Black retraction limit forces uncastling `O-O-O` back into a parity-illegal ancestor.
- **How to convert to a placement-only checkmate:**
  1. Remove the dependence on Black's `kq` rights in `SS135` by replacing Black's `kq` requirement with a **bipartite pawn cage** (like `sherlock`'s `rnbqkbrn/ppppppp1/6p1/...` where the defender's king/rooks are physically boxed into bipartite trees by unmoved pawns, so they CANNOT triangulate even if castling rights are erased!).
  2. Have the mating side **deliver checkmate BY castling (`O-O#` or `O-O-O#`)** OR trap the enemy king immediately after castling (e.g., `O-O-O#` uncovering a check on the d-file while the mated king is boxed in by knights/pawns), such that:
     - In the legal orientation, `O-O-O#` is legal and hits the exact parity/tempo window.
     - In the mirrored orientation, any attempt to **walk** the king and rook into the `Kc1/Rd1` (or `Kg1/Rf1`) mating squares without castling takes too many moves and causes the opposing side to run out of retractions (retro-stalemate!), OR requires a pawn move/capture that cannot occur without breaking the cage!
  - **Target material:** 30p (13–16 pawns, specifically the 54 surviving 13-pawn patterns in `Shapes-13.csv`, starting with triple on `a` / holes `b, d`), AND **26–29p with 12–16 pawns** (where `SS135` itself lives at 26p and castling pairing is completely open!).

### Blueprint 2: Mandatory En-Passant Checkmate (`e.p.#`) Encoding Metadata into Static Geometry (Inspired by *Running Water* / `OP033` / `P1423547` + `Checkmate-Five.md`)
- **Key insight:** A terminal checkmate cannot have a legal en passant *reply*, **but its final winning move CAN be an en passant capture delivering checkmate (`exd6 e.p.#`)!**
- As `Checkmate-Five.md` proved with `White Kc8 Bh1 Pd6 vs Black Ka8 Pa7` (where the only locally valid retraction is the 3-ply sequence `e4-e5+ d7-d5 e5xd6 e.p.#`), **static checkmate geometry alone can mathematically force the last two plies to be a double pawn push followed by `e.p.#`**, with ZERO FEN en-passant metadata required!
- **Combine with Ambrona's `OP033` / `P1423547` (`c7xNb6` knight trap):**
  - Build a checkmate where a bishop/rook/queen check is uncovered ONLY by an `e.p.#` capture (`g5xf6 e.p.#` or `b5xa6 e.p.#`), locking the last two plies (`f7-f5` then `gxf6 e.p.#`).
  - Couple this to a `c7xNb6` corner-knight cage and an **on-the-clock** retraction race (`P1423547` / `OP033`), so that the mirrored checkmate triggers **retro-stalemate pressure** (either parity failure or pure non-parity tempo failure as in `P1423547`!) where the captured queen/bishop cannot get home before `c7xNb6` must be undone.
  - Because `e.p.#` requires at least 1 capture (the e.p. capture itself), this naturally fits **26–30 pieces**!

### Blueprint 3: Zero-Castling Bipartite-Cage Checkmate Vampire at 26–29 Pieces (Inspired by `sherlock` `rnbqkbrn/...` & `rnb1kbnr/...`)
- **Why `Checkmate-30.md` doesn't block this:** `Checkmate-30.md` proved no-castling pairing for 30p (all pawns), 29p (0–13 pawns), 28p (0–9 pawns), 27p (0–5 pawns), 26p (0–1 pawns). Notice the **massive open region even WITHOUT castling**:
  - **29 pieces with 14–16 pawns** (3 captures of non-pawns, e.g., both queens + one bishop/rook/knight, or 1 pawn capture + 2 piece captures)
  - **28 pieces with 10–16 pawns** (4 captures!)
  - **27 pieces with 6–16 pawns** (5 captures!)
  - **26 pieces with 2–16 pawns** (6 captures — the exact material layer of `OP033`, `SS104`, and `SS135`!)
- **How to build a zero-castling placement-only checkmate vampire here:**
  - Start from `sherlock`'s zero-castling parity-locked shell (`rnb1kbnr/pppppppp/8/8/8/8/PPPPPPPP/RNB1KBNR b - -`, where all 16 pawns are home and every king/rook move is trapped on a 2-square bipartite edge `e1<->d1`, `a1<->b1`, `h1<->g1`).
  - At 30p, smothered mate failed because `e2/g2` pawns capture any checking knight on `f3`. With **3 or 4 captures (28–29p)** — e.g., capturing `e2` or `g2` with a knight, OR removing `Bf1` + `Qd1` while keeping `Ke1` boxed in on a bipartite subset — checkmate becomes geometrically possible (e.g., smothered knight mate or corner-trapped king mate) **while keeping every surviving king, rook, and bishop either frozen or confined to a bipartite component (no odd cycles!)**.
  - Specifically, check **29 pieces with 15 pawns** (removing `e2` or `g2` via a knight capture + 2 other captures) and **28 pieces with 14–15 pawns**: if `e2` is removed by a knight (`Nxe2`), check whether `Ke1` can now reach `e2` and triangulate — to prevent triangulation, **occupy `e2` permanently with a locked piece or make `Nxe2#` the mating move itself!!**
  - **WAIT — CHECK `Nxe2#` / `Nxf2#` / `Nd3#` AT 28–29 PIECES!** If the mating move is the **very capture** that opens `e2`/`f2`/`d2` (so BEFORE the mating move, the pawn was still sitting on `e2`/`f2` keeping `Ke1` and `Bf1`/`Qd1` completely sealed in a bipartite cage!), then NO triangulation could EVER have occurred before the mating move!
  - Let's flag that specifically for Vampire Hunter: **A mating capture (`...Nxf2#`, `...Nxe2#`, or `...Qxf2#`) that breaks the seal of a bipartite pawn cage on the final ply itself!** (Since `f2`/`e2` was occupied until the final move, the defending king/bishops/queen could NOT triangulate earlier; the only way to break parity would be via the *attacker's* sliders or rooks, which we also keep in a bipartite cage!)

### Blueprint 4: Promoted-Piece Retro-Stalemate Vampire Mate at 26–28 Pieces (Inspired by `OP033`)
- At 26–28 pieces, a single pawn can promote (like `OP033`'s `Bg8`), creating a devastating checkmate weapon (e.g., promoted `N` or `B` mating in a corner pocket) while every other pawn stays home or tightly on-the-clock, forcing a unique optimal uncapture schedule that forces a knight onto a fixed square color and locks parity.

### Blueprint 5: Automatic-Draw (`75-Move` / `5-Fold`) Clock-Asymmetry Vampire Mate (Inspired by `F3.md` + `Rights-Proof.md` + `Checkmate-Five.md`)
- Separate from move-graph vampires, test whether **ordinary FIDE automatic draws** admit a checkmate vampire that IS paired in the move graph!
- Mechanism: `F3.md` proved a **14-ply quiet-clock penalty** to mirror `1.f3` without castling rights; `Rights-Proof.md` found **235** one-move continuations from the 41 forced keys that incur a **+1 quiet-ply clock penalty** for the opposite starter. If a checkmate requires a mandatory quiet tail of **150 plies** (with mate taking precedence over the 75-move draw on ply 150, as constructed in `Checkmate-Five.md` for `Qb1#`) after a parity-locked reset, a +1 quiet-ply penalty forces the mirrored game to draw on ply 150 *before* delivering mate! (Note: in cooperative play, proving that *every* route to the mirrored mate requires $\ge 151$ quiet plies is very demanding because shorter alternative routes usually exist; this vector only works if the placement forces a mandatory long quiet corridor or forces all resets to end in a clock-penalized position.)

---

## 3. Checkmate Counting, Global Bounds & OEIS Cross-Check

### 3.1 Prior Art on Counting Legal Positions & Checkmates
1. **John Tromp & Peter Österlund — `ChessPositionRanking`** (`https://github.com/tromp/ChessPositionRanking`, 2021–2026, latest commit `e7882b74` on Sep 29, 2026):
   - Constructs an invertible ranking of $N = 8,726,713,169,886,222,032,347,729,969,256,422,370,854,716,254 \approx 8.73 \times 10^{45}$ "urpositions" (superset of all legal chess positions including castling and en passant, with multiplicities up to 140).
   - Combining random sampling (`n = 2,000,000` samples in the README / Wikipedia summary; `112,754 / 190,447` legal; average inverse multiplicity `0.980095`) with **Peter Österlund's Texel proof-game kernel verifier** (`https://github.com/peterosterlund2/texel/blob/master/doc/proofgame.md`, updated Dec 12, 2026) and Mario Richter's `rawbats`, they estimate the total number of legal chess positions as **$L \approx (4.822 \pm 0.028) \times 10^{44}$** (95% CI).
   - **No checkmate-specific count or bound:** Neither `ChessPositionRanking` nor `texel` reports a count, upper bound, or lower bound specifically for **checkmate positions**.
   - **Precursors:** Shannon (1950, $\sim 10^{43}$), Allis (1994, $\le 10^{50}$), Chinchalkar (1996, *ICCA J.* 19(3), $\le 1.8\times 10^{46}$), Stefan Steinerberger (2015, *Int. J. Game Theory*, DOI `10.1007/s00182-014-0453-7`, $\le 1.53 \times 10^{40}$ diagrams without promotion), Daniel Gourion (2020, $< 4 \times 10^{37}$ diagrams without promotion).
2. **François Labelle (`wismuth.com`):**
   - [Statistics on chess games](https://wismuth.com/chess/statistics-games.html): Exact counts of **games ending in checkmate at ply $n$** (plies 0–12): `0, 0, 0, 0, 8, 347, 10828, 435767, 9852036, 400191963, 8790619155, 362290010907, 8361091858959` (= **OEIS A079485**).
   - [Statistics on chess positions](https://wismuth.com/chess/statistics-positions.html): Distinguishes *diagrams* (64 squares only) vs *positions* (board + turn + castling + e.p.) and enumerates distinct diagrams (`OEIS A019319`) and uniquely realizable dual-free proof-game diagrams through ply 11 (and checkmate dual-free proof games = **OEIS A126685**: `0, 0, 0, 0, 0, 3, 51, 1106, 3813, 47300, 216420, 2057581, ...`).
   - Does **not** enumerate distinct reachable checkmate placements by piece count.
3. **Noam Elkies:**
   - Renowned for chess proof games, Shortest Proof Games (SPGs), parity/triangulation compositions, and combinatorial game theory of chess endgames (*On Numbers and Endgames*, *Higher Nimbers in Pawn Endgames on Large Chessboards*). No published global or per-piece-count checkmate census or checkmate-vampire theorem found.
4. **Endgame Tablebase Literature (Thompson, Nalimov, Haworth, Syzygy / Ronald de Man, Lomonosov, Pavlov 2026):**
   - **Wikibooks: *Chess/Analysis of KQK Endgame*** (`https://en.wikibooks.org/wiki/Chess/Analysis_of_KQK_Endgame`): Explicitly proves there are **364 KQK checkmating positions** (`216` Type A + `108` Type B + `40` Type C), matching `Checkmate-Census.md`'s breakdown (`364` queen mates + `216` rook mates = `580` 3-piece mates per winner).
   - **Alexander Pavlov (Apr 9, 2026, `arXiv:2604.07907v1`)**, *Capture-Quiet Decomposition: A Verification Theorem for Chess Endgame Tablebases*: Validates WDL labelings on all 35 three/four-piece endgames (42M positions), 110 five-piece endgames, and 372 six-piece endgames (517 total). Does not publish aggregate initial-array-reachable checkmate totals or retrograde exclusions (tablebases index *geometrically legal* endgame positions without checking full reachability from the starting array, e.g., corner-bishop obstructions or multi-ply retraction impossibility).

### 3.2 Live OEIS Cross-Check (Queried Dec 25, 2026 via `oeis.org/search?fmt=json`)

| Checkmate-Research Number / Sequence | Description | Live OEIS Result |
|---|---|---|
| `580` (or `364, 216`; `1160`) | 3-piece reachable checkmates per winner (or combined) | **NOT IN OEIS** (0 chess checkmate hits; `580 + chess` returns only unrelated fairy-piece sequences `A201243`, `A274106`, `A180144`, `A278684`). |
| `711326` / `711348` (or `1422652`) | 4-piece reachable checkmates per winner (placements / with castling) | **NOT IN OEIS** (`711326` appears only in unrelated labeled set-cover sequences `A055154` & `A095155`; `711348 + chess` -> 0 hits). |
| `278509456` / `278552825` | 5-piece reachable checkmates per winner (placements / with castling) | **NOT IN OEIS** (0 hits). |
| `279221362` / `558442724` | Cumulative reachable checkmates through 5 pieces (per winner / combined) | **NOT IN OEIS** (0 hits). |
| `118590`, `3607788`, `92150030`, `3489242634` | 4-pawn, 5-pawn, ≤5-knight, 6-knight checkmates per winner | **NOT IN OEIS** (0 hits for all four). |
| `0, 0, 0, 0, 8, 347, 10828, 435767, ...` | Games ending in checkmate at ply $n$ (Labelle) | **IN OEIS:** **`A079485`** (games, not distinct placements). |
| `0, 0, 0, 0, 0, 3, 51, 1106, 3813, ...` | Checkmate dual-free proof games in $n$ plies | **IN OEIS:** **`A126685`**. |
| `1, 20, 400, 8902, 197281, ...` | Possible chess games at ply $n$ (mentions `17697` in comments!) | **IN OEIS:** **`A048987`** (and `A006494`, `A019319`, `A089956`). |
| `1, 4, 6, 7, 8, 10, ...` / `3, 7, 10, ...` / `28, 43, 127, 262, 549` | Longest DTM on $n\times n$ boards or by piece count | **IN OEIS:** **`A225551`**, **`A225552`**, **`A225556`**, **`A227437`**, **`A260954`**. |

**Takeaway:** The entire sequence of reachable checkmate counts by piece count — `0, 580, 711326, 278509456` (placements per winner) and `0, 580, 711348, 278552825` (with surviving castling rights) — as well as all restricted exact classes are **completely absent from OEIS** and ready for OEIS submission once externally verified!

---

## 4. Retrograde Depth (`11,530 <= D <= 17,698`): Critical 2026 Prior-Art Overlap

### 4.1 Upper Bound `17,697` Plies — ALREADY PROVED BY JUNYEOP YIM (AUG 14, 2026)!
This is the **single most important freshness catch** of the entire audit:
- **O. Heimo (2004)**, *Pisin shakkipeli / The longest chess game*, *Suomen Tehtäväniekat* 58(4–5), pp. 159–162: longest game under 50-move rule.
- **François Labelle (2015, updated 2020)**, *The longest possible chess game, and bounds on the number of possible chess games* (`https://wismuth.com/chess/longest-game.html`): constructed an explicit legal game of **8,848.5 moves = 17,697 plies** under the 2014 FIDE automatic 75-move rule (118 segments from 96 pawn moves + 30 captures − 8 mandatory pawn-capture overlaps).
- **Tom Murphy VII (2020)**, *Is this the longest chess game?*, *SIGBOVIK 2020*, pp. 20–31 (`https://tom7.org/chess/longest.pdf`): verified a 17,697-ply legal game and established an arithmetic upper bound of **17,699 plies**, leaving 17,698 and 17,699 open.
- **Junyeop Yim (Aug 14, 2026, `arXiv:2608.14762v1`)**, *The maximum length of a chess game under the 2023 FIDE Laws* (companion Zenodo `10.5281/zenodo.21828025`):
  - **Proved** that any game achieving all 118 segments (117 resets + final segment) must incur **at least three color switches** between successive reset movers, each costing 1 ply due to parity, yielding the exact sharp upper bound **$150 \cdot 118 - 3 = 17,697$ plies** (closing the 17,698–17,699 gap!).
  - **Direct overlap with `Retrograde-Depth.md`:** Lines 44–48 of `/Users/computer/checkmate-research/proofs/Retrograde-Depth.md` prove `117 × 150 + 150 - 3 = 17,697` via the **exact same 3-switch argument**, without citing Labelle (2015/2020), Murphy (2020), or Yim (2026)!
  - **Required fix:** Cite Labelle (2015/2020), Murphy (2020), and **Yim (Aug 2026, `arXiv:2608.14762`)** explicitly! Note that `Retrograde-Depth.md` extends the 17,697-ply bound slightly beyond legal games from the standard start to **arbitrary locally valid setups** satisfying the 32-man file condition (yielding $D \le 17,698$), and shows that dropping the 32-man file condition still forces $\ge 2$ switches ($D \le 17,699$).

### 4.2 Lower Bound `11,530` & Related Retrograde Literature — NET-NEW!
- **Computational complexity of retrograde reachability:** Josh Brunner, Erik D. Demaine, Dylan Hendrickson, & Julian Wellman (Oct 19, 2020, `arXiv:2010.09271`), *Complexity of Retrograde and Helpmate Chess Problems: Even Cooperative Chess is Hard* — proved generalized $n\times n$ retrograde reachability and helpmate are **PSPACE-complete**. (See also Zhujun Zhang, `arXiv:2208.05376`, Aug 2022, EXPTIME-completeness of selfmate/reflexmate.)
- **Automated unwinnability & cage verification:**
  - Miguel Ambrona (FUN 2022, LIPIcs Vol. 226, DOI `10.4230/LIPIcs.FUN.2022.2`), *A Practical Algorithm for Chess Unwinnability* (`chasolver`).
  - Theodore Hwa (`https://github.com/hwatheod/retractor-python`, `doc/cages.pdf`): automated verification of retrograde "cages" (permanent pocket obstructions like the `a7–d7` + `Bc8` cage trapping `Kb8` in `Retrograde-Depth.md`).
- **Extreme 75-move compositions:** *Peräkylän mahdoton pussiperähelvetti* ("The Impossible Backwater Dead-End Hell", `2n5/rnb5/qr6/kb6/p1p5/2Bppppp/1PPPPPPP/RNBQKBNR w - - 0 1`) stretches a *legal* proof/checkmate game to 2,031 moves (4,062 plies) under the 75-move rule — **not** an illegal checkmate passing a backward search.
- **2026 Retrograde AI Benchmark:** Tidor-Vlad Pricope (Oct 29, 2026, `arXiv:2610.39341`), *RetroChessBench: A Benchmark for Reconstructing and Proving Chess Histories* — benchmarks frontier LLMs (including GPT 6 Astra) on 12 retrograde tasks; does not address maximum retrograde false-positive depth.
- **Verdict:** Defining the exact local-history false-positive threshold $D$ for impossible checkmates and constructing the explicit **11,529-ply locally legal witness** (`rkb5/pppp4/N7/8/2n5/8/6K1/1R6 b - - 149 5765`, proving $D \ge 11,530$) is **net-new** (and note that tightening `11,530` toward `17,698` by packing more pawn-advance resets into the non-cage files `e, f, g, h` is an obvious, concrete follow-up!).

---

## 5. Adversarial Defense: 2-Capture & 3-Capture Draw Chess

- **Search scope:** arXiv, Chess StackExchange, Wikipedia, GitHub, Reddit (`r/chessvariants`), Chess.com, combinatorial game theory literature.
- **Findings:**
  - Informal discussions of **"No-Capture Chess" / "Captureless Chess" / "Pacifist Chess"** exist on `r/chessvariants` and Chess.com forums, observing heuristically that banning all captures leads to easy fortresses/draws.
  - No academic paper, Chess SE proof, or computer-verified certificate was found proving that a defender can **guarantee survival against all opposing play** through 0 captures (`Knight-Defense.md`: 1-capture and 2-capture draw chess) or through 2 captures (`Three-Captures.md`: 3-capture draw chess, via a 1,192,225-node opening certificate + closed-form hand strategy).
  - Note also **Rosenthal et al. (Dec 18, 2026, `arXiv:2612.31237`)**, *Discovery of Adversarial Endgame Chess Positions*, which studies engine-breaking endgame positions (unrelated to bounded-capture defensive strategies).
- **Verdict:** Both `Knight-Defense.md` and `Three-Captures.md` are **100% net-new**.

---

## 6. Primary Source Register (Verified URLs & Dates)

1. **Andrew Buchanan**, *Mod 2 Problems & Solutions* (2000s–2017): `https://anselan.com/MOD.html`, `https://anselan.com/MODsols.html`, `https://anselan.com/PAR.html`, `https://anselan.com/SYM.html`
2. **Chess StackExchange #29073** (*"Is the number of legal chess positions odd or even?"*, Mar 2020; update #46329 by Laska/Buchanan, Oct 31 / Nov 11, 2024): `https://chess.stackexchange.com/questions/29073/is-the-number-of-legal-chess-positions-odd-or-even`
3. **Miguel Ambrona**, *Vampires in Chess* series on Lichess:
   - Part I (Nov 1, 2023): `https://lichess.org/@/ambrona/blog/vampires-in-chess/3MOYWXZY`
   - Part II – *The Chase* (Nov 8, 2023): `https://lichess.org/@/ambrona/blog/vampires-in-chess-ii-the-chase/qvi2ztjt`
   - Part III – *The Encounter* (Nov 2023) & Hopper `OP033` (Jul 13, 2023): `https://www.thehoppermagazine.com/OP033` (and `SS104`: `https://www.thehoppermagazine.com/SS104`)
   - Part IV – *The Castle of Chess Vampires* (Nov 1, 2024): `https://lichess.org/@/ambrona/blog/the-castle-of-chess-vampires/iNHDhlxC` & Hopper `SS135` (Dec 24, 2023): `https://www.thehoppermagazine.com/SS135`
   - Hopper Issue 7 *"Red vs Blue!"* / `AA116` (Oct 19, 2024): `https://www.thehoppermagazine.com/AA116`; Issue 8 `AA150` (Dec 31, 2024): `https://www.thehoppermagazine.com/AA150`
   - Part V – *Running Water* (Oct 31, 2026): `https://lichess.org/@/ambrona/blog/vampires-in-chess-v-running-water/pMvCqdPi`
4. **Miguel Ambrona & Andrew Buchanan**, *Problemas* 48 (2024, `P1423547`), verified in `miguel-ambrona/sherlock` commit `49418f2c` (Sep 25, 2026) & vampire branches (`ambrona@vampires`, `ambrona@vampires2`, `ambrona@vampires3`): `https://github.com/miguel-ambrona/sherlock`
5. **Miguel Ambrona**, *A Practical Algorithm for Chess Unwinnability*, FUN 2022, LIPIcs 226: `https://doi.org/10.4230/LIPIcs.FUN.2022.2` (`https://github.com/miguel-ambrona/chasolver`, `https://chasolver.org/vampires/`)
6. **John Tromp & Peter Österlund**, *ChessPositionRanking* (2021–Sep 29, 2026): `https://github.com/tromp/ChessPositionRanking` and Texel proof-game kernel (`https://github.com/peterosterlund2/texel/blob/master/doc/proofgame.md`)
7. **François Labelle**, *Statistics on chess games / positions & Longest possible chess game* (`wismuth.com`, 2015–2020): `https://wismuth.com/chess/statistics-games.html`, `https://wismuth.com/chess/statistics-positions.html`, `https://wismuth.com/chess/longest-game.html`
8. **Tom Murphy VII**, *Is this the longest chess game?*, SIGBOVIK 2020: `https://tom7.org/chess/longest.pdf`
9. **Junyeop Yim**, *The maximum length of a chess game under the 2023 FIDE Laws*, Aug 14, 2026: `https://arxiv.org/abs/2608.14762`
10. **Alexander Pavlov**, *Capture-Quiet Decomposition: A Verification Theorem for Chess Endgame Tablebases*, Apr 9, 2026: `https://arxiv.org/abs/2604.07907`
11. **Josh Brunner, Erik D. Demaine, Dylan Hendrickson, Julian Wellman**, *Complexity of Retrograde and Helpmate Chess Problems*, Oct 19, 2020: `https://arxiv.org/abs/2010.09271`
12. **Tidor-Vlad Pricope**, *RetroChessBench*, Oct 29, 2026: `https://arxiv.org/abs/2610.39341`
13. **Theodore Hwa**, *Retractor-Python & Cages*: `https://github.com/hwatheod/retractor-python`
14. **Wikibooks**, *Chess/Analysis of KQK Endgame* (364 KQK checkmates): `https://en.wikibooks.org/wiki/Chess/Analysis_of_KQK_Endgame`
15. **OEIS Sequences Verified (Dec 25, 2026):** `A079485`, `A126685`, `A048987`, `A019319`, `A089956`, `A225551`, `A225552`, `A225556`, `A227437`, `A260954`
16. **AI Math Repositories Checked (Dec 25, 2026 — 0 chess/checkmate/vampire overlap):** `https://github.com/openai/math`, `https://github.com/google-deepmind/formal-conjectures`, `https://github.com/google-deepmind/superhuman`, `https://github.com/google-deepmind/alphaproof-nexus-results`
