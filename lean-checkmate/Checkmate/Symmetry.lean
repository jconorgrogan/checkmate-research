/-
  Checkmate/Symmetry.lean

  Formalization of involution pairing accounting, the strict hierarchy of the
  three checkmate-parity propositions (Universal Pairing => Color Equality =>
  Even Total), the fixed-point-free involution parity criterion on finite types,
  exclusive-class cancellation, and the placement-vs-full-state distinction.

  Exact correspondence:
  - guide/01-Goal.md (lines 13-29)
  - guide/04-Open.md (section 3, lines 15-18)
  - proofs/F3.md (lines 9-21)
-/

namespace Checkmate

/-- Player / winner color. -/
inductive Color where
  | white
  | black
  deriving DecidableEq, Repr, BEq

namespace Color

def flip : Color → Color
  | white => black
  | black => white

@[simp] theorem flip_white : flip white = black := rfl
@[simp] theorem flip_black : flip black = white := rfl

@[simp] theorem flip_flip (c : Color) : c.flip.flip = c := by
  cases c <;> rfl

theorem flip_ne (c : Color) : c.flip ≠ c := by
  cases c <;> decide

theorem eq_white_or_black (c : Color) : c = white ∨ c = black := by
  cases c <;> simp

end Color

/-- Minimal finite-type interface in pure Lean 4 core (zero Mathlib dependency). -/
structure FiniteType (α : Type) where
  elems : List α
  nodup : elems.Nodup
  complete : ∀ x : α, x ∈ elems

namespace FiniteType

/-- Cardinality of a decidable boolean subset of a finite type. -/
def card {α : Type} (F : FiniteType α) (p : α → Bool) : Nat :=
  (F.elems.filter p).length

theorem length_filter_split {α : Type} (l : List α) (p q : α → Bool) :
    (l.filter p).length =
      (l.filter (fun x => p x && q x)).length +
      (l.filter (fun x => p x && !q x)).length := by
  induction l with
  | nil => simp
  | cons a t ih =>
    cases hpa : p a <;> cases hqa : q a <;> simp [hpa, hqa, ih] <;> omega

theorem card_split {α : Type} (F : FiniteType α) (p q : α → Bool) :
    F.card p =
      F.card (fun x => p x && q x) + F.card (fun x => p x && !q x) :=
  length_filter_split F.elems p q

theorem card_congr {α : Type} (F : FiniteType α) {p q : α → Bool}
    (h : ∀ x, p x = q x) : F.card p = F.card q := by
  unfold card
  have hf : F.elems.filter p = F.elems.filter q := by
    generalize F.elems = l
    induction l with
    | nil => rfl
    | cons a t ih => simp only [List.filter_cons, h a, ih]
  rw [hf]

theorem card_eq_zero_iff {α : Type} (F : FiniteType α) (p : α → Bool) :
    F.card p = 0 ↔ ∀ x, p x = false := by
  unfold card
  constructor
  · intro h x
    have hnil : F.elems.filter p = [] := List.eq_nil_of_length_eq_zero h
    have hx : x ∈ F.elems := F.complete x
    cases hpx : p x with
    | false => rfl
    | true =>
      have hmem : x ∈ F.elems.filter p := List.mem_filter.mpr ⟨hx, hpx⟩
      rw [hnil] at hmem
      cases hmem
  · intro h
    suffices hnil : F.elems.filter p = [] by simp [hnil]
    generalize F.elems = l
    induction l with
    | nil => rfl
    | cons a t ih =>
      simp only [List.filter_cons, h a]
      exact ih

theorem filter_map_eq {α β : Type} (l : List α) (f : α → β) (p : β → Bool) :
    (l.map f).filter p = (l.filter (fun x => p (f x))).map f := by
  induction l with
  | nil => rfl
  | cons a t ih =>
    cases h : p (f a) <;> simp [h, ih]

