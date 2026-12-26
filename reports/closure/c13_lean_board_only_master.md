# C13 · Board-only master reduction in Lean 4.37.1

**[T] Conditional reduction.** In the concrete legal move graph, `Checkmate.Chess.C13.board_only_master` derives all three conclusions from `HA_exit`, `HB1` and `HB2`. The V9 walks, replay, castling-use split and in-cage mate exclusion are kernel proofs. The hypotheses are inputs. This package certifies no numerical census, universal exit ledger, oddness claim or draw-adjudicated result.

## Scope and interfaces

The baseline is the unmodified `Checkmate.Chess.Rules`. All new definitions live in `Checkmate.Chess.C13`. Let W-start mean `startPos` and B-start mean `tau startPos`. The latter starts with Black to move. Names in this report refer to the source files below.

* `Plays s l t` is an inductive list of actual `LegalMoveStep` edges. Each edge requires `isLegalMove` and exact `applyMove` equality. `Reach s t` existentially quantifies the list. The proof of decidability converts in both directions to finite graph walks, using `legalMoves`, `mem_legalMoves_iff`, `finiteTypeFidePos` and the imported general `Chess960Parity.decidableReachOfFinite`. All chess edges come from standard chess.
* `Key` is `Board × Color`. `project` forgets rights and effective EP only at the endpoint. `rev` mirrors ranks, swaps piece colors and flips the turn. It has no fixed point. `tau` additionally mirrors EP and swaps K with k and Q with q. `R` is the W-start image. The opposite-start image at k is equivalent to `R (rev k)`.
* `Mate k` requires one W-start witness that is itself checkmate before projection. `W n p` counts distinct such keys with Black to move. `B n p` counts White to move. Counts use total pieces n (including kings) and total pawns p. Both are invariant under `Board.mirror`. Every pair of natural numbers is covered. The proof never assumes mate is independent of EP.
* `P c x` means x has exact rights c and is reachable from both standard starters. `U c x` means x has rights c, is reachable from W-start and is unreachable from B-start. Equality at a join includes effective EP. `P0` and `U0leg` specialize these to empty rights. This is the zero-rights slice of the standard legal graph, including histories that may have castled.
* `U_nc c x` means `U c x ∧ NoPrior x`. The positive witness uses no castle. The exclusion still ranges over **all** B-start histories. `no_prior_fixed` equates the positive condition with reach from the array carrying just the terminal mask. By monotonicity that mask stays fixed. A search excluding castles on both sides can supply a superset for checking universal conditions. A missing opposite history in that search alone does not prove a standard-game vampire.
* `PureP0` and `PureU0` use the two starts with all rights already removed. The distinction matters for the pure no-castling calculation in S04. `full_to_pure` proves inclusion of `U0leg` in `PureU0` under the B hypotheses. No reverse inclusion or equality of these two counts is assumed or asserted. The parity RHS below counts full zero-rights vampires. Substituting a pure-only census would require an additional argument excluding opposite-starter injections.

Local conventions were checked against V6 §2.1, V9 §2.1, P2-02 §2, the A05 trajectory audit, S02/S04 and the C03/C04/C07 closure reports. No external calculation is imported as a Lean proof.

## V9, exact state and clocks

Each row is a list of eight quiet noncapturing normal moves in coordinate notation. The right column names the surviving mask for an all-rights input. The mirror column starts at `tau startPos` and deletes the reflected bit.

| Bit | W-start sequence | B-start mirror | W-start survivors |
|---|---|---|---|
| K | `g1f3 g8f6 h1g1 f6g8 g1h1 g8f6 f3g1 f6g8` | `g8f6 g1f3 h8g8 f3g1 g8h8 g1f3 f6g8 f3g1` | Qkq |
| Q | `b1c3 b8c6 a1b1 c6b8 b1a1 b8c6 c3b1 c6b8` | `b8c6 b1c3 a8b8 c3b1 b8a8 b1c3 c6b8 c3b1` | Kkq |
| k | `g1f3 g8f6 f3g1 h8g8 g1f3 g8h8 f3g1 f6g8` | `g8f6 g1f3 f6g8 h1g1 g8f6 g1h1 f6g8 f3g1` | KQq |
| q | `b1c3 b8c6 c3b1 a8b8 b1c3 b8a8 c3b1 c6b8` | `b8c6 b1c3 c6b8 a1b1 b8c6 b1a1 c6b8 c3b1` | KQk |

`S8_start` splits all four constructors and uses `decide +kernel` on the checked runner. `S8_any` proves the result for any incoming rights c on the starting array with White to move and EP absent. `placement` returns to the original board, `turn` returns to its original value, `rights` becomes c minus the named bit, and `ep` returns to none. An already absent bit stays absent. `Plays.mirror` uses the concrete equivariance lemma at every ply. `S8_tau` and `V9_tau` certify the reflected walks. `strip_any_order` permits repeated bits and any order. `V9 c` deletes precisely the complement of c in K, Q, k, q order.

There is no clock, move number or repetition history in `FidePos`. The separate `endClock` fold uses `fideChessRules.stepClock`. `S8_data`, `quiet_clock`, `V9_data` and `V9_clock` give +8 per row, hence +32, +24 or +16 when retaining zero, one or two bits. These are separate eight-ply strips. A later reset clears the extra clock cost. No clock bound, repetition, 50-move claim, automatic 75-move draw, fivefold termination or dead-position cutoff is imposed on `Plays`. The same replay under draw rules would need independent legality through the prefix and each affected epoch, including the final-ply mate precedence and any relevant history constraints.

## Proof and hypothesis map

