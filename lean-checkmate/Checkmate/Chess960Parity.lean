/-
  Checkmate/Chess960Parity.lean

  Concrete 8×8 kernel-verified Lean 4 proofs (`by decide`, ZERO `native_decide`,
  ZERO `sorry`, ZERO `Classical.choice`, ZERO custom axioms) of:

  1. Chess960 move graph on well-formed inputs (`stepMove?`, `hasLegalMove`, `isCheckmate`,
     `chess960Graph`), supporting effective EP (`effEp = true`, `V_leg`)
     and raw FEN targets after every double push (`effEp = false`, `V_FEN`), with
     algebraic vertical-mirror symmetry (`stepMove?_mirror`, `isCheckmate_mirror`) and
     constructive finite-graph reachability decidability (`decidableReachOfFinite`,
     ZERO `Classical.choice`).

  2. Positive reach and mate witnesses for V1. Opposite-start exclusion is external.
     - `M_VAMP_30` (`r1b1kb1r/ppppp1p1/4NpQp/8/N7/1P6/PP1PPPPP/nRB1KB1R b Kkq -`):
       concrete 29-ply legal game from `startPos`, concrete 8×8 White-delivered checkmate
       (Black king in check from `Qg6`, ZERO legal Black replies across ALL FIDE moves).
     - `M_B_VAMP_30` (`Nrb1kb1r/pp1ppppp/1p6/8/n7/4nPqP/PPPPP1P1/R1B1KB1R w KQk -`):
       concrete 28-ply legal game from `startPos`, concrete 8×8 Black-delivered checkmate
       (White king in check from `Qg3`, ZERO legal White replies across ALL FIDE moves).
     - `tau(M_VAMP_30)` 38-ply board-only pairing witness: concrete 38-ply legal game from
       `startPos` reaching `(M_VAMP_30.board.mirror, white)` with `cr = k` (exact board+stm
       checkmate match, distinct castling rights `k ≠ KQk`), certifying cleanly why
       `M_VAMP_30` is paired once castling rights are dropped.

  3. Concrete 8×8 Class-S Chess960 (`108 / 960`) Zero-Vampire & Even-Parity Theorem
     (`V11` Theorem 1.1 & Corollary 1.2):
     - Exact FIDE Scharnagl enumeration of all `960` Chess960 back ranks (`length = 960`,
       `Nodup`, all valid Chess960 arrays, `#518 = RNBQKBNR`).
     - Exact Class-S predicate (`QNN`/`NQN`/`NNQ` contiguous on rank 1/8: `108` Class-S,
       `852` non-Class-S, `#518 ∉ Class S`).
     - Kernel-checked (`by decide`) 13-ply legal Chess960 move sequences transforming
       `s_0(A) ~> τ(s_0(A))` while preserving `cr = KQkq` and `ep = none` on EVERY ply
       for ALL `108 / 108` Class-S arrays!
     - Direct bridge to `Checkmate.VampireParity.card_reachable_even_of_no_vampires` and
       `card_reachable_layer_even_of_no_vampires`, proving that for EVERY Class-S Chess960
       array (`108 / 960`), under both `V_leg` and `V_FEN`:
         (a) zero vampires exist anywhere in the concrete 8×8 game (`∀ v, ¬ Vampire G v`),
         (b) total reachable legal-position count is strictly EVEN (`% 2 = 0`),
         (c) every `τ`-invariant layer (piece count, pawn count, checkmates, etc.) is EVEN,
         (d) exact color symmetry of reachable checkmates (`W_{960}(A) = B_{960}(A)`).

  Pure Lean 4 core (zero Mathlib, zero `sorry`, zero `native_decide`, zero `Classical.choice`).
-/

import Checkmate.Chess.Basic
import Checkmate.Chess.Attacks
import Checkmate.VampireParity

namespace Checkmate
namespace Chess960Parity

open Checkmate.Chess
open Checkmate.CageExitCutset
open Checkmate.VampireParity

/-!
## Part 1: Concrete 8×8 State Space, Chess960 Back Ranks, and Exact FIDE/960 Rules
-/

/-- Concrete full 4-field chess state: `(board, turn, castling rights, en passant square)`. -/
abbrev ChessState := FullState Board Sq

/-- Exact vertical-rank + color + turn + rights + ep mirror involution `τ` on `ChessState`. -/
def mirrorState (s : ChessState) : ChessState :=
  s.mirror Board.mirror Sq.flipRank

theorem mirrorState_invol (s : ChessState) : mirrorState (mirrorState s) = s := by
  cases s with
  | mk b t r ep =>
    unfold mirrorState FullState.mirror
    simp only [Board.mirror_invol, Color.flip_flip, Rights.mirror_mirror]
    cases ep with
    | none => rfl
    | some e => simp [Sq.flipRank_invol]

theorem mirrorState_fpf (s : ChessState) : mirrorState s ≠ s :=
  fullState_mirror_fpf Board.mirror Sq.flipRank s

/-- Symbolic `FiniteType ChessState` (zero enumeration of `13^64` states). -/
def finiteTypeChessState : FiniteType ChessState :=
  finiteTypeFullState finiteTypeBoard finiteTypeSq

/-- Castling home files for a FIDE Chess960 (or standard `#518`) starting array. -/
structure CastleConfig where
  kFile : File
  qRookFile : File
  kRookFile : File
  deriving DecidableEq, Repr

/-- Standard FIDE `#518` castling configuration (`Ke1`, `Ra1`, `Rh1`). -/
def standardCastleConfig : CastleConfig :=
  ⟨.fe, .fa, .fh⟩

/-- Back-rank arrangement of the 8 home files (`a..h`). -/
structure BackRank where
  f0 : PieceKind
  f1 : PieceKind
  f2 : PieceKind
  f3 : PieceKind
  f4 : PieceKind
  f5 : PieceKind
  f6 : PieceKind
  f7 : PieceKind
  deriving DecidableEq, Repr

namespace BackRank

def get (A : BackRank) : File → PieceKind
  | .fa => A.f0 | .fb => A.f1 | .fc => A.f2 | .fd => A.f3
  | .fe => A.f4 | .ff => A.f5 | .fg => A.f6 | .fh => A.f7

def toRow (A : BackRank) (c : Color) : Row :=
  ⟨some ⟨c, A.f0⟩, some ⟨c, A.f1⟩, some ⟨c, A.f2⟩, some ⟨c, A.f3⟩,
   some ⟨c, A.f4⟩, some ⟨c, A.f5⟩, some ⟨c, A.f6⟩, some ⟨c, A.f7⟩⟩

theorem toRow_mirror (A : BackRank) (c : Color) :
    (A.toRow c).mirror = A.toRow c.flip := by
  cases A; rfl

/-- Starting 8×8 board for Chess960 back rank `A` (identical files on ranks 1 and 8). -/
def startBoard (A : BackRank) : Board :=
  ⟨A.toRow .white, Board.startRank2, Row.empty, Row.empty,
   Row.empty, Row.empty, Board.startRank7, A.toRow .black⟩

@[simp] theorem startBoard_mirror (A : BackRank) : A.startBoard.mirror = A.startBoard := by
  cases A; rfl

/-- Starting full state `s_0(A) = (startBoard(A), white, KQkq, none)`. -/
def startState (A : BackRank) : ChessState :=
  ⟨A.startBoard, .white, Rights.all, none⟩

theorem mirrorState_startState (A : BackRank) :
    mirrorState A.startState = ⟨A.startBoard, .black, Rights.all, none⟩ := by
  unfold mirrorState startState FullState.mirror
  simp only [startBoard_mirror]
  rfl

/-- Files holding piece kind `k` in `A`, in left-to-right order `a..h`. -/
def filesOf (A : BackRank) (k : PieceKind) : List File :=
  File.all.filter (fun f => A.get f == k)

/-- Extract the Chess960 castling home files `(kFile, qRookFile, kRookFile)` from `A`. -/
def castleConfig (A : BackRank) : CastleConfig :=
  let kf : File := match A.filesOf .king with | [] => .fe | f :: _ => f
  let (qr, kr) : File × File :=
    match A.filesOf .rook with
    | [] => (.fa, .fh)
    | r1 :: rest =>
      match rest with
      | [] => (.fa, .fh)
      | r2 :: _ => (r1, r2)
  ⟨kf, qr, kr⟩

end BackRank

/-- Standard FIDE `#518` back rank `RNBQKBNR`. -/
def standardBackRank : BackRank :=
  ⟨.rook, .knight, .bishop, .queen, .king, .bishop, .knight, .rook⟩

theorem standardBackRank_startBoard : standardBackRank.startBoard = startBoard := rfl
theorem standardBackRank_castleConfig : standardBackRank.castleConfig = standardCastleConfig := rfl

/-! ### Exact FIDE & Chess960 Move Representation -/

/-- A concrete FIDE / Chess960 move: normal/capture/ep/promotion or kingside/queenside castling. -/
inductive Move where
  | normal (src dst : Sq) (promo : Option PromoKind := none)
  | castleKingside
  | castleQueenside
  deriving DecidableEq, Repr

namespace Move

def mirror : Move → Move
  | .normal src dst promo => .normal src.flipRank dst.flipRank promo
  | .castleKingside       => .castleKingside
  | .castleQueenside      => .castleQueenside

@[simp] theorem mirror_invol (m : Move) : m.mirror.mirror = m := by
  cases m with
  | normal src dst promo => simp [mirror]
  | castleKingside => rfl
  | castleQueenside => rfl

/-- Symbolic finite enumeration of all syntactically possible `Move` values (never evaluated in `decide`). -/
def allPromos : List (Option PromoKind) :=
  none :: PromoKind.all.map some

def all : List Move :=
  .castleKingside :: .castleQueenside ::
    Sq.all.flatMap (fun src =>
      Sq.all.flatMap (fun dst =>
        allPromos.map (fun pr => .normal src dst pr)))

theorem mem_allPromos (pr : Option PromoKind) : pr ∈ allPromos := by
  cases pr with
  | none => exact List.mem_cons_self
  | some pk =>
    exact List.mem_cons_of_mem none (List.mem_map.mpr ⟨pk, PromoKind.mem_all pk, rfl⟩)

theorem mem_all (m : Move) : m ∈ all := by
  cases m with
  | castleKingside => exact List.mem_cons_self
  | castleQueenside => exact List.mem_cons_of_mem _ List.mem_cons_self
  | normal src dst pr =>
    refine List.mem_cons_of_mem _ (List.mem_cons_of_mem _ ?_)
    exact List.mem_flatMap.mpr ⟨src, Sq.mem_all src,
      List.mem_flatMap.mpr ⟨dst, Sq.mem_all dst,
        List.mem_map.mpr ⟨pr, mem_allPromos pr, rfl⟩⟩⟩

end Move

/-! ### Exact Geometry, Castling, En Passant, and Step Transition -/

def pawnDir : Color → Int
  | .white => 1
  | .black => -1

def pawnStartRank : Color → Rank
  | .white => .r2
  | .black => .r7

def pawnPromoRank : Color → Rank
  | .white => .r8
  | .black => .r1

def homeRank : Color → Rank
  | .white => .r1
  | .black => .r8

theorem pawnDir_flip (c : Color) : pawnDir c.flip = -pawnDir c := by
  cases c <;> rfl

theorem pawnStartRank_flip (c : Color) : pawnStartRank c.flip = (pawnStartRank c).flip := by
  cases c <;> rfl

theorem pawnPromoRank_flip (c : Color) : pawnPromoRank c.flip = (pawnPromoRank c).flip := by
  cases c <;> rfl

theorem homeRank_flip (c : Color) : homeRank c.flip = (homeRank c).flip := by
  cases c <;> rfl

/-- Bounded outward ray clearance test: true iff `dst` lies strictly along `(df, dr)` from `cur`
    within `fuel` steps and every strictly intermediate square is empty. -/
def clearRayAux : Nat → Board → Sq → Sq → Int → Int → Bool
  | 0, _, _, _, _, _ => false
  | fuel + 1, b, cur, dst, df, dr =>
    match cur.offset? df dr with
    | none => false
    | some nxt =>
      if nxt == dst then true
      else
        match b.get nxt with
        | none => clearRayAux fuel b nxt dst df dr
        | some _ => false

theorem clearRayAux_mirror (fuel : Nat) (b : Board) (cur dst : Sq) (df dr : Int) :
    clearRayAux fuel b.mirror cur.flipRank dst.flipRank df (-dr) =
    clearRayAux fuel b cur dst df dr := by
  induction fuel generalizing cur with
  | zero => rfl
  | succ n ih =>
    unfold clearRayAux
    rw [Sq.offset?_flipRank]
    cases cur.offset? df dr with
    | none => rfl
    | some nxt =>
      simp only [Option.map_some]
      have hbeq : (nxt.flipRank == dst.flipRank) = (nxt == dst) := by
        cases h1 : (nxt == dst) with
        | true =>
          have hEq := beq_iff_eq.mp h1
          subst hEq; simp
        | false =>
          cases h2 : (nxt.flipRank == dst.flipRank) with
          | false => rfl
          | true =>
            have hEq := Sq.flipRank_inj (beq_iff_eq.mp h2)
            rw [hEq, beq_self_eq_true] at h1
            cases h1
      rw [hbeq]
      cases (nxt == dst) with
      | true => rfl
      | false =>
        simp only [Board.get_mirror, Sq.flipRank_invol]
        cases b.get nxt with
        | none => exact ih nxt
        | some _ => rfl

private theorem offset_beq_mirror (src dst : Sq) (df dr : Int) :
    (src.flipRank.offset? df (-dr) == some dst.flipRank) = (src.offset? df dr == some dst) := by
  rw [Sq.offset?_flipRank]
  cases src.offset? df dr with
  | none => rfl
  | some s =>
    simp only [Option.map_some]
    cases h1 : (some s == some dst) with
    | true =>
      have hEq := Option.some.inj (beq_iff_eq.mp h1)
      subst hEq; simp
    | false =>
      cases h2 : (some s.flipRank == some dst.flipRank) with
      | false => rfl
      | true =>
        have hEq := Sq.flipRank_inj (Option.some.inj (beq_iff_eq.mp h2))
        rw [hEq, beq_self_eq_true] at h1
        cases h1

private theorem offset_pair_beq_mirror (src dst : Sq) (df dr : Int) :
    (src.flipRank.offset? df (-dr) == some dst.flipRank ||
     src.flipRank.offset? df dr == some dst.flipRank) =
    (src.offset? df (-dr) == some dst || src.offset? df dr == some dst) := by
  have h1 := offset_beq_mirror src dst df dr
  have h2 := offset_beq_mirror src dst df (-dr)
  rw [Int.neg_neg] at h2
  rw [h1, h2, Bool.or_comm]

def isKnightStep (src dst : Sq) : Bool :=
  (src.offset? (-2) (-1) == some dst || src.offset? (-2) 1 == some dst) ||
  (src.offset? (-1) (-2) == some dst || src.offset? (-1) 2 == some dst) ||
  (src.offset? 1 (-2) == some dst    || src.offset? 1 2 == some dst) ||
  (src.offset? 2 (-1) == some dst    || src.offset? 2 1 == some dst)

def isKingStep (src dst : Sq) : Bool :=
  (src.offset? (-1) (-1) == some dst || src.offset? (-1) 1 == some dst) ||
  (src.offset? 0 (-1) == some dst    || src.offset? 0 1 == some dst) ||
  (src.offset? 1 (-1) == some dst    || src.offset? 1 1 == some dst) ||
  src.offset? (-1) 0 == some dst     || src.offset? 1 0 == some dst

def isOrthoClear (b : Board) (src dst : Sq) : Bool :=
  (clearRayAux 7 b src dst 0 (-1) || clearRayAux 7 b src dst 0 1) ||
  clearRayAux 7 b src dst (-1) 0 ||
  clearRayAux 7 b src dst 1 0

def isDiagClear (b : Board) (src dst : Sq) : Bool :=
  (clearRayAux 7 b src dst (-1) (-1) || clearRayAux 7 b src dst (-1) 1) ||
  (clearRayAux 7 b src dst 1 (-1)    || clearRayAux 7 b src dst 1 1)

def isQueenClear (b : Board) (src dst : Sq) : Bool :=
  isOrthoClear b src dst || isDiagClear b src dst

theorem isKnightStep_mirror (src dst : Sq) :
    isKnightStep src.flipRank dst.flipRank = isKnightStep src dst := by
  unfold isKnightStep
  rw [offset_pair_beq_mirror src dst (-2) 1,
      offset_pair_beq_mirror src dst (-1) 2,
      offset_pair_beq_mirror src dst 1 2,
      offset_pair_beq_mirror src dst 2 1]

theorem isKingStep_mirror (src dst : Sq) :
    isKingStep src.flipRank dst.flipRank = isKingStep src dst := by
  unfold isKingStep
  have hL := offset_beq_mirror src dst (-1) 0
  have hR := offset_beq_mirror src dst 1 0
  rw [Int.neg_zero] at hL hR
  rw [offset_pair_beq_mirror src dst (-1) 1,
      offset_pair_beq_mirror src dst 0 1,
      offset_pair_beq_mirror src dst 1 1,
      hL, hR]

private theorem clearRay_pair_mirror (b : Board) (src dst : Sq) (df dr : Int) :
    (clearRayAux 7 b.mirror src.flipRank dst.flipRank df (-dr) ||
     clearRayAux 7 b.mirror src.flipRank dst.flipRank df dr) =
    (clearRayAux 7 b src dst df (-dr) || clearRayAux 7 b src dst df dr) := by
  have h1 := clearRayAux_mirror 7 b src dst df dr
  have h2 := clearRayAux_mirror 7 b src dst df (-dr)
  rw [Int.neg_neg] at h2
  rw [h1, h2, Bool.or_comm]

theorem isOrthoClear_mirror (b : Board) (src dst : Sq) :
    isOrthoClear b.mirror src.flipRank dst.flipRank = isOrthoClear b src dst := by
  unfold isOrthoClear
  have hL := clearRayAux_mirror 7 b src dst (-1) 0
  have hR := clearRayAux_mirror 7 b src dst 1 0
  rw [Int.neg_zero] at hL hR
  rw [clearRay_pair_mirror b src dst 0 1, hL, hR]

theorem isDiagClear_mirror (b : Board) (src dst : Sq) :
    isDiagClear b.mirror src.flipRank dst.flipRank = isDiagClear b src dst := by
  unfold isDiagClear
  rw [clearRay_pair_mirror b src dst (-1) 1, clearRay_pair_mirror b src dst 1 1]

theorem isQueenClear_mirror (b : Board) (src dst : Sq) :
    isQueenClear b.mirror src.flipRank dst.flipRank = isQueenClear b src dst := by
  unfold isQueenClear
  rw [isOrthoClear_mirror, isDiagClear_mirror]

/-- Exact FIDE & Chess960 castling-rights update on a non-castling move `src → dst`. -/
def updateRights (cfg : CastleConfig) (r : Rights) (src dst : Sq) : Rights :=
  let wkSq  : Sq := ⟨cfg.kFile, .r1⟩
  let bkSq  : Sq := ⟨cfg.kFile, .r8⟩
  let wqRSq : Sq := ⟨cfg.qRookFile, .r1⟩
  let wkRSq : Sq := ⟨cfg.kRookFile, .r1⟩
  let bqRSq : Sq := ⟨cfg.qRookFile, .r8⟩
  let bkRSq : Sq := ⟨cfg.kRookFile, .r8⟩
  let touch (s : Sq) : Bool := src == s || dst == s
  { wk := r.wk && !(touch wkSq || touch wkRSq)
    wq := r.wq && !(touch wkSq || touch wqRSq)
    bk := r.bk && !(touch bkSq || touch bkRSq)
    bq := r.bq && !(touch bkSq || touch bqRSq) }