/-- An involution preserves cardinality of every boolean predicate. -/
theorem card_involution {α : Type} (F : FiniteType α) (J : α → α)
    (hJ : ∀ x, J (J x) = x) (p : α → Bool) :
    F.card (fun x => p (J x)) = F.card p := by
  unfold card
  have hinj : ∀ x y, J x = J y → x = y := by
    intro x y hxy
    have := congrArg J hxy
    simpa [hJ] using this
  have hnodup_map : (F.elems.map J).Nodup :=
    List.Pairwise.map J (fun _ _ hne hEq => hne (hinj _ _ hEq)) F.nodup
  have hperm : (F.elems.map J).Perm F.elems := by
    refine (List.perm_ext_iff_of_nodup hnodup_map F.nodup).mpr ?_
    intro x
    constructor
    · intro _; exact F.complete x
    · intro _
      exact List.mem_map.mpr ⟨J x, F.complete (J x), hJ x⟩
  have hfilt := hperm.filter p
  have hlen := hfilt.length_eq
  rw [filter_map_eq, List.length_map] at hlen
  exact hlen

/-- Helper: every `Nodup` list closed under a fixed-point-free involution has even length. -/
theorem even_length_of_fpf_involution {α : Type} [DecidableEq α]
    (J : α → α) (h_invol : ∀ x, J (J x) = x) (h_fpf : ∀ x, J x ≠ x) :
    ∀ (n : Nat) (l : List α),
      l.length = n → l.Nodup → (∀ x, x ∈ l → J x ∈ l) → 2 ∣ l.length := by
  intro n
  induction n using Nat.strongRecOn with
  | ind n ih =>
    intro l hlen hnd hclosed
    match l with
    | [] => exact ⟨0, rfl⟩
    | a :: rest =>
      have hnd_parts := List.nodup_cons.mp hnd
      have ha_not_mem : a ∉ rest := hnd_parts.1
      have hnd_rest : rest.Nodup := hnd_parts.2
      have hJa_mem_cons : J a ∈ a :: rest := hclosed a (List.mem_cons_self ..)
      have hJa_ne_a : J a ≠ a := h_fpf a
      have hJa_mem_rest : J a ∈ rest := by
        rcases List.mem_cons.mp hJa_mem_cons with heq | hmem
        · exact absurd heq hJa_ne_a
        · exact hmem
      let rest' := rest.erase (J a)
      have hlen_erase : rest'.length + 1 = rest.length := by
        dsimp only [rest']
        rw [List.length_erase_of_mem hJa_mem_rest]
        have hpos : 0 < rest.length := List.length_pos_of_mem hJa_mem_rest
        omega
      have hnd_rest' : rest'.Nodup := hnd_rest.erase (J a)
      have hclosed_rest' : ∀ x, x ∈ rest' → J x ∈ rest' := by
        intro x hx
        have hx_ne_Ja : x ≠ J a := by
          intro hEq
          subst hEq
          exact (List.Nodup.mem_erase_iff hnd_rest).mp hx |>.1 rfl
        have hx_mem_rest : x ∈ rest := List.mem_of_mem_erase hx
        have hx_ne_a : x ≠ a := fun hEq => ha_not_mem (hEq ▸ hx_mem_rest)
        have hJx_mem_cons : J x ∈ a :: rest := hclosed x (List.mem_cons_of_mem a hx_mem_rest)
        have hJx_ne_a : J x ≠ a := by
          intro hEq
          have : x = J a := by
            have := congrArg J hEq
            simpa [h_invol] using this
          exact hx_ne_Ja this
        have hJx_mem_rest : J x ∈ rest := by
          rcases List.mem_cons.mp hJx_mem_cons with hEq | hmem
          · exact absurd hEq hJx_ne_a
          · exact hmem
        have hJx_ne_Ja : J x ≠ J a := by
          intro hEq
          have : x = a := by
            have := congrArg J hEq
            simpa [h_invol] using this
          exact hx_ne_a this
        exact (List.Nodup.mem_erase_iff hnd_rest).mpr ⟨hJx_ne_Ja, hJx_mem_rest⟩
      have hlt : rest'.length < n := by
        simp only [List.length_cons] at hlen
        omega
      have heven' : 2 ∣ rest'.length := ih rest'.length hlt rest' rfl hnd_rest' hclosed_rest'
      rcases heven' with ⟨k, hk⟩
      refine ⟨k + 1, ?_⟩
      simp only [List.length_cons]
      omega

/-- Fixed-point-free involution criterion on finite types:
    any `J`-closed subset of a finite type under a fixed-point-free involution has even cardinality. -/
theorem even_card_of_fpf_involution {α : Type} [DecidableEq α]
    (F : FiniteType α) (J : α → α)
    (h_invol : ∀ x, J (J x) = x) (h_fpf : ∀ x, J x ≠ x)
    (S : α → Bool) (hS : ∀ x, S (J x) = S x) :
    2 ∣ F.card S := by
  unfold card
  apply even_length_of_fpf_involution J h_invol h_fpf (F.elems.filter S).length (F.elems.filter S) rfl
  · exact F.nodup.filter S
  · intro x hx
    have ⟨_, hSx⟩ := List.mem_filter.mp hx
    exact List.mem_filter.mpr ⟨F.complete (J x), by rw [hS]; exact hSx⟩

end FiniteType

/-- Abstract finite mate-placement system with color-swapping mirror involution `J`. -/
structure MateSystem (α : Type) where
  finite : FiniteType α
  winner : α → Color
  J : α → α
  J_invol : ∀ x, J (J x) = x
  J_winner : ∀ x, winner (J x) = (winner x).flip
  reachable : α → Bool

namespace MateSystem

variable {α : Type} (M : MateSystem α)

/-- Since `J` swaps the winning color, `J` has no fixed points. -/
theorem J_fpf (x : α) : M.J x ≠ x := by
  intro h
  have hw := M.J_winner x
  rw [h] at hw
  exact Color.flip_ne (M.winner x) hw.symm

/-- Number of reachable White-delivered mate placements. -/
def W : Nat :=
  M.finite.card (fun x => M.reachable x && (M.winner x == Color.white))

/-- Number of reachable Black-delivered mate placements. -/
def B : Nat :=
  M.finite.card (fun x => M.reachable x && (M.winner x == Color.black))

/-- Number of mirror pairs `{x, J x}` with BOTH members reachable (indexed by White winner). -/
def P : Nat :=
  M.finite.card (fun x => (M.winner x == Color.white) && M.reachable x && M.reachable (M.J x))

/-- Number of mirror pairs with ONLY the White win reachable. -/
def U : Nat :=
  M.finite.card (fun x => (M.winner x == Color.white) && M.reachable x && !M.reachable (M.J x))

/-- Number of mirror pairs with ONLY the Black win reachable. -/
def V : Nat :=
  M.finite.card (fun x => (M.winner x == Color.white) && !M.reachable x && M.reachable (M.J x))

/-- Number of mirror pairs with NEITHER member reachable. -/
def Z : Nat :=
  M.finite.card (fun x => (M.winner x == Color.white) && !M.reachable x && !M.reachable (M.J x))

/-- Proposition 1 (Universal Pairing): every reachable mate has a reachable mirror twin. -/
def UniversalPairing : Prop :=
  ∀ x, M.reachable x = true → M.reachable (M.J x) = true

/-- Proposition 2 (Color Equality): White and Black have equal numbers of reachable mates. -/
def ColorEquality : Prop :=
  M.W = M.B

/-- Proposition 3 (Even Total): the combined count of reachable mates is even. -/
def EvenTotal : Prop :=
  2 ∣ (M.W + M.B)

theorem W_eq_P_add_U : M.W = M.P + M.U := by
  unfold W P U
  have h1 := M.finite.card_split
    (fun x => M.reachable x && (M.winner x == Color.white))
    (fun x => M.reachable (M.J x))
  rw [h1]
  congr 1
  · apply M.finite.card_congr
    intro x; cases M.reachable x <;> cases M.winner x <;> cases M.reachable (M.J x) <;> rfl
  · apply M.finite.card_congr
    intro x; cases M.reachable x <;> cases M.winner x <;> cases M.reachable (M.J x) <;> rfl

/-- Equivalent Black-indexed count of paired mates equals `P`. -/
theorem P_eq_black_indexed :
    M.P = M.finite.card (fun x => (M.winner x == Color.black) && M.reachable x && M.reachable (M.J x)) := by
  unfold P
  rw [← M.finite.card_involution M.J M.J_invol]
  apply M.finite.card_congr
  intro x
  rw [M.J_invol, M.J_winner]
  cases M.winner x <;> cases M.reachable x <;> cases M.reachable (M.J x) <;> rfl

/-- Equivalent Black-indexed count of Black-exclusive mates equals `V`. -/
theorem V_eq_black_indexed :
    M.V = M.finite.card (fun x => (M.winner x == Color.black) && M.reachable x && !M.reachable (M.J x)) := by
  unfold V
  rw [← M.finite.card_involution M.J M.J_invol]
  apply M.finite.card_congr
  intro x
  rw [M.J_invol, M.J_winner]
  cases M.winner x <;> cases M.reachable x <;> cases M.reachable (M.J x) <;> rfl

theorem B_eq_P_add_V : M.B = M.P + M.V := by
  rw [M.P_eq_black_indexed, M.V_eq_black_indexed]
  unfold B
  have h1 := M.finite.card_split
    (fun x => M.reachable x && (M.winner x == Color.black))
    (fun x => M.reachable (M.J x))
  rw [h1]
  congr 1
  · apply M.finite.card_congr
    intro x; cases M.reachable x <;> cases M.winner x <;> cases M.reachable (M.J x) <;> rfl
  · apply M.finite.card_congr
    intro x; cases M.reachable x <;> cases M.winner x <;> cases M.reachable (M.J x) <;> rfl

theorem total_eq : M.W + M.B = 2 * M.P + M.U + M.V := by
  rw [M.W_eq_P_add_U, M.B_eq_P_add_V]
  omega

theorem diff_eq : (M.W : Int) - (M.B : Int) = (M.U : Int) - (M.V : Int) := by
  rw [M.W_eq_P_add_U, M.B_eq_P_add_V]
  omega

theorem total_reachable_eq_W_add_B :
    M.finite.card M.reachable = M.W + M.B := by
  unfold W B
  rw [M.finite.card_split M.reachable (fun x => M.winner x == Color.white)]
  congr 1
  apply M.finite.card_congr
  intro x
  cases M.winner x <;> cases M.reachable x <;> rfl

theorem universalPairing_iff : M.UniversalPairing ↔ M.U = 0 ∧ M.V = 0 := by
  unfold UniversalPairing U
  rw [M.V_eq_black_indexed, M.finite.card_eq_zero_iff, M.finite.card_eq_zero_iff]
  constructor
  · intro h
    constructor
    · intro x
      cases hw : M.winner x <;> cases hr : M.reachable x
      · simp
      · simp [h x hr]
      · rfl
      · rfl
    · intro x
      cases hw : M.winner x <;> cases hr : M.reachable x
      · rfl
      · rfl
      · simp
      · simp [h x hr]
  · rintro ⟨hU, hV⟩ x hrx
    cases hw : M.winner x with
    | white =>
      have h0 := hU x
      rw [hw, hrx] at h0
      cases hJ : M.reachable (M.J x) with
      | true => rfl
      | false =>
        rw [hJ] at h0
        exact absurd h0 (by decide)
    | black =>
      have h0 := hV x
      rw [hw, hrx] at h0
      cases hJ : M.reachable (M.J x) with
      | true => rfl
      | false =>
        rw [hJ] at h0
        exact absurd h0 (by decide)

theorem colorEquality_iff : M.ColorEquality ↔ M.U = M.V := by
  unfold ColorEquality
  rw [M.W_eq_P_add_U, M.B_eq_P_add_V]
  omega

theorem evenTotal_iff : M.EvenTotal ↔ 2 ∣ (M.U + M.V) := by
  unfold EvenTotal
  rw [M.total_eq]
  constructor
  · rintro ⟨k, hk⟩
    refine ⟨k - M.P, ?_⟩
    omega
  · rintro ⟨k, hk⟩
    refine ⟨M.P + k, ?_⟩
    omega

/-- Strict hierarchy implication 1: Universal Pairing => Color Equality. -/
theorem universalPairing_imp_colorEquality : M.UniversalPairing → M.ColorEquality := by
  intro h
  rw [M.universalPairing_iff] at h
  rw [M.colorEquality_iff]
  omega

/-- Strict hierarchy implication 2: Color Equality => Even Total. -/
theorem colorEquality_imp_evenTotal : M.ColorEquality → M.EvenTotal := by
  intro h
  rw [M.colorEquality_iff] at h
  rw [M.evenTotal_iff]
  exact ⟨M.U, by omega⟩

/-- Direct link to the fixed-point-free involution criterion:
    when `UniversalPairing` holds, `reachable` is `J`-invariant, yielding even total directly. -/
theorem even_reachable_of_universalPairing [DecidableEq α] (h : M.UniversalPairing) :
    2 ∣ M.finite.card M.reachable := by
  apply M.finite.even_card_of_fpf_involution M.J M.J_invol M.J_fpf M.reachable
  intro x
  cases hrx : M.reachable x with
  | true => exact h x hrx
  | false =>
    cases hJx : M.reachable (M.J x) with
    | false => rfl
    | true =>
      have hJJ := h (M.J x) hJx
      rw [M.J_invol] at hJJ
      rw [hrx] at hJJ
      contradiction

/-- Exclusive-class cancellation criterion (guide/04-Open.md section 3):
    an involution `K` swapping White-exclusive and Black-exclusive mates forces `U = V`,
    hence `W = B`, even when `U > 0` (universal pairing fails). -/
theorem colorEquality_of_exclusive_involution
    (K : α → α) (hK_invol : ∀ x, K (K x) = x)
    (hK_excl : ∀ x,
      (M.reachable x && !M.reachable (M.J x)) = true →
      (M.reachable (K x) && !M.reachable (M.J (K x))) = true ∧
      M.winner (K x) = (M.winner x).flip) :
    M.ColorEquality := by
  rw [M.colorEquality_iff]
  unfold U
  rw [M.V_eq_black_indexed]
  rw [← M.finite.card_involution K hK_invol]
  apply M.finite.card_congr
  intro x
  by_cases hEx : (M.reachable x && !M.reachable (M.J x)) = true
  · have ⟨hExK, hWinK⟩ := hK_excl x hEx
    have h1 : M.reachable x = true ∧ M.reachable (M.J x) = false := by
      cases hr : M.reachable x <;> cases hj : M.reachable (M.J x) <;> simp_all
    have h2 : M.reachable (K x) = true ∧ M.reachable (M.J (K x)) = false := by
      cases hr : M.reachable (K x) <;> cases hj : M.reachable (M.J (K x)) <;> simp_all
    rw [hWinK, h1.1, h1.2, h2.1, h2.2]
    cases M.winner x <;> rfl
  · have hExK : (M.reachable (K x) && !M.reachable (M.J (K x))) = false := by
      cases h : (M.reachable (K x) && !M.reachable (M.J (K x))) with
      | false => rfl
      | true =>
        have ⟨hback, _⟩ := hK_excl (K x) h
        rw [hK_invol] at hback
        exact absurd hback hEx
    have h1 : (M.reachable x && !M.reachable (M.J x)) = false := by
      cases h : (M.reachable x && !M.reachable (M.J x)) <;> simp_all
    cases hr : M.reachable x <;> cases hj : M.reachable (M.J x) <;>
    cases hrk : M.reachable (K x) <;> cases hjk : M.reachable (M.J (K x)) <;>
    cases M.winner x <;> cases M.winner (K x) <;> simp_all

end MateSystem

/-!
## Strict Separation Counterexample Witnesses

Explicit concrete finite models demonstrating that all three propositions
(`UniversalPairing`, `ColorEquality`, `EvenTotal`) are strictly nested:
  `UniversalPairing` ⊊ `ColorEquality` ⊊ `EvenTotal` ⊊ `True`.
-/
section Separations

private def fin2Finite : FiniteType (Fin 2) where
  elems := [⟨0, by decide⟩, ⟨1, by decide⟩]
  nodup := by decide
  complete := fun x => by
    rcases x with ⟨v, hv⟩
    match v, hv with
    | 0, _ => simp
    | 1, _ => simp

private def fin4Finite : FiniteType (Fin 4) where
  elems := [⟨0, by decide⟩, ⟨1, by decide⟩, ⟨2, by decide⟩, ⟨3, by decide⟩]
  nodup := by decide
  complete := fun x => by
    rcases x with ⟨v, hv⟩
    match v, hv with
    | 0, _ => simp
    | 1, _ => simp
    | 2, _ => simp
    | 3, _ => simp

/-- Witness 1: `P = 0, U = 1, V = 1` (`W = 1, B = 1`), so `ColorEquality` holds
    while `UniversalPairing` fails. -/
def witnessEqNotPairing : MateSystem (Fin 4) where
  finite := fin4Finite
  winner := fun i => if i.val % 2 == 0 then Color.white else Color.black
  J := fun i => match i.val with
    | 0 => ⟨1, by decide⟩
    | 1 => ⟨0, by decide⟩
    | 2 => ⟨3, by decide⟩
    | _ => ⟨2, by decide⟩
  J_invol := fun i => by
    rcases i with ⟨v, hv⟩
    match v, hv with
    | 0, _ => rfl
    | 1, _ => rfl
    | 2, _ => rfl
    | 3, _ => rfl
  J_winner := fun i => by
    rcases i with ⟨v, hv⟩
    match v, hv with
    | 0, _ => simp
    | 1, _ => simp
    | 2, _ => simp; decide
    | 3, _ => simp
  reachable := fun i => match i.val with
    | 0 => true   -- White win reachable, Black twin (1) unreachable -> U += 1
    | 1 => false
    | 2 => false  -- White win unreachable, Black twin (3) reachable -> V += 1
    | _ => true

theorem sep_colorEquality_not_universalPairing :
    witnessEqNotPairing.ColorEquality ∧ ¬ witnessEqNotPairing.UniversalPairing := by
  constructor
  · unfold MateSystem.ColorEquality; decide
  · intro h
    have h0 := h ⟨0, by decide⟩ rfl
    exact absurd h0 (by decide)

/-- Witness 2: `P = 0, U = 2, V = 0` (`W = 2, B = 0`), so `EvenTotal` holds
    (`W + B = 2`) while `ColorEquality` fails (`2 ≠ 0`). -/
def witnessEvenNotEq : MateSystem (Fin 4) where
  finite := fin4Finite
  winner := fun i => if i.val % 2 == 0 then Color.white else Color.black
  J := witnessEqNotPairing.J
  J_invol := witnessEqNotPairing.J_invol
  J_winner := witnessEqNotPairing.J_winner
  reachable := fun i => match i.val with
    | 0 => true   -- U += 1
    | 1 => false
    | 2 => true   -- U += 1
    | _ => false

theorem sep_evenTotal_not_colorEquality :
    witnessEvenNotEq.EvenTotal ∧ ¬ witnessEvenNotEq.ColorEquality := by
  constructor
  · exact ⟨1, by decide⟩
  · unfold MateSystem.ColorEquality; decide

/-- Witness 3: `P = 0, U = 1, V = 0` (`W = 1, B = 0`), so `EvenTotal` fails (`W + B = 1`). -/
def witnessOddTotal : MateSystem (Fin 2) where
  finite := fin2Finite
  winner := fun i => if i.val == 0 then Color.white else Color.black
  J := fun i => if i.val == 0 then ⟨1, by decide⟩ else ⟨0, by decide⟩
  J_invol := fun i => by
    rcases i with ⟨v, hv⟩
    match v, hv with
    | 0, _ => rfl
    | 1, _ => rfl
  J_winner := fun i => by
    rcases i with ⟨v, hv⟩
    match v, hv with
    | 0, _ => rfl
    | 1, _ => rfl
  reachable := fun i => i.val == 0

theorem sep_not_evenTotal : ¬ witnessOddTotal.EvenTotal := by
  rintro ⟨k, hk⟩
  have hval : witnessOddTotal.W + witnessOddTotal.B = 1 := by decide
  omega

end Separations

/-!
## Full-State vs Placement-Only Twin Distinction (`proofs/F3.md` line 20)

A mate whose placement lacks a twin automatically lacks a full-state twin
with matching rights, while the converse can fail when the reflected mate is
reachable only with a different castling-rights assignment.
-/
section FullStateVsPlacement

def placementReachable {Placement Rights : Type}
    (fullReachable : Placement → Rights → Prop) (p : Placement) : Prop :=
  ∃ r, fullReachable p r

theorem no_placement_twin_imp_no_full_twin
    {Placement Rights : Type}
    (fullReachable : Placement → Rights → Prop)
    (Jp : Placement → Placement) (Jr : Rights → Rights)
    {p : Placement} (r : Rights)
    (hNoPlacement : ¬ placementReachable fullReachable (Jp p)) :
    ¬ fullReachable (Jp p) (Jr r) := by
  intro hfull
  exact hNoPlacement ⟨Jr r, hfull⟩

theorem no_full_twin_not_imp_no_placement_twin :
    ∃ (fullReachable : Unit → Bool → Prop)
      (Jp : Unit → Unit) (Jr : Bool → Bool) (p : Unit) (r : Bool),
      fullReachable p r ∧
      ¬ fullReachable (Jp p) (Jr r) ∧
      placementReachable fullReachable (Jp p) := by
  refine ⟨fun _ r => r = true, id, Bool.not, (), true, rfl, ?_, ⟨true, rfl⟩⟩
  decide

end FullStateVsPlacement

end Checkmate