1. **Trajectory [T].** `C_used` unions the actual move labels' used rights. `castle_iff` identifies the nonempty cases. `step_mask` and `castle_consumes` prove monotone intersection, the required bit and erasure of both rights of the mover. `no_second_castle` excludes a later castle of either wing by that color. `Plays.tier` proves that used bits united with a retained Tier subset of terminal bits still form a Tier mask. `Plays.restrict` uses the concrete transfer law at every edge. `replay` retains any requested terminal subset c, starting the replay with exactly the used bits union c. Setting c empty gives `trajectory_reduction` with identical moves after V9 and exact placement, turn and effective EP at the end. Terminal rights are zero. `strip_all_iff` proves all-rights deletion permits that same list exactly for castle-free games. The nine masks are 0, K, Q, k, q, Kk, Qq, Kq, Qk. This restriction applies after the stripper prefix. No uniqueness of a game's history is required.
2. **H_B1 and H_B2.** For every two-bit clan `HB1` requires zero mates in U and each legal castle to reach P at the incoming mask intersected with the keep mask. `exit_masks` proves this is a singleton, and `castle_consumes` identifies it with the opponent's remaining bit. For every singleton `HB2` requires zero mates in U_nc and every legal castle from it to reach P0. Only the exit clauses are needed in this proof. Before the first castle, either the exact source already pairs, or its no-prior witness permits the appropriate hypothesis. From the paired landing, the same suffix works. For a singleton endpoint, replay retains that singleton along with the rights used. Thus `one_bit_collapse` proves every castled history ending there pairs and `U c = U_nc c` (Corollary 3). At zero rights `zero_uncastled` gives a pure witness for every vampire.
3. **H_A.** `HA_exit` tests every legal first exit from the pure White zero-rights start. Every prefix through the parent must be in `C0W1`. The child must pair at the exact four-field key in P0. `pure_exits_suffice` also accepts pairs certified from the pure starts by prepending the V9 walks. `cage_start`, `cage_or_pair` and suffix extension confine every U0leg key to the cage under H_A and both B premises. No backward closure or no-return hypothesis is used.
4. **Cage.** `C0W1` uses zero rights and EP, nonmoving king safety, and `side` on the board and its color/rank reflection. It fixes b–g pawns and both bishops at home, eight pawns, two bishops and two rooks per side, one king on e or d and an optional home queen requiring the king on e. Each wing allows a home pawn and corner or adjacent rook, a single push with that rook also allowed on the pawn home square, or a diagonal seal with adjacent rook and corner knight of either color. Surviving knights plus opposite seals equal two per color. Board occupancy enforces distinct squares. The explicit `noEP` test excludes pawns on their EP capture ranks, redundant with the eight occupied pawn slots. The predicate is structural. No mate exclusion is included. `cage_no_mate` uses safety before the last move to eliminate simultaneous knight checks. With a king on e1, c2xd3 or g2xf3 captures the checker. With a king on d1, b2xc3 or f2xe3 works. The proof checks the resulting attacks and legal moves, then mirrors for Black.
5. **Corollary 1.** `exits_imply_mate` gives `HA_mate`. From that weaker zero-mate input alone, `mate_mirror` and `universal_WB` suffice. The mate transfers to zero rights with EP unchanged, pairs there and mirrors back. `pure_mate_bridge` accepts zero mates in PureU0 with both B hypotheses. The counts are literal lengths of filtered duplicate-free lists. Reachability decidability and enumeration are constructive and symbolic.
6. **Corollary 2.** `projection_exact` proves an exact bijection using the section `canonical` with empty rights and no EP. Any opposite-start witness of the same cage placement must also have no effective EP by `effective_none` and `ep_unique`. It can therefore be stripped to the identical full key. Conversely a projected vampire has a zero-rights representative, which must be confined. `vampire_count` equates the two exclusive counts. The paired part of R is even under the fixed-point-free involution `rev`. `board_parity` concludes the required congruence. This uses the first-exit form of H_A. A mate-only test does not supply the EP and exterior control for counting all positions.

## Standalone build and audit

Project directory `/Users/computer/checkmate-work/tracks/closure/c13_lean_board_only_master/`. The default library target imports the audit. The local toolchain reported `Lean (version 4.37.1, arm64-apple-darwin24.6.0, commit 6be762c4573d467cf3159beda61a8e74cc269a36, Release)`.

```sh
cd /Users/computer/checkmate-work/tracks/closure/c13_lean_board_only_master
export PATH="/Users/computer/.elan/bin:$PATH"
lake clean && lake build >build.log 2>&1
python3 verify.py >audit.log 2>&1
diff -u before.txt after.txt
```

The clean `lake build` exited **0** with 49 jobs, 0 warnings and 0 errors. The concrete V9 module took 1.1 seconds in that build. All 70 audited declarations passed. The allowed dependency sets actually printed are subsets of `{propext, Quot.sound}`. No `Classical.choice`, `sorryAx` or native evaluation axiom occurs in these closures. No proof uses a computed census.

The audit compares the mirrored source and package files with `cmp`, checks every new public theorem is listed, uses `grep -nE` for the whole tokens `sorry`, `admit`, `native_decide`, `axiom` and the identifier `Classical.choice` on new Lean source, and checks all Lean sources for the four prohibited tokens after removing comments. All these scans returned zero matches. Original headers mention prohibited constructs by name, and the mirrored library includes unrelated classical results. The transitive dependency claim applies to the declarations audited here. The build itself is standalone. Only the optional byte comparison in the audit uses the original checkout.

Git status was unavailable because `lean-checkmate/` has no Git repository and `checkmate-github/` was absent on both inspections. Neither path was written. Before and after SHA-256 inventories of all 170 regular files in `lean-checkmate/`, including build products, matched with `diff` exit 0. The two inventories were obtained from the workspace root with `find lean-checkmate -type f -exec openssl dgst -sha256 {} + | sort`.

### Inventory