private theorem sq_beq_flipRank (s₁ s₂ : Sq) :
    (s₁.flipRank == s₂.flipRank) = (s₁ == s₂) := by
  cases h1 : (s₁ == s₂) with
  | true =>
    have hEq := beq_iff_eq.mp h1
    subst hEq; simp
  | false =>
    cases h2 : (s₁.flipRank == s₂.flipRank) with
    | false => rfl
    | true =>
      have hEq := Sq.flipRank_inj (beq_iff_eq.mp h2)
      rw [hEq, beq_self_eq_true] at h1
      cases h1

theorem updateRights_mirror (cfg : CastleConfig) (r : Rights) (src dst : Sq) :
    (updateRights cfg r src dst).mirror =
    updateRights cfg r.mirror src.flipRank dst.flipRank := by
  unfold updateRights Rights.mirror
  dsimp only
  have h1 : (⟨cfg.kFile, .r8⟩ : Sq) = (⟨cfg.kFile, .r1⟩ : Sq).flipRank := rfl
  have h2 : (⟨cfg.kFile, .r1⟩ : Sq) = (⟨cfg.kFile, .r8⟩ : Sq).flipRank := rfl
  have h3 : (⟨cfg.kRookFile, .r8⟩ : Sq) = (⟨cfg.kRookFile, .r1⟩ : Sq).flipRank := rfl
  have h4 : (⟨cfg.kRookFile, .r1⟩ : Sq) = (⟨cfg.kRookFile, .r8⟩ : Sq).flipRank := rfl
  have h5 : (⟨cfg.qRookFile, .r8⟩ : Sq) = (⟨cfg.qRookFile, .r1⟩ : Sq).flipRank := rfl
  have h6 : (⟨cfg.qRookFile, .r1⟩ : Sq) = (⟨cfg.qRookFile, .r8⟩ : Sq).flipRank := rfl
  simp only [h1, h3, h5, sq_beq_flipRank]
  rw [← h1, ← h3, ← h5]
  simp only [h2, h4, h6, sq_beq_flipRank]

/-- Clear both castling rights of color `c` (used after castling). -/
def clearSideRights (c : Color) (r : Rights) : Rights :=
  match c with
  | .white => { r with wk := false, wq := false }
  | .black => { r with bk := false, bq := false }

theorem clearSideRights_mirror (c : Color) (r : Rights) :
    (clearSideRights c r).mirror = clearSideRights c.flip r.mirror := by
  cases c <;> cases r <;> rfl

/-- True iff color `att` has a legal en passant capture onto `mid` taking the pawn on `dst`
    (FIDE Art. 9.2.2 effective en passant legality). -/
def canCaptureEpFrom (b : Board) (att : Color) (mid dst : Sq) (df : Int) : Bool :=
  match dst.offset? df 0 with
  | none => false
  | some epSrc =>
    if b.get epSrc == some ⟨att, .pawn⟩ then
      let b' := ((b.set epSrc none).set dst none).set mid (some ⟨att, .pawn⟩)
      !inCheck b' att
    else false

def canCaptureEp (b : Board) (att : Color) (mid dst : Sq) : Bool :=
  canCaptureEpFrom b att mid dst (-1) || canCaptureEpFrom b att mid dst 1

theorem canCaptureEpFrom_mirror (b : Board) (att : Color) (mid dst : Sq) (df : Int) :
    canCaptureEpFrom b.mirror att.flip mid.flipRank dst.flipRank df =
    canCaptureEpFrom b att mid dst df := by
  unfold canCaptureEpFrom
  have hoff := Sq.offset?_flipRank dst df 0
  rw [Int.neg_zero] at hoff
  rw [hoff]
  cases dst.offset? df 0 with
  | none => rfl
  | some epSrc =>
    simp only [Option.map_some, Board.get_mirror, Sq.flipRank_invol]
    have hp : (⟨att.flip, .pawn⟩ : Piece) = (⟨att, .pawn⟩ : Piece).flip := rfl
    rw [hp, optPiece_map_flip_beq_some]
    cases (b.get epSrc == some ⟨att, .pawn⟩) with
    | false => rfl
    | true =>
      have hset :
          (((b.mirror.set epSrc.flipRank none).set dst.flipRank none).set mid.flipRank
            (some (⟨att, .pawn⟩ : Piece).flip)) =
          (((b.set epSrc none).set dst none).set mid (some ⟨att, .pawn⟩)).mirror := by
        simp [Board.set_mirror]
      rw [hset, inCheck_mirror]

theorem canCaptureEp_mirror (b : Board) (att : Color) (mid dst : Sq) :
    canCaptureEp b.mirror att.flip mid.flipRank dst.flipRank =
    canCaptureEp b att mid dst := by
  unfold canCaptureEp
  rw [canCaptureEpFrom_mirror, canCaptureEpFrom_mirror]

/-- All-8-files universal conjunction (zero list allocation). -/
def allFiles (p : File → Bool) : Bool :=
  p .fa && p .fb && p .fc && p .fd && p .fe && p .ff && p .fg && p .fh

theorem allFiles_congr {p q : File → Bool} (h : ∀ f, p f = q f) :
    allFiles p = allFiles q := by
  unfold allFiles
  rw [h .fa, h .fb, h .fc, h .fd, h .fe, h .ff, h .fg, h .fh]

/-- True iff file `f` lies in the closed interval `[min(a, b), max(a, b)]`. -/
def inFileRange (a b f : File) : Bool :=
  let lo := min a.toNat b.toNat
  let hi := max a.toNat b.toNat
  decide (lo ≤ f.toNat ∧ f.toNat ≤ hi)

/-- Exact FIDE & Chess960 castling transition (`kingside = true` for `O-O`, `false` for `O-O-O`). -/
def stepCastle? (cfg : CastleConfig) (s : ChessState) (kingside : Bool) : Option ChessState :=
  let c := s.turn
  let hasRight :=
    match c, kingside with
    | .white, true  => s.rights.wk
    | .white, false => s.rights.wq
    | .black, true  => s.rights.bk
    | .black, false => s.rights.bq
  if !hasRight then none
  else
    let r := homeRank c
    let kSrcF := cfg.kFile
    let rSrcF := if kingside then cfg.kRookFile else cfg.qRookFile
    let kDstF : File := if kingside then .fg else .fc
    let rDstF : File := if kingside then .ff else .fd
    if kSrcF == rSrcF then none
    else
      let kSrc : Sq := ⟨kSrcF, r⟩
      let rSrc : Sq := ⟨rSrcF, r⟩
      let kDst : Sq := ⟨kDstF, r⟩
      let rDst : Sq := ⟨rDstF, r⟩
      let b := s.placement
      if b.get kSrc != some ⟨c, .king⟩ || b.get rSrc != some ⟨c, .rook⟩ then none
      else
        let pathClear := allFiles (fun f =>
          if (inFileRange kSrcF kDstF f || inFileRange rSrcF rDstF f) && f != kSrcF && f != rSrcF
          then b.get ⟨f, r⟩ == none
          else true)
        if !pathClear then none
        else
          let kingSafe := allFiles (fun f =>
            if inFileRange kSrcF kDstF f then !sqAttackedBy b ⟨f, r⟩ c.flip
            else true)
          if !kingSafe then none
          else
            let b' := (((b.set kSrc none).set rSrc none).set kDst (some ⟨c, .king⟩)).set rDst (some ⟨c, .rook⟩)
            if inCheck b' c then none
            else some ⟨b', c.flip, clearSideRights c s.rights, none⟩

private theorem optPiece_map_flip_beq_none (p : Option Piece) :
    (p.map Piece.flip == none) = (p == none) := by
  cases p <;> rfl

private theorem bool_false_or_true (b : Bool) : b = false ∨ b = true := by
  cases b <;> simp

