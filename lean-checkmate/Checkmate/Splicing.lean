/-
  Checkmate/Splicing.lean

  Formalization of the abstract legal-game transition system, move-graph prefix
  replacement, full ordinary FIDE rules (75-move quiet clock with mate
  precedence on ply 150, 5-fold repetition ban, dead-position exclusion),
  single-cycle and global loop erasure, clock-and-repetition-aware splicing,
  the `1.f3` clock corollary (135/136 plies), and castling-rights exact transfer
  and downward closure.

  Exact correspondence:
  - guide/01-Goal.md (lines 9-11, 30-35)
  - guide/04-Open.md (section 2, lines 9-14)
  - proofs/F3.md (lines 41-48)
  - proofs/Mirror-Proof.md (lines 27-47)
  - proofs/Knight-Defense.md (lines 70-79)
-/

import Checkmate.Symmetry

namespace Checkmate

/-- Four-bit castling rights mask (White/Black Kingside/Queenside). -/
structure Rights where
  wk : Bool
  wq : Bool
  bk : Bool
  bq : Bool
  deriving DecidableEq, Repr, BEq

namespace Rights

def empty : Rights := ⟨false, false, false, false⟩
def all   : Rights := ⟨true, true, true, true⟩

def union (a b : Rights) : Rights :=
  ⟨a.wk || b.wk, a.wq || b.wq, a.bk || b.bk, a.bq || b.bq⟩

def inter (a b : Rights) : Rights :=
  ⟨a.wk && b.wk, a.wq && b.wq, a.bk && b.bk, a.bq && b.bq⟩

def diff (a b : Rights) : Rights :=
  ⟨a.wk && !b.wk, a.wq && !b.wq, a.bk && !b.bk, a.bq && !b.bq⟩

/-- Mirror involution on castling rights (swaps White and Black wings). -/
def mirror (r : Rights) : Rights :=
  ⟨r.bk, r.bq, r.wk, r.wq⟩

/-- Subset inclusion on castling rights. -/
def sub (a b : Rights) : Prop :=
  (a.wk = true → b.wk = true) ∧
  (a.wq = true → b.wq = true) ∧
  (a.bk = true → b.bk = true) ∧
  (a.bq = true → b.bq = true)

instance : LE Rights := ⟨sub⟩

instance (a b : Rights) : Decidable (a ≤ b) := by
  change Decidable (sub a b)
  unfold sub
  infer_instance

private theorem bool_eq_of_iff {a b : Bool} (h1 : a = true → b = true) (h2 : b = true → a = true) :
    a = b := by
  cases a <;> cases b <;> simp_all

private theorem bool_and_or_right (a b c : Bool) : ((a || b) && c) = ((a && c) || (b && c)) := by
  cases a <;> cases b <;> cases c <;> rfl

private theorem bool_diff_and_right (a b c : Bool) : ((a && !b) && c) = ((a && c) && !b) := by
  cases a <;> cases b <;> cases c <;> rfl

private theorem bool_diff_diff {a b : Bool} (h : b = true → a = true) : (a && !(a && !b)) = b := by
  cases a <;> cases b <;> simp_all

private theorem bool_sub_diff {u a d : Bool}
    (hu : u = true → a = true) (hd : (u && d) = false) :
    u = true → (a && !d) = true := by
  cases u <;> cases a <;> cases d <;> simp_all

@[simp] theorem mirror_mirror (r : Rights) : r.mirror.mirror = r := by
  cases r; rfl

theorem sub_refl (a : Rights) : a ≤ a :=
  ⟨id, id, id, id⟩

theorem sub_trans {a b c : Rights} (h1 : a ≤ b) (h2 : b ≤ c) : a ≤ c :=
  ⟨fun h => h2.1 (h1.1 h), fun h => h2.2.1 (h1.2.1 h),
   fun h => h2.2.2.1 (h1.2.2.1 h), fun h => h2.2.2.2 (h1.2.2.2 h)⟩

theorem sub_antisymm {a b : Rights} (h1 : a ≤ b) (h2 : b ≤ a) : a = b := by
  cases a; cases b
  simp only [Rights.mk.injEq]
  exact ⟨bool_eq_of_iff h1.1 h2.1, bool_eq_of_iff h1.2.1 h2.2.1,
         bool_eq_of_iff h1.2.2.1 h2.2.2.1, bool_eq_of_iff h1.2.2.2 h2.2.2.2⟩

theorem empty_sub (a : Rights) : empty ≤ a := by
  cases a; simp [LE.le, sub, empty]

theorem sub_all (a : Rights) : a ≤ all := by
  cases a; simp [LE.le, sub, all]

@[simp] theorem union_empty_left (a : Rights) : union empty a = a := by
  cases a; rfl

@[simp] theorem union_empty_right (a : Rights) : union a empty = a := by
  cases a; simp [union, empty]

@[simp] theorem inter_all_left (a : Rights) : inter all a = a := by
  cases a; rfl

@[simp] theorem inter_all_right (a : Rights) : inter a all = a := by
  cases a; simp [inter, all]

@[simp] theorem inter_empty_left (a : Rights) : inter empty a = empty := by
  cases a; rfl

@[simp] theorem inter_empty_right (a : Rights) : inter a empty = empty := by
  cases a; simp [inter, empty]

theorem inter_assoc (a b c : Rights) : inter (inter a b) c = inter a (inter b c) := by
  cases a; cases b; cases c; simp [inter, Bool.and_assoc]

theorem union_assoc (a b c : Rights) : union (union a b) c = union a (union b c) := by
  cases a; cases b; cases c; simp [union, Bool.or_assoc]

theorem inter_sub_left (a b : Rights) : inter a b ≤ a := by
  cases a; cases b
  exact ⟨fun h => (Bool.and_eq_true ..).mp h |>.1,
         fun h => (Bool.and_eq_true ..).mp h |>.1,
         fun h => (Bool.and_eq_true ..).mp h |>.1,
         fun h => (Bool.and_eq_true ..).mp h |>.1⟩

theorem inter_sub_right (a b : Rights) : inter a b ≤ b := by
  cases a; cases b
  exact ⟨fun h => (Bool.and_eq_true ..).mp h |>.2,
         fun h => (Bool.and_eq_true ..).mp h |>.2,
         fun h => (Bool.and_eq_true ..).mp h |>.2,
         fun h => (Bool.and_eq_true ..).mp h |>.2⟩

theorem diff_sub_left (a b : Rights) : diff a b ≤ a := by
  cases a; cases b
  exact ⟨fun h => (Bool.and_eq_true ..).mp h |>.1,
         fun h => (Bool.and_eq_true ..).mp h |>.1,
         fun h => (Bool.and_eq_true ..).mp h |>.1,
         fun h => (Bool.and_eq_true ..).mp h |>.1⟩

theorem sub_inter {a b c : Rights} (h1 : a ≤ b) (h2 : a ≤ c) : a ≤ inter b c :=
  ⟨fun h => (Bool.and_eq_true ..).mpr ⟨h1.1 h, h2.1 h⟩,
   fun h => (Bool.and_eq_true ..).mpr ⟨h1.2.1 h, h2.2.1 h⟩,
   fun h => (Bool.and_eq_true ..).mpr ⟨h1.2.2.1 h, h2.2.2.1 h⟩,
   fun h => (Bool.and_eq_true ..).mpr ⟨h1.2.2.2 h, h2.2.2.2 h⟩⟩

theorem sub_union_left (a b : Rights) : a ≤ union a b :=
  ⟨fun h => (Bool.or_eq_true ..).mpr (Or.inl h),
   fun h => (Bool.or_eq_true ..).mpr (Or.inl h),
   fun h => (Bool.or_eq_true ..).mpr (Or.inl h),
   fun h => (Bool.or_eq_true ..).mpr (Or.inl h)⟩

theorem sub_union_right (a b : Rights) : b ≤ union a b :=
  ⟨fun h => (Bool.or_eq_true ..).mpr (Or.inr h),
   fun h => (Bool.or_eq_true ..).mpr (Or.inr h),
   fun h => (Bool.or_eq_true ..).mpr (Or.inr h),
   fun h => (Bool.or_eq_true ..).mpr (Or.inr h)⟩

theorem union_sub {a b c : Rights} (h1 : a ≤ c) (h2 : b ≤ c) : union a b ≤ c :=
  ⟨fun h => ((Bool.or_eq_true ..).mp h).elim h1.1 h2.1,
   fun h => ((Bool.or_eq_true ..).mp h).elim h1.2.1 h2.2.1,
   fun h => ((Bool.or_eq_true ..).mp h).elim h1.2.2.1 h2.2.2.1,
   fun h => ((Bool.or_eq_true ..).mp h).elim h1.2.2.2 h2.2.2.2⟩

theorem inter_mono {a b c d : Rights} (h1 : a ≤ b) (h2 : c ≤ d) : inter a c ≤ inter b d :=
  sub_inter (sub_trans (inter_sub_left a c) h1) (sub_trans (inter_sub_right a c) h2)

theorem inter_eq_left_of_sub {a b : Rights} (h : a ≤ b) : inter a b = a :=
  sub_antisymm (inter_sub_left a b) (sub_inter (sub_refl a) h)

theorem inter_union_distrib_right (a b c : Rights) :
    inter (union a b) c = union (inter a c) (inter b c) := by
  cases a; cases b; cases c
  simp only [inter, union, Rights.mk.injEq]
  exact ⟨bool_and_or_right .., bool_and_or_right .., bool_and_or_right .., bool_and_or_right ..⟩

theorem inter_comm (a b : Rights) : inter a b = inter b a := by
  cases a; cases b; simp [inter, Bool.and_comm]

theorem diff_inter_right (a b c : Rights) :
    inter (diff a b) c = diff (inter a c) b := by
  cases a; cases b; cases c
  simp only [inter, diff, Rights.mk.injEq]
  exact ⟨bool_diff_and_right .., bool_diff_and_right .., bool_diff_and_right .., bool_diff_and_right ..⟩

theorem diff_diff_eq_of_sub {a b : Rights} (h : b ≤ a) : diff a (diff a b) = b := by
  cases a; cases b
  simp only [diff, Rights.mk.injEq]
  exact ⟨bool_diff_diff h.1, bool_diff_diff h.2.1, bool_diff_diff h.2.2.1, bool_diff_diff h.2.2.2⟩