| File under the project | Contents |
|---|---|
| `Checkmate.lean` | Default root importing the axiom audit |
| `Checkmate/V9Strippers.lean` | List trajectories, masks, legal prefixes, mirrors and clock |
| `Checkmate/Trajectory.lean` | Castling-use split, monotonicity and exact replay |
| `Checkmate/Reach.lean` | Reachability, projected mates, clan sets and decision procedures |
| `Checkmate/Branches.lean` | First castle argument, fixed masks and one-bit collapse |
| `Checkmate/Cage.lean` | Static C0W1, first exit and confinement |
| `Checkmate/CageDefense.lean` | Legal in-cage check evasions and last-step argument |
| `Checkmate/BoardOnlyMasterReduction.lean` | Counts, EP uniqueness, parity, master theorem and pure interfaces |
| `Checkmate/AxiomCheckC13.lean` | 70 explicit dependency checks |
| `Checkmate/Chess/{Basic,Attacks,Rules}.lean` | Byte-identical concrete chess sources |
| `Checkmate/{Symmetry,Splicing,NoCastleDescent,CastlingNecessity,HalfClock,FideLoopErasure,FideEpochVacuity,CageExitCutset,FideCutset,VampireParity,Chess960Parity}.lean` | Byte-identical library dependencies |
| `lean-toolchain`, `lakefile.toml`, `lake-manifest.json` | Copied version and package settings, locally generated manifest |
| `verify.py`, `build.log`, `audit.log`, `signatures.txt`, `axioms.txt`, `before.txt`, `after.txt` | Reproducible audit and captured evidence |

## Exact hypothesis definitions

From the source in namespace `Checkmate.Chess.C13`.


```lean
def P (c : Rights) (x : FidePos) :=
  x.rights = c ∧ Reach startPos x ∧ Reach (tau startPos) x
def U (c : Rights) (x : FidePos) :=
  x.rights = c ∧ Reach startPos x ∧ ¬ Reach (tau startPos) x
def NoPrior (x : FidePos) := ∃ l, Plays startPos l x ∧ C_used l = .empty
def U_nc (c : Rights) (x : FidePos) := U c x ∧ NoPrior x
abbrev P0 := P .empty
abbrev U0leg := U .empty
```

```lean
def HA_exit := ∀ x l, Plays (initial .empty) l x →
  (∀ u p q, l = p ++ q → Plays (initial .empty) p u → C0W1 u) →
  ∀ m y, LegalMoveStep x m y → ¬ C0W1 y → P0 y
```

```lean
def HA_mate := ∀ x, U0leg x → isCheckmate x = false
def HB1 := ∀ c, Two c → ∀ x, U c x →
  isCheckmate x = false ∧ ∀ m y, Castle m → LegalMoveStep x m y → P (c.inter m.keepMask) y
def HB2 := ∀ c, One c → ∀ x, U_nc c x →
  isCheckmate x = false ∧ ∀ m y, Castle m → LegalMoveStep x m y → P0 y
```

```lean
def PureP0 (x : FidePos) := Reach (initial .empty) x ∧ Reach (tau (initial .empty)) x
def PureU0 (x : FidePos) := Reach (initial .empty) x ∧ ¬ Reach (tau (initial .empty)) x

def PureExits := ∀ x l, Plays (initial .empty) l x → Inside l →
  ∀ m y, LegalMoveStep x m y → ¬ C0W1 y → PureP0 y
```

## Verbatim Lean type signatures

Output of `#check @name` with `format.width 110`, including implicit parameters.