theorem stepCastle?_mirror (cfg : CastleConfig) (s : ChessState) (kingside : Bool) :
    stepCastle? cfg (mirrorState s) kingside =
    (stepCastle? cfg s kingside).map mirrorState := by
  cases s with
  | mk b c rights ep =>
    unfold stepCastle? mirrorState FullState.mirror
    dsimp only
    have hHas :
        (match c.flip, kingside with
         | .white, true  => rights.mirror.wk
         | .white, false => rights.mirror.wq
         | .black, true  => rights.mirror.bk
         | .black, false => rights.mirror.bq) =
        (match c, kingside with
         | .white, true  => rights.wk
         | .white, false => rights.wq
         | .black, true  => rights.bk
         | .black, false => rights.bq) := by
      cases c <;> cases kingside <;> cases rights <;> rfl
    rw [hHas]
    cases (match c, kingside with
           | .white, true => rights.wk | .white, false => rights.wq
           | .black, true => rights.bk | .black, false => rights.bq) with
    | false => rfl
    | true =>
      cases (cfg.kFile == (if kingside then cfg.kRookFile else cfg.qRookFile)) with
      | true => rfl
      | false =>
        rw [homeRank_flip]
        have hK : (⟨cfg.kFile, (homeRank c).flip⟩ : Sq) = (⟨cfg.kFile, homeRank c⟩ : Sq).flipRank := rfl
        have hR : (⟨if kingside then cfg.kRookFile else cfg.qRookFile, (homeRank c).flip⟩ : Sq) =
                  (⟨if kingside then cfg.kRookFile else cfg.qRookFile, homeRank c⟩ : Sq).flipRank := rfl
        have hKD : (⟨if kingside then File.fg else File.fc, (homeRank c).flip⟩ : Sq) =
                   (⟨if kingside then File.fg else File.fc, homeRank c⟩ : Sq).flipRank := rfl
        have hRD : (⟨if kingside then File.ff else File.fd, (homeRank c).flip⟩ : Sq) =
                   (⟨if kingside then File.ff else File.fd, homeRank c⟩ : Sq).flipRank := rfl
        have hpK : (⟨c.flip, .king⟩ : Piece) = (⟨c, .king⟩ : Piece).flip := rfl
        have hpR : (⟨c.flip, .rook⟩ : Piece) = (⟨c, .rook⟩ : Piece).flip := rfl
        rw [hK, hR, Board.get_mirror, Board.get_mirror, Sq.flipRank_invol, Sq.flipRank_invol]
        simp only [bne, hpK, hpR, optPiece_map_flip_beq_some]
        cases (!(b.get ⟨cfg.kFile, homeRank c⟩ == some ⟨c, .king⟩) ||
               !(b.get ⟨if kingside then cfg.kRookFile else cfg.qRookFile, homeRank c⟩ == some ⟨c, .rook⟩)) with
        | true => rfl
        | false =>
          have hPath :
              allFiles (fun f =>
                if (inFileRange cfg.kFile (if kingside then .fg else .fc) f ||
                    inFileRange (if kingside then cfg.kRookFile else cfg.qRookFile)
                      (if kingside then .ff else .fd) f) &&
                   !(f == cfg.kFile) && !(f == (if kingside then cfg.kRookFile else cfg.qRookFile))
                then b.mirror.get ⟨f, (homeRank c).flip⟩ == none
                else true) =
              allFiles (fun f =>
                if (inFileRange cfg.kFile (if kingside then .fg else .fc) f ||
                    inFileRange (if kingside then cfg.kRookFile else cfg.qRookFile)
                      (if kingside then .ff else .fd) f) &&
                   !(f == cfg.kFile) && !(f == (if kingside then cfg.kRookFile else cfg.qRookFile))
                then b.get ⟨f, homeRank c⟩ == none
                else true) := by
            apply allFiles_congr
            intro f
            have hf : (⟨f, (homeRank c).flip⟩ : Sq) = (⟨f, homeRank c⟩ : Sq).flipRank := rfl
            rw [hf, Board.get_mirror, Sq.flipRank_invol, optPiece_map_flip_beq_none]
          simp only [Bool.not_true, Bool.false_eq_true, ↓reduceIte, hPath]
          rcases bool_false_or_true (allFiles (fun f =>
            if (inFileRange cfg.kFile (if kingside then .fg else .fc) f ||
                inFileRange (if kingside then cfg.kRookFile else cfg.qRookFile)
                  (if kingside then .ff else .fd) f) &&
               !(f == cfg.kFile) && !(f == (if kingside then cfg.kRookFile else cfg.qRookFile))
            then b.get ⟨f, homeRank c⟩ == none
            else true)) with hpth | hpth
          · simp only [hpth]; rfl
          · have hSafe :
                allFiles (fun f =>
                  if inFileRange cfg.kFile (if kingside then .fg else .fc) f
                  then !sqAttackedBy b.mirror ⟨f, (homeRank c).flip⟩ c.flip.flip
                  else true) =
                allFiles (fun f =>
                  if inFileRange cfg.kFile (if kingside then .fg else .fc) f
                  then !sqAttackedBy b ⟨f, homeRank c⟩ c.flip
                  else true) := by
              apply allFiles_congr
              intro f
              have hf : (⟨f, (homeRank c).flip⟩ : Sq) = (⟨f, homeRank c⟩ : Sq).flipRank := rfl
              rw [hf, sqAttackedBy_mirror]
            simp only [hpth, Bool.not_true, Bool.false_eq_true, ↓reduceIte, hSafe]
            rcases bool_false_or_true (allFiles (fun f =>
              if inFileRange cfg.kFile (if kingside then .fg else .fc) f
              then !sqAttackedBy b ⟨f, homeRank c⟩ c.flip
              else true)) with hsf | hsf
            · simp only [hsf]; rfl
            · simp only [hsf, Bool.not_true, Bool.false_eq_true, ↓reduceIte]
              rw [hKD, hRD]
              have hb' :
                  ((((b.mirror.set (⟨cfg.kFile, homeRank c⟩ : Sq).flipRank none).set
                     (⟨if kingside then cfg.kRookFile else cfg.qRookFile, homeRank c⟩ : Sq).flipRank none).set
                     (⟨if kingside then File.fg else File.fc, homeRank c⟩ : Sq).flipRank (some (⟨c, .king⟩ : Piece).flip)).set
                     (⟨if kingside then File.ff else File.fd, homeRank c⟩ : Sq).flipRank (some (⟨c, .rook⟩ : Piece).flip)) =
                  ((((b.set ⟨cfg.kFile, homeRank c⟩ none).set
                     ⟨if kingside then cfg.kRookFile else cfg.qRookFile, homeRank c⟩ none).set
                     ⟨if kingside then File.fg else File.fc, homeRank c⟩ (some ⟨c, .king⟩)).set
                     ⟨if kingside then File.ff else File.fd, homeRank c⟩ (some ⟨c, .rook⟩)).mirror := by
                simp [Board.set_mirror]
              simp only [hb', inCheck_mirror]
              rcases bool_false_or_true (inCheck
                ((((b.set ⟨cfg.kFile, homeRank c⟩ none).set
                   ⟨if kingside then cfg.kRookFile else cfg.qRookFile, homeRank c⟩ none).set
                   ⟨if kingside then File.fg else File.fc, homeRank c⟩ (some ⟨c, .king⟩)).set
                   ⟨if kingside then File.ff else File.fd, homeRank c⟩ (some ⟨c, .rook⟩)) c) with hchk | hchk
              · simp only [hchk, Bool.false_eq_true, ↓reduceIte, Option.map_some, clearSideRights_mirror]
                rfl
              · simp only [hchk]; rfl

/-- Resulting piece after a pawn moves with optional promotion `promo`. -/
def movedPawnPiece (c : Color) (promo : Option PromoKind) : Piece :=
  match promo with
  | some pk => ⟨c, pk.toPieceKind⟩
  | none    => ⟨c, .pawn⟩

/-- Non-castling transitions on well-formed states, assuming valid EP provenance and rank.
    Castling is handled separately. Double pushes store the target when a legal EP
    reply exists in effective mode and unconditionally in raw FEN mode. -/
def stepNormal? (cfg : CastleConfig) (effEp : Bool) (s : ChessState)
    (src dst : Sq) (promo : Option PromoKind) : Option ChessState :=
  let b := s.placement
  let c := s.turn
  match b.get src with
  | none => none
  | some pc =>
    if pc.color != c then none
    else
      match pc.kind with
      | .pawn =>
        let dir := pawnDir c
        let promoR := pawnPromoRank c
        let promoOk :=
          if dst.rank == promoR then promo.isSome else promo.isNone
        let movedPiece : Piece := movedPawnPiece c promo
        if src.offset? 0 dir == some dst then
          -- Single pawn push
          if b.get dst == none && promoOk then
            let b' := (b.set src none).set dst (some movedPiece)
            if inCheck b' c then none
            else some ⟨b', c.flip, updateRights cfg s.rights src dst, none⟩
          else none
        else if src.rank == pawnStartRank c && promo.isNone then
          -- Double pawn push (checked only when not a single push)
          match src.offset? 0 dir with
          | none => none
          | some mid =>
            if b.get mid == none && mid.offset? 0 dir == some dst && b.get dst == none then
              let b' := (b.set src none).set dst (some ⟨c, .pawn⟩)
              if inCheck b' c then none
              else
                let nextEp : Option Sq :=
                  if effEp then
                    if canCaptureEp b' c.flip mid dst then some mid else none
                  else some mid
                some ⟨b', c.flip, updateRights cfg s.rights src dst, nextEp⟩
            else
              -- Diagonal capture or en passant from starting rank
              if src.offset? (-1) dir == some dst || src.offset? 1 dir == some dst then
                match b.get dst with
                | some tgt =>
                  if tgt.color == c.flip && promoOk then
                    let b' := (b.set src none).set dst (some movedPiece)
                    if inCheck b' c then none
                    else some ⟨b', c.flip, updateRights cfg s.rights src dst, none⟩
                  else none
                | none =>
                  if s.ep == some dst && dst.rank != promoR then
                    let capSq : Sq := ⟨dst.file, src.rank⟩
                    if b.get capSq == some ⟨c.flip, .pawn⟩ then
                      let b' := ((b.set src none).set capSq none).set dst (some ⟨c, .pawn⟩)
                      if inCheck b' c then none
                      else some ⟨b', c.flip, updateRights cfg s.rights src dst, none⟩
                    else none
                  else none
              else none
        else if src.offset? (-1) dir == some dst || src.offset? 1 dir == some dst then
          -- Diagonal capture or en passant from non-starting rank (or with promo)
          match b.get dst with
          | some tgt =>
            if tgt.color == c.flip && promoOk then
              let b' := (b.set src none).set dst (some movedPiece)
              if inCheck b' c then none
              else some ⟨b', c.flip, updateRights cfg s.rights src dst, none⟩
            else none
          | none =>
            if s.ep == some dst && promo.isNone && dst.rank != promoR then
              let capSq : Sq := ⟨dst.file, src.rank⟩
              if b.get capSq == some ⟨c.flip, .pawn⟩ then
                let b' := ((b.set src none).set capSq none).set dst (some ⟨c, .pawn⟩)
                if inCheck b' c then none
                else some ⟨b', c.flip, updateRights cfg s.rights src dst, none⟩
              else none
            else none
        else none
      | .knight =>
        if promo.isSome then none
        else if !isKnightStep src dst then none
        else
          let destOk := match b.get dst with | none => true | some tgt => tgt.color == c.flip
          if !destOk then none
          else
            let b' := (b.set src none).set dst (some pc)
            if inCheck b' c then none
            else some ⟨b', c.flip, updateRights cfg s.rights src dst, none⟩
      | .bishop =>
        if promo.isSome then none
        else if !isDiagClear b src dst then none
        else
          let destOk := match b.get dst with | none => true | some tgt => tgt.color == c.flip
          if !destOk then none
          else
            let b' := (b.set src none).set dst (some pc)
            if inCheck b' c then none
            else some ⟨b', c.flip, updateRights cfg s.rights src dst, none⟩
      | .rook =>
        if promo.isSome then none
        else if !isOrthoClear b src dst then none
        else
          let destOk := match b.get dst with | none => true | some tgt => tgt.color == c.flip
          if !destOk then none
          else
            let b' := (b.set src none).set dst (some pc)
            if inCheck b' c then none
            else some ⟨b', c.flip, updateRights cfg s.rights src dst, none⟩
      | .queen =>
        if promo.isSome then none
        else if !isQueenClear b src dst then none
        else
          let destOk := match b.get dst with | none => true | some tgt => tgt.color == c.flip
          if !destOk then none
          else
            let b' := (b.set src none).set dst (some pc)
            if inCheck b' c then none
            else some ⟨b', c.flip, updateRights cfg s.rights src dst, none⟩
      | .king =>
        if promo.isSome then none
        else if !isKingStep src dst then none
        else
          let destOk := match b.get dst with | none => true | some tgt => tgt.color == c.flip
          if !destOk then none
          else
            let b' := (b.set src none).set dst (some pc)
            if inCheck b' c then none
            else some ⟨b', c.flip, updateRights cfg s.rights src dst, none⟩

/-- Unified concrete 8×8 FIDE / Chess960 step function. -/
def stepMove? (cfg : CastleConfig) (effEp : Bool) (s : ChessState) : Move → Option ChessState
  | .normal src dst promo => stepNormal? cfg effEp s src dst promo
  | .castleKingside       => stepCastle? cfg s true
  | .castleQueenside      => stepCastle? cfg s false

/-! ### Exact Mirror-Symmetry Proof for `stepNormal?` and `stepMove?` -/

private theorem rank_beq_flip (r₁ r₂ : Rank) : (r₁.flip == r₂.flip) = (r₁ == r₂) := by
  cases r₁ <;> cases r₂ <;> rfl

private theorem color_beq_flip (c₁ c₂ : Color) : (c₁.flip == c₂.flip) = (c₁ == c₂) := by
  cases c₁ <;> cases c₂ <;> rfl

private theorem optSq_map_flipRank_beq_some (ep : Option Sq) (dst : Sq) :
    (ep.map Sq.flipRank == some dst.flipRank) = (ep == some dst) := by
  cases ep with
  | none => rfl
  | some e =>
    simp only [Option.map_some]
    cases h1 : (some e == some dst) with
    | true =>
      have hEq := Option.some.inj (beq_iff_eq.mp h1)
      subst hEq; simp
    | false =>
      cases h2 : (some e.flipRank == some dst.flipRank) with
      | false => rfl
      | true =>
        have hEq := Sq.flipRank_inj (Option.some.inj (beq_iff_eq.mp h2))
        rw [hEq, beq_self_eq_true] at h1
        cases h1

private theorem destOk_mirror (p : Option Piece) (c : Color) :
    (match p.map Piece.flip with | none => true | some tgt => tgt.color == c.flip.flip) =
    (match p with | none => true | some tgt => tgt.color == c.flip) := by
  cases p with
  | none => rfl
  | some tgt => exact color_beq_flip tgt.color c.flip

private theorem movedPawnPiece_flip (c : Color) (promo : Option PromoKind) :
    movedPawnPiece c.flip promo = (movedPawnPiece c promo).flip := by
  cases promo <;> rfl

private theorem pawn_diag_mirror_helper (cfg : CastleConfig) (b : Board) (c : Color)
    (rights : Rights) (ep : Option Sq) (src dst : Sq) (promo : Option PromoKind)
    (promoOk : Bool) (hpromoOk :
      (if dst.flipRank.rank == pawnPromoRank c.flip then promo.isSome else promo.isNone) = promoOk)
    (requirePromoNone : Bool) :
    (match b.mirror.get dst.flipRank with
     | some tgt =>
       if tgt.color == c.flip.flip &&
          (if dst.flipRank.rank == pawnPromoRank c.flip then promo.isSome else promo.isNone)
       then
         let b' := (b.mirror.set src.flipRank none).set dst.flipRank (some (movedPawnPiece c.flip promo))
         if inCheck b' c.flip then none
         else some (FullState.mk b' c.flip.flip (updateRights cfg rights.mirror src.flipRank dst.flipRank) none)
       else none
     | none =>
       if ep.map Sq.flipRank == some dst.flipRank &&
          (if requirePromoNone then promo.isNone else true) &&
          dst.flipRank.rank != pawnPromoRank c.flip
       then
         let capSq : Sq := ⟨dst.flipRank.file, src.flipRank.rank⟩
         if b.mirror.get capSq == some (Piece.mk c.flip.flip .pawn) then
           let b' := ((b.mirror.set src.flipRank none).set capSq none).set dst.flipRank (some (Piece.mk c.flip .pawn))
           if inCheck b' c.flip then none
           else some (FullState.mk b' c.flip.flip (updateRights cfg rights.mirror src.flipRank dst.flipRank) none)
         else none
       else none) =
    (match b.get dst with
     | some tgt =>
       if tgt.color == c.flip && promoOk then
         let b' := (b.set src none).set dst (some (movedPawnPiece c promo))
         if inCheck b' c then none
         else some (FullState.mk b' c.flip (updateRights cfg rights src dst) none)
       else none
     | none =>
       if ep == some dst &&
          (if requirePromoNone then promo.isNone else true) &&
          dst.rank != pawnPromoRank c
       then
         let capSq : Sq := ⟨dst.file, src.rank⟩
         if b.get capSq == some (Piece.mk c.flip .pawn) then
           let b' := ((b.set src none).set capSq none).set dst (some (Piece.mk c .pawn))
           if inCheck b' c then none
           else some (FullState.mk b' c.flip (updateRights cfg rights src dst) none)
         else none
       else none).map mirrorState := by
  rw [Board.get_mirror, Sq.flipRank_invol, hpromoOk]
  cases hgd : b.get dst with
  | some tgt =>
    simp only [Option.map_some, Piece.flip, color_beq_flip]
    cases (tgt.color == c.flip && promoOk) with
    | false => rfl
    | true =>
      rw [movedPawnPiece_flip]
      have hb' :
          (b.mirror.set src.flipRank none).set dst.flipRank (some (movedPawnPiece c promo).flip) =
          ((b.set src none).set dst (some (movedPawnPiece c promo))).mirror := by
        simp [Board.set_mirror]
      rw [hb', inCheck_mirror, ← updateRights_mirror]
      cases inCheck ((b.set src none).set dst (some (movedPawnPiece c promo))) c with
      | true => rfl
      | false => rfl
  | none =>
    simp only [Option.map_none]
    rw [optSq_map_flipRank_beq_some, pawnPromoRank_flip]
    have hr : (dst.flipRank.rank != (pawnPromoRank c).flip) = (dst.rank != pawnPromoRank c) := by
      simp only [Sq.flipRank, bne, rank_beq_flip]
    rw [hr]
    cases (ep == some dst && (if requirePromoNone then promo.isNone else true) &&
           (dst.rank != pawnPromoRank c)) with
    | false => rfl
    | true =>
      have hcap : (⟨dst.flipRank.file, src.flipRank.rank⟩ : Sq) = (⟨dst.file, src.rank⟩ : Sq).flipRank := rfl
      have hcapEq :
          (b.mirror.get ⟨dst.flipRank.file, src.flipRank.rank⟩ == some (Piece.mk c.flip.flip .pawn)) =
          (b.get ⟨dst.file, src.rank⟩ == some (Piece.mk c.flip .pawn)) := by
        rw [hcap, Board.get_mirror, Sq.flipRank_invol]
        have hp : Piece.mk c.flip.flip .pawn = (Piece.mk c.flip .pawn).flip := rfl
        rw [hp, optPiece_map_flip_beq_some]
      simp only [hcapEq]
      cases (b.get ⟨dst.file, src.rank⟩ == some (Piece.mk c.flip .pawn)) with
      | false => rfl
      | true =>
        simp only [↓reduceIte]
        have hb' :
            ((b.mirror.set src.flipRank none).set ⟨dst.flipRank.file, src.flipRank.rank⟩ none).set
              dst.flipRank (some (Piece.mk c.flip .pawn)) =
            (((b.set src none).set ⟨dst.file, src.rank⟩ none).set dst (some (Piece.mk c .pawn))).mirror := by
          rw [hcap]
          change ((b.mirror.set src.flipRank none).set (⟨dst.file, src.rank⟩ : Sq).flipRank none).set
            dst.flipRank (some (Piece.mk c .pawn).flip) = _
          simp [Board.set_mirror]
        rw [hb', inCheck_mirror, ← updateRights_mirror]
        cases inCheck (((b.set src none).set ⟨dst.file, src.rank⟩ none).set dst (some (Piece.mk c .pawn))) c with
        | true => rfl
        | false => rfl

private theorem nonPawn_step_mirror (cfg : CastleConfig) (b : Board) (c : Color)
    (rights : Rights) (src dst : Sq) (pc : Piece) :
    (let destOk := match b.mirror.get dst.flipRank with | none => true | some tgt => tgt.color == c.flip.flip
     if !destOk then none
     else
       let b' := (b.mirror.set src.flipRank none).set dst.flipRank (some pc.flip)
       if inCheck b' c.flip then none
       else some ⟨b', c.flip.flip, updateRights cfg rights.mirror src.flipRank dst.flipRank, none⟩) =
    (let destOk := match b.get dst with | none => true | some tgt => tgt.color == c.flip
     if !destOk then none
     else
       let b' := (b.set src none).set dst (some pc)
       if inCheck b' c then none
       else some ⟨b', c.flip, updateRights cfg rights src dst, none⟩).map mirrorState := by
  dsimp only
  rw [Board.get_mirror, Sq.flipRank_invol, destOk_mirror]
  cases (match b.get dst with | none => true | some tgt => tgt.color == c.flip) with
  | false => rfl
  | true =>
    have hb' :
        (b.mirror.set src.flipRank none).set dst.flipRank (some pc.flip) =
        ((b.set src none).set dst (some pc)).mirror := by
      simp [Board.set_mirror]
    rw [hb', inCheck_mirror, ← updateRights_mirror]
    cases inCheck ((b.set src none).set dst (some pc)) c with
    | true => rfl
    | false => rfl

theorem stepNormal?_mirror (cfg : CastleConfig) (effEp : Bool) (s : ChessState)
    (src dst : Sq) (promo : Option PromoKind) :
    stepNormal? cfg effEp (mirrorState s) src.flipRank dst.flipRank promo =
    (stepNormal? cfg effEp s src dst promo).map mirrorState := by
  cases s with
  | mk b c rights ep =>
    unfold stepNormal? mirrorState FullState.mirror
    dsimp only
    rw [Board.get_mirror, Sq.flipRank_invol]
    cases hsrc : b.get src with
    | none => rfl
    | some pc =>
      cases pc with
      | mk pcColor pcKind =>
      simp only [Option.map_some, Piece.flip, bne, color_beq_flip]
      cases (pcColor == c) with
      | false => rfl
      | true =>
        cases pcKind with
        | pawn =>
          rw [pawnDir_flip, offset_beq_mirror]
          have hpromoOk :
              (if dst.flipRank.rank == pawnPromoRank c.flip then promo.isSome else promo.isNone) =
              (if dst.rank == pawnPromoRank c then promo.isSome else promo.isNone) := by
            simp only [Sq.flipRank, pawnPromoRank_flip, rank_beq_flip]
          cases hpush : (src.offset? 0 (pawnDir c) == some dst) with
          | true =>
            rw [Board.get_mirror, Sq.flipRank_invol, optPiece_map_flip_beq_none, hpromoOk]
            cases (b.get dst == none &&
                   (if dst.rank == pawnPromoRank c then promo.isSome else promo.isNone)) with
            | false => rfl
            | true =>
              rw [movedPawnPiece_flip]
              have hb' :
                  (b.mirror.set src.flipRank none).set dst.flipRank (some (movedPawnPiece c promo).flip) =
                  ((b.set src none).set dst (some (movedPawnPiece c promo))).mirror := by
                simp [Board.set_mirror]
              rw [hb', inCheck_mirror, ← updateRights_mirror]
              cases inCheck ((b.set src none).set dst (some (movedPawnPiece c promo))) c with
              | true => rfl
              | false => rfl
          | false =>
            have hstart : (src.flipRank.rank == pawnStartRank c.flip) = (src.rank == pawnStartRank c) := by
              simp only [Sq.flipRank, pawnStartRank_flip, rank_beq_flip]
            rw [hstart]
            cases (src.rank == pawnStartRank c && promo.isNone) with
            | true =>
              rw [Sq.offset?_flipRank]
              cases hmid : src.offset? 0 (pawnDir c) with
              | none => rfl
              | some mid =>
                have hcond :
                    (b.mirror.get mid.flipRank == none &&
                     mid.flipRank.offset? 0 (-pawnDir c) == some dst.flipRank &&
                     b.mirror.get dst.flipRank == none) =
                    (b.get mid == none &&
                     mid.offset? 0 (pawnDir c) == some dst &&
                     b.get dst == none) := by
                  rw [Board.get_mirror, Board.get_mirror, Sq.flipRank_invol, Sq.flipRank_invol,
                      optPiece_map_flip_beq_none, optPiece_map_flip_beq_none, offset_beq_mirror]
                simp only [Option.map_some, hcond]
                cases (b.get mid == none && mid.offset? 0 (pawnDir c) == some dst && b.get dst == none) with
                | true =>
                  have hp : (Piece.mk c.flip .pawn) = (Piece.mk c .pawn).flip := rfl
                  have hb' :
                      (b.mirror.set src.flipRank none).set dst.flipRank (some (Piece.mk c.flip .pawn)) =
                      ((b.set src none).set dst (some (Piece.mk c .pawn))).mirror := by
                    rw [hp]; simp [Board.set_mirror]
                  rw [hb', inCheck_mirror, ← updateRights_mirror]
                  cases inCheck ((b.set src none).set dst (some (Piece.mk c .pawn))) c with
                  | true => rfl
                  | false =>
                    cases effEp with
                    | false => rfl
                    | true =>
                      rw [canCaptureEp_mirror]
                      cases canCaptureEp ((b.set src none).set dst (some (Piece.mk c .pawn))) c.flip mid dst with
                      | false => rfl
                      | true => rfl
                | false =>
                  rw [offset_beq_mirror, offset_beq_mirror]
                  cases (src.offset? (-1) (pawnDir c) == some dst || src.offset? 1 (pawnDir c) == some dst) with
                  | false => rfl
                  | true =>
                    simp only [Bool.not_true, Bool.false_eq_true, ↓reduceIte]
                    have hhelp := pawn_diag_mirror_helper cfg b c rights ep src dst promo
                      (if dst.rank == pawnPromoRank c then promo.isSome else promo.isNone)
                      hpromoOk false
                    simp only [Bool.false_eq_true, ↓reduceIte, Bool.and_true] at hhelp
                    exact hhelp
            | false =>
              rw [offset_beq_mirror, offset_beq_mirror]
              cases (src.offset? (-1) (pawnDir c) == some dst || src.offset? 1 (pawnDir c) == some dst) with
              | false => rfl
              | true =>
                simp only [Bool.not_true, Bool.false_eq_true, ↓reduceIte]
                exact pawn_diag_mirror_helper cfg b c rights ep src dst promo
                  (if dst.rank == pawnPromoRank c then promo.isSome else promo.isNone)
                  hpromoOk true
        | knight =>
          cases promo.isSome with
          | true => rfl
          | false =>
            rw [isKnightStep_mirror]
            cases isKnightStep src dst with
            | false => rfl
            | true =>
              exact nonPawn_step_mirror cfg b c rights src dst ⟨pcColor, .knight⟩
        | bishop =>
          cases promo.isSome with
          | true => rfl
          | false =>
            rw [isDiagClear_mirror]
            cases isDiagClear b src dst with
            | false => rfl
            | true =>
              exact nonPawn_step_mirror cfg b c rights src dst ⟨pcColor, .bishop⟩
        | rook =>
          cases promo.isSome with
          | true => rfl
          | false =>
            rw [isOrthoClear_mirror]
            cases isOrthoClear b src dst with
            | false => rfl
            | true =>
              exact nonPawn_step_mirror cfg b c rights src dst ⟨pcColor, .rook⟩
        | queen =>
          cases promo.isSome with
          | true => rfl
          | false =>
            rw [isQueenClear_mirror]
            cases isQueenClear b src dst with
            | false => rfl
            | true =>
              exact nonPawn_step_mirror cfg b c rights src dst ⟨pcColor, .queen⟩
        | king =>
          cases promo.isSome with
          | true => rfl
          | false =>
            rw [isKingStep_mirror]
            cases isKingStep src dst with
            | false => rfl
            | true =>
              exact nonPawn_step_mirror cfg b c rights src dst ⟨pcColor, .king⟩

theorem stepMove?_mirror (cfg : CastleConfig) (effEp : Bool) (s : ChessState) (m : Move) :
    stepMove? cfg effEp (mirrorState s) m.mirror =
    (stepMove? cfg effEp s m).map mirrorState := by
  cases m with
  | normal src dst promo => exact stepNormal?_mirror cfg effEp s src dst promo
  | castleKingside       => exact stepCastle?_mirror cfg s true
  | castleQueenside      => exact stepCastle?_mirror cfg s false

/-! ### Exact Fast Legal-Move & Checkmate Detector (Proved Complete Over ALL `Move`s!) -/

def checkOffsetMove (cfg : CastleConfig) (effEp : Bool) (s : ChessState)
    (src : Sq) (df dr : Int) : Bool :=
  match src.offset? df dr with
  | none => false
  | some dst => (stepNormal? cfg effEp s src dst none).isSome

def checkPawnTarget (cfg : CastleConfig) (effEp : Bool) (s : ChessState)
    (src dst : Sq) : Bool :=
  if dst.rank == pawnPromoRank s.turn then
    (stepNormal? cfg effEp s src dst (some .queen)).isSome ||
    (stepNormal? cfg effEp s src dst (some .rook)).isSome ||
    (stepNormal? cfg effEp s src dst (some .bishop)).isSome ||
    (stepNormal? cfg effEp s src dst (some .knight)).isSome
  else
    (stepNormal? cfg effEp s src dst none).isSome

def checkPawnOffset (cfg : CastleConfig) (effEp : Bool) (s : ChessState)
    (src : Sq) (df dr : Int) : Bool :=
  match src.offset? df dr with
  | none => false
  | some dst => checkPawnTarget cfg effEp s src dst

def checkPawnDouble (cfg : CastleConfig) (effEp : Bool) (s : ChessState)
    (src : Sq) (dir : Int) : Bool :=
  match src.offset? 0 dir with
  | none => false
  | some mid =>
    match mid.offset? 0 dir with
    | none => false
    | some dst => (stepNormal? cfg effEp s src dst none).isSome

def anyRayMoveAux (cfg : CastleConfig) (effEp : Bool) (s : ChessState) (src : Sq) :
    Nat → Sq → Int → Int → Bool
  | 0, _, _, _ => false
  | fuel + 1, cur, df, dr =>
    match cur.offset? df dr with
    | none => false
    | some nxt =>
      (stepNormal? cfg effEp s src nxt none).isSome ||
      match s.placement.get nxt with
      | none => anyRayMoveAux cfg effEp s src fuel nxt df dr
      | some _ => false

def anyOrthoMove (cfg : CastleConfig) (effEp : Bool) (s : ChessState) (src : Sq) : Bool :=
  anyRayMoveAux cfg effEp s src 7 src 0 (-1) ||
  anyRayMoveAux cfg effEp s src 7 src 0 1 ||
  anyRayMoveAux cfg effEp s src 7 src (-1) 0 ||
  anyRayMoveAux cfg effEp s src 7 src 1 0

def anyDiagMove (cfg : CastleConfig) (effEp : Bool) (s : ChessState) (src : Sq) : Bool :=
  anyRayMoveAux cfg effEp s src 7 src (-1) (-1) ||
  anyRayMoveAux cfg effEp s src 7 src (-1) 1 ||
  anyRayMoveAux cfg effEp s src 7 src 1 (-1) ||
  anyRayMoveAux cfg effEp s src 7 src 1 1

def hasLegalMoveFrom (cfg : CastleConfig) (effEp : Bool) (s : ChessState) (src : Sq) : Bool :=
  match s.placement.get src with
  | none => false
  | some pc =>
    if pc.color != s.turn then false
    else
      match pc.kind with
      | .pawn =>
        let dir := pawnDir s.turn
        checkPawnOffset cfg effEp s src 0 dir ||
        checkPawnDouble cfg effEp s src dir ||
        checkPawnOffset cfg effEp s src (-1) dir ||
        checkPawnOffset cfg effEp s src 1 dir
      | .knight =>
        checkOffsetMove cfg effEp s src (-2) (-1) || checkOffsetMove cfg effEp s src (-2) 1 ||
        checkOffsetMove cfg effEp s src (-1) (-2) || checkOffsetMove cfg effEp s src (-1) 2 ||
        checkOffsetMove cfg effEp s src 1 (-2)    || checkOffsetMove cfg effEp s src 1 2 ||
        checkOffsetMove cfg effEp s src 2 (-1)    || checkOffsetMove cfg effEp s src 2 1
      | .king =>
        checkOffsetMove cfg effEp s src (-1) (-1) || checkOffsetMove cfg effEp s src (-1) 1 ||
        checkOffsetMove cfg effEp s src 0 (-1)    || checkOffsetMove cfg effEp s src 0 1 ||
        checkOffsetMove cfg effEp s src 1 (-1)    || checkOffsetMove cfg effEp s src 1 1 ||
        checkOffsetMove cfg effEp s src (-1) 0    || checkOffsetMove cfg effEp s src 1 0
      | .bishop => anyDiagMove cfg effEp s src
      | .rook   => anyOrthoMove cfg effEp s src
      | .queen  => anyOrthoMove cfg effEp s src || anyDiagMove cfg effEp s src

/-- Fast piece-driven legal-move detector covering castling AND every piece on all 64 squares. -/
def hasLegalMove (cfg : CastleConfig) (effEp : Bool) (s : ChessState) : Bool :=
  (stepCastle? cfg s true).isSome ||
  (stepCastle? cfg s false).isSome ||
  anySq (hasLegalMoveFrom cfg effEp s)

/-- Exact concrete 8×8 checkmate predicate: side to move is in check and has ZERO legal moves. -/
def isCheckmate (cfg : CastleConfig) (effEp : Bool) (s : ChessState) : Bool :=
  inCheck s.placement s.turn && !hasLegalMove cfg effEp s

/-! #### Exact Soundness & Completeness of `hasLegalMove` Over ALL `m : Move` -/

private theorem checkOffsetMove_sound {cfg : CastleConfig} {effEp : Bool} {s : ChessState}
    {src : Sq} {df dr : Int}
    (h : checkOffsetMove cfg effEp s src df dr = true) :
    ∃ m : Move, (stepMove? cfg effEp s m).isSome = true := by
  unfold checkOffsetMove at h
  cases hoff : src.offset? df dr with
  | none => rw [hoff] at h; cases h
  | some dst =>
    rw [hoff] at h
    exact ⟨.normal src dst none, h⟩

private theorem checkPawnTarget_sound {cfg : CastleConfig} {effEp : Bool} {s : ChessState}
    {src dst : Sq} (h : checkPawnTarget cfg effEp s src dst = true) :
    ∃ m : Move, (stepMove? cfg effEp s m).isSome = true := by
  unfold checkPawnTarget at h
  cases hr : (dst.rank == pawnPromoRank s.turn) with
  | false =>
    rw [hr] at h; exact ⟨.normal src dst none, h⟩
  | true =>
    rw [hr] at h; simp only [ite_true, Bool.or_eq_true] at h
    rcases h with ((h | h) | h) | h
    · exact ⟨.normal src dst (some .queen), h⟩
    · exact ⟨.normal src dst (some .rook), h⟩
    · exact ⟨.normal src dst (some .bishop), h⟩
    · exact ⟨.normal src dst (some .knight), h⟩

private theorem checkPawnOffset_sound {cfg : CastleConfig} {effEp : Bool} {s : ChessState}
    {src : Sq} {df dr : Int}
    (h : checkPawnOffset cfg effEp s src df dr = true) :
    ∃ m : Move, (stepMove? cfg effEp s m).isSome = true := by
  unfold checkPawnOffset at h
  cases hoff : src.offset? df dr with
  | none => rw [hoff] at h; cases h
  | some dst =>
    rw [hoff] at h
    exact checkPawnTarget_sound h

private theorem checkPawnDouble_sound {cfg : CastleConfig} {effEp : Bool} {s : ChessState}
    {src : Sq} {dir : Int}
    (h : checkPawnDouble cfg effEp s src dir = true) :
    ∃ m : Move, (stepMove? cfg effEp s m).isSome = true := by
  unfold checkPawnDouble at h
  cases h1 : src.offset? 0 dir with
  | none => rw [h1] at h; cases h
  | some mid =>
    rw [h1] at h; dsimp only at h
    cases h2 : mid.offset? 0 dir with
    | none => rw [h2] at h; cases h
    | some dst =>
      rw [h2] at h
      exact ⟨.normal src dst none, h⟩

private theorem anyRayMoveAux_sound {cfg : CastleConfig} {effEp : Bool} {s : ChessState}
    {src : Sq} :
    ∀ {fuel : Nat} {cur : Sq} {df dr : Int},
      anyRayMoveAux cfg effEp s src fuel cur df dr = true →
      ∃ m : Move, (stepMove? cfg effEp s m).isSome = true
  | 0, _, _, _, h => by cases h
  | fuel + 1, cur, df, dr, h => by
    unfold anyRayMoveAux at h
    cases hoff : cur.offset? df dr with
    | none => rw [hoff] at h; cases h
    | some nxt =>
      rw [hoff] at h; dsimp only at h
      rcases Bool.or_eq_true .. |>.mp h with h1 | h2
      · exact ⟨.normal src nxt none, h1⟩
      · cases hg : s.placement.get nxt with
        | some _ => rw [hg] at h2; cases h2
        | none =>
          rw [hg] at h2
          exact anyRayMoveAux_sound h2

private theorem anyOrthoMove_sound {cfg : CastleConfig} {effEp : Bool} {s : ChessState} {src : Sq}
    (h : anyOrthoMove cfg effEp s src = true) :
    ∃ m : Move, (stepMove? cfg effEp s m).isSome = true := by
  unfold anyOrthoMove at h
  simp only [Bool.or_eq_true] at h
  rcases h with ((h | h) | h) | h <;> exact anyRayMoveAux_sound h

private theorem anyDiagMove_sound {cfg : CastleConfig} {effEp : Bool} {s : ChessState} {src : Sq}
    (h : anyDiagMove cfg effEp s src = true) :
    ∃ m : Move, (stepMove? cfg effEp s m).isSome = true := by
  unfold anyDiagMove at h
  simp only [Bool.or_eq_true] at h
  rcases h with ((h | h) | h) | h <;> exact anyRayMoveAux_sound h

private theorem anyRayMoveAux_complete {cfg : CastleConfig} {effEp : Bool} {s : ChessState}
    {src dst : Sq} (hStep : (stepNormal? cfg effEp s src dst none).isSome = true) :
    ∀ {fuel : Nat} {cur : Sq} {df dr : Int},
      clearRayAux fuel s.placement cur dst df dr = true →
      anyRayMoveAux cfg effEp s src fuel cur df dr = true
  | 0, _, _, _, h => by cases h
  | fuel + 1, cur, df, dr, h => by
    unfold clearRayAux at h
    unfold anyRayMoveAux
    cases hoff : cur.offset? df dr with
    | none => rw [hoff] at h; cases h
    | some nxt =>
      rw [hoff] at h; dsimp only at h ⊢
      cases heq : (nxt == dst) with
      | true =>
        have hEq := beq_iff_eq.mp heq
        subst hEq
        rw [hStep]; rfl
      | false =>
        rw [heq] at h
        cases hg : s.placement.get nxt with
        | some _ => rw [hg] at h; cases h
        | none =>
          rw [hg] at h; dsimp only at h ⊢
          rw [anyRayMoveAux_complete hStep h]
          exact Bool.or_true _

private theorem checkPawnTarget_complete {cfg : CastleConfig} {effEp : Bool} {s : ChessState}
    {src dst : Sq} {promo : Option PromoKind}
    (hPromo : (if dst.rank == pawnPromoRank s.turn then promo.isSome else promo.isNone) = true)
    (hStep : (stepNormal? cfg effEp s src dst promo).isSome = true) :
    checkPawnTarget cfg effEp s src dst = true := by
  unfold checkPawnTarget
  cases hr : (dst.rank == pawnPromoRank s.turn) with
  | false =>
    rw [hr] at hPromo
    cases promo with
    | none => exact hStep
    | some _ => cases hPromo
  | true =>
    rw [hr] at hPromo
    cases promo with
    | none => cases hPromo
    | some pk =>
      cases pk <;> simp [hStep]

private theorem checkOffsetMove_of_beq {cfg : CastleConfig} {effEp : Bool} {s : ChessState}
    {src dst : Sq} {df dr : Int}
    (hoff : (src.offset? df dr == some dst) = true)
    (hStep : (stepNormal? cfg effEp s src dst none).isSome = true) :
    checkOffsetMove cfg effEp s src df dr = true := by
  unfold checkOffsetMove
  rw [beq_iff_eq.mp hoff]
  exact hStep

private theorem checkPawnOffset_of_beq {cfg : CastleConfig} {effEp : Bool} {s : ChessState}
    {src dst : Sq} {df dr : Int} {promo : Option PromoKind}
    (hoff : (src.offset? df dr == some dst) = true)
    (hPromo : (if dst.rank == pawnPromoRank s.turn then promo.isSome else promo.isNone) = true)
    (hStep : (stepNormal? cfg effEp s src dst promo).isSome = true) :
    checkPawnOffset cfg effEp s src df dr = true := by
  unfold checkPawnOffset
  rw [beq_iff_eq.mp hoff]
  exact checkPawnTarget_complete hPromo hStep

private theorem stepNormal_isSome_imp_hasLegalMoveFrom {cfg : CastleConfig} {effEp : Bool}
    {s : ChessState} {src dst : Sq} {promo : Option PromoKind}
    (hStep : (stepNormal? cfg effEp s src dst promo).isSome = true) :
    hasLegalMoveFrom cfg effEp s src = true := by
  have hStep0 := hStep
  unfold stepNormal? at hStep
  dsimp only at hStep
  unfold hasLegalMoveFrom
  cases hg : s.placement.get src with
  | none => rw [hg] at hStep; cases hStep
  | some pc =>
    rw [hg] at hStep; dsimp only at hStep ⊢
    cases hc : (pc.color != s.turn) with
    | true => rw [hc] at hStep; cases hStep
    | false =>
      rw [hc] at hStep
      simp only [Bool.false_eq_true, ↓reduceIte] at hStep ⊢
      cases hk : pc.kind with
      | pawn =>
        rw [hk] at hStep; dsimp only at hStep ⊢
        cases h1 : (src.offset? 0 (pawnDir s.turn) == some dst) with
        | true =>
          rw [h1] at hStep
          simp only [↓reduceIte] at hStep
          cases hp : (s.placement.get dst == none &&
                      (if dst.rank == pawnPromoRank s.turn then promo.isSome else promo.isNone)) with
          | false => rw [hp] at hStep; cases hStep
          | true =>
            have hpr := (Bool.and_eq_true .. |>.mp hp).2
            rw [checkPawnOffset_of_beq h1 hpr hStep0]; rfl
        | false =>
          rw [h1] at hStep
          simp only [Bool.false_eq_true, ↓reduceIte] at hStep
          cases hst : (src.rank == pawnStartRank s.turn && promo.isNone) with
          | true =>
            rw [hst] at hStep
            simp only [↓reduceIte] at hStep
            have hpn : promo = none := by
              have hnone := (Bool.and_eq_true .. |>.mp hst).2
              cases promo with | none => rfl | some _ => cases hnone
            cases hmid : src.offset? 0 (pawnDir s.turn) with
            | none => rw [hmid] at hStep; cases hStep
            | some mid =>
              rw [hmid] at hStep; dsimp only at hStep
              cases hd : (s.placement.get mid == none &&
                          mid.offset? 0 (pawnDir s.turn) == some dst &&
                          s.placement.get dst == none) with
              | true =>
                have h2 : mid.offset? 0 (pawnDir s.turn) = some dst :=
                  beq_iff_eq.mp (Bool.and_eq_true .. |>.mp (Bool.and_eq_true .. |>.mp hd).1).2
                have hdbl : checkPawnDouble cfg effEp s src (pawnDir s.turn) = true := by
                  unfold checkPawnDouble
                  rw [hmid]; dsimp only
                  rw [h2]; dsimp only
                  rw [hpn] at hStep0; exact hStep0
                simp [hdbl]
              | false =>
                rw [hd] at hStep
                simp only [Bool.false_eq_true, ↓reduceIte] at hStep
                cases hdiag : (src.offset? (-1) (pawnDir s.turn) == some dst ||
                               src.offset? 1 (pawnDir s.turn) == some dst) with
                | false => rw [hdiag] at hStep; cases hStep
                | true =>
                  rw [hdiag] at hStep
                  simp only [↓reduceIte] at hStep
                  have hpr : (if dst.rank == pawnPromoRank s.turn then promo.isSome else promo.isNone) = true := by
                    cases hgd : s.placement.get dst with
                    | some tgt =>
                      rw [hgd] at hStep; dsimp only at hStep
                      cases htok : (tgt.color == s.turn.flip &&
                                    (if dst.rank == pawnPromoRank s.turn then promo.isSome else promo.isNone)) with
                      | false => rw [htok] at hStep; cases hStep
                      | true => exact (Bool.and_eq_true .. |>.mp htok).2
                    | none =>
                      rw [hgd] at hStep; dsimp only at hStep
                      cases hep : (s.ep == some dst && dst.rank != pawnPromoRank s.turn) with
                      | false => rw [hep] at hStep; cases hStep
                      | true =>
                        have hnr := (Bool.and_eq_true .. |>.mp hep).2
                        have hrfalse : (dst.rank == pawnPromoRank s.turn) = false := by
                          cases h : (dst.rank == pawnPromoRank s.turn) with
                          | false => rfl
                          | true => simp [bne, h] at hnr
                        rw [hrfalse, hpn]; rfl
                  rcases Bool.or_eq_true .. |>.mp hdiag with hL | hR
                  · simp [checkPawnOffset_of_beq hL hpr hStep0]
                  · simp [checkPawnOffset_of_beq hR hpr hStep0]
          | false =>
            rw [hst] at hStep
            simp only [Bool.false_eq_true, ↓reduceIte] at hStep
            cases hdiag : (src.offset? (-1) (pawnDir s.turn) == some dst ||
                           src.offset? 1 (pawnDir s.turn) == some dst) with
            | false => rw [hdiag] at hStep; cases hStep
            | true =>
              rw [hdiag] at hStep
              simp only [↓reduceIte] at hStep
              have hpr : (if dst.rank == pawnPromoRank s.turn then promo.isSome else promo.isNone) = true := by
                cases hgd : s.placement.get dst with
                | some tgt =>
                  rw [hgd] at hStep; dsimp only at hStep
                  cases htok : (tgt.color == s.turn.flip &&
                                (if dst.rank == pawnPromoRank s.turn then promo.isSome else promo.isNone)) with
                  | false => rw [htok] at hStep; cases hStep
                  | true => exact (Bool.and_eq_true .. |>.mp htok).2
                | none =>
                  rw [hgd] at hStep; dsimp only at hStep
                  cases hep : (s.ep == some dst && promo.isNone && dst.rank != pawnPromoRank s.turn) with
                  | false => rw [hep] at hStep; cases hStep
                  | true =>
                    have hnr := (Bool.and_eq_true .. |>.mp hep).2
                    have hpn := (Bool.and_eq_true .. |>.mp (Bool.and_eq_true .. |>.mp hep).1).2
                    have hrfalse : (dst.rank == pawnPromoRank s.turn) = false := by
                      cases h : (dst.rank == pawnPromoRank s.turn) with
                      | false => rfl
                      | true => simp [bne, h] at hnr
                    rw [hrfalse]; exact hpn
              rcases Bool.or_eq_true .. |>.mp hdiag with hL | hR
              · simp [checkPawnOffset_of_beq hL hpr hStep0]
              · simp [checkPawnOffset_of_beq hR hpr hStep0]
      | knight =>
        rw [hk] at hStep; dsimp only at hStep ⊢
        cases promo with
        | some _ => cases hStep
        | none =>
          simp only [Option.isSome_none, Bool.false_eq_true, ↓reduceIte] at hStep
          cases hkn : isKnightStep src dst with
          | false => rw [hkn] at hStep; cases hStep
          | true =>
            unfold isKnightStep at hkn
            simp only [Bool.or_eq_true] at hkn
            rcases hkn with (((h | h) | (h | h)) | (h | h)) | (h | h) <;>
              simp [checkOffsetMove_of_beq h hStep0]
      | king =>
        rw [hk] at hStep; dsimp only at hStep ⊢
        cases promo with
        | some _ => cases hStep
        | none =>
          simp only [Option.isSome_none, Bool.false_eq_true, ↓reduceIte] at hStep
          cases hkg : isKingStep src dst with
          | false => rw [hkg] at hStep; cases hStep
          | true =>
            unfold isKingStep at hkg
            simp only [Bool.or_eq_true] at hkg
            rcases hkg with ((((h | h) | (h | h)) | (h | h)) | h) | h <;>
              simp [checkOffsetMove_of_beq h hStep0]
      | bishop =>
        rw [hk] at hStep; dsimp only at hStep ⊢
        cases promo with
        | some _ => cases hStep
        | none =>
          simp only [Option.isSome_none, Bool.false_eq_true, ↓reduceIte] at hStep
          cases hdg : isDiagClear s.placement src dst with
          | false => rw [hdg] at hStep; cases hStep
          | true =>
            unfold isDiagClear at hdg
            unfold anyDiagMove
            simp only [Bool.or_eq_true] at hdg ⊢
            rcases hdg with (h | h) | (h | h)
            · exact Or.inl (Or.inl (Or.inl (anyRayMoveAux_complete hStep0 h)))
            · exact Or.inl (Or.inl (Or.inr (anyRayMoveAux_complete hStep0 h)))
            · exact Or.inl (Or.inr (anyRayMoveAux_complete hStep0 h))
            · exact Or.inr (anyRayMoveAux_complete hStep0 h)
      | rook =>
        rw [hk] at hStep; dsimp only at hStep ⊢
        cases promo with
        | some _ => cases hStep
        | none =>
          simp only [Option.isSome_none, Bool.false_eq_true, ↓reduceIte] at hStep
          cases hor : isOrthoClear s.placement src dst with
          | false => rw [hor] at hStep; cases hStep
          | true =>
            unfold isOrthoClear at hor
            unfold anyOrthoMove
            simp only [Bool.or_eq_true] at hor ⊢
            rcases hor with ((h | h) | h) | h
            · exact Or.inl (Or.inl (Or.inl (anyRayMoveAux_complete hStep0 h)))
            · exact Or.inl (Or.inl (Or.inr (anyRayMoveAux_complete hStep0 h)))
            · exact Or.inl (Or.inr (anyRayMoveAux_complete hStep0 h))
            · exact Or.inr (anyRayMoveAux_complete hStep0 h)
      | queen =>
        rw [hk] at hStep; dsimp only at hStep ⊢
        cases promo with
        | some _ => cases hStep
        | none =>
          simp only [Option.isSome_none, Bool.false_eq_true, ↓reduceIte] at hStep
          cases hq : isQueenClear s.placement src dst with
          | false => rw [hq] at hStep; cases hStep
          | true =>
            unfold isQueenClear at hq
            rcases Bool.or_eq_true .. |>.mp hq with hor | hdg
            · apply (Bool.or_eq_true ..).mpr; left
              unfold isOrthoClear at hor
              unfold anyOrthoMove
              simp only [Bool.or_eq_true] at hor ⊢
              rcases hor with ((h | h) | h) | h
              · exact Or.inl (Or.inl (Or.inl (anyRayMoveAux_complete hStep0 h)))
              · exact Or.inl (Or.inl (Or.inr (anyRayMoveAux_complete hStep0 h)))
              · exact Or.inl (Or.inr (anyRayMoveAux_complete hStep0 h))
              · exact Or.inr (anyRayMoveAux_complete hStep0 h)
            · apply (Bool.or_eq_true ..).mpr; right
              unfold isDiagClear at hdg
              unfold anyDiagMove
              simp only [Bool.or_eq_true] at hdg ⊢
              rcases hdg with (h | h) | (h | h)
              · exact Or.inl (Or.inl (Or.inl (anyRayMoveAux_complete hStep0 h)))
              · exact Or.inl (Or.inl (Or.inr (anyRayMoveAux_complete hStep0 h)))
              · exact Or.inl (Or.inr (anyRayMoveAux_complete hStep0 h))
              · exact Or.inr (anyRayMoveAux_complete hStep0 h)

/-- Exact equivalence between fast `hasLegalMove` and universal existence of a legal `Move`. -/
theorem hasLegalMove_eq_true_iff (cfg : CastleConfig) (effEp : Bool) (s : ChessState) :
    hasLegalMove cfg effEp s = true ↔ ∃ m : Move, (stepMove? cfg effEp s m).isSome = true := by
  constructor
  · intro h
    unfold hasLegalMove at h
    simp only [Bool.or_eq_true] at h
    rcases h with (hK | hQ) | hSq
    · exact ⟨.castleKingside, hK⟩
    · exact ⟨.castleQueenside, hQ⟩
    · rcases (anySq_eq_true_iff _).mp hSq with ⟨src, hFrom⟩
      unfold hasLegalMoveFrom at hFrom
      cases hg : s.placement.get src with
      | none => rw [hg] at hFrom; cases hFrom
      | some pc =>
        rw [hg] at hFrom; dsimp only at hFrom
        cases hc : (pc.color != s.turn) with
        | true => rw [hc] at hFrom; cases hFrom
        | false =>
          rw [hc] at hFrom
          simp only [Bool.false_eq_true, ↓reduceIte] at hFrom
          cases hk : pc.kind with
          | pawn =>
            rw [hk] at hFrom; simp only [Bool.or_eq_true] at hFrom
            rcases hFrom with ((h | h) | h) | h
            · exact checkPawnOffset_sound h
            · exact checkPawnDouble_sound h
            · exact checkPawnOffset_sound h
            · exact checkPawnOffset_sound h
          | knight =>
            rw [hk] at hFrom; simp only [Bool.or_eq_true] at hFrom
            rcases hFrom with ((((((h | h) | h) | h) | h) | h) | h) | h <;>
              exact checkOffsetMove_sound h
          | king =>
            rw [hk] at hFrom; simp only [Bool.or_eq_true] at hFrom
            rcases hFrom with ((((((h | h) | h) | h) | h) | h) | h) | h <;>
              exact checkOffsetMove_sound h
          | bishop => rw [hk] at hFrom; exact anyDiagMove_sound hFrom
          | rook   => rw [hk] at hFrom; exact anyOrthoMove_sound hFrom
          | queen  =>
            rw [hk] at hFrom
            rcases Bool.or_eq_true .. |>.mp hFrom with h | h
            · exact anyOrthoMove_sound h
            · exact anyDiagMove_sound h
  · rintro ⟨m, hm⟩
    unfold hasLegalMove
    cases m with
    | castleKingside => simp [stepMove?] at hm; simp [hm]
    | castleQueenside => simp [stepMove?] at hm; simp [hm]
    | normal src dst promo =>
      simp only [Bool.or_eq_true]
      right
      exact (anySq_eq_true_iff _).mpr ⟨src, stepNormal_isSome_imp_hasLegalMoveFrom hm⟩

theorem no_legal_move_of_hasLegalMove_false {cfg : CastleConfig} {effEp : Bool} {s : ChessState}
    (h : hasLegalMove cfg effEp s = false) :
    ∀ m : Move, stepMove? cfg effEp s m = none := by
  intro m
  cases hstep : stepMove? cfg effEp s m with
  | none => rfl
  | some s' =>
    have ht : hasLegalMove cfg effEp s = true :=
      (hasLegalMove_eq_true_iff cfg effEp s).mpr ⟨m, by rw [hstep]; rfl⟩
    rw [h] at ht
    cases ht

theorem hasLegalMove_mirror (cfg : CastleConfig) (effEp : Bool) (s : ChessState) :
    hasLegalMove cfg effEp (mirrorState s) = hasLegalMove cfg effEp s := by
  cases h : hasLegalMove cfg effEp s with
  | true =>
    rcases (hasLegalMove_eq_true_iff cfg effEp s).mp h with ⟨m, hm⟩
    apply (hasLegalMove_eq_true_iff cfg effEp (mirrorState s)).mpr
    refine ⟨m.mirror, ?_⟩
    rw [stepMove?_mirror]
    cases hs : stepMove? cfg effEp s m with
    | none => rw [hs] at hm; cases hm
    | some _ => rfl
  | false =>
    cases hm : hasLegalMove cfg effEp (mirrorState s) with
    | false => rfl
    | true =>
      rcases (hasLegalMove_eq_true_iff cfg effEp (mirrorState s)).mp hm with ⟨m, hmm⟩
      have hback : (stepMove? cfg effEp s m.mirror).isSome = true := by
        have h1 := stepMove?_mirror cfg effEp (mirrorState s) m
        rw [mirrorState_invol] at h1
        rw [h1]
        cases hs : stepMove? cfg effEp (mirrorState s) m with
        | none => rw [hs] at hmm; cases hmm
        | some _ => rfl
      have ht := (hasLegalMove_eq_true_iff cfg effEp s).mpr ⟨m.mirror, hback⟩
      rw [h] at ht
      cases ht

theorem isCheckmate_iff (cfg : CastleConfig) (effEp : Bool) (s : ChessState) :
    isCheckmate cfg effEp s = true ↔
      inCheck s.placement s.turn = true ∧ ∀ m : Move, stepMove? cfg effEp s m = none := by
  unfold isCheckmate
  constructor
  · intro h
    have ⟨hchk, hno⟩ := Bool.and_eq_true .. |>.mp h
    have hfalse : hasLegalMove cfg effEp s = false := by
      cases hm : hasLegalMove cfg effEp s with
      | false => rfl
      | true => rw [hm] at hno; cases hno
    exact ⟨hchk, no_legal_move_of_hasLegalMove_false hfalse⟩
  · rintro ⟨hchk, hall⟩
    have hfalse : hasLegalMove cfg effEp s = false := by
      cases hm : hasLegalMove cfg effEp s with
      | false => rfl
      | true =>
        rcases (hasLegalMove_eq_true_iff cfg effEp s).mp hm with ⟨m, hms⟩
        rw [hall m] at hms; cases hms
    rw [hchk, hfalse]; rfl

theorem isCheckmate_mirror (cfg : CastleConfig) (effEp : Bool) (s : ChessState) :
    isCheckmate cfg effEp (mirrorState s) = isCheckmate cfg effEp s := by
  unfold isCheckmate
  have h1 : inCheck (mirrorState s).placement (mirrorState s).turn = inCheck s.placement s.turn :=
    inCheck_mirror s.placement s.turn
  rw [h1, hasLegalMove_mirror]

/-!
## Part 2: Concrete 8×8 `SymGameGraph`, Constructive Reachability Decidability, and Parity Bridge
-/

/-- Concrete 8×8 FIDE / Chess960 `SymGameGraph` for any starting back rank `A` and EP convention `effEp`. -/
def chess960Graph (A : BackRank) (effEp : Bool) : SymGameGraph ChessState where
  Edge := fun u v => ∃ m : Move, stepMove? A.castleConfig effEp u m = some v
  s0 := A.startState
  tau := mirrorState
  tau_invol := mirrorState_invol
  tau_edge := fun {u v} h => by
    rcases h with ⟨m, hm⟩
    refine ⟨m.mirror, ?_⟩
    rw [stepMove?_mirror, hm]
    rfl
  isMateW := fun v => isCheckmate A.castleConfig effEp v = true ∧ v.turn = .black
  isMateB := fun v => isCheckmate A.castleConfig effEp v = true ∧ v.turn = .white
  mate_disjoint := fun _ ⟨⟨_, hB⟩, ⟨_, hW⟩⟩ => by rw [hB] at hW; cases hW
  tau_mateW := fun v => by
    rw [isCheckmate_mirror]
    change (isCheckmate A.castleConfig effEp v = true ∧ v.turn.flip = .black) ↔
           (isCheckmate A.castleConfig effEp v = true ∧ v.turn = .white)
    cases v.turn <;> constructor <;> rintro ⟨h1, h2⟩
    · exact ⟨h1, rfl⟩
    · exact ⟨h1, rfl⟩
    · cases h2
    · cases h2

/-- Concrete 8×8 Standard FIDE Chess (`#518`) `SymGameGraph`. -/
abbrev standardGraph (effEp : Bool) : SymGameGraph ChessState :=
  chess960Graph standardBackRank effEp

/-! ### Constructive Finite-Graph Reachability Decidability (ZERO `Classical.choice`!) -/

private def removeFirstElem {α : Type} [DecidableEq α] (a : α) : List α → List α
  | [] => []
  | b :: t => if b = a then t else b :: removeFirstElem a t

private theorem length_removeFirstElem_of_mem {α : Type} [DecidableEq α] {a : α} :
    ∀ {l : List α}, a ∈ l → (removeFirstElem a l).length + 1 = l.length
  | [], h => nomatch h
  | b :: t, h => by
    unfold removeFirstElem
    split
    · rfl
    · rename_i hne
      cases h with
      | head => exact absurd rfl hne
      | tail _ ht =>
        change (removeFirstElem a t).length + 1 + 1 = t.length + 1
        rw [length_removeFirstElem_of_mem ht]

private theorem mem_removeFirstElem_of_ne {α : Type} [DecidableEq α] {a x : α} (hne : x ≠ a) :
    ∀ {l : List α}, x ∈ l → x ∈ removeFirstElem a l
  | [], h => nomatch h
  | b :: t, h => by
    unfold removeFirstElem
    split
    · rename_i hba
      subst hba
      cases h with
      | head => exact absurd rfl hne
      | tail _ ht => exact ht
    · cases h with
      | head => exact List.Mem.head _
      | tail _ ht => exact List.Mem.tail b (mem_removeFirstElem_of_ne hne ht)

private theorem nodup_length_le_of_subset {α : Type} [DecidableEq α] :
    ∀ {l₁ l₂ : List α}, l₁.Nodup → (∀ x, x ∈ l₁ → x ∈ l₂) → l₁.length ≤ l₂.length
  | [], _, _, _ => Nat.zero_le _
  | a :: t, l₂, hnd, hsub => by
    have ⟨ha_not, hnd_t⟩ := List.nodup_cons.mp hnd
    have ha_l₂ : a ∈ l₂ := hsub a List.mem_cons_self
    have hsub' : ∀ x, x ∈ t → x ∈ removeFirstElem a l₂ := by
      intro x hx
      have hne : x ≠ a := fun hEq => ha_not (hEq ▸ hx)
      exact mem_removeFirstElem_of_ne hne (hsub x (List.mem_cons_of_mem a hx))
    have hih := nodup_length_le_of_subset hnd_t hsub'
    have hlen := length_removeFirstElem_of_mem ha_l₂
    change t.length + 1 ≤ l₂.length
    rw [← hlen]
    exact Nat.succ_le_succ hih

private theorem walk_vertices_length {V : Type} {G : SymGameGraph V} {u v : V}
    (w : G.Walk u v) : w.vertices.length = w.length + 1 := by
  induction w with
  | nil _ => rfl
  | cons _ _ ih =>
    change _ + 1 = _ + 1 + 1
    rw [ih]

private def walkSuffixAt {V : Type} [DecidableEq V] {G : SymGameGraph V} :
    ∀ {u v : V} (w : G.Walk u v) (a : V),
      a ∈ w.vertices → w.vertices.Nodup →
      Σ' w' : G.Walk a v, w'.vertices.Nodup
  | u, _, .nil _, a, hmem, hnd => by
    have hEq : a = u := by
      cases hmem with
      | head => rfl
      | tail _ hnil => cases hnil
    subst hEq
    exact ⟨.nil _, hnd⟩
  | u, _, .cons h rest, a, hmem, hnd =>
    if hEq : a = u then by
      subst hEq
      exact ⟨.cons h rest, hnd⟩
    else by
      have hmem' : a ∈ rest.vertices := by
        cases hmem with
        | head => exact absurd rfl hEq
        | tail _ hm => exact hm
      have hnd' : rest.vertices.Nodup := (List.nodup_cons.mp hnd).2
      exact walkSuffixAt rest a hmem' hnd'

private def walkShortenNodup {V : Type} [DecidableEq V] {G : SymGameGraph V} :
    ∀ {u v : V}, G.Walk u v → Σ' w' : G.Walk u v, w'.vertices.Nodup
  | u, _, .nil _ => ⟨.nil u, List.Pairwise.cons (fun _ h => nomatch h) List.Pairwise.nil⟩
  | u, _, .cons h rest =>
    let ⟨w', hnd'⟩ := walkShortenNodup rest
    if hmem : u ∈ w'.vertices then
      walkSuffixAt w' u hmem hnd'
    else
      ⟨.cons h w', List.nodup_cons.mpr ⟨hmem, hnd'⟩⟩

/-- Bounded left-recursive reachability checker on a finite vertex list. -/
def reachInAux {V : Type} [DecidableEq V] (elems : List V) (edgeBool : V → V → Bool) :
    Nat → V → V → Bool
  | 0, u, v => u == v
  | k + 1, u, v =>
    reachInAux elems edgeBool k u v ||
      elems.any (fun w => edgeBool u w && reachInAux elems edgeBool k w v)

private theorem reachInAux_refl {V : Type} [DecidableEq V] (elems : List V)
    (edgeBool : V → V → Bool) (u : V) :
    ∀ k : Nat, reachInAux elems edgeBool k u u = true
  | 0 => beq_self_eq_true u
  | k + 1 => by
    unfold reachInAux
    rw [reachInAux_refl elems edgeBool u k]
    rfl

private theorem list_any_eq_true_iff {α : Type} (p : α → Bool) :
    ∀ (l : List α), l.any p = true ↔ ∃ x, x ∈ l ∧ p x = true
  | [] => ⟨(fun h => by cases h), (fun ⟨_, hx, _⟩ => nomatch hx)⟩
  | a :: t => by
    have ih := list_any_eq_true_iff p t
    change (p a || t.any p) = true ↔ _
    rw [Bool.or_eq_true, ih]
    constructor
    · rintro (hpa | ⟨x, hxt, hpx⟩)
      · exact ⟨a, List.Mem.head t, hpa⟩
      · exact ⟨x, List.Mem.tail a hxt, hpx⟩
    · rintro ⟨x, hx, hpx⟩
      cases hx with
      | head => exact Or.inl hpx
      | tail _ hxt => exact Or.inr ⟨x, hxt, hpx⟩

private theorem reachInAux_sound {V : Type} [DecidableEq V]
    (G : SymGameGraph V) (elems : List V) (edgeBool : V → V → Bool)
    (hEdge : ∀ u v, edgeBool u v = true → G.Edge u v) :
    ∀ (k : Nat) (u v : V), reachInAux elems edgeBool k u v = true → G.Reach u v
  | 0, u, v, h => by
    have hEq := beq_iff_eq.mp h
    subst hEq
    exact G.reach_refl u
  | k + 1, u, v, h => by
    unfold reachInAux at h
    rcases Bool.or_eq_true .. |>.mp h with h1 | h2
    · exact reachInAux_sound G elems edgeBool hEdge k u v h1
    · rcases (list_any_eq_true_iff _ elems).mp h2 with ⟨w, _, hw⟩
      have ⟨he, hr⟩ := Bool.and_eq_true .. |>.mp hw
      exact G.reach_trans (G.reach_step (hEdge u w he))
        (reachInAux_sound G elems edgeBool hEdge k w v hr)

private theorem reachInAux_complete_walk {V : Type} [DecidableEq V]
    (G : SymGameGraph V) (F : FiniteType V) (edgeBool : V → V → Bool)
    (hEdge : ∀ u v, G.Edge u v → edgeBool u v = true) :
    ∀ {u v : V} (w : G.Walk u v) (k : Nat),
      w.length ≤ k → reachInAux F.elems edgeBool k u v = true
  | u, _, .nil _, k, _ => reachInAux_refl F.elems edgeBool u k
  | u, v, .cons (v := mid) h rest, k, hle => by
    cases k with
    | zero => exact nomatch hle
    | succ k' =>
      have hle' : rest.length ≤ k' := Nat.le_of_succ_le_succ hle
      have hih := reachInAux_complete_walk G F edgeBool hEdge rest k' hle'
      unfold reachInAux
      apply (Bool.or_eq_true ..).mpr
      right
      exact (list_any_eq_true_iff _ F.elems).mpr
        ⟨mid, F.complete mid, Bool.and_eq_true .. |>.mpr ⟨hEdge u mid h, hih⟩⟩

/-- Constructive zero-axiom decidability of reachability on ANY finite `SymGameGraph`
    with a decidable edge relation (ZERO `Classical.choice`!). -/
@[instance_reducible]
def decidableReachOfFinite {V : Type} [DecidableEq V]
    (G : SymGameGraph V) (F : FiniteType V)
    (edgeBool : V → V → Bool)
    (hEdge : ∀ u v, edgeBool u v = true ↔ G.Edge u v) :
    DecidablePred (G.Reach G.s0) := fun v =>
  if h : reachInAux F.elems edgeBool F.elems.length G.s0 v = true then
    isTrue (reachInAux_sound G F.elems edgeBool (fun a b hab => (hEdge a b).mp hab)
      F.elems.length G.s0 v h)
  else
    isFalse (fun hreach => by
      rcases hreach with ⟨w⟩
      let ⟨w', hnd'⟩ := walkShortenNodup w
      have hlen_vert : w'.vertices.length ≤ F.elems.length :=
        nodup_length_le_of_subset hnd' (fun x _ => F.complete x)
      rw [walk_vertices_length] at hlen_vert
      have hlen_le : w'.length ≤ F.elems.length :=
        Nat.le_trans (Nat.le_succ _) hlen_vert
      exact h (reachInAux_complete_walk G F edgeBool (fun a b hab => (hEdge a b).mpr hab)
        w' F.elems.length hlen_le))

/-- Symbolic boolean edge relation for `chess960Graph A effEp`. -/
def chess960EdgeBool (A : BackRank) (effEp : Bool) (u v : ChessState) : Bool :=
  Move.all.any (fun m => stepMove? A.castleConfig effEp u m == some v)

theorem chess960EdgeBool_iff (A : BackRank) (effEp : Bool) (u v : ChessState) :
    chess960EdgeBool A effEp u v = true ↔ (chess960Graph A effEp).Edge u v := by
  unfold chess960EdgeBool chess960Graph
  dsimp only
  rw [list_any_eq_true_iff]
  constructor
  · rintro ⟨m, _, hm⟩
    exact ⟨m, beq_iff_eq.mp hm⟩
  · rintro ⟨m, hm⟩
    exact ⟨m, Move.mem_all m, beq_iff_eq.mpr hm⟩

/-- Constructive zero-`Classical.choice` decidability of reachability in concrete 8×8 Chess960! -/
instance instDecidableReachChess960 (A : BackRank) (effEp : Bool) :
    DecidablePred ((chess960Graph A effEp).Reach (chess960Graph A effEp).s0) :=
  decidableReachOfFinite (chess960Graph A effEp) finiteTypeChessState
    (chess960EdgeBool A effEp) (chess960EdgeBool_iff A effEp)

instance instDecidableIsMateWChess960 (A : BackRank) (effEp : Bool) :
    DecidablePred (chess960Graph A effEp).isMateW :=
  fun v => inferInstanceAs (Decidable (isCheckmate A.castleConfig effEp v = true ∧ v.turn = .black))

instance instDecidableIsMateBChess960 (A : BackRank) (effEp : Bool) :
    DecidablePred (chess960Graph A effEp).isMateB :=
  fun v => inferInstanceAs (Decidable (isCheckmate A.castleConfig effEp v = true ∧ v.turn = .white))

/-! ### Walk Replayers & Zero-`Classical.choice` Even-Parity / `W = B` Bridge -/

/-- Replay a concrete move list under `stepMove? cfg effEp`. -/
def replayMoves? (cfg : CastleConfig) (effEp : Bool) :
    ChessState → List Move → Option ChessState
  | s, [] => some s
  | s, m :: ms =>
    match stepMove? cfg effEp s m with
    | none => none
    | some s' => replayMoves? cfg effEp s' ms

theorem replayMoves?_sound {A : BackRank} {effEp : Bool} {u v : ChessState} :
    ∀ {ms : List Move},
      replayMoves? A.castleConfig effEp u ms = some v →
      (chess960Graph A effEp).Reach u v
  | [], h => by
    cases h
    exact (chess960Graph A effEp).reach_refl u
  | m :: ms, h => by
    unfold replayMoves? at h
    cases hstep : stepMove? A.castleConfig effEp u m with
    | none => rw [hstep] at h; cases h
    | some mid =>
      rw [hstep] at h
      exact (chess960Graph A effEp).reach_trans
        ((chess960Graph A effEp).reach_step ⟨m, hstep⟩)
        (replayMoves?_sound h)

/-- Strict quiet non-pawn walk replayer verifying on EVERY ply that:
    - the move is legal under `stepMove? cfg effEp`,
    - exact castling rights `cr` are preserved,
    - `ep = none`,
    - neither king is in check. -/
def replayQuietPreserving? (cfg : CastleConfig) (effEp : Bool) (cr : Rights) :
    ChessState → List Move → Option ChessState
  | s, [] => some s
  | s, m :: ms =>
    match stepMove? cfg effEp s m with
    | none => none
    | some s' =>
      if s'.rights == cr && s'.ep == none && !inCheck s'.placement s'.turn then
        replayQuietPreserving? cfg effEp cr s' ms
      else none

theorem replayQuietPreserving?_imp_replayMoves? {cfg : CastleConfig} {effEp : Bool} {cr : Rights}
    {u v : ChessState} :
    ∀ {ms : List Move},
      replayQuietPreserving? cfg effEp cr u ms = some v →
      replayMoves? cfg effEp u ms = some v
  | [], h => h
  | m :: ms, h => by
    unfold replayQuietPreserving? at h
    unfold replayMoves?
    cases hstep : stepMove? cfg effEp u m with
    | none => rw [hstep] at h; cases h
    | some mid =>
      rw [hstep] at h; dsimp only at h ⊢
      cases hok : (mid.rights == cr && mid.ep == none && !inCheck mid.placement mid.turn) with
      | false => rw [hok] at h; cases h
      | true =>
        rw [hok] at h
        exact replayQuietPreserving?_imp_replayMoves? h

/-- Zero-`Classical.choice` checkmate color-equality corollary of `s0 ~> τ(s0)`
    (using `VampireParity.cardP_involution_dec` directly). -/
theorem mate_wb_eq_of_reach_tau_s0
    {V : Type} [DecidableEq V]
    (G : SymGameGraph V) (F : FiniteType V)
    [DecidablePred (G.Reach G.s0)]
    [DecidablePred G.isMateW] [DecidablePred G.isMateB]
    (hReachTau : G.Reach G.s0 (G.tau G.s0)) :
    cardP F (fun v => G.isMateW v ∧ G.Reach G.s0 v) =
    cardP F (fun v => G.isMateB v ∧ G.Reach G.s0 v) := by
  have hReachIff : ∀ v, G.Reach G.s0 (G.tau v) ↔ G.Reach G.s0 v := by
    intro v
    constructor
    · intro hr
      have h1 := G.reach_trans hReachTau (G.reach_tau hr)
      rw [G.tau_invol v] at h1
      exact h1
    · intro hr
      exact G.reach_trans hReachTau (G.reach_tau hr)
  rw [← cardP_involution_dec F G.tau G.tau_invol (fun v => G.isMateW v ∧ G.Reach G.s0 v)]
  apply cardP_congr_iff F
  intro v
  rw [G.tau_mateW v, hReachIff v]

/-- Master bridge lemma directly invoking `Checkmate.VampireParity.card_reachable_even_of_no_vampires`
    and `card_reachable_layer_even_of_no_vampires` (ZERO `Classical.choice`!). -/
theorem bridge_reach_tau_s0_to_zero_vampires_and_even_parity
    (A : BackRank) (effEp : Bool)
    (hReachTau : (chess960Graph A effEp).Reach (chess960Graph A effEp).s0
                   ((chess960Graph A effEp).tau (chess960Graph A effEp).s0)) :
    let G := chess960Graph A effEp
    (∀ v, ¬ Vampire G v) ∧
    cardP finiteTypeChessState (G.Reach G.s0) % 2 = 0 ∧
    (∀ (L : Type) [DecidableEq L] (layer : ChessState → L),
      (∀ v, layer (G.tau v) = layer v) →
      ∀ ℓ : L, cardP finiteTypeChessState (fun v => G.Reach G.s0 v ∧ layer v = ℓ) % 2 = 0) ∧
    cardP finiteTypeChessState (fun v => G.isMateW v ∧ G.Reach G.s0 v) =
      cardP finiteTypeChessState (fun v => G.isMateB v ∧ G.Reach G.s0 v) := by
  intro G
  refine ⟨no_vampires_of_reach_tau_s0 G hReachTau,
          card_reachable_even_of_no_vampires G finiteTypeChessState mirrorState_fpf hReachTau,
          fun L _ layer hlayer ℓ =>
            card_reachable_layer_even_of_no_vampires G finiteTypeChessState mirrorState_fpf
              hReachTau layer hlayer ℓ,
          mate_wb_eq_of_reach_tau_s0 G finiteTypeChessState hReachTau⟩

/-!
## Part 3: Concrete 8×8 Standard-Chess Full-State Checkmate Vampires
    `M_VAMP_30` (29 plies), `M_B_VAMP_30` (28 plies), & 38-Ply Board-Only Pairing Witness
-/

/-- Helper constructor for a quiet/capture non-promotion move `src → dst`. -/
abbrev mv (src dst : Sq) : Move := .normal src dst none

/-- Exact board of `M_VAMP_30`:
    `r1b1kb1r/ppppp1p1/4NpQp/8/N7/1P6/PP1PPPPP/nRB1KB1R`. -/
def mvamp30Board : Board where
  r0 := ⟨some .bn, some .wr, some .wb, none,     some .wk, some .wb, none,     some .wr⟩
  r1 := ⟨some .wp, some .wp, none,     some .wp, some .wp, some .wp, some .wp, some .wp⟩
  r2 := ⟨none,     some .wp, none,     none,     none,     none,     none,     none⟩
  r3 := ⟨some .wn, none,     none,     none,     none,     none,     none,     none⟩
  r4 := Row.empty
  r5 := ⟨none,     none,     none,     none,     some .wn, some .bp, some .wq, some .bp⟩
  r6 := ⟨some .bp, some .bp, some .bp, some .bp, some .bp, none,     some .bp, none⟩
  r7 := ⟨some .br, none,     some .bb, none,     some .bk, some .bb, none,     some .br⟩

/-- Exact full state of `M_VAMP_30` (`b Kkq -`). -/
def mvamp30State : ChessState :=
  ⟨mvamp30Board, .black, ⟨true, false, true, true⟩, none⟩

/-- Exact 29-ply legal game from `startPos` to `M_VAMP_30`:
    `1. Na3 Na6 2. Rb1 Nc5 3. Nc4 Nb3 4. Na5 Na1 5. Nc6 Nf6 6. Nxd8 Ne4 7. Ne6 Nc5
     8. Nf3 Ne4 9. Nfd4 Nc5 10. Nb5 Ne4 11. Nc3 Nc5 12. Na4 Ncb3 13. cxb3 f6
     14. Qc2 h6 15. Qg6#`. -/
def mvamp30Moves : List Move :=
  [ mv Sq.b1 Sq.a3, mv Sq.b8 Sq.a6,
    mv Sq.a1 Sq.b1, mv Sq.a6 Sq.c5,
    mv Sq.a3 Sq.c4, mv Sq.c5 Sq.b3,
    mv Sq.c4 Sq.a5, mv Sq.b3 Sq.a1,
    mv Sq.a5 Sq.c6, mv Sq.g8 Sq.f6,
    mv Sq.c6 Sq.d8, mv Sq.f6 Sq.e4,
    mv Sq.d8 Sq.e6, mv Sq.e4 Sq.c5,
    mv Sq.g1 Sq.f3, mv Sq.c5 Sq.e4,
    mv Sq.f3 Sq.d4, mv Sq.e4 Sq.c5,
    mv Sq.d4 Sq.b5, mv Sq.c5 Sq.e4,
    mv Sq.b5 Sq.c3, mv Sq.e4 Sq.c5,
    mv Sq.c3 Sq.a4, mv Sq.c5 Sq.b3,
    mv Sq.c2 Sq.b3, mv Sq.f7 Sq.f6,
    mv Sq.d1 Sq.c2, mv Sq.h7 Sq.h6,
    mv Sq.c2 Sq.g6 ]

/-- Exact board of `M_B_VAMP_30`:
    `Nrb1kb1r/pp1ppppp/1p6/8/n7/4nPqP/PPPPP1P1/R1B1KB1R`. -/
def mbvamp30Board : Board where
  r0 := ⟨some .wr, none,     some .wb, none,     some .wk, some .wb, none,     some .wr⟩
  r1 := ⟨some .wp, some .wp, some .wp, some .wp, some .wp, none,     some .wp, none⟩
  r2 := ⟨none,     none,     none,     none,     some .bn, some .wp, some .bq, some .wp⟩
  r3 := ⟨some .bn, none,     none,     none,     none,     none,     none,     none⟩
  r4 := Row.empty
  r5 := ⟨none,     some .bp, none,     none,     none,     none,     none,     none⟩
  r6 := ⟨some .bp, some .bp, none,     some .bp, some .bp, some .bp, some .bp, some .bp⟩
  r7 := ⟨some .wn, some .br, some .bb, none,     some .bk, some .bb, none,     some .br⟩

/-- Exact full state of `M_B_VAMP_30` (`w KQk -`). -/
def mbvamp30State : ChessState :=
  ⟨mbvamp30Board, .white, ⟨true, true, true, false⟩, none⟩

/-- Exact 28-ply legal game from `startPos` to `M_B_VAMP_30`:
    `1. Na3 Na6 2. Nc4 Rb8 3. Nb6 Nc5 4. Na8 Na4 5. Nf3 Nc3 6. Ne5 Nxd1 7. Nc4 Ne3
     8. Ne5 Nf6 9. Nc4 Nfd5 10. Ne5 Nc3 11. Nc4 Na4 12. Nb6 cxb6 13. f3 Qc7
     14. h3 Qg3#`. -/
def mbvamp30Moves : List Move :=
  [ mv Sq.b1 Sq.a3, mv Sq.b8 Sq.a6,
    mv Sq.a3 Sq.c4, mv Sq.a8 Sq.b8,
    mv Sq.c4 Sq.b6, mv Sq.a6 Sq.c5,
    mv Sq.b6 Sq.a8, mv Sq.c5 Sq.a4,
    mv Sq.g1 Sq.f3, mv Sq.a4 Sq.c3,
    mv Sq.f3 Sq.e5, mv Sq.c3 Sq.d1,
    mv Sq.e5 Sq.c4, mv Sq.d1 Sq.e3,
    mv Sq.c4 Sq.e5, mv Sq.g8 Sq.f6,
    mv Sq.e5 Sq.c4, mv Sq.f6 Sq.d5,
    mv Sq.c4 Sq.e5, mv Sq.d5 Sq.c3,
    mv Sq.e5 Sq.c4, mv Sq.c3 Sq.a4,
    mv Sq.c4 Sq.b6, mv Sq.c7 Sq.b6,
    mv Sq.f2 Sq.f3, mv Sq.d8 Sq.c7,
    mv Sq.h2 Sq.h3, mv Sq.c7 Sq.g3 ]

/-- Exact board-only paired twin of `M_VAMP_30`: identical `(board, stm)` to `tau(M_VAMP_30)`
    (`Nrb1kb1r/pp1ppppp/1p6/n7/8/4nPqP/PPPPP1P1/R1B1KB1R w`), reached with `cr = k`
    (dropping White's `KQ` via a 7-move `Ke1` cycle `e1-f2-g3-h4-h3-g3-f2-e1`). -/
def tauMvamp30BoardPairState : ChessState :=
  ⟨mvamp30Board.mirror, .white, ⟨false, false, true, false⟩, none⟩

/-- Exact 38-ply legal game from `startPos` reaching `tau(M_VAMP_30)`'s exact `(board, stm)`
    with `cr = k` (`1. Na3 Nc6 2. Nc4 Rb8 3. Nb6 Na5 4. Na8 Nf6 5. Nf3 Ne4 6. Ne5 Nc3
     7. Nd3 Nxd1 8. Nb4 Ne3 9. f3 Nc6 10. Kf2 Na5 11. Kg3 Nc6 12. Kh4 Na5 13. Kh3 Nc6
     14. Kg3 Na5 15. Kf2 Nc6 16. Nd5 Na5 17. Nb6 cxb6 18. Ke1 Qc7 19. h3 Qg3#`). -/
def tauMvamp30BoardPairMoves : List Move :=
  [ mv Sq.b1 Sq.a3, mv Sq.b8 Sq.c6,
    mv Sq.a3 Sq.c4, mv Sq.a8 Sq.b8,
    mv Sq.c4 Sq.b6, mv Sq.c6 Sq.a5,
    mv Sq.b6 Sq.a8, mv Sq.g8 Sq.f6,
    mv Sq.g1 Sq.f3, mv Sq.f6 Sq.e4,
    mv Sq.f3 Sq.e5, mv Sq.e4 Sq.c3,
    mv Sq.e5 Sq.d3, mv Sq.c3 Sq.d1,
    mv Sq.d3 Sq.b4, mv Sq.d1 Sq.e3,
    mv Sq.f2 Sq.f3, mv Sq.a5 Sq.c6,
    mv Sq.e1 Sq.f2, mv Sq.c6 Sq.a5,
    mv Sq.f2 Sq.g3, mv Sq.a5 Sq.c6,
    mv Sq.g3 Sq.h4, mv Sq.c6 Sq.a5,
    mv Sq.h4 Sq.h3, mv Sq.a5 Sq.c6,
    mv Sq.h3 Sq.g3, mv Sq.c6 Sq.a5,
    mv Sq.g3 Sq.f2, mv Sq.a5 Sq.c6,
    mv Sq.b4 Sq.d5, mv Sq.c6 Sq.a5,
    mv Sq.d5 Sq.b6, mv Sq.c7 Sq.b6,
    mv Sq.f2 Sq.e1, mv Sq.d8 Sq.c7,
    mv Sq.h2 Sq.h3, mv Sq.c7 Sq.g3 ]

/-! #### Kernel-Checked Concrete 8×8 Theorems (`by decide`, ZERO `native_decide`!) -/

theorem mvamp30_replay_true :
    replayMoves? standardCastleConfig true standardBackRank.startState mvamp30Moves =
      some mvamp30State := by decide

theorem mvamp30_replay_false :
    replayMoves? standardCastleConfig false standardBackRank.startState mvamp30Moves =
      some mvamp30State := by decide

theorem mvamp30_checkmate_true :
    isCheckmate standardCastleConfig true mvamp30State = true := by decide

theorem mvamp30_checkmate_false :
    isCheckmate standardCastleConfig false mvamp30State = true := by decide

/-- **Concrete 8×8 `M_VAMP_30` Legal Reachability & Checkmate Theorem (`V1` Thm V1-1(1)):**
    For BOTH FIDE effective EP (`effEp = true`) and FEN EP (`effEp = false`), `M_VAMP_30`
    (`30` pieces, `16` pawns, `cr = Kkq`, `ep = none`) is legally reachable from standard
    `startPos` in `29` plies, Black's king is in check (from `Qg6`), and Black has
    strictly ZERO legal FIDE replies across every `m : Move`. -/
theorem mvamp30_legal_reach_and_checkmate (effEp : Bool) :
    mvamp30Moves.length = 29 ∧
    mvamp30Board.pieceCount = 30 ∧
    mvamp30Board.pawnCount = 16 ∧
    mvamp30State.rights = ⟨true, false, true, true⟩ ∧
    (standardGraph effEp).Reach (standardGraph effEp).s0 mvamp30State ∧
    inCheck mvamp30Board .black = true ∧
    (∀ m : Move, stepMove? standardCastleConfig effEp mvamp30State m = none) ∧
    (standardGraph effEp).isMateW mvamp30State := by
  have hrep : replayMoves? standardCastleConfig effEp standardBackRank.startState mvamp30Moves =
      some mvamp30State := by
    cases effEp
    · exact mvamp30_replay_false
    · exact mvamp30_replay_true
  have hcm : isCheckmate standardCastleConfig effEp mvamp30State = true := by
    cases effEp
    · exact mvamp30_checkmate_false
    · exact mvamp30_checkmate_true
  have ⟨hchk, hno⟩ := (isCheckmate_iff standardCastleConfig effEp mvamp30State).mp hcm
  exact ⟨rfl, rfl, rfl, rfl, replayMoves?_sound hrep, hchk, hno, ⟨hcm, rfl⟩⟩

theorem mbvamp30_replay_true :
    replayMoves? standardCastleConfig true standardBackRank.startState mbvamp30Moves =
      some mbvamp30State := by decide

theorem mbvamp30_replay_false :
    replayMoves? standardCastleConfig false standardBackRank.startState mbvamp30Moves =
      some mbvamp30State := by decide

theorem mbvamp30_checkmate_true :
    isCheckmate standardCastleConfig true mbvamp30State = true := by decide

theorem mbvamp30_checkmate_false :
    isCheckmate standardCastleConfig false mbvamp30State = true := by decide

/-- **Concrete 8×8 `M_B_VAMP_30` Legal Reachability & Checkmate Theorem (`V1` Thm V1-1(2)):**
    For BOTH `V_leg` and `V_FEN`, `M_B_VAMP_30` (`30` pieces, `16` pawns, `cr = KQk`, `ep = none`)
    is legally reachable from standard `startPos` in `28` plies, White's king is in check
    (from `Qg3`), and White has strictly ZERO legal FIDE replies across every `m : Move`. -/
theorem mbvamp30_legal_reach_and_checkmate (effEp : Bool) :
    mbvamp30Moves.length = 28 ∧
    mbvamp30Board.pieceCount = 30 ∧
    mbvamp30Board.pawnCount = 16 ∧
    mbvamp30State.rights = ⟨true, true, true, false⟩ ∧
    (standardGraph effEp).Reach (standardGraph effEp).s0 mbvamp30State ∧
    inCheck mbvamp30Board .white = true ∧
    (∀ m : Move, stepMove? standardCastleConfig effEp mbvamp30State m = none) ∧
    (standardGraph effEp).isMateB mbvamp30State := by
  have hrep : replayMoves? standardCastleConfig effEp standardBackRank.startState mbvamp30Moves =
      some mbvamp30State := by
    cases effEp
    · exact mbvamp30_replay_false
    · exact mbvamp30_replay_true
  have hcm : isCheckmate standardCastleConfig effEp mbvamp30State = true := by
    cases effEp
    · exact mbvamp30_checkmate_false
    · exact mbvamp30_checkmate_true
  have ⟨hchk, hno⟩ := (isCheckmate_iff standardCastleConfig effEp mbvamp30State).mp hcm
  exact ⟨rfl, rfl, rfl, rfl, replayMoves?_sound hrep, hchk, hno, ⟨hcm, rfl⟩⟩

theorem tau_mvamp30_board_pair_replay_true :
    replayMoves? standardCastleConfig true standardBackRank.startState tauMvamp30BoardPairMoves =
      some tauMvamp30BoardPairState := by decide

theorem tau_mvamp30_board_pair_replay_false :
    replayMoves? standardCastleConfig false standardBackRank.startState tauMvamp30BoardPairMoves =
      some tauMvamp30BoardPairState := by decide

theorem tau_mvamp30_board_pair_checkmate_true :
    isCheckmate standardCastleConfig true tauMvamp30BoardPairState = true := by decide

theorem tau_mvamp30_board_pair_checkmate_false :
    isCheckmate standardCastleConfig false tauMvamp30BoardPairState = true := by decide

/-- **Concrete 8×8 38-Ply Board-Only Pairing Theorem for `tau(M_VAMP_30)` (`V1` Thm V1-1(4)):**
    Once castling rights `KQk` are relaxed to `k`, `tau(M_VAMP_30)`'s exact `(board, stm)`
    checkmate IS legally reachable from `startPos` in `38` plies (via White's 7-move King cycle
    `Ke1-f2-g3-h4-h3-g3-f2-e1`), cleanly separating full-state (`V_leg`/`V_FEN`) checkmate
    vampires from board-only (`V_board`/`V_board+stm`) pairing. -/
theorem tau_mvamp30_board_only_paired_38ply (effEp : Bool) :
    tauMvamp30BoardPairMoves.length = 38 ∧
    (standardGraph effEp).Reach (standardGraph effEp).s0 tauMvamp30BoardPairState ∧
    tauMvamp30BoardPairState.placement = (mirrorState mvamp30State).placement ∧
    tauMvamp30BoardPairState.turn = (mirrorState mvamp30State).turn ∧
    tauMvamp30BoardPairState.rights = ⟨false, false, true, false⟩ ∧
    tauMvamp30BoardPairState.rights ≠ (mirrorState mvamp30State).rights ∧
    inCheck tauMvamp30BoardPairState.placement .white = true ∧
    (∀ m : Move, stepMove? standardCastleConfig effEp tauMvamp30BoardPairState m = none) ∧
    (standardGraph effEp).isMateB tauMvamp30BoardPairState := by
  have hrep : replayMoves? standardCastleConfig effEp standardBackRank.startState
      tauMvamp30BoardPairMoves = some tauMvamp30BoardPairState := by
    cases effEp
    · exact tau_mvamp30_board_pair_replay_false
    · exact tau_mvamp30_board_pair_replay_true
  have hcm : isCheckmate standardCastleConfig effEp tauMvamp30BoardPairState = true := by
    cases effEp
    · exact tau_mvamp30_board_pair_checkmate_false
    · exact tau_mvamp30_board_pair_checkmate_true
  have ⟨hchk, hno⟩ := (isCheckmate_iff standardCastleConfig effEp tauMvamp30BoardPairState).mp hcm
  have hneRights : tauMvamp30BoardPairState.rights ≠ (mirrorState mvamp30State).rights := by decide
  exact ⟨rfl, replayMoves?_sound hrep, rfl, rfl, rfl, hneRights, hchk, hno, ⟨hcm, rfl⟩⟩

/-!
## Part 4: Concrete 8×8 Class-S Chess960 (`108 / 960`) Zero-Vampire & Even-Parity Theorem
-/

private def setOptList (idx : Nat) (val : PieceKind) : List (Option PieceKind) → List (Option PieceKind)
  | [] => []
  | a :: t =>
    match idx with
    | 0 => some val :: t
    | k + 1 => a :: setOptList k val t

private def nthEmptyIdxAux (pos rem : Nat) : List (Option PieceKind) → Nat
  | [] => pos
  | a :: t =>
    match a with
    | none =>
      match rem with
      | 0 => pos
      | k + 1 => nthEmptyIdxAux (pos + 1) k t
    | some _ => nthEmptyIdxAux (pos + 1) rem t

private def placeAtNthEmpty (rem : Nat) (val : PieceKind) (arr : List (Option PieceKind)) :
    List (Option PieceKind) :=
  setOptList (nthEmptyIdxAux 0 rem arr) val arr

private def scharnaglKnights (kn : Nat) : Nat × Nat :=
  if kn == 0 then (0, 1)
  else if kn == 1 then (0, 2)
  else if kn == 2 then (0, 3)
  else if kn == 3 then (0, 4)
  else if kn == 4 then (1, 2)
  else if kn == 5 then (1, 3)
  else if kn == 6 then (1, 4)
  else if kn == 7 then (2, 3)
  else if kn == 8 then (2, 4)
  else (3, 4)

private def getOptAt : Nat → List (Option PieceKind) → PieceKind
  | _, [] => .rook
  | 0, a :: _ => match a with | some k => k | none => .rook
  | n + 1, _ :: t => getOptAt n t

private def listToBackRank (l : List (Option PieceKind)) : BackRank :=
  ⟨getOptAt 0 l, getOptAt 1 l, getOptAt 2 l, getOptAt 3 l,
   getOptAt 4 l, getOptAt 5 l, getOptAt 6 l, getOptAt 7 l⟩

/-- Exact FIDE Scharnagl generator (`0..959` → `BackRank`, `#0 = BBQNNRKR`, `#518 = RNBQKBNR`). -/
def scharnagl (n : Nat) : BackRank :=
  let b1 := n % 4
  let n2 := n / 4
  let b2 := n2 % 4
  let n3 := n2 / 4
  let q  := n3 % 6
  let kn := n3 / 6
  let (k1, k2) := scharnaglKnights kn
  let a0 : List (Option PieceKind) := [none, none, none, none, none, none, none, none]
  let a1 := setOptList (2 * b1 + 1) .bishop a0
  let a2 := setOptList (2 * b2) .bishop a1
  let a3 := placeAtNthEmpty q .queen a2
  let a4 := placeAtNthEmpty k2 .knight a3
  let a5 := placeAtNthEmpty k1 .knight a4
  let a6 := placeAtNthEmpty 0 .rook a5
  let a7 := placeAtNthEmpty 0 .king a6
  let a8 := placeAtNthEmpty 0 .rook a7
  listToBackRank a8

private def indexOfAux {α : Type} [DecidableEq α] (x : α) (pos : Nat) : List α → Nat
  | [] => pos
  | a :: t => if a = x then pos else indexOfAux x (pos + 1) t

private def knightPairIndex (k1 k2 : Nat) : Nat :=
  if k1 == 0 && k2 == 1 then 0
  else if k1 == 0 && k2 == 2 then 1
  else if k1 == 0 && k2 == 3 then 2
  else if k1 == 0 && k2 == 4 then 3
  else if k1 == 1 && k2 == 2 then 4
  else if k1 == 1 && k2 == 3 then 5
  else if k1 == 1 && k2 == 4 then 6
  else if k1 == 2 && k2 == 3 then 7
  else if k1 == 2 && k2 == 4 then 8
  else 9

/-- Scharnagl index recovery on generated arrays. -/
def scharnaglIndex (A : BackRank) : Nat :=
  let bFiles := A.filesOf .bishop
  let b1File := match bFiles.filter (fun f => f.toNat % 2 == 1) with | [] => 1 | f :: _ => f.toNat
  let b2File := match bFiles.filter (fun f => f.toNat % 2 == 0) with | [] => 0 | f :: _ => f.toNat
  let b1 := b1File / 2
  let b2 := b2File / 2
  let nonB := File.all.filter (fun f => A.get f != .bishop)
  let qFile : File := match A.filesOf .queen with | [] => .fd | f :: _ => f
  let q := indexOfAux qFile 0 nonB
  let nonBQ := nonB.filter (fun f => f != qFile)
  let (k1, k2) :=
    match A.filesOf .knight with
    | [] => (0, 1)
    | n1 :: rest =>
      match rest with
      | [] => (0, 1)
      | n2 :: _ => (indexOfAux n1 0 nonBQ, indexOfAux n2 0 nonBQ)
  let kn := knightPairIndex k1 k2
  ((kn * 6 + q) * 4 + b2) * 4 + b1

private def hasLen1 {α : Type} : List α → Option α
  | [] => none
  | a :: t => match t with | [] => some a | _ :: _ => none

private def hasLen2 {α : Type} : List α → Option (α × α)
  | [] => none
  | a :: t =>
    match t with
    | [] => none
    | b :: u => match u with | [] => some (a, b) | _ :: _ => none

/-- Exact FIDE Chess960 validity predicate on a `BackRank`. -/
def isValidChess960 (A : BackRank) : Bool :=
  match hasLen1 (A.filesOf .king) with
  | none => false
  | some k =>
    match hasLen1 (A.filesOf .queen) with
    | none => false
    | some _ =>
      match hasLen2 (A.filesOf .rook) with
      | none => false
      | some (r1, r2) =>
        match hasLen2 (A.filesOf .bishop) with
        | none => false
        | some (b1, b2) =>
          match hasLen2 (A.filesOf .knight) with
          | none => false
          | some _ =>
            decide (r1.toNat < k.toNat ∧ k.toNat < r2.toNat) &&
            ((b1.toNat + b2.toNat) % 2 == 1)

private def range4 : List Nat := [0, 1, 2, 3]
private def range6 : List Nat := [0, 1, 2, 3, 4, 5]
private def range10 : List Nat := [0, 1, 2, 3, 4, 5, 6, 7, 8, 9]

/-- One 16-element Scharnagl index block for fixed `(kn, q)` (`b2 ∈ 0..3, b1 ∈ 0..3`). -/
def scharnaglIdxBlock (kn q : Nat) : List Nat :=
  range4.flatMap (fun b2 => range4.map (fun b1 => ((kn * 6 + q) * 4 + b2) * 4 + b1))

/-- Partition of `0..959` into `60` blocks of `16` indices (keeps kernel `decide` depth `≤ 60`). -/
def scharnaglIdxBlocks : List (List Nat) :=
  range10.flatMap (fun kn => range6.map (fun q => scharnaglIdxBlock kn q))

/-- Exact ordered list of all `960` FIDE Chess960 Scharnagl indices `0..959`. -/
def allScharnaglIdxs : List Nat :=
  scharnaglIdxBlocks.flatten

/-- Complete list of all `960` FIDE Chess960 Scharnagl back-rank arrays (`#0..#959`). -/
def allChess960 : List BackRank :=
  allScharnaglIdxs.map scharnagl

private theorem length_flatten_eq_sum {α : Type} :
    ∀ (ls : List (List α)), ls.flatten.length = (ls.map List.length).sum
  | [] => rfl
  | l :: ls => by
    change (l ++ ls.flatten).length = l.length + (ls.map List.length).sum
    rw [List.length_append, length_flatten_eq_sum ls]

private theorem scharnaglIdxBlocks_total_length :
    (scharnaglIdxBlocks.map List.length).sum = 960 := by decide

theorem allChess960_length : allChess960.length = 960 := by
  unfold allChess960 allScharnaglIdxs
  rw [List.length_map, length_flatten_eq_sum, scharnaglIdxBlocks_total_length]

theorem scharnagl_518_eq_standard : scharnagl 518 = standardBackRank := rfl

private theorem all_eq_true_elim {α : Type} {p : α → Bool} :
    ∀ {l : List α}, l.all p = true → ∀ x, x ∈ l → p x = true
  | [], _, _, hx => nomatch hx
  | a :: t, h, x, hx => by
    change (p a && t.all p) = true at h
    have ⟨hpa, ht⟩ := Bool.and_eq_true .. |>.mp h
    cases hx with
    | head => exact hpa
    | tail _ hxt => exact all_eq_true_elim ht x hxt

private theorem mem_flatten_elim {α : Type} {x : α} :
    ∀ {ls : List (List α)}, x ∈ ls.flatten → ∃ l, l ∈ ls ∧ x ∈ l
  | [], h => nomatch h
  | l :: ls, h => by
    rcases List.mem_append.mp h with hl | hrest
    · exact ⟨l, List.Mem.head ls, hl⟩
    · rcases mem_flatten_elim hrest with ⟨l', hl', hx⟩
      exact ⟨l', List.Mem.tail l hl', hx⟩

private theorem all_of_blocks {α : Type} {p : α → Bool} {ls : List (List α)}
    (h : ls.all (fun l => l.all p) = true) :
    ∀ x, x ∈ ls.flatten → p x = true := by
  intro x hx
  rcases mem_flatten_elim hx with ⟨l, hl, hxl⟩
  exact all_eq_true_elim (all_eq_true_elim h l hl) x hxl

private theorem scharnagl_left_inv_blocks :
    scharnaglIdxBlocks.all (fun blk => blk.all (fun i => scharnaglIndex (scharnagl i) == i)) = true := by
  decide

private theorem nodup_append_disj {α : Type} {l₁ l₂ : List α}
    (h₁ : l₁.Nodup) (h₂ : l₂.Nodup) (hd : ∀ x, x ∈ l₁ → x ∉ l₂) :
    (l₁ ++ l₂).Nodup := by
  induction l₁ with
  | nil => exact h₂
  | cons a t ih =>
    have ⟨ha, hnd_t⟩ := List.nodup_cons.mp h₁
    refine List.nodup_cons.mpr ⟨?_, ih hnd_t (fun x hx => hd x (List.Mem.tail a hx))⟩
    intro hm
    rcases List.mem_append.mp hm with h1 | h2
    · exact ha h1
    · exact hd a List.mem_cons_self h2

private theorem nodup_flatMap_of_disj {α β : Type} {l : List α} {f : α → List β}
    (hnd : l.Nodup)
    (hf : ∀ a, a ∈ l → (f a).Nodup)
    (hdisj : ∀ a b, a ∈ l → b ∈ l → a ≠ b → ∀ y, y ∈ f a → y ∉ f b) :
    (l.flatMap f).Nodup := by
  induction l with
  | nil => exact List.Pairwise.nil
  | cons a t ih =>
    have ⟨ha_not, hnd_t⟩ := List.nodup_cons.mp hnd
    rw [List.flatMap_cons]
    refine nodup_append_disj (hf a List.mem_cons_self)
      (ih hnd_t (fun b hb => hf b (List.Mem.tail a hb))
        (fun x y hx hy => hdisj x y (List.Mem.tail a hx) (List.Mem.tail a hy))) ?_
    intro y hy hmem
    rcases List.mem_flatMap.mp hmem with ⟨b, hbt, hyb⟩
    have hne : a ≠ b := fun hEq => ha_not (hEq ▸ hbt)
    exact hdisj a b List.mem_cons_self (List.Mem.tail a hbt) hne y hy hyb

private theorem map_nodup_of_left_inv {α β : Type} (f : α → β) (g : β → α) :
    ∀ {l : List α}, l.Nodup → (∀ x, x ∈ l → g (f x) = x) → (l.map f).Nodup
  | [], _, _ => List.Pairwise.nil
  | a :: t, hnd, hinv => by
    have ⟨ha_not, hnd_t⟩ := List.nodup_cons.mp hnd
    have hinv_t : ∀ x, x ∈ t → g (f x) = x :=
      fun x hx => hinv x (List.Mem.tail a hx)
    refine List.nodup_cons.mpr ⟨?_, map_nodup_of_left_inv f g hnd_t hinv_t⟩
    intro hmem
    rcases List.mem_map.mp hmem with ⟨x, hxt, hfx⟩
    have hEq : x = a := by
      have hg := congrArg g hfx
      rw [hinv_t x hxt, hinv a List.mem_cons_self] at hg
      exact hg
    exact ha_not (hEq ▸ hxt)

private theorem mul_add_inj {m a a' b b' : Nat} (hb : b < m) (hb' : b' < m)
    (h : a * m + b = a' * m + b') : a = a' ∧ b = b' := by
  have hle : ∀ {x y r s : Nat}, r < m → x * m + r = y * m + s → ¬ (x < y) := by
    intro x y r s hr heq hlt
    have h1 : (x + 1) * m ≤ y * m := Nat.mul_le_mul_right m hlt
    have h2 : x * m + r < x * m + m := Nat.add_lt_add_left hr _
    have h3 : x * m + m = (x + 1) * m := by rw [Nat.add_mul, Nat.one_mul]
    rw [h3] at h2
    have h4 : x * m + r < y * m + s :=
      Nat.lt_of_lt_of_le h2 (Nat.le_trans h1 (Nat.le_add_right _ _))
    rw [heq] at h4
    exact Nat.lt_irrefl _ h4
  rcases Nat.lt_trichotomy a a' with hlt | rfl | hgt
  · exact False.elim (hle hb h hlt)
  · exact ⟨rfl, Nat.add_left_cancel h⟩
  · exact False.elim (hle hb' h.symm hgt)

private theorem lt4_of_mem_range4 {x : Nat} (hx : x ∈ range4) : x < 4 := by
  rcases List.mem_cons.mp hx with rfl | h; · decide
  rcases List.mem_cons.mp h with rfl | h; · decide
  rcases List.mem_cons.mp h with rfl | h; · decide
  rcases List.mem_cons.mp h with rfl | h; · decide
  cases h

private theorem lt6_of_mem_range6 {x : Nat} (hx : x ∈ range6) : x < 6 := by
  rcases List.mem_cons.mp hx with rfl | h; · decide
  rcases List.mem_cons.mp h with rfl | h; · decide
  rcases List.mem_cons.mp h with rfl | h; · decide
  rcases List.mem_cons.mp h with rfl | h; · decide
  rcases List.mem_cons.mp h with rfl | h; · decide
  rcases List.mem_cons.mp h with rfl | h; · decide
  cases h

private theorem scharnaglIdxBlock_nodup (kn q : Nat) : (scharnaglIdxBlock kn q).Nodup := by
  unfold scharnaglIdxBlock
  apply nodup_flatMap_of_disj (by decide : range4.Nodup)
  · intro b2 _
    apply map_nodup_of_left_inv (fun b1 => ((kn * 6 + q) * 4 + b2) * 4 + b1) (fun x => x % 4)
      (by decide : range4.Nodup)
    intro b1 hb1
    rw [Nat.mul_add_mod_self_right, Nat.mod_eq_of_lt (lt4_of_mem_range4 hb1)]
  · intro b2 b2' hb2 hb2' hne y hy hy'
    rcases List.mem_map.mp hy with ⟨b1, hb1, rfl⟩
    rcases List.mem_map.mp hy' with ⟨b1', hb1', hEq⟩
    have h1 := (mul_add_inj (lt4_of_mem_range4 hb1') (lt4_of_mem_range4 hb1) hEq).1
    have h2 := (mul_add_inj (lt4_of_mem_range4 hb2') (lt4_of_mem_range4 hb2) h1).2
    exact hne h2.symm

private theorem mem_scharnaglIdxBlock_spec {kn q y : Nat} (hy : y ∈ scharnaglIdxBlock kn q) :
    ∃ r : Nat, r < 16 ∧ y = (kn * 6 + q) * 16 + r := by
  unfold scharnaglIdxBlock at hy
  rcases List.mem_flatMap.mp hy with ⟨b2, hb2, hm⟩
  rcases List.mem_map.mp hm with ⟨b1, hb1, rfl⟩
  have hlt2 := lt4_of_mem_range4 hb2
  have hlt1 := lt4_of_mem_range4 hb1
  have hrem : b2 * 4 + b1 < 16 := by
    have h1 : b2 ≤ 3 := Nat.le_of_lt_succ hlt2
    have h2 : b2 * 4 ≤ 12 := Nat.mul_le_mul_right 4 h1
    exact Nat.lt_of_le_of_lt (Nat.add_le_add_right h2 b1) (Nat.add_lt_add_left hlt1 12)
  refine ⟨b2 * 4 + b1, hrem, ?_⟩
  rw [Nat.add_mul, Nat.mul_assoc, Nat.add_assoc]

private theorem flatten_map_eq_flatMap {α β : Type} (l : List α) (f : α → List β) :
    (l.map f).flatten = l.flatMap f := by
  induction l with
  | nil => rfl
  | cons a t ih =>
    change f a ++ (t.map f).flatten = f a ++ t.flatMap f
    rw [ih]

private theorem flatten_flatMap_eq {α β : Type} (l : List α) (f : α → List (List β)) :
    (l.flatMap f).flatten = l.flatMap (fun a => (f a).flatten) := by
  induction l with
  | nil => rfl
  | cons a t ih =>
    rw [List.flatMap_cons, List.flatMap_cons, List.flatten_append, ih]

private theorem allScharnaglIdxs_nodup : allScharnaglIdxs.Nodup := by
  unfold allScharnaglIdxs scharnaglIdxBlocks
  rw [flatten_flatMap_eq]
  apply nodup_flatMap_of_disj (by decide : range10.Nodup)
  · intro kn _
    rw [flatten_map_eq_flatMap]
    apply nodup_flatMap_of_disj (by decide : range6.Nodup)
    · intro q _; exact scharnaglIdxBlock_nodup kn q
    · intro q q' _ _ hne y hy hy'
      rcases mem_scharnaglIdxBlock_spec hy with ⟨r, hr, h1⟩
      rcases mem_scharnaglIdxBlock_spec hy' with ⟨r', hr', h2⟩
      have hEq : (kn * 6 + q) * 16 + r = (kn * 6 + q') * 16 + r' := h1.symm.trans h2
      have hq := Nat.add_left_cancel (mul_add_inj hr hr' hEq).1
      exact hne hq
  · intro kn kn' _ _ hne y hy hy'
    rw [flatten_map_eq_flatMap] at hy hy'
    rcases List.mem_flatMap.mp hy with ⟨q, hq, hyq⟩
    rcases List.mem_flatMap.mp hy' with ⟨q', hq', hyq'⟩
    rcases mem_scharnaglIdxBlock_spec hyq with ⟨r, hr, h1⟩
    rcases mem_scharnaglIdxBlock_spec hyq' with ⟨r', hr', h2⟩
    have hEq : (kn * 6 + q) * 16 + r = (kn' * 6 + q') * 16 + r' := h1.symm.trans h2
    have hmid := (mul_add_inj hr hr' hEq).1
    have hkn := (mul_add_inj (lt6_of_mem_range6 hq) (lt6_of_mem_range6 hq') hmid).1
    exact hne hkn

theorem allChess960_nodup : allChess960.Nodup := by
  unfold allChess960
  apply map_nodup_of_left_inv scharnagl scharnaglIndex allScharnaglIdxs_nodup
  intro i hi
  exact Nat.eq_of_beq_eq_true (all_of_blocks scharnagl_left_inv_blocks i hi)

private theorem allChess960_all_valid_blocks :
    scharnaglIdxBlocks.all (fun blk => blk.all (fun i => isValidChess960 (scharnagl i))) = true := by
  decide

theorem allChess960_all_valid (A : BackRank) (hA : A ∈ allChess960) :
    isValidChess960 A = true := by
  rcases List.mem_map.mp hA with ⟨i, hi, rfl⟩
  exact all_of_blocks allChess960_all_valid_blocks i hi

/-! ### Exact Class-S Predicate (`108 / 960`) and Explicit 13-Ply Parity-Flip Witness -/

def isQNNTriple (a b c : PieceKind) : Bool :=
  (a == .queen && b == .knight && c == .knight) ||
  (a == .knight && b == .queen && c == .knight) ||
  (a == .knight && b == .knight && c == .queen)

/-- Class-S predicate: `QNN`, `NQN`, or `NNQ` appears contiguously on rank 1/8 (`|C_Q(A)| = 3`). -/
def isClassS (A : BackRank) : Bool :=
  isQNNTriple A.f0 A.f1 A.f2 ||
  isQNNTriple A.f1 A.f2 A.f3 ||
  isQNNTriple A.f2 A.f3 A.f4 ||
  isQNNTriple A.f3 A.f4 A.f5 ||
  isQNNTriple A.f4 A.f5 A.f6 ||
  isQNNTriple A.f5 A.f6 A.f7

/-- Exact list of all `108` Class-S Chess960 starting arrays. -/
def classSBackRanks : List BackRank :=
  allChess960.filter isClassS

private theorem length_filter_map_flatten {α β : Type} (f : α → β) (p : β → Bool) :
    ∀ (ls : List (List α)),
      ((ls.flatten.map f).filter p).length =
        (ls.map (fun l => ((l.map f).filter p).length)).sum
  | [] => rfl
  | l :: ls => by
    change (((l ++ ls.flatten).map f).filter p).length =
      ((l.map f).filter p).length + (ls.map (fun l => ((l.map f).filter p).length)).sum
    rw [List.map_append, List.filter_append, List.length_append, length_filter_map_flatten f p ls]

private theorem classSBackRanks_block_sum :
    (scharnaglIdxBlocks.map (fun blk => ((blk.map scharnagl).filter isClassS).length)).sum = 108 := by
  decide

private theorem nonClassSBackRanks_block_sum :
    (scharnaglIdxBlocks.map (fun blk => ((blk.map scharnagl).filter (fun A => !isClassS A)).length)).sum = 852 := by
  decide

theorem classSBackRanks_length : classSBackRanks.length = 108 := by
  unfold classSBackRanks allChess960 allScharnaglIdxs
  rw [length_filter_map_flatten, classSBackRanks_block_sum]

theorem nonClassSBackRanks_length :
    (allChess960.filter (fun A => !isClassS A)).length = 852 := by
  unfold allChess960 allScharnaglIdxs
  rw [length_filter_map_flatten, nonClassSBackRanks_block_sum]

theorem standardBackRank_not_classS : isClassS standardBackRank = false := rfl

theorem mem_classSBackRanks_iff (A : BackRank) :
    A ∈ classSBackRanks ↔ A ∈ allChess960 ∧ isClassS A = true :=
  List.mem_filter

private def fileOfNatDefault (n : Nat) : File :=
  match File.ofNat? n with
  | some f => f
  | none => .fa

/-- Explicit 13-ply legal Chess960 move sequence transforming `s_0(A)` into `τ(s_0(A))`
    for EVERY Class-S starting array `A` (`|C_Q(A)| = 3`):
    - White's 7 moves: both knights jump to disjoint rank-3 squares, `Q` completes a
      3-cycle across `{q, n1, n2}` on rank 1, and both knights return home.
    - Black's 6 moves: interleaved rank-6 knight shuttles returning home.
    Preserves exact `cr = KQkq`, `ep = none`, `0` captures, `0` pawn moves, `0` checks. -/
def classSWitness13 (A : BackRank) : List Move :=
  let qf : File := match A.filesOf .queen with | [] => .fd | f :: _ => f
  let (n1, n2) : File × File :=
    match A.filesOf .knight with
    | [] => (.fb, .fg)
    | a :: rest =>
      match rest with
      | [] => (.fb, .fg)
      | b :: _ => (a, b)
  let (t1, t2) :=
    if n1 == .fa then (File.fb, fileOfNatDefault (n2.toNat + 1))
    else (fileOfNatDefault (n1.toNat - 1), fileOfNatDefault (n2.toNat - 1))
  let wn1 : Sq := ⟨n1, .r1⟩
  let wn2 : Sq := ⟨n2, .r1⟩
  let bn1 : Sq := ⟨n1, .r8⟩
  let bn2 : Sq := ⟨n2, .r8⟩
  let wt1 : Sq := ⟨t1, .r3⟩
  let wt2 : Sq := ⟨t2, .r3⟩
  let bt1 : Sq := ⟨t1, .r6⟩
  let bt2 : Sq := ⟨t2, .r6⟩
  let qsq : Sq := ⟨qf, .r1⟩
  [ mv wn1 wt1, mv bn1 bt1,
    mv wn2 wt2, mv bn2 bt2,
    mv qsq wn1, mv bt1 bn1,
    mv wn1 wn2, mv bn1 bt1,
    mv wn2 qsq, mv bt1 bn1,
    mv wt1 wn1, mv bt2 bn2,
    mv wt2 wn2 ]

private theorem stepNormal?_nonPawn_effEp_indep (cfg : CastleConfig) (s : ChessState)
    (src dst : Sq) (promo : Option PromoKind)
    (hnp : ∀ c, s.placement.get src ≠ some ⟨c, .pawn⟩) :
    stepNormal? cfg true s src dst promo = stepNormal? cfg false s src dst promo := by
  unfold stepNormal?
  dsimp only
  cases hg : s.placement.get src with
  | none => rfl
  | some pc =>
    dsimp only
    cases (pc.color != s.turn) with
    | true => rfl
    | false =>
      cases hk : pc.kind with
      | pawn =>
        exfalso
        exact hnp pc.color (by rw [hg, ← hk])
      | knight | bishop | rook | queen | king => rfl

/-- Replay non-pawn normal moves, checking rights, EP and absence of check.
    There is no separate capture test. The soundness lemma transfers replay
    to both EP modes. -/
def replayNonPawnQuiet? (cfg : CastleConfig) (cr : Rights) :
    ChessState → List Move → Option ChessState
  | s, [] => some s
  | s, m :: ms =>
    match m with
    | .normal src _ _ =>
      match s.placement.get src with
      | none => none
      | some pc =>
        match pc.kind with
        | .pawn => none
        | .knight | .bishop | .rook | .queen | .king =>
          match stepMove? cfg false s m with
          | none => none
          | some s' =>
            match s'.rights == cr && s'.ep == none && !inCheck s'.placement s'.turn with
            | false => none
            | true => replayNonPawnQuiet? cfg cr s' ms
    | .castleKingside | .castleQueenside => none

theorem replayNonPawnQuiet?_sound {cfg : CastleConfig} {cr : Rights} (effEp : Bool)
    {u v : ChessState} :
    ∀ {ms : List Move},
      replayNonPawnQuiet? cfg cr u ms = some v →
      replayQuietPreserving? cfg effEp cr u ms = some v
  | [], h => h
  | m :: ms, h => by
    unfold replayNonPawnQuiet? at h
    unfold replayQuietPreserving?
    cases m with
    | castleKingside => cases h
    | castleQueenside => cases h
    | normal src dst promo =>
      dsimp only at h
      cases hg : u.placement.get src with
      | none => rw [hg] at h; cases h
      | some pc =>
        rw [hg] at h; dsimp only at h
        cases hk : pc.kind with
        | pawn => rw [hk] at h; cases h
        | knight | bishop | rook | queen | king =>
          rw [hk] at h; dsimp only at h
          have hstepEq : stepMove? cfg effEp u (.normal src dst promo) =
                         stepMove? cfg false u (.normal src dst promo) := by
            cases effEp with
            | false => rfl
            | true =>
              apply stepNormal?_nonPawn_effEp_indep
              intro c hEq
              rw [hg] at hEq
              have hp : pc = ⟨c, .pawn⟩ := Option.some.inj hEq
              have hpk : pc.kind = .pawn := congrArg Piece.kind hp
              rw [hk] at hpk; cases hpk
          rw [hstepEq]
          cases hs : stepMove? cfg false u (.normal src dst promo) with
          | none => rw [hs] at h; cases h
          | some mid =>
            rw [hs] at h; dsimp only at h ⊢
            cases hok : (mid.rights == cr && mid.ep == none && !inCheck mid.placement mid.turn) with
            | false => rw [hok] at h; cases h
            | true =>
              rw [hok] at h
              exact replayNonPawnQuiet?_sound effEp h

/-- Single-array 13-ply Class-S kernel verification predicate. -/
def checkClassS13 (A : BackRank) : Bool :=
  if isClassS A then
    ((classSWitness13 A).length == 13) &&
    (replayNonPawnQuiet? A.castleConfig Rights.all A.startState (classSWitness13 A) ==
      some (mirrorState A.startState))
  else true

/-- Verify all Class-S arrays in one knight-pair slice `kn ∈ {0..9}` (at most 18 Class-S arrays per slice). -/
def checkClassSKnSlice (kn : Nat) : Bool :=
  range6.all (fun q => (scharnaglIdxBlock kn q).all (fun i => checkClassS13 (scharnagl i)))

private theorem checkClassSKnSlice_0 : checkClassSKnSlice 0 = true := by decide
private theorem checkClassSKnSlice_1 : checkClassSKnSlice 1 = true := by decide
private theorem checkClassSKnSlice_2 : checkClassSKnSlice 2 = true := by decide
private theorem checkClassSKnSlice_3 : checkClassSKnSlice 3 = true := by decide
private theorem checkClassSKnSlice_4 : checkClassSKnSlice 4 = true := by decide
private theorem checkClassSKnSlice_5 : checkClassSKnSlice 5 = true := by decide
private theorem checkClassSKnSlice_6 : checkClassSKnSlice 6 = true := by decide
private theorem checkClassSKnSlice_7 : checkClassSKnSlice 7 = true := by decide
private theorem checkClassSKnSlice_8 : checkClassSKnSlice 8 = true := by decide
private theorem checkClassSKnSlice_9 : checkClassSKnSlice 9 = true := by decide

/-- Kernel-verified check over ALL `108` Class-S Chess960 arrays (`by decide`, ZERO `native_decide`,
    factored across the `10` Scharnagl knight-pair slices for zero `maxRecDepth` overhead!). -/
theorem all_108_classS_13ply_kernel_check (A : BackRank) (hA : A ∈ allChess960) :
    checkClassS13 A = true := by
  rcases List.mem_map.mp hA with ⟨i, hi, rfl⟩
  rcases mem_flatten_elim hi with ⟨blk, hblk, hib⟩
  unfold scharnaglIdxBlocks at hblk
  rcases List.mem_flatMap.mp hblk with ⟨kn, hkn, hqmem⟩
  rcases List.mem_map.mp hqmem with ⟨q, hq, rfl⟩
  have hslice : checkClassSKnSlice kn = true := by
    rcases List.mem_cons.mp hkn with rfl | h; · exact checkClassSKnSlice_0
    rcases List.mem_cons.mp h with rfl | h; · exact checkClassSKnSlice_1
    rcases List.mem_cons.mp h with rfl | h; · exact checkClassSKnSlice_2
    rcases List.mem_cons.mp h with rfl | h; · exact checkClassSKnSlice_3
    rcases List.mem_cons.mp h with rfl | h; · exact checkClassSKnSlice_4
    rcases List.mem_cons.mp h with rfl | h; · exact checkClassSKnSlice_5
    rcases List.mem_cons.mp h with rfl | h; · exact checkClassSKnSlice_6
    rcases List.mem_cons.mp h with rfl | h; · exact checkClassSKnSlice_7
    rcases List.mem_cons.mp h with rfl | h; · exact checkClassSKnSlice_8
    rcases List.mem_cons.mp h with rfl | h; · exact checkClassSKnSlice_9
    cases h
  exact all_eq_true_elim (all_eq_true_elim hslice q hq) i hib

/-- For every Class-S array `A`, `classSWitness13 A` is a valid 13-ply legal Chess960 walk
    transforming `s_0(A) ~> τ(s_0(A))` while preserving `cr = KQkq`, `ep = none`, and
    zero checks on every ply, under BOTH `V_leg` (`effEp = true`) and `V_FEN` (`effEp = false`). -/
theorem classS_reach_tau_s0_13ply (A : BackRank) (hS : A ∈ classSBackRanks) (effEp : Bool) :
    (classSWitness13 A).length = 13 ∧
    replayQuietPreserving? A.castleConfig effEp Rights.all A.startState (classSWitness13 A) =
      some (mirrorState A.startState) ∧
    (chess960Graph A effEp).Reach (chess960Graph A effEp).s0
      ((chess960Graph A effEp).tau (chess960Graph A effEp).s0) := by
  have ⟨hA, hCS⟩ := (mem_classSBackRanks_iff A).mp hS
  have hcheck := all_108_classS_13ply_kernel_check A hA
  unfold checkClassS13 at hcheck
  rw [hCS] at hcheck
  simp only [↓reduceIte] at hcheck
  have ⟨hlen, hrep⟩ := Bool.and_eq_true .. |>.mp hcheck
  have hq : replayQuietPreserving? A.castleConfig effEp Rights.all A.startState (classSWitness13 A) =
      some (mirrorState A.startState) :=
    replayNonPawnQuiet?_sound effEp (beq_iff_eq.mp hrep)
  exact ⟨Nat.eq_of_beq_eq_true hlen, hq,
         replayMoves?_sound (replayQuietPreserving?_imp_replayMoves? hq)⟩

/-- **FLAGSHIP CONCRETE 8×8 THEOREM (`classS_chess960_zero_vampires_and_even_parity`):**
    For EVERY ONE of the `108` Class-S Chess960 starting arrays `A` (`classSBackRanks.length = 108`),
    in the concrete 8×8 FIDE Chess960 legal move graph (`chess960Graph A effEp`, under BOTH
    FIDE Art. 9.2.2 effective EP `effEp = true` AND 4-field FEN `effEp = false`):
      1. `τ(s_0(A))` is legally reachable from `s_0(A)` in `13` plies (`KQkq`, `ep = none`, `0` checks),
      2. ZERO vampires exist anywhere in the game (`∀ v, ¬ Vampire G v`),
      3. Total reachable legal-position count is STRICTLY EVEN (`% 2 = 0`),
      4. Every `τ`-invariant layer (piece count, pawn count, checkmates, castling-right count, ...)
         has STRICTLY EVEN reachable count,
      5. Reachable White checkmates EQUAL reachable Black checkmates (`W_{960}(A) = B_{960}(A)`). -/
theorem classS_chess960_zero_vampires_and_even_parity
    (A : BackRank) (hS : A ∈ classSBackRanks) (effEp : Bool) :
    let G := chess960Graph A effEp
    G.Reach G.s0 (G.tau G.s0) ∧
    (∀ v, ¬ Vampire G v) ∧
    cardP finiteTypeChessState (G.Reach G.s0) % 2 = 0 ∧
    (∀ (L : Type) [DecidableEq L] (layer : ChessState → L),
      (∀ v, layer (G.tau v) = layer v) →
      ∀ ℓ : L, cardP finiteTypeChessState (fun v => G.Reach G.s0 v ∧ layer v = ℓ) % 2 = 0) ∧
    cardP finiteTypeChessState (fun v => G.isMateW v ∧ G.Reach G.s0 v) =
      cardP finiteTypeChessState (fun v => G.isMateB v ∧ G.Reach G.s0 v) := by
  intro G
  have ⟨_, _, hReachTau⟩ := classS_reach_tau_s0_13ply A hS effEp
  have hBridge := bridge_reach_tau_s0_to_zero_vampires_and_even_parity A effEp hReachTau
  exact ⟨hReachTau, hBridge.1, hBridge.2.1, hBridge.2.2.1, hBridge.2.2.2⟩

/-- Unified headline summary over the `960` FIDE Chess960 Scharnagl back-rank arrays:
    `960` distinct valid arrays, `108` Class-S (`852` non-Class-S including `#518`),
    and every Class-S array has zero vampires, strictly even total reachable positions,
    and exact checkmate symmetry `W = B`. -/
theorem all_108_classS_chess960_even_parity (effEp : Bool) :
    allChess960.length = 960 ∧
    allChess960.Nodup ∧
    classSBackRanks.length = 108 ∧
    (allChess960.filter (fun A => !isClassS A)).length = 852 ∧
    scharnagl 518 = standardBackRank ∧
    isClassS standardBackRank = false ∧
    (∀ A, A ∈ allChess960 → isClassS A = true →
      let G := chess960Graph A effEp
      G.Reach G.s0 (G.tau G.s0) ∧
      (∀ v, ¬ Vampire G v) ∧
      cardP finiteTypeChessState (G.Reach G.s0) % 2 = 0 ∧
      cardP finiteTypeChessState (fun v => G.isMateW v ∧ G.Reach G.s0 v) =
        cardP finiteTypeChessState (fun v => G.isMateB v ∧ G.Reach G.s0 v)) := by
  refine ⟨allChess960_length, allChess960_nodup, classSBackRanks_length,
          nonClassSBackRanks_length, scharnagl_518_eq_standard, standardBackRank_not_classS, ?_⟩
  intro A hA hS
  have hMem : A ∈ classSBackRanks := (mem_classSBackRanks_iff A).mpr ⟨hA, hS⟩
  have hMain := classS_chess960_zero_vampires_and_even_parity A hMem effEp
  exact ⟨hMain.1, hMain.2.1, hMain.2.2.1, hMain.2.2.2.2⟩

end Chess960Parity
end Checkmate
