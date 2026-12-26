/-
  Checkmate/Chess/Rules.lean

  Concrete 8×8 FIDE Chess Legal Move Generator, Exact Mirror-Involution
  Equivariance (`τ`), and Complete `fideChessRules : ChessRules` Instantiation
  connecting concrete 8×8 FIDE chess directly to `Checkmate.Chess.Basic`,
  `Checkmate.Chess.Attacks`, `Checkmate.FideEpochVacuity`, and
  `Checkmate.FideCutset`.

  Highlights:
  - Raw full-state carrier. Legal play from startPos maintains effective EP.
    Arbitrary input must supply valid kings, turn, castling and EP history
    (corrupt/unreachable inputs with the opponent already in check can admit
    enemy-king captures, and dead-position termination is outside the generator).
    Includes `startPos`, `tau`,
    and symbolic `finiteTypeFidePos` (zero kernel enumeration of 13^64).
  - Concrete `RichMove` (normal, double-pawn push, en passant, O-O, O-O-O,
    and all 4 promotions — quiet or capture) with a legal move
    generator `legalMoves : FidePos → List RichMove`, `applyMove`,
    `isResetMove`, `isCheckmate`, `isStalemate`, and `perft`.
  - Complete soundness, completeness, and duplicate-freedom of the generator:
      `mem_legalMoves_iff : m ∈ legalMoves p ↔ isLegalMove p m = true`
      `legalMoves_nodup   : (legalMoves p).Nodup`
  - Concrete 8×8 `τ`-equivariance theorems:
      `tau_involutive`, `tau_flips_stm`, `tau_legalMoveStep`, `tau_legalStep`,
      `tau_isReset`, `tau_isCheckmate`, `tau_isStalemate`.
  - Full `fideChessRules : ChessRules`, `fideSymEpochGraph`, `fideSymGameGraph`,
    and `fide_chess_mateSystem`, deriving concrete 8×8:
      * `fide_chess_kfold_vacuity` (all `k ≥ 2`, zero `Classical.choice`),
      * `fide_chess_fideReach_kfold_eq_75only` (`FideCutset.FideReach`, zero `Classical.choice`),
      * `fide_chess_post_reset_150_tau_symmetry` (ply-150 precedence `τ`-symmetry),
      * `fide_chess_cage_exit_cutset_pairing` (concrete 8×8 FIDE cutset bridge),
      * `fide_chess_startpos_not_tau_fixed` (`tau startPos ≠ startPos`),
      * `perft1_startPos` (`= 20`) and `perft2_startPos` (`= 400`),
      * Concrete 4-ply Fool's Mate FIDE checkmate walk + `τ`-mirror witness.

  Pure Lean 4 core: 0 `sorry`, 0 `admit`, 0 custom axioms, 0 `native_decide`,
  0 `Classical.choice`.
-/

import Checkmate.Chess.Basic
import Checkmate.Chess.Attacks
import Checkmate.FideCutset

namespace Checkmate.Color

/-- Opponent color alias (`Color.opp = Color.flip`). -/
abbrev opp (c : Color) : Color := c.flip

end Checkmate.Color

namespace Checkmate.Chess

/-!
## 1. Concrete 8×8 FIDE State (`FidePos`), Starting Position, and `τ` Involution
-/

/-- Four-boolean FIDE castling rights (`wk, wq, bk, bq`). -/
abbrev CastlingRights := Rights

/-- Raw placement, turn, castling rights and optional EP square.
    Equality is structural. This type imposes no reachability or validity invariant. -/
abbrev FidePos := FullState Board Sq

namespace FidePos

/-- Board placement accessor (`p.board = p.placement`). -/
abbrev board (p : FidePos) : Board := p.placement

/-- Side-to-move accessor (`p.stm = p.turn`). -/
abbrev stm (p : FidePos) : Color := p.turn

/-- Castling-rights accessor (`p.cr = p.rights`). -/
abbrev cr (p : FidePos) : CastlingRights := p.rights

end FidePos

/-- Symbolic `FiniteType` for concrete 8×8 `FidePos` (zero kernel enumeration). -/
def finiteTypeFidePos : FiniteType FidePos :=
  finiteTypeFullState finiteTypeBoard finiteTypeSq