```text
@Checkmate.Chess.C13.Plays.append : ∀ {x y z : Checkmate.Chess.FidePos} {ms ns : List Checkmate.Chess.RichMove},
  Checkmate.Chess.C13.Plays x ms y → Checkmate.Chess.C13.Plays y ns z → Checkmate.Chess.C13.Plays x (ms ++ ns) z
@Checkmate.Chess.C13.Plays.mirror : ∀ {x y : Checkmate.Chess.FidePos} {ms : List Checkmate.Chess.RichMove},
  Checkmate.Chess.C13.Plays x ms y →
    Checkmate.Chess.C13.Plays (Checkmate.Chess.tau x) (List.map Checkmate.Chess.RichMove.mirror ms)
      (Checkmate.Chess.tau y)
Checkmate.Chess.C13.used_append : ∀ (l r : List Checkmate.Chess.RichMove),
  Checkmate.Chess.C13.C_used (l ++ r) = (Checkmate.Chess.C13.C_used l).union (Checkmate.Chess.C13.C_used r)
@Checkmate.Chess.C13.Plays.restrict : ∀ {x y : Checkmate.Chess.FidePos} {ms : List Checkmate.Chess.RichMove},
  Checkmate.Chess.C13.Plays x ms y →
    ∀ (c : Checkmate.Rights),
      Checkmate.Chess.C13.C_used ms ≤ c →
        Checkmate.Chess.C13.Plays (Checkmate.Chess.C13.mask x c) ms (Checkmate.Chess.C13.mask y c)
@Checkmate.Chess.C13.run_sound : ∀ {x y : Checkmate.Chess.FidePos} {ms : List Checkmate.Chess.RichMove},
  Checkmate.Chess.C13.run x ms = some y → Checkmate.Chess.C13.Plays x ms y
Checkmate.Chess.C13.S8_start : ∀ (b : Checkmate.Chess.C13.Bit),
  Checkmate.Chess.C13.Plays Checkmate.Chess.startPos (Checkmate.Chess.C13.S8 b)
    (Checkmate.Chess.C13.initial (Checkmate.Rights.all.diff (Checkmate.Chess.C13.bit b)))
Checkmate.Chess.C13.S8_data : ∀ (b : Checkmate.Chess.C13.Bit),
  (Checkmate.Chess.C13.S8 b).length = 8 ∧
    Checkmate.Chess.C13.C_used (Checkmate.Chess.C13.S8 b) = Checkmate.Rights.empty ∧
      (Checkmate.Chess.C13.S8 b).any Checkmate.Chess.RichMove.isReset = false
Checkmate.Chess.C13.S8_any : ∀ (b : Checkmate.Chess.C13.Bit) (c : Checkmate.Rights),
  Checkmate.Chess.C13.Plays (Checkmate.Chess.C13.initial c) (Checkmate.Chess.C13.S8 b)
    (Checkmate.Chess.C13.initial (c.diff (Checkmate.Chess.C13.bit b)))
Checkmate.Chess.C13.S8_tau : ∀ (b : Checkmate.Chess.C13.Bit) (c : Checkmate.Rights),
  Checkmate.Chess.C13.Plays (Checkmate.Chess.tau (Checkmate.Chess.C13.initial c))
    (List.map Checkmate.Chess.RichMove.mirror (Checkmate.Chess.C13.S8 b))
    (Checkmate.Chess.tau (Checkmate.Chess.C13.initial (c.diff (Checkmate.Chess.C13.bit b))))
Checkmate.Chess.C13.strip_any_order : ∀ (bs : List Checkmate.Chess.C13.Bit) (c : Checkmate.Rights),
  Checkmate.Chess.C13.Plays (Checkmate.Chess.C13.initial c) (Checkmate.Chess.C13.strips bs)
    (Checkmate.Chess.C13.initial (Checkmate.Chess.C13.eraseBits c bs))
Checkmate.Chess.C13.V9_start : ∀ (c : Checkmate.Rights),
  Checkmate.Chess.C13.Plays Checkmate.Chess.startPos (Checkmate.Chess.C13.V9 c) (Checkmate.Chess.C13.initial c)
Checkmate.Chess.C13.V9_tau : ∀ (c : Checkmate.Rights),
  Checkmate.Chess.C13.Plays (Checkmate.Chess.tau Checkmate.Chess.startPos)
    (List.map Checkmate.Chess.RichMove.mirror (Checkmate.Chess.C13.V9 c))
    (Checkmate.Chess.tau (Checkmate.Chess.C13.initial c))
Checkmate.Chess.C13.V9_data : ∀ (c : Checkmate.Rights),
  (Checkmate.Chess.C13.V9 c).length = 8 * (Checkmate.Chess.C13.deleted c).length ∧
    Checkmate.Chess.C13.C_used (Checkmate.Chess.C13.V9 c) = Checkmate.Rights.empty ∧
      (Checkmate.Chess.C13.V9 c).any Checkmate.Chess.RichMove.isReset = false
Checkmate.Chess.C13.castle_iff : ∀ (m : Checkmate.Chess.RichMove),
  Checkmate.Chess.C13.Castle m ↔ ∃ a b, m = Checkmate.Chess.RichMove.castle a b
@Checkmate.Chess.C13.step_mask : ∀ {x y : Checkmate.Chess.FidePos} {m : Checkmate.Chess.RichMove},
  Checkmate.Chess.LegalMoveStep x m y → m.usedRights ≤ x.rights ∧ y.rights = x.rights.inter m.keepMask
@Checkmate.Chess.C13.castle_consumes : ∀ {x y : Checkmate.Chess.FidePos} {a : Checkmate.Color}
  {b : Checkmate.Chess.CastleSide} (e : Checkmate.Chess.LegalMoveStep x (Checkmate.Chess.RichMove.castle a b) y),
  (Checkmate.Chess.RichMove.castle a b).usedRights ≤ x.rights ∧
    y.rights =
      match a, e with
      | Checkmate.Color.white, e => { wk := false, wq := false, bk := x.rights.bk, bq := x.rights.bq }
      | Checkmate.Color.black, e => { wk := x.rights.wk, wq := x.rights.wq, bk := false, bq := false }
@Checkmate.Chess.C13.Plays.bounds : ∀ {x y : Checkmate.Chess.FidePos} {ms : List Checkmate.Chess.RichMove},
  Checkmate.Chess.C13.Plays x ms y →
    Checkmate.Chess.C13.C_used ms ≤ x.rights ∧
      y.rights ≤ x.rights ∧ (Checkmate.Chess.C13.C_used ms).inter y.rights = Checkmate.Rights.empty
Checkmate.Chess.C13.no_castle_iff : ∀ (l : List Checkmate.Chess.RichMove),
  Checkmate.Chess.C13.C_used l = Checkmate.Rights.empty ↔
    ∀ (m : Checkmate.Chess.RichMove), m ∈ l → ¬Checkmate.Chess.C13.Castle m
@Checkmate.Chess.C13.no_second_castle : ∀ {x y : Checkmate.Chess.FidePos} {ms : List Checkmate.Chess.RichMove}
  {a : Checkmate.Color} {b : Checkmate.Chess.CastleSide},
  Checkmate.Chess.C13.Plays x (Checkmate.Chess.RichMove.castle a b :: ms) y →
    ∀ (d : Checkmate.Chess.CastleSide), ¬Checkmate.Chess.RichMove.castle a d ∈ ms
Checkmate.Chess.C13.castle_tier : ∀ (a : Checkmate.Color) (b : Checkmate.Chess.CastleSide) (c : Checkmate.Rights),
  c ≤ (Checkmate.Chess.RichMove.castle a b).keepMask →
    Checkmate.Chess.C13.Tier c →
      Checkmate.Chess.C13.One ((Checkmate.Chess.RichMove.castle a b).usedRights.union c) ∧ c = Checkmate.Rights.empty ∨
        Checkmate.Chess.C13.Two ((Checkmate.Chess.RichMove.castle a b).usedRights.union c) ∧ Checkmate.Chess.C13.One c
@Checkmate.Chess.C13.Plays.tier : ∀ {x y : Checkmate.Chess.FidePos} {ms : List Checkmate.Chess.RichMove},
  Checkmate.Chess.C13.Plays x ms y →
    ∀ (c : Checkmate.Rights),
      c ≤ y.rights → Checkmate.Chess.C13.Tier c → Checkmate.Chess.C13.Tier ((Checkmate.Chess.C13.C_used ms).union c)
@Checkmate.Chess.C13.replay : ∀ {y : Checkmate.Chess.FidePos} {ms : List Checkmate.Chess.RichMove},
  Checkmate.Chess.C13.Plays Checkmate.Chess.startPos ms y →
    ∀ (c : Checkmate.Rights),
      c ≤ y.rights →
        Checkmate.Chess.C13.Plays (Checkmate.Chess.C13.initial ((Checkmate.Chess.C13.C_used ms).union c)) ms
          (Checkmate.Chess.C13.setCR y c)
@Checkmate.Chess.C13.trajectory_reduction : ∀ {y : Checkmate.Chess.FidePos} {ms : List Checkmate.Chess.RichMove},
  Checkmate.Chess.C13.Plays Checkmate.Chess.startPos ms y →
    Checkmate.Chess.C13.Tier (Checkmate.Chess.C13.C_used ms) ∧
      (Checkmate.Chess.C13.C_used ms = Checkmate.Rights.empty ↔
          ∀ (m : Checkmate.Chess.RichMove), m ∈ ms → ¬Checkmate.Chess.C13.Castle m) ∧
        Checkmate.Chess.C13.Plays Checkmate.Chess.startPos (Checkmate.Chess.C13.V9 (Checkmate.Chess.C13.C_used ms))
            (Checkmate.Chess.C13.initial (Checkmate.Chess.C13.C_used ms)) ∧
          Checkmate.Chess.C13.Plays (Checkmate.Chess.C13.initial (Checkmate.Chess.C13.C_used ms)) ms
              (Checkmate.Chess.C13.setCR y Checkmate.Rights.empty) ∧
            Checkmate.Chess.C13.Plays Checkmate.Chess.startPos
              (Checkmate.Chess.C13.V9 (Checkmate.Chess.C13.C_used ms) ++ ms)
              (Checkmate.Chess.C13.setCR y Checkmate.Rights.empty)
@Checkmate.Chess.C13.strip_all_iff : ∀ {y : Checkmate.Chess.FidePos} {ms : List Checkmate.Chess.RichMove},
  Checkmate.Chess.C13.Plays Checkmate.Chess.startPos ms y →
    (Checkmate.Chess.C13.Plays (Checkmate.Chess.C13.initial Checkmate.Rights.empty) ms
        (Checkmate.Chess.C13.setCR y Checkmate.Rights.empty) ↔
      Checkmate.Chess.C13.C_used ms = Checkmate.Rights.empty)
Checkmate.Chess.C13.rev_invol : ∀ (k : Checkmate.Chess.C13.Key), Checkmate.Chess.C13.rev (Checkmate.Chess.C13.rev k) = k
Checkmate.Chess.C13.rev_free : ∀ (k : Checkmate.Chess.C13.Key), Checkmate.Chess.C13.rev k ≠ k
Checkmate.Chess.C13.project_tau : ∀ (x : Checkmate.Chess.FidePos),
  Checkmate.Chess.C13.project (Checkmate.Chess.tau x) = Checkmate.Chess.C13.rev (Checkmate.Chess.C13.project x)
Checkmate.Chess.C13.mask_tau : ∀ (x : Checkmate.Chess.FidePos),
  (Checkmate.Chess.tau x).rights = x.rights.mirror ∧ (Checkmate.Chess.tau x).rights.mirror = x.rights
@Checkmate.Chess.C13.Reach.follow : ∀ {x y z : Checkmate.Chess.FidePos} {l : List Checkmate.Chess.RichMove},
  Checkmate.Chess.C13.Reach x y → Checkmate.Chess.C13.Plays y l z → Checkmate.Chess.C13.Reach x z
@Checkmate.Chess.C13.Reach.mirror : ∀ {x y : Checkmate.Chess.FidePos},
  Checkmate.Chess.C13.Reach x y → Checkmate.Chess.C13.Reach (Checkmate.Chess.tau x) (Checkmate.Chess.tau y)
Checkmate.Chess.C13.reach_black : ∀ (x : Checkmate.Chess.FidePos),
  Checkmate.Chess.C13.Reach (Checkmate.Chess.tau Checkmate.Chess.startPos) x ↔
    Checkmate.Chess.C13.Reach Checkmate.Chess.startPos (Checkmate.Chess.tau x)
@Checkmate.Chess.C13.reach_zero : ∀ {x : Checkmate.Chess.FidePos},
  Checkmate.Chess.C13.Reach Checkmate.Chess.startPos x →
    Checkmate.Chess.C13.Reach Checkmate.Chess.startPos (Checkmate.Chess.C13.setCR x Checkmate.Rights.empty)
@Checkmate.Chess.C13.reach_zero_black : ∀ {x : Checkmate.Chess.FidePos},
  Checkmate.Chess.C13.Reach (Checkmate.Chess.tau Checkmate.Chess.startPos) x →
    Checkmate.Chess.C13.Reach (Checkmate.Chess.tau Checkmate.Chess.startPos)
      (Checkmate.Chess.C13.setCR x Checkmate.Rights.empty)
@Checkmate.Chess.C13.mate_zero : ∀ {x : Checkmate.Chess.FidePos},
  Checkmate.Chess.isCheckmate x = true →
    Checkmate.Chess.isCheckmate (Checkmate.Chess.C13.setCR x Checkmate.Rights.empty) = true
@Checkmate.Chess.C13.tier_exit : ∀ {x y : Checkmate.Chess.FidePos} {m : Checkmate.Chess.RichMove},
  Checkmate.Chess.C13.HB1 →
    Checkmate.Chess.C13.HB2 →
      Checkmate.Chess.C13.NoPrior x →
        Checkmate.Chess.C13.Tier x.rights →
          Checkmate.Chess.LegalMoveStep x m y →
            Checkmate.Chess.C13.Castle m → Checkmate.Chess.C13.Reach (Checkmate.Chess.tau Checkmate.Chess.startPos) y
@Checkmate.Chess.C13.tier_down : ∀ {c d : Checkmate.Rights},
  c ≤ d → Checkmate.Chess.C13.Tier d → Checkmate.Chess.C13.Tier c
@Checkmate.Chess.C13.after_first : ∀ {x y : Checkmate.Chess.FidePos} {l : List Checkmate.Chess.RichMove},
  Checkmate.Chess.C13.HB1 →
    Checkmate.Chess.C13.HB2 →
      Checkmate.Chess.C13.Plays x l y →
        Checkmate.Chess.C13.NoPrior x →
          Checkmate.Chess.C13.Tier x.rights →
            Checkmate.Chess.C13.C_used l ≠ Checkmate.Rights.empty →
              Checkmate.Chess.C13.Reach (Checkmate.Chess.tau Checkmate.Chess.startPos) y
@Checkmate.Chess.C13.castled_pair : ∀ {y : Checkmate.Chess.FidePos} {l : List Checkmate.Chess.RichMove}
  {c : Checkmate.Rights},
  Checkmate.Chess.C13.HB1 →
    Checkmate.Chess.C13.HB2 →
      Checkmate.Chess.C13.Plays Checkmate.Chess.startPos l y →
        Checkmate.Chess.C13.C_used l ≠ Checkmate.Rights.empty →
          c ≤ y.rights →
            Checkmate.Chess.C13.Tier c →
              Checkmate.Chess.C13.Reach (Checkmate.Chess.tau Checkmate.Chess.startPos) (Checkmate.Chess.C13.setCR y c)
@Checkmate.Chess.C13.one_bit_collapse : ∀ {c : Checkmate.Rights},
  Checkmate.Chess.C13.HB1 →
    Checkmate.Chess.C13.HB2 →
      Checkmate.Chess.C13.One c →
        (∀ (x : Checkmate.Chess.FidePos) (l : List Checkmate.Chess.RichMove),
            Checkmate.Chess.C13.Plays Checkmate.Chess.startPos l x →
              x.rights = c → Checkmate.Chess.C13.C_used l ≠ Checkmate.Rights.empty → Checkmate.Chess.C13.P c x) ∧
          Checkmate.Chess.C13.U c = Checkmate.Chess.C13.U_nc c
@Checkmate.Chess.C13.zero_uncastled : ∀ {x : Checkmate.Chess.FidePos},
  Checkmate.Chess.C13.HB1 →
    Checkmate.Chess.C13.HB2 →
      Checkmate.Chess.C13.U0leg x → Checkmate.Chess.C13.Reach (Checkmate.Chess.C13.initial Checkmate.Rights.empty) x
Checkmate.Chess.C13.mate_mirror : Checkmate.Chess.C13.HA_mate →
  ∀ (k : Checkmate.Chess.C13.Key), Checkmate.Chess.C13.Mate k → Checkmate.Chess.C13.Mate (Checkmate.Chess.C13.rev k)
Checkmate.Chess.C13.cage_start : Checkmate.Chess.C13.C0W1 (Checkmate.Chess.C13.initial Checkmate.Rights.empty)
@Checkmate.Chess.C13.Plays.unique : ∀ {x y z : Checkmate.Chess.FidePos} {l : List Checkmate.Chess.RichMove},
  Checkmate.Chess.C13.Plays x l y → Checkmate.Chess.C13.Plays x l z → y = z
@Checkmate.Chess.C13.inside_snoc : ∀ {x y : Checkmate.Chess.FidePos} {l : List Checkmate.Chess.RichMove}
  {m : Checkmate.Chess.RichMove},
  Checkmate.Chess.C13.Inside l →
    Checkmate.Chess.C13.Plays (Checkmate.Chess.C13.initial Checkmate.Rights.empty) l x →
      Checkmate.Chess.LegalMoveStep x m y → Checkmate.Chess.C13.C0W1 y → Checkmate.Chess.C13.Inside (l ++ [m])
Checkmate.Chess.C13.cage_or_pair : Checkmate.Chess.C13.HA_exit →
  ∀ {x : Checkmate.Chess.FidePos},
    Checkmate.Chess.C13.Reach (Checkmate.Chess.C13.initial Checkmate.Rights.empty) x →
      Checkmate.Chess.C13.C0W1 x ∨ Checkmate.Chess.C13.Reach (Checkmate.Chess.tau Checkmate.Chess.startPos) x
Checkmate.Chess.C13.confined : Checkmate.Chess.C13.HA_exit →
  Checkmate.Chess.C13.HB1 →
    Checkmate.Chess.C13.HB2 → ∀ {x : Checkmate.Chess.FidePos}, Checkmate.Chess.C13.U0leg x → Checkmate.Chess.C13.C0W1 x
@Checkmate.Chess.C13.last_step : ∀ {s t : Checkmate.Chess.FidePos} {l : List Checkmate.Chess.RichMove},
  Checkmate.Chess.C13.Plays s l t → s = t ∨ ∃ x m, Checkmate.Chess.C13.Reach s x ∧ Checkmate.Chess.LegalMoveStep x m t
@Checkmate.Chess.C13.cage_no_mate : ∀ {x : Checkmate.Chess.FidePos},
  Checkmate.Chess.C13.Reach (Checkmate.Chess.C13.initial Checkmate.Rights.empty) x →
    Checkmate.Chess.C13.C0W1 x → Checkmate.Chess.isCheckmate x = false
Checkmate.Chess.C13.exits_imply_mate : Checkmate.Chess.C13.HA_exit →
  Checkmate.Chess.C13.HB1 → Checkmate.Chess.C13.HB2 → Checkmate.Chess.C13.HA_mate
Checkmate.Chess.C13.universal_WB : Checkmate.Chess.C13.HA_mate →
  ∀ (n p : Nat), Checkmate.Chess.C13.W n p = Checkmate.Chess.C13.B n p
@Checkmate.Chess.C13.effective_none : ∀ {b : Checkmate.Chess.Board},
  Checkmate.Chess.C13.noEP b →
    ∀ (c : Checkmate.Color) (s : Checkmate.Chess.Sq), Checkmate.Chess.effectiveEp? b c s = none
@Checkmate.Chess.C13.ep_unique : ∀ {s x : Checkmate.Chess.FidePos},
  s.ep = none → Checkmate.Chess.C13.Reach s x → Checkmate.Chess.C13.noEP x.placement → x.ep = none
Checkmate.Chess.C13.projection_exact : Checkmate.Chess.C13.HA_exit →
  Checkmate.Chess.C13.HB1 →
    Checkmate.Chess.C13.HB2 →
      ∀ (x : Checkmate.Chess.FidePos),
        Checkmate.Chess.C13.U0leg x ↔
          ∃ k,
            (Checkmate.Chess.C13.R k ∧ ¬Checkmate.Chess.C13.R (Checkmate.Chess.C13.rev k)) ∧
              Checkmate.Chess.C13.canonical k = x
Checkmate.Chess.C13.vampire_count : Checkmate.Chess.C13.HA_exit →
  Checkmate.Chess.C13.HB1 →
    Checkmate.Chess.C13.HB2 →
      (Checkmate.CageExitCutset.cardP Checkmate.Chess.C13.keys fun k =>
          Checkmate.Chess.C13.R k ∧ ¬Checkmate.Chess.C13.R (Checkmate.Chess.C13.rev k)) =
        Checkmate.CageExitCutset.cardP Checkmate.Chess.finiteTypeFidePos Checkmate.Chess.C13.U0leg
Checkmate.Chess.C13.board_parity : Checkmate.Chess.C13.HA_exit →
  Checkmate.Chess.C13.HB1 →
    Checkmate.Chess.C13.HB2 →
      Checkmate.CageExitCutset.cardP Checkmate.Chess.C13.keys Checkmate.Chess.C13.R % 2 =
        Checkmate.CageExitCutset.cardP Checkmate.Chess.finiteTypeFidePos Checkmate.Chess.C13.U0leg % 2
Checkmate.Chess.C13.board_only_master : Checkmate.Chess.C13.HA_exit →
  Checkmate.Chess.C13.HB1 →
    Checkmate.Chess.C13.HB2 →
      (∀ (k : Checkmate.Chess.C13.Key),
          Checkmate.Chess.C13.Mate k → Checkmate.Chess.C13.Mate (Checkmate.Chess.C13.rev k)) ∧
        (∀ (n p : Nat), Checkmate.Chess.C13.W n p = Checkmate.Chess.C13.B n p) ∧
          Checkmate.CageExitCutset.cardP Checkmate.Chess.C13.keys Checkmate.Chess.C13.R % 2 =
              Checkmate.CageExitCutset.cardP Checkmate.Chess.finiteTypeFidePos Checkmate.Chess.C13.U0leg % 2 ∧
            ∀ (c : Checkmate.Rights), Checkmate.Chess.C13.One c → Checkmate.Chess.C13.U c = Checkmate.Chess.C13.U_nc c
Checkmate.Chess.C13.decReach : (s x : Checkmate.Chess.FidePos) → Decidable (Checkmate.Chess.C13.Reach s x)
Checkmate.Chess.C13.decR : (k : Checkmate.Chess.C13.Key) → Decidable (Checkmate.Chess.C13.R k)
Checkmate.Chess.C13.decMate : (k : Checkmate.Chess.C13.Key) → Decidable (Checkmate.Chess.C13.Mate k)
Checkmate.Chess.C13.decU : (c : Checkmate.Rights) →
  (x : Checkmate.Chess.FidePos) → Decidable (Checkmate.Chess.C13.U c x)
Checkmate.Chess.C13.decCage : (x : Checkmate.Chess.FidePos) → Decidable (Checkmate.Chess.C13.C0W1 x)
Checkmate.Chess.C13.W : Nat → Nat → Nat
Checkmate.Chess.C13.B : Nat → Nat → Nat
Checkmate.Chess.C13.quiet_clock : ∀ (l : List Checkmate.Chess.RichMove),
  l.any Checkmate.Chess.RichMove.isReset = false → ∀ (k : Nat), Checkmate.Chess.C13.endClock k l = k + l.length
Checkmate.Chess.C13.V9_clock : ∀ (c : Checkmate.Rights) (k : Nat),
  Checkmate.Chess.C13.endClock k (Checkmate.Chess.C13.V9 c) = k + 8 * (Checkmate.Chess.C13.deleted c).length
@Checkmate.Chess.C13.exit_masks : ∀ {x y : Checkmate.Chess.FidePos} {m : Checkmate.Chess.RichMove},
  Checkmate.Chess.LegalMoveStep x m y →
    Checkmate.Chess.C13.Castle m →
      (Checkmate.Chess.C13.Two x.rights → Checkmate.Chess.C13.One y.rights) ∧
        (Checkmate.Chess.C13.One x.rights → y.rights = Checkmate.Rights.empty)
Checkmate.Chess.C13.no_prior_fixed : ∀ (x : Checkmate.Chess.FidePos),
  Checkmate.Chess.C13.NoPrior x ↔ Checkmate.Chess.C13.Reach (Checkmate.Chess.C13.initial x.rights) x
Checkmate.Chess.C13.pure_exits_suffice : Checkmate.Chess.C13.PureExits → Checkmate.Chess.C13.HA_exit
Checkmate.Chess.C13.full_to_pure : Checkmate.Chess.C13.HB1 →
  Checkmate.Chess.C13.HB2 → ∀ (x : Checkmate.Chess.FidePos), Checkmate.Chess.C13.U0leg x → Checkmate.Chess.C13.PureU0 x
Checkmate.Chess.C13.pure_mate_bridge : (∀ (x : Checkmate.Chess.FidePos),
    Checkmate.Chess.C13.PureU0 x → Checkmate.Chess.isCheckmate x = false) →
  Checkmate.Chess.C13.HB1 →
    Checkmate.Chess.C13.HB2 →
      (∀ (k : Checkmate.Chess.C13.Key),
          Checkmate.Chess.C13.Mate k → Checkmate.Chess.C13.Mate (Checkmate.Chess.C13.rev k)) ∧
        ∀ (n p : Nat), Checkmate.Chess.C13.W n p = Checkmate.Chess.C13.B n p
```