theorem sub_diff_of_disjoint {u a d : Rights}
    (hu : u ≤ a) (hdisj : inter u d = empty) : u ≤ diff a d := by
  cases u; cases a; cases d
  simp only [inter, empty, Rights.mk.injEq] at hdisj
  exact ⟨bool_sub_diff hu.1 hdisj.1, bool_sub_diff hu.2.1 hdisj.2.1,
         bool_sub_diff hu.2.2.1 hdisj.2.2.1, bool_sub_diff hu.2.2.2 hdisj.2.2.2⟩

theorem mirror_sub_iff (a b : Rights) : a.mirror ≤ b.mirror ↔ a ≤ b := by
  cases a; cases b
  constructor
  · intro ⟨h1, h2, h3, h4⟩; exact ⟨h3, h4, h1, h2⟩
  · intro ⟨h1, h2, h3, h4⟩; exact ⟨h3, h4, h1, h2⟩

end Rights

/-- Full FIDE chess position key: placement, side to move, castling rights,
    and effective legal en passant options. -/
structure FullState (Placement EP : Type) where
  placement : Placement
  turn : Color
  rights : Rights
  ep : Option EP
  deriving DecidableEq, Repr

/-- Helper to mirror a `FullState`. -/
def FullState.mirror {Placement EP : Type}
    (mp : Placement → Placement) (me : EP → EP)
    (s : FullState Placement EP) : FullState Placement EP where
  placement := mp s.placement
  turn := s.turn.flip
  rights := s.rights.mirror
  ep := s.ep.map me

/-- Abstract chess transition system capturing exact FIDE symmetry,
    castling-rights dynamics, en passant compatibility, checkmate transfer,
    and irreversibility of captures and pawn moves. -/