/-- Standard FIDE (#518) starting position (White to move, all castling rights, no EP). -/
def startPos : FidePos :=
  ⟨startBoard, Color.white, Rights.all, none⟩

/-- Color-swapping, rank-flipping FIDE mirror involution `τ : FidePos → FidePos`. -/
def tau (p : FidePos) : FidePos :=
  p.mirror Board.mirror Sq.flipRank

@[simp] theorem tau_involutive (p : FidePos) : tau (tau p) = p := by
  cases p with
  | mk b t r ep =>
    unfold tau FullState.mirror
    simp only [Board.mirror_invol, Color.flip_flip, Rights.mirror_mirror]
    cases ep with
    | none => rfl
    | some s => simp

theorem tau_inj {p₁ p₂ : FidePos} (h : tau p₁ = tau p₂) : p₁ = p₂ := by
  have := congrArg tau h
  simpa using this

@[simp] theorem tau_flips_stm (p : FidePos) : (tau p).stm = p.stm.opp := rfl

/-- Standard starting position is not a fixed point of `τ` (White ≠ Black to move). -/
theorem fide_chess_startpos_not_tau_fixed : tau startPos ≠ startPos := by
  intro h
  have ht := congrArg FullState.turn h
  cases ht

/-!
## 2. Concrete `RichMove`, Mirror Symmetry, Castling Masks, and Reset Predicate
-/

/-- Castling wing (`kingside` = O-O, `queenside` = O-O-O). -/
inductive CastleSide where
  | kingside
  | queenside
  deriving DecidableEq, Repr, Inhabited

/-- Concrete 8×8 FIDE chess move covering all move types:
    normal moves/captures, double-pawn pushes, en passant captures,
    O-O / O-O-O castling, and all 4 promotions (quiet or capture).
    Carrying `moved`, `isCapture`, and castling `color` makes `isReset`,
    `isEpCapture`, `usedRights`, and `keepMask` pure functions of `RichMove`. -/
inductive RichMove where
  | normal (fromSq toSq : Sq) (moved : PieceKind) (isCapture : Bool)
  | doublePawn (fromSq toSq : Sq)
  | enPassant (fromSq toSq : Sq)
  | castle (color : Color) (side : CastleSide)
  | promo (fromSq toSq : Sq) (pk : PromoKind) (isCapture : Bool)
  deriving DecidableEq, Repr

namespace RichMove

/-- Mirror involution on concrete moves (`rank 1..8 ↔ 8..1`, `white ↔ black`). -/
def mirror : RichMove → RichMove
  | normal f t k cap => normal f.flipRank t.flipRank k cap
  | doublePawn f t   => doublePawn f.flipRank t.flipRank
  | enPassant f t    => enPassant f.flipRank t.flipRank
  | castle c s       => castle c.flip s
  | promo f t pk cap => promo f.flipRank t.flipRank pk cap

@[simp] theorem mirror_invol (m : RichMove) : m.mirror.mirror = m := by
  cases m <;> simp [mirror]

theorem mirror_inj {m₁ m₂ : RichMove} (h : m₁.mirror = m₂.mirror) : m₁ = m₂ := by
  have := congrArg mirror h
  simpa using this

/-- True iff the move resets the FIDE 50/75-move halfmove clock (pawn move or capture). -/
def isReset : RichMove → Bool
  | normal _ _ k cap => (k == .pawn) || cap
  | doublePawn _ _   => true
  | enPassant _ _    => true
  | castle _ _       => false
  | promo _ _ _ _    => true

@[simp] theorem isReset_mirror (m : RichMove) : m.mirror.isReset = m.isReset := by
  cases m <;> rfl

/-- True iff the move exercises an en passant capture. -/
def isEpCapture : RichMove → Bool
  | normal _ _ _ _ => false
  | doublePawn _ _ => false
  | enPassant _ _  => true
  | castle _ _     => false
  | promo _ _ _ _  => false

@[simp] theorem isEpCapture_mirror (m : RichMove) : m.mirror.isEpCapture = m.isEpCapture := by
  cases m <;> rfl

/-- Castling right consumed by the move (`empty` for all non-castling moves). -/
def usedRights : RichMove → Rights
  | normal _ _ _ _        => Rights.empty
  | doublePawn _ _        => Rights.empty
  | enPassant _ _         => Rights.empty
  | castle .white .kingside  => ⟨true, false, false, false⟩
  | castle .white .queenside => ⟨false, true, false, false⟩
  | castle .black .kingside  => ⟨false, false, true, false⟩
  | castle .black .queenside => ⟨false, false, false, true⟩
  | promo _ _ _ _         => Rights.empty

@[simp] theorem usedRights_mirror (m : RichMove) :
    m.mirror.usedRights = m.usedRights.mirror := by
  cases m with
  | normal _ _ _ _ => rfl
  | doublePawn _ _ => rfl
  | enPassant _ _ => rfl
  | castle c s => cases c <;> cases s <;> rfl
  | promo _ _ _ _ => rfl

/-- Castling rights surviving after touching square `s` (departure or arrival). -/
def sqKeepMask (s : Sq) : Rights :=
  ⟨!(s == Sq.e1) && !(s == Sq.h1),
   !(s == Sq.e1) && !(s == Sq.a1),
   !(s == Sq.e8) && !(s == Sq.h8),
   !(s == Sq.e8) && !(s == Sq.a8)⟩

/-- Castling rights surviving after moving from `f` to `t`. -/
def touchKeepMask (f t : Sq) : Rights :=
  Rights.inter (sqKeepMask f) (sqKeepMask t)

/-- Castling rights mask retained after executing `m`. -/
def keepMask : RichMove → Rights
  | normal f t _ _ => touchKeepMask f t
  | doublePawn _ _ => Rights.all
  | enPassant _ _  => Rights.all
  | castle .white _ => ⟨false, false, true, true⟩
  | castle .black _ => ⟨true, true, false, false⟩
  | promo f t _ _  => touchKeepMask f t

theorem rights_mirror_inter (a b : Rights) :
    (Rights.inter a b).mirror = Rights.inter a.mirror b.mirror := by
  cases a; cases b; rfl

theorem sq_flipRank_beq (s t : Sq) : (s.flipRank == t.flipRank) = (s == t) := by
  by_cases h : s = t
  · subst h; simp
  · have hne : s.flipRank ≠ t.flipRank := fun heq => h (Sq.flipRank_inj heq)
    rw [beq_false_of_ne hne, beq_false_of_ne h]

theorem sqKeepMask_mirror (s : Sq) : (sqKeepMask s).mirror = sqKeepMask s.flipRank := by
  unfold sqKeepMask Rights.mirror
  have he1 : (s.flipRank == Sq.e1) = (s == Sq.e8) := by
    have h := sq_flipRank_beq s Sq.e8; simpa [Sq.flipRank, Rank.flip] using h
  have hh1 : (s.flipRank == Sq.h1) = (s == Sq.h8) := by
    have h := sq_flipRank_beq s Sq.h8; simpa [Sq.flipRank, Rank.flip] using h
  have ha1 : (s.flipRank == Sq.a1) = (s == Sq.a8) := by
    have h := sq_flipRank_beq s Sq.a8; simpa [Sq.flipRank, Rank.flip] using h
  have he8 : (s.flipRank == Sq.e8) = (s == Sq.e1) := by
    have h := sq_flipRank_beq s Sq.e1; simpa [Sq.flipRank, Rank.flip] using h
  have hh8 : (s.flipRank == Sq.h8) = (s == Sq.h1) := by
    have h := sq_flipRank_beq s Sq.h1; simpa [Sq.flipRank, Rank.flip] using h
  have ha8 : (s.flipRank == Sq.a8) = (s == Sq.a1) := by
    have h := sq_flipRank_beq s Sq.a1; simpa [Sq.flipRank, Rank.flip] using h
  rw [he1, hh1, ha1, he8, hh8, ha8]

theorem touchKeepMask_mirror (f t : Sq) :
    (touchKeepMask f t).mirror = touchKeepMask f.flipRank t.flipRank := by
  unfold touchKeepMask
  rw [rights_mirror_inter, sqKeepMask_mirror, sqKeepMask_mirror]

@[simp] theorem keepMask_mirror (m : RichMove) :
    m.mirror.keepMask = m.keepMask.mirror := by
  cases m with
  | normal f t _ _ => exact (touchKeepMask_mirror f t).symm
  | doublePawn _ _ => rfl
  | enPassant _ _ => rfl
  | castle c s => cases c <;> cases s <;> rfl
  | promo f t _ _ => exact (touchKeepMask_mirror f t).symm

theorem used_cleared (m : RichMove) :
    Rights.inter m.usedRights m.keepMask = Rights.empty := by
  cases m with
  | normal _ _ _ _ => exact Rights.inter_empty_left _
  | doublePawn _ _ => exact Rights.inter_empty_left _
  | enPassant _ _ => exact Rights.inter_empty_left _
  | castle c s => cases c <;> cases s <;> rfl
  | promo _ _ _ _ => exact Rights.inter_empty_left _

end RichMove

/-- Position-indexed halfmove-clock reset predicate (pawn move or capture). -/
def isResetMove (_p : FidePos) (m : RichMove) : Bool := m.isReset

@[simp] theorem isResetMove_mirror (p : FidePos) (m : RichMove) :
    isResetMove (tau p) m.mirror = isResetMove p m :=
  RichMove.isReset_mirror m

/-!
## 3. Pawn Ranks/Directions, Board Updates, and Canonical Effective En Passant
-/

/-- Forward rank step for a pawn of color `c` (`+1` for White, `-1` for Black). -/
def pawnStepDr : Color → Int
  | .white => 1
  | .black => -1

/-- Starting rank of pawns of color `c` (`r2` for White, `r7` for Black). -/
def pawnStartRank : Color → Rank
  | .white => .r2
  | .black => .r7

/-- Promotion destination rank for pawns of color `c` (`r8` for White, `r1` for Black). -/
def pawnPromoRank : Color → Rank
  | .white => .r8
  | .black => .r1

/-- Source rank for en passant captures by color `c` (`r5` for White, `r4` for Black). -/
def epFromRank : Color → Rank
  | .white => .r5
  | .black => .r4

/-- Target (skipped) rank for en passant captures by color `c` (`r6` for White, `r3` for Black). -/
def epTargetRank : Color → Rank
  | .white => .r6
  | .black => .r3

/-- Candidate en passant target square skipped by a `mover` double-pawn push from `f`. -/
def doublePushEpSq (mover : Color) (f : Sq) : Sq :=
  ⟨f.file, epTargetRank mover.flip⟩

theorem pawnStepDr_flip (c : Color) : pawnStepDr c.flip = -pawnStepDr c := by
  cases c <;> rfl

theorem pawnStartRank_flip (c : Color) : (pawnStartRank c).flip = pawnStartRank c.flip := by
  cases c <;> rfl

theorem pawnPromoRank_flip (c : Color) : (pawnPromoRank c).flip = pawnPromoRank c.flip := by
  cases c <;> rfl

theorem epFromRank_flip (c : Color) : (epFromRank c).flip = epFromRank c.flip := by
  cases c <;> rfl

theorem epTargetRank_flip (c : Color) : (epTargetRank c).flip = epTargetRank c.flip := by
  cases c <;> rfl

theorem doublePushEpSq_flip (c : Color) (f : Sq) :
    doublePushEpSq c.flip f.flipRank = (doublePushEpSq c f).flipRank := by
  cases c <;> rfl

theorem pawnAttackDr_eq_neg_pawnStepDr (c : Color) : pawnAttackDr c = -pawnStepDr c := by
  cases c <;> rfl

private theorem rank_flip_beq (r₁ r₂ : Rank) : (r₁.flip == r₂.flip) = (r₁ == r₂) := by
  cases r₁ <;> cases r₂ <;> rfl

private theorem optSq_map_flipRank_beq_some (o : Option Sq) (t : Sq) :
    (o.map Sq.flipRank == some t.flipRank) = (o == some t) := by
  cases o with
  | none => rfl
  | some s =>
    simp only [Option.map_some]
    by_cases h : s = t
    · subst h; simp
    · have hne : s.flipRank ≠ t.flipRank := fun heq => h (Sq.flipRank_inj heq)
      have h1 : (some s.flipRank == some t.flipRank) = false :=
        beq_false_of_ne (fun heq => hne (Option.some.inj heq))
      have h2 : (some s == some t) = false :=
        beq_false_of_ne (fun heq => h (Option.some.inj heq))
      rw [h1, h2]

private theorem optPiece_map_flip_beq_none (o : Option Piece) :
    (o.map Piece.flip == none) = (o == none) := by
  cases o <;> rfl

/-- Pure 8×8 board transformation for a concrete `RichMove`. -/
def applyBoard (b : Board) (c : Color) : RichMove → Board
  | .normal f t k _ =>
    (b.set f none).set t (some ⟨c, k⟩)
  | .doublePawn f t =>
    (b.set f none).set t (some ⟨c, .pawn⟩)
  | .enPassant f t =>
    let capSq : Sq := ⟨t.file, f.rank⟩
    ((b.set f none).set capSq none).set t (some ⟨c, .pawn⟩)
  | .castle .white .kingside =>
    (((b.set Sq.e1 none).set Sq.h1 none).set Sq.g1 (some .wk)).set Sq.f1 (some .wr)
  | .castle .white .queenside =>
    (((b.set Sq.e1 none).set Sq.a1 none).set Sq.c1 (some .wk)).set Sq.d1 (some .wr)
  | .castle .black .kingside =>
    (((b.set Sq.e8 none).set Sq.h8 none).set Sq.g8 (some .bk)).set Sq.f8 (some .br)
  | .castle .black .queenside =>
    (((b.set Sq.e8 none).set Sq.a8 none).set Sq.c8 (some .bk)).set Sq.d8 (some .br)
  | .promo f t pk _ =>
    (b.set f none).set t (some ⟨c, pk.toPieceKind⟩)

theorem applyBoard_mirror (b : Board) (c : Color) (m : RichMove) :
    applyBoard b.mirror c.flip m.mirror = (applyBoard b c m).mirror := by
  cases m with
  | normal f t k cap =>
    simp only [applyBoard, RichMove.mirror, Board.set_mirror, Option.map_none, Option.map_some, Piece.flip]
  | doublePawn f t =>
    simp only [applyBoard, RichMove.mirror, Board.set_mirror, Option.map_none, Option.map_some, Piece.flip]
  | enPassant f t =>
    simp only [applyBoard, RichMove.mirror, Board.set_mirror, Option.map_none, Option.map_some,
      Piece.flip, Sq.flipRank]
  | castle col side =>
    cases col <;> cases side <;>
      simp only [applyBoard, RichMove.mirror, Board.set_mirror, Option.map_none, Option.map_some,
        Piece.flip, Sq.flipRank, Rank.flip, Color.flip]
  | promo f t pk cap =>
    simp only [applyBoard, RichMove.mirror, Board.set_mirror, Option.map_none, Option.map_some, Piece.flip]

/-- Pseudo-legality of an en passant capture from `f` to `t` by color `c`
    (independent of `ep` field so it can be shared by both move legality and effective EP). -/
def isEpPseudoLegal (b : Board) (c : Color) (f t : Sq) : Bool :=
  (t.rank == epTargetRank c) &&
  (f.rank == epFromRank c) &&
  ((f.offset? (-1) (pawnStepDr c) == some t) || (f.offset? 1 (pawnStepDr c) == some t)) &&
  (b.get f == some ⟨c, .pawn⟩) &&
  (b.get t == none) &&
  (b.get ⟨t.file, f.rank⟩ == some ⟨c.flip, .pawn⟩)

/-- Full legality of an en passant capture `f → t` by color `c` on board `b`. -/
def isEpCaptureLegal (b : Board) (c : Color) (f t : Sq) : Bool :=
  isEpPseudoLegal b c f t && !inCheck (applyBoard b c (.enPassant f t)) c

theorem isEpPseudoLegal_mirror (b : Board) (c : Color) (f t : Sq) :
    isEpPseudoLegal b.mirror c.flip f.flipRank t.flipRank = isEpPseudoLegal b c f t := by
  unfold isEpPseudoLegal
  have hr1 : (t.flipRank.rank == epTargetRank c.flip) = (t.rank == epTargetRank c) := by
    rw [← epTargetRank_flip]; exact rank_flip_beq t.rank (epTargetRank c)
  have hr2 : (f.flipRank.rank == epFromRank c.flip) = (f.rank == epFromRank c) := by
    rw [← epFromRank_flip]; exact rank_flip_beq f.rank (epFromRank c)
  have hoL : (f.flipRank.offset? (-1) (pawnStepDr c.flip) == some t.flipRank) =
      (f.offset? (-1) (pawnStepDr c) == some t) := by
    rw [pawnStepDr_flip, Sq.offset?_flipRank, optSq_map_flipRank_beq_some]
  have hoR : (f.flipRank.offset? 1 (pawnStepDr c.flip) == some t.flipRank) =
      (f.offset? 1 (pawnStepDr c) == some t) := by
    rw [pawnStepDr_flip, Sq.offset?_flipRank, optSq_map_flipRank_beq_some]
  have hgetF : (b.mirror.get f.flipRank == some ⟨c.flip, .pawn⟩) =
      (b.get f == some ⟨c, .pawn⟩) := by
    rw [Board.get_mirror, Sq.flipRank_invol]
    exact optPiece_map_flip_beq_some (b.get f) ⟨c, .pawn⟩
  have hgetT : (b.mirror.get t.flipRank == none) = (b.get t == none) := by
    rw [Board.get_mirror, Sq.flipRank_invol]
    exact optPiece_map_flip_beq_none (b.get t)
  have hcapSq : (⟨t.flipRank.file, f.flipRank.rank⟩ : Sq) = (⟨t.file, f.rank⟩ : Sq).flipRank := rfl
  have hgetC : (b.mirror.get ⟨t.flipRank.file, f.flipRank.rank⟩ == some ⟨c.flip.flip, .pawn⟩) =
      (b.get ⟨t.file, f.rank⟩ == some ⟨c.flip, .pawn⟩) := by
    rw [hcapSq, Board.get_mirror, Sq.flipRank_invol]
    exact optPiece_map_flip_beq_some (b.get ⟨t.file, f.rank⟩) ⟨c.flip, .pawn⟩
  rw [hr1, hr2, hoL, hoR, hgetF, hgetT, hgetC]

theorem isEpCaptureLegal_mirror (b : Board) (c : Color) (f t : Sq) :
    isEpCaptureLegal b.mirror c.flip f.flipRank t.flipRank = isEpCaptureLegal b c f t := by
  unfold isEpCaptureLegal
  have hm : RichMove.enPassant f.flipRank t.flipRank = (RichMove.enPassant f t).mirror := rfl
  rw [isEpPseudoLegal_mirror, hm, applyBoard_mirror, inCheck_mirror]

/-- Check if a pawn at `epSq + (df, pawnAttackDr capturer)` has a legal EP capture to `epSq`. -/
def checkEpFrom (b : Board) (capturer : Color) (epSq : Sq) (df : Int) : Bool :=
  match epSq.offset? df (pawnAttackDr capturer) with
  | none => false
  | some fromSq => isEpCaptureLegal b capturer fromSq epSq

/-- True iff `capturer` has at least one legal en passant capture onto `epSq` on board `b`. -/
def hasLegalEpCapture (b : Board) (capturer : Color) (epSq : Sq) : Bool :=
  checkEpFrom b capturer epSq (-1) || checkEpFrom b capturer epSq 1

/-- Canonical FIDE effective en passant square: `some epSq` iff a legal EP capture exists. -/
def effectiveEp? (b : Board) (capturer : Color) (epSq : Sq) : Option Sq :=
  if hasLegalEpCapture b capturer epSq then some epSq else none

theorem checkEpFrom_mirror (b : Board) (capturer : Color) (epSq : Sq) (df : Int) :
    checkEpFrom b.mirror capturer.flip epSq.flipRank df = checkEpFrom b capturer epSq df := by
  unfold checkEpFrom
  rw [pawnAttackDr_flip, Sq.offset?_flipRank]
  cases epSq.offset? df (pawnAttackDr capturer) with
  | none => rfl
  | some fromSq =>
    simp only [Option.map_some]
    exact isEpCaptureLegal_mirror b capturer fromSq epSq

theorem hasLegalEpCapture_mirror (b : Board) (capturer : Color) (epSq : Sq) :
    hasLegalEpCapture b.mirror capturer.flip epSq.flipRank = hasLegalEpCapture b capturer epSq := by
  unfold hasLegalEpCapture
  rw [checkEpFrom_mirror, checkEpFrom_mirror]

theorem effectiveEp?_mirror (b : Board) (capturer : Color) (epSq : Sq) :
    effectiveEp? b.mirror capturer.flip epSq.flipRank =
      (effectiveEp? b capturer epSq).map Sq.flipRank := by
  unfold effectiveEp?
  rw [hasLegalEpCapture_mirror]
  cases hasLegalEpCapture b capturer epSq <;> rfl

/-- Exact characterization of `hasLegalEpCapture`: true iff some pawn legally captures EP onto `epSq`. -/
theorem hasLegalEpCapture_eq_true_iff (b : Board) (capturer : Color) (epSq : Sq) :
    hasLegalEpCapture b capturer epSq = true ↔
      ∃ fromSq, isEpCaptureLegal b capturer fromSq epSq = true := by
  unfold hasLegalEpCapture checkEpFrom
  constructor
  · intro h
    rcases Bool.or_eq_true .. |>.mp h with hL | hR
    · cases ho : epSq.offset? (-1) (pawnAttackDr capturer) with
      | none => rw [ho] at hL; cases hL
      | some f => rw [ho] at hL; exact ⟨f, hL⟩
    · cases ho : epSq.offset? 1 (pawnAttackDr capturer) with
      | none => rw [ho] at hR; cases hR
      | some f => rw [ho] at hR; exact ⟨f, hR⟩
  · rintro ⟨fromSq, hleg⟩
    have hps : isEpPseudoLegal b capturer fromSq epSq = true :=
      (Bool.and_eq_true .. |>.mp hleg).1
    unfold isEpPseudoLegal at hps
    have h1 := (Bool.and_eq_true .. |>.mp hps).1
    have h2 := (Bool.and_eq_true .. |>.mp h1).1
    have h3 := (Bool.and_eq_true .. |>.mp h2).1
    have hoff := (Bool.and_eq_true .. |>.mp h3).2
    rw [Bool.or_eq_true]
    rcases Bool.or_eq_true .. |>.mp hoff with hL | hR
    · right
      have hrev := Sq.offset?_rev (beq_iff_eq.mp hL)
      have hneg1 : -(-1 : Int) = (1 : Int) := rfl
      rw [hneg1, ← pawnAttackDr_eq_neg_pawnStepDr] at hrev
      rw [hrev]
      exact hleg
    · left
      have hrev := Sq.offset?_rev (beq_iff_eq.mp hR)
      rw [← pawnAttackDr_eq_neg_pawnStepDr] at hrev
      rw [hrev]
      exact hleg

/-- Discard a supplied EP target without a legal capture. Prior play is not reconstructed. -/
def canonicalizeEp (p : FidePos) : FidePos :=
  match p.ep with
  | none => p
  | some s => { p with ep := effectiveEp? p.placement p.turn s }

/-- Unchecked transition. Use after isLegalMove on a valid position. -/
def applyMove (p : FidePos) (m : RichMove) : FidePos :=
  let b' := applyBoard p.placement p.turn m
  let nextTurn := p.turn.flip
  let cr' := Rights.inter p.rights m.keepMask
  let ep' := match m with
    | .normal _ _ _ _ => none
    | .doublePawn f _ => effectiveEp? b' nextTurn (doublePushEpSq p.turn f)
    | .enPassant _ _  => none
    | .castle _ _     => none
    | .promo _ _ _ _  => none
  ⟨b', nextTurn, cr', ep'⟩

theorem applyMove_mirror (p : FidePos) (m : RichMove) :
    applyMove (tau p) m.mirror = tau (applyMove p m) := by
  unfold applyMove tau FullState.mirror
  dsimp only
  rw [applyBoard_mirror, RichMove.keepMask_mirror, RichMove.rights_mirror_inter]
  cases m with
  | normal _ _ _ _ => rfl
  | doublePawn f t =>
    dsimp only [RichMove.mirror]
    rw [doublePushEpSq_flip, effectiveEp?_mirror]
  | enPassant _ _ => rfl
  | castle _ _ => rfl
  | promo _ _ _ _ => rfl

/-!
## 4. Exact FIDE Move Geometry, `isPseudoLegal`, `isLegalMove`, and `LegalStep`
-/

private theorem color_beq_iff {a b : Color} : (a == b) = true ↔ a = b := by
  cases a <;> cases b <;> decide

private theorem color_beq_refl (c : Color) : (c == c) = true := by
  cases c <;> rfl

/-- Target-square occupancy check (`none` for quiet moves, enemy piece for captures). -/
def targetOk (b : Board) (c : Color) (toSq : Sq) (isCapture : Bool) : Bool :=
  match isCapture with
  | false => b.get toSq == none
  | true =>
    match b.get toSq with
    | none => false
    | some q => q.color == c.flip

theorem targetOk_mirror (b : Board) (c : Color) (toSq : Sq) (cap : Bool) :
    targetOk b.mirror c.flip toSq.flipRank cap = targetOk b c toSq cap := by
  cases cap with
  | false =>
    unfold targetOk
    rw [Board.get_mirror, Sq.flipRank_invol]
    exact optPiece_map_flip_beq_none (b.get toSq)
  | true =>
    unfold targetOk
    rw [Board.get_mirror, Sq.flipRank_invol]
    cases b.get toSq with
    | none => rfl
    | some q =>
      cases q with | mk qc _ => cases c <;> cases qc <;> rfl

/-- Knight L-jump reachability (`f → t`). -/
def knightStep (f t : Sq) : Bool :=
  (f.offset? (-2) (-1) == some t || f.offset? (-2) 1 == some t) ||
  (f.offset? (-1) (-2) == some t || f.offset? (-1) 2 == some t) ||
  (f.offset? 1 (-2) == some t    || f.offset? 1 2 == some t) ||
  (f.offset? 2 (-1) == some t    || f.offset? 2 1 == some t)

/-- King 1-square reachability (`f → t`). -/
def kingStep (f t : Sq) : Bool :=
  (f.offset? (-1) (-1) == some t || f.offset? (-1) 1 == some t) ||
  (f.offset? 0 (-1) == some t    || f.offset? 0 1 == some t) ||
  (f.offset? 1 (-1) == some t    || f.offset? 1 1 == some t) ||
  (f.offset? (-1) 0 == some t    || f.offset? 1 0 == some t)

private theorem offset_beq_mirror (f t : Sq) (df dr : Int) :
    (f.flipRank.offset? df (-dr) == some t.flipRank) = (f.offset? df dr == some t) := by
  rw [Sq.offset?_flipRank, optSq_map_flipRank_beq_some]

private theorem offset_pair_mirror (f t : Sq) (df dr : Int) :
    (f.flipRank.offset? df (-dr) == some t.flipRank || f.flipRank.offset? df dr == some t.flipRank) =
    (f.offset? df (-dr) == some t || f.offset? df dr == some t) := by
  have h1 := offset_beq_mirror f t df dr
  have h2 := offset_beq_mirror f t df (-dr)
  rw [Int.neg_neg] at h2
  rw [h1, h2, Bool.or_comm]

theorem knightStep_mirror (f t : Sq) : knightStep f.flipRank t.flipRank = knightStep f t := by
  unfold knightStep
  rw [offset_pair_mirror f t (-2) 1,
      offset_pair_mirror f t (-1) 2,
      offset_pair_mirror f t 1 2,
      offset_pair_mirror f t 2 1]

theorem kingStep_mirror (f t : Sq) : kingStep f.flipRank t.flipRank = kingStep f t := by
  unfold kingStep
  have hL := offset_beq_mirror f t (-1) 0
  have hR := offset_beq_mirror f t 1 0
  rw [Int.neg_zero] at hL hR
  rw [offset_pair_mirror f t (-1) 1,
      offset_pair_mirror f t 0 1,
      offset_pair_mirror f t 1 1,
      hL, hR]

/-- Structural bounded-fuel ray reachability: true iff `target` is reached from `cur`
    in `1 ≤ k ≤ fuel` steps along `(df, dr)` with all strictly intermediate squares empty. -/
def rayReachesAux : Nat → Board → Sq → Sq → Int → Int → Bool
  | 0, _, _, _, _, _ => false
  | fuel + 1, b, cur, target, df, dr =>
    match cur.offset? df dr with
    | none => false
    | some nxt =>
      if nxt == target then true
      else
        match b.get nxt with
        | none => rayReachesAux fuel b nxt target df dr
        | some _ => false

def rayReaches (b : Board) (f t : Sq) (df dr : Int) : Bool :=
  rayReachesAux 7 b f t df dr

def orthoReaches (b : Board) (f t : Sq) : Bool :=
  (rayReaches b f t 0 (-1) || rayReaches b f t 0 1) ||
  (rayReaches b f t (-1) 0 || rayReaches b f t 1 0)

def diagReaches (b : Board) (f t : Sq) : Bool :=
  (rayReaches b f t (-1) (-1) || rayReaches b f t (-1) 1) ||
  (rayReaches b f t 1 (-1)    || rayReaches b f t 1 1)

theorem rayReachesAux_mirror (fuel : Nat) (b : Board) (cur target : Sq) (df dr : Int) :
    rayReachesAux fuel b.mirror cur.flipRank target.flipRank df (-dr) =
    rayReachesAux fuel b cur target df dr := by
  induction fuel generalizing cur with
  | zero => rfl
  | succ n ih =>
    unfold rayReachesAux
    rw [Sq.offset?_flipRank]
    cases cur.offset? df dr with
    | none => rfl
    | some nxt =>
      simp only [Option.map_some, RichMove.sq_flipRank_beq]
      cases nxt == target with
      | true => rfl
      | false =>
        simp only [Board.get_mirror, Sq.flipRank_invol]
        cases b.get nxt with
        | none => exact ih nxt
        | some _ => rfl

theorem rayReaches_mirror (b : Board) (f t : Sq) (df dr : Int) :
    rayReaches b.mirror f.flipRank t.flipRank df (-dr) = rayReaches b f t df dr :=
  rayReachesAux_mirror 7 b f t df dr

private theorem rayReaches_pair_mirror (b : Board) (f t : Sq) (df dr : Int) :
    (rayReaches b.mirror f.flipRank t.flipRank df (-dr) ||
     rayReaches b.mirror f.flipRank t.flipRank df dr) =
    (rayReaches b f t df (-dr) || rayReaches b f t df dr) := by
  have h1 := rayReaches_mirror b f t df dr
  have h2 := rayReaches_mirror b f t df (-dr)
  rw [Int.neg_neg] at h2
  rw [h1, h2, Bool.or_comm]

theorem orthoReaches_mirror (b : Board) (f t : Sq) :
    orthoReaches b.mirror f.flipRank t.flipRank = orthoReaches b f t := by
  unfold orthoReaches
  have hL := rayReaches_mirror b f t (-1) 0
  have hR := rayReaches_mirror b f t 1 0
  rw [Int.neg_zero] at hL hR
  rw [rayReaches_pair_mirror b f t 0 1, hL, hR]

theorem diagReaches_mirror (b : Board) (f t : Sq) :
    diagReaches b.mirror f.flipRank t.flipRank = diagReaches b f t := by
  unfold diagReaches
  rw [rayReaches_pair_mirror b f t (-1) 1, rayReaches_pair_mirror b f t 1 1]

/-- Exact FIDE castling pseudo-legality (checks rights bit, king & rook home squares,
    empty intervening squares including `b1`/`b8` for O-O-O, not currently in check,
    and transit/destination squares not attacked). -/
def castlePseudoLegal (b : Board) (c : Color) (cr : Rights) (color : Color) (side : CastleSide) : Bool :=
  (color == c) &&
  match color, side with
  | .white, .kingside =>
    cr.wk &&
    (b.get Sq.e1 == some .wk) && (b.get Sq.h1 == some .wr) &&
    (b.get Sq.f1 == none) && (b.get Sq.g1 == none) &&
    !inCheck b .white &&
    !sqAttackedBy b Sq.f1 .black && !sqAttackedBy b Sq.g1 .black
  | .white, .queenside =>
    cr.wq &&
    (b.get Sq.e1 == some .wk) && (b.get Sq.a1 == some .wr) &&
    (b.get Sq.d1 == none) && (b.get Sq.c1 == none) && (b.get Sq.b1 == none) &&
    !inCheck b .white &&
    !sqAttackedBy b Sq.d1 .black && !sqAttackedBy b Sq.c1 .black
  | .black, .kingside =>
    cr.bk &&
    (b.get Sq.e8 == some .bk) && (b.get Sq.h8 == some .br) &&
    (b.get Sq.f8 == none) && (b.get Sq.g8 == none) &&
    !inCheck b .black &&
    !sqAttackedBy b Sq.f8 .white && !sqAttackedBy b Sq.g8 .white
  | .black, .queenside =>
    cr.bq &&
    (b.get Sq.e8 == some .bk) && (b.get Sq.a8 == some .br) &&
    (b.get Sq.d8 == none) && (b.get Sq.c8 == none) && (b.get Sq.b8 == none) &&
    !inCheck b .black &&
    !sqAttackedBy b Sq.d8 .white && !sqAttackedBy b Sq.c8 .white

theorem castlePseudoLegal_mirror (b : Board) (c : Color) (cr : Rights)
    (color : Color) (side : CastleSide) :
    castlePseudoLegal b.mirror c.flip cr.mirror color.flip side =
    castlePseudoLegal b c cr color side := by
  have hce : (color.flip == c.flip) = (color == c) := by
    cases color <;> cases c <;> rfl
  unfold castlePseudoLegal
  rw [hce]
  cases color <;> cases side <;> dsimp only [Color.flip, Rights.mirror]
  · -- white kingside
    have he := optPiece_map_flip_beq_some (b.get Sq.e1) .wk
    have hh := optPiece_map_flip_beq_some (b.get Sq.h1) .wr
    have hf := optPiece_map_flip_beq_none (b.get Sq.f1)
    have hg := optPiece_map_flip_beq_none (b.get Sq.g1)
    have hic := inCheck_mirror b .white
    have haf := sqAttackedBy_mirror b Sq.f1 .black
    have hag := sqAttackedBy_mirror b Sq.g1 .black
    simp only [Board.get_mirror, Sq.flipRank, Rank.flip, Color.flip, Piece.flip] at he hh hf hg hic haf hag ⊢
    rw [he, hh, hf, hg, hic, haf, hag]
  · -- white queenside
    have he := optPiece_map_flip_beq_some (b.get Sq.e1) .wk
    have ha := optPiece_map_flip_beq_some (b.get Sq.a1) .wr
    have hd := optPiece_map_flip_beq_none (b.get Sq.d1)
    have hc := optPiece_map_flip_beq_none (b.get Sq.c1)
    have hb := optPiece_map_flip_beq_none (b.get Sq.b1)
    have hic := inCheck_mirror b .white
    have had := sqAttackedBy_mirror b Sq.d1 .black
    have hac := sqAttackedBy_mirror b Sq.c1 .black
    simp only [Board.get_mirror, Sq.flipRank, Rank.flip, Color.flip, Piece.flip] at he ha hd hc hb hic had hac ⊢
    rw [he, ha, hd, hc, hb, hic, had, hac]
  · -- black kingside
    have he := optPiece_map_flip_beq_some (b.get Sq.e8) .bk
    have hh := optPiece_map_flip_beq_some (b.get Sq.h8) .br
    have hf := optPiece_map_flip_beq_none (b.get Sq.f8)
    have hg := optPiece_map_flip_beq_none (b.get Sq.g8)
    have hic := inCheck_mirror b .black
    have haf := sqAttackedBy_mirror b Sq.f8 .white
    have hag := sqAttackedBy_mirror b Sq.g8 .white
    simp only [Board.get_mirror, Sq.flipRank, Rank.flip, Color.flip, Piece.flip] at he hh hf hg hic haf hag ⊢
    rw [he, hh, hf, hg, hic, haf, hag]
  · -- black queenside
    have he := optPiece_map_flip_beq_some (b.get Sq.e8) .bk
    have ha := optPiece_map_flip_beq_some (b.get Sq.a8) .br
    have hd := optPiece_map_flip_beq_none (b.get Sq.d8)
    have hc := optPiece_map_flip_beq_none (b.get Sq.c8)
    have hb := optPiece_map_flip_beq_none (b.get Sq.b8)
    have hic := inCheck_mirror b .black
    have had := sqAttackedBy_mirror b Sq.d8 .white
    have hac := sqAttackedBy_mirror b Sq.c8 .white
    simp only [Board.get_mirror, Sq.flipRank, Rank.flip, Color.flip, Piece.flip] at he ha hd hc hb hic had hac ⊢
    rw [he, ha, hd, hc, hb, hic, had, hac]

/-- Pawn non-promotion step geometry (`df = 0` for quiet push, `df = ±1` for capture). -/
def pawnMoveGeom (c : Color) (f t : Sq) (isCapture : Bool) : Bool :=
  match isCapture with
  | false => f.offset? 0 (pawnStepDr c) == some t
  | true  => (f.offset? (-1) (pawnStepDr c) == some t) || (f.offset? 1 (pawnStepDr c) == some t)

theorem pawnMoveGeom_mirror (c : Color) (f t : Sq) (cap : Bool) :
    pawnMoveGeom c.flip f.flipRank t.flipRank cap = pawnMoveGeom c f t cap := by
  cases cap with
  | false =>
    unfold pawnMoveGeom; dsimp only
    rw [pawnStepDr_flip, offset_beq_mirror]
  | true =>
    unfold pawnMoveGeom; dsimp only
    rw [pawnStepDr_flip, offset_beq_mirror, offset_beq_mirror]

/-- Exact FIDE pseudo-legality predicate for all `RichMove` variants. -/
def isPseudoLegal (b : Board) (c : Color) (cr : Rights) (ep : Option Sq) : RichMove → Bool
  | .normal f t k cap =>
    (b.get f == some ⟨c, k⟩) &&
    targetOk b c t cap &&
    match k with
    | .pawn   => !(t.rank == pawnPromoRank c) && pawnMoveGeom c f t cap
    | .knight => knightStep f t
    | .bishop => diagReaches b f t
    | .rook   => orthoReaches b f t
    | .queen  => orthoReaches b f t || diagReaches b f t
    | .king   => kingStep f t
  | .doublePawn f t =>
    (b.get f == some ⟨c, .pawn⟩) &&
    (f.rank == pawnStartRank c) &&
    match f.offset? 0 (pawnStepDr c) with
    | none => false
    | some mid =>
      (b.get mid == none) &&
      (mid.offset? 0 (pawnStepDr c) == some t) &&
      (b.get t == none)
  | .enPassant f t =>
    (ep == some t) && isEpPseudoLegal b c f t
  | .castle color side =>
    castlePseudoLegal b c cr color side
  | .promo f t _ cap =>
    (b.get f == some ⟨c, .pawn⟩) &&
    (t.rank == pawnPromoRank c) &&
    targetOk b c t cap &&
    pawnMoveGeom c f t cap

theorem isPseudoLegal_mirror (b : Board) (c : Color) (cr : Rights) (ep : Option Sq) (m : RichMove) :
    isPseudoLegal b.mirror c.flip cr.mirror (ep.map Sq.flipRank) m.mirror =
    isPseudoLegal b c cr ep m := by
  cases m with
  | normal f t k cap =>
    unfold isPseudoLegal RichMove.mirror; dsimp only
    have hget : (b.mirror.get f.flipRank == some ⟨c.flip, k⟩) = (b.get f == some ⟨c, k⟩) := by
      rw [Board.get_mirror, Sq.flipRank_invol]
      exact optPiece_map_flip_beq_some (b.get f) ⟨c, k⟩
    rw [hget, targetOk_mirror]
    cases k with
    | pawn =>
      dsimp only
      have hr : (t.flipRank.rank == pawnPromoRank c.flip) = (t.rank == pawnPromoRank c) := by
        rw [← pawnPromoRank_flip]; exact rank_flip_beq t.rank (pawnPromoRank c)
      rw [hr, pawnMoveGeom_mirror]
    | knight => dsimp only; rw [knightStep_mirror]
    | bishop => dsimp only; rw [diagReaches_mirror]
    | rook   => dsimp only; rw [orthoReaches_mirror]
    | queen  => dsimp only; rw [orthoReaches_mirror, diagReaches_mirror]
    | king   => dsimp only; rw [kingStep_mirror]
  | doublePawn f t =>
    unfold isPseudoLegal RichMove.mirror; dsimp only
    have hget : (b.mirror.get f.flipRank == some ⟨c.flip, .pawn⟩) = (b.get f == some ⟨c, .pawn⟩) := by
      rw [Board.get_mirror, Sq.flipRank_invol]
      exact optPiece_map_flip_beq_some (b.get f) ⟨c, .pawn⟩
    have hr : (f.flipRank.rank == pawnStartRank c.flip) = (f.rank == pawnStartRank c) := by
      rw [← pawnStartRank_flip]; exact rank_flip_beq f.rank (pawnStartRank c)
    rw [hget, hr, pawnStepDr_flip, Sq.offset?_flipRank]
    cases f.offset? 0 (pawnStepDr c) with
    | none => rfl
    | some mid =>
      simp only [Option.map_some, Board.get_mirror, Sq.flipRank_invol]
      rw [optPiece_map_flip_beq_none, optPiece_map_flip_beq_none, offset_beq_mirror]
  | enPassant f t =>
    unfold isPseudoLegal RichMove.mirror; dsimp only
    rw [optSq_map_flipRank_beq_some, isEpPseudoLegal_mirror]
  | castle color side =>
    unfold isPseudoLegal RichMove.mirror; dsimp only
    exact castlePseudoLegal_mirror b c cr color side
  | promo f t pk cap =>
    unfold isPseudoLegal RichMove.mirror; dsimp only
    have hget : (b.mirror.get f.flipRank == some ⟨c.flip, .pawn⟩) = (b.get f == some ⟨c, .pawn⟩) := by
      rw [Board.get_mirror, Sq.flipRank_invol]
      exact optPiece_map_flip_beq_some (b.get f) ⟨c, .pawn⟩
    have hr : (t.flipRank.rank == pawnPromoRank c.flip) = (t.rank == pawnPromoRank c) := by
      rw [← pawnPromoRank_flip]; exact rank_flip_beq t.rank (pawnPromoRank c)
    rw [hget, hr, targetOk_mirror, pawnMoveGeom_mirror]

/-- Exact FIDE legality predicate for a move `m` in position `p`:
    pseudo-legal AND leaves the mover's king not in check. -/
def isLegalMove (p : FidePos) (m : RichMove) : Bool :=
  isPseudoLegal p.placement p.turn p.rights p.ep m &&
  !inCheck (applyBoard p.placement p.turn m) p.turn

theorem isLegalMove_mirror (p : FidePos) (m : RichMove) :
    isLegalMove (tau p) m.mirror = isLegalMove p m := by
  unfold isLegalMove tau FullState.mirror
  dsimp only
  rw [isPseudoLegal_mirror, applyBoard_mirror, inCheck_mirror]

/-- Labeled concrete 8×8 FIDE legal transition (`p --(m)--> q`). -/
def LegalMoveStep (p : FidePos) (m : RichMove) (q : FidePos) : Prop :=
  isLegalMove p m = true ∧ q = applyMove p m

/-- Unlabeled concrete 8×8 FIDE legal transition (`p --> q`). -/
def LegalStep (p q : FidePos) : Prop :=
  ∃ m : RichMove, LegalMoveStep p m q

/-- Concrete 8×8 FIDE reset transition (`p --(reset)--> q`, pawn move or capture). -/
def ResetStep (p q : FidePos) : Prop :=
  ∃ m : RichMove, LegalMoveStep p m q ∧ isResetMove p m = true

theorem tau_legalMoveStep {p q : FidePos} {m : RichMove}
    (h : LegalMoveStep p m q) : LegalMoveStep (tau p) m.mirror (tau q) :=
  ⟨by rw [isLegalMove_mirror]; exact h.1, by rw [h.2, applyMove_mirror]⟩

theorem tau_legalStep {p q : FidePos} (h : LegalStep p q) :
    LegalStep (tau p) (tau q) := by
  rcases h with ⟨m, hm⟩
  exact ⟨m.mirror, tau_legalMoveStep hm⟩

theorem tau_isReset {p q : FidePos} (h : ResetStep p q) :
    ResetStep (tau p) (tau q) := by
  rcases h with ⟨m, hm, hres⟩
  exact ⟨m.mirror, tau_legalMoveStep hm, by rw [isResetMove_mirror]; exact hres⟩

/-!
## 5. Fast FIDE Legal Move Generator (`legalMoves`), `isCheckmate`, `isStalemate`, `perft`
-/

/-- Emit single-step piece move (knight or king) at offset `(df, dr)` from `sq`. -/
def genStepMove (b : Board) (c : Color) (k : PieceKind) (sq : Sq) (df dr : Int) : List RichMove :=
  match sq.offset? df dr with
  | none => []
  | some t =>
    match b.get t with
    | none => [.normal sq t k false]
    | some q => if q.color == c.flip then [.normal sq t k true] else []

/-- Emit all slider moves from `orig` along ray `(df, dr)` starting from `cur`. -/
def genRayAux : Nat → Board → Color → PieceKind → Sq → Sq → Int → Int → List RichMove
  | 0, _, _, _, _, _, _, _ => []
  | fuel + 1, b, c, k, orig, cur, df, dr =>
    match cur.offset? df dr with
    | none => []
    | some nxt =>
      match b.get nxt with
      | none => .normal orig nxt k false :: genRayAux fuel b c k orig nxt df dr
      | some q => if q.color == c.flip then [.normal orig nxt k true] else []

def genRay (b : Board) (c : Color) (k : PieceKind) (sq : Sq) (df dr : Int) : List RichMove :=
  genRayAux 7 b c k sq sq df dr

def genOrthoMoves (b : Board) (c : Color) (k : PieceKind) (sq : Sq) : List RichMove :=
  genRay b c k sq 0 (-1) ++ genRay b c k sq 0 1 ++
  genRay b c k sq (-1) 0 ++ genRay b c k sq 1 0

def genDiagMoves (b : Board) (c : Color) (k : PieceKind) (sq : Sq) : List RichMove :=
  genRay b c k sq (-1) (-1) ++ genRay b c k sq (-1) 1 ++
  genRay b c k sq 1 (-1)    ++ genRay b c k sq 1 1

def genKnightMoves (b : Board) (c : Color) (sq : Sq) : List RichMove :=
  genStepMove b c .knight sq (-2) (-1) ++ genStepMove b c .knight sq (-2) 1 ++
  genStepMove b c .knight sq (-1) (-2) ++ genStepMove b c .knight sq (-1) 2 ++
  genStepMove b c .knight sq 1 (-2)    ++ genStepMove b c .knight sq 1 2 ++
  genStepMove b c .knight sq 2 (-1)    ++ genStepMove b c .knight sq 2 1

def genKingMoves (b : Board) (c : Color) (sq : Sq) : List RichMove :=
  genStepMove b c .king sq (-1) (-1) ++ genStepMove b c .king sq (-1) 1 ++
  genStepMove b c .king sq 0 (-1)    ++ genStepMove b c .king sq 0 1 ++
  genStepMove b c .king sq 1 (-1)    ++ genStepMove b c .king sq 1 1 ++
  genStepMove b c .king sq (-1) 0    ++ genStepMove b c .king sq 1 0

def genPawnPush1 (b : Board) (c : Color) (sq : Sq) : List RichMove :=
  match sq.offset? 0 (pawnStepDr c) with
  | none => []
  | some t =>
    if b.get t == none then
      if t.rank == pawnPromoRank c then
        PromoKind.all.map (fun pk => .promo sq t pk false)
      else
        [.normal sq t .pawn false]
    else []

def genPawnDoublePush (b : Board) (c : Color) (sq : Sq) : List RichMove :=
  if sq.rank == pawnStartRank c then
    match sq.offset? 0 (pawnStepDr c) with
    | none => []
    | some mid =>
      if b.get mid == none then
        match mid.offset? 0 (pawnStepDr c) with
        | none => []
        | some t =>
          if b.get t == none then [.doublePawn sq t] else []
      else []
  else []

def genPawnDiagCapture (b : Board) (c : Color) (sq : Sq) (df : Int) : List RichMove :=
  match sq.offset? df (pawnStepDr c) with
  | none => []
  | some t =>
    if targetOk b c t true then
      if t.rank == pawnPromoRank c then
        PromoKind.all.map (fun pk => .promo sq t pk true)
      else
        [.normal sq t .pawn true]
    else []

def genPawnEpDir (b : Board) (c : Color) (ep : Option Sq) (sq : Sq) (df : Int) : List RichMove :=
  match sq.offset? df (pawnStepDr c) with
  | none => []
  | some t =>
    if (ep == some t) && isEpPseudoLegal b c sq t then [.enPassant sq t] else []

def genPawnMoves (b : Board) (c : Color) (ep : Option Sq) (sq : Sq) : List RichMove :=
  genPawnPush1 b c sq ++
  genPawnDoublePush b c sq ++
  genPawnDiagCapture b c sq (-1) ++ genPawnDiagCapture b c sq 1 ++
  genPawnEpDir b c ep sq (-1) ++ genPawnEpDir b c ep sq 1

def genPieceMoves (b : Board) (c : Color) (ep : Option Sq) (sq : Sq) : List RichMove :=
  match b.get sq with
  | none => []
  | some pc =>
    if pc.color == c then
      match pc.kind with
      | .pawn   => genPawnMoves b c ep sq
      | .knight => genKnightMoves b c sq
      | .bishop => genDiagMoves b c .bishop sq
      | .rook   => genOrthoMoves b c .rook sq
      | .queen  => genOrthoMoves b c .queen sq ++ genDiagMoves b c .queen sq
      | .king   => genKingMoves b c sq
    else []

def genCastleMoves (b : Board) (c : Color) (cr : Rights) : List RichMove :=
  (if castlePseudoLegal b c cr c .kingside then [.castle c .kingside] else []) ++
  (if castlePseudoLegal b c cr c .queenside then [.castle c .queenside] else [])

/-- All pseudo-legal moves in position `p`. -/
def pseudoLegalMoves (p : FidePos) : List RichMove :=
  Sq.all.flatMap (fun sq => genPieceMoves p.placement p.turn p.ep sq) ++
  genCastleMoves p.placement p.turn p.rights

/-- Exact FIDE legal move generator for position `p`. -/
def legalMoves (p : FidePos) : List RichMove :=
  (pseudoLegalMoves p).filter (fun m => !inCheck (applyBoard p.placement p.turn m) p.turn)

/-- True iff `p` is checkmate (side to move is in check and has no legal moves). -/
def isCheckmate (p : FidePos) : Bool :=
  inCheck p.placement p.turn && (legalMoves p).isEmpty

/-- True iff `p` is stalemate (side to move is not in check and has no legal moves). -/
def isStalemate (p : FidePos) : Bool :=
  !inCheck p.placement p.turn && (legalMoves p).isEmpty

/-- Exact Perft leaf-node counter at depth `d` from `p`. -/
def perft : Nat → FidePos → Nat
  | 0, _ => 1
  | 1, p => (legalMoves p).length
  | n + 1, p => (legalMoves p).foldl (fun acc m => acc + perft n (applyMove p m)) 0

/-!
## 6. Exact Soundness, Completeness, and `Nodup` of `legalMoves`
-/

private theorem mem_genStepMove_iff (b : Board) (c : Color) (k : PieceKind)
    (sq : Sq) (df dr : Int) (m : RichMove) :
    m ∈ genStepMove b c k sq df dr ↔
      ∃ t cap, m = .normal sq t k cap ∧ sq.offset? df dr = some t ∧ targetOk b c t cap = true := by
  unfold genStepMove
  cases ho : sq.offset? df dr with
  | none =>
    dsimp only
    simp only [List.not_mem_nil, false_iff]
    rintro ⟨t, cap, _, h, _⟩; cases h
  | some t₀ =>
    dsimp only
    cases hg : b.get t₀ with
    | none =>
      dsimp only
      simp only [List.mem_singleton]
      constructor
      · intro hm
        exact ⟨t₀, false, hm, rfl, by unfold targetOk; rw [hg]; rfl⟩
      · rintro ⟨t, cap, rfl, ht, htok⟩
        cases ht
        cases cap with
        | false => rfl
        | true => unfold targetOk at htok; rw [hg] at htok; cases htok
    | some q =>
      dsimp only
      cases hq : q.color == c.flip with
      | true =>
        simp only [↓reduceIte, List.mem_singleton]
        constructor
        · intro hm
          exact ⟨t₀, true, hm, rfl, by unfold targetOk; rw [hg]; exact hq⟩
        · rintro ⟨t, cap, rfl, ht, htok⟩
          cases ht
          cases cap with
          | false => unfold targetOk at htok; rw [hg] at htok; cases htok
          | true => rfl
      | false =>
        simp only [Bool.false_eq_true, ↓reduceIte, List.not_mem_nil, false_iff]
        rintro ⟨t, cap, _, ht, htok⟩
        cases ht
        cases cap with
        | false => unfold targetOk at htok; rw [hg] at htok; cases htok
        | true => unfold targetOk at htok; rw [hg] at htok; dsimp only at htok; rw [hq] at htok; cases htok

private theorem mem_genRayAux_iff (fuel : Nat) (b : Board) (c : Color) (k : PieceKind)
    (orig cur : Sq) (df dr : Int) (m : RichMove) :
    m ∈ genRayAux fuel b c k orig cur df dr ↔
      ∃ t cap, m = .normal orig t k cap ∧
        rayReachesAux fuel b cur t df dr = true ∧
        targetOk b c t cap = true := by
  induction fuel generalizing cur with
  | zero =>
    simp only [genRayAux, rayReachesAux, List.not_mem_nil, Bool.false_eq_true, false_and,
      exists_false, and_false]
  | succ n ih =>
    unfold genRayAux
    cases ho : cur.offset? df dr with
    | none =>
      dsimp only
      simp only [List.not_mem_nil, false_iff]
      rintro ⟨t, cap, _, hr, _⟩
      unfold rayReachesAux at hr; rw [ho] at hr; cases hr
    | some nxt =>
      dsimp only
      cases hg : b.get nxt with
      | none =>
        dsimp only
        simp only [List.mem_cons, ih nxt]
        constructor
        · rintro (rfl | ⟨t, cap, rfl, hr, htok⟩)
          · refine ⟨nxt, false, rfl, ?_, by unfold targetOk; rw [hg]; rfl⟩
            unfold rayReachesAux; rw [ho]; simp
          · refine ⟨t, cap, rfl, ?_, htok⟩
            unfold rayReachesAux; rw [ho]
            dsimp only
            cases hnt : nxt == t with
            | true => rfl
            | false => simp only [Bool.false_eq_true, ↓reduceIte]; rw [hg]; exact hr
        · rintro ⟨t, cap, rfl, hr, htok⟩
          unfold rayReachesAux at hr; rw [ho] at hr; dsimp only at hr
          by_cases hnt : nxt = t
          · subst hnt
            left
            cases cap with
            | false => rfl
            | true => unfold targetOk at htok; rw [hg] at htok; cases htok
          · right
            rw [beq_false_of_ne hnt] at hr; simp only [Bool.false_eq_true, ↓reduceIte] at hr; rw [hg] at hr
            exact ⟨t, cap, rfl, hr, htok⟩
      | some q =>
        dsimp only
        cases hq : q.color == c.flip with
        | true =>
          simp only [↓reduceIte, List.mem_singleton]
          constructor
          · intro hm
            refine ⟨nxt, true, hm, ?_, by unfold targetOk; rw [hg]; exact hq⟩
            unfold rayReachesAux; rw [ho]; simp
          · rintro ⟨t, cap, rfl, hr, htok⟩
            unfold rayReachesAux at hr; rw [ho] at hr; dsimp only at hr
            cases hnt : nxt == t with
            | false => rw [hnt] at hr; simp only [Bool.false_eq_true, ↓reduceIte] at hr; rw [hg] at hr; cases hr
            | true =>
              have heq : nxt = t := beq_iff_eq.mp hnt
              subst heq
              cases cap with
              | false => unfold targetOk at htok; rw [hg] at htok; cases htok
              | true => rfl
        | false =>
          simp only [Bool.false_eq_true, ↓reduceIte, List.not_mem_nil, false_iff]
          rintro ⟨t, cap, _, hr, htok⟩
          unfold rayReachesAux at hr; rw [ho] at hr; dsimp only at hr
          cases hnt : nxt == t with
          | false => rw [hnt] at hr; simp only [Bool.false_eq_true, ↓reduceIte] at hr; rw [hg] at hr; cases hr
          | true =>
            have heq : nxt = t := beq_iff_eq.mp hnt
            subst heq
            cases cap with
            | false => unfold targetOk at htok; rw [hg] at htok; cases htok
            | true => unfold targetOk at htok; rw [hg] at htok; dsimp only at htok; rw [hq] at htok; cases htok

private theorem mem_genOrthoMoves_iff (b : Board) (c : Color) (k : PieceKind) (sq : Sq) (m : RichMove) :
    m ∈ genOrthoMoves b c k sq ↔
      ∃ t cap, m = .normal sq t k cap ∧ orthoReaches b sq t = true ∧ targetOk b c t cap = true := by
  unfold genOrthoMoves genRay orthoReaches rayReaches
  simp only [List.mem_append, mem_genRayAux_iff, Bool.or_eq_true]
  constructor
  · rintro (((⟨t, cap, rfl, hr, htok⟩ | ⟨t, cap, rfl, hr, htok⟩) |
              ⟨t, cap, rfl, hr, htok⟩) | ⟨t, cap, rfl, hr, htok⟩)
    · exact ⟨t, cap, rfl, Or.inl (Or.inl hr), htok⟩
    · exact ⟨t, cap, rfl, Or.inl (Or.inr hr), htok⟩
    · exact ⟨t, cap, rfl, Or.inr (Or.inl hr), htok⟩
    · exact ⟨t, cap, rfl, Or.inr (Or.inr hr), htok⟩
  · rintro ⟨t, cap, rfl, (hr | hr) | (hr | hr), htok⟩
    · exact Or.inl (Or.inl (Or.inl ⟨t, cap, rfl, hr, htok⟩))
    · exact Or.inl (Or.inl (Or.inr ⟨t, cap, rfl, hr, htok⟩))
    · exact Or.inl (Or.inr ⟨t, cap, rfl, hr, htok⟩)
    · exact Or.inr ⟨t, cap, rfl, hr, htok⟩

private theorem mem_genDiagMoves_iff (b : Board) (c : Color) (k : PieceKind) (sq : Sq) (m : RichMove) :
    m ∈ genDiagMoves b c k sq ↔
      ∃ t cap, m = .normal sq t k cap ∧ diagReaches b sq t = true ∧ targetOk b c t cap = true := by
  unfold genDiagMoves genRay diagReaches rayReaches
  simp only [List.mem_append, mem_genRayAux_iff, Bool.or_eq_true]
  constructor
  · rintro (((⟨t, cap, rfl, hr, htok⟩ | ⟨t, cap, rfl, hr, htok⟩) |
              ⟨t, cap, rfl, hr, htok⟩) | ⟨t, cap, rfl, hr, htok⟩)
    · exact ⟨t, cap, rfl, Or.inl (Or.inl hr), htok⟩
    · exact ⟨t, cap, rfl, Or.inl (Or.inr hr), htok⟩
    · exact ⟨t, cap, rfl, Or.inr (Or.inl hr), htok⟩
    · exact ⟨t, cap, rfl, Or.inr (Or.inr hr), htok⟩
  · rintro ⟨t, cap, rfl, (hr | hr) | (hr | hr), htok⟩
    · exact Or.inl (Or.inl (Or.inl ⟨t, cap, rfl, hr, htok⟩))
    · exact Or.inl (Or.inl (Or.inr ⟨t, cap, rfl, hr, htok⟩))
    · exact Or.inl (Or.inr ⟨t, cap, rfl, hr, htok⟩)
    · exact Or.inr ⟨t, cap, rfl, hr, htok⟩

private theorem mem_genKnightMoves_iff (b : Board) (c : Color) (sq : Sq) (m : RichMove) :
    m ∈ genKnightMoves b c sq ↔
      ∃ t cap, m = .normal sq t .knight cap ∧ knightStep sq t = true ∧ targetOk b c t cap = true := by
  unfold genKnightMoves knightStep
  simp only [List.mem_append, mem_genStepMove_iff, Bool.or_eq_true, beq_iff_eq]
  constructor
  · intro h
    rcases h with ((((((⟨t, cap, rfl, ho, htok⟩ | ⟨t, cap, rfl, ho, htok⟩) |
                       ⟨t, cap, rfl, ho, htok⟩) | ⟨t, cap, rfl, ho, htok⟩) |
                       ⟨t, cap, rfl, ho, htok⟩) | ⟨t, cap, rfl, ho, htok⟩) |
                       ⟨t, cap, rfl, ho, htok⟩) | ⟨t, cap, rfl, ho, htok⟩
    · exact ⟨t, cap, rfl, Or.inl (Or.inl (Or.inl (Or.inl ho))), htok⟩
    · exact ⟨t, cap, rfl, Or.inl (Or.inl (Or.inl (Or.inr ho))), htok⟩
    · exact ⟨t, cap, rfl, Or.inl (Or.inl (Or.inr (Or.inl ho))), htok⟩
    · exact ⟨t, cap, rfl, Or.inl (Or.inl (Or.inr (Or.inr ho))), htok⟩
    · exact ⟨t, cap, rfl, Or.inl (Or.inr (Or.inl ho)), htok⟩
    · exact ⟨t, cap, rfl, Or.inl (Or.inr (Or.inr ho)), htok⟩
    · exact ⟨t, cap, rfl, Or.inr (Or.inl ho), htok⟩
    · exact ⟨t, cap, rfl, Or.inr (Or.inr ho), htok⟩
  · rintro ⟨t, cap, rfl, (((ho | ho) | (ho | ho)) | (ho | ho)) | (ho | ho), htok⟩
    · exact Or.inl (Or.inl (Or.inl (Or.inl (Or.inl (Or.inl (Or.inl ⟨t, cap, rfl, ho, htok⟩))))))
    · exact Or.inl (Or.inl (Or.inl (Or.inl (Or.inl (Or.inl (Or.inr ⟨t, cap, rfl, ho, htok⟩))))))
    · exact Or.inl (Or.inl (Or.inl (Or.inl (Or.inl (Or.inr ⟨t, cap, rfl, ho, htok⟩)))))
    · exact Or.inl (Or.inl (Or.inl (Or.inl (Or.inr ⟨t, cap, rfl, ho, htok⟩))))
    · exact Or.inl (Or.inl (Or.inl (Or.inr ⟨t, cap, rfl, ho, htok⟩)))
    · exact Or.inl (Or.inl (Or.inr ⟨t, cap, rfl, ho, htok⟩))
    · exact Or.inl (Or.inr ⟨t, cap, rfl, ho, htok⟩)
    · exact Or.inr ⟨t, cap, rfl, ho, htok⟩

private theorem mem_genKingMoves_iff (b : Board) (c : Color) (sq : Sq) (m : RichMove) :
    m ∈ genKingMoves b c sq ↔
      ∃ t cap, m = .normal sq t .king cap ∧ kingStep sq t = true ∧ targetOk b c t cap = true := by
  unfold genKingMoves kingStep
  simp only [List.mem_append, mem_genStepMove_iff, Bool.or_eq_true, beq_iff_eq]
  constructor
  · intro h
    rcases h with ((((((⟨t, cap, rfl, ho, htok⟩ | ⟨t, cap, rfl, ho, htok⟩) |
                       ⟨t, cap, rfl, ho, htok⟩) | ⟨t, cap, rfl, ho, htok⟩) |
                       ⟨t, cap, rfl, ho, htok⟩) | ⟨t, cap, rfl, ho, htok⟩) |
                       ⟨t, cap, rfl, ho, htok⟩) | ⟨t, cap, rfl, ho, htok⟩
    · exact ⟨t, cap, rfl, Or.inl (Or.inl (Or.inl (Or.inl ho))), htok⟩
    · exact ⟨t, cap, rfl, Or.inl (Or.inl (Or.inl (Or.inr ho))), htok⟩
    · exact ⟨t, cap, rfl, Or.inl (Or.inl (Or.inr (Or.inl ho))), htok⟩
    · exact ⟨t, cap, rfl, Or.inl (Or.inl (Or.inr (Or.inr ho))), htok⟩
    · exact ⟨t, cap, rfl, Or.inl (Or.inr (Or.inl ho)), htok⟩
    · exact ⟨t, cap, rfl, Or.inl (Or.inr (Or.inr ho)), htok⟩
    · exact ⟨t, cap, rfl, Or.inr (Or.inl ho), htok⟩
    · exact ⟨t, cap, rfl, Or.inr (Or.inr ho), htok⟩
  · rintro ⟨t, cap, rfl, (((ho | ho) | (ho | ho)) | (ho | ho)) | (ho | ho), htok⟩
    · exact Or.inl (Or.inl (Or.inl (Or.inl (Or.inl (Or.inl (Or.inl ⟨t, cap, rfl, ho, htok⟩))))))
    · exact Or.inl (Or.inl (Or.inl (Or.inl (Or.inl (Or.inl (Or.inr ⟨t, cap, rfl, ho, htok⟩))))))
    · exact Or.inl (Or.inl (Or.inl (Or.inl (Or.inl (Or.inr ⟨t, cap, rfl, ho, htok⟩)))))
    · exact Or.inl (Or.inl (Or.inl (Or.inl (Or.inr ⟨t, cap, rfl, ho, htok⟩))))
    · exact Or.inl (Or.inl (Or.inl (Or.inr ⟨t, cap, rfl, ho, htok⟩)))
    · exact Or.inl (Or.inl (Or.inr ⟨t, cap, rfl, ho, htok⟩))
    · exact Or.inl (Or.inr ⟨t, cap, rfl, ho, htok⟩)
    · exact Or.inr ⟨t, cap, rfl, ho, htok⟩

private theorem mem_genPawnPush1_iff (b : Board) (c : Color) (sq : Sq) (m : RichMove) :
    m ∈ genPawnPush1 b c sq ↔
      (∃ t, m = .normal sq t .pawn false ∧ sq.offset? 0 (pawnStepDr c) = some t ∧
        b.get t = none ∧ t.rank ≠ pawnPromoRank c) ∨
      (∃ t pk, m = .promo sq t pk false ∧ sq.offset? 0 (pawnStepDr c) = some t ∧
        b.get t = none ∧ t.rank = pawnPromoRank c) := by
  unfold genPawnPush1
  cases ho : sq.offset? 0 (pawnStepDr c) with
  | none =>
    dsimp only
    simp only [List.not_mem_nil, false_iff]
    rintro (⟨t, _, h, _, _⟩ | ⟨t, pk, _, h, _, _⟩) <;> cases h
  | some t₀ =>
    dsimp only
    cases hg : b.get t₀ with
    | some _ =>
      simp only [beq_iff_eq, Option.some_ne_none, ↓reduceIte, List.not_mem_nil, false_iff]
      rintro (⟨t, _, ht, hnone, _⟩ | ⟨t, pk, _, ht, hnone, _⟩) <;>
        (cases ht; rw [hg] at hnone; cases hnone)
    | none =>
      simp only [beq_self_eq_true, ↓reduceIte]
      cases hp : t₀.rank == pawnPromoRank c with
      | true =>
        have hpr : t₀.rank = pawnPromoRank c := beq_iff_eq.mp hp
        simp only [↓reduceIte, List.mem_map]
        constructor
        · rintro ⟨pk, _, rfl⟩
          exact Or.inr ⟨t₀, pk, rfl, rfl, hg, hpr⟩
        · rintro (⟨t, _, ht, _, hne⟩ | ⟨t, pk, rfl, ht, _, _⟩)
          · cases ht; exact False.elim (hne hpr)
          · cases ht; exact ⟨pk, PromoKind.mem_all pk, rfl⟩
      | false =>
        have hne : t₀.rank ≠ pawnPromoRank c := fun heq => by rw [heq, beq_self_eq_true] at hp; cases hp
        simp only [Bool.false_eq_true, ↓reduceIte, List.mem_singleton]
        constructor
        · intro hm
          exact Or.inl ⟨t₀, hm, rfl, hg, hne⟩
        · rintro (⟨t, rfl, ht, _, _⟩ | ⟨t, pk, _, ht, _, hpr⟩)
          · cases ht; rfl
          · cases ht; exact False.elim (hne hpr)

private theorem mem_genPawnDoublePush_iff (b : Board) (c : Color) (sq : Sq) (m : RichMove) :
    m ∈ genPawnDoublePush b c sq ↔
      ∃ t mid, m = .doublePawn sq t ∧ sq.rank = pawnStartRank c ∧
        sq.offset? 0 (pawnStepDr c) = some mid ∧ b.get mid = none ∧
        mid.offset? 0 (pawnStepDr c) = some t ∧ b.get t = none := by
  unfold genPawnDoublePush
  cases hr : sq.rank == pawnStartRank c with
  | false =>
    simp only [Bool.false_eq_true, ↓reduceIte, List.not_mem_nil, false_iff]
    rintro ⟨_, _, _, hsr, _⟩; rw [hsr, beq_self_eq_true] at hr; cases hr
  | true =>
    have hsr : sq.rank = pawnStartRank c := beq_iff_eq.mp hr
    simp only [↓reduceIte]
    cases ho1 : sq.offset? 0 (pawnStepDr c) with
    | none =>
      dsimp only
      simp only [List.not_mem_nil, false_iff]
      rintro ⟨_, _, _, _, h1, _⟩; cases h1
    | some mid₀ =>
      dsimp only
      cases hgm : b.get mid₀ with
      | some _ =>
        simp only [beq_iff_eq, Option.some_ne_none, ↓reduceIte, List.not_mem_nil, false_iff]
        rintro ⟨_, _, _, _, h1, hm, _⟩; cases h1; rw [hgm] at hm; cases hm
      | none =>
        simp only [beq_self_eq_true, ↓reduceIte]
        cases ho2 : mid₀.offset? 0 (pawnStepDr c) with
        | none =>
          dsimp only
          simp only [List.not_mem_nil, false_iff]
          rintro ⟨_, _, _, _, h1, _, h2, _⟩; cases h1; rw [ho2] at h2; cases h2
        | some t₀ =>
          dsimp only
          cases hgt : b.get t₀ with
          | some _ =>
            simp only [beq_iff_eq, Option.some_ne_none, ↓reduceIte, List.not_mem_nil, false_iff]
            rintro ⟨_, _, _, _, h1, _, h2, ht⟩; cases h1; rw [ho2] at h2; cases h2; rw [hgt] at ht; cases ht
          | none =>
            simp only [beq_self_eq_true, ↓reduceIte, List.mem_singleton]
            constructor
            · intro hm; exact ⟨t₀, mid₀, hm, hsr, rfl, hgm, ho2, hgt⟩
            · rintro ⟨t, mid, rfl, _, h1, _, h2, _⟩; cases h1; rw [ho2] at h2; cases h2; rfl

private theorem mem_genPawnDiagCapture_iff (b : Board) (c : Color) (sq : Sq) (df : Int) (m : RichMove) :
    m ∈ genPawnDiagCapture b c sq df ↔
      (∃ t, m = .normal sq t .pawn true ∧ sq.offset? df (pawnStepDr c) = some t ∧
        targetOk b c t true = true ∧ t.rank ≠ pawnPromoRank c) ∨
      (∃ t pk, m = .promo sq t pk true ∧ sq.offset? df (pawnStepDr c) = some t ∧
        targetOk b c t true = true ∧ t.rank = pawnPromoRank c) := by
  unfold genPawnDiagCapture
  cases ho : sq.offset? df (pawnStepDr c) with
  | none =>
    dsimp only
    simp only [List.not_mem_nil, false_iff]
    rintro (⟨_, _, h, _⟩ | ⟨_, _, _, h, _⟩) <;> cases h
  | some t₀ =>
    dsimp only
    cases htok : targetOk b c t₀ true with
    | false =>
      simp only [Bool.false_eq_true, ↓reduceIte, List.not_mem_nil, false_iff]
      rintro (⟨_, _, ht, h, _⟩ | ⟨_, _, _, ht, h, _⟩) <;> (cases ht; rw [htok] at h; cases h)
    | true =>
      simp only [↓reduceIte]
      cases hp : t₀.rank == pawnPromoRank c with
      | true =>
        have hpr : t₀.rank = pawnPromoRank c := beq_iff_eq.mp hp
        simp only [↓reduceIte, List.mem_map]
        constructor
        · rintro ⟨pk, _, rfl⟩; exact Or.inr ⟨t₀, pk, rfl, rfl, htok, hpr⟩
        · rintro (⟨t, _, ht, _, hne⟩ | ⟨t, pk, rfl, ht, _, _⟩)
          · cases ht; exact False.elim (hne hpr)
          · cases ht; exact ⟨pk, PromoKind.mem_all pk, rfl⟩
      | false =>
        have hne : t₀.rank ≠ pawnPromoRank c := fun heq => by rw [heq, beq_self_eq_true] at hp; cases hp
        simp only [Bool.false_eq_true, ↓reduceIte, List.mem_singleton]
        constructor
        · intro hm; exact Or.inl ⟨t₀, hm, rfl, htok, hne⟩
        · rintro (⟨t, rfl, ht, _, _⟩ | ⟨t, pk, _, ht, _, hpr⟩)
          · cases ht; rfl
          · cases ht; exact False.elim (hne hpr)

private theorem mem_genPawnEpDir_iff (b : Board) (c : Color) (ep : Option Sq) (sq : Sq) (df : Int) (m : RichMove) :
    m ∈ genPawnEpDir b c ep sq df ↔
      ∃ t, m = .enPassant sq t ∧ sq.offset? df (pawnStepDr c) = some t ∧
        ep = some t ∧ isEpPseudoLegal b c sq t = true := by
  unfold genPawnEpDir
  cases ho : sq.offset? df (pawnStepDr c) with
  | none =>
    dsimp only
    simp only [List.not_mem_nil, false_iff]
    rintro ⟨_, _, h, _⟩; cases h
  | some t₀ =>
    dsimp only
    cases hcond : ((ep == some t₀) && isEpPseudoLegal b c sq t₀) with
    | true =>
      have ⟨hep, hps⟩ := Bool.and_eq_true .. |>.mp hcond
      simp only [↓reduceIte, List.mem_singleton]
      constructor
      · intro hm; exact ⟨t₀, hm, rfl, beq_iff_eq.mp hep, hps⟩
      · rintro ⟨t, rfl, ht, _, _⟩; cases ht; rfl
    | false =>
      simp only [Bool.false_eq_true, ↓reduceIte, List.not_mem_nil, false_iff]
      rintro ⟨t, _, ht, hep, hps⟩
      cases ht
      rw [hep, beq_self_eq_true, hps] at hcond
      cases hcond

/-- Exact soundness and completeness of `pseudoLegalMoves` against `isPseudoLegal`. -/
theorem mem_pseudoLegalMoves_iff (p : FidePos) (m : RichMove) :
    m ∈ pseudoLegalMoves p ↔ isPseudoLegal p.placement p.turn p.rights p.ep m = true := by
  unfold pseudoLegalMoves
  rw [List.mem_append, List.mem_flatMap]
  have hcastle : m ∈ genCastleMoves p.placement p.turn p.rights ↔
      ∃ color side, m = .castle color side ∧
        castlePseudoLegal p.placement p.turn p.rights color side = true := by
    unfold genCastleMoves
    rw [List.mem_append]
    constructor
    · intro h
      rcases h with hK | hQ
      · cases hc : castlePseudoLegal p.placement p.turn p.rights p.turn .kingside with
        | false => rw [hc] at hK; cases hK
        | true => rw [hc] at hK; simp only [↓reduceIte, List.mem_singleton] at hK; exact ⟨p.turn, .kingside, hK, hc⟩
      · cases hc : castlePseudoLegal p.placement p.turn p.rights p.turn .queenside with
        | false => rw [hc] at hQ; cases hQ
        | true => rw [hc] at hQ; simp only [↓reduceIte, List.mem_singleton] at hQ; exact ⟨p.turn, .queenside, hQ, hc⟩
    · rintro ⟨color, side, rfl, hc⟩
      have hcol : color = p.turn := by
        unfold castlePseudoLegal at hc
        exact color_beq_iff.mp (Bool.and_eq_true .. |>.mp hc).1
      subst hcol
      cases side with
      | kingside => left; rw [hc]; simp
      | queenside => right; rw [hc]; simp
  cases m with
  | castle color side =>
    constructor
    · rintro (⟨sq, _, hpm⟩ | hc)
      · unfold genPieceMoves at hpm
        cases hg : p.placement.get sq with
        | none => rw [hg] at hpm; cases hpm
        | some pc =>
          rw [hg] at hpm; dsimp only at hpm
          cases hcol : pc.color == p.turn with
          | false => rw [hcol] at hpm; simp at hpm
          | true =>
            rw [hcol] at hpm; simp only [↓reduceIte] at hpm
            cases hk : pc.kind with
            | pawn =>
              rw [hk] at hpm; dsimp only at hpm
              unfold genPawnMoves at hpm
              simp only [List.mem_append, mem_genPawnPush1_iff, mem_genPawnDoublePush_iff,
                mem_genPawnDiagCapture_iff, mem_genPawnEpDir_iff] at hpm
              rcases hpm with (((((⟨_, h, _⟩ | ⟨_, _, h, _⟩) | ⟨_, _, h, _⟩) |
                (⟨_, h, _⟩ | ⟨_, _, h, _⟩)) | (⟨_, h, _⟩ | ⟨_, _, h, _⟩)) |
                ⟨_, h, _⟩) | ⟨_, h, _⟩ <;> cases h
            | knight =>
              rw [hk] at hpm; dsimp only at hpm
              rcases (mem_genKnightMoves_iff ..).mp hpm with ⟨_, _, h, _⟩; cases h
            | bishop =>
              rw [hk] at hpm; dsimp only at hpm
              rcases (mem_genDiagMoves_iff ..).mp hpm with ⟨_, _, h, _⟩; cases h
            | rook =>
              rw [hk] at hpm; dsimp only at hpm
              rcases (mem_genOrthoMoves_iff ..).mp hpm with ⟨_, _, h, _⟩; cases h
            | queen =>
              rw [hk] at hpm; dsimp only at hpm
              rcases List.mem_append.mp hpm with h1 | h2
              · rcases (mem_genOrthoMoves_iff ..).mp h1 with ⟨_, _, h, _⟩; cases h
              · rcases (mem_genDiagMoves_iff ..).mp h2 with ⟨_, _, h, _⟩; cases h
            | king =>
              rw [hk] at hpm; dsimp only at hpm
              rcases (mem_genKingMoves_iff ..).mp hpm with ⟨_, _, h, _⟩; cases h
      · rcases hcastle.mp hc with ⟨c', s', heq, hpl⟩
        cases heq; exact hpl
    · intro hpl
      right
      exact hcastle.mpr ⟨color, side, rfl, hpl⟩
  | normal f t k cap =>
    constructor
    · rintro (⟨sq, _, hpm⟩ | hc)
      · unfold genPieceMoves at hpm
        cases hg : p.placement.get sq with
        | none => rw [hg] at hpm; cases hpm
        | some pc =>
          rw [hg] at hpm; dsimp only at hpm
          cases hcol : pc.color == p.turn with
          | false => rw [hcol] at hpm; simp at hpm
          | true =>
            have hcolEq : pc.color = p.turn := color_beq_iff.mp hcol
            rw [hcol] at hpm; simp only [↓reduceIte] at hpm
            cases hk : pc.kind with
            | pawn =>
              rw [hk] at hpm; dsimp only at hpm
              unfold genPawnMoves at hpm
              simp only [List.mem_append, mem_genPawnPush1_iff, mem_genPawnDoublePush_iff,
                mem_genPawnDiagCapture_iff, mem_genPawnEpDir_iff] at hpm
              have hpc : pc = ⟨p.turn, .pawn⟩ := by cases pc; cases hcolEq; cases hk; rfl
              subst hpc
              rcases hpm with (((((⟨t', heq, ho, hgn, hne⟩ | ⟨_, _, heq, _⟩) | ⟨_, _, heq, _⟩) |
                (⟨t', heq, ho, htok, hne⟩ | ⟨_, _, heq, _⟩)) |
                (⟨t', heq, ho, htok, hne⟩ | ⟨_, _, heq, _⟩)) |
                ⟨_, heq, _⟩) | ⟨_, heq, _⟩
              · cases heq
                unfold isPseudoLegal targetOk pawnMoveGeom
                simp [hg, hgn, ho, beq_false_of_ne hne]
              · cases heq
              · cases heq
              · cases heq
                unfold isPseudoLegal pawnMoveGeom
                simp [hg, htok, ho, beq_false_of_ne hne]
              · cases heq
              · cases heq
                unfold isPseudoLegal pawnMoveGeom
                simp [hg, htok, ho, beq_false_of_ne hne]
              · cases heq
              · cases heq
              · cases heq
            | knight =>
              rw [hk] at hpm; dsimp only at hpm
              rcases (mem_genKnightMoves_iff ..).mp hpm with ⟨t', cap', heq, hst, htok⟩
              cases heq
              have hpc : pc = ⟨p.turn, .knight⟩ := by cases pc; cases hcolEq; cases hk; rfl
              subst hpc; unfold isPseudoLegal; simp [hg, htok, hst]
            | bishop =>
              rw [hk] at hpm; dsimp only at hpm
              rcases (mem_genDiagMoves_iff ..).mp hpm with ⟨t', cap', heq, hr, htok⟩
              cases heq
              have hpc : pc = ⟨p.turn, .bishop⟩ := by cases pc; cases hcolEq; cases hk; rfl
              subst hpc; unfold isPseudoLegal; simp [hg, htok, hr]
            | rook =>
              rw [hk] at hpm; dsimp only at hpm
              rcases (mem_genOrthoMoves_iff ..).mp hpm with ⟨t', cap', heq, hr, htok⟩
              cases heq
              have hpc : pc = ⟨p.turn, .rook⟩ := by cases pc; cases hcolEq; cases hk; rfl
              subst hpc; unfold isPseudoLegal; simp [hg, htok, hr]
            | queen =>
              rw [hk] at hpm; dsimp only at hpm
              have hpc : pc = ⟨p.turn, .queen⟩ := by cases pc; cases hcolEq; cases hk; rfl
              subst hpc
              rcases List.mem_append.mp hpm with h1 | h2
              · rcases (mem_genOrthoMoves_iff ..).mp h1 with ⟨t', cap', heq, hr, htok⟩
                cases heq; unfold isPseudoLegal; simp [hg, htok, hr]
              · rcases (mem_genDiagMoves_iff ..).mp h2 with ⟨t', cap', heq, hr, htok⟩
                cases heq; unfold isPseudoLegal; simp [hg, htok, hr]
            | king =>
              rw [hk] at hpm; dsimp only at hpm
              rcases (mem_genKingMoves_iff ..).mp hpm with ⟨t', cap', heq, hst, htok⟩
              cases heq
              have hpc : pc = ⟨p.turn, .king⟩ := by cases pc; cases hcolEq; cases hk; rfl
              subst hpc; unfold isPseudoLegal; simp [hg, htok, hst]
      · rcases hcastle.mp hc with ⟨_, _, heq, _⟩; cases heq
    · intro hpl
      left
      unfold isPseudoLegal at hpl
      have ⟨h12, hgeom⟩ := Bool.and_eq_true .. |>.mp hpl
      have ⟨hgetb, htok⟩ := Bool.and_eq_true .. |>.mp h12
      have hget : p.placement.get f = some ⟨p.turn, k⟩ := beq_iff_eq.mp hgetb
      refine ⟨f, Sq.mem_all f, ?_⟩
      unfold genPieceMoves
      rw [hget]
      simp only [color_beq_refl, ↓reduceIte]
      cases k with
      | pawn =>
        dsimp only at hgeom ⊢
        have ⟨hnpb, hpg⟩ := Bool.and_eq_true .. |>.mp hgeom
        have hne : t.rank ≠ pawnPromoRank p.turn := by
          intro heq; rw [heq, beq_self_eq_true] at hnpb; cases hnpb
        unfold genPawnMoves
        simp only [List.mem_append, mem_genPawnPush1_iff, mem_genPawnDiagCapture_iff]
        cases cap with
        | false =>
          unfold targetOk at htok
          unfold pawnMoveGeom at hpg
          exact Or.inl (Or.inl (Or.inl (Or.inl (Or.inl (Or.inl
            ⟨t, rfl, beq_iff_eq.mp hpg, beq_iff_eq.mp htok, hne⟩)))))
        | true =>
          unfold pawnMoveGeom at hpg
          rcases Bool.or_eq_true .. |>.mp hpg with hL | hR
          · exact Or.inl (Or.inl (Or.inl (Or.inr (Or.inl ⟨t, rfl, beq_iff_eq.mp hL, htok, hne⟩))))
          · exact Or.inl (Or.inl (Or.inr (Or.inl ⟨t, rfl, beq_iff_eq.mp hR, htok, hne⟩)))
      | knight => exact (mem_genKnightMoves_iff ..).mpr ⟨t, cap, rfl, hgeom, htok⟩
      | bishop => exact (mem_genDiagMoves_iff ..).mpr ⟨t, cap, rfl, hgeom, htok⟩
      | rook   => exact (mem_genOrthoMoves_iff ..).mpr ⟨t, cap, rfl, hgeom, htok⟩
      | queen  =>
        dsimp only at hgeom ⊢
        rw [List.mem_append]
        rcases Bool.or_eq_true .. |>.mp hgeom with ho | hd
        · exact Or.inl ((mem_genOrthoMoves_iff ..).mpr ⟨t, cap, rfl, ho, htok⟩)
        · exact Or.inr ((mem_genDiagMoves_iff ..).mpr ⟨t, cap, rfl, hd, htok⟩)
      | king   => exact (mem_genKingMoves_iff ..).mpr ⟨t, cap, rfl, hgeom, htok⟩
  | doublePawn f t =>
    constructor
    · rintro (⟨sq, _, hpm⟩ | hc)
      · unfold genPieceMoves at hpm
        cases hg : p.placement.get sq with
        | none => rw [hg] at hpm; cases hpm
        | some pc =>
          rw [hg] at hpm; dsimp only at hpm
          cases hcol : pc.color == p.turn with
          | false => rw [hcol] at hpm; simp at hpm
          | true =>
            have hcolEq : pc.color = p.turn := color_beq_iff.mp hcol
            rw [hcol] at hpm; simp only [↓reduceIte] at hpm
            cases hk : pc.kind with
            | pawn =>
              rw [hk] at hpm; dsimp only at hpm
              unfold genPawnMoves at hpm
              simp only [List.mem_append, mem_genPawnPush1_iff, mem_genPawnDoublePush_iff,
                mem_genPawnDiagCapture_iff, mem_genPawnEpDir_iff] at hpm
              have hpc : pc = ⟨p.turn, .pawn⟩ := by cases pc; cases hcolEq; cases hk; rfl
              subst hpc
              rcases hpm with (((((⟨_, heq, _⟩ | ⟨_, _, heq, _⟩) | ⟨t', mid, heq, hsr, ho1, hgm, ho2, hgt⟩) |
                (⟨_, heq, _⟩ | ⟨_, _, heq, _⟩)) | (⟨_, heq, _⟩ | ⟨_, _, heq, _⟩)) |
                ⟨_, heq, _⟩) | ⟨_, heq, _⟩
              · cases heq
              · cases heq
              · cases heq
                unfold isPseudoLegal
                simp [hg, hsr, ho1, hgm, ho2, hgt]
              · cases heq
              · cases heq
              · cases heq
              · cases heq
              · cases heq
              · cases heq
            | knight => rw [hk] at hpm; dsimp only at hpm; rcases (mem_genKnightMoves_iff ..).mp hpm with ⟨_, _, h, _⟩; cases h
            | bishop => rw [hk] at hpm; dsimp only at hpm; rcases (mem_genDiagMoves_iff ..).mp hpm with ⟨_, _, h, _⟩; cases h
            | rook => rw [hk] at hpm; dsimp only at hpm; rcases (mem_genOrthoMoves_iff ..).mp hpm with ⟨_, _, h, _⟩; cases h
            | queen =>
              rw [hk] at hpm; dsimp only at hpm
              rcases List.mem_append.mp hpm with h1 | h2
              · rcases (mem_genOrthoMoves_iff ..).mp h1 with ⟨_, _, h, _⟩; cases h
              · rcases (mem_genDiagMoves_iff ..).mp h2 with ⟨_, _, h, _⟩; cases h
            | king => rw [hk] at hpm; dsimp only at hpm; rcases (mem_genKingMoves_iff ..).mp hpm with ⟨_, _, h, _⟩; cases h
      · rcases hcastle.mp hc with ⟨_, _, heq, _⟩; cases heq
    · intro hpl
      left
      unfold isPseudoLegal at hpl
      have ⟨h12, hmid⟩ := Bool.and_eq_true .. |>.mp hpl
      have ⟨hgetb, hsr⟩ := Bool.and_eq_true .. |>.mp h12
      have hget : p.placement.get f = some ⟨p.turn, .pawn⟩ := beq_iff_eq.mp hgetb
      cases ho1 : f.offset? 0 (pawnStepDr p.turn) with
      | none => rw [ho1] at hmid; cases hmid
      | some mid =>
        rw [ho1] at hmid; dsimp only at hmid
        have ⟨h34, hgt⟩ := Bool.and_eq_true .. |>.mp hmid
        have ⟨hgm, ho2⟩ := Bool.and_eq_true .. |>.mp h34
        refine ⟨f, Sq.mem_all f, ?_⟩
        unfold genPieceMoves; rw [hget]; simp only [color_beq_refl, ↓reduceIte]
        unfold genPawnMoves
        simp only [List.mem_append, mem_genPawnDoublePush_iff]
        exact Or.inl (Or.inl (Or.inl (Or.inl (Or.inr
          ⟨t, mid, rfl, beq_iff_eq.mp hsr, ho1, beq_iff_eq.mp hgm, beq_iff_eq.mp ho2, beq_iff_eq.mp hgt⟩))))
  | enPassant f t =>
    constructor
    · rintro (⟨sq, _, hpm⟩ | hc)
      · unfold genPieceMoves at hpm
        cases hg : p.placement.get sq with
        | none => rw [hg] at hpm; cases hpm
        | some pc =>
          rw [hg] at hpm; dsimp only at hpm
          cases hcol : pc.color == p.turn with
          | false => rw [hcol] at hpm; simp at hpm
          | true =>
            rw [hcol] at hpm; simp only [↓reduceIte] at hpm
            cases hk : pc.kind with
            | pawn =>
              rw [hk] at hpm; dsimp only at hpm
              unfold genPawnMoves at hpm
              simp only [List.mem_append, mem_genPawnPush1_iff, mem_genPawnDoublePush_iff,
                mem_genPawnDiagCapture_iff, mem_genPawnEpDir_iff] at hpm
              rcases hpm with (((((⟨_, heq, _⟩ | ⟨_, _, heq, _⟩) | ⟨_, _, heq, _⟩) |
                (⟨_, heq, _⟩ | ⟨_, _, heq, _⟩)) | (⟨_, heq, _⟩ | ⟨_, _, heq, _⟩)) |
                ⟨t', heq, _, hep, hps⟩) | ⟨t', heq, _, hep, hps⟩
              · cases heq
              · cases heq
              · cases heq
              · cases heq
              · cases heq
              · cases heq
              · cases heq
              · cases heq; unfold isPseudoLegal; simp [hep, hps]
              · cases heq; unfold isPseudoLegal; simp [hep, hps]
            | knight => rw [hk] at hpm; dsimp only at hpm; rcases (mem_genKnightMoves_iff ..).mp hpm with ⟨_, _, h, _⟩; cases h
            | bishop => rw [hk] at hpm; dsimp only at hpm; rcases (mem_genDiagMoves_iff ..).mp hpm with ⟨_, _, h, _⟩; cases h
            | rook => rw [hk] at hpm; dsimp only at hpm; rcases (mem_genOrthoMoves_iff ..).mp hpm with ⟨_, _, h, _⟩; cases h
            | queen =>
              rw [hk] at hpm; dsimp only at hpm
              rcases List.mem_append.mp hpm with h1 | h2
              · rcases (mem_genOrthoMoves_iff ..).mp h1 with ⟨_, _, h, _⟩; cases h
              · rcases (mem_genDiagMoves_iff ..).mp h2 with ⟨_, _, h, _⟩; cases h
            | king => rw [hk] at hpm; dsimp only at hpm; rcases (mem_genKingMoves_iff ..).mp hpm with ⟨_, _, h, _⟩; cases h
      · rcases hcastle.mp hc with ⟨_, _, heq, _⟩; cases heq
    · intro hpl
      left
      unfold isPseudoLegal at hpl
      have ⟨hepb, hps⟩ := Bool.and_eq_true .. |>.mp hpl
      have hep : p.ep = some t := beq_iff_eq.mp hepb
      have hps' := hps
      unfold isEpPseudoLegal at hps'
      have h1 := (Bool.and_eq_true .. |>.mp hps').1
      have h2 := (Bool.and_eq_true .. |>.mp h1).1
      have hget : p.placement.get f = some ⟨p.turn, .pawn⟩ :=
        beq_iff_eq.mp (Bool.and_eq_true .. |>.mp h2).2
      have h3 := (Bool.and_eq_true .. |>.mp h2).1
      have hoff := (Bool.and_eq_true .. |>.mp h3).2
      refine ⟨f, Sq.mem_all f, ?_⟩
      unfold genPieceMoves; rw [hget]; simp only [color_beq_refl, ↓reduceIte]
      unfold genPawnMoves
      simp only [List.mem_append, mem_genPawnEpDir_iff]
      rcases Bool.or_eq_true .. |>.mp hoff with hL | hR
      · exact Or.inl (Or.inr ⟨t, rfl, beq_iff_eq.mp hL, hep, hps⟩)
      · exact Or.inr ⟨t, rfl, beq_iff_eq.mp hR, hep, hps⟩
  | promo f t pk cap =>
    constructor
    · rintro (⟨sq, _, hpm⟩ | hc)
      · unfold genPieceMoves at hpm
        cases hg : p.placement.get sq with
        | none => rw [hg] at hpm; cases hpm
        | some pc =>
          rw [hg] at hpm; dsimp only at hpm
          cases hcol : pc.color == p.turn with
          | false => rw [hcol] at hpm; simp at hpm
          | true =>
            have hcolEq : pc.color = p.turn := color_beq_iff.mp hcol
            rw [hcol] at hpm; simp only [↓reduceIte] at hpm
            cases hk : pc.kind with
            | pawn =>
              rw [hk] at hpm; dsimp only at hpm
              unfold genPawnMoves at hpm
              simp only [List.mem_append, mem_genPawnPush1_iff, mem_genPawnDoublePush_iff,
                mem_genPawnDiagCapture_iff, mem_genPawnEpDir_iff] at hpm
              have hpc : pc = ⟨p.turn, .pawn⟩ := by cases pc; cases hcolEq; cases hk; rfl
              subst hpc
              rcases hpm with (((((⟨_, heq, _⟩ | ⟨t', pk', heq, ho, hgn, hpr⟩) | ⟨_, _, heq, _⟩) |
                (⟨_, heq, _⟩ | ⟨t', pk', heq, ho, htok, hpr⟩)) |
                (⟨_, heq, _⟩ | ⟨t', pk', heq, ho, htok, hpr⟩)) |
                ⟨_, heq, _⟩) | ⟨_, heq, _⟩
              · cases heq
              · cases heq; unfold isPseudoLegal targetOk pawnMoveGeom; simp [hg, hpr, hgn, ho]
              · cases heq
              · cases heq
              · cases heq; unfold isPseudoLegal pawnMoveGeom; simp [hg, hpr, htok, ho]
              · cases heq
              · cases heq; unfold isPseudoLegal pawnMoveGeom; simp [hg, hpr, htok, ho]
              · cases heq
              · cases heq
            | knight => rw [hk] at hpm; dsimp only at hpm; rcases (mem_genKnightMoves_iff ..).mp hpm with ⟨_, _, h, _⟩; cases h
            | bishop => rw [hk] at hpm; dsimp only at hpm; rcases (mem_genDiagMoves_iff ..).mp hpm with ⟨_, _, h, _⟩; cases h
            | rook => rw [hk] at hpm; dsimp only at hpm; rcases (mem_genOrthoMoves_iff ..).mp hpm with ⟨_, _, h, _⟩; cases h
            | queen =>
              rw [hk] at hpm; dsimp only at hpm
              rcases List.mem_append.mp hpm with h1 | h2
              · rcases (mem_genOrthoMoves_iff ..).mp h1 with ⟨_, _, h, _⟩; cases h
              · rcases (mem_genDiagMoves_iff ..).mp h2 with ⟨_, _, h, _⟩; cases h
            | king => rw [hk] at hpm; dsimp only at hpm; rcases (mem_genKingMoves_iff ..).mp hpm with ⟨_, _, h, _⟩; cases h
      · rcases hcastle.mp hc with ⟨_, _, heq, _⟩; cases heq
    · intro hpl
      left
      unfold isPseudoLegal at hpl
      have ⟨h123, hpg⟩ := Bool.and_eq_true .. |>.mp hpl
      have ⟨h12, htok⟩ := Bool.and_eq_true .. |>.mp h123
      have ⟨hgetb, hpr⟩ := Bool.and_eq_true .. |>.mp h12
      have hget : p.placement.get f = some ⟨p.turn, .pawn⟩ := beq_iff_eq.mp hgetb
      refine ⟨f, Sq.mem_all f, ?_⟩
      unfold genPieceMoves; rw [hget]; simp only [color_beq_refl, ↓reduceIte]
      unfold genPawnMoves
      simp only [List.mem_append, mem_genPawnPush1_iff, mem_genPawnDiagCapture_iff]
      cases cap with
      | false =>
        unfold targetOk at htok; unfold pawnMoveGeom at hpg
        exact Or.inl (Or.inl (Or.inl (Or.inl (Or.inl (Or.inr
          ⟨t, pk, rfl, beq_iff_eq.mp hpg, beq_iff_eq.mp htok, beq_iff_eq.mp hpr⟩)))))
      | true =>
        unfold pawnMoveGeom at hpg
        rcases Bool.or_eq_true .. |>.mp hpg with hL | hR
        · exact Or.inl (Or.inl (Or.inl (Or.inr (Or.inr ⟨t, pk, rfl, beq_iff_eq.mp hL, htok, beq_iff_eq.mp hpr⟩))))
        · exact Or.inl (Or.inl (Or.inr (Or.inr ⟨t, pk, rfl, beq_iff_eq.mp hR, htok, beq_iff_eq.mp hpr⟩)))

/-- **Soundness and Completeness of `legalMoves`:**
    a move appears in `legalMoves p` iff it satisfies `isLegalMove p m = true`. -/
theorem mem_legalMoves_iff (p : FidePos) (m : RichMove) :
    m ∈ legalMoves p ↔ isLegalMove p m = true := by
  unfold legalMoves isLegalMove
  rw [List.mem_filter, mem_pseudoLegalMoves_iff, Bool.and_eq_true]

/-- Empty legal-move list iff no move is legal. -/
theorem legalMoves_isEmpty_iff (p : FidePos) :
    (legalMoves p).isEmpty = true ↔ ∀ m : RichMove, isLegalMove p m = false := by
  constructor
  · intro he m
    cases hm : isLegalMove p m with
    | false => rfl
    | true =>
      have hmem : m ∈ legalMoves p := (mem_legalMoves_iff p m).mpr hm
      cases hl : legalMoves p with
      | nil => rw [hl] at hmem; cases hmem
      | cons _ _ => rw [hl] at he; cases he
  · intro hall
    cases hl : legalMoves p with
    | nil => rfl
    | cons m _ =>
      have hmem : m ∈ legalMoves p := by rw [hl]; exact List.mem_cons_self
      have htrue := (mem_legalMoves_iff p m).mp hmem
      rw [hall m] at htrue; cases htrue

theorem legalMoves_isEmpty_mirror (p : FidePos) :
    (legalMoves (tau p)).isEmpty = (legalMoves p).isEmpty := by
  cases h : (legalMoves p).isEmpty with
  | true =>
    have hall := (legalMoves_isEmpty_iff p).mp h
    exact (legalMoves_isEmpty_iff (tau p)).mpr (fun m => by
      have hm := hall m.mirror
      rw [← isLegalMove_mirror p m.mirror, RichMove.mirror_invol] at hm
      exact hm)
  | false =>
    cases h' : (legalMoves (tau p)).isEmpty with
    | false => rfl
    | true =>
      have hall := (legalMoves_isEmpty_iff (tau p)).mp h'
      have ht : (legalMoves p).isEmpty = true :=
        (legalMoves_isEmpty_iff p).mpr (fun m => by
          have hm := hall m.mirror
          rw [isLegalMove_mirror] at hm
          exact hm)
      rw [h] at ht; cases ht

/-- **Exact `τ`-Invariance of Concrete 8×8 FIDE Checkmate.** -/
theorem tau_isCheckmate (p : FidePos) : isCheckmate (tau p) = isCheckmate p := by
  unfold isCheckmate tau FullState.mirror
  dsimp only
  rw [inCheck_mirror]
  have he := legalMoves_isEmpty_mirror p
  unfold tau FullState.mirror at he
  rw [he]

/-- **Exact `τ`-Invariance of Concrete 8×8 FIDE Stalemate.** -/
theorem tau_isStalemate (p : FidePos) : isStalemate (tau p) = isStalemate p := by
  unfold isStalemate tau FullState.mirror
  dsimp only
  rw [inCheck_mirror]
  have he := legalMoves_isEmpty_mirror p
  unfold tau FullState.mirror at he
  rw [he]

/-!
### Ray Offset Algebra & Duplicate-Freedom (`legalMoves_nodup`)
-/

private theorem ray_mul_succ' (k : Nat) (d : Int) :
    d + (k : Int) * d = ((k + 1 : Nat) : Int) * d := by
  rw [Int.natCast_add, Int.natCast_one, Int.add_mul, Int.one_mul, Int.add_comm]

/-- Any square reached by `rayReachesAux fuel b cur t df dr` lies at positive step `1 ≤ n ≤ fuel`. -/
theorem rayReachesAux_offset_exists (fuel : Nat) (b : Board) (cur target : Sq) (df dr : Int)
    (h : rayReachesAux fuel b cur target df dr = true) :
    ∃ n : Nat, 1 ≤ n ∧ n ≤ fuel ∧ cur.offset? ((n : Int) * df) ((n : Int) * dr) = some target := by
  induction fuel generalizing cur with
  | zero => cases h
  | succ k ih =>
    unfold rayReachesAux at h
    cases ho : cur.offset? df dr with
    | none => rw [ho] at h; cases h
    | some nxt =>
      rw [ho] at h; dsimp only at h
      cases hnt : nxt == target with
      | true =>
        have heq := beq_iff_eq.mp hnt
        subst heq
        exact ⟨1, Nat.le_refl 1, Nat.succ_le_succ (Nat.zero_le k), by simpa using ho⟩
      | false =>
        rw [hnt] at h; simp only [Bool.false_eq_true, ↓reduceIte] at h
        cases hg : b.get nxt with
        | some _ => rw [hg] at h; cases h
        | none =>
          rw [hg] at h
          rcases ih nxt h with ⟨n, hn1, hnk, hno⟩
          rw [Sq.offset?_add ho, ray_mul_succ', ray_mul_succ'] at hno
          exact ⟨n + 1, Nat.succ_le_succ (Nat.zero_le n), Nat.succ_le_succ hnk, hno⟩

private def intSign : Int → Int
  | Int.ofNat 0 => 0
  | Int.ofNat (_ + 1) => 1
  | Int.negSucc _ => -1

private theorem intSign_pos_mul_unit {n : Nat} (hn : 1 ≤ n) {d : Int}
    (hd : d = -1 ∨ d = 0 ∨ d = 1) :
    intSign ((n : Int) * d) = d := by
  cases n with
  | zero => exact False.elim (Nat.not_le.mpr Nat.zero_lt_one hn)
  | succ k =>
    rcases hd with rfl | rfl | rfl
    · change intSign (Int.negSucc k) = -1; rfl
    · rw [Int.mul_zero]; rfl
    · rw [Int.mul_one]; rfl

private theorem int_mul_unit_ne_zero {n : Nat} (hn : 1 ≤ n) {d : Int} (hd : d = -1 ∨ d = 1) :
    (n : Int) * d ≠ 0 := by
  intro h0
  have hs := congrArg intSign h0
  have hd3 : d = -1 ∨ d = 0 ∨ d = 1 := hd.elim Or.inl (fun h => Or.inr (Or.inr h))
  rw [intSign_pos_mul_unit hn hd3] at hs
  rcases hd with rfl | rfl <;> cases hs

private theorem rayReachesAux_ne_self {fuel : Nat} {b : Board} {cur target : Sq} {df dr : Int}
    (h : rayReachesAux fuel b cur target df dr = true)
    (hdir : (df = -1 ∨ df = 1) ∨ (dr = -1 ∨ dr = 1)) :
    target ≠ cur := by
  rcases rayReachesAux_offset_exists fuel b cur target df dr h with ⟨n, hn1, _, ho⟩
  apply Sq.offset?_ne_self ho
  rcases hdir with hdf | hdr
  · exact Or.inl (int_mul_unit_ne_zero hn1 hdf)
  · exact Or.inr (int_mul_unit_ne_zero hn1 hdr)

private theorem ray_dirs_disjoint {b : Board} {orig t : Sq} {df₁ dr₁ df₂ dr₂ : Int}
    (hu₁ : (df₁ = -1 ∨ df₁ = 0 ∨ df₁ = 1) ∧ (dr₁ = -1 ∨ dr₁ = 0 ∨ dr₁ = 1))
    (hu₂ : (df₂ = -1 ∨ df₂ = 0 ∨ df₂ = 1) ∧ (dr₂ = -1 ∨ dr₂ = 0 ∨ dr₂ = 1))
    (h1 : rayReaches b orig t df₁ dr₁ = true)
    (h2 : rayReaches b orig t df₂ dr₂ = true) :
    df₁ = df₂ ∧ dr₁ = dr₂ := by
  rcases rayReachesAux_offset_exists 7 b orig t df₁ dr₁ h1 with ⟨n₁, hn₁, _, ho₁⟩
  rcases rayReachesAux_offset_exists 7 b orig t df₂ dr₂ h2 with ⟨n₂, hn₂, _, ho₂⟩
  have ⟨hf₁, hr₁⟩ := Sq.offset?_eq_some_iff.mp ho₁
  have ⟨hf₂, hr₂⟩ := Sq.offset?_eq_some_iff.mp ho₂
  have hfeq : (n₁ : Int) * df₁ = (n₂ : Int) * df₂ :=
    Int.add_left_cancel (hf₁.symm.trans hf₂)
  have hreq : (n₁ : Int) * dr₁ = (n₂ : Int) * dr₂ :=
    Int.add_left_cancel (hr₁.symm.trans hr₂)
  have hdf := congrArg intSign hfeq
  have hdr := congrArg intSign hreq
  rw [intSign_pos_mul_unit hn₁ hu₁.1, intSign_pos_mul_unit hn₂ hu₂.1] at hdf
  rw [intSign_pos_mul_unit hn₁ hu₁.2, intSign_pos_mul_unit hn₂ hu₂.2] at hdr
  exact ⟨hdf, hdr⟩

private theorem nodup_append_disj {α : Type} {l₁ l₂ : List α}
    (h₁ : l₁.Nodup) (h₂ : l₂.Nodup) (hd : ∀ x, x ∈ l₁ → x ∉ l₂) :
    (l₁ ++ l₂).Nodup := by
  induction l₁ with
  | nil => exact h₂
  | cons a t ih =>
    have ⟨ha, ht⟩ := List.nodup_cons.mp h₁
    rw [List.cons_append, List.nodup_cons]
    refine ⟨?_, ih ht (fun x hx => hd x (List.mem_cons_of_mem a hx))⟩
    intro hm
    rcases List.mem_append.mp hm with h1 | h2
    · exact ha h1
    · exact hd a List.mem_cons_self h2

private theorem nodup_genRayAux (fuel : Nat) (b : Board) (c : Color) (k : PieceKind)
    (orig cur : Sq) (df dr : Int) (hdir : (df = -1 ∨ df = 1) ∨ (dr = -1 ∨ dr = 1)) :
    (genRayAux fuel b c k orig cur df dr).Nodup := by
  induction fuel generalizing cur with
  | zero => exact List.nodup_nil
  | succ n ih =>
    unfold genRayAux
    cases cur.offset? df dr with
    | none => exact List.nodup_nil
    | some nxt =>
      dsimp only
      cases b.get nxt with
      | none =>
        dsimp only
        rw [List.nodup_cons]
        refine ⟨?_, ih nxt⟩
        intro hm
        rcases (mem_genRayAux_iff n b c k orig nxt df dr _).mp hm with ⟨t, cap, heq, hr, _⟩
        cases heq
        exact rayReachesAux_ne_self hr hdir rfl
      | some q =>
        dsimp only
        cases q.color == c.flip <;> simp

private theorem nodup_genStepMove (b : Board) (c : Color) (k : PieceKind) (sq : Sq) (df dr : Int) :
    (genStepMove b c k sq df dr).Nodup := by
  unfold genStepMove
  cases sq.offset? df dr with
  | none => exact List.nodup_nil
  | some t =>
    dsimp only
    cases b.get t with
    | none => simp
    | some q => dsimp only; cases q.color == c.flip <;> simp

private theorem genStepMove_disj {b : Board} {c : Color} {k : PieceKind} {sq : Sq}
    {df₁ dr₁ df₂ dr₂ : Int} (hne : df₁ ≠ df₂ ∨ dr₁ ≠ dr₂) :
    ∀ m, m ∈ genStepMove b c k sq df₁ dr₁ → m ∉ genStepMove b c k sq df₂ dr₂ := by
  intro m hm1 hm2
  rcases (mem_genStepMove_iff ..).mp hm1 with ⟨t₁, cap₁, rfl, ho₁, _⟩
  rcases (mem_genStepMove_iff ..).mp hm2 with ⟨t₂, cap₂, heq, ho₂, _⟩
  cases heq
  have ⟨hf₁, hr₁⟩ := Sq.offset?_eq_some_iff.mp ho₁
  have ⟨hf₂, hr₂⟩ := Sq.offset?_eq_some_iff.mp ho₂
  rcases hne with hdf | hdr
  · exact hdf (Int.add_left_cancel (hf₁.symm.trans hf₂))
  · exact hdr (Int.add_left_cancel (hr₁.symm.trans hr₂))

private theorem genRay_disj {b : Board} {c : Color} {k : PieceKind} {sq : Sq}
    {df₁ dr₁ df₂ dr₂ : Int}
    (hu₁ : (df₁ = -1 ∨ df₁ = 0 ∨ df₁ = 1) ∧ (dr₁ = -1 ∨ dr₁ = 0 ∨ dr₁ = 1))
    (hu₂ : (df₂ = -1 ∨ df₂ = 0 ∨ df₂ = 1) ∧ (dr₂ = -1 ∨ dr₂ = 0 ∨ dr₂ = 1))
    (hne : df₁ ≠ df₂ ∨ dr₁ ≠ dr₂) :
    ∀ m, m ∈ genRay b c k sq df₁ dr₁ → m ∉ genRay b c k sq df₂ dr₂ := by
  intro m hm1 hm2
  rcases (mem_genRayAux_iff ..).mp hm1 with ⟨t₁, cap₁, rfl, hr₁, _⟩
  rcases (mem_genRayAux_iff ..).mp hm2 with ⟨t₂, cap₂, heq, hr₂, _⟩
  cases heq
  have ⟨hdf, hdr⟩ := ray_dirs_disjoint hu₁ hu₂ hr₁ hr₂
  rcases hne with h1 | h2
  · exact h1 hdf
  · exact h2 hdr

private theorem nodup_genOrthoMoves (b : Board) (c : Color) (k : PieceKind) (sq : Sq) :
    (genOrthoMoves b c k sq).Nodup := by
  unfold genOrthoMoves
  have u1 : ((0 : Int) = -1 ∨ (0 : Int) = 0 ∨ (0 : Int) = 1) ∧ ((-1 : Int) = -1 ∨ (-1 : Int) = 0 ∨ (-1 : Int) = 1) :=
    ⟨Or.inr (Or.inl rfl), Or.inl rfl⟩
  have u2 : ((0 : Int) = -1 ∨ (0 : Int) = 0 ∨ (0 : Int) = 1) ∧ ((1 : Int) = -1 ∨ (1 : Int) = 0 ∨ (1 : Int) = 1) :=
    ⟨Or.inr (Or.inl rfl), Or.inr (Or.inr rfl)⟩
  have u3 : ((-1 : Int) = -1 ∨ (-1 : Int) = 0 ∨ (-1 : Int) = 1) ∧ ((0 : Int) = -1 ∨ (0 : Int) = 0 ∨ (0 : Int) = 1) :=
    ⟨Or.inl rfl, Or.inr (Or.inl rfl)⟩
  have u4 : ((1 : Int) = -1 ∨ (1 : Int) = 0 ∨ (1 : Int) = 1) ∧ ((0 : Int) = -1 ∨ (0 : Int) = 0 ∨ (0 : Int) = 1) :=
    ⟨Or.inr (Or.inr rfl), Or.inr (Or.inl rfl)⟩
  have n1 := nodup_genRayAux 7 b c k sq sq 0 (-1) (Or.inr (Or.inl rfl))
  have n2 := nodup_genRayAux 7 b c k sq sq 0 1 (Or.inr (Or.inr rfl))
  have n3 := nodup_genRayAux 7 b c k sq sq (-1) 0 (Or.inl (Or.inl rfl))
  have n4 := nodup_genRayAux 7 b c k sq sq 1 0 (Or.inl (Or.inr rfl))
  have n12 := nodup_append_disj n1 n2 (genRay_disj u1 u2 (Or.inr (by decide)))
  have n123 := nodup_append_disj n12 n3 (fun m hm => by
    rcases List.mem_append.mp hm with h | h
    · exact genRay_disj u1 u3 (Or.inl (by decide)) m h
    · exact genRay_disj u2 u3 (Or.inl (by decide)) m h)
  exact nodup_append_disj n123 n4 (fun m hm => by
    rcases List.mem_append.mp hm with h12 | h
    · rcases List.mem_append.mp h12 with h | h
      · exact genRay_disj u1 u4 (Or.inl (by decide)) m h
      · exact genRay_disj u2 u4 (Or.inl (by decide)) m h
    · exact genRay_disj u3 u4 (Or.inl (by decide)) m h)

private theorem nodup_genDiagMoves (b : Board) (c : Color) (k : PieceKind) (sq : Sq) :
    (genDiagMoves b c k sq).Nodup := by
  unfold genDiagMoves
  have u1 : ((-1 : Int) = -1 ∨ (-1 : Int) = 0 ∨ (-1 : Int) = 1) ∧ ((-1 : Int) = -1 ∨ (-1 : Int) = 0 ∨ (-1 : Int) = 1) :=
    ⟨Or.inl rfl, Or.inl rfl⟩
  have u2 : ((-1 : Int) = -1 ∨ (-1 : Int) = 0 ∨ (-1 : Int) = 1) ∧ ((1 : Int) = -1 ∨ (1 : Int) = 0 ∨ (1 : Int) = 1) :=
    ⟨Or.inl rfl, Or.inr (Or.inr rfl)⟩
  have u3 : ((1 : Int) = -1 ∨ (1 : Int) = 0 ∨ (1 : Int) = 1) ∧ ((-1 : Int) = -1 ∨ (-1 : Int) = 0 ∨ (-1 : Int) = 1) :=
    ⟨Or.inr (Or.inr rfl), Or.inl rfl⟩
  have u4 : ((1 : Int) = -1 ∨ (1 : Int) = 0 ∨ (1 : Int) = 1) ∧ ((1 : Int) = -1 ∨ (1 : Int) = 0 ∨ (1 : Int) = 1) :=
    ⟨Or.inr (Or.inr rfl), Or.inr (Or.inr rfl)⟩
  have n1 := nodup_genRayAux 7 b c k sq sq (-1) (-1) (Or.inl (Or.inl rfl))
  have n2 := nodup_genRayAux 7 b c k sq sq (-1) 1 (Or.inl (Or.inl rfl))
  have n3 := nodup_genRayAux 7 b c k sq sq 1 (-1) (Or.inl (Or.inr rfl))
  have n4 := nodup_genRayAux 7 b c k sq sq 1 1 (Or.inl (Or.inr rfl))
  have n12 := nodup_append_disj n1 n2 (genRay_disj u1 u2 (Or.inr (by decide)))
  have n123 := nodup_append_disj n12 n3 (fun m hm => by
    rcases List.mem_append.mp hm with h | h
    · exact genRay_disj u1 u3 (Or.inl (by decide)) m h
    · exact genRay_disj u2 u3 (Or.inl (by decide)) m h)
  exact nodup_append_disj n123 n4 (fun m hm => by
    rcases List.mem_append.mp hm with h12 | h
    · rcases List.mem_append.mp h12 with h | h
      · exact genRay_disj u1 u4 (Or.inl (by decide)) m h
      · exact genRay_disj u2 u4 (Or.inl (by decide)) m h
    · exact genRay_disj u3 u4 (Or.inr (by decide)) m h)

private theorem nodup_genKnightMoves (b : Board) (c : Color) (sq : Sq) :
    (genKnightMoves b c sq).Nodup := by
  unfold genKnightMoves
  have nd : ∀ df dr, (genStepMove b c .knight sq df dr).Nodup := nodup_genStepMove b c .knight sq
  have n12 := nodup_append_disj (nd (-2) (-1)) (nd (-2) 1) (genStepMove_disj (Or.inr (by decide)))
  have n123 := nodup_append_disj n12 (nd (-1) (-2)) (fun m hm => by
    rcases List.mem_append.mp hm with h | h <;> exact genStepMove_disj (Or.inl (by decide)) m h)
  have n1234 := nodup_append_disj n123 (nd (-1) 2) (fun m hm => by
    rcases List.mem_append.mp hm with h12 | h
    · rcases List.mem_append.mp h12 with h | h <;> exact genStepMove_disj (Or.inl (by decide)) m h
    · exact genStepMove_disj (Or.inr (by decide)) m h)
  have n12345 := nodup_append_disj n1234 (nd 1 (-2)) (fun m hm => by
    rcases List.mem_append.mp hm with h123 | h
    · rcases List.mem_append.mp h123 with h12 | h
      · rcases List.mem_append.mp h12 with h | h <;> exact genStepMove_disj (Or.inl (by decide)) m h
      · exact genStepMove_disj (Or.inl (by decide)) m h
    · exact genStepMove_disj (Or.inl (by decide)) m h)
  have n123456 := nodup_append_disj n12345 (nd 1 2) (fun m hm => by
    rcases List.mem_append.mp hm with h1234 | h
    · rcases List.mem_append.mp h1234 with h123 | h
      · rcases List.mem_append.mp h123 with h12 | h
        · rcases List.mem_append.mp h12 with h | h <;> exact genStepMove_disj (Or.inl (by decide)) m h
        · exact genStepMove_disj (Or.inl (by decide)) m h
      · exact genStepMove_disj (Or.inl (by decide)) m h
    · exact genStepMove_disj (Or.inr (by decide)) m h)
  have n1234567 := nodup_append_disj n123456 (nd 2 (-1)) (fun m hm => by
    rcases List.mem_append.mp hm with h5 | h
    · rcases List.mem_append.mp h5 with h4 | h
      · rcases List.mem_append.mp h4 with h3 | h
        · rcases List.mem_append.mp h3 with h2 | h
          · rcases List.mem_append.mp h2 with h | h <;> exact genStepMove_disj (Or.inl (by decide)) m h
          · exact genStepMove_disj (Or.inl (by decide)) m h
        · exact genStepMove_disj (Or.inl (by decide)) m h
      · exact genStepMove_disj (Or.inl (by decide)) m h
    · exact genStepMove_disj (Or.inl (by decide)) m h)
  exact nodup_append_disj n1234567 (nd 2 1) (fun m hm => by
    rcases List.mem_append.mp hm with h6 | h
    · rcases List.mem_append.mp h6 with h5 | h
      · rcases List.mem_append.mp h5 with h4 | h
        · rcases List.mem_append.mp h4 with h3 | h
          · rcases List.mem_append.mp h3 with h2 | h
            · rcases List.mem_append.mp h2 with h | h <;> exact genStepMove_disj (Or.inl (by decide)) m h
            · exact genStepMove_disj (Or.inl (by decide)) m h
          · exact genStepMove_disj (Or.inl (by decide)) m h
        · exact genStepMove_disj (Or.inl (by decide)) m h
      · exact genStepMove_disj (Or.inl (by decide)) m h
    · exact genStepMove_disj (Or.inr (by decide)) m h)

private theorem nodup_genKingMoves (b : Board) (c : Color) (sq : Sq) :
    (genKingMoves b c sq).Nodup := by
  unfold genKingMoves
  have nd : ∀ df dr, (genStepMove b c .king sq df dr).Nodup := nodup_genStepMove b c .king sq
  have n12 := nodup_append_disj (nd (-1) (-1)) (nd (-1) 1) (genStepMove_disj (Or.inr (by decide)))
  have n123 := nodup_append_disj n12 (nd 0 (-1)) (fun m hm => by
    rcases List.mem_append.mp hm with h | h <;> exact genStepMove_disj (Or.inl (by decide)) m h)
  have n1234 := nodup_append_disj n123 (nd 0 1) (fun m hm => by
    rcases List.mem_append.mp hm with h12 | h
    · rcases List.mem_append.mp h12 with h | h <;> exact genStepMove_disj (Or.inl (by decide)) m h
    · exact genStepMove_disj (Or.inr (by decide)) m h)
  have n12345 := nodup_append_disj n1234 (nd 1 (-1)) (fun m hm => by
    rcases List.mem_append.mp hm with h123 | h
    · rcases List.mem_append.mp h123 with h12 | h
      · rcases List.mem_append.mp h12 with h | h <;> exact genStepMove_disj (Or.inl (by decide)) m h
      · exact genStepMove_disj (Or.inl (by decide)) m h
    · exact genStepMove_disj (Or.inl (by decide)) m h)
  have n123456 := nodup_append_disj n12345 (nd 1 1) (fun m hm => by
    rcases List.mem_append.mp hm with h1234 | h
    · rcases List.mem_append.mp h1234 with h123 | h
      · rcases List.mem_append.mp h123 with h12 | h
        · rcases List.mem_append.mp h12 with h | h <;> exact genStepMove_disj (Or.inl (by decide)) m h
        · exact genStepMove_disj (Or.inl (by decide)) m h
      · exact genStepMove_disj (Or.inl (by decide)) m h
    · exact genStepMove_disj (Or.inr (by decide)) m h)
  have n1234567 := nodup_append_disj n123456 (nd (-1) 0) (fun m hm => by
    rcases List.mem_append.mp hm with h5 | h
    · rcases List.mem_append.mp h5 with h4 | h
      · rcases List.mem_append.mp h4 with h3 | h
        · rcases List.mem_append.mp h3 with h2 | h
          · rcases List.mem_append.mp h2 with h | h <;> exact genStepMove_disj (Or.inr (by decide)) m h
          · exact genStepMove_disj (Or.inl (by decide)) m h
        · exact genStepMove_disj (Or.inl (by decide)) m h
      · exact genStepMove_disj (Or.inl (by decide)) m h
    · exact genStepMove_disj (Or.inl (by decide)) m h)
  exact nodup_append_disj n1234567 (nd 1 0) (fun m hm => by
    rcases List.mem_append.mp hm with h6 | h
    · rcases List.mem_append.mp h6 with h5 | h
      · rcases List.mem_append.mp h5 with h4 | h
        · rcases List.mem_append.mp h4 with h3 | h
          · rcases List.mem_append.mp h3 with h2 | h
            · rcases List.mem_append.mp h2 with h | h <;> exact genStepMove_disj (Or.inl (by decide)) m h
            · exact genStepMove_disj (Or.inl (by decide)) m h
          · exact genStepMove_disj (Or.inl (by decide)) m h
        · exact genStepMove_disj (Or.inr (by decide)) m h
      · exact genStepMove_disj (Or.inr (by decide)) m h
    · exact genStepMove_disj (Or.inl (by decide)) m h)

private theorem nodup_genPawnMoves (b : Board) (c : Color) (ep : Option Sq) (sq : Sq) :
    (genPawnMoves b c ep sq).Nodup := by
  have n1 : (genPawnPush1 b c sq).Nodup := by
    unfold genPawnPush1
    cases sq.offset? 0 (pawnStepDr c) with
    | none => exact List.nodup_nil
    | some t =>
      dsimp only
      cases b.get t == none with
      | false => simp
      | true =>
        simp only [↓reduceIte]
        cases t.rank == pawnPromoRank c with
        | false => simp
        | true =>
          simp only [↓reduceIte]
          exact List.Pairwise.map _ (fun _ _ hne h => hne (RichMove.promo.inj h).2.2.1) PromoKind.all_nodup
  have n2 : (genPawnDoublePush b c sq).Nodup := by
    unfold genPawnDoublePush
    cases sq.rank == pawnStartRank c with
    | false => simp
    | true =>
      simp only [↓reduceIte]
      cases sq.offset? 0 (pawnStepDr c) with
      | none => exact List.nodup_nil
      | some mid =>
        dsimp only
        cases b.get mid == none with
        | false => simp
        | true =>
          simp only [↓reduceIte]
          cases mid.offset? 0 (pawnStepDr c) with
          | none => exact List.nodup_nil
          | some t => dsimp only; cases b.get t == none <;> simp
  have nDiag : ∀ df, (genPawnDiagCapture b c sq df).Nodup := fun df => by
    unfold genPawnDiagCapture
    cases sq.offset? df (pawnStepDr c) with
    | none => exact List.nodup_nil
    | some t =>
      dsimp only
      cases targetOk b c t true with
      | false => simp
      | true =>
        simp only [↓reduceIte]
        cases t.rank == pawnPromoRank c with
        | false => simp
        | true =>
          simp only [↓reduceIte]
          exact List.Pairwise.map _ (fun _ _ hne h => hne (RichMove.promo.inj h).2.2.1) PromoKind.all_nodup
  have nEp : ∀ df, (genPawnEpDir b c ep sq df).Nodup := fun df => by
    unfold genPawnEpDir
    cases sq.offset? df (pawnStepDr c) with
    | none => exact List.nodup_nil
    | some t => dsimp only; cases ((ep == some t) && isEpPseudoLegal b c sq t) <;> simp
  have h12 : (genPawnPush1 b c sq ++ genPawnDoublePush b c sq).Nodup :=
    nodup_append_disj n1 n2 (fun m h1 h2 => by
      rcases (mem_genPawnDoublePush_iff ..).mp h2 with ⟨_, _, rfl, _⟩
      rcases (mem_genPawnPush1_iff ..).mp h1 with ⟨_, h, _⟩ | ⟨_, _, h, _⟩ <;> cases h)
  have h34 : (genPawnDiagCapture b c sq (-1) ++ genPawnDiagCapture b c sq 1).Nodup :=
    nodup_append_disj (nDiag (-1)) (nDiag 1) (fun m hL hR => by
      rcases (mem_genPawnDiagCapture_iff ..).mp hL with ⟨t₁, rfl, ho1, _⟩ | ⟨t₁, pk₁, rfl, ho1, _⟩
      · rcases (mem_genPawnDiagCapture_iff ..).mp hR with ⟨t₂, heq, ho2, _⟩ | ⟨_, _, heq, _⟩
        · cases heq
          have h1 := (Sq.offset?_eq_some_iff.mp ho1).1
          have h2 := (Sq.offset?_eq_some_iff.mp ho2).1
          have hcontra : (-1 : Int) = 1 := Int.add_left_cancel (h1.symm.trans h2)
          cases hcontra
        · cases heq
      · rcases (mem_genPawnDiagCapture_iff ..).mp hR with ⟨_, heq, _⟩ | ⟨t₂, pk₂, heq, ho2, _⟩
        · cases heq
        · cases heq
          have h1 := (Sq.offset?_eq_some_iff.mp ho1).1
          have h2 := (Sq.offset?_eq_some_iff.mp ho2).1
          have hcontra : (-1 : Int) = 1 := Int.add_left_cancel (h1.symm.trans h2)
          cases hcontra)
  have h56 : (genPawnEpDir b c ep sq (-1) ++ genPawnEpDir b c ep sq 1).Nodup :=
    nodup_append_disj (nEp (-1)) (nEp 1) (fun m hL hR => by
      rcases (mem_genPawnEpDir_iff ..).mp hL with ⟨t₁, rfl, ho1, _⟩
      rcases (mem_genPawnEpDir_iff ..).mp hR with ⟨t₂, heq, ho2, _⟩
      cases heq
      have h1 := (Sq.offset?_eq_some_iff.mp ho1).1
      have h2 := (Sq.offset?_eq_some_iff.mp ho2).1
      have hcontra : (-1 : Int) = 1 := Int.add_left_cancel (h1.symm.trans h2)
      cases hcontra)
  have h1234 : ((genPawnPush1 b c sq ++ genPawnDoublePush b c sq) ++
      (genPawnDiagCapture b c sq (-1) ++ genPawnDiagCapture b c sq 1)).Nodup :=
    nodup_append_disj h12 h34 (fun m ha hb => by
      rcases List.mem_append.mp ha with h1 | h2
      · rcases (mem_genPawnPush1_iff ..).mp h1 with ⟨_, rfl, _⟩ | ⟨_, _, rfl, _⟩
        · rcases List.mem_append.mp hb with hd | hd <;>
            rcases (mem_genPawnDiagCapture_iff ..).mp hd with ⟨_, h, _⟩ | ⟨_, _, h, _⟩ <;> cases h
        · rcases List.mem_append.mp hb with hd | hd <;>
            rcases (mem_genPawnDiagCapture_iff ..).mp hd with ⟨_, h, _⟩ | ⟨_, _, h, _⟩ <;> cases h
      · rcases (mem_genPawnDoublePush_iff ..).mp h2 with ⟨_, _, rfl, _⟩
        rcases List.mem_append.mp hb with hd | hd <;>
          rcases (mem_genPawnDiagCapture_iff ..).mp hd with ⟨_, h, _⟩ | ⟨_, _, h, _⟩ <;> cases h)
  have hall := nodup_append_disj h1234 h56 (fun m ha hb => by
    rcases List.mem_append.mp hb with he | he <;>
    · rcases (mem_genPawnEpDir_iff ..).mp he with ⟨_, rfl, _⟩
      rcases List.mem_append.mp ha with h12' | h34'
      · rcases List.mem_append.mp h12' with h1 | h2
        · rcases (mem_genPawnPush1_iff ..).mp h1 with ⟨_, h, _⟩ | ⟨_, _, h, _⟩ <;> cases h
        · rcases (mem_genPawnDoublePush_iff ..).mp h2 with ⟨_, _, h, _⟩; cases h
      · rcases List.mem_append.mp h34' with hd | hd <;>
          rcases (mem_genPawnDiagCapture_iff ..).mp hd with ⟨_, h, _⟩ | ⟨_, _, h, _⟩ <;> cases h)
  unfold genPawnMoves
  simpa only [List.append_assoc] using hall

private theorem nodup_genPieceMoves (b : Board) (c : Color) (ep : Option Sq) (sq : Sq) :
    (genPieceMoves b c ep sq).Nodup := by
  unfold genPieceMoves
  cases b.get sq with
  | none => exact List.nodup_nil
  | some pc =>
    dsimp only
    cases hcol : pc.color == c with
    | false => simp
    | true =>
      simp only [↓reduceIte]
      cases pc.kind with
      | pawn   => exact nodup_genPawnMoves b c ep sq
      | knight => exact nodup_genKnightMoves b c sq
      | bishop => exact nodup_genDiagMoves b c .bishop sq
      | rook   => exact nodup_genOrthoMoves b c .rook sq
      | queen  =>
        refine nodup_append_disj (nodup_genOrthoMoves b c .queen sq) (nodup_genDiagMoves b c .queen sq) ?_
        intro m ho hd
        rcases (mem_genOrthoMoves_iff ..).mp ho with ⟨t₁, cap₁, rfl, hro, _⟩
        rcases (mem_genDiagMoves_iff ..).mp hd with ⟨t₂, cap₂, heq, hrd, _⟩
        cases heq
        unfold orthoReaches at hro; unfold diagReaches at hrd
        have uo : ∀ df dr, (df = 0 ∧ (dr = -1 ∨ dr = 1)) ∨ ((df = -1 ∨ df = 1) ∧ dr = 0) →
            (df = -1 ∨ df = 0 ∨ df = 1) ∧ (dr = -1 ∨ dr = 0 ∨ dr = 1) := by
          rintro _ _ (⟨rfl, rfl | rfl⟩ | ⟨rfl | rfl, rfl⟩) <;> simp
        rcases Bool.or_eq_true .. |>.mp hro with h12 | h12 <;>
        rcases Bool.or_eq_true .. |>.mp h12 with hA | hB <;>
        rcases Bool.or_eq_true .. |>.mp hrd with d12 | d12 <;>
        rcases Bool.or_eq_true .. |>.mp d12 with dA | dB <;>
        first
        | (have ⟨h1, h2⟩ := ray_dirs_disjoint (uo _ _ (Or.inl ⟨rfl, Or.inl rfl⟩)) ⟨Or.inl rfl, Or.inl rfl⟩ hA dA; cases h1)
        | (have ⟨h1, h2⟩ := ray_dirs_disjoint (uo _ _ (Or.inl ⟨rfl, Or.inl rfl⟩)) ⟨Or.inl rfl, Or.inr (Or.inr rfl)⟩ hA dB; cases h1)
        | (have ⟨h1, h2⟩ := ray_dirs_disjoint (uo _ _ (Or.inl ⟨rfl, Or.inr rfl⟩)) ⟨Or.inl rfl, Or.inl rfl⟩ hB dA; cases h1)
        | (have ⟨h1, h2⟩ := ray_dirs_disjoint (uo _ _ (Or.inl ⟨rfl, Or.inr rfl⟩)) ⟨Or.inl rfl, Or.inr (Or.inr rfl)⟩ hB dB; cases h1)
        | (have ⟨h1, h2⟩ := ray_dirs_disjoint (uo _ _ (Or.inl ⟨rfl, Or.inl rfl⟩)) ⟨Or.inr (Or.inr rfl), Or.inl rfl⟩ hA dA; cases h1)
        | (have ⟨h1, h2⟩ := ray_dirs_disjoint (uo _ _ (Or.inl ⟨rfl, Or.inl rfl⟩)) ⟨Or.inr (Or.inr rfl), Or.inr (Or.inr rfl)⟩ hA dB; cases h1)
        | (have ⟨h1, h2⟩ := ray_dirs_disjoint (uo _ _ (Or.inl ⟨rfl, Or.inr rfl⟩)) ⟨Or.inr (Or.inr rfl), Or.inl rfl⟩ hB dA; cases h1)
        | (have ⟨h1, h2⟩ := ray_dirs_disjoint (uo _ _ (Or.inl ⟨rfl, Or.inr rfl⟩)) ⟨Or.inr (Or.inr rfl), Or.inr (Or.inr rfl)⟩ hB dB; cases h1)
        | (have ⟨h1, h2⟩ := ray_dirs_disjoint (uo _ _ (Or.inr ⟨Or.inl rfl, rfl⟩)) ⟨Or.inl rfl, Or.inl rfl⟩ hA dA; cases h2)
        | (have ⟨h1, h2⟩ := ray_dirs_disjoint (uo _ _ (Or.inr ⟨Or.inl rfl, rfl⟩)) ⟨Or.inl rfl, Or.inr (Or.inr rfl)⟩ hA dB; cases h2)
        | (have ⟨h1, h2⟩ := ray_dirs_disjoint (uo _ _ (Or.inr ⟨Or.inr rfl, rfl⟩)) ⟨Or.inl rfl, Or.inl rfl⟩ hB dA; cases h2)
        | (have ⟨h1, h2⟩ := ray_dirs_disjoint (uo _ _ (Or.inr ⟨Or.inr rfl, rfl⟩)) ⟨Or.inl rfl, Or.inr (Or.inr rfl)⟩ hB dB; cases h2)
        | (have ⟨h1, h2⟩ := ray_dirs_disjoint (uo _ _ (Or.inr ⟨Or.inl rfl, rfl⟩)) ⟨Or.inr (Or.inr rfl), Or.inl rfl⟩ hA dA; cases h2)
        | (have ⟨h1, h2⟩ := ray_dirs_disjoint (uo _ _ (Or.inr ⟨Or.inl rfl, rfl⟩)) ⟨Or.inr (Or.inr rfl), Or.inr (Or.inr rfl)⟩ hA dB; cases h2)
        | (have ⟨h1, h2⟩ := ray_dirs_disjoint (uo _ _ (Or.inr ⟨Or.inr rfl, rfl⟩)) ⟨Or.inr (Or.inr rfl), Or.inl rfl⟩ hB dA; cases h2)
        | (have ⟨h1, h2⟩ := ray_dirs_disjoint (uo _ _ (Or.inr ⟨Or.inr rfl, rfl⟩)) ⟨Or.inr (Or.inr rfl), Or.inr (Or.inr rfl)⟩ hB dB; cases h2)
      | king   => exact nodup_genKingMoves b c sq

private def RichMove.fromSq? : RichMove → Option Sq
  | normal f _ _ _ => some f
  | doublePawn f _ => some f
  | enPassant f _  => some f
  | castle _ _     => none
  | promo f _ _ _  => some f

private theorem genPieceMoves_fromSq {b : Board} {c : Color} {ep : Option Sq} {sq : Sq} {m : RichMove}
    (hm : m ∈ genPieceMoves b c ep sq) : m.fromSq? = some sq := by
  unfold genPieceMoves at hm
  cases hg : b.get sq with
  | none => rw [hg] at hm; cases hm
  | some pc =>
    rw [hg] at hm; dsimp only at hm
    cases hcol : pc.color == c with
    | false => rw [hcol] at hm; simp at hm
    | true =>
      rw [hcol] at hm; simp only [↓reduceIte] at hm
      cases hk : pc.kind with
      | pawn =>
        rw [hk] at hm; dsimp only at hm
        unfold genPawnMoves at hm
        simp only [List.mem_append, mem_genPawnPush1_iff, mem_genPawnDoublePush_iff,
          mem_genPawnDiagCapture_iff, mem_genPawnEpDir_iff] at hm
        rcases hm with (((((⟨_, rfl, _⟩ | ⟨_, _, rfl, _⟩) | ⟨_, _, rfl, _⟩) |
          (⟨_, rfl, _⟩ | ⟨_, _, rfl, _⟩)) | (⟨_, rfl, _⟩ | ⟨_, _, rfl, _⟩)) |
          ⟨_, rfl, _⟩) | ⟨_, rfl, _⟩ <;> rfl
      | knight => rw [hk] at hm; dsimp only at hm; rcases (mem_genKnightMoves_iff ..).mp hm with ⟨_, _, rfl, _⟩; rfl
      | bishop => rw [hk] at hm; dsimp only at hm; rcases (mem_genDiagMoves_iff ..).mp hm with ⟨_, _, rfl, _⟩; rfl
      | rook   => rw [hk] at hm; dsimp only at hm; rcases (mem_genOrthoMoves_iff ..).mp hm with ⟨_, _, rfl, _⟩; rfl
      | queen  =>
        rw [hk] at hm; dsimp only at hm
        rcases List.mem_append.mp hm with h1 | h2
        · rcases (mem_genOrthoMoves_iff ..).mp h1 with ⟨_, _, rfl, _⟩; rfl
        · rcases (mem_genDiagMoves_iff ..).mp h2 with ⟨_, _, rfl, _⟩; rfl
      | king   => rw [hk] at hm; dsimp only at hm; rcases (mem_genKingMoves_iff ..).mp hm with ⟨_, _, rfl, _⟩; rfl

private theorem nodup_flatMap_genPieceMoves (b : Board) (c : Color) (ep : Option Sq) :
    ∀ (l : List Sq), l.Nodup → (l.flatMap (fun sq => genPieceMoves b c ep sq)).Nodup := by
  intro l
  induction l with
  | nil => intro _; exact List.nodup_nil
  | cons sq rest ih =>
    intro hnd
    have ⟨hsq, hrest⟩ := List.nodup_cons.mp hnd
    rw [List.flatMap_cons]
    refine nodup_append_disj (nodup_genPieceMoves b c ep sq) (ih hrest) ?_
    intro m hm1 hm2
    rcases List.mem_flatMap.mp hm2 with ⟨sq', hsq', hm'⟩
    have h1 := genPieceMoves_fromSq hm1
    have h2 := genPieceMoves_fromSq hm'
    have heq : sq = sq' := Option.some.inj (h1.symm.trans h2)
    exact hsq (heq ▸ hsq')

/-- **Duplicate-Freedom of `legalMoves`:** every legal move is generated at most once. -/
theorem legalMoves_nodup (p : FidePos) : (legalMoves p).Nodup := by
  unfold legalMoves pseudoLegalMoves
  apply List.Pairwise.filter
  refine nodup_append_disj (nodup_flatMap_genPieceMoves p.placement p.turn p.ep Sq.all Sq.all_nodup) ?_ ?_
  · unfold genCastleMoves
    cases castlePseudoLegal p.placement p.turn p.rights p.turn .kingside <;>
    cases castlePseudoLegal p.placement p.turn p.rights p.turn .queenside <;>
      simp [List.nodup_cons]
  · intro m hm1 hm2
    rcases List.mem_flatMap.mp hm1 with ⟨sq, _, hpm⟩
    have hf := genPieceMoves_fromSq hpm
    unfold genCastleMoves at hm2
    cases hK : castlePseudoLegal p.placement p.turn p.rights p.turn .kingside <;>
    cases hQ : castlePseudoLegal p.placement p.turn p.rights p.turn .queenside <;>
      simp [hK, hQ] at hm2
    all_goals first | (subst hm2; cases hf) | (rcases hm2 with rfl | rfl <;> cases hf)

/-!
## 7. Exact Progress & Castling-Transfer Lemmas for `fideChessRules : ChessRules`
-/

private theorem castle_rights_le {b : Board} {c : Color} {cr : Rights} {col : Color} {side : CastleSide}
    (h : castlePseudoLegal b c cr col side = true) :
    (RichMove.castle col side).usedRights ≤ cr := by
  unfold castlePseudoLegal at h
  cases col <;> cases side <;>
    dsimp only [RichMove.usedRights, LE.le, Rights.sub] at h ⊢ <;>
    simp only [Bool.and_eq_true] at h
  · exact ⟨fun _ => h.2.1.1.1.1.1.1.1, (fun x => by cases x), (fun x => by cases x), (fun x => by cases x)⟩
  · exact ⟨(fun x => by cases x), fun _ => h.2.1.1.1.1.1.1.1.1, (fun x => by cases x), (fun x => by cases x)⟩
  · exact ⟨(fun x => by cases x), (fun x => by cases x), fun _ => h.2.1.1.1.1.1.1.1, (fun x => by cases x)⟩
  · exact ⟨(fun x => by cases x), (fun x => by cases x), (fun x => by cases x), fun _ => h.2.1.1.1.1.1.1.1.1⟩

private theorem castle_transfer {b : Board} {c : Color} {cr cr' : Rights} {col : Color} {side : CastleSide}
    (h : castlePseudoLegal b c cr col side = true)
    (hle : (RichMove.castle col side).usedRights ≤ cr') :
    castlePseudoLegal b c cr' col side = true := by
  unfold castlePseudoLegal at h ⊢
  cases col <;> cases side <;>
    dsimp only [RichMove.usedRights, LE.le, Rights.sub] at h hle ⊢ <;>
    simp only [Bool.and_eq_true] at h ⊢
  · exact ⟨h.1, ⟨⟨⟨⟨⟨⟨⟨hle.1 rfl, h.2.1.1.1.1.1.1.2⟩, h.2.1.1.1.1.1.2⟩, h.2.1.1.1.1.2⟩,
      h.2.1.1.1.2⟩, h.2.1.1.2⟩, h.2.1.2⟩, h.2.2⟩⟩
  · exact ⟨h.1, ⟨⟨⟨⟨⟨⟨⟨⟨hle.2.1 rfl, h.2.1.1.1.1.1.1.1.2⟩, h.2.1.1.1.1.1.1.2⟩, h.2.1.1.1.1.1.2⟩,
      h.2.1.1.1.1.2⟩, h.2.1.1.1.2⟩, h.2.1.1.2⟩, h.2.1.2⟩, h.2.2⟩⟩
  · exact ⟨h.1, ⟨⟨⟨⟨⟨⟨⟨hle.2.2.1 rfl, h.2.1.1.1.1.1.1.2⟩, h.2.1.1.1.1.1.2⟩, h.2.1.1.1.1.2⟩,
      h.2.1.1.1.2⟩, h.2.1.1.2⟩, h.2.1.2⟩, h.2.2⟩⟩
  · exact ⟨h.1, ⟨⟨⟨⟨⟨⟨⟨⟨hle.2.2.2 rfl, h.2.1.1.1.1.1.1.1.2⟩, h.2.1.1.1.1.1.1.2⟩, h.2.1.1.1.1.1.2⟩,
      h.2.1.1.1.1.2⟩, h.2.1.1.1.2⟩, h.2.1.1.2⟩, h.2.1.2⟩, h.2.2⟩⟩

private theorem castle_false_of_inCheck {b : Board} {c : Color} {cr : Rights}
    {col : Color} {side : CastleSide} (hc : inCheck b c = true) :
    castlePseudoLegal b c cr col side = false := by
  unfold castlePseudoLegal
  cases c <;> cases col <;> cases side <;> first | rfl | simp [hc]

private theorem fide_step_rights {s s' : FidePos} {m : RichMove}
    (h : LegalMoveStep s m s') :
    m.usedRights ≤ s.rights ∧ s'.rights = Rights.inter s.rights m.keepMask := by
  refine ⟨?_, by rw [h.2]; rfl⟩
  have hps := (Bool.and_eq_true .. |>.mp h.1).1
  cases m with
  | normal _ _ _ _ => exact Rights.empty_sub s.rights
  | doublePawn _ _ => exact Rights.empty_sub s.rights
  | enPassant _ _  => exact Rights.empty_sub s.rights
  | castle col side => exact castle_rights_le hps
  | promo _ _ _ _  => exact Rights.empty_sub s.rights

private theorem fide_step_transfer {s s' t : FidePos} {m : RichMove}
    (h : LegalMoveStep s m s')
    (hpl : t.placement = s.placement)
    (hturn : t.turn = s.turn)
    (hrights : m.usedRights ≤ t.rights)
    (hep : m.isEpCapture = true → t.ep = s.ep) :
    LegalMoveStep t m { s' with rights := Rights.inter t.rights m.keepMask } := by
  have ⟨hps, hchk⟩ := Bool.and_eq_true .. |>.mp h.1
  have hps_t : isPseudoLegal t.placement t.turn t.rights t.ep m = true := by
    rw [hpl, hturn]
    cases m with
    | normal _ _ _ _ => exact hps
    | doublePawn _ _ => exact hps
    | enPassant _ _ =>
      have heq := hep rfl
      rw [heq]; exact hps
    | castle col side => exact castle_transfer hps hrights
    | promo _ _ _ _ => exact hps
  have hchk_t : !inCheck (applyBoard t.placement t.turn m) t.turn = true := by
    rw [hpl, hturn]; exact hchk
  refine ⟨(Bool.and_eq_true ..).mpr ⟨hps_t, hchk_t⟩, ?_⟩
  rw [h.2]
  unfold applyMove
  simp only [hpl, hturn]

private theorem fide_legal_step_not_mate {s s' : FidePos} {m : RichMove}
    (h : LegalMoveStep s m s') : ¬ (isCheckmate s = true) := by
  intro hm
  have hempty := (Bool.and_eq_true .. |>.mp hm).2
  have hall := (legalMoves_isEmpty_iff s).mp hempty
  have hfalse := hall m
  rw [h.1] at hfalse
  cases hfalse

private theorem fide_mate_transfer {s t : FidePos}
    (hm : isCheckmate s = true)
    (hpl : t.placement = s.placement)
    (hturn : t.turn = s.turn)
    (hep : t.ep = s.ep) :
    isCheckmate t = true := by
  have ⟨hchk, hempty⟩ := Bool.and_eq_true .. |>.mp hm
  have hall := (legalMoves_isEmpty_iff s).mp hempty
  have hchk_t : inCheck t.placement t.turn = true := by rw [hpl, hturn]; exact hchk
  have hempty_t : (legalMoves t).isEmpty = true := by
    apply (legalMoves_isEmpty_iff t).mpr
    intro m
    cases m with
    | castle col side =>
      unfold isLegalMove isPseudoLegal; dsimp only
      rw [castle_false_of_inCheck hchk_t]; rfl
    | normal f to k cap =>
      have h0 := hall (.normal f to k cap)
      unfold isLegalMove isPseudoLegal at h0 ⊢
      rw [hpl, hturn]; exact h0
    | doublePawn f to =>
      have h0 := hall (.doublePawn f to)
      unfold isLegalMove isPseudoLegal at h0 ⊢
      rw [hpl, hturn]; exact h0
    | enPassant f to =>
      have h0 := hall (.enPassant f to)
      unfold isLegalMove isPseudoLegal at h0 ⊢
      rw [hpl, hturn, hep]; exact h0
    | promo f to pk cap =>
      have h0 := hall (.promo f to pk cap)
      unfold isLegalMove isPseudoLegal at h0 ⊢
      rw [hpl, hturn]; exact h0
  exact (Bool.and_eq_true ..).mpr ⟨hchk_t, hempty_t⟩

/-!
### Exact Progress Monotonicity (`M8` Lemma 3.1) for All Concrete 8×8 FIDE Moves
-/

private theorem knightStep_ne {f t : Sq} (h : knightStep f t = true) : f ≠ t := by
  unfold knightStep at h
  simp only [Bool.or_eq_true, beq_iff_eq] at h
  rcases h with (((ho | ho) | (ho | ho)) | (ho | ho)) | (ho | ho) <;>
    exact (Sq.offset?_ne_self ho (Or.inl (by decide))).symm

private theorem kingStep_ne {f t : Sq} (h : kingStep f t = true) : f ≠ t := by
  unfold kingStep at h
  simp only [Bool.or_eq_true, beq_iff_eq] at h
  rcases h with (((ho | ho) | (ho | ho)) | (ho | ho)) | (ho | ho) <;>
    first
    | exact (Sq.offset?_ne_self ho (Or.inl (by decide))).symm
    | exact (Sq.offset?_ne_self ho (Or.inr (by decide))).symm

private theorem orthoReaches_ne {b : Board} {f t : Sq} (h : orthoReaches b f t = true) : f ≠ t := by
  unfold orthoReaches rayReaches at h
  rcases Bool.or_eq_true .. |>.mp h with h12 | h12 <;>
  rcases Bool.or_eq_true .. |>.mp h12 with h1 | h2
  · exact (rayReachesAux_ne_self h1 (Or.inr (Or.inl rfl))).symm
  · exact (rayReachesAux_ne_self h2 (Or.inr (Or.inr rfl))).symm
  · exact (rayReachesAux_ne_self h1 (Or.inl (Or.inl rfl))).symm
  · exact (rayReachesAux_ne_self h2 (Or.inl (Or.inr rfl))).symm

private theorem diagReaches_ne {b : Board} {f t : Sq} (h : diagReaches b f t = true) : f ≠ t := by
  unfold diagReaches rayReaches at h
  rcases Bool.or_eq_true .. |>.mp h with h12 | h12 <;>
  rcases Bool.or_eq_true .. |>.mp h12 with h1 | h2
  · exact (rayReachesAux_ne_self h1 (Or.inl (Or.inl rfl))).symm
  · exact (rayReachesAux_ne_self h2 (Or.inl (Or.inl rfl))).symm
  · exact (rayReachesAux_ne_self h1 (Or.inl (Or.inr rfl))).symm
  · exact (rayReachesAux_ne_self h2 (Or.inl (Or.inr rfl))).symm

private theorem pawnMoveGeom_ne {c : Color} {f t : Sq} {cap : Bool}
    (h : pawnMoveGeom c f t cap = true) : f ≠ t := by
  have hdr : pawnStepDr c ≠ 0 := by cases c <;> decide
  cases cap with
  | false =>
    unfold pawnMoveGeom at h
    exact (Sq.offset?_ne_self (beq_iff_eq.mp h) (Or.inr hdr)).symm
  | true =>
    unfold pawnMoveGeom at h
    rcases Bool.or_eq_true .. |>.mp h with hL | hR
    · exact (Sq.offset?_ne_self (beq_iff_eq.mp hL) (Or.inr hdr)).symm
    · exact (Sq.offset?_ne_self (beq_iff_eq.mp hR) (Or.inr hdr)).symm

private theorem pawn_push1_adv_lt {c : Color} {f t : Sq}
    (ho : f.offset? 0 (pawnStepDr c) = some t) :
    pawnAdvWeight f.rank (some ⟨c, .pawn⟩) < pawnAdvWeight t.rank (some ⟨c, .pawn⟩) := by
  have hr := (Sq.offset?_eq_some_iff.mp ho).2
  cases c with
  | white =>
    dsimp only [pawnAdvWeight, pawnStepDr] at hr ⊢
    have hnat : t.rank.toNat = f.rank.toNat + 1 := Int.ofNat.inj hr
    rw [hnat]
    exact Nat.lt_succ_self f.rank.toNat
  | black =>
    dsimp only [pawnAdvWeight, pawnStepDr] at hr ⊢
    have hle : f.rank.toNat ≤ 7 := Nat.le_of_lt_succ f.rank.toNat_lt
    have hadd : (t.rank.toNat : Int) + 1 = (f.rank.toNat : Int) := by
      rw [hr, Int.add_assoc]; simp
    have hnat : t.rank.toNat + 1 = f.rank.toNat := Int.ofNat.inj hadd
    have hlt : t.rank.toNat < f.rank.toNat := hnat ▸ Nat.lt_succ_self t.rank.toNat
    exact Nat.sub_lt_sub_left (Nat.lt_of_lt_of_le hlt hle) hlt

private theorem targetOk_true_some {b : Board} {c : Color} {t : Sq}
    (h : targetOk b c t true = true) : ∃ q, b.get t = some q := by
  unfold targetOk at h
  cases hg : b.get t with
  | none => rw [hg] at h; cases h
  | some q => exact ⟨q, rfl⟩

private theorem progress_lt_of_capture {b : Board} {f t : Sq} {p_src p_dst p_new : Piece}
    (hne : f ≠ t) (hsrc : b.get f = some p_src) (hdst : b.get t = some p_dst) :
    b.progressNat < ((b.set f none).set t (some p_new)).progressNat := by
  apply Board.progressNat_lt_of_pieceCount_lt
  have hpc := Board.pieceCount_move b hne (some p_new)
  rw [hsrc, hdst] at hpc
  have h1 : pieceWeight (some p_src) = 1 := rfl
  have h2 : pieceWeight (some p_dst) = 1 := rfl
  have h3 : pieceWeight (some p_new) = 1 := rfl
  rw [h1, h2, h3] at hpc
  have hsucc : ((b.set f none).set t (some p_new)).pieceCount + 1 = b.pieceCount :=
    Nat.add_right_cancel hpc
  exact hsucc ▸ Nat.lt_succ_self _

private theorem sumCells_castle_eq (w : Rank → Option Piece → Nat) (b : Board)
    (kFrom rFrom kTo rTo : Sq) {king rook : Piece}
    (h0 : ∀ r, w r none = 0)
    (hk : w kFrom.rank (some king) = w kTo.rank (some king))
    (hr : w rFrom.rank (some rook) = w rTo.rank (some rook))
    (h12 : kFrom ≠ rFrom) (h13 : kFrom ≠ kTo) (h14 : kFrom ≠ rTo)
    (h23 : rFrom ≠ kTo) (h24 : rFrom ≠ rTo) (h34 : kTo ≠ rTo)
    (hgk : b.get kFrom = some king) (hgr : b.get rFrom = some rook)
    (hgkt : b.get kTo = none) (hgrt : b.get rTo = none) :
    ((((b.set kFrom none).set rFrom none).set kTo (some king)).set rTo (some rook)).sumCells w =
    b.sumCells w := by
  let b1 := b.set kFrom none
  let b2 := b1.set rFrom none
  let b3 := b2.set kTo (some king)
  let b4 := b3.set rTo (some rook)
  have s1 := Board.sumCells_set w b kFrom none
  rw [hgk, h0, Nat.add_zero] at s1
  have s2 := Board.sumCells_set w b1 rFrom none
  have hgr1 : b1.get rFrom = some rook := by rw [Board.get_set_ne b h12]; exact hgr
  rw [hgr1, h0, Nat.add_zero] at s2
  have s3 := Board.sumCells_set w b2 kTo (some king)
  have hgkt2 : b2.get kTo = none := by
    rw [Board.get_set_ne b1 h23, Board.get_set_ne b h13]; exact hgkt
  rw [hgkt2, h0, Nat.add_zero] at s3
  have s4 := Board.sumCells_set w b3 rTo (some rook)
  have hgrt3 : b3.get rTo = none := by
    rw [Board.get_set_ne b2 h34, Board.get_set_ne b1 h24, Board.get_set_ne b h14]; exact hgrt
  rw [hgrt3, h0, Nat.add_zero] at s4
  -- b4.sumCells w = b3 + wr = (b2 + wk) + wr = (b2 + wr) + wk = b1 + wk = b
  have eq1 : b4.sumCells w = b2.sumCells w + w kTo.rank (some king) + w rTo.rank (some rook) := by
    rw [s4, s3]
  rw [← hk, ← hr] at eq1
  rw [eq1, Nat.add_assoc, Nat.add_comm (w kFrom.rank (some king)) (w rFrom.rank (some rook)),
      ← Nat.add_assoc, s2, s1]

private theorem progress_of_legalMoveStep {s s' : FidePos} {m : RichMove}
    (h : LegalMoveStep s m s') :
    s.placement.progressNat ≤ s'.placement.progressNat ∧
    (m.isReset = true → s.placement.progressNat < s'.placement.progressNat) := by
  have hps := (Bool.and_eq_true .. |>.mp h.1).1
  have hb' : s'.placement = applyBoard s.placement s.turn m := by rw [h.2]; rfl
  rw [hb']
  cases m with
  | normal f t k cap =>
    unfold isPseudoLegal at hps
    have ⟨h12, hgeom⟩ := Bool.and_eq_true .. |>.mp hps
    have ⟨hgetb, htok⟩ := Bool.and_eq_true .. |>.mp h12
    have hget : s.placement.get f = some ⟨s.turn, k⟩ := beq_iff_eq.mp hgetb
    have hne : f ≠ t := by
      cases k with
      | pawn => exact pawnMoveGeom_ne (Bool.and_eq_true .. |>.mp hgeom).2
      | knight => exact knightStep_ne hgeom
      | bishop => exact diagReaches_ne hgeom
      | rook => exact orthoReaches_ne hgeom
      | queen =>
        rcases Bool.or_eq_true .. |>.mp hgeom with ho | hd
        · exact orthoReaches_ne ho
        · exact diagReaches_ne hd
      | king => exact kingStep_ne hgeom
    cases cap with
    | true =>
      rcases targetOk_true_some htok with ⟨q, hqt⟩
      have hlt : s.placement.progressNat < (applyBoard s.placement s.turn (.normal f t k true)).progressNat :=
        progress_lt_of_capture hne hget hqt
      exact ⟨Nat.le_of_lt hlt, fun _ => hlt⟩
    | false =>
      have hqt : s.placement.get t = none := beq_iff_eq.mp htok
      have hpc : (applyBoard s.placement s.turn (.normal f t k false)).pieceCount = s.placement.pieceCount := by
        have hm := Board.pieceCount_move s.placement hne (some ⟨s.turn, k⟩)
        rw [hget, hqt] at hm
        change _ + 1 + 0 = _ + 1 at hm
        rw [Nat.add_zero] at hm
        exact Nat.add_right_cancel hm
      have hpw : (applyBoard s.placement s.turn (.normal f t k false)).pawnCount = s.placement.pawnCount := by
        have hm := Board.pawnCount_move s.placement hne (some ⟨s.turn, k⟩)
        rw [hget, hqt] at hm
        have h0 : pawnWeight none = 0 := rfl
        rw [h0, Nat.add_zero] at hm
        exact Nat.add_right_cancel hm
      have hnonpawn : ∀ (hnp : k ≠ .pawn),
          s.placement.progressNat ≤ (applyBoard s.placement s.turn (.normal f t k false)).progressNat ∧
          ((RichMove.normal f t k false).isReset = true →
            s.placement.progressNat < (applyBoard s.placement s.turn (.normal f t k false)).progressNat) := by
        intro hnp
        have hpa : (applyBoard s.placement s.turn (.normal f t k false)).pawnAdvance =
            s.placement.pawnAdvance := by
          have hm := Board.pawnAdvance_move s.placement hne (some ⟨s.turn, k⟩)
          rw [hget, hqt] at hm
          have h0f : pawnAdvWeight f.rank (some ⟨s.turn, k⟩) = 0 := by cases k <;> first | exact absurd rfl hnp | rfl
          have h0t : pawnAdvWeight t.rank (some ⟨s.turn, k⟩) = 0 := by cases k <;> first | exact absurd rfl hnp | rfl
          have h0n : pawnAdvWeight t.rank none = 0 := rfl
          simp only [h0f, h0t, h0n, Nat.add_zero] at hm
          exact hm
        refine ⟨Board.progressNat_le (Nat.le_of_eq hpc) (Nat.le_of_eq hpw) (Nat.le_of_eq hpa.symm),
          fun hr => by cases k <;> first | exact absurd rfl hnp | cases hr⟩
      cases k with
      | pawn =>
        have hpg := (Bool.and_eq_true .. |>.mp hgeom).2
        unfold pawnMoveGeom at hpg
        have ho : f.offset? 0 (pawnStepDr s.turn) = some t := beq_iff_eq.mp hpg
        have hadv_lt : pawnAdvWeight f.rank (some ⟨s.turn, .pawn⟩) <
            pawnAdvWeight t.rank (some ⟨s.turn, .pawn⟩) := pawn_push1_adv_lt ho
        have hm := Board.pawnAdvance_move s.placement hne (some ⟨s.turn, .pawn⟩)
        rw [hget, hqt] at hm
        have h0 : pawnAdvWeight t.rank none = 0 := rfl
        rw [h0, Nat.add_zero] at hm
        have hpa_lt : s.placement.pawnAdvance <
            (applyBoard s.placement s.turn (.normal f t .pawn false)).pawnAdvance := by
          have hsum : s.placement.pawnAdvance + pawnAdvWeight f.rank (some ⟨s.turn, .pawn⟩) <
              (applyBoard s.placement s.turn (.normal f t .pawn false)).pawnAdvance +
                pawnAdvWeight f.rank (some ⟨s.turn, .pawn⟩) := by
            unfold applyBoard; rw [hm]
            exact Nat.add_lt_add_left hadv_lt s.placement.pawnAdvance
          exact Nat.lt_of_add_lt_add_right hsum
        have hlt := Board.progressNat_lt_of_pawnAdvance_lt (Nat.le_of_eq hpc) (Nat.le_of_eq hpw) hpa_lt
        exact ⟨Nat.le_of_lt hlt, fun _ => hlt⟩
      | knight => exact hnonpawn (by decide)
      | bishop => exact hnonpawn (by decide)
      | rook   => exact hnonpawn (by decide)
      | queen  => exact hnonpawn (by decide)
      | king   => exact hnonpawn (by decide)
  | doublePawn f t =>
    unfold isPseudoLegal at hps
    have ⟨h12, hmid⟩ := Bool.and_eq_true .. |>.mp hps
    have ⟨hgetb, hsrb⟩ := Bool.and_eq_true .. |>.mp h12
    have hget : s.placement.get f = some ⟨s.turn, .pawn⟩ := beq_iff_eq.mp hgetb
    have hsr : f.rank = pawnStartRank s.turn := beq_iff_eq.mp hsrb
    cases ho1 : f.offset? 0 (pawnStepDr s.turn) with
    | none => rw [ho1] at hmid; cases hmid
    | some mid =>
      rw [ho1] at hmid
      have ⟨h34, hgtb⟩ := Bool.and_eq_true .. |>.mp hmid
      have ⟨_, ho2b⟩ := Bool.and_eq_true .. |>.mp h34
      have hqt : s.placement.get t = none := beq_iff_eq.mp hgtb
      have ho2 : mid.offset? 0 (pawnStepDr s.turn) = some t := beq_iff_eq.mp ho2b
      have hmid_adv := pawn_push1_adv_lt ho1
      have ht_adv := pawn_push1_adv_lt ho2
      have hadv_lt : pawnAdvWeight f.rank (some ⟨s.turn, .pawn⟩) <
          pawnAdvWeight t.rank (some ⟨s.turn, .pawn⟩) := Nat.lt_trans hmid_adv ht_adv
      have hne : f ≠ t := by
        intro heq; subst heq
        exact Nat.lt_irrefl _ hadv_lt
      have hpc : (applyBoard s.placement s.turn (.doublePawn f t)).pieceCount = s.placement.pieceCount := by
        have hm := Board.pieceCount_move s.placement hne (some ⟨s.turn, .pawn⟩)
        rw [hget, hqt] at hm
        change _ + 1 + 0 = _ + 1 at hm
        rw [Nat.add_zero] at hm
        exact Nat.add_right_cancel hm
      have hpw : (applyBoard s.placement s.turn (.doublePawn f t)).pawnCount = s.placement.pawnCount := by
        have hm := Board.pawnCount_move s.placement hne (some ⟨s.turn, .pawn⟩)
        rw [hget, hqt] at hm
        change _ + 1 + 0 = _ + 1 at hm
        rw [Nat.add_zero] at hm
        exact Nat.add_right_cancel hm
      have hm := Board.pawnAdvance_move s.placement hne (some ⟨s.turn, .pawn⟩)
      rw [hget, hqt] at hm
      have h0 : pawnAdvWeight t.rank none = 0 := rfl
      rw [h0, Nat.add_zero] at hm
      have hpa_lt : s.placement.pawnAdvance <
          (applyBoard s.placement s.turn (.doublePawn f t)).pawnAdvance := by
        have hsum : s.placement.pawnAdvance + pawnAdvWeight f.rank (some ⟨s.turn, .pawn⟩) <
            (applyBoard s.placement s.turn (.doublePawn f t)).pawnAdvance +
              pawnAdvWeight f.rank (some ⟨s.turn, .pawn⟩) := by
          unfold applyBoard; rw [hm]
          exact Nat.add_lt_add_left hadv_lt s.placement.pawnAdvance
        exact Nat.lt_of_add_lt_add_right hsum
      have hlt := Board.progressNat_lt_of_pawnAdvance_lt (Nat.le_of_eq hpc) (Nat.le_of_eq hpw) hpa_lt
      exact ⟨Nat.le_of_lt hlt, fun _ => hlt⟩
  | enPassant f t =>
    unfold isPseudoLegal at hps
    have hepp := (Bool.and_eq_true .. |>.mp hps).2
    unfold isEpPseudoLegal at hepp
    have h1 := (Bool.and_eq_true .. |>.mp hepp).1
    have hcap : s.placement.get ⟨t.file, f.rank⟩ = some ⟨s.turn.flip, .pawn⟩ :=
      beq_iff_eq.mp (Bool.and_eq_true .. |>.mp hepp).2
    have h2 := (Bool.and_eq_true .. |>.mp h1).1
    have hqt : s.placement.get t = none := beq_iff_eq.mp (Bool.and_eq_true .. |>.mp h1).2
    have h3 := (Bool.and_eq_true .. |>.mp h2).1
    have hget : s.placement.get f = some ⟨s.turn, .pawn⟩ := beq_iff_eq.mp (Bool.and_eq_true .. |>.mp h2).2
    have hoff := (Bool.and_eq_true .. |>.mp h3).2
    have hne_ft : f ≠ t := by
      have hdr : pawnStepDr s.turn ≠ 0 := by cases s.turn <;> decide
      rcases Bool.or_eq_true .. |>.mp hoff with hL | hR
      · exact (Sq.offset?_ne_self (beq_iff_eq.mp hL) (Or.inr hdr)).symm
      · exact (Sq.offset?_ne_self (beq_iff_eq.mp hR) (Or.inr hdr)).symm
    have hne_f_cap : f ≠ ⟨t.file, f.rank⟩ := by
      intro heq
      have hfeq : f.file = t.file := by rw [heq]
      rcases Bool.or_eq_true .. |>.mp hoff with hL | hR
      · have hf1 := (Sq.offset?_eq_some_iff.mp (beq_iff_eq.mp hL)).1
        rw [← hfeq] at hf1
        have h0 : (0 : Int) = -1 := Int.add_left_cancel ((Int.add_zero _).trans hf1)
        cases h0
      · have hf1 := (Sq.offset?_eq_some_iff.mp (beq_iff_eq.mp hR)).1
        rw [← hfeq] at hf1
        have h0 : (0 : Int) = 1 := Int.add_left_cancel ((Int.add_zero _).trans hf1)
        cases h0
    have hne_cap_t : (⟨t.file, f.rank⟩ : Sq) ≠ t := by
      intro heq
      have hreq : f.rank = t.rank := by rw [← heq]
      have hdr : pawnStepDr s.turn ≠ 0 := by cases s.turn <;> decide
      rcases Bool.or_eq_true .. |>.mp hoff with hL | hR
      · have hr1 := (Sq.offset?_eq_some_iff.mp (beq_iff_eq.mp hL)).2
        rw [← hreq] at hr1
        exact hdr (Int.add_left_cancel ((Int.add_zero _).trans hr1)).symm
      · have hr1 := (Sq.offset?_eq_some_iff.mp (beq_iff_eq.mp hR)).2
        rw [← hreq] at hr1
        exact hdr (Int.add_left_cancel ((Int.add_zero _).trans hr1)).symm
    have hlt : s.placement.progressNat <
        (applyBoard s.placement s.turn (.enPassant f t)).progressNat := by
      apply Board.progressNat_lt_of_pieceCount_lt
      unfold applyBoard
      let capSq : Sq := ⟨t.file, f.rank⟩
      let b1 := s.placement.set f none
      let b2 := b1.set capSq none
      let b3 := b2.set t (some ⟨s.turn, .pawn⟩)
      have s1 := Board.pieceCount_set s.placement f none
      rw [hget] at s1; change b1.pieceCount + 1 = s.placement.pieceCount + 0 at s1
      rw [Nat.add_zero] at s1
      have s2 := Board.pieceCount_set b1 capSq none
      have hcap1 : b1.get capSq = some ⟨s.turn.flip, .pawn⟩ := by
        rw [Board.get_set_ne s.placement hne_f_cap]; exact hcap
      rw [hcap1] at s2; change b2.pieceCount + 1 = b1.pieceCount + 0 at s2
      rw [Nat.add_zero] at s2
      have s3 := Board.pieceCount_set b2 t (some ⟨s.turn, .pawn⟩)
      have hqt2 : b2.get t = none := by
        rw [Board.get_set_ne b1 hne_cap_t, Board.get_set_ne s.placement hne_ft]; exact hqt
      rw [hqt2] at s3; change b3.pieceCount + 0 = b2.pieceCount + 1 at s3
      rw [Nat.add_zero] at s3
      have hsucc : b3.pieceCount + 1 = s.placement.pieceCount := by
        rw [s3, s2, s1, Nat.add_zero]
      exact hsucc ▸ Nat.lt_succ_self b3.pieceCount
    exact ⟨Nat.le_of_lt hlt, fun _ => hlt⟩
  | castle col side =>
    have heq : (applyBoard s.placement s.turn (.castle col side)).progressNat = s.placement.progressNat := by
      unfold isPseudoLegal castlePseudoLegal at hps
      cases col <;> cases side <;>
        simp only [Bool.and_eq_true, beq_iff_eq] at hps
      · -- white kingside
        have hgk := hps.2.1.1.1.1.1.1.2
        have hgr := hps.2.1.1.1.1.1.2
        have hgf := hps.2.1.1.1.1.2
        have hgg := hps.2.1.1.1.2
        have hpc := sumCells_castle_eq (fun _ q => pieceWeight q) s.placement Sq.e1 Sq.h1 Sq.g1 Sq.f1 (fun _ => rfl) rfl rfl
          (by decide) (by decide) (by decide) (by decide) (by decide) (by decide) hgk hgr hgg hgf
        have hpw := sumCells_castle_eq (fun _ q => pawnWeight q) s.placement Sq.e1 Sq.h1 Sq.g1 Sq.f1 (fun _ => rfl) rfl rfl
          (by decide) (by decide) (by decide) (by decide) (by decide) (by decide) hgk hgr hgg hgf
        have hpa := sumCells_castle_eq pawnAdvWeight s.placement Sq.e1 Sq.h1 Sq.g1 Sq.f1 (fun _ => rfl) rfl rfl
          (by decide) (by decide) (by decide) (by decide) (by decide) (by decide) hgk hgr hgg hgf
        unfold Board.progressNat applyBoard Board.pieceCount Board.pawnCount Board.pawnAdvance
        rw [hpc, hpw, hpa]
      · -- white queenside
        have hgk := hps.2.1.1.1.1.1.1.1.2
        have hgr := hps.2.1.1.1.1.1.1.2
        have hgd := hps.2.1.1.1.1.1.2
        have hgc := hps.2.1.1.1.1.2
        have hpc := sumCells_castle_eq (fun _ q => pieceWeight q) s.placement Sq.e1 Sq.a1 Sq.c1 Sq.d1 (fun _ => rfl) rfl rfl
          (by decide) (by decide) (by decide) (by decide) (by decide) (by decide) hgk hgr hgc hgd
        have hpw := sumCells_castle_eq (fun _ q => pawnWeight q) s.placement Sq.e1 Sq.a1 Sq.c1 Sq.d1 (fun _ => rfl) rfl rfl
          (by decide) (by decide) (by decide) (by decide) (by decide) (by decide) hgk hgr hgc hgd
        have hpa := sumCells_castle_eq pawnAdvWeight s.placement Sq.e1 Sq.a1 Sq.c1 Sq.d1 (fun _ => rfl) rfl rfl
          (by decide) (by decide) (by decide) (by decide) (by decide) (by decide) hgk hgr hgc hgd
        unfold Board.progressNat applyBoard Board.pieceCount Board.pawnCount Board.pawnAdvance
        rw [hpc, hpw, hpa]
      · -- black kingside
        have hgk := hps.2.1.1.1.1.1.1.2
        have hgr := hps.2.1.1.1.1.1.2
        have hgf := hps.2.1.1.1.1.2
        have hgg := hps.2.1.1.1.2
        have hpc := sumCells_castle_eq (fun _ q => pieceWeight q) s.placement Sq.e8 Sq.h8 Sq.g8 Sq.f8 (fun _ => rfl) rfl rfl
          (by decide) (by decide) (by decide) (by decide) (by decide) (by decide) hgk hgr hgg hgf
        have hpw := sumCells_castle_eq (fun _ q => pawnWeight q) s.placement Sq.e8 Sq.h8 Sq.g8 Sq.f8 (fun _ => rfl) rfl rfl
          (by decide) (by decide) (by decide) (by decide) (by decide) (by decide) hgk hgr hgg hgf
        have hpa := sumCells_castle_eq pawnAdvWeight s.placement Sq.e8 Sq.h8 Sq.g8 Sq.f8 (fun _ => rfl) rfl rfl
          (by decide) (by decide) (by decide) (by decide) (by decide) (by decide) hgk hgr hgg hgf
        unfold Board.progressNat applyBoard Board.pieceCount Board.pawnCount Board.pawnAdvance
        rw [hpc, hpw, hpa]
      · -- black queenside
        have hgk := hps.2.1.1.1.1.1.1.1.2
        have hgr := hps.2.1.1.1.1.1.1.2
        have hgd := hps.2.1.1.1.1.1.2
        have hgc := hps.2.1.1.1.1.2
        have hpc := sumCells_castle_eq (fun _ q => pieceWeight q) s.placement Sq.e8 Sq.a8 Sq.c8 Sq.d8 (fun _ => rfl) rfl rfl
          (by decide) (by decide) (by decide) (by decide) (by decide) (by decide) hgk hgr hgc hgd
        have hpw := sumCells_castle_eq (fun _ q => pawnWeight q) s.placement Sq.e8 Sq.a8 Sq.c8 Sq.d8 (fun _ => rfl) rfl rfl
          (by decide) (by decide) (by decide) (by decide) (by decide) (by decide) hgk hgr hgc hgd
        have hpa := sumCells_castle_eq pawnAdvWeight s.placement Sq.e8 Sq.a8 Sq.c8 Sq.d8 (fun _ => rfl) rfl rfl
          (by decide) (by decide) (by decide) (by decide) (by decide) (by decide) hgk hgr hgc hgd
        unfold Board.progressNat applyBoard Board.pieceCount Board.pawnCount Board.pawnAdvance
        rw [hpc, hpw, hpa]
    exact ⟨Nat.le_of_eq heq.symm, fun hr => by cases hr⟩
  | promo f t pk cap =>
    unfold isPseudoLegal at hps
    have ⟨h123, hpg⟩ := Bool.and_eq_true .. |>.mp hps
    have ⟨h12, htok⟩ := Bool.and_eq_true .. |>.mp h123
    have hget : s.placement.get f = some ⟨s.turn, .pawn⟩ :=
      beq_iff_eq.mp (Bool.and_eq_true .. |>.mp h12).1
    have hne : f ≠ t := pawnMoveGeom_ne hpg
    cases cap with
    | true =>
      rcases targetOk_true_some htok with ⟨q, hqt⟩
      have hlt : s.placement.progressNat <
          (applyBoard s.placement s.turn (.promo f t pk true)).progressNat :=
        progress_lt_of_capture hne hget hqt
      exact ⟨Nat.le_of_lt hlt, fun _ => hlt⟩
    | false =>
      have hqt : s.placement.get t = none := beq_iff_eq.mp htok
      have hpc : (applyBoard s.placement s.turn (.promo f t pk false)).pieceCount =
          s.placement.pieceCount := by
        have hm := Board.pieceCount_move s.placement hne (some ⟨s.turn, pk.toPieceKind⟩)
        rw [hget, hqt] at hm
        change _ + 1 + 0 = _ + 1 at hm
        rw [Nat.add_zero] at hm
        exact Nat.add_right_cancel hm
      have hpw_lt : (applyBoard s.placement s.turn (.promo f t pk false)).pawnCount <
          s.placement.pawnCount := by
        have hm := Board.pawnCount_move s.placement hne (some ⟨s.turn, pk.toPieceKind⟩)
        rw [hget, hqt] at hm
        have hpk0 : pawnWeight (some ⟨s.turn, pk.toPieceKind⟩) = 0 := by cases pk <;> rfl
        have hpn0 : pawnWeight none = 0 := rfl
        have hp1 : pawnWeight (some ⟨s.turn, .pawn⟩) = 1 := rfl
        rw [hp1, hpn0, hpk0, Nat.add_zero, Nat.add_zero] at hm
        change (applyBoard s.placement s.turn (.promo f t pk false)).pawnCount + 1 =
          s.placement.pawnCount at hm
        exact hm ▸ Nat.lt_succ_self _
      have hlt := Board.progressNat_lt_of_pawnCount_lt (Nat.le_of_eq hpc) hpw_lt
      exact ⟨Nat.le_of_lt hlt, fun _ => hlt⟩

/-!
## 8. Concrete 8×8 Instantiations: `fideChessRules`, `fideSymEpochGraph`, `fideSymGameGraph`
-/

/-- **Concrete 8×8 FIDE Chess `ChessRules` Instantiation (`fideChessRules`):**
    plugs concrete 8×8 FIDE chess directly into `Checkmate.Splicing`,
    `Checkmate.HalfClock`, `Checkmate.FideLoopErasure`, `Checkmate.FideEpochVacuity`,
    and `Checkmate.FideCutset`! -/
def fideChessRules : ChessRules where
  Placement := Board
  EP := Sq
  Move := RichMove
  startWhite := startPos
  startWhite_turn := rfl
  mirrorPlacement := Board.mirror
  mirrorEP := Sq.flipRank
  mirrorMove := RichMove.mirror
  mirrorPlacement_invol := Board.mirror_invol
  mirrorEP_invol := Sq.flipRank_invol
  mirrorMove_invol := RichMove.mirror_invol
  LegalStep := LegalMoveStep
  isReset := RichMove.isReset
  isEpCapture := RichMove.isEpCapture
  usedRights := RichMove.usedRights
  keepMask := RichMove.keepMask
  isMate := fun p => isCheckmate p = true
  progress := fun p => p.placement.progressNat
  mirror_step := fun h => tau_legalMoveStep h
  mirror_isReset := RichMove.isReset_mirror
  mirror_isMate := fun p => by
    change isCheckmate (tau p) = true ↔ isCheckmate p = true
    rw [tau_isCheckmate]
  step_rights := fide_step_rights
  used_cleared := RichMove.used_cleared
  step_transfer := fide_step_transfer
  legal_step_not_mate := fide_legal_step_not_mate
  mate_transfer := fide_mate_transfer
  progress_nondec := fun h => (progress_of_legalMoveStep h).1
  progress_reset_lt := fun h hr => (progress_of_legalMoveStep h).2 hr

/-- Concrete 8×8 FIDE `SymEpochGraph` instantiation directly powering
    `FideEpochVacuity`'s epoch-profile and ply-150 checkmate precedence `τ`-symmetry. -/
def fideSymEpochGraph : FideEpochVacuity.SymEpochGraph FidePos RichMove Nat where
  Step := LegalMoveStep
  isReset := RichMove.isReset
  rank := fun p => p.placement.progressNat
  lt := (· < ·)
  lt_irrefl := Nat.lt_irrefl
  lt_trans := Nat.lt_trans
  step_rank_le := fun h => Nat.eq_or_lt_of_le (progress_of_legalMoveStep h).1
  step_rank_reset := fun h hr => (progress_of_legalMoveStep h).2 hr
  s0 := startPos
  tau := tau
  tauE := RichMove.mirror
  tau_invol := tau_involutive
  tauE_invol := RichMove.mirror_invol
  tau_step := fun h => tau_legalMoveStep h
  tau_isReset := RichMove.isReset_mirror
  turn := FullState.turn
  tau_turn := fun _ => rfl
  step_turn := fun h => by rw [h.2]; rfl
  isMateW := fun p => isCheckmate p = true ∧ p.turn = Color.black
  isMateB := fun p => isCheckmate p = true ∧ p.turn = Color.white
  tau_mateW := fun p => by
    change (isCheckmate (tau p) = true ∧ p.turn.flip = Color.black) ↔
           (isCheckmate p = true ∧ p.turn = Color.white)
    rw [tau_isCheckmate]
    cases p.turn <;> simp

/-- Concrete 8×8 FIDE `SymGameGraph` instantiation directly plugging into
    `Checkmate.CageExitCutset` and `Checkmate.VampireParity`. -/
def fideSymGameGraph : CageExitCutset.SymGameGraph FidePos where
  Edge := LegalStep
  s0 := startPos
  tau := tau
  tau_invol := tau_involutive
  tau_edge := fun h => tau_legalStep h
  isMateW := fun p => isCheckmate p = true ∧ p.turn = Color.black
  isMateB := fun p => isCheckmate p = true ∧ p.turn = Color.white
  mate_disjoint := fun p ⟨⟨_, hb⟩, ⟨_, hw⟩⟩ => by rw [hb] at hw; cases hw
  tau_mateW := fun p => by
    change (isCheckmate (tau p) = true ∧ p.turn.flip = Color.black) ↔
           (isCheckmate p = true ∧ p.turn = Color.white)
    rw [tau_isCheckmate]
    cases p.turn <;> simp

/-- Canonical `FideCutset.fideMateSystemOf` instantiation on concrete 8×8 FIDE chess. -/
def fide_chess_mateSystem (k : Nat)
    [DecidablePred (FideCutset.FideReachW fideChessRules k)] :
    MateSystem { m : FidePos // fideChessRules.isMate m } :=
  @FideCutset.fideMateSystemOf fideChessRules k finiteTypeFidePos
    (fun p => inferInstanceAs (Decidable (isCheckmate p = true))) _

/-!
## 9. Concrete 8×8 Headline Theorems (Zero `Classical.choice`!)
-/

/-- **Concrete 8×8 FIDE Chess `k`-Fold Repetition Vacuity Theorem (all `k ≥ 2`):**
    On concrete 8×8 FIDE chess (`fideChessRules`), FIDE 75-move + `k`-fold repetition
    reachability (including 5-fold `k = 5`, 3-fold `k = 3`, and strictly simple `k = 2`)
    is IDENTICAL to FIDE 75-move-clock-only reachability for EVERY target position `m`
    and BOTH starters! -/
theorem fide_chess_kfold_vacuity (starter : Color) (m : FidePos) (k : Nat) (hk : 2 ≤ k) :
    let G := FideEpochVacuity.chessRulesEpochGraph fideChessRules
    G.ReachableFideKFold 149 150 k (fideChessRules.startFor starter) m ↔
    G.ReachableFideClockOnly 149 150 (fideChessRules.startFor starter) m :=
  FideEpochVacuity.chessRules_fide_kfold_vacuity fideChessRules starter m k hk

/-!
### Constructive Bridge to `FideCutset.FideReach` & `FideCutset` Master Cutset Theorems
(Proved constructively with ZERO `Classical.choice`!)
-/

private def walkToEpoch {s₁ s₂ : fideChessRules.State} :
    fideChessRules.Walk s₁ s₂ → (FideEpochVacuity.chessRulesEpochGraph fideChessRules).Walk s₁ s₂
  | .nil s => .nil s
  | .cons mv h rest => .cons mv h (walkToEpoch rest)

private def epochToWalk {s₁ s₂ : fideChessRules.State} :
    (FideEpochVacuity.chessRulesEpochGraph fideChessRules).Walk s₁ s₂ → fideChessRules.Walk s₁ s₂
  | .nil s => .nil s
  | .cons mv h rest => .cons mv h (epochToWalk rest)

private theorem walkToEpoch_clockBound {B₁ B₂ : Nat} {s₁ s₂ : fideChessRules.State}
    (w : fideChessRules.Walk s₁ s₂) :
    ∀ c₀ : Nat,
      FideEpochVacuity.EpochGraph.Walk.ClockBound B₁ B₂ c₀ (walkToEpoch w) ↔
      ChessRules.Walk.ClockBound B₁ B₂ c₀ w := by
  induction w with
  | nil _ => intro _; exact Iff.rfl
  | cons mv _ _ ih =>
    intro c₀
    simp only [walkToEpoch, FideEpochVacuity.EpochGraph.Walk.ClockBound, ChessRules.Walk.ClockBound]
    exact and_congr_right (fun _ => ih (fideChessRules.stepClock mv c₀))

private theorem epochToWalk_clockBound {B₁ B₂ : Nat} {s₁ s₂ : fideChessRules.State}
    (w : (FideEpochVacuity.chessRulesEpochGraph fideChessRules).Walk s₁ s₂) :
    ∀ c₀ : Nat,
      ChessRules.Walk.ClockBound B₁ B₂ c₀ (epochToWalk w) ↔
      FideEpochVacuity.EpochGraph.Walk.ClockBound B₁ B₂ c₀ w := by
  induction w with
  | nil _ => intro _; exact Iff.rfl
  | cons mv _ _ ih =>
    intro c₀
    simp only [epochToWalk, FideEpochVacuity.EpochGraph.Walk.ClockBound, ChessRules.Walk.ClockBound]
    exact and_congr_right (fun _ => ih (fideChessRules.stepClock mv c₀))

private theorem epochToWalk_states {s₁ s₂ : fideChessRules.State}
    (w : (FideEpochVacuity.chessRulesEpochGraph fideChessRules).Walk s₁ s₂) :
    (epochToWalk w).states = w.vertices := by
  induction w with
  | nil _ => rfl
  | cons _ _ _ ih => simp [epochToWalk, ChessRules.Walk.states, FideEpochVacuity.EpochGraph.Walk.vertices, ih]

private theorem epochClockOkFrom_imp_clockBound_149_150
    {s₁ s₂ : fideChessRules.State} (w : (FideEpochVacuity.chessRulesEpochGraph fideChessRules).Walk s₁ s₂) :
    ∀ c₀ : Nat,
      FideEpochVacuity.EpochClockOkFrom 149 150 c₀ w.epochLengths →
      FideEpochVacuity.EpochGraph.Walk.ClockBound 149 150 c₀ w := by
  induction w with
  | nil _ =>
    intro c₀ hok
    exact hok.1
  | cons mv _ rest ih =>
    intro c₀ hok
    simp only [FideEpochVacuity.EpochGraph.Walk.epochLengths] at hok
    simp only [FideEpochVacuity.EpochGraph.Walk.ClockBound]
    cases hres : (FideEpochVacuity.chessRulesEpochGraph fideChessRules).isReset mv with
    | true =>
      rw [hres] at hok; simp only [↓reduceIte] at hok
      have hsc : (FideEpochVacuity.chessRulesEpochGraph fideChessRules).stepClock mv c₀ = 0 := by
        simp [FideEpochVacuity.EpochGraph.stepClock, hres]
      rw [hsc]
      cases hseg : rest.epochLengths with
      | nil => exact absurd hseg rest.epochLengths_ne_nil
      | cons l ls =>
        rw [hseg] at hok
        simp only [FideEpochVacuity.EpochClockOkFrom, Nat.add_zero] at hok
        exact ⟨hok.1, ih 0 (hseg ▸ hok.2)⟩
    | false =>
      rw [hres] at hok; simp only [Bool.false_eq_true, ↓reduceIte] at hok
      have hsc : (FideEpochVacuity.chessRulesEpochGraph fideChessRules).stepClock mv c₀ = c₀ + 1 := by
        simp [FideEpochVacuity.EpochGraph.stepClock, hres]
      rw [hsc]
      cases hseg : rest.epochLengths with
      | nil => exact absurd hseg rest.epochLengths_ne_nil
      | cons l ls =>
        rw [hseg] at hok
        cases ls with
        | nil =>
          simp only [FideEpochVacuity.EpochClockOkFrom] at hok
          have h1 : c₀ + (l + 1) ≤ 150 := hok.1
          have h2 : c₀ + l ≤ 149 := hok.2 (Nat.zero_lt_succ l)
          have hc0 : c₀ ≤ 149 := Nat.le_trans (Nat.le_add_right c₀ l) h2
          refine ⟨hc0, ih (c₀ + 1) ?_⟩
          rw [hseg]; simp only [FideEpochVacuity.EpochClockOkFrom]
          have hadd : (c₀ + 1) + l = c₀ + (l + 1) := by
            rw [Nat.add_assoc, Nat.add_comm 1 l]
          refine ⟨hadd ▸ h1, fun hpos => ?_⟩
          cases l with
          | zero => exact False.elim (Nat.lt_irrefl 0 hpos)
          | succ l' =>
            have hsub : (c₀ + 1) + l' = c₀ + (l' + 1) := by
              rw [Nat.add_assoc, Nat.add_comm 1 l']
            exact hsub ▸ h2
        | cons l' ls' =>
          simp only [FideEpochVacuity.EpochClockOkFrom] at hok
          have hadd : (c₀ + 1) + l = c₀ + (l + 1) := by
            rw [Nat.add_assoc, Nat.add_comm 1 l]
          have hc0 : c₀ ≤ 149 :=
            Nat.le_trans (Nat.le_add_right c₀ (l + 1)) hok.1
          refine ⟨hc0, ih (c₀ + 1) ?_⟩
          rw [hseg]; simp only [FideEpochVacuity.EpochClockOkFrom]
          exact ⟨hadd ▸ hok.1, hok.2⟩

private theorem clockBound_imp_epochClockOkFrom_149_150
    {s₁ s₂ : fideChessRules.State} (w : (FideEpochVacuity.chessRulesEpochGraph fideChessRules).Walk s₁ s₂) :
    ∀ c₀ : Nat,
      FideEpochVacuity.EpochGraph.Walk.ClockBound 149 150 c₀ w →
      FideEpochVacuity.EpochClockOkFrom 149 150 c₀ w.epochLengths := by
  induction w with
  | nil _ =>
    intro c₀ hcb
    simp only [FideEpochVacuity.EpochGraph.Walk.epochLengths, FideEpochVacuity.EpochClockOkFrom,
      Nat.add_zero]
    exact ⟨hcb, fun h => False.elim (Nat.lt_irrefl 0 h)⟩
  | cons mv _ rest ih =>
    intro c₀ hcb
    simp only [FideEpochVacuity.EpochGraph.Walk.ClockBound] at hcb
    simp only [FideEpochVacuity.EpochGraph.Walk.epochLengths]
    cases hres : (FideEpochVacuity.chessRulesEpochGraph fideChessRules).isReset mv with
    | true =>
      have hsc : (FideEpochVacuity.chessRulesEpochGraph fideChessRules).stepClock mv c₀ = 0 := by
        simp [FideEpochVacuity.EpochGraph.stepClock, hres]
      rw [hsc] at hcb
      have hrest := ih 0 hcb.2
      simp only [↓reduceIte]
      cases hseg : rest.epochLengths with
      | nil => exact absurd hseg rest.epochLengths_ne_nil
      | cons l ls =>
        rw [hseg] at hrest
        exact ⟨Nat.add_zero c₀ ▸ hcb.1, hrest⟩
    | false =>
      have hsc : (FideEpochVacuity.chessRulesEpochGraph fideChessRules).stepClock mv c₀ = c₀ + 1 := by
        simp [FideEpochVacuity.EpochGraph.stepClock, hres]
      rw [hsc] at hcb
      have hrest := ih (c₀ + 1) hcb.2
      simp only [Bool.false_eq_true, ↓reduceIte]
      cases hseg : rest.epochLengths with
      | nil => exact absurd hseg rest.epochLengths_ne_nil
      | cons l ls =>
        rw [hseg] at hrest
        have hadd : (c₀ + 1) + l = c₀ + (l + 1) := by
          rw [Nat.add_assoc, Nat.add_comm 1 l]
        cases ls with
        | nil =>
          simp only [FideEpochVacuity.EpochClockOkFrom] at hrest ⊢
          refine ⟨hadd ▸ hrest.1, fun _ => ?_⟩
          cases l with
          | zero => exact Nat.add_zero c₀ ▸ hcb.1
          | succ l' =>
            have hsub : (c₀ + 1) + l' = c₀ + (l' + 1) := by
              rw [Nat.add_assoc, Nat.add_comm 1 l']
            exact hsub ▸ hrest.2 (Nat.zero_lt_succ l')
        | cons l' ls' =>
          simp only [FideEpochVacuity.EpochClockOkFrom] at hrest ⊢
          exact ⟨hadd ▸ hrest.1, hrest.2⟩

private theorem epochClockOkFrom_zero_iff_149_150 (ls : List Nat) :
    FideEpochVacuity.EpochClockOkFrom 149 150 0 ls ↔
    FideEpochVacuity.EpochClockOkList 149 150 ls := by
  match ls with
  | [] => exact Iff.rfl
  | [l] =>
    simp only [FideEpochVacuity.EpochClockOkFrom, FideEpochVacuity.EpochClockOkList, Nat.zero_add]
    refine ⟨fun h => h.1, fun h => ⟨h, fun hpos => ?_⟩⟩
    cases l with
    | zero => exact False.elim (Nat.lt_irrefl 0 hpos)
    | succ l' => exact Nat.le_of_succ_le_succ h
  | l :: l' :: rest =>
    simp only [FideEpochVacuity.EpochClockOkFrom, FideEpochVacuity.EpochClockOkList, Nat.zero_add]
    exact and_congr_right (fun _ => epochClockOkFrom_zero_iff_149_150 (l' :: rest))

private theorem list_count_le_one_of_nodup {α : Type} [DecidableEq α] :
    ∀ (l : List α), l.Nodup → ∀ x : α, l.count x ≤ 1 := by
  intro l
  induction l with
  | nil => intro _ _; exact Nat.zero_le 1
  | cons a t ih =>
    intro hnd x
    have ⟨ha, ht⟩ := List.nodup_cons.mp hnd
    rw [List.count_cons]
    by_cases h : a = x
    · subst h
      have h0 : t.count a = 0 := List.count_eq_zero.mpr ha
      rw [h0]
      simp only [beq_self_eq_true, ↓reduceIte, Nat.zero_add]
      exact Nat.le_refl 1
    · simp only [beq_false_of_ne h, Bool.false_eq_true, ↓reduceIte, Nat.add_zero]
      exact ih ht x

private theorem listMax_le_of_all_le : ∀ (ls : List Nat) (M : Nat),
    (∀ x ∈ ls, x ≤ M) → listMax ls ≤ M := by
  intro ls M
  induction ls with
  | nil => intro _; exact Nat.zero_le M
  | cons a t ih =>
    intro hall
    unfold listMax
    exact Nat.max_le.mpr ⟨hall a List.mem_cons_self, ih (fun x hx => hall x (List.mem_cons_of_mem a hx))⟩

private theorem maxRep_le_one_of_nodup {s₁ s₂ : fideChessRules.State}
    (w : fideChessRules.Walk s₁ s₂) (hnd : w.states.Nodup) :
    w.maxRep ≤ 1 := by
  unfold ChessRules.Walk.maxRep
  apply listMax_le_of_all_le
  intro n hn
  rcases List.mem_map.mp hn with ⟨s, _, rfl⟩
  exact list_count_le_one_of_nodup w.states hnd s

/-- Constructive loop erasure on concrete 8×8 FIDE `ChessRules.Walk` (zero `Classical.choice`!):
    any FIDE-75 valid walk `w` compresses to a strictly simple (`maxRep ≤ 1`) FIDE-75 valid walk. -/
theorem fide_chess_erase_loops_constructive {s₁ s₂ : fideChessRules.State}
    (w : fideChessRules.Walk s₁ s₂)
    (hcb : ChessRules.Walk.ClockBound 149 150 0 w) :
    ∃ w' : fideChessRules.Walk s₁ s₂,
      ChessRules.Walk.ClockBound 149 150 0 w' ∧ w'.maxRep ≤ 1 := by
  let ew := walkToEpoch w
  have hecb : FideEpochVacuity.EpochGraph.Walk.ClockBound 149 150 0 ew :=
    (walkToEpoch_clockBound w 0).mpr hcb
  have heok : ew.EpochClockOk 149 150 :=
    (epochClockOkFrom_zero_iff_149_150 ew.epochLengths).mp
      (clockBound_imp_epochClockOkFrom_149_150 ew 0 hecb)
  have hcomp := ew.simple_path_compression
  let ew' := ew.loopErase
  have heok' : ew'.EpochClockOk 149 150 := hcomp.2.2.2.2.2.2.1 149 150 heok
  have hecb' : FideEpochVacuity.EpochGraph.Walk.ClockBound 149 150 0 ew' :=
    epochClockOkFrom_imp_clockBound_149_150 ew' 0
      ((epochClockOkFrom_zero_iff_149_150 ew'.epochLengths).mpr heok')
  refine ⟨epochToWalk ew', (epochToWalk_clockBound ew' 0).mpr hecb', ?_⟩
  apply maxRep_le_one_of_nodup
  rw [epochToWalk_states ew']
  exact hcomp.1

/-- **Concrete 8×8 `FideCutset.FideReach` `k`-Fold Vacuity (zero `Classical.choice`!):**
    directly equates `FideCutset.FideReach fideChessRules starter k m` with
    `FideCutset.FideReach75 fideChessRules starter m` for ALL `k ≥ 2`. -/
theorem fide_chess_fideReach_kfold_eq_75only (starter : Color) {k : Nat} (hk : 2 ≤ k) (m : FidePos) :
    FideCutset.FideReach fideChessRules starter k m ↔
    FideCutset.FideReach75 fideChessRules starter m := by
  constructor
  · rintro ⟨w, hcb, _⟩; exact ⟨w, hcb⟩
  · rintro ⟨w, hcb⟩
    rcases fide_chess_erase_loops_constructive w hcb with ⟨w', hcb', hmax1⟩
    exact ⟨w', hcb', Nat.lt_of_le_of_lt hmax1 (Nat.lt_of_lt_of_le Nat.one_lt_two hk)⟩

/-- Constructive `lastResetPly + endClock 0 = length` identity on `fideSymEpochGraph`
    (zero `omega`, zero `Classical.choice`!). -/
private theorem lastResetPly_add_endClock_constructive {u v : FidePos}
    (w : fideSymEpochGraph.toEpochGraph.Walk u v) :
    ∀ (ply last c₀ : Nat), last + c₀ = ply →
      w.lastResetPlyFrom ply last + w.endClock c₀ = ply + w.length := by
  induction w with
  | nil _ =>
    intro ply last c₀ hinv
    simp only [FideEpochVacuity.EpochGraph.Walk.lastResetPlyFrom,
      FideEpochVacuity.EpochGraph.Walk.endClock,
      FideEpochVacuity.EpochGraph.Walk.length, Nat.add_zero]
    exact hinv
  | cons mv _ rest ih =>
    intro ply last c₀ hinv
    simp only [FideEpochVacuity.EpochGraph.Walk.lastResetPlyFrom,
      FideEpochVacuity.EpochGraph.Walk.endClock,
      FideEpochVacuity.EpochGraph.Walk.length]
    cases hres : fideSymEpochGraph.toEpochGraph.isReset mv with
    | true =>
      have hsc : fideSymEpochGraph.toEpochGraph.stepClock mv c₀ = 0 := by
        simp [FideEpochVacuity.EpochGraph.stepClock, hres]
      simp only [↓reduceIte, hsc]
      have h := ih (ply + 1) (ply + 1) 0 (Nat.add_zero (ply + 1))
      rw [h, Nat.add_assoc, Nat.add_comm 1 rest.length, ← Nat.add_assoc]
    | false =>
      have hsc : fideSymEpochGraph.toEpochGraph.stepClock mv c₀ = c₀ + 1 := by
        simp [FideEpochVacuity.EpochGraph.stepClock, hres]
      simp only [Bool.false_eq_true, ↓reduceIte, hsc]
      have h := ih (ply + 1) last (c₀ + 1) (by rw [← Nat.add_assoc, hinv])
      rw [h, Nat.add_assoc, Nat.add_comm 1 rest.length, ← Nat.add_assoc]

private theorem mod2_eq_of_add_150 {a b : Nat} (h : a + 150 = b) : a % 2 = b % 2 := by
  rw [← h, Nat.add_mod]
  have h150 : 150 % 2 = 0 := rfl
  rw [h150, Nat.add_zero, Nat.mod_mod]

/-- **Concrete 8×8 FIDE Chess Post-Reset Ply-150 Checkmate Precedence `τ`-Symmetry
    (`fide_chess_post_reset_150_tau_symmetry`, zero `Classical.choice`!):**
    For EVERY concrete 8×8 FIDE chess walk `w : startPos ~> m`, its `τ`-mirror walk
    `w' := fideSymEpochGraph.mapTau w : tau startPos ~> tau m` preserves:
    1. Entire halfmove-clock trace `(h_0, ..., h_L)`,
    2. Entire quiet-epoch length profile `(ℓ_0, ..., ℓ_k)`,
    3. Exact reset ply indices `(r_1, ..., r_k)`,
    4. All repetition multiplicities (`repCount (tau x) = repCount x`) and `KFoldOk k`,
    5. FIDE 75-move validity with ply-150 checkmate precedence (`ClockBound 149 150 0`,
       `EpochClockOk 149 150`, and `endClock 0 = 150`),
    6. Exact last-reset-to-ply-150 parity lock (`lastResetPly % 2 = length % 2`),
    7. Exact mate-winner and turn flip (`isMateW m ↔ isMateB (tau m)`,
       `(tau m).stm = m.stm.opp`), and
    8. Exact involutivity `(mapTau (mapTau w)).vertices = w.vertices`. -/
theorem fide_chess_post_reset_150_tau_symmetry {m : FidePos}
    (w : fideSymEpochGraph.toEpochGraph.Walk startPos m) :
    let w' := fideSymEpochGraph.mapTau w
    w'.clockTrace 0 = w.clockTrace 0 ∧
    w'.epochLengths = w.epochLengths ∧
    w'.resetIndices = w.resetIndices ∧
    (∀ x : FidePos, w'.repCount (tau x) = w.repCount x) ∧
    (∀ k : Nat, w'.KFoldOk k ↔ w.KFoldOk k) ∧
    (FideEpochVacuity.EpochGraph.Walk.ClockBound 149 150 0 w' ↔
     FideEpochVacuity.EpochGraph.Walk.ClockBound 149 150 0 w) ∧
    (w'.EpochClockOk 149 150 ↔ w.EpochClockOk 149 150) ∧
    (w'.endClock 0 = 150 ↔ w.endClock 0 = 150) ∧
    (w.endClock 0 = 150 → w.lastResetPly % 2 = w.length % 2 ∧
                          w'.lastResetPly % 2 = w'.length % 2) ∧
    (fideSymEpochGraph.isMateW m ↔ fideSymEpochGraph.isMateB (tau m)) ∧
    (tau m).stm = m.stm.opp ∧
    (fideSymEpochGraph.mapTau w').vertices = w.vertices := by
  intro w'
  refine ⟨fideSymEpochGraph.mapTau_clockTrace 0 w,
          fideSymEpochGraph.mapTau_epochLengths w,
          fideSymEpochGraph.mapTau_resetIndices w,
          fideSymEpochGraph.mapTau_repCount w,
          fun k => fideSymEpochGraph.mapTau_kFoldOk k w,
          fideSymEpochGraph.mapTau_clockBound w,
          by unfold FideEpochVacuity.EpochGraph.Walk.EpochClockOk
             rw [fideSymEpochGraph.mapTau_epochLengths w],
          by rw [fideSymEpochGraph.mapTau_endClock 0 w],
          ?_,
          ?_,
          rfl,
          fideSymEpochGraph.mapTau_vertices_invol w⟩
  · intro h150
    have hsum : w.lastResetPly + w.endClock 0 = w.length := by
      unfold FideEpochVacuity.EpochGraph.Walk.lastResetPly
      rw [lastResetPly_add_endClock_constructive w 0 0 0 rfl, Nat.zero_add]
    have hsum' : w'.lastResetPly + w'.endClock 0 = w'.length := by
      unfold FideEpochVacuity.EpochGraph.Walk.lastResetPly
      rw [lastResetPly_add_endClock_constructive w' 0 0 0 rfl, Nat.zero_add]
    have h150' : w'.endClock 0 = 150 := by
      rw [fideSymEpochGraph.mapTau_endClock 0 w]; exact h150
    rw [h150] at hsum
    rw [h150'] at hsum'
    exact ⟨mod2_eq_of_add_150 hsum, mod2_eq_of_add_150 hsum'⟩
  · have h := fideSymEpochGraph.tau_mateW (tau m)
    change fideSymEpochGraph.isMateW (tau (tau m)) ↔ fideSymEpochGraph.isMateB (tau m) at h
    rw [tau_involutive m] at h
    exact h

/-- Constructive concrete 8×8 `FideCutset` Master Pairing Theorem (`0 Classical.choice`!):
    instantiates `FideCutset`'s `(B1a ∨ B1b ∨ F-B4 ∨ B2 ∨ B3-bound)` cage-exit cutset
    machinery directly on concrete 8×8 `fideChessRules` for any decidable cage `C`
    and any repetition threshold `k ≥ 2`, yielding:
    1. `FideReachW fideChessRules k m ↔ FideReachB fideChessRules k m`,
    2. `FideReachW fideChessRules k m ↔ FideReachW fideChessRules k (tau m)`,
    3. `FideReachW_75only fideChessRules m ↔ FideReachB_75only fideChessRules m`, AND
    4. Constructive `tau`-bijection between FIDE-reachable White-win and Black-win mates! -/
theorem fide_chess_cage_exit_cutset_pairing
    {k : Nat} (hk : 2 ≤ k)
    (C Z : FidePos → Prop) [hDecC : DecidablePred C]
    (hStart : C startPos)
    (hNoMate : ∀ s, C s → ¬ fideChessRules.isMate s)
    (hZ_closed : ∀ {u mv v}, Z u → LegalMoveStep u mv v → Z v)
    (hZ_fide_paired : ∀ m : FidePos, Z m → fideChessRules.isMate m →
      FideCutset.FideReachW_75only fideChessRules m →
      FideCutset.FideReachB_75only fideChessRules m)
    (hExit : ∀ {u v : FidePos} (w₁ : fideChessRules.Walk startPos u)
       (mv : RichMove) (hstep : LegalMoveStep u mv v),
      (∀ x ∈ w₁.states, C x) → C u → ¬ C v →
      ChessRules.Walk.ClockBound 149 149 0 w₁ →
      let origPrefix : fideChessRules.Walk (fideChessRules.startFor Color.white) v :=
        w₁.append (ChessRules.Walk.cons (R := fideChessRules) mv hstep (ChessRules.Walk.nil (R := fideChessRules) v))
      FideCutset.DirectExitDischarged fideChessRules Color.white Z origPrefix ∨
      FideCutset.ChannelB3Any fideChessRules Color.white Z origPrefix) :
    (∀ m : FidePos, fideChessRules.isMate m →
      (FideCutset.FideReachW fideChessRules k m ↔ FideCutset.FideReachB fideChessRules k m) ∧
      (FideCutset.FideReachW fideChessRules k m ↔ FideCutset.FideReachW fideChessRules k (tau m)) ∧
      (FideCutset.FideReachW_75only fideChessRules m ↔ FideCutset.FideReachB_75only fideChessRules m)) ∧
    Nonempty (CageExitCutset.Bijection
      { m : FidePos // FideCutset.isMateW fideChessRules m ∧ FideCutset.FideReachW fideChessRules k m }
      { m : FidePos // FideCutset.isMateB fideChessRules m ∧ FideCutset.FideReachW fideChessRules k m }) := by
  -- Constructive direct-exit & B3-pocket soundness via `fide_chess_fideReach_kfold_eq_75only`
  have endClock_le_of_cb149 : ∀ {a b : fideChessRules.State} (u : fideChessRules.Walk a b) (c₀ : Nat),
      ChessRules.Walk.ClockBound 149 149 c₀ u → u.endClock c₀ ≤ 149 := by
    intro a b u
    induction u with
    | nil _ => intro c₀ h; exact h
    | cons _ _ _ ih => intro c₀ h; exact ih _ h.2
  have cb_mono : ∀ {M₁ M₂ : Nat} {a b : fideChessRules.State} {w : fideChessRules.Walk a b}
      {c₁ c₂ : Nat}, c₁ ≤ c₂ →
      ChessRules.Walk.ClockBound M₁ M₂ c₂ w → ChessRules.Walk.ClockBound M₁ M₂ c₁ w := by
    intro M₁ M₂ a b w
    induction w with
    | nil _ => intro _ _ hle hcb; exact Nat.le_trans hle hcb
    | cons mv _ _ ih =>
      intro c₁ c₂ hle hcb
      refine ⟨Nat.le_trans hle hcb.1, ih ?_ hcb.2⟩
      cases hres : fideChessRules.isReset mv <;> simp only [ChessRules.stepClock, hres]
      · exact Nat.add_le_add_right hle 1
      · exact Nat.le_refl 0
  have cb149_of_allQuiet : ∀ {a b : fideChessRules.State} (q : fideChessRules.Walk a b),
      q.allQuiet → ∀ c₀ : Nat, c₀ + q.length ≤ 149 →
        ChessRules.Walk.ClockBound 149 149 c₀ q := by
    intro a b q
    induction q with
    | nil _ => intro _ c₀ h; exact Nat.add_zero c₀ ▸ h
    | cons mv _ rest ih =>
      intro ⟨hres, hrest⟩ c₀ hlen
      have hstep : fideChessRules.stepClock mv c₀ = c₀ + 1 := by
        simp only [ChessRules.stepClock, hres, Bool.false_eq_true, ↓reduceIte]
      refine ⟨Nat.le_trans (Nat.le_add_right c₀ _) hlen, ?_⟩
      rw [hstep]
      apply ih hrest (c₀ + 1)
      have hadd : (c₀ + 1) + rest.length = c₀ + (rest.length + 1) := by
        rw [Nat.add_assoc, Nat.add_comm 1 rest.length]
      exact hadd ▸ hlen
  have cb150_of_allQuiet : ∀ {a b : fideChessRules.State} (q : fideChessRules.Walk a b),
      q.allQuiet → ∀ c₀ : Nat, c₀ + q.length ≤ 150 →
        ChessRules.Walk.ClockBound 149 150 c₀ q := by
    intro a b q
    induction q with
    | nil _ => intro _ c₀ h; exact Nat.add_zero c₀ ▸ h
    | cons mv _ rest ih =>
      intro ⟨hres, hrest⟩ c₀ hlen
      have hstep : fideChessRules.stepClock mv c₀ = c₀ + 1 := by
        simp only [ChessRules.stepClock, hres, Bool.false_eq_true, ↓reduceIte]
      have hlt : c₀ + 1 ≤ 150 :=
        Nat.le_trans (Nat.add_le_add_left (Nat.succ_le_succ (Nat.zero_le _)) c₀) hlen
      refine ⟨Nat.le_of_succ_le_succ hlt, ?_⟩
      rw [hstep]
      apply ih hrest (c₀ + 1)
      have hadd : (c₀ + 1) + rest.length = c₀ + (rest.length + 1) := by
        rw [Nat.add_assoc, Nat.add_comm 1 rest.length]
      exact hadd ▸ hlen
  have hDirect75 : ∀ {v m : fideChessRules.State}
      (origPrefix : fideChessRules.Walk (fideChessRules.startFor Color.white) v)
      (suf : fideChessRules.Walk v m),
      fideChessRules.isMate m →
      ChessRules.Walk.ClockBound 149 150 0 (origPrefix.append suf) →
      FideCutset.DirectExitDischarged fideChessRules Color.white Z origPrefix →
      FideCutset.FideReachB_75only fideChessRules m := by
    intro v m origPrefix suf hmate horig hDir
    rcases hDir with ⟨altPrefix, haltCb, hclk⟩ | hB1b | ⟨hResetEnd, hMateEnd⟩ | ⟨hNC, hEmpty, hPaired⟩ | hZv
    · -- (B1a)
      have hsuf_orig := ChessRules.Walk.clockBound_split_right horig
      have hsuf_new := cb_mono hclk hsuf_orig
      exact ⟨altPrefix.append suf, ChessRules.Walk.clockBound_append haltCb hsuf_new⟩
    · -- (B1b) via (F-B4)
      rcases hB1b with ⟨altPrefix, D_q, D_q_mate, haltCb, hDq, hDq_mate, hshort_reset, hshort_mate⟩
      match ChessRules.Walk.splitFirstReset suf with
      | .hasReset qWalk r hstep tail hq hres hdecomp =>
        rename_i Q y
        rcases hshort_reset Q qWalk hq ⟨r, y, hstep, hres⟩ with ⟨q_short, hqs_q, hqs_len⟩
        have hqs_cb : ChessRules.Walk.ClockBound 149 149 (altPrefix.endClock 0) q_short :=
          cb149_of_allQuiet q_short hqs_q (altPrefix.endClock 0)
            (Nat.le_trans (Nat.add_le_add_left hqs_len _) hDq)
        have halt_q := ChessRules.Walk.clockBound_append haltCb hqs_cb
        have halt_end : (altPrefix.append q_short).endClock 0 ≤ 149 :=
          endClock_le_of_cb149 (altPrefix.append q_short) 0 halt_q
        have htail_cb0 : ChessRules.Walk.ClockBound 149 150 0 tail := by
          rw [hdecomp] at horig
          have ha := (ChessRules.Walk.append_assoc_clockBound_hc origPrefix qWalk (.cons r hstep tail) 0).mp horig
          have hr := (ChessRules.Walk.clockBound_split_right ha).2
          simp only [ChessRules.stepClock, hres, ↓reduceIte] at hr
          exact hr
        have htail_new : ChessRules.Walk.ClockBound 149 150 ((altPrefix.append q_short).endClock 0)
            (.cons r hstep tail) := by
          refine ⟨halt_end, ?_⟩
          simp only [ChessRules.stepClock, hres, ↓reduceIte]; exact htail_cb0
        exact ⟨(altPrefix.append q_short).append (.cons r hstep tail),
               ChessRules.Walk.clockBound_append halt_q htail_new⟩
      | .allQuiet hq_all =>
        rcases hshort_mate m suf hq_all hmate with ⟨q_short, hqs_q, hqs_len⟩
        have hqs_cb := cb150_of_allQuiet q_short hqs_q (altPrefix.endClock 0)
          (Nat.le_trans (Nat.add_le_add_left hqs_len _) hDq_mate)
        exact ⟨altPrefix.append q_short, ChessRules.Walk.clockBound_append haltCb hqs_cb⟩
    · -- (F-B4)
      match ChessRules.Walk.splitFirstReset suf with
      | .hasReset qWalk r hstep tail hq hres hdecomp =>
        rename_i Q y
        rcases hResetEnd Q qWalk hq ⟨r, y, hstep, hres⟩ with ⟨alt, haltCb⟩
        have haltEnd : alt.endClock 0 ≤ 149 := endClock_le_of_cb149 alt 0 haltCb
        have htail_cb0 : ChessRules.Walk.ClockBound 149 150 0 tail := by
          rw [hdecomp] at horig
          have ha := (ChessRules.Walk.append_assoc_clockBound_hc origPrefix qWalk (.cons r hstep tail) 0).mp horig
          have hr := (ChessRules.Walk.clockBound_split_right ha).2
          simp only [ChessRules.stepClock, hres, ↓reduceIte] at hr
          exact hr
        have htail_new : ChessRules.Walk.ClockBound 149 150 (alt.endClock 0) (.cons r hstep tail) := by
          refine ⟨haltEnd, ?_⟩
          simp only [ChessRules.stepClock, hres, ↓reduceIte]; exact htail_cb0
        exact ⟨alt.append (.cons r hstep tail), ChessRules.Walk.clockBound_append haltCb htail_new⟩
      | .allQuiet hq_all =>
        exact hMateEnd m suf hq_all hmate
    · -- (B2 no-castle)
      have hsuf_nc := FideCutset.walk_isNoCastle_of_rights_empty hEmpty suf
      have hfull_nc := (ChessRules.Walk.isNoCastle_append_iff origPrefix suf).mpr ⟨hNC, hsuf_nc⟩
      exact hPaired m hmate ⟨origPrefix.append suf, hfull_nc, horig⟩
    · -- (B2 sink Z)
      have hZm := FideCutset.forward_closed_walk hZ_closed hZv suf
      exact hZ_fide_paired m hZm hmate ⟨origPrefix.append suf, horig⟩
  have hW75_imp_B75 : ∀ m : fideChessRules.State, fideChessRules.isMate m →
      FideCutset.FideReachW_75only fideChessRules m →
      FideCutset.FideReachB_75only fideChessRules m := by
    intro m hm ⟨w, h75⟩
    have hnotC : ¬ C m := fun hCm => hNoMate m hCm hm
    rcases @FideCutset.walk_first_exit_chess_dec fideChessRules C hDecC
        (fideChessRules.startFor Color.white) m w hStart hnotC with
      ⟨u, v, w₁, mv, hstep, w₂, hall, hCu, hnv, hdec⟩
    rw [hdec] at h75
    have hw₁_cb : ChessRules.Walk.ClockBound 149 149 0 w₁ :=
      FideCutset.clockBound_prefix_of_append_cons w₁ mv hstep w₂ h75
    let origPrefix : fideChessRules.Walk (fideChessRules.startFor Color.white) v :=
      w₁.append (.cons mv hstep (.nil v))
    have horig : ChessRules.Walk.ClockBound 149 150 0 (origPrefix.append w₂) := by
      rw [← FideCutset.walk_append_cons_eq_snoc w₁ mv hstep w₂]
      exact h75
    rcases hExit w₁ mv hstep hall hCu hnv hw₁_cb with hDir | ⟨bound, Pocket, d₀, hd₀, hPok₀, hPokNoMate, hPokStep⟩
    · exact hDirect75 origPrefix w₂ hm horig hDir
    · have hAux : ∀ (n d : Nat), d ≤ n → d < bound →
          ∀ {x : fideChessRules.State} (pref : fideChessRules.Walk (fideChessRules.startFor Color.white) x)
            (rem : fideChessRules.Walk x m),
            ChessRules.Walk.ClockBound 149 150 0 (pref.append rem) →
            Pocket d pref →
            FideCutset.FideReachB_75only fideChessRules m := by
        intro n
        induction n with
        | zero =>
          intro d hd0 hd x pref rem hcb hPok
          cases rem with
          | nil => exact False.elim (hPokNoMate d _ pref hd hPok hm)
          | @cons _ y _ mv' hstep' rest =>
            have hprefCb := FideCutset.clockBound_prefix_of_append_cons pref mv' hstep' rest hcb
            let pref' : fideChessRules.Walk (fideChessRules.startFor Color.white) y :=
              pref.append (.cons mv' hstep' (.nil y))
            have hcb' : ChessRules.Walk.ClockBound 149 150 0 (pref'.append rest) := by
              rw [← FideCutset.walk_append_cons_eq_snoc pref mv' hstep' rest]; exact hcb
            rcases hPokStep d x y pref mv' hstep' hd hPok hprefCb with ⟨d', hd'_lt, _⟩ | hDir
            · exact False.elim (Nat.not_lt_zero d' (Nat.lt_of_lt_of_le hd'_lt hd0))
            · exact hDirect75 pref' rest hm hcb' hDir
        | succ n ih =>
          intro d hdn hd x pref rem hcb hPok
          cases rem with
          | nil => exact False.elim (hPokNoMate d _ pref hd hPok hm)
          | @cons _ y _ mv' hstep' rest =>
            have hprefCb := FideCutset.clockBound_prefix_of_append_cons pref mv' hstep' rest hcb
            let pref' : fideChessRules.Walk (fideChessRules.startFor Color.white) y :=
              pref.append (.cons mv' hstep' (.nil y))
            have hcb' : ChessRules.Walk.ClockBound 149 150 0 (pref'.append rest) := by
              rw [← FideCutset.walk_append_cons_eq_snoc pref mv' hstep' rest]; exact hcb
            rcases hPokStep d x y pref mv' hstep' hd hPok hprefCb with ⟨d', hd'_lt, hPok'⟩ | hDir
            · have hd'_le : d' ≤ n := Nat.le_of_succ_le_succ (Nat.le_trans hd'_lt hdn)
              exact ih d' hd'_le (Nat.lt_trans hd'_lt hd) pref' rest hcb' hPok'
            · exact hDirect75 pref' rest hm hcb' hDir
      exact hAux d₀ d₀ (Nat.le_refl d₀) hd₀ origPrefix w₂ horig hPok₀
  have hPairAll : ∀ m : FidePos, fideChessRules.isMate m →
      (FideCutset.FideReachW fideChessRules k m ↔ FideCutset.FideReachB fideChessRules k m) ∧
      (FideCutset.FideReachW fideChessRules k m ↔ FideCutset.FideReachW fideChessRules k (tau m)) ∧
      (FideCutset.FideReachW_75only fideChessRules m ↔ FideCutset.FideReachB_75only fideChessRules m) := by
    intro m hm
    have h75 : FideCutset.FideReachW_75only fideChessRules m ↔
        FideCutset.FideReachB_75only fideChessRules m := by
      constructor
      · exact hW75_imp_B75 m hm
      · intro hB
        have hWm' : FideCutset.FideReachW_75only fideChessRules (tau m) :=
          (FideCutset.fideReachB_75only_iff_fideReachW_75only_mirror fideChessRules m).mp hB
        have hm' : fideChessRules.isMate (tau m) := (fideChessRules.mirror_isMate m).mpr hm
        have hBm' := hW75_imp_B75 (tau m) hm' hWm'
        have hWmm := (FideCutset.fideReachB_75only_iff_fideReachW_75only_mirror fideChessRules (tau m)).mp hBm'
        change FideCutset.FideReachW_75only fideChessRules (tau (tau m)) at hWmm
        rwa [tau_involutive m] at hWmm
    have hWB : FideCutset.FideReachW fideChessRules k m ↔ FideCutset.FideReachB fideChessRules k m := by
      unfold FideCutset.FideReachW FideCutset.FideReachB
      rw [fide_chess_fideReach_kfold_eq_75only Color.white hk m,
          fide_chess_fideReach_kfold_eq_75only Color.black hk m]
      exact h75
    have hWM : FideCutset.FideReachW fideChessRules k m ↔ FideCutset.FideReachW fideChessRules k (tau m) := by
      unfold FideCutset.FideReachW
      rw [fide_chess_fideReach_kfold_eq_75only Color.white hk m,
          fide_chess_fideReach_kfold_eq_75only Color.white hk (tau m)]
      exact h75.trans (FideCutset.fideReachB_75only_iff_fideReachW_75only_mirror fideChessRules m)
    exact ⟨hWB, hWM, h75⟩
  exact ⟨hPairAll, ⟨FideCutset.mirrorBijectionOfFidePairing fideChessRules k (fun m hm => (hPairAll m hm).2.1)⟩⟩

/-!
## 10. Concrete 8×8 Perft Theorems & Fool's Mate Non-Vacuity Witness
-/

/-- Exact `perft 1 startPos = 20` proved inside the Lean 4 kernel (`0` axioms). -/
theorem perft1_startPos : perft 1 startPos = 20 := rfl

/-- Exact `perft 2 startPos = 400` proved inside the Lean 4 kernel (`0` axioms). -/
theorem perft2_startPos : perft 2 startPos = 400 := rfl

theorem startPos_not_checkmate : isCheckmate startPos = false := rfl

theorem startPos_not_stalemate : isStalemate startPos = false := rfl

/-- Concrete 4-ply Fool's Mate (`1. f3 e5 2. g4 Qh4#`) certifying non-vacuity of
    `fideChessRules.Walk`, `isCheckmate`, `FideCutset.FideReachW`, and its `τ`-mirror
    White-winning checkmate from `tau startPos` (`1... f6 2. e4 g5 3. Qh5#`). -/
def foolsMove1 : RichMove := .normal Sq.f2 Sq.f3 .pawn false
def foolsMove2 : RichMove := .doublePawn Sq.e7 Sq.e5
def foolsMove3 : RichMove := .doublePawn Sq.g2 Sq.g4
def foolsMove4 : RichMove := .normal Sq.d8 Sq.h4 .queen false

def foolsPos1 : FidePos := applyMove startPos foolsMove1
def foolsPos2 : FidePos := applyMove foolsPos1 foolsMove2
def foolsPos3 : FidePos := applyMove foolsPos2 foolsMove3
def foolsMatePos : FidePos := applyMove foolsPos3 foolsMove4

def foolsMateWalk : fideChessRules.Walk startPos foolsMatePos :=
  ChessRules.Walk.cons (R := fideChessRules) (s₁ := foolsPos1) foolsMove1 ⟨by decide, rfl⟩
    (ChessRules.Walk.cons (R := fideChessRules) (s₁ := foolsPos2) foolsMove2 ⟨by decide, rfl⟩
      (ChessRules.Walk.cons (R := fideChessRules) (s₁ := foolsPos3) foolsMove3 ⟨by decide, rfl⟩
        (ChessRules.Walk.cons (R := fideChessRules) (s₁ := foolsMatePos) foolsMove4 ⟨by decide, rfl⟩
          (ChessRules.Walk.nil (R := fideChessRules) foolsMatePos))))

theorem foolsMate_fide_witness :
    isCheckmate foolsMatePos = true ∧
    foolsMatePos.stm = Color.white ∧
    isCheckmate (tau foolsMatePos) = true ∧
    (tau foolsMatePos).stm = Color.black ∧
    FideCutset.FideReachW fideChessRules 5 foolsMatePos ∧
    FideCutset.FideReachB fideChessRules 5 (tau foolsMatePos) := by
  have hm : isCheckmate foolsMatePos = true := by decide
  have hcb : ChessRules.Walk.ClockBound 149 150 0 foolsMateWalk := by
    simp [foolsMateWalk, ChessRules.Walk.ClockBound, ChessRules.stepClock, fideChessRules,
      RichMove.isReset, foolsMove1, foolsMove2, foolsMove3, foolsMove4]
  have hW : FideCutset.FideReachW fideChessRules 5 foolsMatePos :=
    (fide_chess_fideReach_kfold_eq_75only Color.white (by decide) foolsMatePos).mpr
      ⟨foolsMateWalk, hcb⟩
  have hB : FideCutset.FideReachB fideChessRules 5 (tau foolsMatePos) := by
    apply (fide_chess_fideReach_kfold_eq_75only Color.black (by decide) (tau foolsMatePos)).mpr
    have h75 : FideCutset.FideReachW_75only fideChessRules foolsMatePos := ⟨foolsMateWalk, hcb⟩
    have hmir := (FideCutset.fideReachB_75only_iff_fideReachW_75only_mirror fideChessRules (tau foolsMatePos)).mpr
    change FideCutset.FideReachW_75only fideChessRules (tau (tau foolsMatePos)) → _ at hmir
    rw [tau_involutive] at hmir
    exact hmir h75
  exact ⟨hm, rfl, by rw [tau_isCheckmate]; exact hm, rfl, hW, hB⟩

end Checkmate.Chess