## Verbatim axiom output

Output of `lake env lean Checkmate/AxiomCheckC13.lean`.

```text
'Checkmate.Chess.C13.Plays.append' does not depend on any axioms
'Checkmate.Chess.C13.Plays.mirror' depends on axioms: [propext]
'Checkmate.Chess.C13.used_append' depends on axioms: [propext]
'Checkmate.Chess.C13.Plays.restrict' depends on axioms: [propext, Quot.sound]
'Checkmate.Chess.C13.run_sound' depends on axioms: [propext]
'Checkmate.Chess.C13.S8_start' depends on axioms: [propext]
'Checkmate.Chess.C13.S8_data' does not depend on any axioms
'Checkmate.Chess.C13.S8_any' depends on axioms: [propext, Quot.sound]
'Checkmate.Chess.C13.S8_tau' depends on axioms: [propext, Quot.sound]
'Checkmate.Chess.C13.strip_any_order' depends on axioms: [propext, Quot.sound]
'Checkmate.Chess.C13.V9_start' depends on axioms: [propext, Quot.sound]
'Checkmate.Chess.C13.V9_tau' depends on axioms: [propext, Quot.sound]
'Checkmate.Chess.C13.V9_data' depends on axioms: [propext]
'Checkmate.Chess.C13.castle_iff' does not depend on any axioms
'Checkmate.Chess.C13.step_mask' depends on axioms: [propext, Quot.sound]
'Checkmate.Chess.C13.castle_consumes' depends on axioms: [propext, Quot.sound]
'Checkmate.Chess.C13.Plays.bounds' depends on axioms: [propext, Quot.sound]
'Checkmate.Chess.C13.no_castle_iff' depends on axioms: [propext, Quot.sound]
'Checkmate.Chess.C13.no_second_castle' depends on axioms: [propext, Quot.sound]
'Checkmate.Chess.C13.castle_tier' does not depend on any axioms
'Checkmate.Chess.C13.Plays.tier' depends on axioms: [propext, Quot.sound]
'Checkmate.Chess.C13.replay' depends on axioms: [propext, Quot.sound]
'Checkmate.Chess.C13.trajectory_reduction' depends on axioms: [propext, Quot.sound]
'Checkmate.Chess.C13.strip_all_iff' depends on axioms: [propext, Quot.sound]
'Checkmate.Chess.C13.rev_invol' depends on axioms: [propext]
'Checkmate.Chess.C13.rev_free' does not depend on any axioms
'Checkmate.Chess.C13.project_tau' does not depend on any axioms
'Checkmate.Chess.C13.mask_tau' does not depend on any axioms
'Checkmate.Chess.C13.Reach.follow' does not depend on any axioms
'Checkmate.Chess.C13.Reach.mirror' depends on axioms: [propext]
'Checkmate.Chess.C13.reach_black' depends on axioms: [propext]
'Checkmate.Chess.C13.reach_zero' depends on axioms: [propext, Quot.sound]
'Checkmate.Chess.C13.reach_zero_black' depends on axioms: [propext, Quot.sound]
'Checkmate.Chess.C13.mate_zero' depends on axioms: [propext, Quot.sound]
'Checkmate.Chess.C13.tier_exit' depends on axioms: [propext, Quot.sound]
'Checkmate.Chess.C13.tier_down' does not depend on any axioms
'Checkmate.Chess.C13.after_first' depends on axioms: [propext, Quot.sound]
'Checkmate.Chess.C13.castled_pair' depends on axioms: [propext, Quot.sound]
'Checkmate.Chess.C13.one_bit_collapse' depends on axioms: [propext, Quot.sound]
'Checkmate.Chess.C13.zero_uncastled' depends on axioms: [propext, Quot.sound]
'Checkmate.Chess.C13.mate_mirror' depends on axioms: [propext, Quot.sound]
'Checkmate.Chess.C13.cage_start' does not depend on any axioms
'Checkmate.Chess.C13.Plays.unique' does not depend on any axioms
'Checkmate.Chess.C13.inside_snoc' depends on axioms: [propext]
'Checkmate.Chess.C13.cage_or_pair' depends on axioms: [propext]
'Checkmate.Chess.C13.confined' depends on axioms: [propext, Quot.sound]
'Checkmate.Chess.C13.last_step' does not depend on any axioms
'Checkmate.Chess.C13.cage_no_mate' depends on axioms: [propext, Quot.sound]
'Checkmate.Chess.C13.exits_imply_mate' depends on axioms: [propext, Quot.sound]
'Checkmate.Chess.C13.universal_WB' depends on axioms: [propext, Quot.sound]
'Checkmate.Chess.C13.effective_none' depends on axioms: [propext, Quot.sound]
'Checkmate.Chess.C13.ep_unique' depends on axioms: [propext, Quot.sound]
'Checkmate.Chess.C13.projection_exact' depends on axioms: [propext, Quot.sound]
'Checkmate.Chess.C13.vampire_count' depends on axioms: [propext, Quot.sound]
'Checkmate.Chess.C13.board_parity' depends on axioms: [propext, Quot.sound]
'Checkmate.Chess.C13.board_only_master' depends on axioms: [propext, Quot.sound]
'Checkmate.Chess.C13.decReach' depends on axioms: [propext, Quot.sound]
'Checkmate.Chess.C13.decR' depends on axioms: [propext, Quot.sound]
'Checkmate.Chess.C13.decMate' depends on axioms: [propext, Quot.sound]
'Checkmate.Chess.C13.decU' depends on axioms: [propext, Quot.sound]
'Checkmate.Chess.C13.decCage' does not depend on any axioms
'Checkmate.Chess.C13.W' depends on axioms: [propext, Quot.sound]
'Checkmate.Chess.C13.B' depends on axioms: [propext, Quot.sound]
'Checkmate.Chess.C13.quiet_clock' depends on axioms: [propext, Quot.sound]
'Checkmate.Chess.C13.V9_clock' depends on axioms: [propext, Quot.sound]
'Checkmate.Chess.C13.exit_masks' depends on axioms: [propext, Quot.sound]
'Checkmate.Chess.C13.no_prior_fixed' depends on axioms: [propext, Quot.sound]
'Checkmate.Chess.C13.pure_exits_suffice' depends on axioms: [propext, Quot.sound]
'Checkmate.Chess.C13.full_to_pure' depends on axioms: [propext, Quot.sound]
'Checkmate.Chess.C13.pure_mate_bridge' depends on axioms: [propext, Quot.sound]
```