structure ChessRules where
  Placement : Type
  EP : Type
  Move : Type
  [decPlacement : DecidableEq Placement]
  [decEP : DecidableEq EP]
  [decMove : DecidableEq Move]
  startWhite : FullState Placement EP
  startWhite_turn : startWhite.turn = Color.white
  mirrorPlacement : Placement → Placement
  mirrorEP : EP → EP
  mirrorMove : Move → Move
  mirrorPlacement_invol : ∀ p, mirrorPlacement (mirrorPlacement p) = p
  mirrorEP_invol : ∀ e, mirrorEP (mirrorEP e) = e
  mirrorMove_invol : ∀ m, mirrorMove (mirrorMove m) = m
  LegalStep : FullState Placement EP → Move → FullState Placement EP → Prop
  isReset : Move → Bool       -- true iff pawn move or capture
  isEpCapture : Move → Bool   -- true iff move exercises an en passant capture
  usedRights : Move → Rights  -- castling right exercised by move (empty for non-castles)
  keepMask : Move → Rights    -- castling rights surviving after move
  isMate : FullState Placement EP → Prop
  progress : FullState Placement EP → Nat
  -- Symmetry under mirror involution `J`
  mirror_step : ∀ {s m s'}, LegalStep s m s' →
    LegalStep (s.mirror mirrorPlacement mirrorEP) (mirrorMove m)
              (s'.mirror mirrorPlacement mirrorEP)
  mirror_isReset : ∀ m, isReset (mirrorMove m) = isReset m
  mirror_isMate : ∀ s, isMate (s.mirror mirrorPlacement mirrorEP) ↔ isMate s
  -- Castling-rights transition law
  step_rights : ∀ {s m s'}, LegalStep s m s' →
    usedRights m ≤ s.rights ∧ s'.rights = Rights.inter s.rights (keepMask m)
  used_cleared : ∀ m, Rights.inter (usedRights m) (keepMask m) = Rights.empty
  -- Legal-step transfer across states with matching placement/turn,
  -- sufficient castling rights, and compatible immediate en passant option
  step_transfer : ∀ {s s' t m},
    LegalStep s m s' →
    t.placement = s.placement →
    t.turn = s.turn →
    usedRights m ≤ t.rights →
    (isEpCapture m = true → t.ep = s.ep) →
    LegalStep t m { s' with rights := Rights.inter t.rights (keepMask m) }
  -- Checkmate laws: no legal move from checkmate; castling rights cannot defend checkmate
  legal_step_not_mate : ∀ {s m s'}, LegalStep s m s' → ¬ isMate s
  mate_transfer : ∀ {s t},
    isMate s →
    t.placement = s.placement →
    t.turn = s.turn →
    t.ep = s.ep →
    isMate t
  -- Irreversibility of captures and pawn moves (used to prove cycles are reset-free)
  progress_nondec : ∀ {s m s'}, LegalStep s m s' → progress s ≤ progress s'
  progress_reset_lt : ∀ {s m s'}, LegalStep s m s' → isReset m = true → progress s < progress s'

attribute [instance] ChessRules.decPlacement ChessRules.decEP ChessRules.decMove

namespace ChessRules

variable (R : ChessRules)

abbrev State := FullState R.Placement R.EP

/-- Mirror involution `J` on full states. -/
abbrev mirrorState (s : R.State) : R.State :=
  s.mirror R.mirrorPlacement R.mirrorEP

@[simp] theorem mirrorState_invol (s : R.State) : R.mirrorState (R.mirrorState s) = s := by
  cases s with
  | mk p t r ep =>
    unfold mirrorState FullState.mirror
    simp only [R.mirrorPlacement_invol, Color.flip_flip, Rights.mirror_mirror]
    cases ep with
    | none => rfl
    | some e => simp [R.mirrorEP_invol]

theorem mirrorState_inj {s₁ s₂ : R.State} (h : R.mirrorState s₁ = R.mirrorState s₂) : s₁ = s₂ := by
  have := congrArg R.mirrorState h
  simpa using this

/-- Hypothetical Black-first starting state (`J` applied to standard White-first start). -/
def startBlack : R.State := R.mirrorState R.startWhite

theorem startBlack_turn : R.startBlack.turn = Color.black := by
  unfold startBlack mirrorState FullState.mirror
  simp [R.startWhite_turn]

/-- Starting state for either starter (`white` = ordinary chess, `black` = hypothetical Black-first). -/
def startFor : Color → R.State
  | Color.white => R.startWhite
  | Color.black => R.startBlack

@[simp] theorem startFor_white : R.startFor Color.white = R.startWhite := rfl
@[simp] theorem startFor_black : R.startFor Color.black = R.startBlack := rfl

@[simp] theorem mirrorState_startFor (c : Color) :
    R.mirrorState (R.startFor c) = R.startFor c.flip := by
  cases c with
  | white => rfl
  | black => exact R.mirrorState_invol R.startWhite

/-- Quiet-clock update on a single move (`0` on pawn move or capture, `c + 1` otherwise). -/
def stepClock (m : R.Move) (c : Nat) : Nat :=
  if R.isReset m then 0 else c + 1

theorem stepClock_mono {m : R.Move} {c₁ c₂ : Nat} (h : c₁ ≤ c₂) :
    R.stepClock m c₁ ≤ R.stepClock m c₂ := by
  unfold stepClock
  cases R.isReset m <;> simp <;> omega

@[simp] theorem stepClock_mirror (m : R.Move) (c : Nat) :
    R.stepClock (R.mirrorMove m) c = R.stepClock m c := by
  unfold stepClock
  rw [R.mirror_isReset]

/-- A concrete legal move sequence (walk) from state `s₁` to state `s₂`. -/
inductive Walk : R.State → R.State → Type where
  | nil (s : R.State) : Walk s s
  | cons {s s₁ s₂ : R.State} (m : R.Move) (h : R.LegalStep s m s₁) (rest : Walk s₁ s₂) :
      Walk s s₂

namespace Walk

variable {R}

/-- Endpoint transport helpers avoiding dependent elimination headaches. -/
def castStart {s₁ s₁' s₂ : R.State} (h : s₁ = s₁') (w : R.Walk s₁ s₂) : R.Walk s₁' s₂ :=
  h ▸ w

def castEnd {s₁ s₂ s₂' : R.State} (h : s₂ = s₂') (w : R.Walk s₁ s₂) : R.Walk s₁ s₂' :=
  h ▸ w

/-- Number of half-moves (plies) in the walk. -/
def length {s₁ s₂ : R.State} : R.Walk s₁ s₂ → Nat
  | nil _ => 0
  | cons _ _ rest => rest.length + 1

/-- List of moves played along the walk. -/
def moves {s₁ s₂ : R.State} : R.Walk s₁ s₂ → List R.Move
  | nil _ => []
  | cons m _ rest => m :: rest.moves

/-- List of all visited full states along the walk (always nonempty: starts with `s₁`, ends with `s₂`). -/
def states {s₁ s₂ : R.State} : R.Walk s₁ s₂ → List R.State
  | nil s => [s]
  | cons (s := s) _ _ rest => s :: rest.states

/-- Exact number of occurrences of state `x` along the walk. -/
def repCount {s₁ s₂ : R.State} (w : R.Walk s₁ s₂) (x : R.State) : Nat :=
  w.states.count x

/-- Concatenation of two walks meeting at an intermediate state. -/
def append {s₁ s₂ s₃ : R.State} : R.Walk s₁ s₂ → R.Walk s₂ s₃ → R.Walk s₁ s₃
  | nil _, w₂ => w₂
  | cons m h rest, w₂ => cons m h (rest.append w₂)

/-- Mirror image of a walk under `J`. -/
def mirror {s₁ s₂ : R.State} : R.Walk s₁ s₂ → R.Walk (R.mirrorState s₁) (R.mirrorState s₂)
  | nil s => nil (R.mirrorState s)
  | cons m h rest => cons (R.mirrorMove m) (R.mirror_step h) rest.mirror

/-- Union of all castling rights exercised along the walk. -/
def usedRights {s₁ s₂ : R.State} : R.Walk s₁ s₂ → Rights
  | nil _ => Rights.empty
  | cons m _ rest => Rights.union (R.usedRights m) rest.usedRights

/-- Intersection of surviving castling-right masks along the walk. -/
def keepMask {s₁ s₂ : R.State} : R.Walk s₁ s₂ → Rights
  | nil _ => Rights.all
  | cons m _ rest => Rights.inter (R.keepMask m) rest.keepMask

/-- Quiet half-move clock at the endpoint of the walk starting from `c₀`. -/
def endClock {s₁ s₂ : R.State} : Nat → R.Walk s₁ s₂ → Nat
  | c₀, nil _ => c₀
  | c₀, cons m _ rest => rest.endClock (R.stepClock m c₀)

/-- Distance (in quiet plies before the reset move) to the first reset move in the walk,
    or `none` if every move in the walk is quiet. -/
def firstResetDist {s₁ s₂ : R.State} : R.Walk s₁ s₂ → Option Nat
  | nil _ => none
  | cons m _ rest =>
    if R.isReset m then some 0
    else match rest.firstResetDist with
      | none => none
      | some d => some (d + 1)

/-- Whether all moves in the walk are quiet (no pawn move or capture). -/
def allQuiet {s₁ s₂ : R.State} : R.Walk s₁ s₂ → Prop
  | nil _ => True
  | cons m _ rest => R.isReset m = false ∧ rest.allQuiet

/-- FIDE quiet-clock bound: every non-final state has clock `≤ maxNonFinal`,
    and the final state has clock `≤ maxFinal`.
    For FIDE 75-move rule with mate precedence on ply 150:
    - mating games use `ClockBound 149 150 0 w`
    - non-terminal prefixes use `ClockBound 149 149 0 p`. -/
def ClockBound (maxNonFinal maxFinal : Nat) : Nat → {s₁ s₂ : R.State} → R.Walk s₁ s₂ → Prop
  | c₀, _, _, nil _ => c₀ ≤ maxFinal
  | c₀, _, _, cons m _ rest => c₀ ≤ maxNonFinal ∧ ClockBound maxNonFinal maxFinal (R.stepClock m c₀) rest

/-- FIDE 5-fold repetition ban: every full state occurs strictly fewer than 5 times. -/
def FiveFoldOk {s₁ s₂ : R.State} (w : R.Walk s₁ s₂) : Prop :=
  ∀ x : R.State, w.repCount x < 5

@[simp] theorem castEnd_moves {s₁ s₂ s₂' : R.State} (h : s₂ = s₂') (w : R.Walk s₁ s₂) :
    (w.castEnd h).moves = w.moves := by cases h; rfl

@[simp] theorem castEnd_length {s₁ s₂ s₂' : R.State} (h : s₂ = s₂') (w : R.Walk s₁ s₂) :
    (w.castEnd h).length = w.length := by cases h; rfl

@[simp] theorem castEnd_firstResetDist {s₁ s₂ s₂' : R.State} (h : s₂ = s₂') (w : R.Walk s₁ s₂) :
    (w.castEnd h).firstResetDist = w.firstResetDist := by cases h; rfl

@[simp] theorem castEnd_endClock {s₁ s₂ s₂' : R.State} (h : s₂ = s₂') (c₀ : Nat) (w : R.Walk s₁ s₂) :
    (w.castEnd h).endClock c₀ = w.endClock c₀ := by cases h; rfl

@[simp] theorem castEnd_clockBound {M₁ M₂ c₀ : Nat} {s₁ s₂ s₂' : R.State}
    (h : s₂ = s₂') (w : R.Walk s₁ s₂) :
    ClockBound M₁ M₂ c₀ (w.castEnd h) ↔ ClockBound M₁ M₂ c₀ w := by cases h; exact Iff.rfl

@[simp] theorem castStart_clockBound {M₁ M₂ c₀ : Nat} {s₁ s₁' s₂ : R.State}
    (h : s₁ = s₁') (w : R.Walk s₁ s₂) :
    ClockBound M₁ M₂ c₀ (w.castStart h) ↔ ClockBound M₁ M₂ c₀ w := by cases h; exact Iff.rfl

@[simp] theorem castStart_fiveFoldOk {s₁ s₁' s₂ : R.State}
    (h : s₁ = s₁') (w : R.Walk s₁ s₂) :
    (w.castStart h).FiveFoldOk ↔ w.FiveFoldOk := by cases h; exact Iff.rfl

@[simp] theorem append_length {s₁ s₂ s₃ : R.State} (w₁ : R.Walk s₁ s₂) (w₂ : R.Walk s₂ s₃) :
    (w₁.append w₂).length = w₁.length + w₂.length := by
  induction w₁ with
  | nil _ => simp [append, length]
  | cons m h rest ih => simp [append, length, ih]; omega

@[simp] theorem append_endClock {s₁ s₂ s₃ : R.State} (c₀ : Nat)
    (w₁ : R.Walk s₁ s₂) (w₂ : R.Walk s₂ s₃) :
    (w₁.append w₂).endClock c₀ = w₂.endClock (w₁.endClock c₀) := by
  induction w₁ generalizing c₀ with
  | nil _ => rfl
  | cons m h rest ih => exact ih (R.stepClock m c₀) w₂

theorem states_head_mem {s₁ s₂ : R.State} (w : R.Walk s₁ s₂) : s₁ ∈ w.states := by
  cases w <;> simp [states]

theorem states_last_mem {s₁ s₂ : R.State} (w : R.Walk s₁ s₂) : s₂ ∈ w.states := by
  induction w with
  | nil _ => simp [states]
  | cons _ _ _ ih => exact List.mem_cons_of_mem _ ih

theorem states_append {s₁ s₂ s₃ : R.State} (w₁ : R.Walk s₁ s₂) (w₂ : R.Walk s₂ s₃) :
    (w₁.append w₂).states = w₁.states ++ w₂.states.tail := by
  induction w₁ with
  | nil s =>
    cases w₂ <;> rfl
  | cons m h rest ih =>
    simp [append, states, ih]

theorem states_mirror {s₁ s₂ : R.State} (w : R.Walk s₁ s₂) :
    w.mirror.states = w.states.map R.mirrorState := by
  induction w with
  | nil _ => rfl
  | cons m h rest ih =>
    simp only [mirror, states, List.map_cons]
    rw [ih]

theorem endClock_mono {s₁ s₂ : R.State} {c₁ c₂ : Nat} (h : c₁ ≤ c₂) (w : R.Walk s₁ s₂) :
    w.endClock c₁ ≤ w.endClock c₂ := by
  induction w generalizing c₁ c₂ with
  | nil _ => exact h
  | cons m _ rest ih => exact ih (R.stepClock_mono h)

theorem endClock_mirror {s₁ s₂ : R.State} (c₀ : Nat) (w : R.Walk s₁ s₂) :
    w.mirror.endClock c₀ = w.endClock c₀ := by
  induction w generalizing c₀ with
  | nil _ => rfl
  | cons m _ rest ih =>
    simp only [mirror, endClock, R.stepClock_mirror]
    exact ih (R.stepClock m c₀)

theorem clockBound_mono {M₁ M₂ : Nat} {s₁ s₂ : R.State} {c₁ c₂ : Nat}
    (hc : c₁ ≤ c₂) {w : R.Walk s₁ s₂} (hb : ClockBound M₁ M₂ c₂ w) :
    ClockBound M₁ M₂ c₁ w := by
  induction w generalizing c₁ c₂ with
  | nil _ => exact Nat.le_trans hc hb
  | cons m _ rest ih =>
    exact ⟨Nat.le_trans hc hb.1, ih (R.stepClock_mono hc) hb.2⟩

theorem clockBound_mirror {M₁ M₂ : Nat} {s₁ s₂ : R.State} {c₀ : Nat}
    {w : R.Walk s₁ s₂} (hb : ClockBound M₁ M₂ c₀ w) :
    ClockBound M₁ M₂ c₀ w.mirror := by
  induction w generalizing c₀ with
  | nil _ => exact hb
  | cons m _ rest ih =>
    refine ⟨hb.1, ?_⟩
    rw [R.stepClock_mirror]
    exact ih hb.2

theorem clockBound_append {M₁ M₂ : Nat} {s₁ s₂ s₃ : R.State} {c₀ : Nat}
    {w₁ : R.Walk s₁ s₂} {w₂ : R.Walk s₂ s₃}
    (h₁ : ClockBound M₁ M₁ c₀ w₁) (h₂ : ClockBound M₁ M₂ (w₁.endClock c₀) w₂) :
    ClockBound M₁ M₂ c₀ (w₁.append w₂) := by
  induction w₁ generalizing c₀ with
  | nil _ => exact h₂
  | cons m _ rest ih => exact ⟨h₁.1, ih h₁.2 h₂⟩

theorem clockBound_replace_tail {M₁ M₂ : Nat} {s₁ s₂ s₃ s₃' : R.State} {c₀ : Nat}
    {p : R.Walk s₁ s₂} {w : R.Walk s₂ s₃} {q : R.Walk s₂ s₃'}
    (horig : ClockBound M₁ M₂ c₀ (p.append w))
    (hq : ClockBound M₁ M₂ (p.endClock c₀) q) :
    ClockBound M₁ M₂ c₀ (p.append q) := by
  induction p generalizing c₀ with
  | nil _ => exact hq
  | cons m _ rest ih => exact ⟨horig.1, ih horig.2 hq⟩

theorem clockBound_split_right {M₁ M₂ : Nat} {s₁ s₂ s₃ : R.State} {c₀ : Nat}
    {w₁ : R.Walk s₁ s₂} {w₂ : R.Walk s₂ s₃}
    (h : ClockBound M₁ M₂ c₀ (w₁.append w₂)) :
    ClockBound M₁ M₂ (w₁.endClock c₀) w₂ := by
  induction w₁ generalizing c₀ with
  | nil _ => exact h
  | cons m _ rest ih => exact ih h.2

/-- Exact clock bound from a `firstResetDist = some d` certificate:
    if `c_new + d ≤ 149` and the suffix was originally FIDE-valid from `c_orig`,
    then it is FIDE-valid from `c_new` because clocks synchronize to `0` at the reset. -/
theorem clockBound_of_firstResetDist {s₁ s₂ : R.State} {c_orig c_new d : Nat}
    {w : R.Walk s₁ s₂}
    (horig : ClockBound 149 150 c_orig w)
    (hdist : w.firstResetDist = some d)
    (hbound : c_new + d ≤ 149) :
    ClockBound 149 150 c_new w := by
  induction w generalizing c_orig c_new d with
  | nil _ => simp [firstResetDist] at hdist
  | cons m _ rest ih =>
    unfold firstResetDist at hdist
    cases hres : R.isReset m with
    | true =>
      simp only [hres, ↓reduceIte, Option.some.injEq] at hdist
      refine ⟨by omega, ?_⟩
      unfold stepClock
      simp only [hres, ↓reduceIte]
      have htail := horig.2
      unfold stepClock at htail
      simp only [hres, ↓reduceIte] at htail
      exact htail
    | false =>
      simp only [hres, Bool.false_eq_true, ↓reduceIte] at hdist
      cases hfr : rest.firstResetDist with
      | none => simp [hfr] at hdist
      | some d' =>
        simp only [hfr, Option.some.injEq] at hdist
        refine ⟨by omega, ?_⟩
        unfold stepClock
        simp only [hres, Bool.false_eq_true, ↓reduceIte]
        exact ih horig.2 hfr (by omega)

/-- Exact clock bound when the entire suffix is quiet (`firstResetDist = none`):
    `c_new + w.length ≤ 150` suffices (allowing mate on quiet ply 150!). -/
theorem clockBound_of_allQuiet {s₁ s₂ : R.State} {c_new : Nat}
    {w : R.Walk s₁ s₂}
    (hnone : w.firstResetDist = none)
    (hbound : c_new + w.length ≤ 150) :
    ClockBound 149 150 c_new w := by
  induction w generalizing c_new with
  | nil _ =>
    simp only [length, Nat.add_zero] at hbound
    exact hbound
  | cons m _ rest ih =>
    unfold firstResetDist at hnone
    cases hres : R.isReset m with
    | true => simp [hres] at hnone
    | false =>
      simp only [hres, Bool.false_eq_true, ↓reduceIte] at hnone
      cases hfr : rest.firstResetDist with
      | some d' => simp [hfr] at hnone
      | none =>
        simp only [length] at hbound
        refine ⟨by omega, ?_⟩
        unfold stepClock
        simp only [hres, Bool.false_eq_true, ↓reduceIte]
        exact ih hfr (by omega)

/-- Mirroring preserves repetition counts identically (`mirrorState` is injective). -/
theorem repCount_mirror {s₁ s₂ : R.State} (w : R.Walk s₁ s₂) (x : R.State) :
    w.mirror.repCount (R.mirrorState x) = w.repCount x := by
  unfold repCount
  rw [states_mirror]
  generalize w.states = l
  induction l with
  | nil => rfl
  | cons a t ih =>
    simp only [List.map_cons, List.count_cons, ih]
    by_cases h : a = x
    · subst h; simp
    · have hne : R.mirrorState a ≠ R.mirrorState x := fun heq => h (R.mirrorState_inj heq)
      simp [beq_iff_eq, h, hne]

theorem fiveFoldOk_mirror {s₁ s₂ : R.State} {w : R.Walk s₁ s₂} (h : w.FiveFoldOk) :
    w.mirror.FiveFoldOk := by
  intro x
  have h1 := w.repCount_mirror (R.mirrorState x)
  rw [R.mirrorState_invol] at h1
  rw [h1]
  exact h (R.mirrorState x)

/-- Count of an element in a `Nodup` list is at most 1. -/
theorem count_le_one_of_nodup {α : Type} [DecidableEq α] {l : List α} (hnd : l.Nodup) (x : α) :
    l.count x ≤ 1 := by
  induction l with
  | nil => simp
  | cons a t ih =>
    have ⟨ha, ht⟩ := List.nodup_cons.mp hnd
    rw [List.count_cons]
    by_cases hax : a = x
    · subst hax
      have hzero : t.count a = 0 := List.count_eq_zero.mpr ha
      simp [hzero]
    · simp [beq_iff_eq, hax]
      exact ih ht

theorem fiveFoldOk_of_nodup {s₁ s₂ : R.State} {w : R.Walk s₁ s₂} (hnd : w.states.Nodup) :
    w.FiveFoldOk := by
  intro x
  unfold repCount
  have h1 := count_le_one_of_nodup hnd x
  omega

/-- Every checkmate terminal state occurs at most once (in fact, exactly once)
    along any legal walk ending at it, since every earlier state has a legal move out of it. -/
theorem mate_occurs_once {s₁ s₂ : R.State} (w : R.Walk s₁ s₂) (hEnd : R.isMate s₂) :
    w.repCount s₂ = 1 := by
  unfold repCount
  induction w with
  | nil s => simp [states]
  | cons m h rest ih =>
    rename_i s s₁ s₂'
    have hne : s ≠ s₂' := fun heq => R.legal_step_not_mate h (heq ▸ hEnd)
    simp only [states, List.count_cons]
    simp [beq_iff_eq, hne, ih hEnd]

/-!
### Irreversibility & Loop Erasure (`F3.md`, `Mirror-Proof.md`, `01-Goal.md:34`)
-/

theorem progress_le_along {s₁ s₂ : R.State} (w : R.Walk s₁ s₂) :
    R.progress s₁ ≤ R.progress s₂ := by
  induction w with
  | nil _ => exact Nat.le_refl _
  | cons m h rest ih => exact Nat.le_trans (R.progress_nondec h) ih

/-- Every closed walk returning to the exact same `FullState` contains NO reset moves
    (no pawn moves and no captures). -/
theorem no_reset_in_cycle {s : R.State} (cyc : R.Walk s s) : cyc.allQuiet := by
  suffices gen : ∀ {s₁ s₂ : R.State} (w : R.Walk s₁ s₂), R.progress s₂ ≤ R.progress s₁ → w.allQuiet by
    exact gen cyc (Nat.le_refl _)
  intro s₁ s₂ w hle
  induction w with
  | nil _ => trivial
  | cons m h rest ih =>
    have hrest_le : R.progress _ ≤ R.progress _ := rest.progress_le_along
    have hstep_le : R.progress _ ≤ R.progress _ := R.progress_nondec h
    have hres : R.isReset m = false := by
      cases hrm : R.isReset m with
      | false => rfl
      | true =>
        have hlt := R.progress_reset_lt h hrm
        omega
    exact ⟨hres, ih (by omega)⟩

/-- A reset-free walk increments the quiet clock by exactly its length. -/
theorem endClock_of_allQuiet {s₁ s₂ : R.State} {w : R.Walk s₁ s₂}
    (hq : w.allQuiet) (c₀ : Nat) : w.endClock c₀ = c₀ + w.length := by
  induction w generalizing c₀ with
  | nil _ => simp [endClock, length]
  | cons m _ rest ih =>
    simp only [endClock, stepClock, hq.1, Bool.false_eq_true, ↓reduceIte, length]
    rw [ih hq.2]
    omega

/-- Any closed cycle from `s` to `s` strictly advances the quiet clock by `cyc.length`. -/
theorem cycle_endClock {s : R.State} (cyc : R.Walk s s) (c₀ : Nat) :
    cyc.endClock c₀ = c₀ + cyc.length :=
  endClock_of_allQuiet (no_reset_in_cycle cyc) c₀

/-- Single-Cycle Erasure Lemma (`F3.md` / `01-Goal.md:34`):
    Erasing a nonempty cycle `cyc : Walk R s s` from `p ++ cyc ++ q` yields `p ++ q`, which:
    1. has identical start `s₀` and end `s_end`,
    2. is strictly shorter (`erased.length < orig.length`),
    3. has strictly smaller quiet clock right after the cycle (`p.endClock c₀ < (p ++ cyc).endClock c₀`)
       and non-increasing final quiet clock (`erased.endClock c₀ ≤ orig.endClock c₀`),
    4. preserves any quiet-clock bound (`ClockBound M₁ M₂ c₀`),
    5. has non-increasing repetition counts everywhere (`≤`) and strictly smaller count at `s`. -/
theorem erase_cycle {s₀ s s_end : R.State}
    (p : R.Walk s₀ s) (cyc : R.Walk s s) (q : R.Walk s s_end)
    (hpos : 0 < cyc.length) (c₀ : Nat) :
    let orig := p.append (cyc.append q)
    let erased := p.append q
    erased.length < orig.length ∧
    p.endClock c₀ < (p.append cyc).endClock c₀ ∧
    erased.endClock c₀ ≤ orig.endClock c₀ ∧
    (∀ M₁ M₂, ClockBound M₁ M₂ c₀ orig → ClockBound M₁ M₂ c₀ erased) ∧
    (∀ x, erased.repCount x ≤ orig.repCount x) ∧
    erased.repCount s < orig.repCount s := by
  intro orig erased
  have hcycClock : cyc.endClock (p.endClock c₀) = p.endClock c₀ + cyc.length :=
    cycle_endClock cyc (p.endClock c₀)
  refine ⟨?_, ?_, ?_, ?_, ?_, ?_⟩
  · -- strictly shorter
    simp only [orig, erased, append_length]
    omega
  · -- strictly smaller clock at join
    rw [append_endClock, hcycClock]
    omega
  · -- non-increasing final clock
    simp only [orig, erased, append_endClock]
    rw [hcycClock]
    exact q.endClock_mono (by omega)
  · -- preserves ClockBound
    intro M₁ M₂ hcb
    have hcb_split : ClockBound M₁ M₂ (p.endClock c₀) (cyc.append q) :=
      clockBound_split_right hcb
    have hcb_q_high : ClockBound M₁ M₂ (cyc.endClock (p.endClock c₀)) q :=
      clockBound_split_right hcb_split
    have hcb_q : ClockBound M₁ M₂ (p.endClock c₀) q :=
      clockBound_mono (by rw [hcycClock]; omega) hcb_q_high
    exact clockBound_replace_tail hcb hcb_q
  · -- non-increasing repCount everywhere
    intro x
    unfold repCount
    simp only [orig, erased, states_append, List.count_append]
    cases cyc with
    | nil _ => simp [length] at hpos
    | cons m h rest =>
      simp only [states, List.cons_append, List.tail_cons, List.count_append]
      omega
  · -- strictly smaller repCount at `s`
    unfold repCount
    simp only [orig, erased, states_append, List.count_append]
    cases cyc with
    | nil _ => simp [length] at hpos
    | cons m h rest =>
      have hmem : s ∈ rest.states := rest.states_last_mem
      have hcnt_pos : 0 < rest.states.count s := List.count_pos_iff.mpr hmem
      simp only [states, List.cons_append, List.tail_cons, List.count_append]
      omega

/-- Split a walk at any state `u` occurring in `w.states`. -/
def splitAtMem {s₁ s₂ : R.State} (w : R.Walk s₁ s₂) (u : R.State) (hu : u ∈ w.states) :
    Σ' (w₁ : R.Walk s₁ u) (w₂ : R.Walk u s₂),
      w₁.length + w₂.length = w.length ∧
      (∀ c₀, w₂.endClock (w₁.endClock c₀) = w.endClock c₀) ∧
      (∀ M₁ M₂ c₀, ClockBound M₁ M₂ c₀ w → ClockBound M₁ M₂ (w₁.endClock c₀) w₂) ∧
      (w.states.Nodup → w₂.states.Nodup) :=
  match w with
  | nil s => by
    have hEq : u = s := by simpa [states] using hu
    subst hEq
    exact ⟨nil u, nil u, rfl, fun _ => rfl, fun _ _ _ h => h, id⟩
  | cons (s := s) m h rest =>
    if hEq : u = s then by
      subst hEq
      exact ⟨nil u, cons m h rest, by simp [length], fun _ => rfl, fun _ _ _ hb => hb, id⟩
    else
      have hu' : u ∈ rest.states := by
        rcases List.mem_cons.mp hu with h1 | h2
        · exact absurd h1 hEq
        · exact h2
      let ⟨w₁, w₂, hlen, hclk, hcb, hnd⟩ := splitAtMem rest u hu'
      ⟨cons m h w₁, w₂,
        by simp only [length]; omega,
        fun c₀ => hclk (R.stepClock m c₀),
        fun M₁ M₂ c₀ hb => hcb M₁ M₂ (R.stepClock m c₀) hb.2,
        fun hndAll => hnd (List.nodup_cons.mp hndAll).2⟩

/-- Global Loop Erasure Theorem:
    Every walk `w : Walk R s₁ s₂` reduces constructively to a duplicate-free (`Nodup`)
    walk `w' : Walk R s₁ s₂` with `w'.length ≤ w.length`, non-increasing quiet clock,
    and preserved `ClockBound` (hence `FiveFoldOk` with `repCount ≤ 1`!). -/
def eraseAllLoops {s₁ s₂ : R.State} : (w : R.Walk s₁ s₂) →
    Σ' (w' : R.Walk s₁ s₂),
      w'.states.Nodup ∧
      w'.length ≤ w.length ∧
      (∀ c₀, w'.endClock c₀ ≤ w.endClock c₀) ∧
      (∀ M₁ M₂ c₀, ClockBound M₁ M₂ c₀ w → ClockBound M₁ M₂ c₀ w')
  | nil s =>
    ⟨nil s, by simp [states], Nat.le_refl _, fun _ => Nat.le_refl _, fun _ _ _ h => h⟩
  | cons (s := s) m h rest =>
    let ⟨rest', hnd', hlen', hclk', hcb'⟩ := eraseAllLoops rest
    if hmem : s ∈ rest'.states then
      let ⟨cyc₁, q, hsplitLen, hsplitClk, hsplitCb, hsplitNd⟩ := splitAtMem rest' s hmem
      let cyc : R.Walk s s := cons m h cyc₁
      ⟨q,
        hsplitNd hnd',
        by simp only [length]; omega,
        fun c₀ => by
          have h1 : c₀ ≤ cyc.endClock c₀ := by
            rw [cycle_endClock]; omega
          have h2 : q.endClock c₀ ≤ q.endClock (cyc.endClock c₀) := q.endClock_mono h1
          have h3 : q.endClock (cyc.endClock c₀) = rest'.endClock (R.stepClock m c₀) :=
            hsplitClk (R.stepClock m c₀)
          have h4 : rest'.endClock (R.stepClock m c₀) ≤ rest.endClock (R.stepClock m c₀) :=
            hclk' (R.stepClock m c₀)
          exact Nat.le_trans h2 (by rw [h3]; exact h4),
        fun M₁ M₂ c₀ hcbAll => by
          have h1 : ClockBound M₁ M₂ (R.stepClock m c₀) rest' := hcb' M₁ M₂ _ hcbAll.2
          have h2 : ClockBound M₁ M₂ (cyc₁.endClock (R.stepClock m c₀)) q :=
            hsplitCb M₁ M₂ (R.stepClock m c₀) h1
          have hcyc : cyc₁.endClock (R.stepClock m c₀) = cyc.endClock c₀ := rfl
          rw [hcyc] at h2
          exact clockBound_mono (by rw [cycle_endClock]; omega) h2⟩
    else
      ⟨cons m h rest',
        List.nodup_cons.mpr ⟨hmem, hnd'⟩,
        by simp only [length]; omega,
        fun c₀ => hclk' (R.stepClock m c₀),
        fun M₁ M₂ c₀ hcbAll => ⟨hcbAll.1, hcb' M₁ M₂ (R.stepClock m c₀) hcbAll.2⟩⟩

/-- Two-Sided Loop Erasure (`Knight-Defense.md` line 78):
    Erasing loops separately on each side of a join preserves the exact join state `s`,
    preserves `ClockBound`, and guarantees every state occurs at most 2 times (`< 5`). -/
theorem twoSided_loop_erasure {s₀ s s_end : R.State}
    (p : R.Walk s₀ s) (q : R.Walk s s_end)
    (hp : ClockBound 149 149 0 p)
    (hq : ClockBound 149 150 (p.endClock 0) q) :
    ∃ (p' : R.Walk s₀ s) (q' : R.Walk s s_end),
      ClockBound 149 150 0 (p'.append q') ∧
      (p'.append q').FiveFoldOk ∧
      (∀ x, (p'.append q').repCount x ≤ 2) := by
  let ⟨p', hndp, _, hclkp, hcbp⟩ := eraseAllLoops p
  let ⟨q', hndq, _, _, hcbq⟩ := eraseAllLoops q
  have hle2 : ∀ x, (p'.append q').repCount x ≤ 2 := by
    intro x
    unfold repCount
    rw [states_append, List.count_append]
    have h1 : p'.states.count x ≤ 1 := count_le_one_of_nodup hndp x
    have h2 : q'.states.tail.count x ≤ 1 := by
      cases hqst : q'.states with
      | nil => simp
      | cons a t =>
        rw [hqst] at hndq
        exact count_le_one_of_nodup (List.nodup_cons.mp hndq).2 x
    omega
  refine ⟨p', q', ?_, fun x => by have := hle2 x; omega, hle2⟩
  have h1 : ClockBound 149 149 0 p' := hcbp 149 149 0 hp
  have h2 : ClockBound 149 150 (p'.endClock 0) q := clockBound_mono (hclkp 0) hq
  have h3 : ClockBound 149 150 (p'.endClock 0) q' := hcbq 149 150 (p'.endClock 0) h2
  exact clockBound_append h1 h3

/-!
### Castling-Rights Transfer & Suffix Replay
-/

/-- Exact rights accounting along any legal walk:
    every exercised right was initially present, and terminal rights equal
    `s₁.rights ∩ w.keepMask`. -/
theorem walk_rights {s₁ s₂ : R.State} (w : R.Walk s₁ s₂) :
    w.usedRights ≤ s₁.rights ∧ s₂.rights = Rights.inter s₁.rights w.keepMask := by
  induction w with
  | nil s =>
    exact ⟨Rights.empty_sub s.rights, (Rights.inter_all_right s.rights).symm⟩
  | cons m h rest ih =>
    have ⟨hused_m, hr1⟩ := R.step_rights h
    have ⟨hused_rest, hr2⟩ := ih
    constructor
    · refine Rights.union_sub hused_m ?_
      rw [hr1] at hused_rest
      exact Rights.sub_trans hused_rest (Rights.inter_sub_left _ _)
    · rw [hr2, hr1, keepMask, Rights.inter_assoc]

/-- Exercised castling rights are always disjoint from surviving terminal rights
    (because castling clears its own right). -/
theorem usedRights_disjoint_keepMask {s₁ s₂ : R.State} (w : R.Walk s₁ s₂) :
    Rights.inter w.usedRights w.keepMask = Rights.empty := by
  induction w with
  | nil _ => exact Rights.inter_empty_left _
  | cons m h rest ih =>
    unfold usedRights keepMask
    rw [Rights.inter_union_distrib_right]
    have h1 : Rights.inter (R.usedRights m) (Rights.inter (R.keepMask m) rest.keepMask) = Rights.empty := by
      rw [← Rights.inter_assoc, R.used_cleared m, Rights.inter_empty_left]
    have h2 : Rights.inter rest.usedRights (Rights.inter (R.keepMask m) rest.keepMask) = Rights.empty := by
      rw [Rights.inter_comm (R.keepMask m), ← Rights.inter_assoc, ih, Rights.inter_empty_left]
    rw [h1, h2, Rights.union_empty_left]

theorem usedRights_disjoint_terminal {s₁ s₂ : R.State} (w : R.Walk s₁ s₂) :
    Rights.inter w.usedRights s₂.rights = Rights.empty := by
  have ⟨_, hr⟩ := w.walk_rights
  rw [hr, Rights.inter_comm s₁.rights, ← Rights.inter_assoc,
      usedRights_disjoint_keepMask w, Rights.inter_empty_left]

/-- Exact ep compatibility condition for replaying a suffix from state `t` instead of `s`:
    - for an empty suffix (joining at the endpoint itself), `t.ep = s.ep` is required
      (preventing a spurious en passant escape at mate, cf. `F3.md` line 7 & 43);
    - for a nonempty suffix starting with `m`, `t.ep = s.ep` is only needed if `m` is an
      en passant capture (`F3.md` line 43, `01-Goal.md` line 34). -/
def EpCompat {s₁ s₂ : R.State} (w : R.Walk s₁ s₂) (t : R.State) : Prop :=
  match w with
  | nil _ => t.ep = s₁.ep
  | cons m _ _ => R.isEpCapture m = true → t.ep = s₁.ep

theorem epCompat_of_eq {s₁ s₂ : R.State} (w : R.Walk s₁ s₂) {t : R.State} (h : t.ep = s₁.ep) :
    w.EpCompat t := by
  cases w with
  | nil _ => exact h
  | cons _ _ _ => intro _; exact h

/-- Suffix Transfer Lemma:
    Any legal suffix `suf : Walk R s s_end` replays move-for-move from any state `t`
    matching `(placement, turn)` with `suf.usedRights ≤ t.rights` and `suf.EpCompat t`.
    The replayed walk has identical moves, length, clocks, first-reset distance,
    preserves `ClockBound`, ends at `{ s_end with rights := t.rights ∩ suf.keepMask }`,
    and preserves checkmate. -/
def transfer {s s_end : R.State} (suf : R.Walk s s_end) (t : R.State)
    (hp : t.placement = s.placement)
    (ht : t.turn = s.turn)
    (hr : suf.usedRights ≤ t.rights)
    (hep : suf.EpCompat t) :
    Σ' (suf' : R.Walk t { s_end with rights := Rights.inter t.rights suf.keepMask }),
      suf'.moves = suf.moves ∧
      suf'.length = suf.length ∧
      suf'.firstResetDist = suf.firstResetDist ∧
      (∀ c₀, suf'.endClock c₀ = suf.endClock c₀) ∧
      (∀ M₁ M₂ c₀, ClockBound M₁ M₂ c₀ suf ↔ ClockBound M₁ M₂ c₀ suf') :=
  match suf with
  | nil s =>
    have hEq : t = { s with rights := Rights.inter t.rights (nil s).keepMask } := by
      cases t; cases s
      simp only [FullState.mk.injEq, keepMask] at *
      exact ⟨hp, ht, (Rights.inter_all_right _).symm, hep⟩
    ⟨(nil t).castEnd hEq,
      by rw [castEnd_moves]; rfl,
      by rw [castEnd_length]; rfl,
      by rw [castEnd_firstResetDist]; rfl,
      fun _ => by rw [castEnd_endClock]; rfl,
      fun _ _ _ => by rw [castEnd_clockBound]; exact Iff.rfl⟩
  | cons (s₁ := s₁) m h rest =>
    have hm_used : R.usedRights m ≤ t.rights :=
      Rights.sub_trans (Rights.sub_union_left _ _) hr
    have hstep' : R.LegalStep t m { s₁ with rights := Rights.inter t.rights (R.keepMask m) } :=
      R.step_transfer h hp ht hm_used hep
    have hrest_used_t : rest.usedRights ≤ t.rights :=
      Rights.sub_trans (Rights.sub_union_right _ _) hr
    have hrest_used_k : rest.usedRights ≤ R.keepMask m := by
      have ⟨h1, _⟩ := rest.walk_rights
      have ⟨_, h2⟩ := R.step_rights h
      rw [h2] at h1
      exact Rights.sub_trans h1 (Rights.inter_sub_right _ _)
    have hrest_used : rest.usedRights ≤ Rights.inter t.rights (R.keepMask m) :=
      Rights.sub_inter hrest_used_t hrest_used_k
    let t₁ : R.State := { s₁ with rights := Rights.inter t.rights (R.keepMask m) }
    let ⟨rest', hmv, hlen, hfr, hclk, hcb⟩ :=
      transfer rest t₁ rfl rfl hrest_used (epCompat_of_eq rest rfl)
    have hrightsAssoc :
        { s_end with rights := Rights.inter t₁.rights rest.keepMask } =
        { s_end with rights := Rights.inter t.rights (cons m h rest).keepMask } := by
      simp only [t₁, keepMask, Rights.inter_assoc]
    ⟨(cons m hstep' rest').castEnd hrightsAssoc,
      by rw [castEnd_moves]; simp [moves, hmv],
      by rw [castEnd_length]; simp [length, hlen],
      by rw [castEnd_firstResetDist]; simp [firstResetDist, hfr],
      fun c₀ => by rw [castEnd_endClock]; simp [endClock, hclk],
      fun M₁ M₂ c₀ => by rw [castEnd_clockBound]; simp [ClockBound, hcb]⟩

end Walk

/-!
### Dead Positions, Move-Graph Reachability, and Ordinary FIDE Reachability
-/

/-- FIDE Article 5.2.2 dead position: no legal move sequence leads to checkmate. -/
def isDead (s : R.State) : Prop :=
  ¬ ∃ s_end, Nonempty (R.Walk s s_end) ∧ R.isMate s_end

/-- Existence of a legal continuation to checkmate excludes dead positions
    (`F3.md` line 45, `Mirror-Proof.md` line 46). -/
theorem not_isDead_of_walk_to_mate {s s_end : R.State}
    (w : R.Walk s s_end) (hm : R.isMate s_end) : ¬ R.isDead s :=
  fun hd => hd ⟨s_end, ⟨w⟩, hm⟩

theorem mirror_isDead (s : R.State) : R.isDead (R.mirrorState s) ↔ R.isDead s := by
  constructor
  · intro hd ⟨s_end, ⟨w⟩, hm⟩
    exact hd ⟨R.mirrorState s_end, ⟨w.mirror⟩, (R.mirror_isMate s_end).mpr hm⟩
  · intro hd ⟨s_end, ⟨w⟩, hm⟩
    have w' : R.Walk s (R.mirrorState s_end) := w.mirror.castStart (R.mirrorState_invol s)
    have hm' : R.isMate (R.mirrorState s_end) := (R.mirror_isMate s_end).mpr hm
    exact hd ⟨R.mirrorState s_end, ⟨w'⟩, hm'⟩

/-- Move-graph reachability of a mating placement (omitting 75-move and 5-fold draw adjudication). -/
def MoveGraphMateReachable (starter : Color) (p : R.Placement) : Prop :=
  ∃ s_end, Nonempty (R.Walk (R.startFor starter) s_end) ∧
    R.isMate s_end ∧ s_end.placement = p

/-- Full ordinary FIDE chess mating game (`01-Goal.md` line 9):
    legal moves from `startFor starter`, 75-move quiet clock `≤ 149` prior to mate and `≤ 150`
    on the mating ply (mate precedence), `< 5` occurrences of every full state, and terminal mate.
    (Non-mate intermediate states and non-dead positions follow automatically as theorems!) -/
structure FIDEMateGame (starter : Color) (s_end : R.State) where
  walk : R.Walk (R.startFor starter) s_end
  isMate_end : R.isMate s_end
  seventyFive : Walk.ClockBound 149 150 0 walk
  fiveFold : walk.FiveFoldOk

/-- Every state visited in a `FIDEMateGame` is automatically non-dead. -/
theorem FIDEMateGame.no_dead_state {starter : Color} {s_end : R.State}
    (G : R.FIDEMateGame starter s_end) {s : R.State} (hs : s ∈ G.walk.states) :
    ¬ R.isDead s := by
  let ⟨_, w₂, _, _, _, _⟩ := Walk.splitAtMem G.walk s hs
  exact R.not_isDead_of_walk_to_mate w₂ G.isMate_end

/-- Reflecting a FIDE mating game via `J` produces a FIDE mating game for the opposite starter
    ending at `mirrorState s_end`. -/
def FIDEMateGame.mirror {starter : Color} {s_end : R.State}
    (G : R.FIDEMateGame starter s_end) :
    R.FIDEMateGame starter.flip (R.mirrorState s_end) where
  walk := G.walk.mirror.castStart (R.mirrorState_startFor starter)
  isMate_end := (R.mirror_isMate s_end).mpr G.isMate_end
  seventyFive := (Walk.castStart_clockBound ..).mpr (Walk.clockBound_mirror G.seventyFive)
  fiveFold := (Walk.castStart_fiveFoldOk ..).mpr (Walk.fiveFoldOk_mirror G.fiveFold)

/-- Ordinary FIDE reachability of a mating placement from `startFor starter`. -/
def FIDEMateReachable (starter : Color) (p : R.Placement) : Prop :=
  ∃ s_end, Nonempty (R.FIDEMateGame starter s_end) ∧ s_end.placement = p

/-- Ordinary FIDE reachability of an EXACT full mating state (including surviving castling rights). -/
def FIDEFullMateReachable (starter : Color) (s_end : R.State) : Prop :=
  Nonempty (R.FIDEMateGame starter s_end)

/-!
### Main Splicing Theorems
-/

/-- **Move-Graph Prefix Replacement Theorem (`01-Goal.md:11,32`):**
    If a `starter`-first game reaches `s` and continues via `suf` to mate `s_end`,
    and an opposite-starter game reaches `t` matching `(placement, turn)`,
    with `suf.usedRights ≤ t.rights` and `suf.EpCompat t`,
    then `J` maps the spliced game to a legal `starter`-first move-graph game ending
    in the reflected mating placement `J(s_end.placement)`. -/
theorem moveGraph_prefix_replacement
    {starter : Color} {s s_end t : R.State}
    (suf : R.Walk s s_end) (hm : R.isMate s_end)
    (altPrefix : R.Walk (R.startFor starter.flip) t)
    (hp : t.placement = s.placement)
    (ht : t.turn = s.turn)
    (hr : suf.usedRights ≤ t.rights)
    (hep : suf.EpCompat t) :
    R.MoveGraphMateReachable starter (R.mirrorPlacement s_end.placement) := by
  let ⟨suf', _, _, _, _, _⟩ := suf.transfer t hp ht hr hep
  let spliced := altPrefix.append suf'
  have hstart : R.mirrorState (R.startFor starter.flip) = R.startFor starter := by
    rw [R.mirrorState_startFor, Color.flip_flip]
  let mirrored := spliced.mirror.castStart hstart
  have hmate_t : R.isMate { s_end with rights := Rights.inter t.rights suf.keepMask } :=
    R.mate_transfer hm rfl rfl rfl
  refine ⟨_, ⟨mirrored⟩, (R.mirror_isMate _).mpr hmate_t, rfl⟩

/-- Clock-adequacy condition for splicing an alternative prefix with quiet clock `c_new`
    onto an original suffix `suf` originally starting at clock `c_orig`. -/
def ClockAdequate {s s_end : R.State} (c_orig c_new : Nat) (suf : R.Walk s s_end) : Prop :=
  c_new ≤ c_orig ∨
  (∃ d, suf.firstResetDist = some d ∧ c_new + d ≤ 149) ∨
  (suf.firstResetDist = none ∧ c_new + suf.length ≤ 150)

theorem clockBound_of_clockAdequate {s s_end : R.State} {c_orig c_new : Nat}
    {suf : R.Walk s s_end}
    (horig : Walk.ClockBound 149 150 c_orig suf)
    (hadeq : R.ClockAdequate c_orig c_new suf) :
    Walk.ClockBound 149 150 c_new suf := by
  rcases hadeq with hle | ⟨d, hfr, hbd⟩ | ⟨hnone, hbd⟩
  · exact Walk.clockBound_mono hle horig
  · exact Walk.clockBound_of_firstResetDist horig hfr hbd
  · exact Walk.clockBound_of_allQuiet hnone hbd

/-- **Direct Clock- and Repetition-Aware FIDE Splicing Theorem (without modifying the walk):**
    If an original FIDE mating game passes through `s` (at clock `c_orig`) and continues via `suf`
    to mate `s_end`, and an alternative opposite-starter prefix `altPrefix` reaches `t` with:
    - matching `(placement, turn)`, `suf.usedRights ≤ t.rights`, `suf.EpCompat t`,
    - prefix quiet-clock legality `ClockBound 149 149 0 altPrefix`,
    - `ClockAdequate c_orig (altPrefix.endClock 0) suf`,
    - **explicit repetition-safety hypothesis**: across `altPrefix` and `suf'.states.tail`,
      every state occurs `< 5` times (`altPrefix.repCount x + suf'.states.tail.count x < 5`),
    then `J` maps `altPrefix ++ suf'` DIRECTLY (with no loop deletion) to an ordinary
    `starter`-first `FIDEMateGame` ending in `J(s_end.placement)`. -/
theorem fide_direct_splicing
    {starter : Color} {s s_end t : R.State}
    {origPrefix : R.Walk (R.startFor starter) s}
    {suf : R.Walk s s_end}
    (horig : Walk.ClockBound 149 150 0 (origPrefix.append suf))
    (hm : R.isMate s_end)
    (altPrefix : R.Walk (R.startFor starter.flip) t)
    (haltClock : Walk.ClockBound 149 149 0 altPrefix)
    (hp : t.placement = s.placement)
    (ht : t.turn = s.turn)
    (hr : suf.usedRights ≤ t.rights)
    (hep : suf.EpCompat t)
    (hadeq : R.ClockAdequate (origPrefix.endClock 0) (altPrefix.endClock 0) suf)
    (hrep : ∀ x,
      altPrefix.repCount x + (suf.transfer t hp ht hr hep).1.states.tail.count x < 5) :
    R.FIDEMateReachable starter (R.mirrorPlacement s_end.placement) := by
  let tr := suf.transfer t hp ht hr hep
  let suf' := tr.1
  have horig_suf : Walk.ClockBound 149 150 (origPrefix.endClock 0) suf :=
    Walk.clockBound_split_right horig
  have hsuf_new : Walk.ClockBound 149 150 (altPrefix.endClock 0) suf :=
    R.clockBound_of_clockAdequate horig_suf hadeq
  have hsuf'_new : Walk.ClockBound 149 150 (altPrefix.endClock 0) suf' :=
    (tr.2.2.2.2.2 149 150 (altPrefix.endClock 0)).mp hsuf_new
  let spliced := altPrefix.append suf'
  have hcb_spliced : Walk.ClockBound 149 150 0 spliced :=
    Walk.clockBound_append haltClock hsuf'_new
  have hff_spliced : spliced.FiveFoldOk := by
    intro x
    unfold Walk.repCount at hrep ⊢
    rw [Walk.states_append, List.count_append]
    exact hrep x
  let G_opp : R.FIDEMateGame starter.flip { s_end with rights := Rights.inter t.rights suf.keepMask } :=
    { walk := spliced
      isMate_end := R.mate_transfer hm rfl rfl rfl
      seventyFive := hcb_spliced
      fiveFold := hff_spliced }
  let G_mirror := G_opp.mirror
  have hflip : starter.flip.flip = starter := Color.flip_flip starter
  refine ⟨_, ⟨hflip ▸ G_mirror⟩, ?_⟩
  cases starter <;> rfl

/-- **Full FIDE Clock-Aware Splicing + Global Loop Erasure Theorem (`F3.md:45`, `Mirror-Proof.md:46`):**
    No cross-splice repetition assumption is needed at all: applying global loop erasure
    to `altPrefix ++ suf'` produces a duplicate-free (`repCount ≤ 1 < 5`), 75-move-valid
    opposite-starter FIDE mating game, whose `J`-image is an ordinary `starter`-first
    `FIDEMateGame` ending in `J(s_end.placement)`. -/
theorem fide_splicing_with_loop_erasure
    {starter : Color} {s s_end t : R.State}
    {origPrefix : R.Walk (R.startFor starter) s}
    {suf : R.Walk s s_end}
    (horig : Walk.ClockBound 149 150 0 (origPrefix.append suf))
    (hm : R.isMate s_end)
    (altPrefix : R.Walk (R.startFor starter.flip) t)
    (haltClock : Walk.ClockBound 149 149 0 altPrefix)
    (hp : t.placement = s.placement)
    (ht : t.turn = s.turn)
    (hr : suf.usedRights ≤ t.rights)
    (hep : suf.EpCompat t)
    (hadeq : R.ClockAdequate (origPrefix.endClock 0) (altPrefix.endClock 0) suf) :
    R.FIDEMateReachable starter (R.mirrorPlacement s_end.placement) := by
  let tr := suf.transfer t hp ht hr hep
  let suf' := tr.1
  have horig_suf : Walk.ClockBound 149 150 (origPrefix.endClock 0) suf :=
    Walk.clockBound_split_right horig
  have hsuf_new : Walk.ClockBound 149 150 (altPrefix.endClock 0) suf :=
    R.clockBound_of_clockAdequate horig_suf hadeq
  have hsuf'_new : Walk.ClockBound 149 150 (altPrefix.endClock 0) suf' :=
    (tr.2.2.2.2.2 149 150 (altPrefix.endClock 0)).mp hsuf_new
  let spliced := altPrefix.append suf'
  have hcb_spliced : Walk.ClockBound 149 150 0 spliced :=
    Walk.clockBound_append haltClock hsuf'_new
  let ⟨simple, hnd, _, _, hcb_simple⟩ := Walk.eraseAllLoops spliced
  let G_opp : R.FIDEMateGame starter.flip { s_end with rights := Rights.inter t.rights suf.keepMask } :=
    { walk := simple
      isMate_end := R.mate_transfer hm rfl rfl rfl
      seventyFive := hcb_simple 149 150 0 hcb_spliced
      fiveFold := Walk.fiveFoldOk_of_nodup hnd }
  let G_mirror := G_opp.mirror
  have hflip : starter.flip.flip = starter := Color.flip_flip starter
  refine ⟨_, ⟨hflip ▸ G_mirror⟩, ?_⟩
  cases starter <;> rfl

/-- **Exact `1.f3` Timing Corollary (`proofs/F3.md` line 47):**
    With the 16-ply reflected route having quiet clock `14`, any mating continuation
    whose first further pawn move or capture occurs after at most `135` intervening
    quiet plies, OR which mates within `136` further quiet plies (with mate precedence
    at ply 150), yields a FIDE-legal White-first mirror twin. -/
theorem f3_clock_corollary
    {s s_end t : R.State}
    {origPrefix : R.Walk (R.startFor Color.white) s}
    {suf : R.Walk s s_end}
    (horig : Walk.ClockBound 149 150 0 (origPrefix.append suf))
    (hm : R.isMate s_end)
    (altPrefix : R.Walk (R.startFor Color.black) t)
    (haltClock : Walk.ClockBound 149 149 0 altPrefix)
    (halt14 : altPrefix.endClock 0 = 14)
    (hp : t.placement = s.placement)
    (ht : t.turn = s.turn)
    (hr : suf.usedRights ≤ t.rights)
    (hep : suf.EpCompat t)
    (h135_136 :
      (∃ d, suf.firstResetDist = some d ∧ d ≤ 135) ∨
      (suf.firstResetDist = none ∧ suf.length ≤ 136)) :
    R.FIDEMateReachable Color.white (R.mirrorPlacement s_end.placement) := by
  have hadeq : R.ClockAdequate (origPrefix.endClock 0) (altPrefix.endClock 0) suf := by
    rw [halt14]
    rcases h135_136 with ⟨d, hfr, hd⟩ | ⟨hnone, hlen⟩
    · exact Or.inr (Or.inl ⟨d, hfr, by omega⟩)
    · exact Or.inr (Or.inr ⟨hnone, by omega⟩)
  exact R.fide_splicing_with_loop_erasure (starter := Color.white)
    horig hm altPrefix haltClock hp ht hr hep hadeq

/-!
### Castling-Rights Exact Transfer & Downward Closure (`proofs/Knight-Defense.md` lines 70-79)
-/

/-- **Exact Terminal-Rights Transfer Theorem (`Knight-Defense.md` line 76):**
    Reserving the union `R_res = suf.usedRights ∪ s_end.rights` at the join guarantees
    not only that the entire suffix `suf` replays legally, but that the surviving terminal
    castling rights match `s_end.rights` EXACTLY (`t_end = s_end`). -/
theorem exact_terminal_rights_eq {s s_end : R.State} (suf : R.Walk s s_end) :
    Rights.inter (Rights.union suf.usedRights s_end.rights) suf.keepMask = s_end.rights := by
  have ⟨_, hr_end⟩ := suf.walk_rights
  rw [Rights.inter_union_distrib_right, Walk.usedRights_disjoint_keepMask suf,
      Rights.union_empty_left]
  apply Rights.inter_eq_left_of_sub
  rw [hr_end]
  exact Rights.inter_sub_right _ _

/-- **FIDE Exact-Full-State Splicing Theorem (`Knight-Defense.md` lines 76-78):**
    If an alternative prefix arrives at `t` with exact reserved mask
    `t.rights = suf.usedRights ∪ s_end.rights` (e.g. after stripping surplus rights via
    initial excursions), matching `(placement, turn)`, `EpCompat`, and `ClockAdequate`,
    then two-sided loop erasure produces an ordinary `starter`-first `FIDEMateGame`
    ending at the EXACT reflected `FullState` `R.mirrorState s_end` (preserving terminal
    castling rights verbatim!). -/
theorem fide_exact_rights_splicing
    {starter : Color} {s s_end t : R.State}
    {origPrefix : R.Walk (R.startFor starter) s}
    {suf : R.Walk s s_end}
    (horig : Walk.ClockBound 149 150 0 (origPrefix.append suf))
    (hm : R.isMate s_end)
    (altPrefix : R.Walk (R.startFor starter.flip) t)
    (haltClock : Walk.ClockBound 149 149 0 altPrefix)
    (hp : t.placement = s.placement)
    (ht : t.turn = s.turn)
    (hres : t.rights = Rights.union suf.usedRights s_end.rights)
    (hep : suf.EpCompat t)
    (hadeq : R.ClockAdequate (origPrefix.endClock 0) (altPrefix.endClock 0) suf) :
    R.FIDEFullMateReachable starter (R.mirrorState s_end) := by
  have hr : suf.usedRights ≤ t.rights := by
    rw [hres]; exact Rights.sub_union_left _ _
  let tr := suf.transfer t hp ht hr hep
  have ht_end_eq :
      { s_end with rights := Rights.inter t.rights suf.keepMask } = s_end := by
    cases s_end with
    | mk p turn r ep =>
      simp only [FullState.mk.injEq, true_and, and_true]
      rw [hres]
      exact R.exact_terminal_rights_eq suf
  let suf' : R.Walk t s_end := tr.1.castEnd ht_end_eq
  have horig_suf : Walk.ClockBound 149 150 (origPrefix.endClock 0) suf :=
    Walk.clockBound_split_right horig
  have hsuf_new : Walk.ClockBound 149 150 (altPrefix.endClock 0) suf :=
    R.clockBound_of_clockAdequate horig_suf hadeq
  have hsuf'_new : Walk.ClockBound 149 150 (altPrefix.endClock 0) suf' :=
    (Walk.castEnd_clockBound ht_end_eq tr.1).mpr ((tr.2.2.2.2.2 149 150 (altPrefix.endClock 0)).mp hsuf_new)
  rcases Walk.twoSided_loop_erasure altPrefix suf' haltClock hsuf'_new with
    ⟨p', q', hcb, hff, _⟩
  let G_opp : R.FIDEMateGame starter.flip s_end :=
    { walk := p'.append q'
      isMate_end := hm
      seventyFive := hcb
      fiveFold := hff }
  let G_mirror := G_opp.mirror
  have hflip : starter.flip.flip = starter := Color.flip_flip starter
  exact ⟨hflip ▸ G_mirror⟩

/-- **Downward Closure of Reachable Terminal Castling Masks (`Knight-Defense.md` line 72):**
    Given opening excursion capability (for any subset `D` of rights to drop, a legal walk
    from `startFor starter` back to the same starting placement/turn/ep with rights
    `start.rights \ D`), EVERY reachable terminal state `s_end` in the move graph is also
    reachable with ANY subset `r' ≤ s_end.rights` of its surviving terminal castling rights
    (in particular with `Rights.empty`). -/
theorem downward_closure_terminal_rights
    {starter : Color}
    (hDrop : ∀ D : Rights,
      Nonempty (R.Walk (R.startFor starter)
        { R.startFor starter with rights := Rights.diff (R.startFor starter).rights D }))
    {s_end : R.State}
    (w : R.Walk (R.startFor starter) s_end)
    {r' : Rights} (hr' : r' ≤ s_end.rights) :
    Nonempty (R.Walk (R.startFor starter) { s_end with rights := r' }) := by
  let D := Rights.diff s_end.rights r'
  rcases hDrop D with ⟨excursion⟩
  have ⟨hw_used, hw_end⟩ := w.walk_rights
  have hdisj_end : Rights.inter w.usedRights s_end.rights = Rights.empty :=
    Walk.usedRights_disjoint_terminal w
  have hD_le : D ≤ s_end.rights := Rights.diff_sub_left s_end.rights r'
  have hdisj_D : Rights.inter w.usedRights D = Rights.empty := by
    apply Rights.sub_antisymm _ (Rights.empty_sub _)
    have h1 : Rights.inter w.usedRights D ≤ Rights.inter w.usedRights s_end.rights :=
      Rights.inter_mono (Rights.sub_refl _) hD_le
    rw [hdisj_end] at h1
    exact h1
  have hused_ok : w.usedRights ≤ Rights.diff (R.startFor starter).rights D :=
    Rights.sub_diff_of_disjoint hw_used hdisj_D
  let t0 := { R.startFor starter with rights := Rights.diff (R.startFor starter).rights D }
  let tr := w.transfer t0 rfl rfl hused_ok (Walk.epCompat_of_eq w rfl)
  have hterm : Rights.inter (Rights.diff (R.startFor starter).rights D) w.keepMask = r' := by
    rw [Rights.diff_inter_right, ← hw_end]
    exact Rights.diff_diff_eq_of_sub hr'
  have hstate : { s_end with rights := Rights.inter t0.rights w.keepMask } =
                { s_end with rights := r' } := by
    simp only [t0, hterm]
  exact ⟨excursion.append (tr.1.castEnd hstate)⟩

/-- Corollary: downward closure preserves checkmate on the terminal state as well. -/
theorem downward_closure_terminal_mate_rights
    {starter : Color}
    (hDrop : ∀ D : Rights,
      Nonempty (R.Walk (R.startFor starter)
        { R.startFor starter with rights := Rights.diff (R.startFor starter).rights D }))
    {s_end : R.State}
    (w : R.Walk (R.startFor starter) s_end) (hm : R.isMate s_end)
    {r' : Rights} (hr' : r' ≤ s_end.rights) :
    Nonempty (R.Walk (R.startFor starter) { s_end with rights := r' }) ∧
    R.isMate { s_end with rights := r' } :=
  ⟨R.downward_closure_terminal_rights hDrop w hr', R.mate_transfer hm rfl rfl rfl⟩

/-- **FIDE-Aware Downward Closure of Terminal Castling Masks (`Knight-Defense.md` line 78):**
    Under ordinary FIDE rules (75-move + 5-fold), prepending a rights-dropping opening excursion
    preserves FIDE legality whenever the excursion itself satisfies `ClockBound 149 149 0`
    and its endpoint clock is `ClockAdequate` for the replayed walk `w` (e.g. a capture or
    pawn move occurs early enough, as checked in `rights.py`), followed by loop erasure. -/
theorem fide_downward_closure_terminal_rights
    {starter : Color}
    {s_end : R.State}
    (G : R.FIDEMateGame starter s_end)
    {r' : Rights} (hr' : r' ≤ s_end.rights)
    (excursion : R.Walk (R.startFor starter)
      { R.startFor starter with rights := Rights.diff (R.startFor starter).rights (Rights.diff s_end.rights r') })
    (hexClock : Walk.ClockBound 149 149 0 excursion)
    (hadeq : R.ClockAdequate 0 (excursion.endClock 0) G.walk) :
    R.FIDEFullMateReachable starter { s_end with rights := r' } := by
  let D := Rights.diff s_end.rights r'
  have ⟨hw_used, hw_end⟩ := G.walk.walk_rights
  have hdisj_end : Rights.inter G.walk.usedRights s_end.rights = Rights.empty :=
    Walk.usedRights_disjoint_terminal G.walk
  have hD_le : D ≤ s_end.rights := Rights.diff_sub_left s_end.rights r'
  have hdisj_D : Rights.inter G.walk.usedRights D = Rights.empty := by
    apply Rights.sub_antisymm _ (Rights.empty_sub _)
    have h1 : Rights.inter G.walk.usedRights D ≤ Rights.inter G.walk.usedRights s_end.rights :=
      Rights.inter_mono (Rights.sub_refl _) hD_le
    rw [hdisj_end] at h1
    exact h1
  have hused_ok : G.walk.usedRights ≤ Rights.diff (R.startFor starter).rights D :=
    Rights.sub_diff_of_disjoint hw_used hdisj_D
  let t0 := { R.startFor starter with rights := Rights.diff (R.startFor starter).rights D }
  let tr := G.walk.transfer t0 rfl rfl hused_ok (Walk.epCompat_of_eq G.walk rfl)
  have hterm : Rights.inter (Rights.diff (R.startFor starter).rights D) G.walk.keepMask = r' := by
    rw [Rights.diff_inter_right, ← hw_end]
    exact Rights.diff_diff_eq_of_sub hr'
  have hstate : { s_end with rights := Rights.inter t0.rights G.walk.keepMask } =
                { s_end with rights := r' } := by
    simp only [t0, hterm]
  let w' : R.Walk t0 { s_end with rights := r' } := tr.1.castEnd hstate
  have hw_new : Walk.ClockBound 149 150 (excursion.endClock 0) G.walk :=
    R.clockBound_of_clockAdequate G.seventyFive hadeq
  have hw'_new : Walk.ClockBound 149 150 (excursion.endClock 0) w' :=
    (Walk.castEnd_clockBound hstate tr.1).mpr ((tr.2.2.2.2.2 149 150 (excursion.endClock 0)).mp hw_new)
  let spliced := excursion.append w'
  have hcb_spliced : Walk.ClockBound 149 150 0 spliced :=
    Walk.clockBound_append hexClock hw'_new
  let ⟨simple, hnd, _, _, hcb_simple⟩ := Walk.eraseAllLoops spliced
  exact ⟨{
    walk := simple
    isMate_end := R.mate_transfer G.isMate_end rfl rfl rfl
    seventyFive := hcb_simple 149 150 0 hcb_spliced
    fiveFold := Walk.fiveFoldOk_of_nodup hnd
  }⟩

end ChessRules

end Checkmate
