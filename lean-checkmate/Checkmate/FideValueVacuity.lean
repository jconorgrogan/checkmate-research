/-
  Checkmate/FideValueVacuity.lean

  Phase-2 Formalization of Two-Player Full-FIDE Game-Theoretic Minimax Semantics,
  Global 2-Player k-Fold Repetition Value Vacuity (Mandatory & Claimable, for ALL k ≥ 2
  and ALL quiet-clock bounds K ∈ Nat ∪ {∞}), Universal Contraction-Toward-Zero
  Monotonicity (`val^{50} ≤₀ val^{75} ≤₀ val^{∞}`), Exact Claimable-Mandatory
  Equivalence (FIDE Art. 9.2 / 9.3), Clock-Free Positional Loop-Free Winning Strategies,
  and Exact `τ`-Symmetry / Strategy-Stealing / Parity-Cage Obstruction Theorems.

  Core Theorems Proved (Pure Lean 4 Core — ZERO Mathlib, ZERO `sorry`, ZERO `admit`,
  ZERO `axiom`, ZERO `native_decide`, ZERO `Classical.choice`!):

  1. **Universal Contraction-Toward-Zero & Sign-Invariance (`Theorem 1.1A / 1.1B`):**
     - Flat Scott order `ContractLe` (`x ≤₀ y ↔ x = draw ∨ x = y ↔ |x| ≤ |y| ∧ (x ≠ 0 → x = y)`).
     - `valDraw_contract_mono`: for ANY two nested draw-truncation rules `D₂ → D₁` and
       `K₁ ≤ K₂`, `ContractLe (valDraw G K₁ D₁ v hm hist) (valDraw G K₂ D₂ v hm hist)`.
     - `valDraw_sign_invariance`: for ANY two (even non-nested!) draw-truncation rules,
       simultaneous `+1` and `-1` is impossible (`¬ (val₁ = whiteWin ∧ val₂ = blackWin)`).
     - `valK_contractLe_valInf` and `fide_50_75_inf_master_chain`
       `val^{100} ≤₀ val^{150} ≤₀ val^{∞}` (50-move ≤₀ 75-move ≤₀ infinite horizon).

  2. **Exact Claimable–Mandatory Minimax Equivalence (`Theorem 1.1C`, FIDE Art. 9.2/9.3):**
     - `valK_le_valClaimResp_le_valNoRep`: three-way contraction sandwich for responder-only
       claimable repetition at EVERY history `(v, hm, hist)`.
     - `valClaimFull_eq_valK_of_not_triggered`: exact equality between full FIDE Art.
       9.2.1+9.2.2 / 9.3.1+9.3.2 claimable rules (mover-claim on transition + responder-claim
       on arrival, inside outer mandatory cap `(K_mand, kMand)`) and mandatory `(K_claim, kClaim)`
       at every non-triggered state (in particular every reset state `(v, 0, [])` when `1 ≤ K_claim`, `2 ≤ kClaim`).

  3. **2-Player Full-FIDE `k`-Fold Repetition Value Vacuity & Positional Loop-Free Winning
     Strategy (`Theorem 1.2 / Z3 Thm 1.1 / Z8 Thm B1 / Z12 Thm 4.1`):**
     - Exact equivalence between global full-game history (`valK`) and epoch-cleared history
       (`valKEpoch`) via `rank` strict monotonicity (`valK_eq_valKEpoch_emptyHist`).
     - Purely computable maximum-winning-clock potential `phiW v := rank v * (K + 1) + maxWinClockW v`,
       strictly increasing on EVERY White and Black ply along White's optimal clock-free
       positional strategy `winStratW : V → Option (Bool × V)` (`winStratW_forces_nodup_mate`).
     - `fide_2player_kfold_value_vacuity`: for EVERY `K : Nat`, EVERY `k ≥ 2`, and EVERY
       empty-history state `(v, hm, [])` (in particular EVERY reset state `(v, 0, [])`),
       `val^{K, k} = val^{K, k, epoch} = val^{K, k, respClaim} = val^{K, ∞}`;
       separately, `fide_2player_fullClaim_kfold_vacuity` establishes full-claim equality at
       reset states `(v, 0, [])` under nested thresholds (`1 ≤ K_claim ≤ K_mand`, `2 ≤ k_claim`,
       `RepStricter (some k_claim) k_mand`).
     - `valInfKFold_eq_valInf`: constructive Zermelo retrograde stabilization (`FiniteType V`)
       and `k`-fold vacuity even at `K = ∞` (`val^{∞, 2} = val^{∞, 3} = val^{∞, 5} = val^{∞, ∞}`)!
     - `fide_50_75_inf_master_chain` gives the combined value comparison
       `val^{100,2} = val^{100,3}_claim = val^{100,∞} ≤₀ val^{150,2} = val^{150,5} = val^{150,∞} ≤₀ val^{∞,2} = val^{∞,∞}`.

  4. **`τ`-Symmetry, Strategy-Stealing Pass Corollary, & Parity-Cage Obstruction:**
     - `SymEpochGame.valK_tau` & `SymEpochGame.valInf_tau`: exact antisymmetry
       `val(τ(v), hm, hist.map τ) = -val(v, hm, hist)` and `val^∞(τ(v)) = -val^∞(v)`.
     - `abstract_tau_fixed_point_draw`: any value-negating symmetry with `τ(s) = s` forces `val(s) = draw`,
       while `SymEpochGame.tau_fpf` proves turn-alternation makes `τ` strictly fixed-point-free.
     - `strategy_stealing_onePly_pass`, `sole_pass_move_draw`, & `strategy_stealing_forced_tau`:
       a 1-ply pass `s → τ(s)` (even a QUIET pass advancing `hm: 0 → 1`, via Clock Monotonicity!)
       or any adversarially forced strategy `s ⇝ τ(s)` forces `val(s) ≠ blackWin` (`val(s) ≥ 0`),
       and if `s → τ(s)` is the sole legal move then `val(s) = draw`.
     - `parity_cage_blocks_tau_reach`: backward-closed parity cage blocks even cooperative
       `s0 ⇝ τ(s0)` (explaining standard chess's 1-ply `startpos` asymmetry).

  5. **Concrete Executable Non-Vacuity & Gate-4 Separation Witnesses (`by decide`):**
     - `witness1_cyclic_kfold_vacuity`: 7-state cyclic multi-epoch game with quiet cycles,
       resets, mate-win, perpetual-cycle draw, ply-`K` mate precedence, and loop-free `winStratW`.
     - `witness2_ghi_mid_epoch_counterexample`: 3-state legally reachable GHI witness where
       vacuity holds at `(x, 0, [])` yet `val^{K, 2} ≠ val^{K, ∞}`, `val^{K, 3} ≠ val^{K, ∞}`,
       and `val^{K, 5} ≠ val^{K, ∞}` at legally reachable mid-epoch histories (`hm > 0`).
     - `witness3_strict_contraction`: 6-state quiet chain witnessing strict contraction
       `val^2 = 0 <_0 val^3 = +1`, `val^4 = 0 <_0 val^5 = val^∞ = +1`, and `0 <_0 -1`.
     - `witness4_tau_and_classS_foil`: sole-pass draw witness PLUS an 8-state `SymEpochGame`
       with a legal 3-ply cooperative path `s0 ⇝ τ(s0)` (Class-S Chess960 model) yet
       `val^{K, k}(s0) = val^{∞}(s0) = blackWin` (`-1`), proving cooperative reachability
       does NOT imply `val ≥ 0` or `val = 0` (Gate-4 forced-vs-posited lock!).
     - `witness5_claimable_triggered_root_foil`: 2-state witness showing why the non-triggered
       hypothesis in Claimable–Mandatory Equivalence is strictly necessary.
-/

import Checkmate.Symmetry
import Checkmate.FideEpochVacuity

namespace Checkmate
namespace FideValueVacuity

/-!
## Part 0: Constructive `Nat` Arithmetic Helpers (Zero `omega`, Zero `Classical.choice`)
-/

private theorem nat_le_of_lt_le_succ {a b c : Nat} (h1 : a < b) (h2 : b ≤ c + 1) : a ≤ c :=
  Nat.le_of_lt_succ (Nat.lt_of_lt_of_le h1 h2)

private theorem nat_le_of_add_sub_eq_zero {a K hm : Nat} (h : a + (K - hm) = 0) : K ≤ hm :=
  Nat.le_of_sub_eq_zero (Nat.eq_zero_of_add_eq_zero_left h)

private theorem nat_sub_add_one_le {M a b : Nat} (hab : a < b) (hb : b ≤ M) : M - b + 1 ≤ M - a := by
  have h1 : M - b + 1 + a ≤ M - b + b := by
    rw [Nat.add_assoc, Nat.add_comm 1 a]
    exact Nat.add_le_add_left (Nat.succ_le_of_lt hab) (M - b)
  rw [Nat.sub_add_cancel hb] at h1
  exact Nat.le_sub_of_add_le h1

private theorem nat_mul_add_lt_of_lt {a b K c : Nat} (hab : a < b) (hc : c < K + 1) :
    a * (K + 1) + c < b * (K + 1) := by
  have h1 : (a + 1) * (K + 1) ≤ b * (K + 1) := Nat.mul_le_mul_right (K + 1) (Nat.succ_le_of_lt hab)
  rw [Nat.add_mul, Nat.one_mul] at h1
  exact Nat.lt_of_lt_of_le (Nat.add_lt_add_left hc (a * (K + 1))) h1

private theorem nat_le_of_le_succ_ne {h n : Nat} (hle : h ≤ n + 1) (hne : h ≠ n + 1) : h ≤ n :=
  Nat.le_of_lt_succ (Nat.lt_of_le_of_ne hle hne)

private theorem nat_add_le_of_succ_le_add {a b c : Nat} (h : a + 1 + (b + 1) ≤ c + 1) : a + b ≤ c := by
  have h1 : a + b + 2 ≤ c + 1 := by
    have heq : a + 1 + (b + 1) = a + b + 2 := by
      rw [Nat.add_assoc a 1 (b + 1), Nat.add_comm 1 (b + 1), ← Nat.add_assoc a (b + 1) 1,
          ← Nat.add_assoc a b 1, Nat.add_assoc (a + b) 1 1]
    rwa [← heq]
  exact Nat.le_of_succ_le_succ (Nat.le_trans (Nat.le_succ (a + b + 1)) h1)

/-!
## Part 1: Ternary Minimax Values, List Aggregators, & Contraction-Toward-Zero (`≤₀`)
-/

/-- Exact ternary zero-sum game-theoretic value (`-1`, `0`, `+1`). -/
inductive GameVal where
  | blackWin  -- -1
  | draw      --  0
  | whiteWin  -- +1
  deriving DecidableEq, Repr, BEq

namespace GameVal

/-- Color-negation involution on `{-1, 0, +1}`. -/
def neg : GameVal → GameVal
  | .blackWin => .whiteWin
  | .draw     => .draw
  | .whiteWin => .blackWin

/-- Magnitude `|v| ∈ {0, 1}`. -/
def abs : GameVal → Nat
  | .draw     => 0
  | .blackWin => 1
  | .whiteWin => 1

/-- White-maximizing binary operator (`-1 < 0 < +1`), non-overlapping match (0 axioms). -/
def max (a b : GameVal) : GameVal :=
  match a with
  | .whiteWin => .whiteWin
  | .draw =>
      match b with
      | .whiteWin => .whiteWin
      | .draw     => .draw
      | .blackWin => .draw
  | .blackWin => b

/-- Black-minimizing binary operator (`-1 < 0 < +1`), non-overlapping match (0 axioms). -/
def min (a b : GameVal) : GameVal :=
  match a with
  | .blackWin => .blackWin
  | .draw =>
      match b with
      | .blackWin => .blackWin
      | .draw     => .draw
      | .whiteWin => .draw
  | .whiteWin => b

/-- Side-to-move binary optimizer (`max` for White, `min` for Black). -/
def bestFor : Color → GameVal → GameVal → GameVal
  | .white, a, b => max a b
  | .black, a, b => min a b

@[simp] theorem neg_neg (x : GameVal) : x.neg.neg = x := by
  cases x <;> rfl

@[simp] theorem neg_draw : GameVal.draw.neg = .draw := rfl
@[simp] theorem neg_whiteWin : GameVal.whiteWin.neg = .blackWin := rfl
@[simp] theorem neg_blackWin : GameVal.blackWin.neg = .whiteWin := rfl

theorem neg_eq_whiteWin_iff (x : GameVal) : x.neg = .whiteWin ↔ x = .blackWin := by
  cases x <;> simp [neg]

theorem neg_eq_blackWin_iff (x : GameVal) : x.neg = .blackWin ↔ x = .whiteWin := by
  cases x <;> simp [neg]

theorem neg_eq_draw_iff (x : GameVal) : x.neg = .draw ↔ x = .draw := by
  cases x <;> simp [neg]

theorem neg_max (a b : GameVal) : (max a b).neg = min a.neg b.neg := by
  cases a <;> cases b <;> rfl

theorem neg_min (a b : GameVal) : (min a b).neg = max a.neg b.neg := by
  cases a <;> cases b <;> rfl

theorem bestFor_neg (c : Color) (a b : GameVal) :
    (bestFor c a b).neg = bestFor c.flip a.neg b.neg := by
  cases c <;> cases a <;> cases b <;> rfl

/-- Core FIDE Art. 9.2.1+9.2.2 / 9.3.1+9.3.2 claim algebra:
    when both the mover (`c`) and responder (`c.flip`) may claim `.draw`,
    the value is identically `.draw` regardless of the continuation value `x`. -/
theorem bestFor_draw_flip_draw (c : Color) (x : GameVal) :
    bestFor c .draw (bestFor c.flip .draw x) = .draw := by
  cases c <;> cases x <;> rfl

theorem max_eq_whiteWin_iff (a b : GameVal) :
    max a b = .whiteWin ↔ a = .whiteWin ∨ b = .whiteWin := by
  cases a <;> cases b <;> simp [max]

theorem max_eq_blackWin_iff (a b : GameVal) :
    max a b = .blackWin ↔ a = .blackWin ∧ b = .blackWin := by
  cases a <;> cases b <;> simp [max]

theorem min_eq_blackWin_iff (a b : GameVal) :
    min a b = .blackWin ↔ a = .blackWin ∨ b = .blackWin := by
  cases a <;> cases b <;> simp [min]

theorem min_eq_whiteWin_iff (a b : GameVal) :
    min a b = .whiteWin ↔ a = .whiteWin ∧ b = .whiteWin := by
  cases a <;> cases b <;> simp [min]

/-- Contraction-toward-zero partial order `x ≤₀ y` (flat Scott domain order on `{-1, 0, +1}`):
    `0 ≤₀ +1` and `0 ≤₀ -1`, while `+1` and `-1` are incomparable. -/
def ContractLe (x y : GameVal) : Prop :=
  x = .draw ∨ x = y

instance instDecidableContractLe (x y : GameVal) : Decidable (ContractLe x y) :=
  inferInstanceAs (Decidable (x = .draw ∨ x = y))

theorem ContractLe.refl (x : GameVal) : ContractLe x x :=
  Or.inr rfl

theorem ContractLe.draw_left (y : GameVal) : ContractLe .draw y :=
  Or.inl rfl

theorem ContractLe.trans {x y z : GameVal} (hxy : ContractLe x y) (hyz : ContractLe y z) :
    ContractLe x z := by
  rcases hxy with rfl | rfl
  · exact Or.inl rfl
  · exact hyz

theorem ContractLe.antisymm {x y : GameVal} (hxy : ContractLe x y) (hyx : ContractLe y x) :
    x = y := by
  cases x <;> cases y <;> simp [ContractLe] at hxy hyx <;> rfl

theorem ContractLe.neg {x y : GameVal} (h : ContractLe x y) : ContractLe x.neg y.neg := by
  rcases h with rfl | rfl
  · exact Or.inl rfl
  · exact Or.inr rfl

theorem contractLe_iff_wins (x y : GameVal) :
    ContractLe x y ↔ (x = .whiteWin → y = .whiteWin) ∧ (x = .blackWin → y = .blackWin) := by
  cases x <;> cases y <;> simp [ContractLe]

/-- Exact equivalence with the magnitude + nonzero-preservation characterization:
    `ContractLe x y ↔ x.abs ≤ y.abs ∧ (x ≠ .draw → x = y)`. -/
theorem contractLe_iff_abs_and_eq (x y : GameVal) :
    ContractLe x y ↔ x.abs ≤ y.abs ∧ (x ≠ .draw → x = y) := by
  constructor
  · rintro (rfl | rfl)
    · exact ⟨Nat.zero_le _, fun h => False.elim (h rfl)⟩
    · exact ⟨Nat.le_refl _, fun _ => rfl⟩
  · rintro ⟨_, hne⟩
    cases x with
    | draw => exact Or.inl rfl
    | whiteWin => exact Or.inr (hne (fun h => by cases h))
    | blackWin => exact Or.inr (hne (fun h => by cases h))

theorem contractLe_whiteWin {x y : GameVal} (h : ContractLe x y) (hx : x = .whiteWin) :
    y = .whiteWin :=
  ((contractLe_iff_wins x y).mp h).1 hx

theorem contractLe_blackWin {x y : GameVal} (h : ContractLe x y) (hx : x = .blackWin) :
    y = .blackWin :=
  ((contractLe_iff_wins x y).mp h).2 hx

theorem contractLe_eq_draw_of_right_draw {x : GameVal} (h : ContractLe x .draw) :
    x = .draw := by
  cases x <;> simp [ContractLe] at h <;> rfl

/-- White's minimax list aggregator (empty move list = stalemate = `.draw`), non-overlapping (0 axioms). -/
def bestWhite : List GameVal → GameVal
  | []             => .draw
  | x :: []        => x
  | x :: y :: rest => max x (bestWhite (y :: rest))

/-- Black's minimax list aggregator (empty move list = stalemate = `.draw`), non-overlapping (0 axioms). -/
def bestBlack : List GameVal → GameVal
  | []             => .draw
  | x :: []        => x
  | x :: y :: rest => min x (bestBlack (y :: rest))

/-- Side-to-move minimax list aggregator. -/
def bestList : Color → List GameVal → GameVal
  | .white, l => bestWhite l
  | .black, l => bestBlack l

theorem bestWhite_eq_whiteWin_iff (l : List GameVal) :
    bestWhite l = .whiteWin ↔ .whiteWin ∈ l := by
  match l with
  | [] => simp [bestWhite]
  | [x] => simp [bestWhite, eq_comm]
  | x :: y :: rest =>
    simp only [bestWhite, max_eq_whiteWin_iff, bestWhite_eq_whiteWin_iff (y :: rest),
      List.mem_cons]
    constructor
    · rintro (h | h)
      · exact Or.inl h.symm
      · exact Or.inr h
    · rintro (h | h)
      · exact Or.inl h.symm
      · exact Or.inr h

theorem bestWhite_eq_blackWin_iff (l : List GameVal) (hne : l ≠ []) :
    bestWhite l = .blackWin ↔ ∀ x ∈ l, x = .blackWin := by
  match l with
  | [] => exact absurd rfl hne
  | [x] => simp [bestWhite]
  | x :: y :: rest =>
    have hne' : y :: rest ≠ [] := by intro h; cases h
    simp only [bestWhite, max_eq_blackWin_iff, bestWhite_eq_blackWin_iff (y :: rest) hne',
      List.mem_cons]
    constructor
    · rintro ⟨hx, hrest⟩ z (rfl | hz)
      · exact hx
      · exact hrest z hz
    · intro hall
      exact ⟨hall x (Or.inl rfl), fun z hz => hall z (Or.inr hz)⟩

theorem bestWhite_map_neg (l : List GameVal) :
    bestWhite (l.map neg) = (bestBlack l).neg := by
  match l with
  | [] => rfl
  | [x] => rfl
  | x :: y :: rest =>
    simp only [List.map_cons, bestWhite, bestBlack, neg_min]
    rw [← bestWhite_map_neg (y :: rest)]
    rfl

theorem bestBlack_map_neg (l : List GameVal) :
    bestBlack (l.map neg) = (bestWhite l).neg := by
  have h := bestWhite_map_neg (l.map neg)
  have hmap : ∀ xs : List GameVal, (xs.map neg).map neg = xs := by
    intro xs
    induction xs with
    | nil => rfl
    | cons a t ih => simp [ih]
  rw [hmap l] at h
  have h2 := congrArg neg h
  simpa using h2.symm

theorem bestList_flip_map_neg (c : Color) (l : List GameVal) :
    bestList c.flip (l.map neg) = (bestList c l).neg := by
  cases c with
  | white => exact bestBlack_map_neg l
  | black => exact bestWhite_map_neg l

theorem bestBlack_eq_blackWin_iff (l : List GameVal) :
    bestBlack l = .blackWin ↔ .blackWin ∈ l := by
  have h := bestWhite_eq_whiteWin_iff (l.map neg)
  rw [bestWhite_map_neg, neg_eq_whiteWin_iff] at h
  rw [h]
  constructor
  · intro hm
    rcases List.mem_map.mp hm with ⟨x, hx, hneg⟩
    have hx' : x = .blackWin := (neg_eq_whiteWin_iff x).mp hneg
    rwa [← hx']
  · intro hm
    exact List.mem_map.mpr ⟨.blackWin, hm, rfl⟩

theorem bestBlack_eq_whiteWin_iff (l : List GameVal) (hne : l ≠ []) :
    bestBlack l = .whiteWin ↔ ∀ x ∈ l, x = .whiteWin := by
  have hne' : l.map neg ≠ [] := by cases l with | nil => exact absurd rfl hne | cons _ _ => simp
  have h := bestWhite_eq_blackWin_iff (l.map neg) hne'
  rw [bestWhite_map_neg, neg_eq_blackWin_iff] at h
  rw [h]
  constructor
  · intro hall x hx
    exact (neg_eq_blackWin_iff x).mp (hall x.neg (List.mem_map.mpr ⟨x, hx, rfl⟩))
  · intro hall y hy
    rcases List.mem_map.mp hy with ⟨x, hx, rfl⟩
    rw [hall x hx]; rfl

/-- `bestWhite` depends only on the set of values occurring in the list (order-independent). -/
theorem bestWhite_mem_congr {l₁ l₂ : List GameVal} (h : ∀ x, x ∈ l₁ ↔ x ∈ l₂) :
    bestWhite l₁ = bestWhite l₂ := by
  have hne : l₁ = [] ↔ l₂ = [] := by
    constructor
    · intro h1; subst h1
      cases l₂ with
      | nil => rfl
      | cons a _ => exact False.elim ((h a).mpr List.mem_cons_self |> List.not_mem_nil)
    · intro h2; subst h2
      cases l₁ with
      | nil => rfl
      | cons a _ => exact False.elim ((h a).mp List.mem_cons_self |> List.not_mem_nil)
  cases h1 : bestWhite l₁ with
  | whiteWin =>
    have hw1 : .whiteWin ∈ l₁ := (bestWhite_eq_whiteWin_iff l₁).mp h1
    exact ((bestWhite_eq_whiteWin_iff l₂).mpr ((h .whiteWin).mp hw1)).symm
  | blackWin =>
    have hne1 : l₁ ≠ [] := by intro he; rw [he] at h1; cases h1
    have hne2 : l₂ ≠ [] := fun he => hne1 (hne.mpr he)
    have hall1 := (bestWhite_eq_blackWin_iff l₁ hne1).mp h1
    have hall2 : ∀ x ∈ l₂, x = .blackWin := fun x hx => hall1 x ((h x).mpr hx)
    exact ((bestWhite_eq_blackWin_iff l₂ hne2).mpr hall2).symm
  | draw =>
    cases h2 : bestWhite l₂ with
    | draw => rfl
    | whiteWin =>
      have hw1 : .whiteWin ∈ l₁ := (h .whiteWin).mpr ((bestWhite_eq_whiteWin_iff l₂).mp h2)
      have := (bestWhite_eq_whiteWin_iff l₁).mpr hw1
      rw [h1] at this; cases this
    | blackWin =>
      have hne2 : l₂ ≠ [] := by intro he; rw [he] at h2; cases h2
      have hne1 : l₁ ≠ [] := fun he => hne2 (hne.mp he)
      have hall2 := (bestWhite_eq_blackWin_iff l₂ hne2).mp h2
      have hall1 : ∀ x ∈ l₁, x = .blackWin := fun x hx => hall2 x ((h x).mp hx)
      have := (bestWhite_eq_blackWin_iff l₁ hne1).mpr hall1
      rw [h1] at this; cases this

theorem bestBlack_mem_congr {l₁ l₂ : List GameVal} (h : ∀ x, x ∈ l₁ ↔ x ∈ l₂) :
    bestBlack l₁ = bestBlack l₂ := by
  have hneg : ∀ x, x ∈ l₁.map neg ↔ x ∈ l₂.map neg := by
    intro x
    constructor
    · intro hm
      rcases List.mem_map.mp hm with ⟨a, ha, rfl⟩
      exact List.mem_map.mpr ⟨a, (h a).mp ha, rfl⟩
    · intro hm
      rcases List.mem_map.mp hm with ⟨a, ha, rfl⟩
      exact List.mem_map.mpr ⟨a, (h a).mpr ha, rfl⟩
  have hw := bestWhite_mem_congr hneg
  rw [bestWhite_map_neg, bestWhite_map_neg] at hw
  have h2 := congrArg neg hw
  simpa using h2

theorem bestList_mem_congr (c : Color) {l₁ l₂ : List GameVal} (h : ∀ x, x ∈ l₁ ↔ x ∈ l₂) :
    bestList c l₁ = bestList c l₂ := by
  cases c with
  | white => exact bestWhite_mem_congr h
  | black => exact bestBlack_mem_congr h

/-- Pointwise `ContractLe` monotonicity of `bestList`. -/
theorem bestList_contractLe {α : Type} (c : Color) (xs : List α) (f g : α → GameVal)
    (h : ∀ x ∈ xs, ContractLe (f x) (g x)) :
    ContractLe (bestList c (xs.map f)) (bestList c (xs.map g)) := by
  rw [contractLe_iff_wins]
  cases xs with
  | nil =>
    cases c <;> simp [bestList, bestWhite, bestBlack]
  | cons a rest =>
    have hne_f : (a :: rest).map f ≠ [] := by simp
    have hne_g : (a :: rest).map g ≠ [] := by simp
    cases c with
    | white =>
      constructor
      · intro hw
        rcases List.mem_map.mp ((bestWhite_eq_whiteWin_iff _).mp hw) with ⟨x, hx, hfx⟩
        have hgx := contractLe_whiteWin (h x hx) hfx
        exact (bestWhite_eq_whiteWin_iff _).mpr (List.mem_map.mpr ⟨x, hx, hgx⟩)
      · intro hb
        have hall := (bestWhite_eq_blackWin_iff _ hne_f).mp hb
        refine (bestWhite_eq_blackWin_iff _ hne_g).mpr ?_
        intro y hy
        rcases List.mem_map.mp hy with ⟨x, hx, rfl⟩
        exact contractLe_blackWin (h x hx) (hall (f x) (List.mem_map.mpr ⟨x, hx, rfl⟩))
    | black =>
      constructor
      · intro hw
        have hall := (bestBlack_eq_whiteWin_iff _ hne_f).mp hw
        refine (bestBlack_eq_whiteWin_iff _ hne_g).mpr ?_
        intro y hy
        rcases List.mem_map.mp hy with ⟨x, hx, rfl⟩
        exact contractLe_whiteWin (h x hx) (hall (f x) (List.mem_map.mpr ⟨x, hx, rfl⟩))
      · intro hb
        rcases List.mem_map.mp ((bestBlack_eq_blackWin_iff _).mp hb) with ⟨x, hx, hfx⟩
        have hgx := contractLe_blackWin (h x hx) hfx
        exact (bestBlack_eq_blackWin_iff _).mpr (List.mem_map.mpr ⟨x, hx, hgx⟩)

end GameVal

/-!
## Part 2: Finite Epoch-Graded Two-Player Games (`EpochGame`) & Color-Flip Duality
-/

/-- Abstract finite-branching two-player zero-sum perfect-information game with a
    bounded irreversible progress measure `rank : V → Nat` (bounded epochs, matching
    `progressNat` / `chessPsi` in full FIDE chess).

    Each element `(isReset, v') ∈ moves v` represents a legal transition from `v` to `v'`
    that resets the halfmove quiet clock iff `isReset = true` (pawn move or capture).
    Quiet transitions preserve `rank`; reset transitions strictly increase `rank`. -/
structure EpochGame (V : Type) [DecidableEq V] where
  /-- Finite list of legal outgoing moves `(isReset, nextState)` from `v`. -/
  moves : V → List (Bool × V)
  /-- Side to move at `v`. -/
  turn : V → Color
  /-- White-delivered checkmate (`+1`; Black is to move and checkmated). -/
  isMateW : V → Bool
  /-- Black-delivered checkmate (`-1`; White is to move and checkmated). -/
  isMateB : V → Bool
  /-- Positional automatic draw (stalemate or FIDE Art. 5.2.2 dead position; `0`). -/
  isDrawPos : V → Bool
  /-- Irreversible epoch rank (`progressNat` / M8 Lemma 3.1 `Ψ`), bounded by `maxRank`. -/
  rank : V → Nat
  maxRank : Nat
  rank_le : ∀ v, rank v ≤ maxRank
  /-- Side to move strictly alternates on every legal transition. -/
  step_turn : ∀ {v r v'}, (r, v') ∈ moves v → turn v' = (turn v).flip
  /-- Quiet transitions preserve `rank`. -/
  step_rank_quiet : ∀ {v v'}, (false, v') ∈ moves v → rank v' = rank v
  /-- Reset transitions strictly increase `rank`. -/
  step_rank_reset : ∀ {v v'}, (true, v') ∈ moves v → rank v < rank v'
  /-- White checkmate and Black checkmate are mutually exclusive. -/
  mate_disjoint : ∀ v, ¬ (isMateW v = true ∧ isMateB v = true)
  /-- Checkmates have no outgoing legal moves. -/
  mateW_no_moves : ∀ v, isMateW v = true → moves v = []
  mateB_no_moves : ∀ v, isMateB v = true → moves v = []

namespace EpochGame

variable {V : Type} [DecidableEq V] (G : EpochGame V)

/-- Direct structural bridge instantiating Wave-4's `FideEpochVacuity.EpochGraph`
    from any 2-player `EpochGame`, importing `cycle_hasReset_false` and
    `disjoint_across_reset` verbatim. -/
def toEpochGraph : FideEpochVacuity.EpochGraph V (Bool × V) Nat where
  Step u e v := e ∈ G.moves u ∧ e.2 = v
  isReset e := e.1
  rank := G.rank
  lt := (· < ·)
  lt_irrefl := Nat.lt_irrefl
  lt_trans := Nat.lt_trans
  step_rank_le := fun {u e v} ⟨he, hv⟩ => by
    subst hv
    cases hr : e.1 with
    | false =>
      have he' : (false, e.2) ∈ G.moves u := by rwa [← hr]
      exact Or.inl (G.step_rank_quiet he').symm
    | true =>
      have he' : (true, e.2) ∈ G.moves u := by rwa [← hr]
      exact Or.inr (G.step_rank_reset he')
  step_rank_reset := fun {u e v} ⟨he, hv⟩ hres => by
    subst hv
    have he' : (true, e.2) ∈ G.moves u := by rwa [← hres]
    exact G.step_rank_reset he'

/-- Color-flipped game swapping White and Black roles (`turn`, `isMateW ↔ isMateB`)
    while preserving `moves`, `isDrawPos`, and `rank`. -/
def flipColor : EpochGame V where
  moves := G.moves
  turn v := (G.turn v).flip
  isMateW := G.isMateB
  isMateB := G.isMateW
  isDrawPos := G.isDrawPos
  rank := G.rank
  maxRank := G.maxRank
  rank_le := G.rank_le
  step_turn := fun h => by
    rw [G.step_turn h]
  step_rank_quiet := G.step_rank_quiet
  step_rank_reset := G.step_rank_reset
  mate_disjoint := fun v ⟨h1, h2⟩ => G.mate_disjoint v ⟨h2, h1⟩
  mateW_no_moves := G.mateB_no_moves
  mateB_no_moves := G.mateW_no_moves

/-- Single-`Nat` strict lexicographic measure `(maxRank - rank v) * (K + 1) + (K - hm)`
    certifying finite-horizon termination of EVERY legal play under quiet-clock cap `K`. -/
def measure (K : Nat) (v : V) (hm : Nat) : Nat :=
  (G.maxRank - G.rank v) * (K + 1) + (K - hm)

theorem measure_pos_of_lt (K : Nat) (v : V) {hm : Nat} (h : hm < K) :
    0 < G.measure K v hm := by
  unfold measure
  exact Nat.lt_of_lt_of_le (Nat.sub_pos_of_lt h) (Nat.le_add_left _ _)

/-- Every legal move from `hm < K` strictly decreases `measure K`. -/
theorem measure_step_lt {K : Nat} {v v' : V} {r : Bool} {hm : Nat}
    (hhm : hm < K) (hstep : (r, v') ∈ G.moves v) :
    G.measure K v' (if r then 0 else hm + 1) < G.measure K v hm := by
  unfold measure
  cases r with
  | false =>
    have hr := G.step_rank_quiet hstep
    simp only [Bool.false_eq_true, ↓reduceIte, hr]
    exact Nat.add_lt_add_left (Nat.sub_lt_sub_left hhm (Nat.lt_succ_self hm)) _
  | true =>
    have hlt := G.step_rank_reset hstep
    have hle := G.rank_le v'
    simp only [↓reduceIte, Nat.sub_zero]
    have hsub : G.maxRank - G.rank v' < G.maxRank - G.rank v :=
      nat_sub_add_one_le hlt hle
    exact Nat.lt_of_lt_of_le (nat_mul_add_lt_of_lt hsub (Nat.lt_succ_self K)) (Nat.le_add_right _ _)

theorem measure_mono_clock {K : Nat} {v : V} {hm₁ hm₂ : Nat} (h : hm₁ ≤ hm₂) :
    G.measure K v hm₂ ≤ G.measure K v hm₁ := by
  unfold measure
  exact Nat.add_le_add_left (Nat.sub_le_sub_left h K) _

theorem measure_mono_cap {K₁ K₂ : Nat} (hK : K₁ ≤ K₂) (v : V) (hm : Nat) :
    G.measure K₁ v hm ≤ G.measure K₂ v hm := by
  unfold measure
  have h1 : (G.maxRank - G.rank v) * (K₁ + 1) ≤ (G.maxRank - G.rank v) * (K₂ + 1) :=
    Nat.mul_le_mul_left _ (Nat.add_le_add_right hK 1)
  exact Nat.add_le_add h1 (Nat.sub_le_sub_right hK hm)

/-- Cooperative reachability along legal transitions (used for Gate-4 separation
    of cooperative vs adversarial `s0 ⇝ τ(s0)` reachability). -/
inductive Reach : V → V → Prop where
  | refl (v : V) : Reach v v
  | step {u v w : V} (r : Bool) : (r, v) ∈ G.moves u → Reach v w → Reach u w

/-!
## Part 3: Exact FIDE Minimax Semantics
(General Draw-Truncation Rules, Mandatory `(K, k)`, Epoch-History Equivalence, & Claimable Rules)
-/

/-- `k`-fold repetition trigger on full prior history `hist`:
    `hitRep none v hist = false` (`k = ∞`, disabled);
    `hitRep (some k) v hist = true` iff `1 + hist.count v ≥ k` (including current visit to `v`). -/
def hitRep (kRep : Option Nat) (v : V) (hist : List V) : Bool :=
  match kRep with
  | none => false
  | some k => decide (k ≤ 1 + hist.count v)

/-- Ordering on optional repetition caps (`some k₁` is stricter than or equal to `some k₂`
    when `k₁ ≤ k₂`, and every finite `some k` is stricter than `none = ∞`). -/
def RepStricter : Option Nat → Option Nat → Prop
  | _, none => True
  | some k₁, some k₂ => k₁ ≤ k₂
  | none, some _ => False

/-- `k`-fold repetition trigger lifted to a `valDraw` predicate `(v, hm, hist) ↦ Bool`. -/
def repDraw (kRep : Option Nat) (v : V) (_hm : Nat) (hist : List V) : Bool :=
  hitRep kRep v hist

theorem hitRep_mono {k₁ k₂ : Option Nat} (h : RepStricter k₁ k₂) (v : V) (hist : List V) :
    hitRep k₂ v hist = true → hitRep k₁ v hist = true := by
  cases k₁ <;> cases k₂ <;> simp [RepStricter, hitRep] at h ⊢
  exact Nat.le_trans h

/-- Fuel-indexed exact minimax evaluator under quiet-clock cap `K` (with exact FIDE Art. 9.6.2
    checkmate precedence on ply `K`!) and an arbitrary non-mate draw-truncation rule `D`.
    Maintains the FULL game history `hist` without clearing on reset. -/
def valDrawFuel (K : Nat) (D : V → Nat → List V → Bool) :
    Nat → V → Nat → List V → GameVal
  | fuel, v, hm, hist =>
      if G.isMateW v then .whiteWin
      else if G.isMateB v then .blackWin
      else if G.isDrawPos v then .draw
      else if K ≤ hm then .draw
      else if D v hm hist then .draw
      else
        match fuel with
        | 0 => .draw
        | fuel' + 1 =>
            GameVal.bestList (G.turn v) ((G.moves v).map (fun e =>
              let hm' := if e.1 then 0 else hm + 1
              valDrawFuel K D fuel' e.2 hm' (v :: hist)))

/-- Exact minimax value under quiet-clock cap `K` and draw-truncation rule `D`. -/
def valDraw (K : Nat) (D : V → Nat → List V → Bool) (v : V) (hm : Nat) (hist : List V) : GameVal :=
  G.valDrawFuel K D (G.measure K v hm) v hm hist

/-- Fuel independence: any `fuel ≥ G.measure K v hm` gives the exact same value. -/
theorem valDrawFuel_eq_of_ge (K : Nat) (D : V → Nat → List V → Bool) :
    ∀ (f₁ f₂ : Nat) (v : V) (hm : Nat) (hist : List V),
      G.measure K v hm ≤ f₁ → G.measure K v hm ≤ f₂ →
      G.valDrawFuel K D f₁ v hm hist = G.valDrawFuel K D f₂ v hm hist := by
  intro f₁
  induction f₁ with
  | zero =>
    intro f₂ v hm hist h₁ _
    have hge : K ≤ hm := nat_le_of_add_sub_eq_zero (Nat.eq_zero_of_le_zero h₁)
    unfold valDrawFuel
    simp [hge]
  | succ f₁' ih =>
    intro f₂ v hm hist h₁ h₂
    unfold valDrawFuel
    split
    · rfl
    split
    · rfl
    split
    · rfl
    split
    · rfl
    split
    · rfl
    · rename_i _ _ _ hnotK _
      have hhm : hm < K := Nat.lt_of_not_ge hnotK
      have hpos : 0 < G.measure K v hm := G.measure_pos_of_lt K v hhm
      cases f₂ with
      | zero => exact False.elim (Nat.not_lt_zero _ (Nat.lt_of_lt_of_le hpos h₂))
      | succ f₂' =>
        dsimp only
        congr 1
        apply List.map_congr_left
        intro e he
        have hlt := G.measure_step_lt hhm he
        exact ih f₂' e.2 (if e.1 then 0 else hm + 1) (v :: hist)
          (nat_le_of_lt_le_succ hlt h₁) (nat_le_of_lt_le_succ hlt h₂)

/-- Exact one-step unfolding equation for `valDrawFuel`. -/
theorem valDrawFuel_def (K : Nat) (D : V → Nat → List V → Bool)
    (fuel : Nat) (v : V) (hm : Nat) (hist : List V) :
    G.valDrawFuel K D fuel v hm hist =
      if G.isMateW v then .whiteWin
      else if G.isMateB v then .blackWin
      else if G.isDrawPos v then .draw
      else if K ≤ hm then .draw
      else if D v hm hist then .draw
      else
        match fuel with
        | 0 => .draw
        | fuel' + 1 =>
            GameVal.bestList (G.turn v) ((G.moves v).map (fun e =>
              let hm' := if e.1 then 0 else hm + 1
              G.valDrawFuel K D fuel' e.2 hm' (v :: hist))) := by
  cases fuel <;> rfl

/-- Exact fuel-free Bellman minimax recurrence for `valDraw`. -/
theorem valDraw_unfold (K : Nat) (D : V → Nat → List V → Bool)
    (v : V) (hm : Nat) (hist : List V) :
    G.valDraw K D v hm hist =
      if G.isMateW v then .whiteWin
      else if G.isMateB v then .blackWin
      else if G.isDrawPos v then .draw
      else if K ≤ hm then .draw
      else if D v hm hist then .draw
      else
        GameVal.bestList (G.turn v) ((G.moves v).map (fun e =>
          G.valDraw K D e.2 (if e.1 then 0 else hm + 1) (v :: hist))) := by
  change G.valDrawFuel K D (G.measure K v hm) v hm hist = _
  rw [G.valDrawFuel_def]
  split
  · rfl
  split
  · rfl
  split
  · rfl
  split
  · rfl
  split
  · rfl
  · rename_i _ _ _ hnotK _
    have hhm : hm < K := Nat.lt_of_not_ge hnotK
    have hpos : 0 < G.measure K v hm := G.measure_pos_of_lt K v hhm
    cases hmeas : G.measure K v hm with
    | zero => exact False.elim (Nat.lt_irrefl 0 (hmeas ▸ hpos))
    | succ m' =>
      dsimp only
      congr 1
      apply List.map_congr_left
      intro e he
      have hlt := G.measure_step_lt hhm he
      rw [hmeas] at hlt
      exact G.valDrawFuel_eq_of_ge K D m' (G.measure K e.2 (if e.1 then 0 else hm + 1))
        e.2 (if e.1 then 0 else hm + 1) (v :: hist) (Nat.le_of_lt_succ hlt) (Nat.le_refl _)

/-- Exact color-flip negation duality for `valDraw`. -/
theorem valDrawFuel_flipColor (K : Nat) (D : V → Nat → List V → Bool) :
    ∀ (fuel : Nat) (v : V) (hm : Nat) (hist : List V),
      G.flipColor.valDrawFuel K D fuel v hm hist = (G.valDrawFuel K D fuel v hm hist).neg := by
  intro fuel
  induction fuel with
  | zero =>
    intro v hm hist
    unfold valDrawFuel flipColor
    dsimp only
    by_cases hw : G.isMateW v = true
    · have hnb : G.isMateB v = false := by
        cases hb : G.isMateB v with
        | false => rfl
        | true => exact False.elim (G.mate_disjoint v ⟨hw, hb⟩)
      simp [hw, hnb]
    · by_cases hb : G.isMateB v = true
      · simp [hw, hb]
      · simp [hw, hb]
  | succ fuel' ih =>
    intro v hm hist
    unfold valDrawFuel flipColor
    dsimp only
    by_cases hw : G.isMateW v = true
    · have hnb : G.isMateB v = false := by
        cases hb : G.isMateB v with
        | false => rfl
        | true => exact False.elim (G.mate_disjoint v ⟨hw, hb⟩)
      simp [hw, hnb]
    · by_cases hb : G.isMateB v = true
      · simp [hw, hb]
      · simp [hw, hb]
        split
        · rfl
        split
        · rfl
        split
        · rfl
        · have hmap :
              (G.moves v).map (fun e =>
                G.flipColor.valDrawFuel K D fuel' e.2 (if e.1 then 0 else hm + 1) (v :: hist)) =
              ((G.moves v).map (fun e =>
                G.valDrawFuel K D fuel' e.2 (if e.1 then 0 else hm + 1) (v :: hist))).map GameVal.neg := by
            rw [List.map_map]
            apply List.map_congr_left
            intro e _
            exact ih e.2 (if e.1 then 0 else hm + 1) (v :: hist)
          change GameVal.bestList (G.turn v).flip
            ((G.moves v).map (fun e =>
              G.flipColor.valDrawFuel K D fuel' e.2 (if e.1 then 0 else hm + 1) (v :: hist))) = _
          rw [hmap, GameVal.bestList_flip_map_neg]

theorem valDraw_flipColor (K : Nat) (D : V → Nat → List V → Bool)
    (v : V) (hm : Nat) (hist : List V) :
    G.flipColor.valDraw K D v hm hist = (G.valDraw K D v hm hist).neg :=
  G.valDrawFuel_flipColor K D (G.measure K v hm) v hm hist

/-- **Theorem 1.1A (Universal Contraction-Toward-Zero for Nested Draw Rules):**
    Whenever `K₁ ≤ K₂` and `D₁` draws at least every history where `D₂` draws
    (`∀ v hm hist, D₂ v hm hist = true → D₁ v hm hist = true`), tightening from `(K₂, D₂)`
    to `(K₁, D₁)` ALWAYS contracts the minimax value toward `.draw` in `≤₀`:
    `ContractLe (valDraw G K₁ D₁ v hm hist) (valDraw G K₂ D₂ v hm hist)`. -/
theorem valDraw_contract_mono {K₁ K₂ : Nat} {D₁ D₂ : V → Nat → List V → Bool}
    (hK : K₁ ≤ K₂) (hD : ∀ v hm hist, D₂ v hm hist = true → D₁ v hm hist = true)
    (v : V) (hm : Nat) (hist : List V) :
    GameVal.ContractLe (G.valDraw K₁ D₁ v hm hist) (G.valDraw K₂ D₂ v hm hist) := by
  suffices aux : ∀ (m : Nat) (v : V) (hm : Nat) (hist : List V),
      G.measure K₁ v hm ≤ m →
      GameVal.ContractLe (G.valDraw K₁ D₁ v hm hist) (G.valDraw K₂ D₂ v hm hist) by
    exact aux (G.measure K₁ v hm) v hm hist (Nat.le_refl _)
  intro m
  induction m with
  | zero =>
    intro v hm hist hm0
    have hge : K₁ ≤ hm := nat_le_of_add_sub_eq_zero (Nat.eq_zero_of_le_zero hm0)
    rw [G.valDraw_unfold K₁ D₁, G.valDraw_unfold K₂ D₂]
    by_cases hw : G.isMateW v = true
    · simp [hw, GameVal.ContractLe.refl]
    · by_cases hb : G.isMateB v = true
      · simp [hw, hb, GameVal.ContractLe.refl]
      · by_cases hd : G.isDrawPos v = true
        · simp [hw, hb, hd, GameVal.ContractLe.refl]
        · simp [hw, hb, hd, hge, GameVal.ContractLe.draw_left]
  | succ m' ih =>
    intro v hm hist hle
    rw [G.valDraw_unfold K₁ D₁, G.valDraw_unfold K₂ D₂]
    by_cases hw : G.isMateW v = true
    · simp [hw, GameVal.ContractLe.refl]
    · by_cases hb : G.isMateB v = true
      · simp [hw, hb, GameVal.ContractLe.refl]
      · by_cases hd : G.isDrawPos v = true
        · simp [hw, hb, hd, GameVal.ContractLe.refl]
        · by_cases hK1 : K₁ ≤ hm
          · simp [hw, hb, hd, hK1, GameVal.ContractLe.draw_left]
          · have hhm : hm < K₁ := Nat.lt_of_not_ge hK1
            have hnotK2 : ¬ K₂ ≤ hm := Nat.not_le_of_gt (Nat.lt_of_lt_of_le hhm hK)
            by_cases hD1 : D₁ v hm hist = true
            · simp [hw, hb, hd, hK1, hD1, GameVal.ContractLe.draw_left]
            · have hD2 : D₂ v hm hist = false := by
                cases hd2 : D₂ v hm hist with
                | false => rfl
                | true => exact False.elim (hD1 (hD v hm hist hd2))
              simp only [hw, hb, hd, hK1, hnotK2, hD1, hD2, Bool.false_eq_true, ↓reduceIte]
              apply GameVal.bestList_contractLe
              intro e he
              have hlt := G.measure_step_lt hhm he
              exact ih e.2 (if e.1 then 0 else hm + 1) (v :: hist) (nat_le_of_lt_le_succ hlt hle)

/-- **Theorem 1.1B (Universal Sign-Invariance Across Arbitrary Non-Nested Draw Rules):**
    Even for completely non-nested draw-truncation rules `(K₁, D₁)` and `(K₂, D₂)`,
    it is mathematically IMPOSSIBLE to reverse `+1` into `-1` at the same state. -/
theorem valDraw_sign_invariance (K₁ K₂ : Nat) (D₁ D₂ : V → Nat → List V → Bool)
    (v : V) (hm : Nat) (hist : List V) :
    ¬ (G.valDraw K₁ D₁ v hm hist = .whiteWin ∧ G.valDraw K₂ D₂ v hm hist = .blackWin) := by
  rintro ⟨h1, h2⟩
  let Kmax := max K₁ K₂
  let D0 : V → Nat → List V → Bool := fun _ _ _ => false
  have hc1 : GameVal.ContractLe (G.valDraw K₁ D₁ v hm hist) (G.valDraw Kmax D0 v hm hist) :=
    G.valDraw_contract_mono (Nat.le_max_left K₁ K₂) (fun _ _ _ h => by cases h) v hm hist
  have hc2 : GameVal.ContractLe (G.valDraw K₂ D₂ v hm hist) (G.valDraw Kmax D0 v hm hist) :=
    G.valDraw_contract_mono (Nat.le_max_right K₁ K₂) (fun _ _ _ h => by cases h) v hm hist
  have hw := GameVal.contractLe_whiteWin hc1 h1
  have hb := GameVal.contractLe_blackWin hc2 h2
  rw [hw] at hb
  cases hb

/-- Mandatory FIDE `(K, kRep)` minimax value (exact FIDE Art. 9.6.2 checkmate precedence
    at ply `K`, full-game `k`-fold repetition `repDraw kRep`, `kRep = none` for `k = ∞`). -/
def valK (K : Nat) (kRep : Option Nat) (v : V) (hm : Nat) (hist : List V) : GameVal :=
  G.valDraw K (repDraw kRep) v hm hist

/-- Clock-only (`k = ∞`, no repetition draw) minimax value on `(v, hm)`. -/
def valNoRep (K : Nat) (v : V) (hm : Nat) : GameVal :=
  G.valK K none v hm []

theorem valK_flipColor (K : Nat) (kRep : Option Nat) (v : V) (hm : Nat) (hist : List V) :
    G.flipColor.valK K kRep v hm hist = (G.valK K kRep v hm hist).neg :=
  G.valDraw_flipColor K (repDraw kRep) v hm hist

theorem valNoRep_flipColor (K : Nat) (v : V) (hm : Nat) :
    G.flipColor.valNoRep K v hm = (G.valNoRep K v hm).neg :=
  G.valK_flipColor K none v hm []

/-- When `kRep = none` (no repetition draw rule), `valK` is completely history-independent. -/
theorem valK_none_hist_irrel (K : Nat) (v : V) (hm : Nat) (hist : List V) :
    G.valK K none v hm hist = G.valNoRep K v hm := by
  unfold valNoRep valK valDraw
  suffices aux : ∀ (fuel : Nat) (v : V) (hm : Nat) (h₁ h₂ : List V),
      G.valDrawFuel K (repDraw none) fuel v hm h₁ = G.valDrawFuel K (repDraw none) fuel v hm h₂ by
    exact aux (G.measure K v hm) v hm hist []
  intro fuel
  induction fuel with
  | zero =>
    intro v hm h₁ h₂
    unfold valDrawFuel repDraw hitRep
    simp
  | succ fuel' ih =>
    intro v hm h₁ h₂
    unfold valDrawFuel repDraw hitRep
    split
    · rfl
    split
    · rfl
    split
    · rfl
    split
    · rfl
    · simp only [Bool.false_eq_true, ↓reduceIte]
      congr 1
      apply List.map_congr_left
      intro e _
      exact ih e.2 (if e.1 then 0 else hm + 1) (v :: h₁) (v :: h₂)

/-- Exact Bellman unfolding for `valNoRep`. -/
theorem valNoRep_unfold (K : Nat) (v : V) (hm : Nat) :
    G.valNoRep K v hm =
      if G.isMateW v then .whiteWin
      else if G.isMateB v then .blackWin
      else if G.isDrawPos v then .draw
      else if K ≤ hm then .draw
      else
        GameVal.bestList (G.turn v) ((G.moves v).map (fun e =>
          G.valNoRep K e.2 (if e.1 then 0 else hm + 1))) := by
  unfold valNoRep valK
  rw [G.valDraw_unfold K (repDraw none) v hm []]
  simp only [repDraw, hitRep, Bool.false_eq_true, ↓reduceIte]
  split
  · rfl
  split
  · rfl
  split
  · rfl
  split
  · rfl
  · congr 1
    apply List.map_congr_left
    intro e _
    exact G.valK_none_hist_irrel K e.2 (if e.1 then 0 else hm + 1) [v]

/-- Clock-cap contraction (`K₁ ≤ K₂`) for mandatory `(K, kRep)`. -/
theorem valK_clock_cap_mono {K₁ K₂ : Nat} (hK : K₁ ≤ K₂) (kRep : Option Nat)
    (v : V) (hm : Nat) (hist : List V) :
    GameVal.ContractLe (G.valK K₁ kRep v hm hist) (G.valK K₂ kRep v hm hist) :=
  G.valDraw_contract_mono hK (fun _ _ _ h => h) v hm hist

/-- Repetition-cap contraction (`RepStricter k₁ k₂`) for mandatory `(K, kRep)`. -/
theorem valK_rep_mono (K : Nat) {k₁ k₂ : Option Nat} (hk : RepStricter k₁ k₂)
    (v : V) (hm : Nat) (hist : List V) :
    GameVal.ContractLe (G.valK K k₁ v hm hist) (G.valK K k₂ v hm hist) :=
  G.valDraw_contract_mono (Nat.le_refl K) (fun u _ hs h => hitRep_mono hk u hs h) v hm hist

/-- **Clock Monotonicity Lemma (`valNoRep`):**
    A smaller halfmove clock `hm₁ ≤ hm₂` is strictly at least as favorable to the winning side
    (`ContractLe (valNoRep K v hm₂) (valNoRep K v hm₁)`). -/
theorem valNoRep_clock_mono (K : Nat) {hm₁ hm₂ : Nat} (hhm : hm₁ ≤ hm₂) (v : V) :
    GameVal.ContractLe (G.valNoRep K v hm₂) (G.valNoRep K v hm₁) := by
  suffices aux : ∀ (m : Nat) (v : V) (hm₁ hm₂ : Nat),
      hm₁ ≤ hm₂ → G.measure K v hm₂ ≤ m →
      GameVal.ContractLe (G.valNoRep K v hm₂) (G.valNoRep K v hm₁) by
    exact aux (G.measure K v hm₂) v hm₁ hm₂ hhm (Nat.le_refl _)
  intro m
  induction m with
  | zero =>
    intro v hm₁ hm₂ _ hm0
    have hge : K ≤ hm₂ := nat_le_of_add_sub_eq_zero (Nat.eq_zero_of_le_zero hm0)
    rw [G.valNoRep_unfold K v hm₂, G.valNoRep_unfold K v hm₁]
    by_cases hw : G.isMateW v = true
    · simp [hw, GameVal.ContractLe.refl]
    · by_cases hb : G.isMateB v = true
      · simp [hw, hb, GameVal.ContractLe.refl]
      · by_cases hd : G.isDrawPos v = true
        · simp [hw, hb, hd, GameVal.ContractLe.refl]
        · simp [hw, hb, hd, hge, GameVal.ContractLe.draw_left]
  | succ m' ih =>
    intro v hm₁ hm₂ hle hmeas
    rw [G.valNoRep_unfold K v hm₂, G.valNoRep_unfold K v hm₁]
    by_cases hw : G.isMateW v = true
    · simp [hw, GameVal.ContractLe.refl]
    · by_cases hb : G.isMateB v = true
      · simp [hw, hb, GameVal.ContractLe.refl]
      · by_cases hd : G.isDrawPos v = true
        · simp [hw, hb, hd, GameVal.ContractLe.refl]
        · by_cases hK2 : K ≤ hm₂
          · simp [hw, hb, hd, hK2, GameVal.ContractLe.draw_left]
          · have hlt2 : hm₂ < K := Nat.lt_of_not_ge hK2
            have hnotK1 : ¬ K ≤ hm₁ := Nat.not_le_of_gt (Nat.lt_of_le_of_lt hle hlt2)
            simp only [hw, hb, hd, hK2, hnotK1, Bool.false_eq_true, ↓reduceIte]
            apply GameVal.bestList_contractLe
            intro e he
            have hstep_lt := G.measure_step_lt hlt2 he
            cases hr : e.1 with
            | true =>
              simp only [↓reduceIte]
              exact GameVal.ContractLe.refl _
            | false =>
              simp only [Bool.false_eq_true, ↓reduceIte]
              rw [hr] at hstep_lt
              simp only [Bool.false_eq_true, ↓reduceIte] at hstep_lt
              exact ih e.2 (hm₁ + 1) (hm₂ + 1) (Nat.add_le_add_right hle 1)
                (nat_le_of_lt_le_succ hstep_lt hmeas)

/-!
### Part 3B: Exact Equivalence Between Full-Game History (`valK`) & Epoch-Cleared History (`valKEpoch`)
-/

/-- Epoch-local variant of `valK` that clears repetition history to `[]` on every reset move. -/
def valKEpochFuel (K : Nat) (kRep : Option Nat) :
    Nat → V → Nat → List V → GameVal
  | fuel, v, hm, hist =>
      if G.isMateW v then .whiteWin
      else if G.isMateB v then .blackWin
      else if G.isDrawPos v then .draw
      else if K ≤ hm then .draw
      else if hitRep kRep v hist then .draw
      else
        match fuel with
        | 0 => .draw
        | fuel' + 1 =>
            GameVal.bestList (G.turn v) ((G.moves v).map (fun e =>
              let hm' := if e.1 then 0 else hm + 1
              let hist' := if e.1 then [] else v :: hist
              valKEpochFuel K kRep fuel' e.2 hm' hist'))

def valKEpoch (K : Nat) (kRep : Option Nat) (v : V) (hm : Nat) (hist : List V) : GameVal :=
  G.valKEpochFuel K kRep (G.measure K v hm) v hm hist

private theorem count_filter_rank_eq (v : V) (l : List V) :
    (l.filter (fun u => decide (G.rank u = G.rank v))).count v = l.count v := by
  induction l with
  | nil => rfl
  | cons a t ih =>
    by_cases hav : a = v
    · subst hav
      simp [ih]
    · by_cases hr : G.rank a = G.rank v
      · simp [hr, List.count_cons, beq_false_of_ne hav, ih]
      · simp [hr, List.count_cons, beq_false_of_ne hav, ih]

private theorem filter_rank_eq_nil_of_lt (r : Nat) (l : List V) (h : ∀ u ∈ l, G.rank u < r) :
    l.filter (fun u => decide (G.rank u = r)) = [] := by
  induction l with
  | nil => rfl
  | cons a t ih =>
    have ha : G.rank a < r := h a List.mem_cons_self
    have hne : ¬ G.rank a = r := Nat.ne_of_lt ha
    simp only [List.filter_cons, decide_eq_false hne]
    exact ih (fun u hu => h u (List.mem_cons_of_mem a hu))

/-- Because `rank` strictly increases across every reset, full-game repetition counting (`valK`)
    and epoch-cleared repetition counting (`valKEpoch`) agree identically whenever every prior
    state in `fullHist` has `rank ≤ rank v`. -/
theorem valK_eq_valKEpoch_of_rank_le (K : Nat) (kRep : Option Nat) (v : V) (hm : Nat)
    (fullHist : List V) (hrank : ∀ u ∈ fullHist, G.rank u ≤ G.rank v) :
    G.valK K kRep v hm fullHist =
      G.valKEpoch K kRep v hm (fullHist.filter (fun u => decide (G.rank u = G.rank v))) := by
  unfold valK valDraw valKEpoch
  suffices aux : ∀ (fuel : Nat) (v : V) (hm : Nat) (fullHist : List V),
      (∀ u ∈ fullHist, G.rank u ≤ G.rank v) →
      G.valDrawFuel K (repDraw kRep) fuel v hm fullHist =
        G.valKEpochFuel K kRep fuel v hm (fullHist.filter (fun u => decide (G.rank u = G.rank v))) by
    exact aux (G.measure K v hm) v hm fullHist hrank
  intro fuel
  induction fuel with
  | zero =>
    intro v hm fullHist _
    have hrep : hitRep kRep v (fullHist.filter (fun u => decide (G.rank u = G.rank v))) =
        hitRep kRep v fullHist := by
      cases kRep with
      | none => rfl
      | some k => simp [hitRep, G.count_filter_rank_eq]
    unfold valDrawFuel valKEpochFuel repDraw
    rw [hrep]
  | succ fuel' ih =>
    intro v hm fullHist hr
    have hrep : hitRep kRep v (fullHist.filter (fun u => decide (G.rank u = G.rank v))) =
        hitRep kRep v fullHist := by
      cases kRep with
      | none => rfl
      | some k => simp [hitRep, G.count_filter_rank_eq]
    unfold valDrawFuel valKEpochFuel
    change (if G.isMateW v then _ else if G.isMateB v then _ else if G.isDrawPos v then _
      else if K ≤ hm then _ else if hitRep kRep v fullHist then _ else _) = _
    rw [hrep]
    split
    · rfl
    split
    · rfl
    split
    · rfl
    split
    · rfl
    split
    · rfl
    · dsimp only
      congr 1
      apply List.map_congr_left
      intro e he
      cases hres : e.1 with
      | false =>
        have hq : G.rank e.2 = G.rank v := G.step_rank_quiet (by rwa [← hres])
        have hr' : ∀ u ∈ v :: fullHist, G.rank u ≤ G.rank e.2 := by
          intro u hu
          rcases List.mem_cons.mp hu with rfl | ht
          · rw [hq]; exact Nat.le_refl _
          · rw [hq]; exact hr u ht
        have hfilt : (v :: fullHist).filter (fun u => decide (G.rank u = G.rank e.2)) =
            v :: fullHist.filter (fun u => decide (G.rank u = G.rank v)) := by
          simp [hq]
        simp only [Bool.false_eq_true, ↓reduceIte]
        rw [ih e.2 (hm + 1) (v :: fullHist) hr', hfilt]
      | true =>
        have hlt : G.rank v < G.rank e.2 := G.step_rank_reset (by rwa [← hres])
        have hr_lt : ∀ u ∈ v :: fullHist, G.rank u < G.rank e.2 := by
          intro u hu
          rcases List.mem_cons.mp hu with rfl | ht
          · exact hlt
          · exact Nat.lt_of_le_of_lt (hr u ht) hlt
        have hr' : ∀ u ∈ v :: fullHist, G.rank u ≤ G.rank e.2 :=
          fun u hu => Nat.le_of_lt (hr_lt u hu)
        have hfilt : (v :: fullHist).filter (fun u => decide (G.rank u = G.rank e.2)) = [] :=
          G.filter_rank_eq_nil_of_lt (G.rank e.2) (v :: fullHist) hr_lt
        simp only [↓reduceIte]
        rw [ih e.2 0 (v :: fullHist) hr', hfilt]

/-- At any empty-history state (in particular any reset state `(v, 0, [])`),
    global full-game history `valK` and epoch-cleared `valKEpoch` are identically equal. -/
theorem valK_eq_valKEpoch_emptyHist (K : Nat) (kRep : Option Nat) (v : V) (hm : Nat) :
    G.valK K kRep v hm [] = G.valKEpoch K kRep v hm [] :=
  G.valK_eq_valKEpoch_of_rank_le K kRep v hm [] (fun _ h => by cases h)

/-!
### Part 3C: Claimable FIDE Rules (Responder-Only & Full FIDE Art. 9.2/9.3 Mover+Responder Claims)
-/

/-- Responder-only claimable `k`-fold repetition under mandatory clock cap `K`:
    when `hitRep kClaim v hist = true` at a non-terminal state, the player to move (`turn v`)
    may optionally claim `.draw` instead of playing a legal move. -/
def valClaimRespFuel (K : Nat) (kClaim : Option Nat) :
    Nat → V → Nat → List V → GameVal
  | fuel, v, hm, hist =>
      if G.isMateW v then .whiteWin
      else if G.isMateB v then .blackWin
      else if G.isDrawPos v then .draw
      else if K ≤ hm then .draw
      else
        match fuel with
        | 0 => .draw
        | fuel' + 1 =>
            let mval := GameVal.bestList (G.turn v) ((G.moves v).map (fun e =>
              let hm' := if e.1 then 0 else hm + 1
              valClaimRespFuel K kClaim fuel' e.2 hm' (v :: hist)))
            if hitRep kClaim v hist then
              GameVal.bestFor (G.turn v) .draw mval
            else
              mval

def valClaimResp (K : Nat) (kClaim : Option Nat) (v : V) (hm : Nat) (hist : List V) : GameVal :=
  G.valClaimRespFuel K kClaim (G.measure K v hm) v hm hist

theorem valClaimRespFuel_eq_of_ge (K : Nat) (kClaim : Option Nat) :
    ∀ (f₁ f₂ : Nat) (v : V) (hm : Nat) (hist : List V),
      G.measure K v hm ≤ f₁ → G.measure K v hm ≤ f₂ →
      G.valClaimRespFuel K kClaim f₁ v hm hist = G.valClaimRespFuel K kClaim f₂ v hm hist := by
  intro f₁
  induction f₁ with
  | zero =>
    intro f₂ v hm hist h₁ _
    have hge : K ≤ hm := nat_le_of_add_sub_eq_zero (Nat.eq_zero_of_le_zero h₁)
    unfold valClaimRespFuel
    simp [hge]
  | succ f₁' ih =>
    intro f₂ v hm hist h₁ h₂
    unfold valClaimRespFuel
    split
    · rfl
    split
    · rfl
    split
    · rfl
    split
    · rfl
    · rename_i _ _ _ hnotK
      have hhm : hm < K := Nat.lt_of_not_ge hnotK
      have hpos : 0 < G.measure K v hm := G.measure_pos_of_lt K v hhm
      cases f₂ with
      | zero => exact False.elim (Nat.not_lt_zero _ (Nat.lt_of_lt_of_le hpos h₂))
      | succ f₂' =>
        dsimp only
        have hmap :
            (G.moves v).map (fun e =>
              G.valClaimRespFuel K kClaim f₁' e.2 (if e.1 then 0 else hm + 1) (v :: hist)) =
            (G.moves v).map (fun e =>
              G.valClaimRespFuel K kClaim f₂' e.2 (if e.1 then 0 else hm + 1) (v :: hist)) := by
          apply List.map_congr_left
          intro e he
          have hlt := G.measure_step_lt hhm he
          exact ih f₂' e.2 (if e.1 then 0 else hm + 1) (v :: hist)
            (nat_le_of_lt_le_succ hlt h₁) (nat_le_of_lt_le_succ hlt h₂)
        rw [hmap]

/-- Three-way contraction sandwich for responder-only claimable `k`-fold repetition at EVERY
    history `(v, hm, hist)`:
    `valK K kClaim ≤₀ valClaimResp K kClaim ≤₀ valK K none`. -/
theorem valK_le_valClaimResp_le_valNoRep (K : Nat) (kClaim : Option Nat)
    (v : V) (hm : Nat) (hist : List V) :
    GameVal.ContractLe (G.valK K kClaim v hm hist) (G.valClaimResp K kClaim v hm hist) ∧
    GameVal.ContractLe (G.valClaimResp K kClaim v hm hist) (G.valK K none v hm hist) := by
  unfold valK valDraw valClaimResp
  suffices aux : ∀ (fuel : Nat) (v : V) (hm : Nat) (hist : List V),
      GameVal.ContractLe (G.valDrawFuel K (repDraw kClaim) fuel v hm hist)
                         (G.valClaimRespFuel K kClaim fuel v hm hist) ∧
      GameVal.ContractLe (G.valClaimRespFuel K kClaim fuel v hm hist)
                         (G.valDrawFuel K (repDraw none) fuel v hm hist) by
    exact aux (G.measure K v hm) v hm hist
  intro fuel
  induction fuel with
  | zero =>
    intro v hm hist
    unfold valDrawFuel valClaimRespFuel repDraw hitRep
    by_cases hw : G.isMateW v = true
    · simp [hw, GameVal.ContractLe.refl]
    · by_cases hb : G.isMateB v = true
      · simp [hw, hb, GameVal.ContractLe.refl]
      · by_cases hd : G.isDrawPos v = true
        · simp [hw, hb, hd, GameVal.ContractLe.refl]
        · by_cases hK : K ≤ hm
          · simp [hw, hb, hd, hK, GameVal.ContractLe.refl]
          · simp [hw, hb, hd, hK, GameVal.ContractLe.draw_left]
  | succ fuel' ih =>
    intro v hm hist
    unfold valDrawFuel valClaimRespFuel
    by_cases hw : G.isMateW v = true
    · simp [hw, GameVal.ContractLe.refl]
    · by_cases hb : G.isMateB v = true
      · simp [hw, hb, GameVal.ContractLe.refl]
      · by_cases hd : G.isDrawPos v = true
        · simp [hw, hb, hd, GameVal.ContractLe.refl]
        · by_cases hK : K ≤ hm
          · simp [hw, hb, hd, hK, GameVal.ContractLe.refl]
          · simp only [hw, hb, hd, hK, repDraw, Bool.false_eq_true, ↓reduceIte]
            have hleft_ch :
                GameVal.ContractLe
                  (GameVal.bestList (G.turn v) ((G.moves v).map (fun e =>
                    G.valDrawFuel K (repDraw kClaim) fuel' e.2 (if e.1 then 0 else hm + 1) (v :: hist))))
                  (GameVal.bestList (G.turn v) ((G.moves v).map (fun e =>
                    G.valClaimRespFuel K kClaim fuel' e.2 (if e.1 then 0 else hm + 1) (v :: hist)))) :=
              GameVal.bestList_contractLe _ _ _ _ (fun e _ =>
                (ih e.2 (if e.1 then 0 else hm + 1) (v :: hist)).1)
            have hright_ch :
                GameVal.ContractLe
                  (GameVal.bestList (G.turn v) ((G.moves v).map (fun e =>
                    G.valClaimRespFuel K kClaim fuel' e.2 (if e.1 then 0 else hm + 1) (v :: hist))))
                  (GameVal.bestList (G.turn v) ((G.moves v).map (fun e =>
                    G.valDrawFuel K (repDraw none) fuel' e.2 (if e.1 then 0 else hm + 1) (v :: hist)))) :=
              GameVal.bestList_contractLe _ _ _ _ (fun e _ =>
                (ih e.2 (if e.1 then 0 else hm + 1) (v :: hist)).2)
            constructor
            · by_cases hrep : hitRep kClaim v hist = true
              · simp [hrep, GameVal.ContractLe.draw_left]
              · simp [hrep, hleft_ch]
            · have hnone : hitRep none v hist = false := rfl
              simp only [hnone, Bool.false_eq_true, ↓reduceIte]
              by_cases hrep : hitRep kClaim v hist = true
              · simp only [hrep, ↓reduceIte]
                have hbest_le : ∀ (c : Color) (x : GameVal),
                    GameVal.ContractLe (GameVal.bestFor c .draw x) x := by
                  intro c x; cases c <;> cases x <;> simp [GameVal.bestFor, GameVal.max, GameVal.min, GameVal.ContractLe]
                exact GameVal.ContractLe.trans (hbest_le (G.turn v) _) hright_ch
              · simp only [hrep, Bool.false_eq_true, ↓reduceIte]
                exact hright_ch

/-- Trigger predicate for FIDE Art. 9.2 / 9.3 claimable draw (`K_claim`-ply OR `kClaim`-fold). -/
def claimTriggered (K_claim : Nat) (kClaim : Option Nat) (v : V) (hm : Nat) (hist : List V) : Bool :=
  decide (K_claim ≤ hm) || hitRep kClaim v hist

/-- Optional draw model with mandatory outer limits. The mover may take
    a draw on a qualifying non-mate, non-draw successor. The player to move
    may claim on arrival. No arbiter or written-move protocol is modeled. -/
def valClaimFullFuel (K_mand : Nat) (kMand : Option Nat) (K_claim : Nat) (kClaim : Option Nat) :
    Nat → V → Nat → List V → GameVal
  | fuel, v, hm, hist =>
      if G.isMateW v then .whiteWin
      else if G.isMateB v then .blackWin
      else if G.isDrawPos v then .draw
      else if K_mand ≤ hm then .draw
      else if hitRep kMand v hist then .draw
      else
        match fuel with
        | 0 => .draw
        | fuel' + 1 =>
            let mval := GameVal.bestList (G.turn v) ((G.moves v).map (fun e =>
              let hm' := if e.1 then 0 else hm + 1
              let hist' := v :: hist
              let child := valClaimFullFuel K_mand kMand K_claim kClaim fuel' e.2 hm' hist'
              if !G.isMateW e.2 && !G.isMateB e.2 && !G.isDrawPos e.2 &&
                 claimTriggered K_claim kClaim e.2 hm' hist' then
                GameVal.bestFor (G.turn v) .draw child
              else
                child))
            if claimTriggered K_claim kClaim v hm hist then
              GameVal.bestFor (G.turn v) .draw mval
            else
              mval

def valClaimFull (K_mand : Nat) (kMand : Option Nat) (K_claim : Nat) (kClaim : Option Nat)
    (v : V) (hm : Nat) (hist : List V) : GameVal :=
  G.valClaimFullFuel K_mand kMand K_claim kClaim (G.measure K_mand v hm) v hm hist

theorem valClaimFullFuel_eq_of_ge (K_mand : Nat) (kMand : Option Nat)
    (K_claim : Nat) (kClaim : Option Nat) :
    ∀ (f₁ f₂ : Nat) (v : V) (hm : Nat) (hist : List V),
      G.measure K_mand v hm ≤ f₁ → G.measure K_mand v hm ≤ f₂ →
      G.valClaimFullFuel K_mand kMand K_claim kClaim f₁ v hm hist =
      G.valClaimFullFuel K_mand kMand K_claim kClaim f₂ v hm hist := by
  intro f₁
  induction f₁ with
  | zero =>
    intro f₂ v hm hist h₁ _
    have hge : K_mand ≤ hm := nat_le_of_add_sub_eq_zero (Nat.eq_zero_of_le_zero h₁)
    unfold valClaimFullFuel
    simp [hge]
  | succ f₁' ih =>
    intro f₂ v hm hist h₁ h₂
    unfold valClaimFullFuel
    split
    · rfl
    split
    · rfl
    split
    · rfl
    split
    · rfl
    split
    · rfl
    · rename_i _ _ _ hnotK _
      have hhm : hm < K_mand := Nat.lt_of_not_ge hnotK
      have hpos : 0 < G.measure K_mand v hm := G.measure_pos_of_lt K_mand v hhm
      cases f₂ with
      | zero => exact False.elim (Nat.not_lt_zero _ (Nat.lt_of_lt_of_le hpos h₂))
      | succ f₂' =>
        dsimp only
        have hmap :
            (G.moves v).map (fun e =>
              let hm' := if e.1 then 0 else hm + 1
              let hist' := v :: hist
              let child := G.valClaimFullFuel K_mand kMand K_claim kClaim f₁' e.2 hm' hist'
              if !G.isMateW e.2 && !G.isMateB e.2 && !G.isDrawPos e.2 &&
                 claimTriggered K_claim kClaim e.2 hm' hist' then
                GameVal.bestFor (G.turn v) .draw child
              else child) =
            (G.moves v).map (fun e =>
              let hm' := if e.1 then 0 else hm + 1
              let hist' := v :: hist
              let child := G.valClaimFullFuel K_mand kMand K_claim kClaim f₂' e.2 hm' hist'
              if !G.isMateW e.2 && !G.isMateB e.2 && !G.isDrawPos e.2 &&
                 claimTriggered K_claim kClaim e.2 hm' hist' then
                GameVal.bestFor (G.turn v) .draw child
              else child) := by
          apply List.map_congr_left
          intro e he
          have hlt := G.measure_step_lt hhm he
          have heq := ih f₂' e.2 (if e.1 then 0 else hm + 1) (v :: hist)
            (nat_le_of_lt_le_succ hlt h₁) (nat_le_of_lt_le_succ hlt h₂)
          simp only [heq]
        rw [hmap]

theorem valClaimFullFuel_def (K_mand : Nat) (kMand : Option Nat)
    (K_claim : Nat) (kClaim : Option Nat)
    (fuel : Nat) (v : V) (hm : Nat) (hist : List V) :
    G.valClaimFullFuel K_mand kMand K_claim kClaim fuel v hm hist =
      if G.isMateW v then .whiteWin
      else if G.isMateB v then .blackWin
      else if G.isDrawPos v then .draw
      else if K_mand ≤ hm then .draw
      else if hitRep kMand v hist then .draw
      else
        match fuel with
        | 0 => .draw
        | fuel' + 1 =>
            let mval := GameVal.bestList (G.turn v) ((G.moves v).map (fun e =>
              let hm' := if e.1 then 0 else hm + 1
              let hist' := v :: hist
              let child := G.valClaimFullFuel K_mand kMand K_claim kClaim fuel' e.2 hm' hist'
              if !G.isMateW e.2 && !G.isMateB e.2 && !G.isDrawPos e.2 &&
                 claimTriggered K_claim kClaim e.2 hm' hist' then
                GameVal.bestFor (G.turn v) .draw child
              else
                child))
            if claimTriggered K_claim kClaim v hm hist then
              GameVal.bestFor (G.turn v) .draw mval
            else
              mval := by
  cases fuel <;> rfl

/-- **Theorem 1.1C (Exact Claimable–Mandatory Minimax Equivalence, FIDE Art. 9.2 & 9.3):**
    For any `K_claim ≤ K_mand` and `RepStricter kClaim kMand` (e.g. FIDE claimable 50-move /
    3-fold inside mandatory 75-move / 5-fold), at EVERY non-triggered state `(v, hm, hist)`
    (in particular every reset state `(v, 0, [])` with `1 ≤ K_claim` and `kClaim = none` or `some k, 2 ≤ k`),
    full FIDE claimable minimax equals mandatory `(K_claim, kClaim)` minimax IDENTICALLY! -/
theorem valClaimFull_eq_valK_of_not_triggered
    {K_mand K_claim : Nat} {kMand kClaim : Option Nat}
    (hK : K_claim ≤ K_mand) (hk : RepStricter kClaim kMand)
    (v : V) (hm : Nat) (hist : List V)
    (hnt : claimTriggered K_claim kClaim v hm hist = false) :
    G.valClaimFull K_mand kMand K_claim kClaim v hm hist =
      G.valK K_claim kClaim v hm hist := by
  suffices aux : ∀ (m : Nat) (v : V) (hm : Nat) (hist : List V),
      G.measure K_mand v hm ≤ m →
      claimTriggered K_claim kClaim v hm hist = false →
      G.valClaimFull K_mand kMand K_claim kClaim v hm hist =
        G.valK K_claim kClaim v hm hist by
    exact aux (G.measure K_mand v hm) v hm hist (Nat.le_refl _) hnt
  intro m
  induction m with
  | zero =>
    intro v hm hist hm0 hnt0
    have hK_ge : K_mand ≤ hm := nat_le_of_add_sub_eq_zero (Nat.eq_zero_of_le_zero hm0)
    have hKc_ge : K_claim ≤ hm := Nat.le_trans hK hK_ge
    unfold claimTriggered at hnt0
    simp [hKc_ge] at hnt0
  | succ m' ih =>
    intro v hm hist hmeas hnt0
    have hnotKc : ¬ K_claim ≤ hm := by
      unfold claimTriggered at hnt0
      by_cases hc : K_claim ≤ hm
      · simp [hc] at hnt0
      · exact hc
    have hnotRepC : hitRep kClaim v hist = false := by
      unfold claimTriggered at hnt0
      simp [hnotKc] at hnt0
      exact hnt0
    have hhm_c : hm < K_claim := Nat.lt_of_not_ge hnotKc
    have hhm_m : hm < K_mand := Nat.lt_of_lt_of_le hhm_c hK
    have hnotKm : ¬ K_mand ≤ hm := Nat.not_le_of_gt hhm_m
    have hnotRepM : hitRep kMand v hist = false := by
      cases hr : hitRep kMand v hist with
      | false => rfl
      | true =>
        have := hitRep_mono hk v hist hr
        rw [hnotRepC] at this; cases this
    have hpos_m : 0 < G.measure K_mand v hm := G.measure_pos_of_lt K_mand v hhm_m
    change G.valClaimFullFuel K_mand kMand K_claim kClaim (G.measure K_mand v hm) v hm hist =
      G.valDraw K_claim (repDraw kClaim) v hm hist
    rw [G.valClaimFullFuel_def, G.valDraw_unfold K_claim (repDraw kClaim) v hm hist]
    by_cases hw : G.isMateW v = true
    · simp [hw]
    · by_cases hb : G.isMateB v = true
      · simp [hw, hb]
      · by_cases hd : G.isDrawPos v = true
        · simp [hw, hb, hd]
        · simp only [hw, hb, hd, hnotKm, hnotRepM, hnotKc, repDraw, hnotRepC, hnt0,
            Bool.false_eq_true, ↓reduceIte]
          cases hfm : G.measure K_mand v hm with
          | zero => exact False.elim (Nat.lt_irrefl 0 (hfm ▸ hpos_m))
          | succ fm' =>
            dsimp only
            congr 1
            apply List.map_congr_left
            intro e he
            have hlt_m := G.measure_step_lt hhm_m he
            have hlt_m' : G.measure K_mand e.2 (if e.1 then 0 else hm + 1) ≤ m' :=
              nat_le_of_lt_le_succ hlt_m hmeas
            rw [hfm] at hlt_m
            have hchild_eq :
                G.valClaimFullFuel K_mand kMand K_claim kClaim fm' e.2
                  (if e.1 then 0 else hm + 1) (v :: hist) =
                G.valClaimFull K_mand kMand K_claim kClaim e.2
                  (if e.1 then 0 else hm + 1) (v :: hist) :=
              G.valClaimFullFuel_eq_of_ge K_mand kMand K_claim kClaim fm'
                (G.measure K_mand e.2 (if e.1 then 0 else hm + 1)) e.2
                (if e.1 then 0 else hm + 1) (v :: hist) (Nat.le_of_lt_succ hlt_m) (Nat.le_refl _)
            rw [hchild_eq]
            by_cases hmw' : G.isMateW e.2 = true
            · simp only [hmw', Bool.not_true, Bool.false_and, Bool.false_eq_true, ↓reduceIte]
              unfold valClaimFull valClaimFullFuel
              rw [G.valDraw_unfold K_claim (repDraw kClaim)]
              simp [hmw']
            · by_cases hmb' : G.isMateB e.2 = true
              · simp only [hmw', hmb', Bool.not_true, Bool.not_false, Bool.and_false,
                  Bool.false_and, Bool.false_eq_true, ↓reduceIte]
                unfold valClaimFull valClaimFullFuel
                rw [G.valDraw_unfold K_claim (repDraw kClaim)]
                simp [hmw', hmb']
              · by_cases hdp' : G.isDrawPos e.2 = true
                · simp only [hmw', hmb', hdp', Bool.not_true, Bool.not_false, Bool.and_false,
                    Bool.false_and, Bool.false_eq_true, ↓reduceIte]
                  unfold valClaimFull valClaimFullFuel
                  rw [G.valDraw_unfold K_claim (repDraw kClaim)]
                  simp [hmw', hmb', hdp']
                · by_cases htrig' : claimTriggered K_claim kClaim e.2 (if e.1 then 0 else hm + 1) (v :: hist) = true
                  · simp only [hmw', hmb', hdp', htrig', Bool.not_false, Bool.and_self, ↓reduceIte]
                    -- RHS is `.draw` since `claimTriggered = true` and child is non-mate/non-drawPos
                    have hrhs : G.valDraw K_claim (repDraw kClaim) e.2 (if e.1 then 0 else hm + 1) (v :: hist) = .draw := by
                      rw [G.valDraw_unfold]
                      simp only [hmw', hmb', hdp', repDraw, Bool.false_eq_true, ↓reduceIte]
                      unfold claimTriggered at htrig'
                      rcases Bool.or_eq_true _ _ |>.mp htrig' with hkc' | hrep'
                      · simp [of_decide_eq_true hkc']
                      · simp [hrep']
                    rw [hrhs]
                    -- LHS: mover (`G.turn v`) + responder (`G.turn e.2 = (G.turn v).flip`) both claim `.draw`!
                    change GameVal.bestFor (G.turn v) .draw
                      (G.valClaimFullFuel K_mand kMand K_claim kClaim
                        (G.measure K_mand e.2 (if e.1 then 0 else hm + 1)) e.2
                        (if e.1 then 0 else hm + 1) (v :: hist)) = .draw
                    rw [G.valClaimFullFuel_def]
                    simp only [hmw', hmb', hdp', Bool.false_eq_true, ↓reduceIte]
                    by_cases hKm' : K_mand ≤ (if e.1 then 0 else hm + 1)
                    · simp only [hKm', ↓reduceIte]
                      cases G.turn v <;> rfl
                    · by_cases hRm' : hitRep kMand e.2 (v :: hist) = true
                      · simp only [hKm', hRm', ↓reduceIte]
                        cases G.turn v <;> rfl
                      · simp only [hKm', hRm', Bool.false_eq_true, ↓reduceIte]
                        have hpos' : 0 < G.measure K_mand e.2 (if e.1 then 0 else hm + 1) :=
                          G.measure_pos_of_lt K_mand e.2 (Nat.lt_of_not_ge hKm')
                        cases hfm2 : G.measure K_mand e.2 (if e.1 then 0 else hm + 1) with
                        | zero => rw [hfm2] at hpos'; exact False.elim (Nat.lt_irrefl 0 hpos')
                        | succ fm2' =>
                          simp only [htrig', ↓reduceIte, G.step_turn he]
                          exact GameVal.bestFor_draw_flip_draw (G.turn v) _
                  · have hnt' : claimTriggered K_claim kClaim e.2 (if e.1 then 0 else hm + 1) (v :: hist) = false := by
                      cases hc : claimTriggered K_claim kClaim e.2 (if e.1 then 0 else hm + 1) (v :: hist) with
                      | false => rfl
                      | true => exact False.elim (htrig' hc)
                    simp only [hmw', hmb', hdp', hnt', Bool.not_false, Bool.and_false,
                      Bool.false_eq_true, ↓reduceIte]
                    exact ih e.2 (if e.1 then 0 else hm + 1) (v :: hist) hlt_m' hnt'

/-!
## Part 4: 2-Player Full-FIDE `k`-Fold Value Vacuity & Clock-Free Positional Winning Strategy
-/

/-- Purely computable largest clock `h ≤ bound` at which White wins `valNoRep G K v h = .whiteWin`
    (returns `0` if White does not win at any `h ≤ bound`). Zero `Classical.choice`! -/
def maxWinClockAux (K : Nat) (v : V) : Nat → Nat
  | 0 => 0
  | h + 1 => if G.valNoRep K v (h + 1) = .whiteWin then h + 1 else maxWinClockAux K v h

/-- Maximum winning quiet-clock value `h*(v) ∈ {0, ..., K}` for White at board `v`
    (`K - h*(v)` is the exact game-theoretic Distance-to-Winning-Zeroing-or-Mate!). -/
def maxWinClockW (K : Nat) (v : V) : Nat :=
  G.maxWinClockAux K v K

theorem maxWinClockAux_le (K : Nat) (v : V) (n : Nat) :
    G.maxWinClockAux K v n ≤ n := by
  induction n with
  | zero => exact Nat.le_refl 0
  | succ n ih =>
    unfold maxWinClockAux
    split
    · exact Nat.le_refl (n + 1)
    · exact Nat.le_trans ih (Nat.le_succ n)

theorem maxWinClockW_le_K (K : Nat) (v : V) : G.maxWinClockW K v ≤ K :=
  G.maxWinClockAux_le K v K

theorem le_maxWinClockAux (K : Nat) (v : V) {h n : Nat} (hle : h ≤ n)
    (hw : G.valNoRep K v h = .whiteWin) :
    h ≤ G.maxWinClockAux K v n := by
  induction n with
  | zero =>
    have : h = 0 := Nat.eq_zero_of_le_zero hle
    subst this; exact Nat.le_refl 0
  | succ n ih =>
    unfold maxWinClockAux
    split
    · exact hle
    · rename_i hne
      have hlt : h ≤ n := by
        by_cases heq : h = n + 1
        · subst heq; exact absurd hw hne
        · exact nat_le_of_le_succ_ne hle heq
      exact ih hlt

theorem valNoRep_at_maxWinClockAux (K : Nat) (v : V) {h n : Nat} (hle : h ≤ n)
    (hw : G.valNoRep K v h = .whiteWin) :
    G.valNoRep K v (G.maxWinClockAux K v n) = .whiteWin := by
  induction n with
  | zero =>
    have : h = 0 := Nat.eq_zero_of_le_zero hle
    subst this; exact hw
  | succ n ih =>
    unfold maxWinClockAux
    split
    · rename_i hsucc; exact hsucc
    · rename_i hne
      have hlt : h ≤ n := by
        by_cases heq : h = n + 1
        · subst heq; exact absurd hw hne
        · exact nat_le_of_le_succ_ne hle heq
      exact ih hlt

theorem hm_lt_K_of_valNoRep_whiteWin {K : Nat} {v : V} {hm : Nat}
    (hnm : G.isMateW v = false) (hw : G.valNoRep K v hm = .whiteWin) :
    hm < K := by
  rw [G.valNoRep_unfold] at hw
  simp only [hnm, Bool.false_eq_true, ↓reduceIte] at hw
  by_cases hmb : G.isMateB v = true
  · simp [hmb] at hw
  · by_cases hdp : G.isDrawPos v = true
    · simp [hmb, hdp] at hw
    · by_cases hK : K ≤ hm
      · simp [hmb, hdp, hK] at hw
      · exact Nat.lt_of_not_ge hK

theorem le_maxWinClockW {K : Nat} {v : V} {hm : Nat}
    (hnm : G.isMateW v = false) (hw : G.valNoRep K v hm = .whiteWin) :
    hm ≤ G.maxWinClockW K v :=
  G.le_maxWinClockAux K v (Nat.le_of_lt (G.hm_lt_K_of_valNoRep_whiteWin hnm hw)) hw

theorem valNoRep_at_maxWinClockW {K : Nat} {v : V} {hm : Nat}
    (hnm : G.isMateW v = false) (hw : G.valNoRep K v hm = .whiteWin) :
    G.valNoRep K v (G.maxWinClockW K v) = .whiteWin :=
  G.valNoRep_at_maxWinClockAux K v (Nat.le_of_lt (G.hm_lt_K_of_valNoRep_whiteWin hnm hw)) hw

theorem maxWinClockW_lt_K {K : Nat} {v : V} {hm : Nat}
    (hnm : G.isMateW v = false) (hw : G.valNoRep K v hm = .whiteWin) :
    G.maxWinClockW K v < K :=
  G.hm_lt_K_of_valNoRep_whiteWin hnm (G.valNoRep_at_maxWinClockW hnm hw)

/-- Pure-board winning potential `Φ_W(v) := rank(v) * (K + 1) + h*(v)` (independent of `hm`
    and independent of `hist`!). Strictly increases on EVERY single ply (White AND Black)
    along White's clock-free winning strategy. -/
def phiW (K : Nat) (v : V) : Nat :=
  G.rank v * (K + 1) + G.maxWinClockW K v

/-- Key potential ascent lemma: any legal move from a non-mate White-winning state at its
    maximum winning clock `h* = maxWinClockW K v` to a White-winning child STRICTLY increases `phiW`. -/
theorem phiW_strict_ascent {K : Nat} {v v' : V} {r : Bool} {hm : Nat}
    (hnm : G.isMateW v = false)
    (hw : G.valNoRep K v hm = .whiteWin)
    (hstep : (r, v') ∈ G.moves v)
    (hchild : G.valNoRep K v' (if r then 0 else G.maxWinClockW K v + 1) = .whiteWin) :
    G.phiW K v < G.phiW K v' := by
  have hhstar_lt : G.maxWinClockW K v < K := G.maxWinClockW_lt_K hnm hw
  unfold phiW
  cases r with
  | true =>
    have hr_lt : G.rank v < G.rank v' := G.step_rank_reset hstep
    exact Nat.lt_of_lt_of_le
      (nat_mul_add_lt_of_lt hr_lt (Nat.lt_trans hhstar_lt (Nat.lt_succ_self K)))
      (Nat.le_add_right _ _)
  | false =>
    have hr_eq : G.rank v' = G.rank v := G.step_rank_quiet hstep
    simp only [Bool.false_eq_true, ↓reduceIte] at hchild
    have hnext_ge : G.maxWinClockW K v + 1 ≤ G.maxWinClockW K v' :=
      G.le_maxWinClockAux K v' (Nat.succ_le_of_lt hhstar_lt) hchild
    rw [hr_eq]
    exact Nat.add_lt_add_left (Nat.lt_of_lt_of_le (Nat.lt_succ_self _) hnext_ge) _

/-- **Core Potential-Invariant Theorem (Strict 2-Fold Avoidance for White):**
    Whenever `valNoRep K v hm = .whiteWin` and every prior state `u ∈ hist` has strictly
    smaller pure-board potential `phiW K u < phiW K v`, White STILL wins under the strictest
    mandatory **2-fold** repetition draw rule (`kRep = some 2`)! -/
theorem valK_twoFold_whiteWin_of_phiW (K : Nat) (v : V) (hm : Nat) (hist : List V)
    (hw : G.valNoRep K v hm = .whiteWin)
    (hphi : ∀ u ∈ hist, G.phiW K u < G.phiW K v) :
    G.valK K (some 2) v hm hist = .whiteWin := by
  suffices aux : ∀ (m : Nat) (v : V) (hm : Nat) (hist : List V),
      G.measure K v hm ≤ m →
      G.valNoRep K v hm = .whiteWin →
      (∀ u ∈ hist, G.phiW K u < G.phiW K v) →
      G.valK K (some 2) v hm hist = .whiteWin by
    exact aux (G.measure K v hm) v hm hist (Nat.le_refl _) hw hphi
  intro m
  induction m with
  | zero =>
    intro v hm hist hm0 hw0 _
    unfold valK
    rw [G.valDraw_unfold]
    by_cases hmw : G.isMateW v = true
    · simp [hmw]
    · have hlt := G.hm_lt_K_of_valNoRep_whiteWin (by cases hm' : G.isMateW v <;> simp_all) hw0
      have hpos := G.measure_pos_of_lt K v hlt
      exact False.elim (Nat.not_lt_zero _ (Nat.lt_of_lt_of_le hpos hm0))
  | succ m' ih =>
    intro v hm hist hmeas hw0 hphi0
    unfold valK
    rw [G.valDraw_unfold]
    by_cases hmw : G.isMateW v = true
    · simp [hmw]
    · have hnm : G.isMateW v = false := by cases hm' : G.isMateW v <;> simp_all
      have hhm_lt : hm < K := G.hm_lt_K_of_valNoRep_whiteWin hnm hw0
      have hnotK : ¬ K ≤ hm := Nat.not_le_of_gt hhm_lt
      have hhm_le_hstar : hm ≤ G.maxWinClockW K v := G.le_maxWinClockW hnm hw0
      have hw_hstar : G.valNoRep K v (G.maxWinClockW K v) = .whiteWin :=
        G.valNoRep_at_maxWinClockW hnm hw0
      have hhstar_lt : G.maxWinClockW K v < K := G.maxWinClockW_lt_K hnm hw0
      -- `v ∉ hist` because `u ∈ hist → phiW u < phiW v`!
      have hv_not_mem : v ∉ hist := fun hmem => Nat.lt_irrefl _ (hphi0 v hmem)
      have hcnt0 : hist.count v = 0 := List.count_eq_zero.mpr hv_not_mem
      have hnotRep : hitRep (some 2) v hist = false := by
        simp [hitRep, hcnt0]
      -- Extract non-mateB and non-drawPos from `hw_hstar`
      have hw_unfold := hw_hstar
      rw [G.valNoRep_unfold] at hw_unfold
      have hnotK_star : ¬ K ≤ G.maxWinClockW K v := Nat.not_le_of_gt hhstar_lt
      simp only [hnm, hnotK_star, Bool.false_eq_true, ↓reduceIte] at hw_unfold
      have hnmb : G.isMateB v = false := by
        cases hmb : G.isMateB v with
        | false => rfl
        | true => simp [hmb] at hw_unfold
      have hndp : G.isDrawPos v = false := by
        cases hdp : G.isDrawPos v with
        | false => rfl
        | true => simp [hnmb, hdp] at hw_unfold
      simp only [hnmb, hndp, Bool.false_eq_true, ↓reduceIte] at hw_unfold
      simp only [hnm, hnmb, hndp, hnotK, repDraw, hnotRep, Bool.false_eq_true, ↓reduceIte]
      cases ht : G.turn v with
      | white =>
        rw [ht] at hw_unfold
        simp only [GameVal.bestList] at hw_unfold ⊢
        rcases List.mem_map.mp ((GameVal.bestWhite_eq_whiteWin_iff _).mp hw_unfold) with
          ⟨e, he, hchild_star⟩
        have hchild_hm : G.valNoRep K e.2 (if e.1 then 0 else hm + 1) = .whiteWin := by
          cases hr : e.1 with
          | true => simpa [hr] using hchild_star
          | false =>
            simp only [hr, Bool.false_eq_true, ↓reduceIte] at hchild_star ⊢
            exact GameVal.contractLe_whiteWin
              (G.valNoRep_clock_mono K (Nat.add_le_add_right hhm_le_hstar 1) e.2) hchild_star
        have hphi_lt : G.phiW K v < G.phiW K e.2 :=
          G.phiW_strict_ascent hnm hw0 he hchild_star
        have hphi_next : ∀ u ∈ v :: hist, G.phiW K u < G.phiW K e.2 := by
          intro u hu
          rcases List.mem_cons.mp hu with rfl | hmem
          · exact hphi_lt
          · exact Nat.lt_trans (hphi0 u hmem) hphi_lt
        have hstep_lt := G.measure_step_lt hhm_lt he
        have hwin_child := ih e.2 (if e.1 then 0 else hm + 1) (v :: hist)
          (nat_le_of_lt_le_succ hstep_lt hmeas) hchild_hm hphi_next
        exact (GameVal.bestWhite_eq_whiteWin_iff _).mpr
          (List.mem_map.mpr ⟨e, he, hwin_child⟩)
      | black =>
        rw [ht] at hw_unfold
        simp only [GameVal.bestList] at hw_unfold ⊢
        have hmoves_ne : G.moves v ≠ [] := by
          intro hemp
          rw [hemp] at hw_unfold
          simp [GameVal.bestBlack] at hw_unfold
        have hmap_ne : (G.moves v).map (fun e => G.valNoRep K e.2 (if e.1 then 0 else G.maxWinClockW K v + 1)) ≠ [] := by
          cases hmvs : G.moves v with
          | nil => exact absurd hmvs hmoves_ne
          | cons _ _ => simp
        have hall_star := (GameVal.bestBlack_eq_whiteWin_iff _ hmap_ne).mp hw_unfold
        have hmap_ne2 : (G.moves v).map (fun e => G.valDraw K (repDraw (some 2)) e.2 (if e.1 then 0 else hm + 1) (v :: hist)) ≠ [] := by
          cases hmvs : G.moves v with
          | nil => exact absurd hmvs hmoves_ne
          | cons _ _ => simp
        refine (GameVal.bestBlack_eq_whiteWin_iff _ hmap_ne2).mpr ?_
        intro y hy
        rcases List.mem_map.mp hy with ⟨e, he, rfl⟩
        have hchild_star : G.valNoRep K e.2 (if e.1 then 0 else G.maxWinClockW K v + 1) = .whiteWin :=
          hall_star _ (List.mem_map.mpr ⟨e, he, rfl⟩)
        have hchild_hm : G.valNoRep K e.2 (if e.1 then 0 else hm + 1) = .whiteWin := by
          cases hr : e.1 with
          | true => simpa [hr] using hchild_star
          | false =>
            simp only [hr, Bool.false_eq_true, ↓reduceIte] at hchild_star ⊢
            exact GameVal.contractLe_whiteWin
              (G.valNoRep_clock_mono K (Nat.add_le_add_right hhm_le_hstar 1) e.2) hchild_star
        have hphi_lt : G.phiW K v < G.phiW K e.2 :=
          G.phiW_strict_ascent hnm hw0 he hchild_star
        have hphi_next : ∀ u ∈ v :: hist, G.phiW K u < G.phiW K e.2 := by
          intro u hu
          rcases List.mem_cons.mp hu with rfl | hmem
          · exact hphi_lt
          · exact Nat.lt_trans (hphi0 u hmem) hphi_lt
        have hstep_lt := G.measure_step_lt hhm_lt he
        exact ih e.2 (if e.1 then 0 else hm + 1) (v :: hist)
          (nat_le_of_lt_le_succ hstep_lt hmeas) hchild_hm hphi_next

/-- Exact 2-fold = no-repetition equality at ANY empty-history state `(v, hm, [])`
    (for BOTH White wins, Black wins, and draws!). -/
theorem valK_twoFold_eq_valNoRep_emptyHist (K : Nat) (v : V) (hm : Nat) :
    G.valK K (some 2) v hm [] = G.valK K none v hm [] := by
  apply GameVal.ContractLe.antisymm
  · exact G.valK_rep_mono K (k₁ := some 2) (k₂ := none) trivial v hm []
  · rw [GameVal.contractLe_iff_wins]
    constructor
    · intro hw
      rw [G.valK_none_hist_irrel] at hw
      exact G.valK_twoFold_whiteWin_of_phiW K v hm [] hw (fun _ h => by cases h)
    · intro hb
      have hw_flip : G.flipColor.valNoRep K v hm = .whiteWin := by
        rw [G.valNoRep_flipColor, ← G.valK_none_hist_irrel K v hm [], hb]; rfl
      have h2_flip := G.flipColor.valK_twoFold_whiteWin_of_phiW K v hm [] hw_flip
        (fun _ h => by cases h)
      rw [G.valK_flipColor] at h2_flip
      exact (GameVal.neg_eq_whiteWin_iff _).mp h2_flip

/-- **HEADLINE THEOREM 1 — 2-Player Full-FIDE `k`-Fold Minimax Value Vacuity:**
    For EVERY finite epoch-graded 2-player game `G`, EVERY quiet-clock cap `K : Nat`
    (e.g. `K = 150` FIDE 75-move or `K = 100` FIDE 50-move, with exact ply-`K` checkmate
    precedence), EVERY repetition cap `k ≥ 2`, and EVERY empty-history state `(v, hm, [])`
    (in particular EVERY reset state `(v, 0, [])` such as `startpos`!):
      1. Mandatory `k`-fold equals `k = ∞`: `val^{K, k} = val^{K, ∞}` (full history AND epoch history),
      2. Responder-claimable `k`-fold equals `k = ∞`: `val^{K, k, respClaim} = val^{K, ∞}`,
      The separate full-claim theorem below requires nested limits and a
      positive claim clock cap at a fresh root. -/
theorem fide_2player_kfold_value_vacuity (K : Nat) {k : Nat} (hk : 2 ≤ k) (v : V) (hm : Nat) :
    G.valK K (some k) v hm [] = G.valK K none v hm [] ∧
    G.valKEpoch K (some k) v hm [] = G.valK K none v hm [] ∧
    G.valClaimResp K (some k) v hm [] = G.valK K none v hm [] := by
  have h2eq := G.valK_twoFold_eq_valNoRep_emptyHist K v hm
  have hmand : G.valK K (some k) v hm [] = G.valK K none v hm [] := by
    apply GameVal.ContractLe.antisymm
    · exact G.valK_rep_mono K (k₁ := some k) (k₂ := none) trivial v hm []
    · rw [← h2eq]
      exact G.valK_rep_mono K (k₁ := some 2) (k₂ := some k) hk v hm []
  have hepoch : G.valKEpoch K (some k) v hm [] = G.valK K none v hm [] := by
    rw [← G.valK_eq_valKEpoch_emptyHist, hmand]
  have hresp : G.valClaimResp K (some k) v hm [] = G.valK K none v hm [] := by
    have ⟨hl, hr⟩ := G.valK_le_valClaimResp_le_valNoRep K (some k) v hm []
    rw [hmand] at hl
    exact GameVal.ContractLe.antisymm hr hl
  exact ⟨hmand, hepoch, hresp⟩

/-- Full-claim value at a fresh root for nested thresholds and positive claim clock cap. -/
theorem fide_2player_fullClaim_kfold_vacuity
    {K_mand K_claim k_claim : Nat} {k_mand : Option Nat}
    (hK : K_claim ≤ K_mand) (hKpos : 1 ≤ K_claim)
    (hk2 : 2 ≤ k_claim) (hk : RepStricter (some k_claim) k_mand) (v : V) :
    G.valClaimFull K_mand k_mand K_claim (some k_claim) v 0 [] = G.valK K_claim none v 0 [] := by
  have hnt : claimTriggered K_claim (some k_claim) v 0 [] = false := by
    unfold claimTriggered hitRep
    have h1 : ¬ K_claim ≤ 0 := Nat.not_le_of_gt (Nat.lt_of_lt_of_le Nat.zero_lt_one hKpos)
    have h2 : ¬ k_claim ≤ 1 := Nat.not_le_of_gt (Nat.lt_of_lt_of_le (Nat.lt_succ_self 1) hk2)
    simp [h1, h2]
  rw [G.valClaimFull_eq_valK_of_not_triggered hK hk v 0 [] hnt]
  exact (G.fide_2player_kfold_value_vacuity K_claim hk2 v 0).1

/-- Explicit 2-fold = 3-fold = 5-fold = ∞ headline equality at every reset state `(v, 0, [])`. -/
theorem fide_2player_kfold_vacuity_2_3_5_inf (K : Nat) (v : V) :
    G.valK K (some 2) v 0 [] = G.valK K (some 3) v 0 [] ∧
    G.valK K (some 3) v 0 [] = G.valK K (some 5) v 0 [] ∧
    G.valK K (some 5) v 0 [] = G.valK K none v 0 [] := by
  have h2 := (G.fide_2player_kfold_value_vacuity K (Nat.le_refl 2) v 0).1
  have h3 := (G.fide_2player_kfold_value_vacuity K (by decide : 2 ≤ 3) v 0).1
  have h5 := (G.fide_2player_kfold_value_vacuity K (by decide : 2 ≤ 5) v 0).1
  exact ⟨h2.trans h3.symm, h3.trans h5.symm, h5⟩

/-!
### Part 4B: Explicit Computable Clock-Free, History-Free Positional Winning Strategy (`winStratW`)
-/

/-- Positional strategy on the entire vertex V, independent of the separate clock and history
    at any `v : V`, selects the first legal move `(r, v') ∈ G.moves v` preserving
    White's win from the maximal winning clock `maxWinClockW K v`. -/
def winStratW (K : Nat) (v : V) : Option (Bool × V) :=
  (G.moves v).find? (fun e =>
    decide (G.valNoRep K e.2 (if e.1 then 0 else G.maxWinClockW K v + 1) = .whiteWin))

/-- Winning-play certificate for a positional strategy on V
    starting from `(v, hm, hist)`, following `σ` against EVERY legal Black reply forces
    a White checkmate (`isMateW m = true`) with:
      - every non-final clock strictly `< K` and terminal clock `≤ K` (exact ply-`K` mate precedence),
      - ZERO repeated board states anywhere along the play (`v ∉ hist` at every ply,
        i.e. globally `Nodup` / `repCount ≤ 1`!). -/
inductive ForcesSimpleMateW (K : Nat) (σ : V → Option (Bool × V)) :
    V → Nat → List V → Prop where
  | mate {v : V} {hm : Nat} {hist : List V} :
      G.isMateW v = true → hm ≤ K → v ∉ hist → ForcesSimpleMateW K σ v hm hist
  | whiteMove {v v' : V} {r : Bool} {hm : Nat} {hist : List V} :
      G.isMateW v = false → G.isMateB v = false → G.isDrawPos v = false →
      G.turn v = .white → hm < K → v ∉ hist →
      σ v = some (r, v') → (r, v') ∈ G.moves v →
      ForcesSimpleMateW K σ v' (if r then 0 else hm + 1) (v :: hist) →
      ForcesSimpleMateW K σ v hm hist
  | blackMove {v : V} {hm : Nat} {hist : List V} :
      G.isMateW v = false → G.isMateB v = false → G.isDrawPos v = false →
      G.turn v = .black → hm < K → v ∉ hist →
      G.moves v ≠ [] →
      (∀ e ∈ G.moves v, ForcesSimpleMateW K σ e.2 (if e.1 then 0 else hm + 1) (v :: hist)) →
      ForcesSimpleMateW K σ v hm hist

private theorem find_some_of_exists {α : Type} (p : α → Bool) (l : List α)
    (h : ∃ x ∈ l, p x = true) :
    ∃ x, l.find? p = some x ∧ x ∈ l ∧ p x = true := by
  induction l with
  | nil => rcases h with ⟨_, hx, _⟩; cases hx
  | cons a t ih =>
    unfold List.find?
    cases hpa : p a with
    | true => exact ⟨a, rfl, List.mem_cons_self, hpa⟩
    | false =>
      have ht : ∃ x ∈ t, p x = true := by
        rcases h with ⟨x, hx, hpx⟩
        rcases List.mem_cons.mp hx with rfl | hmem
        · rw [hpa] at hpx; cases hpx
        · exact ⟨x, hmem, hpx⟩
      rcases ih ht with ⟨x, hfind, hmem, hpx⟩
      exact ⟨x, hfind, List.mem_cons_of_mem a hmem, hpx⟩

/-- **Positional Loop-Free Winning Strategy Theorem (`Z12` Theorem 4.1(2)):**
    Whenever `valNoRep K v hm = .whiteWin` (with `hm ≤ K`), the single clock-free,
    history-free positional strategy `winStratW K` forces checkmate from `(v, hm, [])`
    against EVERY (even history-dependent!) Black defense with ZERO repeated states
    anywhere in the game (`repCount ≤ 1` globally, defeating every `k ≥ 2`!). -/
theorem winStratW_forces_nodup_mate (K : Nat) (v : V) (hm : Nat)
    (hkle : hm ≤ K) (hw : G.valNoRep K v hm = .whiteWin) :
    G.ForcesSimpleMateW K (G.winStratW K) v hm [] := by
  suffices aux : ∀ (m : Nat) (v : V) (hm : Nat) (hist : List V),
      G.measure K v hm ≤ m → hm ≤ K →
      G.valNoRep K v hm = .whiteWin →
      (∀ u ∈ hist, G.phiW K u < G.phiW K v) →
      G.ForcesSimpleMateW K (G.winStratW K) v hm hist by
    exact aux (G.measure K v hm) v hm [] (Nat.le_refl _) hkle hw (fun _ h => by cases h)
  intro m
  induction m with
  | zero =>
    intro v hm hist hm0 hle hw0 hphi0
    have hv_nm : v ∉ hist := fun hmem => Nat.lt_irrefl _ (hphi0 v hmem)
    by_cases hmw : G.isMateW v = true
    · exact .mate hmw hle hv_nm
    · have hnm : G.isMateW v = false := by cases hm' : G.isMateW v <;> simp_all
      have hlt := G.hm_lt_K_of_valNoRep_whiteWin hnm hw0
      have hpos := G.measure_pos_of_lt K v hlt
      exact False.elim (Nat.not_lt_zero _ (Nat.lt_of_lt_of_le hpos hm0))
  | succ m' ih =>
    intro v hm hist hmeas hle hw0 hphi0
    have hv_nm : v ∉ hist := fun hmem => Nat.lt_irrefl _ (hphi0 v hmem)
    by_cases hmw : G.isMateW v = true
    · exact .mate hmw hle hv_nm
    · have hnm : G.isMateW v = false := by cases hm' : G.isMateW v <;> simp_all
      have hhm_lt : hm < K := G.hm_lt_K_of_valNoRep_whiteWin hnm hw0
      have hhm_le_hstar : hm ≤ G.maxWinClockW K v := G.le_maxWinClockW hnm hw0
      have hw_hstar := G.valNoRep_at_maxWinClockW hnm hw0
      have hhstar_lt := G.maxWinClockW_lt_K hnm hw0
      have hw_unfold := hw_hstar
      rw [G.valNoRep_unfold] at hw_unfold
      have hnotK_star : ¬ K ≤ G.maxWinClockW K v := Nat.not_le_of_gt hhstar_lt
      simp only [hnm, hnotK_star, Bool.false_eq_true, ↓reduceIte] at hw_unfold
      have hnmb : G.isMateB v = false := by
        cases hmb : G.isMateB v with
        | false => rfl
        | true => simp [hmb] at hw_unfold
      have hndp : G.isDrawPos v = false := by
        cases hdp : G.isDrawPos v with
        | false => rfl
        | true => simp [hnmb, hdp] at hw_unfold
      simp only [hnmb, hndp, Bool.false_eq_true, ↓reduceIte] at hw_unfold
      cases ht : G.turn v with
      | white =>
        rw [ht] at hw_unfold
        simp only [GameVal.bestList] at hw_unfold
        rcases List.mem_map.mp ((GameVal.bestWhite_eq_whiteWin_iff _).mp hw_unfold) with
          ⟨e0, he0, hch0⟩
        have hex : ∃ e ∈ G.moves v,
            decide (G.valNoRep K e.2 (if e.1 then 0 else G.maxWinClockW K v + 1) = .whiteWin) = true :=
          ⟨e0, he0, decide_eq_true hch0⟩
        rcases find_some_of_exists _ (G.moves v) hex with ⟨⟨r, v'⟩, hfind, hmem, hdec⟩
        have hch : G.valNoRep K v' (if r then 0 else G.maxWinClockW K v + 1) = .whiteWin :=
          of_decide_eq_true hdec
        have hch_hm : G.valNoRep K v' (if r then 0 else hm + 1) = .whiteWin := by
          cases r with
          | true => exact hch
          | false =>
            simp only [Bool.false_eq_true, ↓reduceIte] at hch ⊢
            exact GameVal.contractLe_whiteWin
              (G.valNoRep_clock_mono K (Nat.add_le_add_right hhm_le_hstar 1) v') hch
        have hphi_lt : G.phiW K v < G.phiW K v' := G.phiW_strict_ascent hnm hw0 hmem hch
        have hphi_next : ∀ u ∈ v :: hist, G.phiW K u < G.phiW K v' := by
          intro u hu
          rcases List.mem_cons.mp hu with rfl | h'
          · exact hphi_lt
          · exact Nat.lt_trans (hphi0 u h') hphi_lt
        have hstep_lt := G.measure_step_lt hhm_lt hmem
        have hnext_le : (if r then 0 else hm + 1) ≤ K := by
          cases r with
          | true => exact Nat.zero_le K
          | false => exact Nat.succ_le_of_lt hhm_lt
        exact .whiteMove hnm hnmb hndp ht hhm_lt hv_nm hfind hmem
          (ih v' (if r then 0 else hm + 1) (v :: hist)
            (nat_le_of_lt_le_succ hstep_lt hmeas) hnext_le hch_hm hphi_next)
      | black =>
        rw [ht] at hw_unfold
        simp only [GameVal.bestList] at hw_unfold
        have hmoves_ne : G.moves v ≠ [] := by
          intro hemp; rw [hemp] at hw_unfold; simp [GameVal.bestBlack] at hw_unfold
        have hmap_ne : (G.moves v).map (fun e => G.valNoRep K e.2 (if e.1 then 0 else G.maxWinClockW K v + 1)) ≠ [] := by
          cases hmvs : G.moves v with
          | nil => exact absurd hmvs hmoves_ne
          | cons _ _ => simp
        have hall_star := (GameVal.bestBlack_eq_whiteWin_iff _ hmap_ne).mp hw_unfold
        refine .blackMove hnm hnmb hndp ht hhm_lt hv_nm hmoves_ne ?_
        intro ⟨r, v'⟩ hmem
        have hch : G.valNoRep K v' (if r then 0 else G.maxWinClockW K v + 1) = .whiteWin :=
          hall_star _ (List.mem_map.mpr ⟨(r, v'), hmem, rfl⟩)
        have hch_hm : G.valNoRep K v' (if r then 0 else hm + 1) = .whiteWin := by
          cases r with
          | true => exact hch
          | false =>
            simp only [Bool.false_eq_true, ↓reduceIte] at hch ⊢
            exact GameVal.contractLe_whiteWin
              (G.valNoRep_clock_mono K (Nat.add_le_add_right hhm_le_hstar 1) v') hch
        have hphi_lt : G.phiW K v < G.phiW K v' := G.phiW_strict_ascent hnm hw0 hmem hch
        have hphi_next : ∀ u ∈ v :: hist, G.phiW K u < G.phiW K v' := by
          intro u hu
          rcases List.mem_cons.mp hu with rfl | h'
          · exact hphi_lt
          · exact Nat.lt_trans (hphi0 u h') hphi_lt
        have hstep_lt := G.measure_step_lt hhm_lt hmem
        have hnext_le : (if r then 0 else hm + 1) ≤ K := by
          cases r with
          | true => exact Nat.zero_le K
          | false => exact Nat.succ_le_of_lt hhm_lt
        exact ih v' (if r then 0 else hm + 1) (v :: hist)
          (nat_le_of_lt_le_succ hstep_lt hmeas) hnext_le hch_hm hphi_next

/-!
## Part 5: Infinite-Horizon (`K = ∞`) Zermelo Value, `K = ∞` `k`-Fold Vacuity,
## & Universal Contraction-Toward-Zero Chain (`val^{50} ≤₀ val^{75} ≤₀ val^{∞}`)
-/

/-- One Zermelo retrograde attractor pass for White (no move-limit draw rule; infinite play = draw). -/
def winStepW (S : V → Bool) (v : V) : Bool :=
  if G.isMateW v then true
  else if G.isMateB v || G.isDrawPos v then false
  else
    match G.turn v with
    | .white => (G.moves v).any (fun e => S e.2)
    | .black => !(G.moves v).isEmpty && (G.moves v).all (fun e => S e.2)

/-- White can force checkmate from `v` within `n` plies in the infinite-horizon (`K = ∞`) game. -/
def WinInW : Nat → V → Bool
  | 0, v     => G.isMateW v
  | n + 1, v => G.winStepW (WinInW n) v

/-- Black can force checkmate from `v` within `n` plies in the infinite-horizon (`K = ∞`) game. -/
def WinInB (n : Nat) (v : V) : Bool :=
  G.flipColor.WinInW n v

theorem winStepW_mono {S₁ S₂ : V → Bool} (h : ∀ v, S₁ v = true → S₂ v = true) (v : V) :
    G.winStepW S₁ v = true → G.winStepW S₂ v = true := by
  unfold winStepW
  split
  · intro _; rfl
  split
  · intro hc; cases hc
  · cases G.turn v with
    | white =>
      simp only [List.any_eq_true]
      rintro ⟨e, he, hs⟩
      exact ⟨e, he, h e.2 hs⟩
    | black =>
      simp only [Bool.and_eq_true, List.all_eq_true]
      rintro ⟨hne, hall⟩
      exact ⟨hne, fun e he => h e.2 (hall e he)⟩

theorem winInW_succ (n : Nat) (v : V) (h : G.WinInW n v = true) :
    G.WinInW (n + 1) v = true := by
  induction n generalizing v with
  | zero =>
    unfold WinInW at h ⊢
    unfold winStepW
    simp [h]
  | succ n ih =>
    exact G.winStepW_mono (fun u hu => ih u hu) v h

theorem winInW_mono {n₁ n₂ : Nat} (hle : n₁ ≤ n₂) (v : V) (h : G.WinInW n₁ v = true) :
    G.WinInW n₂ v = true := by
  induction hle with
  | refl => exact h
  | step _ ih => exact G.winInW_succ _ v ih

theorem winInW_disjoint_winInB :
    ∀ (s : Nat) (n₁ n₂ : Nat) (v : V), n₁ + n₂ ≤ s →
      ¬ (G.WinInW n₁ v = true ∧ G.WinInB n₂ v = true) := by
  intro s
  induction s with
  | zero =>
    intro n₁ n₂ v hle ⟨hw, hb⟩
    have hsum0 : n₁ + n₂ = 0 := Nat.eq_zero_of_le_zero hle
    have h1 : n₁ = 0 := Nat.eq_zero_of_add_eq_zero_right hsum0
    have h2 : n₂ = 0 := Nat.eq_zero_of_add_eq_zero_left hsum0
    subst h1; subst h2
    exact G.mate_disjoint v ⟨hw, hb⟩
  | succ s ih =>
    intro n₁ n₂ v hle ⟨hw, hb⟩
    cases n₁ with
    | zero =>
      cases n₂ with
      | zero => exact G.mate_disjoint v ⟨hw, hb⟩
      | succ n₂' =>
        unfold WinInW at hw
        unfold WinInB WinInW winStepW flipColor at hb
        dsimp only at hb
        have hnb : G.isMateB v = false := by
          cases h : G.isMateB v with
          | false => rfl
          | true => exact False.elim (G.mate_disjoint v ⟨hw, h⟩)
        simp [hw, hnb] at hb
    | succ n₁' =>
      cases n₂ with
      | zero =>
        unfold WinInB WinInW flipColor at hb
        dsimp only at hb
        unfold WinInW winStepW at hw
        have hnw : G.isMateW v = false := by
          cases h : G.isMateW v with
          | false => rfl
          | true => exact False.elim (G.mate_disjoint v ⟨h, hb⟩)
        simp [hnw, hb] at hw
      | succ n₂' =>
        unfold WinInW winStepW at hw
        unfold WinInB WinInW winStepW flipColor at hb
        dsimp only at hb
        by_cases hmw : G.isMateW v = true
        · have hnb : G.isMateB v = false := by
            cases h : G.isMateB v with
            | false => rfl
            | true => exact False.elim (G.mate_disjoint v ⟨hmw, h⟩)
          simp [hmw, hnb] at hb
        · by_cases hmb : G.isMateB v = true
          · simp [hmw, hmb] at hw
          · by_cases hdp : G.isDrawPos v = true
            · simp [hmw, hmb, hdp] at hw
            · simp only [hmw, hmb, hdp, Bool.false_eq_true, Bool.or_self, ↓reduceIte] at hw hb
              cases ht : G.turn v with
              | white =>
                rw [ht] at hw hb
                simp only [List.any_eq_true] at hw
                simp only [Color.flip_white, Bool.and_eq_true, List.all_eq_true] at hb
                rcases hw with ⟨e, he, hw'⟩
                exact ih n₁' n₂' e.2 (nat_add_le_of_succ_le_add hle) ⟨hw', hb.2 e he⟩
              | black =>
                rw [ht] at hw hb
                simp only [Bool.and_eq_true, List.all_eq_true] at hw
                simp only [Color.flip_black, List.any_eq_true] at hb
                rcases hb with ⟨e, he, hb'⟩
                exact ih n₁' n₂' e.2 (nat_add_le_of_succ_le_add hle) ⟨hw.2 e he, hb'⟩

/-- Constructive list-cardinality helper: if `p ≤ q` pointwise and `p a = false, q a = true`
    at some `a ∈ l`, then `(l.filter p).length < (l.filter q).length`. -/
private theorem length_filter_mono {α : Type} (l : List α) (p q : α → Bool)
    (hle : ∀ x, p x = true → q x = true) :
    (l.filter p).length ≤ (l.filter q).length := by
  induction l with
  | nil => exact Nat.le_refl 0
  | cons a t ih =>
    cases hp : p a with
    | true =>
      have hq := hle a hp
      simp [hp, hq]
      exact ih
    | false =>
      cases hq : q a with
      | true =>
        simp [hp, hq]
        exact Nat.le_trans ih (Nat.le_succ _)
      | false =>
        simp [hp, hq]
        exact ih

private theorem length_filter_lt_of_strict {α : Type} (l : List α) (p q : α → Bool)
    (hle : ∀ x, p x = true → q x = true) {a : α} (ha : a ∈ l)
    (hpa : p a = false) (hqa : q a = true) :
    (l.filter p).length < (l.filter q).length := by
  induction l with
  | nil => cases ha
  | cons x t ih =>
    rcases List.mem_cons.mp ha with rfl | hmem
    · simp [hpa, hqa]
      exact Nat.lt_succ_of_le (length_filter_mono t p q hle)
    · have hrest := ih hmem
      cases hpx : p x with
      | true =>
        have hqx := hle x hpx
        simp [hpx, hqx]
        exact hrest
      | false =>
        cases hqx : q x with
        | true =>
          simp [hpx, hqx]
          exact Nat.lt_trans hrest (Nat.lt_succ_self _)
        | false =>
          simp [hpx, hqx]
          exact hrest

/-- Constructive discrete pigeonhole: any monotone function `f : Nat → Nat` bounded by `N`
    has a plateau `f k = f (k + 1)` at some `k ≤ N` (zero `Classical.choice`!). -/
private def findPlateau (f : Nat → Nat) : Nat → Nat → Option Nat
  | k, 0     => if f k = f (k + 1) then some k else none
  | k, r + 1 => if f k = f (k + 1) then some k else findPlateau f (k + 1) r

private theorem findPlateau_spec (f : Nat → Nat) (hmono : ∀ k, f k ≤ f (k + 1)) :
    ∀ (r k : Nat),
      (∃ j, findPlateau f k r = some j ∧ k ≤ j ∧ j ≤ k + r ∧ f j = f (j + 1)) ∨
      f k + (r + 1) ≤ f (k + r + 1) := by
  intro r
  induction r with
  | zero =>
    intro k
    unfold findPlateau
    by_cases h : f k = f (k + 1)
    · simp only [h, ↓reduceIte]
      exact Or.inl ⟨k, rfl, Nat.le_refl k, Nat.le_refl k, h⟩
    · have hlt : f k < f (k + 1) := Nat.lt_of_le_of_ne (hmono k) h
      simp only [Nat.add_zero]
      exact Or.inr (Nat.succ_le_of_lt hlt)
  | succ r ih =>
    intro k
    unfold findPlateau
    by_cases h : f k = f (k + 1)
    · simp only [h, ↓reduceIte]
      exact Or.inl ⟨k, rfl, Nat.le_refl k, Nat.le_add_right k (r + 1), h⟩
    · simp only [h, ↓reduceIte]
      have hlt : f k < f (k + 1) := Nat.lt_of_le_of_ne (hmono k) h
      rcases ih (k + 1) with ⟨j, hfind, hkj, hjr, heq⟩ | hgrow
      · have hjr' : j ≤ k + (r + 1) := by
          rwa [Nat.add_assoc, Nat.add_comm 1 r] at hjr
        exact Or.inl ⟨j, hfind, Nat.le_trans (Nat.le_succ k) hkj, hjr', heq⟩
      · have hidx : k + 1 + r + 1 = k + (r + 1) + 1 := by
          rw [Nat.add_assoc k 1 r, Nat.add_comm 1 r]
        rw [hidx] at hgrow
        have hstep : f k + (r + 1 + 1) ≤ f (k + 1) + (r + 1) := by
          rw [← Nat.add_assoc, Nat.add_comm (f k) (r + 1), Nat.add_assoc (r + 1) (f k) 1,
              Nat.add_comm (r + 1) (f k + 1)]
          exact Nat.add_le_add_right (Nat.succ_le_of_lt hlt) (r + 1)
        exact Or.inr (Nat.le_trans hstep hgrow)

/-- **Constructive Zermelo Retrograde Stabilization Theorem:**
    On any finite state space `F : FiniteType V` of cardinality `N := F.elems.length`,
    EVERY finite-ply White forced win completes within `≤ N` plies!
    Zero `Classical.choice`! -/
theorem winInW_stabilizes_of_finiteType (F : FiniteType V) :
    ∀ (n : Nat) (v : V), G.WinInW n v = true → G.WinInW F.elems.length v = true := by
  let N := F.elems.length
  let f : Nat → Nat := fun k => F.card (G.WinInW k)
  have hf_le : ∀ k, f k ≤ N := fun k => List.length_filter_le _ F.elems
  have hf_mono : ∀ k, f k ≤ f (k + 1) := fun k =>
    length_filter_mono F.elems (G.WinInW k) (G.WinInW (k + 1)) (fun x hx => G.winInW_succ k x hx)
  have hplat : ∃ k, k ≤ N ∧ f k = f (k + 1) := by
    rcases findPlateau_spec f hf_mono N 0 with ⟨k, _, _, hkN, heq⟩ | hgrow
    · rw [Nat.zero_add] at hkN
      exact ⟨k, hkN, heq⟩
    · have hbd := hf_le (0 + N + 1)
      have hcontra : N + 1 ≤ N :=
        Nat.le_trans (Nat.le_add_left (N + 1) (f 0)) (Nat.le_trans hgrow hbd)
      exact False.elim (Nat.not_succ_le_self N hcontra)
  rcases hplat with ⟨k, hkN, hfk⟩
  have hstep_eq : ∀ u : V, G.WinInW k u = G.WinInW (k + 1) u := by
    intro u
    cases h1 : G.WinInW k u with
    | true => exact (G.winInW_succ k u h1).symm
    | false =>
      cases h2 : G.WinInW (k + 1) u with
      | false => rfl
      | true =>
        have hlt := length_filter_lt_of_strict F.elems (G.WinInW k) (G.WinInW (k + 1))
          (fun x hx => G.winInW_succ k x hx) (F.complete u) h1 h2
        change f k < f (k + 1) at hlt
        rw [hfk] at hlt
        exact False.elim (Nat.lt_irrefl _ hlt)
  have hall_ge : ∀ (m : Nat) (u : V), G.WinInW (k + m) u = G.WinInW k u := by
    intro m
    induction m with
    | zero => intro _; rfl
    | succ m ih =>
      intro u
      have hfn : G.WinInW (k + m) = G.WinInW k := funext ih
      change G.winStepW (G.WinInW (k + m)) u = G.WinInW k u
      rw [hfn]
      exact (hstep_eq u).symm
  intro n v hn
  by_cases hle : n ≤ N
  · exact G.winInW_mono hle v hn
  · have hNlt : N < n := Nat.lt_of_not_ge hle
    have hge : k ≤ n := Nat.le_of_lt (Nat.lt_of_le_of_lt hkN hNlt)
    have hn_eq : n = k + (n - k) := (Nat.add_sub_of_le hge).symm
    rw [hn_eq, hall_ge (n - k) v] at hn
    exact G.winInW_mono hkN v hn

theorem winInB_stabilizes_of_finiteType (F : FiniteType V) :
    ∀ (n : Nat) (v : V), G.WinInB n v = true → G.WinInB F.elems.length v = true :=
  G.flipColor.winInW_stabilizes_of_finiteType F

/-- Exact infinite-horizon (`K = ∞`, no move-limit draw rule; infinite play = draw)
    Zermelo minimax value on any finite state space `F : FiniteType V`. -/
def valInf (F : FiniteType V) (v : V) : GameVal :=
  if G.WinInW F.elems.length v then .whiteWin
  else if G.WinInB F.elems.length v then .blackWin
  else .draw

theorem valInf_eq_whiteWin_iff (F : FiniteType V) (v : V) :
    G.valInf F v = .whiteWin ↔ ∃ n, G.WinInW n v = true := by
  unfold valInf
  constructor
  · intro h
    cases hw : G.WinInW F.elems.length v with
    | true => exact ⟨F.elems.length, hw⟩
    | false =>
      simp only [hw, Bool.false_eq_true, ↓reduceIte] at h
      split at h <;> cases h
  · rintro ⟨n, hn⟩
    have hN := G.winInW_stabilizes_of_finiteType F n v hn
    simp [hN]

theorem valInf_eq_blackWin_iff (F : FiniteType V) (v : V) :
    G.valInf F v = .blackWin ↔ ∃ n, G.WinInB n v = true := by
  unfold valInf
  constructor
  · intro h
    cases hw : G.WinInW F.elems.length v with
    | true => simp [hw] at h
    | false =>
      cases hb : G.WinInB F.elems.length v with
      | true => exact ⟨F.elems.length, hb⟩
      | false => simp [hw, hb] at h
  · rintro ⟨n, hn⟩
    have hN := G.winInB_stabilizes_of_finiteType F n v hn
    have hnw : G.WinInW F.elems.length v = false := by
      cases hw : G.WinInW F.elems.length v with
      | false => rfl
      | true =>
        exact False.elim (G.winInW_disjoint_winInB (F.elems.length + F.elems.length)
          F.elems.length F.elems.length v (Nat.le_refl _) ⟨hw, hN⟩)
    simp [hnw, hN]

theorem valInf_flipColor (F : FiniteType V) (v : V) :
    G.flipColor.valInf F v = (G.valInf F v).neg := by
  have hBflip : ∀ n u, G.flipColor.WinInB n u = G.WinInW n u := by
    intro n
    induction n with
    | zero => intro _; rfl
    | succ n ih =>
      intro u
      unfold WinInB WinInW winStepW flipColor
      dsimp only
      simp only [Color.flip_flip]
  cases h : G.valInf F v with
  | whiteWin =>
    rcases (G.valInf_eq_whiteWin_iff F v).mp h with ⟨n, hn⟩
    exact (G.flipColor.valInf_eq_blackWin_iff F v).mpr ⟨n, by rw [hBflip]; exact hn⟩
  | blackWin =>
    rcases (G.valInf_eq_blackWin_iff F v).mp h with ⟨n, hn⟩
    exact (G.flipColor.valInf_eq_whiteWin_iff F v).mpr ⟨n, hn⟩
  | draw =>
    cases h2 : G.flipColor.valInf F v with
    | draw => rfl
    | whiteWin =>
      rcases (G.flipColor.valInf_eq_whiteWin_iff F v).mp h2 with ⟨n, hn⟩
      have hb := (G.valInf_eq_blackWin_iff F v).mpr ⟨n, hn⟩
      rw [h] at hb; cases hb
    | blackWin =>
      rcases (G.flipColor.valInf_eq_blackWin_iff F v).mp h2 with ⟨n, hn⟩
      rw [hBflip] at hn
      have hw := (G.valInf_eq_whiteWin_iff F v).mpr ⟨n, hn⟩
      rw [h] at hw; cases hw

/-- Any finite-horizon win under ANY draw-truncation rule `(K, D)` implies a finite-ply
    infinite-horizon forced win `WinInW (measure K v hm) v = true`. -/
theorem valDraw_whiteWin_imp_winInW (K : Nat) (D : V → Nat → List V → Bool)
    (v : V) (hm : Nat) (hist : List V)
    (hw : G.valDraw K D v hm hist = .whiteWin) :
    G.WinInW (G.measure K v hm) v = true := by
  suffices aux : ∀ (m : Nat) (v : V) (hm : Nat) (hist : List V),
      G.measure K v hm ≤ m →
      G.valDraw K D v hm hist = .whiteWin →
      G.WinInW m v = true by
    exact aux (G.measure K v hm) v hm hist (Nat.le_refl _) hw
  intro m
  induction m with
  | zero =>
    intro v hm hist hm0 hw0
    have hge : K ≤ hm := nat_le_of_add_sub_eq_zero (Nat.eq_zero_of_le_zero hm0)
    rw [G.valDraw_unfold] at hw0
    by_cases hmw : G.isMateW v = true
    · exact hmw
    · simp only [hmw, Bool.false_eq_true, ↓reduceIte] at hw0
      split at hw0
      · cases hw0
      split at hw0
      · cases hw0
      · simp at hw0
  | succ m' ih =>
    intro v hm hist hmeas hw0
    rw [G.valDraw_unfold] at hw0
    unfold WinInW winStepW
    by_cases hmw : G.isMateW v = true
    · simp [hmw]
    · simp only [hmw, Bool.false_eq_true, ↓reduceIte] at hw0 ⊢
      by_cases hmb : G.isMateB v = true
      · simp [hmb] at hw0
      · by_cases hdp : G.isDrawPos v = true
        · simp [hmb, hdp] at hw0
        · by_cases hK : K ≤ hm
          · simp [hmb, hdp, hK] at hw0
          · by_cases hD : D v hm hist = true
            · simp [hmb, hdp, hK, hD] at hw0
            · have hhm : hm < K := Nat.lt_of_not_ge hK
              simp only [hmb, hdp, hK, hD, Bool.false_eq_true, Bool.or_self, ↓reduceIte] at hw0 ⊢
              cases ht : G.turn v with
              | white =>
                rw [ht] at hw0
                simp only [GameVal.bestList] at hw0
                rcases List.mem_map.mp ((GameVal.bestWhite_eq_whiteWin_iff _).mp hw0) with
                  ⟨e, he, hch⟩
                have hlt := G.measure_step_lt hhm he
                exact List.any_eq_true.mpr ⟨e, he,
                  ih e.2 (if e.1 then 0 else hm + 1) (v :: hist)
                    (nat_le_of_lt_le_succ hlt hmeas) hch⟩
              | black =>
                rw [ht] at hw0
                simp only [GameVal.bestList] at hw0
                have hne : G.moves v ≠ [] := by
                  intro hemp; rw [hemp] at hw0; simp [GameVal.bestBlack] at hw0
                have hmap_ne : (G.moves v).map (fun e => G.valDraw K D e.2 (if e.1 then 0 else hm + 1) (v :: hist)) ≠ [] := by
                  cases hmvs : G.moves v with
                  | nil => exact absurd hmvs hne
                  | cons _ _ => simp
                have hall := (GameVal.bestBlack_eq_whiteWin_iff _ hmap_ne).mp hw0
                simp only [Bool.and_eq_true, List.all_eq_true]
                refine ⟨by cases hmvs : G.moves v with | nil => exact absurd hmvs hne | cons _ _ => rfl, ?_⟩
                intro e he
                have hlt := G.measure_step_lt hhm he
                exact ih e.2 (if e.1 then 0 else hm + 1) (v :: hist)
                  (nat_le_of_lt_le_succ hlt hmeas)
                  (hall _ (List.mem_map.mpr ⟨e, he, rfl⟩))

/-- **Universal Contraction from ANY Finite Draw-Rule `(K, D)` to Infinite Horizon (`K = ∞`):**
    `ContractLe (valDraw G K D v hm hist) (valInf G F v)`. -/
theorem valDraw_contractLe_valInf (F : FiniteType V) (K : Nat)
    (D : V → Nat → List V → Bool) (v : V) (hm : Nat) (hist : List V) :
    GameVal.ContractLe (G.valDraw K D v hm hist) (G.valInf F v) := by
  rw [GameVal.contractLe_iff_wins]
  constructor
  · intro hw
    exact (G.valInf_eq_whiteWin_iff F v).mpr ⟨_, G.valDraw_whiteWin_imp_winInW K D v hm hist hw⟩
  · intro hb
    have hw_flip : G.flipColor.valDraw K D v hm hist = .whiteWin := by
      rw [G.valDraw_flipColor, hb]; rfl
    have hwin_flip := G.flipColor.valDraw_whiteWin_imp_winInW K D v hm hist hw_flip
    exact (G.valInf_eq_blackWin_iff F v).mpr ⟨_, hwin_flip⟩

theorem valK_contractLe_valInf (F : FiniteType V) (K : Nat) (kRep : Option Nat)
    (v : V) (hm : Nat) (hist : List V) :
    GameVal.ContractLe (G.valK K kRep v hm hist) (G.valInf F v) :=
  G.valDraw_contractLe_valInf F K (repDraw kRep) v hm hist

/-!
### Part 5B: Infinite-Horizon (`K = ∞`) `k`-Fold Repetition Vacuity (`valInfKFold = valInf`)
-/

/-- Infinite-horizon `n`-ply forced White win avoiding mandatory `k`-fold repetition from `hist`. -/
def WinInWKFold (k : Nat) : Nat → V → List V → Bool
  | 0, v, _ => G.isMateW v
  | n + 1, v, hist =>
      if G.isMateW v then true
      else if G.isMateB v || G.isDrawPos v || hitRep (some k) v hist then false
      else
        match G.turn v with
        | .white => (G.moves v).any (fun e => WinInWKFold k n e.2 (v :: hist))
        | .black => !(G.moves v).isEmpty && (G.moves v).all (fun e => WinInWKFold k n e.2 (v :: hist))

def WinInBKFold (k : Nat) (n : Nat) (v : V) (hist : List V) : Bool :=
  G.flipColor.WinInWKFold k n v hist

theorem winInWKFold_imp_winInW (k : Nat) :
    ∀ (n : Nat) (v : V) (hist : List V),
      G.WinInWKFold k n v hist = true → G.WinInW n v = true := by
  intro n
  induction n with
  | zero => intro _ _ h; exact h
  | succ n ih =>
    intro v hist h
    unfold WinInWKFold at h
    unfold WinInW winStepW
    by_cases hmw : G.isMateW v = true
    · simp [hmw]
    · simp only [hmw, Bool.false_eq_true, ↓reduceIte] at h ⊢
      by_cases hmb : G.isMateB v = true
      · simp [hmb] at h
      · by_cases hdp : G.isDrawPos v = true
        · simp [hmb, hdp] at h
        · by_cases hrep : hitRep (some k) v hist = true
          · simp [hmb, hdp, hrep] at h
          · simp only [hmb, hdp, hrep, Bool.false_eq_true, Bool.or_self, ↓reduceIte] at h ⊢
            cases ht : G.turn v with
            | white =>
              rw [ht] at h
              rcases List.any_eq_true.mp h with ⟨e, he, hch⟩
              exact List.any_eq_true.mpr ⟨e, he, ih e.2 (v :: hist) hch⟩
            | black =>
              rw [ht] at h
              simp only [Bool.and_eq_true, List.all_eq_true] at h ⊢
              exact ⟨h.1, fun e he => ih e.2 (v :: hist) (h.2 e he)⟩

theorem winInWKFold_mono_k {k₁ k₂ : Nat} (hk : k₁ ≤ k₂) :
    ∀ (n : Nat) (v : V) (hist : List V),
      G.WinInWKFold k₁ n v hist = true → G.WinInWKFold k₂ n v hist = true := by
  intro n
  induction n with
  | zero => intro _ _ h; exact h
  | succ n ih =>
    intro v hist h
    unfold WinInWKFold at h ⊢
    by_cases hmw : G.isMateW v = true
    · simp [hmw]
    · simp only [hmw, Bool.false_eq_true, ↓reduceIte] at h ⊢
      by_cases hmb : G.isMateB v = true
      · simp [hmb] at h
      · by_cases hdp : G.isDrawPos v = true
        · simp [hmb, hdp] at h
        · by_cases hr1 : hitRep (some k₁) v hist = true
          · simp [hmb, hdp, hr1] at h
          · have hr2 : hitRep (some k₂) v hist = false := by
              cases hr : hitRep (some k₂) v hist with
              | false => rfl
              | true => exact False.elim (hr1 (hitRep_mono (k₁ := some k₁) (k₂ := some k₂) hk v hist hr))
            simp only [hmb, hdp, hr1, hr2, Bool.false_eq_true, Bool.or_self, ↓reduceIte] at h ⊢
            cases ht : G.turn v with
            | white =>
              rw [ht] at h
              rcases List.any_eq_true.mp h with ⟨e, he, hch⟩
              exact List.any_eq_true.mpr ⟨e, he, ih e.2 (v :: hist) hch⟩
            | black =>
              rw [ht] at h
              simp only [Bool.and_eq_true, List.all_eq_true] at h ⊢
              exact ⟨h.1, fun e he => ih e.2 (v :: hist) (h.2 e he)⟩

theorem winInWKFold_mono_n (k : Nat) :
    ∀ (n₁ n₂ : Nat), n₁ ≤ n₂ → ∀ (v : V) (hist : List V),
      G.WinInWKFold k n₁ v hist = true → G.WinInWKFold k n₂ v hist = true := by
  intro n₁
  induction n₁ with
  | zero =>
    intro n₂ _ v hist h
    cases n₂ with
    | zero => exact h
    | succ n₂' => unfold WinInWKFold at h ⊢; simp [h]
  | succ n₁' ih =>
    intro n₂ hle v hist h
    cases n₂ with
    | zero => exact False.elim (Nat.not_succ_le_zero n₁' hle)
    | succ n₂' =>
      unfold WinInWKFold at h ⊢
      split at h
      · rename_i hmw; simp [hmw]
      split at h
      · cases h
      · rename_i hnw hno
        have hnw' : G.isMateW v = false := by cases hc : G.isMateW v <;> simp_all
        have hno' : (G.isMateB v || G.isDrawPos v || hitRep (some k) v hist) = false := by
          cases hc : (G.isMateB v || G.isDrawPos v || hitRep (some k) v hist) <;> simp_all
        simp only [hnw', hno', Bool.false_eq_true, ↓reduceIte]
        cases ht : G.turn v with
        | white =>
          rw [ht] at h
          rcases List.any_eq_true.mp h with ⟨e, he, hch⟩
          exact List.any_eq_true.mpr ⟨e, he, ih n₂' (Nat.le_of_succ_le_succ hle) e.2 (v :: hist) hch⟩
        | black =>
          rw [ht] at h
          simp only [Bool.and_eq_true, List.all_eq_true] at h ⊢
          exact ⟨h.1, fun e he => ih n₂' (Nat.le_of_succ_le_succ hle) e.2 (v :: hist) (h.2 e he)⟩

/-- Purely computable minimum Distance-to-Mate `dtmW v bound` (`≤ bound` iff `WinInW bound v = true`). -/
def dtmW (v : V) : Nat → Nat
  | 0 => if G.WinInW 0 v then 0 else 1
  | n + 1 =>
      let prev := dtmW v n
      if prev ≤ n then prev
      else if G.WinInW (n + 1) v then n + 1
      else n + 2

theorem dtmW_spec (v : V) :
    ∀ (n : Nat),
      (G.WinInW n v = true →
        G.dtmW v n ≤ n ∧
        G.WinInW (G.dtmW v n) v = true ∧
        ∀ d, d < G.dtmW v n → G.WinInW d v = false) ∧
      (G.WinInW n v = false → G.dtmW v n = n + 1) := by
  intro n
  induction n with
  | zero =>
    unfold dtmW
    cases h0 : G.WinInW 0 v with
    | true =>
      simp only [↓reduceIte]
      exact ⟨fun _ => ⟨Nat.le_refl 0, h0, fun _ hd => False.elim (Nat.not_lt_zero _ hd)⟩, fun hc => (by cases hc)⟩
    | false =>
      exact ⟨fun hc => (by cases hc), fun _ => by simp only [Bool.false_eq_true, ↓reduceIte]⟩
  | succ n ih =>
    unfold dtmW
    cases hprev : G.WinInW n v with
    | true =>
      have ⟨hle, hwin, hmin⟩ := ih.1 hprev
      have hsucc := G.winInW_succ n v hprev
      simp only [hle, ↓reduceIte]
      exact ⟨fun _ => ⟨Nat.le_trans hle (Nat.le_succ n), hwin, hmin⟩,
             fun hc => by rw [hsucc] at hc; cases hc⟩
    | false =>
      have hpeq := ih.2 hprev
      have hnotle : ¬ (G.dtmW v n ≤ n) := by rw [hpeq]; exact Nat.not_succ_le_self n
      simp only [hnotle, ↓reduceIte]
      cases hs : G.WinInW (n + 1) v with
      | true =>
        simp only [↓reduceIte]
        refine ⟨fun _ => ⟨Nat.le_refl _, hs, ?_⟩, fun hc => (by cases hc)⟩
        intro d hd
        cases hwd : G.WinInW d v with
        | false => rfl
        | true =>
          have := G.winInW_mono (Nat.le_of_lt_succ hd) v hwd
          rw [hprev] at this; cases this
      | false =>
        exact ⟨fun hc => (by cases hc), fun _ => by simp only [Bool.false_eq_true, ↓reduceIte]⟩

/-- Infinite-horizon strict 2-fold vacuity: any forced win in `≤ bound` plies can be
    executed without repeating ANY board state (`WinInWKFold 2 bound v [] = true`)! -/
theorem winInW_imp_winInWKFold_two (bound : Nat) (v : V) (hw : G.WinInW bound v = true) :
    G.WinInWKFold 2 bound v [] = true := by
  suffices aux : ∀ (d : Nat) (v : V) (hist : List V),
      G.WinInW bound v = true →
      G.dtmW v bound ≤ d →
      (∀ u ∈ hist, G.dtmW v bound < G.dtmW u bound) →
      G.WinInWKFold 2 d v hist = true by
    have ⟨hle, _, _⟩ := (G.dtmW_spec v bound).1 hw
    exact aux bound v [] hw hle (fun _ h => by cases h)
  intro d
  induction d with
  | zero =>
    intro v hist hw0 hle _
    have hd0 : G.dtmW v bound = 0 := Nat.eq_zero_of_le_zero hle
    have hwin0 := ((G.dtmW_spec v bound).1 hw0).2.1
    rw [hd0] at hwin0
    exact hwin0
  | succ d' ih =>
    intro v hist hw0 hle hdtm
    have ⟨_, hwinD, hminD⟩ := (G.dtmW_spec v bound).1 hw0
    cases hd : G.dtmW v bound with
    | zero =>
      rw [hd] at hwinD
      unfold WinInW at hwinD
      unfold WinInWKFold
      simp [hwinD]
    | succ k =>
      have hk_le : k ≤ d' := by
        rw [hd] at hle
        exact Nat.le_of_succ_le_succ hle
      have hnot0 : G.WinInW 0 v = false := hminD 0 (hd ▸ Nat.zero_lt_succ k)
      have hnm : G.isMateW v = false := hnot0
      rw [hd] at hwinD
      unfold WinInW winStepW at hwinD
      simp only [hnm, Bool.false_eq_true, ↓reduceIte] at hwinD
      have hnmb : G.isMateB v = false := by
        cases h : G.isMateB v <;> simp_all
      have hndp : G.isDrawPos v = false := by
        cases h : G.isDrawPos v <;> simp_all
      simp only [hnmb, hndp, Bool.false_eq_true, Bool.or_self, ↓reduceIte] at hwinD
      have hv_nm : v ∉ hist := fun hmem => Nat.lt_irrefl _ (hdtm v hmem)
      have hcnt0 : hist.count v = 0 := List.count_eq_zero.mpr hv_nm
      have hnotRep : hitRep (some 2) v hist = false := by simp [hitRep, hcnt0]
      unfold WinInWKFold
      simp only [hnm, hnmb, hndp, hnotRep, Bool.false_eq_true, Bool.or_self, ↓reduceIte]
      have hk_le_bound : k ≤ bound := by
        have h1 := ((G.dtmW_spec v bound).1 hw0).1
        rw [hd] at h1
        exact Nat.le_trans (Nat.le_succ k) h1
      cases ht : G.turn v with
      | white =>
        rw [ht] at hwinD
        rcases List.any_eq_true.mp hwinD with ⟨e, he, hch⟩
        have hch_b : G.WinInW bound e.2 = true := G.winInW_mono hk_le_bound e.2 hch
        have hch_dtm_le : G.dtmW e.2 bound ≤ k := by
          cases hcmp : Nat.lt_or_ge k (G.dtmW e.2 bound) with
          | inl hlt =>
            have hf := ((G.dtmW_spec e.2 bound).1 hch_b).2.2 k hlt
            rw [hch] at hf; cases hf
          | inr hge => exact hge
        have hch_lt_v : G.dtmW e.2 bound < G.dtmW v bound :=
          hd ▸ Nat.lt_succ_of_le hch_dtm_le
        have hdtm_next : ∀ u ∈ v :: hist, G.dtmW e.2 bound < G.dtmW u bound := by
          intro u hu
          rcases List.mem_cons.mp hu with rfl | hmem
          · exact hch_lt_v
          · exact Nat.lt_trans hch_lt_v (hdtm u hmem)
        exact List.any_eq_true.mpr ⟨e, he, ih e.2 (v :: hist) hch_b
          (Nat.le_trans hch_dtm_le hk_le) hdtm_next⟩
      | black =>
        rw [ht] at hwinD
        simp only [Bool.and_eq_true, List.all_eq_true] at hwinD ⊢
        refine ⟨hwinD.1, ?_⟩
        intro e he
        have hch := hwinD.2 e he
        have hch_b : G.WinInW bound e.2 = true := G.winInW_mono hk_le_bound e.2 hch
        have hch_dtm_le : G.dtmW e.2 bound ≤ k := by
          cases hcmp : Nat.lt_or_ge k (G.dtmW e.2 bound) with
          | inl hlt =>
            have hf := ((G.dtmW_spec e.2 bound).1 hch_b).2.2 k hlt
            rw [hch] at hf; cases hf
          | inr hge => exact hge
        have hch_lt_v : G.dtmW e.2 bound < G.dtmW v bound :=
          hd ▸ Nat.lt_succ_of_le hch_dtm_le
        have hdtm_next : ∀ u ∈ v :: hist, G.dtmW e.2 bound < G.dtmW u bound := by
          intro u hu
          rcases List.mem_cons.mp hu with rfl | hmem
          · exact hch_lt_v
          · exact Nat.lt_trans hch_lt_v (hdtm u hmem)
        exact ih e.2 (v :: hist) hch_b (Nat.le_trans hch_dtm_le hk_le) hdtm_next

/-- Infinite-horizon minimax value with mandatory `k`-fold repetition from empty history. -/
def valInfKFold (F : FiniteType V) (k : Nat) (v : V) : GameVal :=
  if G.WinInWKFold k F.elems.length v [] then .whiteWin
  else if G.WinInBKFold k F.elems.length v [] then .blackWin
  else .draw

/-- **Infinite-Horizon `k`-Fold Vacuity (`K = ∞`, ALL `k ≥ 2`):**
    Even with NO move-limit draw rule (`K = ∞`), from empty history `[]`,
    `val^{∞, k}(v) = val^{∞, ∞}(v)` for EVERY `k ≥ 2`! -/
theorem valInfKFold_eq_valInf (F : FiniteType V) {k : Nat} (hk : 2 ≤ k) (v : V) :
    G.valInfKFold F k v = G.valInf F v := by
  have hw_iff : G.WinInWKFold k F.elems.length v [] = G.WinInW F.elems.length v := by
    cases h : G.WinInW F.elems.length v with
    | true =>
      exact G.winInWKFold_mono_k hk F.elems.length v [] (G.winInW_imp_winInWKFold_two F.elems.length v h)
    | false =>
      cases h2 : G.WinInWKFold k F.elems.length v [] with
      | false => rfl
      | true =>
        have := G.winInWKFold_imp_winInW k F.elems.length v [] h2
        rw [h] at this; cases this
  have hb_iff : G.WinInBKFold k F.elems.length v [] = G.WinInB F.elems.length v := by
    unfold WinInBKFold WinInB
    cases h : G.flipColor.WinInW F.elems.length v with
    | true =>
      exact G.flipColor.winInWKFold_mono_k hk F.elems.length v []
        (G.flipColor.winInW_imp_winInWKFold_two F.elems.length v h)
    | false =>
      cases h2 : G.flipColor.WinInWKFold k F.elems.length v [] with
      | false => rfl
      | true =>
        have := G.flipColor.winInWKFold_imp_winInW k F.elems.length v [] h2
        rw [h] at this; cases this
  unfold valInfKFold valInf
  rw [hw_iff, hb_iff]

/-- **HEADLINE THEOREM 2 — Universal Contraction-Toward-Zero Monotonicity (`K₁ ≤ K₂ ≤ ∞`):**
    For ANY `K₁ ≤ K₂`, ANY repetition caps `k₁, k₂ ≥ 2`, and ANY reset state `s` (`hm = 0, hist = []`):
      1. `val^{K₁, k₁}(s) ≤₀ val^{K₂, k₂}(s) ≤₀ val^{∞}(s)`,
      2. Explicit implication form: `+1` at `K₁` implies `+1` at `K₂` and `∞`;
         `-1` at `K₁` implies `-1` at `K₂` and `∞`,
      3. Magnitude + nonzero-preservation form: `|val^{K₁}| ≤ |val^{K₂}| ≤ |val^{∞}|`,
         and whenever `val^{K₁} ≠ 0`, `val^{K₁} = val^{K₂} = val^{∞}`. -/
theorem universal_contraction_toward_zero (F : FiniteType V)
    {K₁ K₂ k₁ k₂ : Nat} (hK : K₁ ≤ K₂) (hk₁ : 2 ≤ k₁) (hk₂ : 2 ≤ k₂) (s : V) :
    let v1 := G.valK K₁ (some k₁) s 0 []
    let v2 := G.valK K₂ (some k₂) s 0 []
    let vInf := G.valInf F s
    GameVal.ContractLe v1 v2 ∧
    GameVal.ContractLe v2 vInf ∧
    (v1 = .whiteWin → v2 = .whiteWin ∧ vInf = .whiteWin) ∧
    (v1 = .blackWin → v2 = .blackWin ∧ vInf = .blackWin) ∧
    (v1.abs ≤ v2.abs ∧ (v1 ≠ .draw → v1 = v2)) ∧
    (v2.abs ≤ vInf.abs ∧ (v2 ≠ .draw → v2 = vInf)) := by
  intro v1 v2 vInf
  have hv1_eq : v1 = G.valK K₁ none s 0 [] := (G.fide_2player_kfold_value_vacuity K₁ hk₁ s 0).1
  have hv2_eq : v2 = G.valK K₂ none s 0 [] := (G.fide_2player_kfold_value_vacuity K₂ hk₂ s 0).1
  have h12 : GameVal.ContractLe v1 v2 := by
    rw [hv1_eq, hv2_eq]
    exact G.valK_clock_cap_mono hK none s 0 []
  have h2i : GameVal.ContractLe v2 vInf := G.valK_contractLe_valInf F K₂ (some k₂) s 0 []
  have h1i : GameVal.ContractLe v1 vInf := GameVal.ContractLe.trans h12 h2i
  exact ⟨h12, h2i,
    fun hw => ⟨GameVal.contractLe_whiteWin h12 hw, GameVal.contractLe_whiteWin h1i hw⟩,
    fun hb => ⟨GameVal.contractLe_blackWin h12 hb, GameVal.contractLe_blackWin h1i hb⟩,
    (GameVal.contractLe_iff_abs_and_eq v1 v2).mp h12,
    (GameVal.contractLe_iff_abs_and_eq v2 vInf).mp h2i⟩

/-- **Complete Official FIDE 50-Move / 75-Move / Infinite-Horizon Master Scoreboard Chain:**
    At every reset state `s` (`hm = 0, hist = []`, in particular `startpos`):
      `val^{100, 2}(s) = val^{100, 3}_claim(s) = val^{100, ∞}(s)`
        `≤₀ val^{150, 2}(s) = val^{150, 5}(s) = val^{150, ∞}(s)`
        `≤₀ val^{∞, 2}(s) = val^{∞, 3}(s) = val^{∞, 5}(s) = val^{∞, ∞}(s)`.
    In particular, proving `val^{∞}(s) = draw` immediately certifies BOTH FIDE 75-move+5-fold
    and FIDE 50-move+3-fold draw! -/
theorem fide_50_75_inf_master_chain (F : FiniteType V) (s : V) :
    -- 50-move (`K = 100`) k-fold vacuity (mandatory & full FIDE claimable inside 75-move/5-fold)
    (G.valK 100 (some 2) s 0 [] = G.valK 100 none s 0 [] ∧
     G.valClaimFull 150 (some 5) 100 (some 3) s 0 [] = G.valK 100 none s 0 []) ∧
    -- 75-move (`K = 150`) k-fold vacuity
    (G.valK 150 (some 2) s 0 [] = G.valK 150 none s 0 [] ∧
     G.valK 150 (some 5) s 0 [] = G.valK 150 none s 0 []) ∧
    -- Infinite horizon (`K = ∞`) k-fold vacuity
    (G.valInfKFold F 2 s = G.valInf F s ∧
     G.valInfKFold F 3 s = G.valInf F s ∧
     G.valInfKFold F 5 s = G.valInf F s) ∧
    -- Universal contraction-toward-zero chain `val^{50} ≤₀ val^{75} ≤₀ val^{∞}`
    GameVal.ContractLe (G.valK 100 (some 3) s 0 []) (G.valK 150 (some 5) s 0 []) ∧
    GameVal.ContractLe (G.valK 150 (some 5) s 0 []) (G.valInf F s) ∧
    -- Draw inheritance corollary
    (G.valInf F s = .draw →
      G.valK 150 (some 5) s 0 [] = .draw ∧
      G.valClaimFull 150 (some 5) 100 (some 3) s 0 [] = .draw) := by
  have h100_2 := (G.fide_2player_kfold_value_vacuity 100 (Nat.le_refl 2) s 0).1
  have h100_3 := (G.fide_2player_kfold_value_vacuity 100 (by decide : 2 ≤ 3) s 0).1
  have h100_claim := G.fide_2player_fullClaim_kfold_vacuity (K_mand := 150) (K_claim := 100)
    (k_claim := 3) (k_mand := some 5) (by decide) (by decide) (by decide) (by decide : 3 ≤ 5) s
  have h150_2 := (G.fide_2player_kfold_value_vacuity 150 (Nat.le_refl 2) s 0).1
  have h150_5 := (G.fide_2player_kfold_value_vacuity 150 (by decide : 2 ≤ 5) s 0).1
  have hinf_2 := G.valInfKFold_eq_valInf F (Nat.le_refl 2) s
  have hinf_3 := G.valInfKFold_eq_valInf F (by decide : 2 ≤ 3) s
  have hinf_5 := G.valInfKFold_eq_valInf F (by decide : 2 ≤ 5) s
  have hc := G.universal_contraction_toward_zero F (K₁ := 100) (K₂ := 150) (k₁ := 3) (k₂ := 5)
    (by decide) (by decide) (by decide) s
  refine ⟨⟨h100_2, h100_claim⟩, ⟨h150_2, h150_5⟩, ⟨hinf_2, hinf_3, hinf_5⟩, hc.1, hc.2.1, ?_⟩
  intro hdraw
  have h75d : G.valK 150 (some 5) s 0 [] = .draw :=
    GameVal.contractLe_eq_draw_of_right_draw (hdraw ▸ hc.2.1)
  have h50d : G.valK 100 (some 3) s 0 [] = .draw :=
    GameVal.contractLe_eq_draw_of_right_draw (h75d ▸ hc.1)
  exact ⟨h75d, by rw [h100_claim, ← h100_3, h50d]⟩

end EpochGame

/-!
## Part 6: `τ`-Symmetry, Strategy-Stealing Pass Corollary, & Parity-Cage Obstruction
-/

/-- **Abstract `τ`-Fixed-Point Draw Theorem:**
    For ANY value map `val : V → GameVal` admitting a value-negating symmetry `τ`
    (`∀ s, val (τ s) = (val s).neg`), any `τ`-fixed state `τ(s) = s` is unconditionally
    a draw (`val s = .draw`). -/
theorem abstract_tau_fixed_point_draw {V : Type} (val : V → GameVal) (tau : V → V)
    (hanti : ∀ s, val (tau s) = (val s).neg) {s : V} (hfix : tau s = s) :
    val s = .draw := by
  have h := hanti s
  rw [hfix] at h
  cases hv : val s <;> rw [hv] at h <;> cases h <;> rfl

/-- Color-flip symmetric finite epoch-graded two-player game (modeling chess's exact
    rank-reflection + color-swap involution `τ`). -/
structure SymEpochGame (V : Type) [DecidableEq V] extends EpochGame V where
  tau : V → V
  tau_invol : ∀ v, tau (tau v) = v
  tau_turn : ∀ v, turn (tau v) = (turn v).flip
  tau_isMateW : ∀ v, isMateW (tau v) = isMateB v
  tau_isDrawPos : ∀ v, isDrawPos (tau v) = isDrawPos v
  tau_rank : ∀ v, rank (tau v) = rank v
  tau_moves_mem : ∀ {v r v'}, (r, v') ∈ moves v ↔ (r, tau v') ∈ moves (tau v)

namespace SymEpochGame

variable {V : Type} [DecidableEq V] (G : SymEpochGame V)

/-- Turn-alternation forces `τ` to be strictly fixed-point-free (`∀ v, τ(v) ≠ v`),
    explaining why `τ(startpos) ≠ startpos` in standard turn-based chess! -/
theorem tau_fpf (v : V) : G.tau v ≠ v := by
  intro h
  have ht := G.tau_turn v
  rw [h] at ht
  exact Color.flip_ne (G.turn v) ht.symm

theorem tau_isMateB (v : V) : G.isMateB (G.tau v) = G.isMateW v := by
  have h := G.tau_isMateW (G.tau v)
  rw [G.tau_invol v] at h
  exact h.symm

theorem tau_inj {u v : V} (h : G.tau u = G.tau v) : u = v := by
  have := congrArg G.tau h
  rwa [G.tau_invol, G.tau_invol] at this

theorem count_map_tau (hist : List V) (v : V) :
    (hist.map G.tau).count (G.tau v) = hist.count v := by
  induction hist with
  | nil => rfl
  | cons a t ih =>
    simp only [List.map_cons, List.count_cons, ih]
    by_cases h : a = v
    · subst h; simp
    · have hne : G.tau a ≠ G.tau v := fun heq => h (G.tau_inj heq)
      simp [beq_false_of_ne h, beq_false_of_ne hne]

theorem hitRep_tau (kRep : Option Nat) (v : V) (hist : List V) :
    EpochGame.hitRep kRep (G.tau v) (hist.map G.tau) = EpochGame.hitRep kRep v hist := by
  cases kRep with
  | none => rfl
  | some k => simp [EpochGame.hitRep, G.count_map_tau]

theorem measure_tau (K : Nat) (v : V) (hm : Nat) :
    G.toEpochGame.measure K (G.tau v) hm = G.toEpochGame.measure K v hm := by
  unfold EpochGame.measure
  rw [G.tau_rank]

/-- **Exact `τ`-Antisymmetry of Full-FIDE `(K, k)` Minimax Value (`Z2` Theorem 1.2):**
    `val^{K, k}(τ(v), hm, hist.map τ) = -val^{K, k}(v, hm, hist)`. -/
theorem valK_tau (K : Nat) (kRep : Option Nat) (v : V) (hm : Nat) (hist : List V) :
    G.toEpochGame.valK K kRep (G.tau v) hm (hist.map G.tau) =
      (G.toEpochGame.valK K kRep v hm hist).neg := by
  unfold EpochGame.valK EpochGame.valDraw
  rw [G.measure_tau]
  suffices aux : ∀ (fuel : Nat) (v : V) (hm : Nat) (hist : List V),
      G.toEpochGame.valDrawFuel K (EpochGame.repDraw kRep) fuel (G.tau v) hm (hist.map G.tau) =
        (G.toEpochGame.valDrawFuel K (EpochGame.repDraw kRep) fuel v hm hist).neg by
    exact aux (G.toEpochGame.measure K v hm) v hm hist
  intro fuel
  induction fuel with
  | zero =>
    intro v hm hist
    unfold EpochGame.valDrawFuel EpochGame.repDraw
    rw [G.tau_isMateW, G.tau_isMateB, G.tau_isDrawPos, G.hitRep_tau]
    by_cases hw : G.isMateW v = true
    · have hnb : G.isMateB v = false := by
        cases hb : G.isMateB v with
        | false => rfl
        | true => exact False.elim (G.mate_disjoint v ⟨hw, hb⟩)
      simp [hw, hnb]
    · by_cases hb : G.isMateB v = true
      · simp [hw, hb]
      · simp [hw, hb]
  | succ fuel' ih =>
    intro v hm hist
    rw [G.toEpochGame.valDrawFuel_def, G.toEpochGame.valDrawFuel_def]
    change (if G.isMateW (G.tau v) then _ else if G.isMateB (G.tau v) then _
      else if G.isDrawPos (G.tau v) then _ else if K ≤ hm then _
      else if EpochGame.hitRep kRep (G.tau v) (hist.map G.tau) then _ else _) =
      GameVal.neg (if G.isMateW v then _ else if G.isMateB v then _
      else if G.isDrawPos v then _ else if K ≤ hm then _
      else if EpochGame.hitRep kRep v hist then _ else _)
    rw [G.tau_isMateW, G.tau_isMateB, G.tau_isDrawPos, G.hitRep_tau]
    by_cases hw : G.isMateW v = true
    · have hnb : G.isMateB v = false := by
        cases hb : G.isMateB v with
        | false => rfl
        | true => exact False.elim (G.mate_disjoint v ⟨hw, hb⟩)
      simp [hw, hnb]
    · by_cases hb : G.isMateB v = true
      · simp [hw, hb]
      · simp only [hw, hb, Bool.false_eq_true, ↓reduceIte]
        split
        · rfl
        split
        · rfl
        split
        · rfl
        · rw [G.tau_turn, ← GameVal.bestList_flip_map_neg]
          apply GameVal.bestList_mem_congr
          intro x
          constructor
          · intro hm1
            rcases List.mem_map.mp hm1 with ⟨⟨r, w⟩, hmw, rfl⟩
            have hw_orig : (r, G.tau w) ∈ G.moves v := by
              rw [G.tau_moves_mem, G.tau_invol]; exact hmw
            have hih := ih (G.tau w) (if r then 0 else hm + 1) (v :: hist)
            rw [G.tau_invol w, List.map_cons] at hih
            dsimp only
            rw [hih]
            exact List.mem_map.mpr ⟨_, List.mem_map.mpr ⟨(r, G.tau w), hw_orig, rfl⟩, rfl⟩
          · intro hm2
            rcases List.mem_map.mp hm2 with ⟨_, hm3, rfl⟩
            rcases List.mem_map.mp hm3 with ⟨⟨r, u⟩, hmu, rfl⟩
            have hu_tau : (r, G.tau u) ∈ G.moves (G.tau v) := G.tau_moves_mem.mp hmu
            have hih := ih u (if r then 0 else hm + 1) (v :: hist)
            rw [List.map_cons] at hih
            exact List.mem_map.mpr ⟨(r, G.tau u), hu_tau, hih⟩

/-- Exact `τ`-antisymmetry of Zermelo `WinInW` / `WinInB` and `valInf` (`Z2` Theorem 1.1). -/
theorem winInW_tau (n : Nat) (v : V) :
    G.toEpochGame.WinInW n (G.tau v) = G.toEpochGame.WinInB n v := by
  have hB_succ : ∀ (m : Nat) (u : V),
      G.toEpochGame.WinInB (m + 1) u =
        if G.isMateB u then true
        else if G.isMateW u || G.isDrawPos u then false
        else
          match G.turn u with
          | .white => !(G.moves u).isEmpty && (G.moves u).all (fun e => G.toEpochGame.WinInB m e.2)
          | .black => (G.moves u).any (fun e => G.toEpochGame.WinInB m e.2) := by
    intro m u
    change G.toEpochGame.flipColor.winStepW (G.toEpochGame.WinInB m) u = _
    unfold EpochGame.winStepW
    cases h : G.turn u <;> simp [EpochGame.flipColor, h]
  induction n generalizing v with
  | zero =>
    exact G.tau_isMateW v
  | succ n ih =>
    rw [hB_succ n v]
    unfold EpochGame.WinInW EpochGame.winStepW
    rw [G.tau_isMateW, G.tau_isMateB, G.tau_isDrawPos, G.tau_turn]
    by_cases hmb : G.isMateB v = true
    · simp [hmb]
    · by_cases hmw : G.isMateW v = true
      · simp [hmb, hmw]
      · by_cases hdp : G.isDrawPos v = true
        · simp [hmb, hmw, hdp]
        · simp only [hmb, hmw, hdp, Bool.false_eq_true, Bool.or_self, ↓reduceIte]
          cases G.turn v with
          | white =>
            simp only [Color.flip_white]
            apply Bool.eq_iff_iff.mpr
            simp only [Bool.and_eq_true, Bool.not_eq_true', List.isEmpty_eq_false_iff_exists_mem,
              List.all_eq_true]
            constructor
            · rintro ⟨⟨⟨r₀, w₀⟩, h₀⟩, hall⟩
              refine ⟨⟨(r₀, G.tau w₀), by rw [G.tau_moves_mem, G.tau_invol]; exact h₀⟩, ?_⟩
              intro ⟨r, u⟩ hmem
              rw [← ih u]
              exact hall (r, G.tau u) (G.tau_moves_mem.mp hmem)
            · rintro ⟨⟨⟨r₀, u₀⟩, h₀⟩, hall⟩
              refine ⟨⟨(r₀, G.tau u₀), G.tau_moves_mem.mp h₀⟩, ?_⟩
              intro ⟨r, w⟩ hmem
              have horig : (r, G.tau w) ∈ G.moves v := by
                rw [G.tau_moves_mem, G.tau_invol]; exact hmem
              have h := ih (G.tau w)
              rw [G.tau_invol] at h
              rw [h]
              exact hall (r, G.tau w) horig
          | black =>
            simp only [Color.flip_black]
            apply Bool.eq_iff_iff.mpr
            simp only [List.any_eq_true]
            constructor
            · rintro ⟨⟨r, w⟩, hmem, hw'⟩
              have horig : (r, G.tau w) ∈ G.moves v := by
                rw [G.tau_moves_mem, G.tau_invol]; exact hmem
              have h := ih (G.tau w)
              rw [G.tau_invol] at h
              exact ⟨(r, G.tau w), horig, h ▸ hw'⟩
            · rintro ⟨⟨r, u⟩, hmem, hb'⟩
              exact ⟨(r, G.tau u), G.tau_moves_mem.mp hmem, (ih u).symm ▸ hb'⟩

theorem valInf_tau (F : FiniteType V) (v : V) :
    G.toEpochGame.valInf F (G.tau v) = (G.toEpochGame.valInf F v).neg := by
  have hb_tau : ∀ n u, G.toEpochGame.WinInB n (G.tau u) = G.toEpochGame.WinInW n u := by
    intro n u
    have h := G.winInW_tau n (G.tau u)
    rw [G.tau_invol u] at h
    exact h.symm
  cases h : G.toEpochGame.valInf F v with
  | whiteWin =>
    rcases (G.toEpochGame.valInf_eq_whiteWin_iff F v).mp h with ⟨n, hn⟩
    exact (G.toEpochGame.valInf_eq_blackWin_iff F (G.tau v)).mpr ⟨n, by rw [hb_tau]; exact hn⟩
  | blackWin =>
    rcases (G.toEpochGame.valInf_eq_blackWin_iff F v).mp h with ⟨n, hn⟩
    exact (G.toEpochGame.valInf_eq_whiteWin_iff F (G.tau v)).mpr ⟨n, by rw [G.winInW_tau]; exact hn⟩
  | draw =>
    cases h2 : G.toEpochGame.valInf F (G.tau v) with
    | draw => rfl
    | whiteWin =>
      rcases (G.toEpochGame.valInf_eq_whiteWin_iff F (G.tau v)).mp h2 with ⟨n, hn⟩
      rw [G.winInW_tau] at hn
      have hb := (G.toEpochGame.valInf_eq_blackWin_iff F v).mpr ⟨n, hn⟩
      rw [h] at hb; cases hb
    | blackWin =>
      rcases (G.toEpochGame.valInf_eq_blackWin_iff F (G.tau v)).mp h2 with ⟨n, hn⟩
      rw [hb_tau] at hn
      have hw := (G.toEpochGame.valInf_eq_whiteWin_iff F v).mpr ⟨n, hn⟩
      rw [h] at hw; cases hw

/-- **One-ply tempo pass for mandatory finite caps and the infinite-horizon value**
    If White to move at reset state `s` has a legal 1-ply move directly to `τ(s)`
    (even a QUIET move incrementing `hm: 0 → 1`!), then White CANNOT lose (`val(s) ≠ blackWin`,
    i.e., `val(s) ≥ 0`) under BOTH finite FIDE `(K, k)` rules (all `K`, all `k ≥ 2` and `k = ∞`)
    AND infinite-horizon `valInf`!
    *Proof key:* Clock Monotonicity bridges `hm = 1` back to `hm = 0`, where `τ`-antisymmetry
    forces `.blackWin = .whiteWin`, contradiction! -/
theorem strategy_stealing_onePly_pass (F : FiniteType V) (K : Nat)
    {s : V} {r : Bool} (ht : G.turn s = .white) (hpass : (r, G.tau s) ∈ G.moves s) :
    G.toEpochGame.valK K none s 0 [] ≠ .blackWin ∧
    (∀ k : Nat, 2 ≤ k → G.toEpochGame.valK K (some k) s 0 [] ≠ .blackWin) ∧
    G.toEpochGame.valInf F s ≠ .blackWin := by
  have hnb : G.isMateB s = false := by
    cases h : G.isMateB s with
    | false => rfl
    | true =>
      have hemp := G.mateB_no_moves s h
      rw [hemp] at hpass; cases hpass
  have hnw : G.isMateW s = false := by
    cases h : G.isMateW s with
    | false => rfl
    | true =>
      have hemp := G.mateW_no_moves s h
      rw [hemp] at hpass; cases hpass
  have hK_none : G.toEpochGame.valK K none s 0 [] ≠ .blackWin := by
    intro hb
    rw [G.toEpochGame.valK_none_hist_irrel] at hb
    have hunf := hb
    rw [G.toEpochGame.valNoRep_unfold] at hunf
    simp only [hnw, hnb, Bool.false_eq_true, ↓reduceIte] at hunf
    by_cases hdp : G.isDrawPos s = true
    · simp [hdp] at hunf
    · by_cases hK0 : K ≤ 0
      · simp [hdp, hK0] at hunf
      · simp only [hdp, hK0, ht, GameVal.bestList, Bool.false_eq_true, ↓reduceIte] at hunf
        have hmap_ne : (G.moves s).map (fun e => G.toEpochGame.valNoRep K e.2 (if e.1 then 0 else 1)) ≠ [] := by
          cases hmv : G.moves s with
          | nil => rw [hmv] at hpass; cases hpass
          | cons _ _ => simp
        have hall := (GameVal.bestWhite_eq_blackWin_iff _ hmap_ne).mp hunf
        have htau_hm : G.toEpochGame.valNoRep K (G.tau s) (if r then 0 else 1) = .blackWin :=
          hall _ (List.mem_map.mpr ⟨(r, G.tau s), hpass, rfl⟩)
        have htau_0 : G.toEpochGame.valNoRep K (G.tau s) 0 = .blackWin :=
          GameVal.contractLe_blackWin
            (G.toEpochGame.valNoRep_clock_mono K (Nat.zero_le _) (G.tau s)) htau_hm
        have hsym := G.valK_tau K none s 0 []
        simp only [List.map_nil, G.toEpochGame.valK_none_hist_irrel] at hsym
        rw [htau_0, hb] at hsym
        cases hsym
  have hK_k : ∀ k : Nat, 2 ≤ k → G.toEpochGame.valK K (some k) s 0 [] ≠ .blackWin := by
    intro k hk
    rw [(G.toEpochGame.fide_2player_kfold_value_vacuity K hk s 0).1]
    exact hK_none
  have hInf : G.toEpochGame.valInf F s ≠ .blackWin := by
    intro hb
    rcases (G.toEpochGame.valInf_eq_blackWin_iff F s).mp hb with ⟨n, hn⟩
    cases n with
    | zero =>
      unfold EpochGame.WinInB EpochGame.WinInW EpochGame.flipColor at hn
      dsimp only at hn; rw [hnb] at hn; cases hn
    | succ n' =>
      unfold EpochGame.WinInB EpochGame.WinInW EpochGame.winStepW EpochGame.flipColor at hn
      dsimp only at hn
      simp only [hnb, hnw, Bool.false_eq_true, Bool.false_or, ↓reduceIte] at hn
      by_cases hdp : G.isDrawPos s = true
      · simp [hdp] at hn
      · simp only [hdp, ht, Color.flip_white, Bool.false_eq_true, ↓reduceIte,
          Bool.and_eq_true, List.all_eq_true] at hn
        have htau_b : G.toEpochGame.WinInB n' (G.tau s) = true := hn.2 (r, G.tau s) hpass
        have htau_val : G.toEpochGame.valInf F (G.tau s) = .blackWin :=
          (G.toEpochGame.valInf_eq_blackWin_iff F (G.tau s)).mpr ⟨n', htau_b⟩
        have hsym := G.valInf_tau F s
        rw [htau_val, hb] at hsym
        cases hsym
  exact ⟨hK_none, hK_k, hInf⟩

/-- **Sole-Pass-Move Exact Draw Corollary:**
    If `(r, τ(s))` is the ONLY legal move from `s`, then `val^{K, k}(s) = val^{∞}(s) = .draw`! -/
theorem sole_pass_move_draw (F : FiniteType V) (K : Nat)
    {s : V} {r : Bool} (ht : G.turn s = .white) (hsole : G.moves s = [(r, G.tau s)]) :
    G.toEpochGame.valK K none s 0 [] = .draw ∧
    (∀ k : Nat, 2 ≤ k → G.toEpochGame.valK K (some k) s 0 [] = .draw) ∧
    G.toEpochGame.valInf F s = .draw := by
  have hpass : (r, G.tau s) ∈ G.moves s := by rw [hsole]; exact List.mem_cons_self
  have ⟨hnbK, _, hnbI⟩ := G.strategy_stealing_onePly_pass F K ht hpass
  have hnb : G.isMateB s = false := by
    cases h : G.isMateB s with
    | false => rfl
    | true => have := G.mateB_no_moves s h; rw [hsole] at this; cases this
  have hnw : G.isMateW s = false := by
    cases h : G.isMateW s with
    | false => rfl
    | true => have := G.mateW_no_moves s h; rw [hsole] at this; cases this
  have hInf_draw : G.toEpochGame.valInf F s = .draw := by
    cases hv : G.toEpochGame.valInf F s with
    | draw => rfl
    | blackWin => exact absurd hv hnbI
    | whiteWin =>
      rcases (G.toEpochGame.valInf_eq_whiteWin_iff F s).mp hv with ⟨n, hn⟩
      cases n with
      | zero => rw [EpochGame.WinInW, hnw] at hn; cases hn
      | succ n' =>
        unfold EpochGame.WinInW EpochGame.winStepW at hn
        simp only [hnw, hnb, Bool.false_eq_true, Bool.false_or, ↓reduceIte] at hn
        by_cases hdp : G.isDrawPos s = true
        · simp [hdp] at hn
        · simp only [hdp, ht, hsole, Bool.false_eq_true, ↓reduceIte,
            List.any_cons, List.any_nil, Bool.or_false] at hn
          have htau_w : G.toEpochGame.valInf F (G.tau s) = .whiteWin :=
            (G.toEpochGame.valInf_eq_whiteWin_iff F (G.tau s)).mpr ⟨n', hn⟩
          have hsym := G.valInf_tau F s
          rw [htau_w, hv] at hsym
          cases hsym
  have hK_none_draw : G.toEpochGame.valK K none s 0 [] = .draw :=
    GameVal.contractLe_eq_draw_of_right_draw
      (hInf_draw ▸ G.toEpochGame.valK_contractLe_valInf F K none s 0 [])
  have hK_k_draw : ∀ k : Nat, 2 ≤ k → G.toEpochGame.valK K (some k) s 0 [] = .draw := by
    intro k hk
    rw [(G.toEpochGame.fide_2player_kfold_value_vacuity K hk s 0).1]
    exact hK_none_draw
  exact ⟨hK_none_draw, hK_k_draw, hInf_draw⟩

/-- Multi-ply adversarially forced reachability: White has a strategy from `v` forcing
    arrival at `target` within `n` plies against ALL Black replies (before hitting
    `isMateB` or `isDrawPos`). -/
def WhiteCanForce (target : V) : Nat → V → Bool
  | 0, v => decide (v = target)
  | n + 1, v =>
      if v = target then true
      else if G.isMateB v || G.isDrawPos v then false
      else
        match G.turn v with
        | .white => (G.moves v).any (fun e => WhiteCanForce target n e.2)
        | .black => !(G.moves v).isEmpty && (G.moves v).all (fun e => WhiteCanForce target n e.2)

/-- **General Adversarially Forced Tempo-Pass Strategy-Stealing Theorem (`Z2` Prop 2.3(1)):**
    If White has ANY adversarially forced `n`-ply strategy from `s` reaching `τ(s)`
    (against every Black reply), then `valInf F s ≠ .blackWin` (`valInf F s ≥ 0`)! -/
theorem strategy_stealing_forced_tau (F : FiniteType V) (n : Nat) (s : V)
    (hforce : G.WhiteCanForce (G.tau s) n s = true) :
    G.toEpochGame.valInf F s ≠ .blackWin := by
  have hgen : ∀ (m : Nat) (v target : V),
      G.WhiteCanForce target m v = true →
      G.toEpochGame.valInf F v = .blackWin →
      G.toEpochGame.valInf F target = .blackWin := by
    intro m
    induction m with
    | zero =>
      intro v target hf hb
      unfold WhiteCanForce at hf
      have heq : v = target := of_decide_eq_true hf
      rwa [← heq]
    | succ m ih =>
      intro v target hf hb
      unfold WhiteCanForce at hf
      by_cases heq : v = target
      · rwa [← heq]
      · simp only [heq, ↓reduceIte] at hf
        by_cases hmb : G.isMateB v = true
        · simp [hmb] at hf
        · by_cases hdp : G.isDrawPos v = true
          · simp [hmb, hdp] at hf
          · simp only [hmb, hdp, Bool.false_eq_true, Bool.or_self, ↓reduceIte] at hf
            rcases (G.toEpochGame.valInf_eq_blackWin_iff F v).mp hb with ⟨k, hk⟩
            cases k with
            | zero =>
              unfold EpochGame.WinInB EpochGame.WinInW EpochGame.flipColor at hk
              dsimp only at hk; exact absurd hk hmb
            | succ k' =>
              unfold EpochGame.WinInB EpochGame.WinInW EpochGame.winStepW EpochGame.flipColor at hk
              dsimp only at hk
              by_cases hmw : G.isMateW v = true
              · simp [hmb, hmw] at hk
              · simp only [hmb, hmw, hdp, Bool.false_eq_true, Bool.or_self, ↓reduceIte] at hk
                cases ht : G.turn v with
                | white =>
                  rw [ht] at hf hk
                  simp only [Color.flip_white, Bool.and_eq_true, List.all_eq_true] at hk
                  rcases List.any_eq_true.mp hf with ⟨e, he, hf'⟩
                  have hb' : G.toEpochGame.valInf F e.2 = .blackWin :=
                    (G.toEpochGame.valInf_eq_blackWin_iff F e.2).mpr ⟨k', hk.2 e he⟩
                  exact ih e.2 target hf' hb'
                | black =>
                  rw [ht] at hf hk
                  simp only [Color.flip_black, List.any_eq_true] at hk
                  simp only [Bool.and_eq_true, List.all_eq_true] at hf
                  rcases hk with ⟨e, he, hk'⟩
                  have hb' : G.toEpochGame.valInf F e.2 = .blackWin :=
                    (G.toEpochGame.valInf_eq_blackWin_iff F e.2).mpr ⟨k', hk'⟩
                  exact ih e.2 target (hf.2 e he) hb'
  intro hb
  have htau_b := hgen n s (G.tau s) hforce hb
  have hsym := G.valInf_tau F s
  rw [htau_b, hb] at hsym
  cases hsym

/-- Finite-clock multi-ply adversarially forced tempo-pass strategy-stealing:
    if White can unilaterally force arrival at `τ(s)` within `n` plies without ever
    hitting `isMateB`, `isDrawPos`, or `hm ≥ K` along the way, then `val^{K, k}(s, 0) ≠ blackWin`
    for ALL `k ≥ 2` and `k = ∞`! -/
theorem strategy_stealing_forced_tau_clock (K : Nat) (n : Nat) (s : V)
    (hforce : G.WhiteCanForce (G.tau s) n s = true) :
    G.toEpochGame.valK K none s 0 [] ≠ .blackWin ∧
    (∀ k : Nat, 2 ≤ k → G.toEpochGame.valK K (some k) s 0 [] ≠ .blackWin) := by
  have hgen : ∀ (m : Nat) (v target : V) (hm : Nat),
      G.WhiteCanForce target m v = true →
      G.toEpochGame.valNoRep K v hm = .blackWin →
      ∃ hm', G.toEpochGame.valNoRep K target hm' = .blackWin := by
    intro m
    induction m with
    | zero =>
      intro v target hm hf hb
      unfold WhiteCanForce at hf
      have heq : v = target := of_decide_eq_true hf
      exact ⟨hm, heq ▸ hb⟩
    | succ m ih =>
      intro v target hm hf hb
      unfold WhiteCanForce at hf
      by_cases heq : v = target
      · exact ⟨hm, heq ▸ hb⟩
      · simp only [heq, ↓reduceIte] at hf
        by_cases hmb : G.isMateB v = true
        · simp [hmb] at hf
        · by_cases hdp : G.isDrawPos v = true
          · simp [hmb, hdp] at hf
          · simp only [hmb, hdp, Bool.false_eq_true, Bool.or_self, ↓reduceIte] at hf
            have hunf := hb
            rw [G.toEpochGame.valNoRep_unfold] at hunf
            by_cases hmw : G.isMateW v = true
            · simp [hmw] at hunf
            · by_cases hK : K ≤ hm
              · simp [hmw, hmb, hdp, hK] at hunf
              · simp only [hmw, hmb, hdp, hK, Bool.false_eq_true, ↓reduceIte] at hunf
                cases ht : G.turn v with
                | white =>
                  rw [ht] at hf hunf
                  simp only [GameVal.bestList] at hunf
                  rcases List.any_eq_true.mp hf with ⟨e, he, hf'⟩
                  have hmap_ne : (G.moves v).map (fun x => G.toEpochGame.valNoRep K x.2 (if x.1 then 0 else hm + 1)) ≠ [] := by
                    cases hmv : G.moves v with
                    | nil => rw [hmv] at he; cases he
                    | cons _ _ => simp
                  have hall := (GameVal.bestWhite_eq_blackWin_iff _ hmap_ne).mp hunf
                  have hb' : G.toEpochGame.valNoRep K e.2 (if e.1 then 0 else hm + 1) = .blackWin :=
                    hall _ (List.mem_map.mpr ⟨e, he, rfl⟩)
                  exact ih e.2 target (if e.1 then 0 else hm + 1) hf' hb'
                | black =>
                  rw [ht] at hf hunf
                  simp only [GameVal.bestList] at hunf
                  simp only [Bool.and_eq_true, List.all_eq_true] at hf
                  rcases List.mem_map.mp ((GameVal.bestBlack_eq_blackWin_iff _).mp hunf) with
                    ⟨e, he, hb'⟩
                  exact ih e.2 target (if e.1 then 0 else hm + 1) (hf.2 e he) hb'
  have hnone : G.toEpochGame.valK K none s 0 [] ≠ .blackWin := by
    intro hb
    rw [G.toEpochGame.valK_none_hist_irrel] at hb
    rcases hgen n s (G.tau s) 0 hforce hb with ⟨hm', htau_hm⟩
    have htau_0 : G.toEpochGame.valNoRep K (G.tau s) 0 = .blackWin :=
      GameVal.contractLe_blackWin
        (G.toEpochGame.valNoRep_clock_mono K (Nat.zero_le hm') (G.tau s)) htau_hm
    have hsym := G.valK_tau K none s 0 []
    simp only [List.map_nil, G.toEpochGame.valK_none_hist_irrel] at hsym
    rw [htau_0, hb] at hsym
    cases hsym
  refine ⟨hnone, fun k hk => ?_⟩
  rw [(G.toEpochGame.fide_2player_kfold_value_vacuity K hk s 0).1]
  exact hnone

/-- **Parity-Cage Obstruction Theorem (`Z2` Prop 2.3(2) — Standard Chess Startpos Asymmetry):**
    If `C : V → Prop` is a backward-closed cage (`u ∉ C → (r, v) ∈ moves u → v ∉ C`,
    i.e., no edge enters `C` from outside) containing `τ(s0)`, and `Phi : V → Bool` is an
    edge-invariant inside `C` (`u ∈ C → v ∈ C → (r, v) ∈ moves u → Phi v = Phi u`) with
    `Phi (τ s0) ≠ Phi s0`, then NO legal path of ANY length (not even cooperative!) goes
    from `s0` to `τ(s0)` — ruling out strategy-stealing in standard chess! -/
theorem parity_cage_blocks_tau_reach
    (C : V → Prop) (Phi : V → Bool) (s0 : V)
    (hBack : ∀ {u r v}, (r, v) ∈ G.moves u → C v → C u)
    (hPhi : ∀ {u r v}, C u → C v → (r, v) ∈ G.moves u → Phi v = Phi u)
    (htauC : C (G.tau s0))
    (hdiff : Phi (G.tau s0) ≠ Phi s0) :
    ¬ G.toEpochGame.Reach s0 (G.tau s0) := by
  have haux : ∀ {a b : V}, G.toEpochGame.Reach a b → C b → C a ∧ Phi b = Phi a := by
    intro a b hr
    induction hr with
    | refl v => intro hv; exact ⟨hv, rfl⟩
    | step r hstep _ ih =>
      intro hCb
      have ⟨hCv, hP⟩ := ih hCb
      have hCu := hBack hstep hCv
      exact ⟨hCu, hP.trans (hPhi hCu hCv hstep)⟩
  intro hreach
  exact hdiff (haux hreach htauC).2

end SymEpochGame

/-!
## Part 7: Concrete Executable Non-Vacuity & Gate-4 Separation Witnesses (`by decide`)
-/

section Witnesses

/-! ### Witness 1: 7-State Cyclic Multi-Epoch Game (Vacuity + Quiet Cycles + Mate Precedence) -/

/-- 7-state cyclic 2-epoch game:
    - Rank 0 (`a ↔ b` quiet cycle; `b --reset--> c`; `p0 ↔ p1` perpetual-cycle draw),
    - Rank 1 (`c ↔ d` quiet cycle; `c --quiet--> mW` checkmate; `d --quiet--> c`).
    Notice:
    - From `a` (WTM, rank 0): White plays `a → b` (quiet), Black is forced `b → c` (reset!)
      OR `b → a` (wait: if Black plays `b → a`, that's a cycle! To make `a` a genuine forced win
      WITH a quiet cycle, let `a` (WTM) move to `b` (BTM) OR `a → b` forced; let `b` (BTM) only
      have `b → c` (reset) while `c` (WTM) has `c → d` (quiet cycle back `d → c`) AND `c → mW` (mate)!
      And let `a` (WTM) ALSO have a quiet cycle `a → e → a` via `p0`? Even cleaner:
      `a (W) -> b (B)` (quiet), `a (W) -> c (B)` (reset! wait: `c` is BTM),
      `b (B) -> a (W)` (quiet cycle `a ↔ b`!) AND `b (B) -> c (B)` violates turn alternation.
      Let's keep strict turn alternation:
      - `a` (W, rank 0): `[(false, b), (true, c)]`  (quiet cycle to `b`, OR reset to `c`!)
      - `b` (B, rank 0): `[(false, a)]`             (returns to `a`: genuine quiet cycle `a ↔ b`!)
      - `c` (B, rank 1): `[(false, d)]`             (forced quiet move to `d`)
      - `d` (W, rank 1): `[(false, c), (false, mW)]` (quiet cycle `c ↔ d`, OR mate `d → mW`!)
      - `mW` (B, rank 1): `isMateW = true`, `[]`
      - `p0` (W, rank 0): `[(false, p1)]`           (perpetual-cycle draw!)
      - `p1` (B, rank 0): `[(false, p0)]`
    Check EVERY property:
    - `a → b → a` is a genuine quiet cycle in rank 0!
    - `c → d → c` is a genuine quiet cycle in rank 1!
    - `a --reset--> c --quiet--> d --quiet--> mW` is a 3-ply forced win with 2 quiet plies in rank 1!
    - At `K = 2`: from `a`, after reset `a → c` (`hm = 0`), `c → d` (`hm = 1`), `d → mW` (`hm = 2`,
      **exact ply-2 checkmate precedence!**) → `val^{2, ∞}(a) = whiteWin`!
    - At `K = 1`: from `a`, after reset `a → c` (`hm = 0`), `c → d` (`hm = 1 ≥ 1` draw!) → `val^{1, ∞}(a) = draw`!
    - At `p0`: perpetual cycle `p0 ↔ p1` → `val^{K, k}(p0) = val^{∞}(p0) = draw`! -/
inductive CycV where
  | a | b | c | d | mW | p0 | p1
  deriving DecidableEq, Repr

private def cycFinite : FiniteType CycV where
  elems := [.a, .b, .c, .d, .mW, .p0, .p1]
  nodup := by decide
  complete := fun x => by cases x <;> simp

def cyclicVacuityGame : EpochGame CycV where
  moves
    | .a  => [(false, .b), (true, .c)]
    | .b  => [(false, .a)]
    | .c  => [(false, .d)]
    | .d  => [(false, .c), (false, .mW)]
    | .mW => []
    | .p0 => [(false, .p1)]
    | .p1 => [(false, .p0)]
  turn
    | .a  => .white
    | .b  => .black
    | .c  => .black
    | .d  => .white
    | .mW => .black
    | .p0 => .white
    | .p1 => .black
  isMateW
    | .a  => false
    | .b  => false
    | .c  => false
    | .d  => false
    | .mW => true
    | .p0 => false
    | .p1 => false
  isMateB _ := false
  isDrawPos _ := false
  rank
    | .a  => 0
    | .b  => 0
    | .c  => 1
    | .d  => 1
    | .mW => 1
    | .p0 => 0
    | .p1 => 0
  maxRank := 1
  rank_le := fun v => by cases v <;> decide
  step_turn := fun {v r v'} h => by
    cases v <;> simp at h
    · rcases h with ⟨rfl, rfl⟩ | ⟨rfl, rfl⟩ <;> rfl
    · rcases h with ⟨rfl, rfl⟩; rfl
    · rcases h with ⟨rfl, rfl⟩; rfl
    · rcases h with ⟨rfl, rfl⟩ | ⟨rfl, rfl⟩ <;> rfl
    · rcases h with ⟨rfl, rfl⟩; rfl
    · rcases h with ⟨rfl, rfl⟩; rfl
  step_rank_quiet := fun {v v'} h => by
    cases v <;> simp at h
    · rcases h with rfl; rfl
    · rcases h with rfl; rfl
    · rcases h with rfl; rfl
    · rcases h with rfl | rfl <;> rfl
    · rcases h with rfl; rfl
    · rcases h with rfl; rfl
  step_rank_reset := fun {v v'} h => by
    cases v <;> simp at h
    rcases h with rfl; decide
  mate_disjoint := fun v ⟨_, hb⟩ => by cases hb
  mateW_no_moves := fun v h => by cases v <;> simp at h ⊢
  mateB_no_moves := fun v h => by cases h

/-- **Executable Witness 1 (`by decide`):**
    On `cyclicVacuityGame` (with quiet cycles in both epochs + reset + ply-`K` mate precedence):
      - `k`-fold vacuity holds across `k = 2, 3, 5, ∞`, responder-claimable, and full claimable
        at both winning reset state `a` and cyclic draw state `p0`;
      - Exact ply-2 checkmate precedence (`val^{2} = whiteWin` vs `val^{1} = draw`);
      - Computable clock-free `winStratW 2` chooses `(true, .c)` at `a` and `(false, .mW)` at `d`
        (loop-free, `ForcesSimpleMateW`!). -/
theorem witness1_cyclic_kfold_vacuity :
    -- Winning reset state `a` at `K = 4`: 2-fold = 3-fold = 5-fold = ∞ = claimable = valInf = whiteWin
    cyclicVacuityGame.valK 4 (some 2) .a 0 [] = .whiteWin ∧
    cyclicVacuityGame.valK 4 (some 3) .a 0 [] = .whiteWin ∧
    cyclicVacuityGame.valK 4 (some 5) .a 0 [] = .whiteWin ∧
    cyclicVacuityGame.valK 4 none     .a 0 [] = .whiteWin ∧
    cyclicVacuityGame.valClaimResp 4 (some 3) .a 0 [] = .whiteWin ∧
    cyclicVacuityGame.valClaimFull 4 (some 5) 2 (some 3) .a 0 [] = .whiteWin ∧
    cyclicVacuityGame.valInf cycFinite .a = .whiteWin ∧
    -- Ply-`K` checkmate precedence at `K = 2` vs `K = 1`
    cyclicVacuityGame.valK 2 (some 2) .a 0 [] = .whiteWin ∧
    cyclicVacuityGame.valK 1 none     .a 0 [] = .draw ∧
    -- Perpetual-cycle draw state `p0`
    cyclicVacuityGame.valK 4 (some 2) .p0 0 [] = .draw ∧
    cyclicVacuityGame.valK 4 none     .p0 0 [] = .draw ∧
    cyclicVacuityGame.valInf cycFinite .p0 = .draw ∧
    -- Clock-free positional strategy picks the loop-free winning moves
    cyclicVacuityGame.winStratW 2 .a = some (true, .c) ∧
    cyclicVacuityGame.winStratW 2 .d = some (false, .mW) := by
  decide

theorem witness1_winStratW_simple_mate :
    cyclicVacuityGame.ForcesSimpleMateW 2 (cyclicVacuityGame.winStratW 2) .a 0 [] :=
  cyclicVacuityGame.winStratW_forces_nodup_mate 2 .a 0 (Nat.zero_le 2) (by decide)

/-! ### Witness 2: 3-State Legally Reachable GHI Mid-Epoch Counterexample (Gate 4!) -/

/-- Minimal 3-state game demonstrating Graph-History Interaction (GHI) at legally reachable
    mid-epoch histories (`hm > 0, hist ≠ []`):
    - `x` (WTM, rank 0): legal moves `[(false, u), (false, mW)]` (`u` = suboptimal quiet move; `mW` = mate-in-1!)
    - `u` (BTM, rank 0): sole legal move `[(false, x)]`
    - `mW` (BTM, rank 0): `isMateW = true`.
    From reset `(x, 0, [])`, vacuity holds (`val^{K, 2} = val^{K, ∞} = whiteWin`).
    After legal suboptimal move `x → u`, at mid-epoch `(u, 1, [x])`:
    `val^{K, 2}(u, 1, [x]) = draw ≠ whiteWin = val^{K, ∞}(u, 1, [x])`!
    Likewise after 2 blunders (`hm = 3`) for FIDE 3-fold (`k = 3`), and after 4 blunders
    (`hm = 7`) for FIDE 5-fold (`k = 5`)! -/
inductive GhiV where
  | x | u | mW
  deriving DecidableEq, Repr

def ghiGame : EpochGame GhiV where
  moves
    | .x  => [(false, .u), (false, .mW)]
    | .u  => [(false, .x)]
    | .mW => []
  turn
    | .x  => .white
    | .u  => .black
    | .mW => .black
  isMateW
    | .x  => false
    | .u  => false
    | .mW => true
  isMateB _ := false
  isDrawPos _ := false
  rank _ := 0
  maxRank := 0
  rank_le := fun _ => Nat.le_refl 0
  step_turn := fun {v r v'} h => by
    cases v <;> simp at h
    · rcases h with ⟨rfl, rfl⟩ | ⟨rfl, rfl⟩ <;> rfl
    · rcases h with ⟨rfl, rfl⟩; rfl
  step_rank_quiet := fun _ => rfl
  step_rank_reset := fun {v v'} h => by cases v <;> simp at h
  mate_disjoint := fun _ ⟨_, hb⟩ => by cases hb
  mateW_no_moves := fun v h => by cases v <;> simp at h ⊢
  mateB_no_moves := fun _ h => by cases h

/-- **Executable Witness 2 (Gate-4 Necessity of Empty-History Reset Hypothesis, `by decide`):**
    Proves that the `hm = 0` / empty-history hypothesis in `fide_2player_kfold_value_vacuity`
    is STRICTLY NECESSARY: along legally reachable mid-epoch histories from reset root `x`,
    2-fold (`k = 2`), FIDE 3-fold (`k = 3`), AND FIDE 5-fold (`k = 5`) ALL strictly separate
    from `k = ∞` (`draw ≠ whiteWin`)! -/
theorem witness2_ghi_mid_epoch_counterexample :
    -- Legal step `x → u` exists from reset root `x`
    (false, GhiV.u) ∈ ghiGame.moves .x ∧
    -- At reset `(x, 0, [])`: k-fold vacuity holds identically
    ghiGame.valK 12 (some 2) .x 0 [] = .whiteWin ∧
    ghiGame.valK 12 none     .x 0 [] = .whiteWin ∧
    -- Legally reachable 1-ply mid-epoch `(u, 1, [x])`: 2-fold GHI separation!
    ghiGame.valK 12 (some 2) .u 1 [.x] = .draw ∧
    ghiGame.valK 12 none     .u 1 [.x] = .whiteWin ∧
    ghiGame.valK 12 (some 2) .u 1 [.x] ≠ ghiGame.valK 12 none .u 1 [.x] ∧
    -- Legally reachable 3-ply mid-epoch `(u, 3, [x, u, x])`: FIDE 3-fold GHI separation!
    ghiGame.valK 12 (some 3) .u 3 [.x, .u, .x] = .draw ∧
    ghiGame.valK 12 none     .u 3 [.x, .u, .x] = .whiteWin ∧
    ghiGame.valK 12 (some 3) .u 3 [.x, .u, .x] ≠ ghiGame.valK 12 none .u 3 [.x, .u, .x] ∧
    -- Legally reachable 7-ply mid-epoch `(u, 7, ...)`: FIDE 5-fold GHI separation!
    ghiGame.valK 12 (some 5) .u 7 [.x, .u, .x, .u, .x, .u, .x] = .draw ∧
    ghiGame.valK 12 none     .u 7 [.x, .u, .x, .u, .x, .u, .x] = .whiteWin ∧
    ghiGame.valK 12 (some 5) .u 7 [.x, .u, .x, .u, .x, .u, .x] ≠
      ghiGame.valK 12 none .u 7 [.x, .u, .x, .u, .x, .u, .x] := by
  decide

/-! ### Witness 3: 6-State Strict Contraction-Toward-Zero Witness (`K₁ < K₂ < ∞`) -/

/-- 6-state quiet forced chain `v0 → v1 → v2 → v3 → v4 → mW` (5 plies from `v0`, 3 plies from `v2`),
    witnessing strict contraction `0 <_0 +1` across `K₁ = 2 < K₂ = 3` and `K = 4 < K = 5 ≤ ∞`
    (and `0 <_0 -1` in `contractionGame.flipColor`). -/
inductive ChainV where
  | v0 | v1 | v2 | v3 | v4 | mW
  deriving DecidableEq, Repr

private def chainFinite : FiniteType ChainV where
  elems := [.v0, .v1, .v2, .v3, .v4, .mW]
  nodup := by decide
  complete := fun x => by cases x <;> simp

def contractionGame : EpochGame ChainV where
  moves
    | .v0 => [(false, .v1)]
    | .v1 => [(false, .v2)]
    | .v2 => [(false, .v3)]
    | .v3 => [(false, .v4)]
    | .v4 => [(false, .mW)]
    | .mW => []
  turn
    | .v0 => .white
    | .v1 => .black
    | .v2 => .white
    | .v3 => .black
    | .v4 => .white
    | .mW => .black
  isMateW
    | .v0 => false
    | .v1 => false
    | .v2 => false
    | .v3 => false
    | .v4 => false
    | .mW => true
  isMateB _ := false
  isDrawPos _ := false
  rank _ := 0
  maxRank := 0
  rank_le := fun _ => Nat.le_refl 0
  step_turn := fun {v r v'} h => by
    cases v <;> simp at h <;> rcases h with ⟨rfl, rfl⟩ <;> rfl
  step_rank_quiet := fun _ => rfl
  step_rank_reset := fun {v v'} h => by cases v <;> simp at h
  mate_disjoint := fun _ ⟨_, hb⟩ => by cases hb
  mateW_no_moves := fun v h => by cases v <;> simp at h ⊢
  mateB_no_moves := fun _ h => by cases h

/-- **Executable Witness 3 (Strict Contraction Non-Vacuity, `by decide`):**
    Demonstrates strict contraction `val^{K₁} = 0 <_0 val^{K₂} = +1` (and `0 <_0 -1` in `flipColor`),
    plus strict separation between finite clock `K = 4` (`0`) and infinite horizon `K = ∞` (`+1`),
    and exact ply-`K` checkmate precedence (`K = 3` at `v2`, `K = 5` at `v0`). -/
theorem witness3_strict_contraction :
    -- Strict separation `K₁ = 2` vs `K₂ = 3` at `v2` (3-ply mate)
    contractionGame.valK 2 (some 2) .v2 0 [] = .draw ∧
    contractionGame.valK 3 (some 2) .v2 0 [] = .whiteWin ∧
    contractionGame.valK 2 none     .v2 0 [] = .draw ∧
    contractionGame.valK 3 none     .v2 0 [] = .whiteWin ∧
    -- Strict separation `K = 4` vs `K = 5` and `K = ∞` at `v0` (5-ply mate)
    contractionGame.valK 4 (some 2) .v0 0 [] = .draw ∧
    contractionGame.valK 5 (some 2) .v0 0 [] = .whiteWin ∧
    contractionGame.valInf chainFinite .v0 = .whiteWin ∧
    -- Dual Black-win strict contraction `0 <_0 -1`
    contractionGame.flipColor.valK 2 none .v2 0 [] = .draw ∧
    contractionGame.flipColor.valK 3 none .v2 0 [] = .blackWin ∧
    contractionGame.flipColor.valInf chainFinite .v0 = .blackWin := by
  decide

/-! ### Witness 4: `τ`-Symmetry Sole-Pass Draw & Class-S Chess960 Cooperative-Path Foil (Gate 4!) -/

/-- Minimal 2-state `SymEpochGame` with sole quiet pass `sW ↔ sB = τ(sW)` (`val = draw`). -/
def passSymGame : SymEpochGame Color where
  moves
    | .white => [(false, .black)]
    | .black => [(false, .white)]
  turn := id
  isMateW _ := false
  isMateB _ := false
  isDrawPos _ := false
  rank _ := 0
  maxRank := 0
  rank_le := fun _ => Nat.le_refl 0
  step_turn := fun {v r v'} h => by cases v <;> simp at h <;> rcases h with ⟨rfl, rfl⟩ <;> rfl
  step_rank_quiet := fun _ => rfl
  step_rank_reset := fun {v v'} h => by cases v <;> simp at h
  mate_disjoint := fun _ ⟨h, _⟩ => by cases h
  mateW_no_moves := fun _ h => by cases h
  mateB_no_moves := fun _ h => by cases h
  tau := Color.flip
  tau_invol := Color.flip_flip
  tau_turn := fun _ => rfl
  tau_isMateW := fun _ => rfl
  tau_isDrawPos := fun _ => rfl
  tau_rank := fun _ => rfl
  tau_moves_mem := fun {v r v'} => by
    cases v <;> cases v' <;> simp

private def colorFinite : FiniteType Color where
  elems := [.white, .black]
  nodup := by decide
  complete := fun c => by cases c <;> simp

/-- 8-state `SymEpochGame` modeling the exact Class-S Chess960 phenomenon (`108 / 960` arrays):
    There exists a legal **3-ply cooperative path** `s0 → a → b → τ(s0)` (so `Reach s0 (τ s0)`
    holds!), YET `val^{K, k}(s0) = val^{∞}(s0) = .blackWin` (`-1`), because at `a` (Black to move)
    Black declines the cooperative move `a → b` and delivers immediate checkmate `a → mB`!
    This formally separates **adversarially forced** `s0 ⇝ τ(s0)` (Theorem `strategy_stealing_forced_tau`,
    which forces `val ≥ 0`) from mere **cooperative** `s0 ⇝ τ(s0)` (which forces NOTHING on `val`!). -/
inductive ClassSV where
  | s0 | a | b | mB
  | s0' | a' | b' | mW
  deriving DecidableEq, Repr

private def classSFinite : FiniteType ClassSV where
  elems := [.s0, .a, .b, .mB, .s0', .a', .b', .mW]
  nodup := by decide
  complete := fun x => by cases x <;> simp

private def classSTau : ClassSV → ClassSV
  | .s0  => .s0' | .s0' => .s0
  | .a   => .a'  | .a'  => .a
  | .b   => .b'  | .b'  => .b
  | .mB  => .mW  | .mW  => .mB

def classSFoilGame : SymEpochGame ClassSV where
  moves
    | .s0  => [(false, .a)]
    | .a   => [(false, .b), (false, .mB)]
    | .b   => [(false, .s0')]
    | .mB  => []
    | .s0' => [(false, .a')]
    | .a'  => [(false, .b'), (false, .mW)]
    | .b'  => [(false, .s0)]
    | .mW  => []
  turn
    | .s0  => .white
    | .a   => .black
    | .b   => .white
    | .mB  => .white
    | .s0' => .black
    | .a'  => .white
    | .b'  => .black
    | .mW  => .black
  isMateW
    | .s0  => false
    | .a   => false
    | .b   => false
    | .mB  => false
    | .s0' => false
    | .a'  => false
    | .b'  => false
    | .mW  => true
  isMateB
    | .s0  => false
    | .a   => false
    | .b   => false
    | .mB  => true
    | .s0' => false
    | .a'  => false
    | .b'  => false
    | .mW  => false
  isDrawPos _ := false
  rank _ := 0
  maxRank := 0
  rank_le := fun _ => Nat.le_refl 0
  step_turn := fun {v r v'} h => by
    cases v <;> simp at h
    · rcases h with ⟨rfl, rfl⟩; rfl
    · rcases h with ⟨rfl, rfl⟩ | ⟨rfl, rfl⟩ <;> rfl
    · rcases h with ⟨rfl, rfl⟩; rfl
    · rcases h with ⟨rfl, rfl⟩; rfl
    · rcases h with ⟨rfl, rfl⟩ | ⟨rfl, rfl⟩ <;> rfl
    · rcases h with ⟨rfl, rfl⟩; rfl
  step_rank_quiet := fun _ => rfl
  step_rank_reset := fun {v v'} h => by cases v <;> simp at h
  mate_disjoint := fun v ⟨hw, hb⟩ => by cases v <;> simp at hw hb
  mateW_no_moves := fun v h => by cases v <;> simp at h ⊢
  mateB_no_moves := fun v h => by cases v <;> simp at h ⊢
  tau := classSTau
  tau_invol := fun v => by cases v <;> rfl
  tau_turn := fun v => by cases v <;> rfl
  tau_isMateW := fun v => by cases v <;> rfl
  tau_isDrawPos := fun _ => rfl
  tau_rank := fun _ => rfl
  tau_moves_mem := fun {v r v'} => by
    cases v <;> cases r <;> cases v' <;> decide

/-- Explicit 3-ply cooperative walk `s0 → a → b → s0' = τ(s0)` in `classSFoilGame`. -/
theorem classSFoil_cooperative_reach_tau :
    classSFoilGame.toEpochGame.Reach .s0 (classSFoilGame.tau .s0) :=
  .step (v := ClassSV.a) false (by decide)
    (.step (v := ClassSV.b) false (by decide)
      (.step (v := ClassSV.s0') false (by decide) (.refl ClassSV.s0')))

/-- Companion 8-state `SymEpochGame` completing the `{+1, 0, -1}` separation triple for
    cooperative `Reach s0 (τ s0)`: `s0 → a → b → τ(s0)` still exists cooperatively, while
    White also has immediate mate `s0 → mW`, yielding `val^{K, k}(s0) = val^{∞}(s0) = whiteWin` (`+1`)! -/
def classSWhiteWinFoilGame : SymEpochGame ClassSV where
  moves
    | .s0  => [(false, .a), (false, .mW)]
    | .a   => [(false, .b)]
    | .b   => [(false, .s0')]
    | .mB  => []
    | .s0' => [(false, .a'), (false, .mB)]
    | .a'  => [(false, .b')]
    | .b'  => [(false, .s0)]
    | .mW  => []
  turn
    | .s0  => .white
    | .a   => .black
    | .b   => .white
    | .mB  => .white
    | .s0' => .black
    | .a'  => .white
    | .b'  => .black
    | .mW  => .black
  isMateW
    | .s0  => false
    | .a   => false
    | .b   => false
    | .mB  => false
    | .s0' => false
    | .a'  => false
    | .b'  => false
    | .mW  => true
  isMateB
    | .s0  => false
    | .a   => false
    | .b   => false
    | .mB  => true
    | .s0' => false
    | .a'  => false
    | .b'  => false
    | .mW  => false
  isDrawPos _ := false
  rank _ := 0
  maxRank := 0
  rank_le := fun _ => Nat.le_refl 0
  step_turn := fun {v r v'} h => by
    cases v <;> simp at h
    · rcases h with ⟨rfl, rfl⟩ | ⟨rfl, rfl⟩ <;> rfl
    · rcases h with ⟨rfl, rfl⟩; rfl
    · rcases h with ⟨rfl, rfl⟩; rfl
    · rcases h with ⟨rfl, rfl⟩ | ⟨rfl, rfl⟩ <;> rfl
    · rcases h with ⟨rfl, rfl⟩; rfl
    · rcases h with ⟨rfl, rfl⟩; rfl
  step_rank_quiet := fun _ => rfl
  step_rank_reset := fun {v v'} h => by cases v <;> simp at h
  mate_disjoint := fun v ⟨hw, hb⟩ => by cases v <;> simp at hw hb
  mateW_no_moves := fun v h => by cases v <;> simp at h ⊢
  mateB_no_moves := fun v h => by cases v <;> simp at h ⊢
  tau := classSTau
  tau_invol := fun v => by cases v <;> rfl
  tau_turn := fun v => by cases v <;> rfl
  tau_isMateW := fun v => by cases v <;> rfl
  tau_isDrawPos := fun _ => rfl
  tau_rank := fun _ => rfl
  tau_moves_mem := fun {v r v'} => by
    cases v <;> cases r <;> cases v' <;> decide

theorem classSWhiteWinFoil_cooperative_reach_tau :
    classSWhiteWinFoilGame.toEpochGame.Reach .s0 (classSWhiteWinFoilGame.tau .s0) :=
  .step (v := ClassSV.a) false (by decide)
    (.step (v := ClassSV.b) false (by decide)
      (.step (v := ClassSV.s0') false (by decide) (.refl ClassSV.s0')))

/-- **Executable Witness 4 (Gate-4 `τ`-Symmetry & Full `{+1, 0, -1}` Class-S Foil Triple, `by decide`):**
    1. In `passSymGame`, the sole 1-ply pass `white ↔ black = τ(white)` forces `.draw` (`0`).
    2. In `classSFoilGame`, `Reach s0 (τ s0)` holds cooperatively in 3 plies, YET
       `val^{10, 2}(s0) = val^{10, ∞}(s0) = val^{∞}(s0) = .blackWin` (`-1`).
    3. In `classSWhiteWinFoilGame`, `Reach s0 (τ s0)` holds cooperatively in 3 plies, YET
       `val^{10, 2}(s0) = val^{10, ∞}(s0) = val^{∞}(s0) = .whiteWin` (`+1`)! -/
theorem witness4_tau_and_classS_foil :
    -- Sole 1-ply pass game is draw (`0`)
    passSymGame.toEpochGame.valK 10 (some 2) .white 0 [] = .draw ∧
    passSymGame.toEpochGame.valInf colorFinite .white = .draw ∧
    -- Class-S foil 1: cooperative `s0 ⇝ τ(s0)` yet `val(s0) = blackWin` (`-1`)!
    classSFoilGame.toEpochGame.valK 10 (some 2) .s0 0 [] = .blackWin ∧
    classSFoilGame.toEpochGame.valK 10 none     .s0 0 [] = .blackWin ∧
    classSFoilGame.toEpochGame.valInf classSFinite .s0 = .blackWin ∧
    -- Exact `τ`-antisymmetry at `s0' = τ(s0)`
    classSFoilGame.toEpochGame.valK 10 (some 2) .s0' 0 [] = .whiteWin ∧
    classSFoilGame.toEpochGame.valInf classSFinite .s0' = .whiteWin ∧
    -- Class-S foil 2: cooperative `s0 ⇝ τ(s0)` yet `val(s0) = whiteWin` (`+1`)!
    classSWhiteWinFoilGame.toEpochGame.valK 10 (some 2) .s0 0 [] = .whiteWin ∧
    classSWhiteWinFoilGame.toEpochGame.valK 10 none     .s0 0 [] = .whiteWin ∧
    classSWhiteWinFoilGame.toEpochGame.valInf classSFinite .s0 = .whiteWin := by
  decide

/-! ### Witness 5: Gate-4 Foil for Already-Triggered Root in Claimable–Mandatory Equivalence -/

/-- 2-state game (`v → mW` in 1 ply) showing why `claimTriggered = false` is STRICTLY
    NECESSARY in `valClaimFull_eq_valK_of_not_triggered`:
    if play starts mid-epoch ALREADY at `hm = 2 = K_claim` (with `K_mand = 4`), mandatory
    `K = 2` immediately declares `.draw`, whereas under claimable `K_claim = 2`, White to move
    declines to claim and checkmates in 1 ply (`.whiteWin`)! -/
def claimTriggeredRootGame : EpochGame Bool where
  moves
    | false => [(false, true)]
    | true  => []
  turn
    | false => .white
    | true  => .black
  isMateW b := b
  isMateB _ := false
  isDrawPos _ := false
  rank _ := 0
  maxRank := 0
  rank_le := fun _ => Nat.le_refl 0
  step_turn := fun {v r v'} h => by cases v <;> simp at h; rcases h with ⟨rfl, rfl⟩; rfl
  step_rank_quiet := fun _ => rfl
  step_rank_reset := fun {v v'} h => by cases v <;> simp at h
  mate_disjoint := fun _ ⟨_, hb⟩ => by cases hb
  mateW_no_moves := fun v h => by cases v <;> simp at h ⊢
  mateB_no_moves := fun _ h => by cases h

theorem witness5_claimable_triggered_root_foil :
    -- At reset `hm = 0` (not triggered): claimable = mandatory = whiteWin
    claimTriggeredRootGame.valClaimFull 4 none 2 none false 0 [] = .whiteWin ∧
    claimTriggeredRootGame.valK 2 none false 0 [] = .whiteWin ∧
    -- At already-triggered mid-epoch `hm = 2 = K_claim`: claimable ≠ mandatory!
    claimTriggeredRootGame.valClaimFull 4 none 2 none false 2 [] = .whiteWin ∧
    claimTriggeredRootGame.valK 2 none false 2 [] = .draw ∧
    claimTriggeredRootGame.valClaimFull 4 none 2 none false 2 [] ≠
      claimTriggeredRootGame.valK 2 none false 2 [] := by
  decide

end Witnesses

end FideValueVacuity
end Checkmate
