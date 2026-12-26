/-
  Checkmate/VampireParity.lean

  Formalization of:
  1. Elliot Glazer's Master Legal-Position Parity Reduction (`card_reachable_mod2_eq_vampires_mod2`,
     stratified across arbitrary `τ`-invariant layers, plus `card_reachable_even_of_no_vampires`
     powering Chess960's 108 Class-S arrays).
     Note (Gate-2 lock): `SymGameGraph` does not assume fixed-point-freeness; these
     parity/evenness theorems explicitly require `h_fpf : ∀ v, G.tau v ≠ v` (or turn-flipping
     via `card_reachable_mod2_eq_vampires_mod2_of_turn`) and finite decidable counting.
     Involutions with fixed points are handled separately by `board_only_fixed_point_parity` /
     `graph_fixed_point_parity` counting reachable fixed points (`Reach ∩ Fix`).
  2. General Mod-2 Involution Cancellation (`cardP_mod2_eq_fixedPoints_mod2`),
     finite pairwise-disjoint vampire covers (`cardP_vampire_mod2_disjoint_union`),
     and `V10`'s Castling-Hypercube Involution (`castling_hypercube_mod2_cancellation`,
     automatic fiber-hypercube cancellation, and `FullState` lift).
  3. Conor's Exact Unreachable-Checkmate & Unreachable-Position Asymmetry Duality
     (`unreachable_mate_balance_iff_reachable_mate_balance`,
     `unreachable_turn_asymmetry_eq_vampire_turn_asymmetry`, and
     `board_only_fixed_point_parity` for involutions with fixed points such as `V_board`).
  4. Finite non-vacuity and separation witnesses for selected results
     - Witness 1: `|Vampire| = 0`, `|Reach| = 4` (even; Class-S `s0 ~> τ(s0)` analog),
     - Witness 2: `|Vampire| = 1`, `|Reach| = 3` (odd; `|Reach| % 2 = 1` non-vacuity),
     - Witness 3: Exact `Rights` Castling-Hypercube cancellation (`16` toggleable vampires
       cancelling to `0 mod 2` + `1` non-toggleable survivor giving `1 mod 2`),
     - Witness 4: Asymmetric unreachable checkmate duality (Chess960 `#746` analog:
       `ReachMateW = 1, ReachMateB = 0` forcing `UnreachMateW = 0, UnreachMateB = 1`),
     - Witness 5: Involution with a fixed point (`V_board` analog: `|Reach| = 3`,
       `|Vampire| = 0`, `|Fix_tau| = 1`).

  Pure Lean 4 core (zero Mathlib/Batteries, zero `sorry`, zero `native_decide`,
  zero custom axioms, zero `set_option`, zero `Classical.choice`).
-/

import Checkmate.CageExitCutset
import Checkmate.Chess.Basic

namespace Checkmate
namespace VampireParity

open CageExitCutset

/-!
### Part 0: Constructive Zero-Axiom `FiniteType` & `cardP` Toolkit
-/

private def removeFirst {α : Type} [DecidableEq α] (a : α) : List α → List α
  | [] => []
  | b :: t => if b = a then t else b :: removeFirst a t

private theorem length_removeFirst_of_mem {α : Type} [DecidableEq α] {a : α} :
    ∀ {l : List α}, a ∈ l → (removeFirst a l).length + 1 = l.length
  | [], h => nomatch h
  | b :: t, h => by
    unfold removeFirst
    split
    · rfl
    · rename_i hba
      cases h with
      | head => exact absurd rfl hba
      | tail _ ht =>
        change (removeFirst a t).length + 1 + 1 = t.length + 1
        rw [length_removeFirst_of_mem ht]

private theorem mem_removeFirst_imp {α : Type} [DecidableEq α] {a x : α} :
    ∀ {l : List α}, x ∈ removeFirst a l → x ∈ l
  | [], h => nomatch h
  | b :: t, h => by
    unfold removeFirst at h
    split at h
    · exact List.Mem.tail b h
    · cases h with
      | head => exact List.Mem.head t
      | tail _ ht => exact List.Mem.tail b (mem_removeFirst_imp ht)

private theorem nodup_cons_elim {α : Type} {a : α} {t : List α} (h : (a :: t).Nodup) :
    a ∉ t ∧ t.Nodup := by
  cases h with
  | cons h1 h2 => exact ⟨fun hm => h1 a hm rfl, h2⟩

private theorem nodup_cons_intro {α : Type} {a : α} {t : List α} (ha : a ∉ t) (ht : t.Nodup) :
    (a :: t).Nodup :=
  List.Pairwise.cons (fun _ hx hEq => ha (hEq ▸ hx)) ht

private theorem mem_cons_elim {α : Type} {x a : α} {t : List α} (h : x ∈ a :: t) :
    x = a ∨ x ∈ t := by
  cases h with
  | head => exact Or.inl rfl
  | tail _ hm => exact Or.inr hm

private theorem mem_removeFirst_of_nodup {α : Type} [DecidableEq α] {a x : α} :
    ∀ {l : List α}, l.Nodup → (x ∈ removeFirst a l ↔ x ≠ a ∧ x ∈ l)
  | [], _ => ⟨(fun h => by cases h), (fun ⟨_, h⟩ => by cases h)⟩
  | b :: t, hnd => by
    have ⟨hb_not, hnd_t⟩ := nodup_cons_elim hnd
    unfold removeFirst
    split
    · rename_i hba
      subst hba
      constructor
      · intro hxt
        exact ⟨fun hEq => hb_not (hEq ▸ hxt), List.Mem.tail b hxt⟩
      · intro ⟨hne, hmem⟩
        cases hmem with
        | head => exact absurd rfl hne
        | tail _ ht => exact ht
    · rename_i hba
      have ih := mem_removeFirst_of_nodup (a := a) (x := x) hnd_t
      constructor
      · intro hmem
        cases hmem with
        | head => exact ⟨hba, List.Mem.head t⟩
        | tail _ ht =>
          have ⟨hne, hxt⟩ := ih.mp ht
          exact ⟨hne, List.Mem.tail b hxt⟩
      · intro ⟨hne, hmem⟩
        cases hmem with
        | head => exact List.Mem.head _
        | tail _ ht => exact List.Mem.tail b (ih.mpr ⟨hne, ht⟩)

private theorem nodup_removeFirst {α : Type} [DecidableEq α] {a : α} :
    ∀ {l : List α}, l.Nodup → (removeFirst a l).Nodup
  | [], _ => List.Pairwise.nil
  | b :: t, hnd => by
    have ⟨hb_not, hnd_t⟩ := nodup_cons_elim hnd
    unfold removeFirst
    split
    · exact hnd_t
    · exact nodup_cons_intro (fun hm => hb_not (mem_removeFirst_imp hm)) (nodup_removeFirst hnd_t)

private theorem nodup_length_eq_of_mem_iff {α : Type} [DecidableEq α] :
    ∀ {l₁ l₂ : List α}, l₁.Nodup → l₂.Nodup → (∀ x, x ∈ l₁ ↔ x ∈ l₂) → l₁.length = l₂.length
  | [], l₂, _, _, hiff => by
    cases l₂ with
    | nil => rfl
    | cons b t => exact nomatch (hiff b).mpr (List.Mem.head t)
  | a :: t, l₂, hnd₁, hnd₂, hiff => by
    have ⟨ha_not, hnd_t⟩ := nodup_cons_elim hnd₁
    have ha_l₂ : a ∈ l₂ := (hiff a).mp (List.Mem.head t)
    have hnd_r : (removeFirst a l₂).Nodup := nodup_removeFirst hnd₂
    have hiff' : ∀ x, x ∈ t ↔ x ∈ removeFirst a l₂ := by
      intro x
      constructor
      · intro hxt
        have hne : x ≠ a := fun hEq => ha_not (hEq ▸ hxt)
        have hxl₂ : x ∈ l₂ := (hiff x).mp (List.Mem.tail a hxt)
        exact (mem_removeFirst_of_nodup hnd₂).mpr ⟨hne, hxl₂⟩
      · intro hxr
        have ⟨hne, hxl₂⟩ := (mem_removeFirst_of_nodup hnd₂).mp hxr
        cases mem_cons_elim ((hiff x).mpr hxl₂) with
        | inl hEq => exact absurd hEq hne
        | inr hxt => exact hxt
    have hlen_t := nodup_length_eq_of_mem_iff hnd_t hnd_r hiff'
    have hlen_r := length_removeFirst_of_mem ha_l₂
    change t.length + 1 = l₂.length
    rw [hlen_t, hlen_r]

private theorem even_length_of_involution_no_fix {α : Type} [DecidableEq α]
    (J : α → α) (h_invol : ∀ x, J (J x) = x) :
    ∀ (n : Nat) (l : List α),
      l.length ≤ n → l.Nodup →
      (∀ x, x ∈ l → J x ∈ l) →
      (∀ x, x ∈ l → J x ≠ x) →
      ∃ k : Nat, l.length = 2 * k
  | 0, l, hle, _, _, _ => by
    cases l with
    | nil => exact ⟨0, rfl⟩
    | cons _ _ => exact nomatch hle
  | n + 1, l, hle, hnd, hcl, hnf => by
    cases l with
    | nil => exact ⟨0, rfl⟩
    | cons a rest =>
      have ⟨ha_not, hnd_rest⟩ := nodup_cons_elim hnd
      have hJa_mem : J a ∈ a :: rest := hcl a (List.Mem.head rest)
      have hJa_ne_a : J a ≠ a := hnf a (List.Mem.head rest)
      have hJa_rest : J a ∈ rest := by
        cases mem_cons_elim hJa_mem with
        | inl hEq => exact absurd hEq hJa_ne_a
        | inr hm => exact hm
      let rest' := removeFirst (J a) rest
      have hlen_r : rest'.length + 1 = rest.length := length_removeFirst_of_mem hJa_rest
      have hle_r : rest'.length ≤ n := by
        have h1 : rest.length ≤ n := Nat.le_of_succ_le_succ hle
        rw [← hlen_r] at h1
        exact Nat.le_trans (Nat.le_succ _) h1
      have hnd_r : rest'.Nodup := nodup_removeFirst hnd_rest
      have hcl_r : ∀ x, x ∈ rest' → J x ∈ rest' := by
        intro x hx
        have ⟨hx_ne_Ja, hx_rest⟩ := (mem_removeFirst_of_nodup hnd_rest).mp hx
        have hx_ne_a : x ≠ a := fun hEq => ha_not (hEq ▸ hx_rest)
        have hJx_mem : J x ∈ a :: rest := hcl x (List.Mem.tail a hx_rest)
        have hJx_ne_a : J x ≠ a := fun hEq => hx_ne_Ja (by rw [← h_invol x, hEq])
        have hJx_rest : J x ∈ rest := by
          cases mem_cons_elim hJx_mem with
          | inl hEq => exact absurd hEq hJx_ne_a
          | inr hm => exact hm
        have hJx_ne_Ja : J x ≠ J a := fun hEq => hx_ne_a (by rw [← h_invol x, hEq, h_invol a])
        exact (mem_removeFirst_of_nodup hnd_rest).mpr ⟨hJx_ne_Ja, hJx_rest⟩
      have hnf_r : ∀ x, x ∈ rest' → J x ≠ x :=
        fun x hx => hnf x (List.Mem.tail a (mem_removeFirst_imp hx))
      have ⟨k, hk⟩ := even_length_of_involution_no_fix J h_invol n rest' hle_r hnd_r hcl_r hnf_r
      refine ⟨k + 1, ?_⟩
      change rest.length + 1 = 2 * (k + 1)
      rw [← hlen_r, hk, Nat.mul_succ]

private theorem decide_of_pos {p : Prop} [d : Decidable p] (h : p) : decide p = true := by
  cases d with
  | isTrue _ => rfl
  | isFalse hn => exact absurd h hn

private theorem decide_of_neg {p : Prop} [d : Decidable p] (h : ¬ p) : decide p = false := by
  cases d with
  | isTrue hp => exact absurd hp h
  | isFalse _ => rfl

private theorem of_decide_true {p : Prop} [d : Decidable p] (h : decide p = true) : p := by
  cases d with
  | isTrue hp => exact hp
  | isFalse _ => cases h

private theorem mem_filter_iff_zero {α : Type} (p : α → Bool) {x : α} :
    ∀ {l : List α}, x ∈ l.filter p ↔ x ∈ l ∧ p x = true
  | [] => ⟨(fun h => by cases h), (fun ⟨h, _⟩ => by cases h)⟩
  | a :: t => by
    have ih := mem_filter_iff_zero p (x := x) (l := t)
    change x ∈ (match p a with | true => a :: t.filter p | false => t.filter p) ↔ _
    cases hpa : p a with
    | true =>
      constructor
      · intro hmem
        cases hmem with
        | head => exact ⟨List.Mem.head t, hpa⟩
        | tail _ ht =>
          have ⟨hxt, hpx⟩ := ih.mp ht
          exact ⟨List.Mem.tail a hxt, hpx⟩
      · intro ⟨hmem, hpx⟩
        cases hmem with
        | head => exact List.Mem.head _
        | tail _ ht => exact List.Mem.tail a (ih.mpr ⟨ht, hpx⟩)
    | false =>
      constructor
      · intro ht
        have ⟨hxt, hpx⟩ := ih.mp ht
        exact ⟨List.Mem.tail a hxt, hpx⟩
      · intro ⟨hmem, hpx⟩
        cases hmem with
        | head => rw [hpa] at hpx; cases hpx
        | tail _ ht => exact ih.mpr ⟨ht, hpx⟩

private theorem nodup_filter_zero {α : Type} (p : α → Bool) :
    ∀ {l : List α}, l.Nodup → (l.filter p).Nodup
  | [], _ => List.Pairwise.nil
  | a :: t, hnd => by
    have ⟨ha_not, hnd_t⟩ := nodup_cons_elim hnd
    change (match p a with | true => a :: t.filter p | false => t.filter p).Nodup
    cases p a with
    | true =>
      exact nodup_cons_intro (fun hm => ha_not ((mem_filter_iff_zero p).mp hm).1) (nodup_filter_zero p hnd_t)
    | false =>
      exact nodup_filter_zero p hnd_t

private theorem filter_congr_zero {α : Type} {p q : α → Bool} (h : ∀ x, p x = q x) :
    ∀ (l : List α), l.filter p = l.filter q
  | [] => rfl
  | a :: t => by
    change (match p a with | true => a :: t.filter p | false => t.filter p) =
           (match q a with | true => a :: t.filter q | false => t.filter q)
    rw [h a, filter_congr_zero h t]

private theorem length_filter_split_zero {α : Type} (p q : α → Bool) :
    ∀ (l : List α),
      (l.filter p).length =
        (l.filter (fun x => p x && q x)).length +
        (l.filter (fun x => p x && !q x)).length
  | [] => rfl
  | a :: t => by
    have ih := length_filter_split_zero p q t
    change (match p a with | true => a :: t.filter p | false => t.filter p).length =
           (match p a && q a with
            | true => a :: t.filter (fun x => p x && q x)
            | false => t.filter (fun x => p x && q x)).length +
           (match p a && !q a with
            | true => a :: t.filter (fun x => p x && !q x)
            | false => t.filter (fun x => p x && !q x)).length
    cases p a <;> cases q a
    · exact ih
    · exact ih
    · exact congrArg Nat.succ ih
    · change (t.filter p).length + 1 =
             ((t.filter (fun x => p x && q x)).length + 1) +
             (t.filter (fun x => p x && !q x)).length
      rw [ih, Nat.add_right_comm]

private theorem filter_eq_nil_of_false {α : Type} {p : α → Bool} (h : ∀ x, p x = false) :
    ∀ (l : List α), l.filter p = []
  | [] => rfl
  | a :: t => by
    change (match p a with | true => a :: t.filter p | false => t.filter p) = []
    rw [h a]
    exact filter_eq_nil_of_false h t

private theorem map_nodup_of_inj {α β : Type} (f : α → β)
    (hinj : ∀ x y, f x = f y → x = y) :
    ∀ {l : List α}, l.Nodup → (l.map f).Nodup
  | [], _ => List.Pairwise.nil
  | a :: t, hnd => by
    have ⟨ha_not, hnd_t⟩ := nodup_cons_elim hnd
    refine nodup_cons_intro ?_ (map_nodup_of_inj f hinj hnd_t)
    intro hmem
    have haux : ∀ {l' : List α}, f a ∈ l'.map f → a ∈ l' := by
      intro l'
      induction l' with
      | nil => intro h; cases h
      | cons b rest ih =>
        intro hm
        cases mem_cons_elim hm with
        | inl hEq => exact hinj _ _ hEq.symm ▸ List.Mem.head rest
        | inr ht => exact List.Mem.tail b (ih ht)
    exact ha_not (haux hmem)

private theorem mem_map_intro {α β : Type} (f : α → β) {x : α} :
    ∀ {l : List α}, x ∈ l → f x ∈ l.map f
  | [], h => nomatch h
  | _ :: _, .head _ => List.Mem.head _
  | b :: _, .tail _ ht => List.Mem.tail (f b) (mem_map_intro f ht)

private theorem mem_map_elim {α β : Type} (f : α → β) {y : β} :
    ∀ {l : List α}, y ∈ l.map f → ∃ x, x ∈ l ∧ f x = y
  | [], h => nomatch h
  | a :: _, .head _ => ⟨a, List.Mem.head _, rfl⟩
  | a :: _, .tail _ ht =>
    let ⟨x, hx, hEq⟩ := mem_map_elim f ht
    ⟨x, List.Mem.tail a hx, hEq⟩

private theorem length_map_zero {α β : Type} (f : α → β) :
    ∀ (l : List α), (l.map f).length = l.length
  | [] => rfl
  | _ :: t => congrArg Nat.succ (length_map_zero f t)

/-- Constructive zero-axiom extensionality of `cardP`. -/
theorem cardP_congr_iff {α : Type} (F : FiniteType α) {P Q : α → Prop}
    [DecidablePred P] [DecidablePred Q] (h : ∀ x, P x ↔ Q x) :
    cardP F P = cardP F Q := by
  unfold cardP FiniteType.card
  rw [filter_congr_zero (p := fun x => decide (P x)) (q := fun x => decide (Q x)) (fun x => by
    by_cases hp : P x
    · rw [decide_of_pos hp, decide_of_pos ((h x).mp hp)]
    · rw [decide_of_neg hp, decide_of_neg (fun hq => hp ((h x).mpr hq))]) F.elems]

/-- Constructive zero-axiom independence of `cardP` from the enumeration order in `FiniteType`. -/
theorem cardP_finiteType_independent {α : Type} [DecidableEq α]
    (F₁ F₂ : FiniteType α) (P : α → Prop) [DecidablePred P] :
    cardP F₁ P = cardP F₂ P := by
  unfold cardP FiniteType.card
  apply nodup_length_eq_of_mem_iff
    (nodup_filter_zero _ F₁.nodup)
    (nodup_filter_zero _ F₂.nodup)
  intro x
  constructor
  · intro hx
    have ⟨_, hpx⟩ := (mem_filter_iff_zero _).mp hx
    exact (mem_filter_iff_zero _).mpr ⟨F₂.complete x, hpx⟩
  · intro hx
    have ⟨_, hpx⟩ := (mem_filter_iff_zero _).mp hx
    exact (mem_filter_iff_zero _).mpr ⟨F₁.complete x, hpx⟩

/-- Constructive zero-axiom splitting of `cardP` by any decidable predicate `Q`. -/
theorem cardP_split {α : Type} (F : FiniteType α) (P Q : α → Prop)
    [DecidablePred P] [DecidablePred Q] :
    cardP F P =
      cardP F (fun x => P x ∧ Q x) +
      cardP F (fun x => P x ∧ ¬ Q x) := by
  unfold cardP FiniteType.card
  rw [length_filter_split_zero (fun x => decide (P x)) (fun x => decide (Q x)) F.elems]
  have h1 : F.elems.filter (fun x => decide (P x) && decide (Q x)) =
            F.elems.filter (fun x => decide (P x ∧ Q x)) := by
    apply filter_congr_zero
    intro x
    by_cases hp : P x <;> by_cases hq : Q x
    · rw [decide_of_pos hp, decide_of_pos hq, decide_of_pos ⟨hp, hq⟩]; rfl
    · rw [decide_of_pos hp, decide_of_neg hq, decide_of_neg (fun h => hq h.2)]; rfl
    · rw [decide_of_neg hp, decide_of_pos hq, decide_of_neg (fun h => hp h.1)]; rfl
    · rw [decide_of_neg hp, decide_of_neg hq, decide_of_neg (fun h => hp h.1)]; rfl
  have h2 : F.elems.filter (fun x => decide (P x) && !decide (Q x)) =
            F.elems.filter (fun x => decide (P x ∧ ¬ Q x)) := by
    apply filter_congr_zero
    intro x
    by_cases hp : P x <;> by_cases hq : Q x
    · rw [decide_of_pos hp, decide_of_pos hq, decide_of_neg (fun h => h.2 hq)]; rfl
    · rw [decide_of_pos hp, decide_of_neg hq, decide_of_pos ⟨hp, hq⟩]; rfl
    · rw [decide_of_neg hp, decide_of_pos hq, decide_of_neg (fun h => hp h.1)]; rfl
    · rw [decide_of_neg hp, decide_of_neg hq, decide_of_neg (fun h => hp h.1)]; rfl
  rw [h1, h2]

/-- Constructive zero-axiom emptiness lemma for `cardP`. -/
theorem cardP_eq_zero_of_forall_not {α : Type} (F : FiniteType α) (P : α → Prop)
    [DecidablePred P] (h : ∀ x, ¬ P x) :
    cardP F P = 0 := by
  unfold cardP FiniteType.card
  rw [filter_eq_nil_of_false (fun x => decide_of_neg (h x)) F.elems]
  rfl

/-- Constructive zero-axiom involution cardinality invariance for `cardP`. -/
theorem cardP_involution_dec {α : Type} [DecidableEq α] (F : FiniteType α)
    (ι : α → α) (h_invol : ∀ x, ι (ι x) = x)
    (P : α → Prop) [DecidablePred P] [DecidablePred (fun x => P (ι x))] :
    cardP F (fun x => P (ι x)) = cardP F P := by
  unfold cardP FiniteType.card
  have hinj : ∀ x y, ι x = ι y → x = y := by
    intro x y hxy
    have h1 := congrArg ι hxy
    rw [h_invol x, h_invol y] at h1
    exact h1
  let l₁ := F.elems.filter (fun x => decide (P (ι x)))
  let l₂ := F.elems.filter (fun x => decide (P x))
  have hnd₁ : (l₁.map ι).Nodup :=
    map_nodup_of_inj ι hinj (nodup_filter_zero _ F.nodup)
  have hnd₂ : l₂.Nodup := nodup_filter_zero _ F.nodup
  have hiff : ∀ y, y ∈ l₁.map ι ↔ y ∈ l₂ := by
    intro y
    constructor
    · intro hm
      rcases mem_map_elim ι hm with ⟨x, hx, hxy⟩
      have ⟨_, hpx⟩ := (mem_filter_iff_zero _).mp hx
      have hPy : P y := hxy ▸ of_decide_true hpx
      exact (mem_filter_iff_zero _).mpr ⟨F.complete y, decide_of_pos hPy⟩
    · intro hm
      have ⟨_, hpy⟩ := (mem_filter_iff_zero _).mp hm
      have hPy : P y := of_decide_true hpy
      have hPι : P (ι (ι y)) := by rw [h_invol y]; exact hPy
      have hmem₁ : ι y ∈ l₁ :=
        (mem_filter_iff_zero _).mpr ⟨F.complete (ι y), decide_of_pos hPι⟩
      have hmem_map := mem_map_intro ι hmem₁
      rw [h_invol y] at hmem_map
      exact hmem_map
  have hlen := nodup_length_eq_of_mem_iff hnd₁ hnd₂ hiff
  rw [length_map_zero ι l₁] at hlen
  exact hlen

/-- Constructive zero-axiom evenness of any `ι`-closed subset with no fixed points of `ι`. -/
theorem cardP_even_of_involution_no_fix {α : Type} [DecidableEq α]
    (F : FiniteType α) (P : α → Prop) [DecidablePred P]
    (ι : α → α) (h_invol : ∀ x, ι (ι x) = x)
    (h_inv : ∀ x, P x → P (ι x))
    (h_nofix : ∀ x, P x → ι x ≠ x) :
    ∃ k : Nat, cardP F P = 2 * k := by
  unfold cardP FiniteType.card
  let l := F.elems.filter (fun x => decide (P x))
  apply even_length_of_involution_no_fix ι h_invol l.length l (Nat.le_refl _)
    (nodup_filter_zero _ F.nodup)
  · intro x hx
    have ⟨_, hpx⟩ := (mem_filter_iff_zero _).mp hx
    exact (mem_filter_iff_zero _).mpr ⟨F.complete (ι x), decide_of_pos (h_inv x (of_decide_true hpx))⟩
  · intro x hx
    have ⟨_, hpx⟩ := (mem_filter_iff_zero _).mp hx
    exact h_nofix x (of_decide_true hpx)

private theorem nat_add_left_cancel : ∀ {k a b : Nat}, k + a = k + b → a = b
  | 0, _, _, h => by rw [Nat.zero_add, Nat.zero_add] at h; exact h
  | k + 1, a, b, h => by
    rw [Nat.succ_add, Nat.succ_add] at h
    exact nat_add_left_cancel (Nat.succ.inj h)

private theorem nat_add_right_cancel {k a b : Nat} (h : a + k = b + k) : a = b := by
  rw [Nat.add_comm a k, Nat.add_comm b k] at h
  exact nat_add_left_cancel h

private theorem two_mul_add_mod_two (k m : Nat) : (2 * k + m) % 2 = m % 2 :=
  Nat.mul_add_mod 2 k m

/-- Exact three-way decomposition of any predicate `R` under an arbitrary involution `tau`:
    `R = (paired non-fixed) ⊔ (fixed points of tau) ⊔ (unpaired elements)`,
    with the paired non-fixed part guaranteed to have even cardinality `2 * k`. -/
theorem involution_three_way_decomp {α : Type} [DecidableEq α]
    (F : FiniteType α) (tau : α → α) (h_invol : ∀ x, tau (tau x) = x)
    (R : α → Prop) [DecidablePred R] :
    ∃ k : Nat,
      cardP F R =
        2 * k +
        (cardP F (fun x => R x ∧ ¬ R (tau x)) +
         cardP F (fun x => R x ∧ tau x = x)) := by
  have h1 := cardP_split F R (fun x => R (tau x))
  have h2 := cardP_split F (fun x => R x ∧ R (tau x)) (fun x => tau x = x)
  have hfix_eq :
      cardP F (fun x => (R x ∧ R (tau x)) ∧ tau x = x) =
      cardP F (fun x => R x ∧ tau x = x) := by
    apply cardP_congr_iff F
    intro x
    constructor
    · rintro ⟨⟨hR, _⟩, hfix⟩; exact ⟨hR, hfix⟩
    · rintro ⟨hR, hfix⟩
      refine ⟨⟨hR, ?_⟩, hfix⟩
      rw [hfix]; exact hR
  have hpair_even :
      ∃ k : Nat, cardP F (fun x => (R x ∧ R (tau x)) ∧ ¬ tau x = x) = 2 * k := by
    apply cardP_even_of_involution_no_fix F _ tau h_invol
    · intro x ⟨⟨hR, hRtau⟩, hne⟩
      refine ⟨⟨hRtau, ?_⟩, ?_⟩
      · rw [h_invol x]; exact hR
      · intro hEq
        rw [h_invol x] at hEq
        exact hne hEq.symm
    · intro x ⟨_, hne⟩; exact hne
  rcases hpair_even with ⟨k, hk⟩
  refine ⟨k, ?_⟩
  rw [h1, h2, hfix_eq, hk, Nat.add_comm (cardP F (fun x => R x ∧ tau x = x)) (2 * k),
      Nat.add_assoc, Nat.add_comm (cardP F (fun x => R x ∧ tau x = x))]

/-!
### Part 1: Master Legal-Position Parity Theorem (Elliot Glazer's Reduction)
-/

/-- A **vampire** of `G` is a reachable vertex whose `τ`-mirror is unreachable:
    `Vampire G v := G.Reach G.s0 v ∧ ¬ G.Reach G.s0 (G.tau v)`. -/
def Vampire {V : Type} (G : SymGameGraph V) (v : V) : Prop :=
  G.Reach G.s0 v ∧ ¬ G.Reach G.s0 (G.tau v)

instance instDecidableVampire {V : Type} (G : SymGameGraph V)
    [DecidablePred (G.Reach G.s0)] : DecidablePred (Vampire G) :=
  fun v => inferInstanceAs (Decidable (G.Reach G.s0 v ∧ ¬ G.Reach G.s0 (G.tau v)))

/-- Exact equivalence between `Vampire G` and `CageExitCutset.SymGameGraph.Unpaired`. -/
theorem vampire_iff_unpaired {V : Type} (G : SymGameGraph V) (v : V) :
    Vampire G v ↔ G.Unpaired v := by
  constructor
  · rintro ⟨hr, hnr⟩
    refine ⟨hr, fun htau => hnr ?_⟩
    have h1 := G.reach_tau htau
    rw [G.tau_invol G.s0] at h1
    exact h1
  · rintro ⟨hr, hntau⟩
    refine ⟨hr, fun hrtau => hntau ?_⟩
    have h1 := G.reach_tau hrtau
    rw [G.tau_invol v] at h1
    exact h1

/-- Automatic fixed-point-freeness of `G.tau` whenever `G.tau` flips the side to move. -/
theorem tau_fpf_of_turn_flip {V : Type} (G : SymGameGraph V)
    (turn : V → Color) (hturn : ∀ v, turn (G.tau v) = (turn v).flip) :
    ∀ v, G.tau v ≠ v := by
  intro v hEq
  have h1 := hturn v
  rw [hEq] at h1
  exact Color.flip_ne (turn v) h1.symm

/-- Automatic fixed-point-freeness of `FullState.mirror` on full FIDE states. -/
theorem fullState_mirror_fpf {Placement EP : Type}
    (mp : Placement → Placement) (me : EP → EP)
    (s : FullState Placement EP) :
    s.mirror mp me ≠ s := by
  intro hEq
  have ht : s.turn.flip = s.turn := congrArg FullState.turn hEq
  exact Color.flip_ne s.turn ht

/-- If `τ(s0)` is reachable from `s0`, then `G` has ZERO vampires. -/
theorem no_vampires_of_reach_tau_s0 {V : Type} (G : SymGameGraph V)
    (hReachTau : G.Reach G.s0 (G.tau G.s0)) :
    ∀ v, ¬ Vampire G v := by
  intro v ⟨hr, hnr⟩
  exact hnr (G.reach_trans hReachTau (G.reach_tau hr))

/-- Exact characterization: `τ(s0)` is reachable from `s0` iff `G` has zero vampires. -/
theorem reach_tau_s0_iff_no_vampires {V : Type} (G : SymGameGraph V)
    [DecidablePred (G.Reach G.s0)] :
    G.Reach G.s0 (G.tau G.s0) ↔ ∀ v, ¬ Vampire G v := by
  constructor
  · exact no_vampires_of_reach_tau_s0 G
  · intro hNo
    by_cases h : G.Reach G.s0 (G.tau G.s0)
    · exact h
    · exact absurd ⟨G.reach_refl G.s0, h⟩ (hNo G.s0)

/-- Stratified `τ`-invariant filter parity reduction:
    for ANY `τ`-invariant filter `A : V → Prop` on a fixed-point-free `SymGameGraph`,
    the reachable positions in `A` and the vampires in `A` have identical parity. -/
theorem card_reachable_filter_mod2_eq_vampires_filter_mod2
    {V : Type} [DecidableEq V]
    (G : SymGameGraph V) (F : FiniteType V)
    [DecidablePred (G.Reach G.s0)]
    (h_fpf : ∀ v, G.tau v ≠ v)
    (A : V → Prop) [DecidablePred A]
    (hA_tau : ∀ v, A (G.tau v) ↔ A v) :
    cardP F (fun v => G.Reach G.s0 v ∧ A v) % 2 =
      cardP F (fun v => Vampire G v ∧ A v) % 2 := by
  have ⟨k, hk⟩ := involution_three_way_decomp F G.tau G.tau_invol (fun v => G.Reach G.s0 v ∧ A v)
  have hFix0 : cardP F (fun v => (G.Reach G.s0 v ∧ A v) ∧ G.tau v = v) = 0 :=
    cardP_eq_zero_of_forall_not F _ (fun v ⟨_, hEq⟩ => h_fpf v hEq)
  have hVampEq :
      cardP F (fun v => (G.Reach G.s0 v ∧ A v) ∧ ¬ (G.Reach G.s0 (G.tau v) ∧ A (G.tau v))) =
      cardP F (fun v => Vampire G v ∧ A v) := by
    apply cardP_congr_iff F
    intro v
    constructor
    · rintro ⟨⟨hR, hAv⟩, hNot⟩
      refine ⟨⟨hR, fun hRtau => hNot ⟨hRtau, (hA_tau v).mpr hAv⟩⟩, hAv⟩
    · rintro ⟨⟨hR, hNotRtau⟩, hAv⟩
      exact ⟨⟨hR, hAv⟩, fun ⟨hRtau, _⟩ => hNotRtau hRtau⟩
  rw [hk, hFix0, Nat.add_zero, hVampEq, two_mul_add_mod_two]

/-- **Master Legal-Position Parity Theorem (Elliot Glazer's Reduction):**
    For ANY finite `SymGameGraph V` with fixed-point-free involution `G.tau`,
    the total number of reachable legal positions has the EXACT same parity as
    the total number of vampires:
    `cardP F (G.Reach G.s0) % 2 = cardP F (Vampire G) % 2`. -/
theorem card_reachable_mod2_eq_vampires_mod2
    {V : Type} [DecidableEq V]
    (G : SymGameGraph V) (F : FiniteType V)
    [DecidablePred (G.Reach G.s0)]
    (h_fpf : ∀ v, G.tau v ≠ v) :
    cardP F (G.Reach G.s0) % 2 = cardP F (Vampire G) % 2 := by
  have h := card_reachable_filter_mod2_eq_vampires_filter_mod2 G F h_fpf (fun _ => True) (fun _ => Iff.rfl)
  have hL : cardP F (fun v => G.Reach G.s0 v ∧ True) = cardP F (G.Reach G.s0) :=
    cardP_congr_iff F (fun _ => ⟨fun p => p.1, fun p => ⟨p, trivial⟩⟩)
  have hR : cardP F (fun v => Vampire G v ∧ True) = cardP F (Vampire G) :=
    cardP_congr_iff F (fun _ => ⟨fun p => p.1, fun p => ⟨p, trivial⟩⟩)
  rw [hL, hR] at h
  exact h

/-- Convenience corollary deriving fixed-point-freeness automatically from turn-flipping. -/
theorem card_reachable_mod2_eq_vampires_mod2_of_turn
    {V : Type} [DecidableEq V]
    (G : SymGameGraph V) (F : FiniteType V)
    [DecidablePred (G.Reach G.s0)]
    (turn : V → Color) (hturn : ∀ v, turn (G.tau v) = (turn v).flip) :
    cardP F (G.Reach G.s0) % 2 = cardP F (Vampire G) % 2 :=
  card_reachable_mod2_eq_vampires_mod2 G F (tau_fpf_of_turn_flip G turn hturn)

/-- **Stratified Legal-Position Parity Theorem:**
    On a finite `SymGameGraph V` with fixed-point-free involution `G.tau`, across ANY
    `τ`-invariant layer function `layer : V → L` (e.g., piece count, pawn count,
    material signature) and ANY layer `ℓ : L`:
    `cardP F (Reach ∩ layer⁻¹(ℓ)) % 2 = cardP F (Vampire ∩ layer⁻¹(ℓ)) % 2`. -/
theorem card_reachable_layer_mod2_eq_vampires_layer_mod2
    {V L : Type} [DecidableEq V] [DecidableEq L]
    (G : SymGameGraph V) (F : FiniteType V)
    [DecidablePred (G.Reach G.s0)]
    (h_fpf : ∀ v, G.tau v ≠ v)
    (layer : V → L) (hlayer_tau : ∀ v, layer (G.tau v) = layer v) (ℓ : L) :
    cardP F (fun v => G.Reach G.s0 v ∧ layer v = ℓ) % 2 =
      cardP F (fun v => Vampire G v ∧ layer v = ℓ) % 2 :=
  card_reachable_filter_mod2_eq_vampires_filter_mod2 G F h_fpf
    (fun v => layer v = ℓ) (fun v => by rw [hlayer_tau v])

/-- **Zero-Vampire Evenness Theorem (Powering Chess960's 108 Class-S Arrays):**
    On a finite `SymGameGraph V` with fixed-point-free involution `G.tau`, if
    `G.Reach G.s0 (G.tau G.s0)` (so every reachable position is paired and `G` has zero
    vampires), then the total number of reachable legal positions is EVEN (`% 2 = 0`). -/
theorem card_reachable_even_of_no_vampires
    {V : Type} [DecidableEq V]
    (G : SymGameGraph V) (F : FiniteType V)
    [DecidablePred (G.Reach G.s0)]
    (h_fpf : ∀ v, G.tau v ≠ v)
    (hReachTau : G.Reach G.s0 (G.tau G.s0)) :
    cardP F (G.Reach G.s0) % 2 = 0 := by
  rw [card_reachable_mod2_eq_vampires_mod2 G F h_fpf]
  rw [cardP_eq_zero_of_forall_not F (Vampire G) (no_vampires_of_reach_tau_s0 G hReachTau)]

/-- Stratified Zero-Vampire Evenness: for fixed-point-free `G.tau`, when `s0 ~> τ(s0)`,
    EVERY `τ`-invariant layer has an even number of reachable legal positions. -/
theorem card_reachable_layer_even_of_no_vampires
    {V L : Type} [DecidableEq V] [DecidableEq L]
    (G : SymGameGraph V) (F : FiniteType V)
    [DecidablePred (G.Reach G.s0)]
    (h_fpf : ∀ v, G.tau v ≠ v)
    (hReachTau : G.Reach G.s0 (G.tau G.s0))
    (layer : V → L) (hlayer_tau : ∀ v, layer (G.tau v) = layer v) (ℓ : L) :
    cardP F (fun v => G.Reach G.s0 v ∧ layer v = ℓ) % 2 = 0 := by
  rw [card_reachable_layer_mod2_eq_vampires_layer_mod2 G F h_fpf layer hlayer_tau ℓ]
  rw [cardP_eq_zero_of_forall_not F _ (fun v ⟨hv, _⟩ => no_vampires_of_reach_tau_s0 G hReachTau v hv)]

/-- Equivalent form assuming directly `∀ v, ¬ Vampire G v`. -/
theorem card_reachable_even_of_forall_not_vampire
    {V : Type} [DecidableEq V]
    (G : SymGameGraph V) (F : FiniteType V)
    [DecidablePred (G.Reach G.s0)]
    (h_fpf : ∀ v, G.tau v ≠ v)
    (hNoVamp : ∀ v, ¬ Vampire G v) :
    cardP F (G.Reach G.s0) % 2 = 0 := by
  rw [card_reachable_mod2_eq_vampires_mod2 G F h_fpf]
  rw [cardP_eq_zero_of_forall_not F (Vampire G) hNoVamp]

/-!
### Part 2: General Mod-2 Involution Cancellation & Castling-Hypercube Involution
-/

/-- **General Mod-2 Involution Cancellation Lemma:**
    For ANY finite type `F : FiniteType α`, predicate `P : α → Prop`, and involution `ι : α → α`
    leaving `P` invariant (`∀ x, P x → P (ι x)`), the cardinality of `P` mod 2 equals the
    cardinality of its `ι`-fixed points mod 2:
    `cardP F P % 2 = cardP F (fun x => P x ∧ ι x = x) % 2`. -/
theorem cardP_mod2_eq_fixedPoints_mod2
    {α : Type} [DecidableEq α]
    (F : FiniteType α) (P : α → Prop) [DecidablePred P]
    (ι : α → α) (h_invol : ∀ x, ι (ι x) = x) (h_inv : ∀ x, P x → P (ι x)) :
    cardP F P % 2 = cardP F (fun x => P x ∧ ι x = x) % 2 := by
  have ⟨k, hk⟩ := involution_three_way_decomp F ι h_invol P
  have hUnp0 : cardP F (fun x => P x ∧ ¬ P (ι x)) = 0 :=
    cardP_eq_zero_of_forall_not F _ (fun x ⟨hP, hNot⟩ => hNot (h_inv x hP))
  rw [hk, hUnp0, Nat.zero_add, two_mul_add_mod_two]

/-- Binary disjoint union cardinality identity. -/
theorem cardP_disjoint_union_two {α : Type}
    (F : FiniteType α) (U R₁ R₂ : α → Prop)
    [DecidablePred U] [DecidablePred R₁] [DecidablePred R₂]
    (hDisj : ∀ x, ¬ (R₁ x ∧ R₂ x))
    (hCover : ∀ x, U x ↔ R₁ x ∨ R₂ x) :
    cardP F U = cardP F R₁ + cardP F R₂ := by
  rw [cardP_split F U R₁]
  have h1 : cardP F (fun x => U x ∧ R₁ x) = cardP F R₁ := by
    apply cardP_congr_iff F
    intro x
    exact ⟨fun p => p.2, fun hr1 => ⟨(hCover x).mpr (Or.inl hr1), hr1⟩⟩
  have h2 : cardP F (fun x => U x ∧ ¬ R₁ x) = cardP F R₂ := by
    apply cardP_congr_iff F
    intro x
    constructor
    · rintro ⟨hu, hnr1⟩
      cases (hCover x).mp hu with
      | inl hr1 => exact absurd hr1 hnr1
      | inr hr2 => exact hr2
    · intro hr2
      exact ⟨(hCover x).mpr (Or.inr hr2), fun hr1 => hDisj x ⟨hr1, hr2⟩⟩
  rw [h1, h2]

/-- Constructive sum over `Fin k` (reduces by `rfl` on concrete `k`, zero axioms). -/
def finSum : (k : Nat) → (Fin k → Nat) → Nat
  | 0, _ => 0
  | k + 1, f => f ⟨0, Nat.zero_lt_succ k⟩ + finSum k (fun i => f i.succ)

/-- Exact cardinality of any `k`-part pairwise-disjoint cover `U = R₁ ⊔ R₂ ⊔ ... ⊔ R_k`. -/
theorem cardP_disjoint_union_fin {α : Type} (F : FiniteType α) :
    ∀ (k : Nat) (U : α → Prop) [DecidablePred U]
      (R : Fin k → α → Prop) [∀ i, DecidablePred (R i)],
      (∀ (i j : Fin k), i ≠ j → ∀ x, ¬ (R i x ∧ R j x)) →
      (∀ x, U x ↔ ∃ i : Fin k, R i x) →
      cardP F U = finSum k (fun i => cardP F (R i))
  | 0, U, _, _, _, _, hCover => by
    unfold finSum
    exact cardP_eq_zero_of_forall_not F U (fun x hx =>
      let ⟨i, _⟩ := (hCover x).mp hx
      nomatch i.isLt)
  | k + 1, U, _, R, _, hDisj, hCover => by
    let i0 : Fin (k + 1) := ⟨0, Nat.zero_lt_succ k⟩
    let Urest : α → Prop := fun x => U x ∧ ¬ R i0 x
    have hDisj0 : ∀ x, ¬ (R i0 x ∧ Urest x) := fun x ⟨h0, ⟨_, hn0⟩⟩ => hn0 h0
    have hCover0 : ∀ x, U x ↔ R i0 x ∨ Urest x := by
      intro x
      constructor
      · intro hu
        by_cases h0 : R i0 x
        · exact Or.inl h0
        · exact Or.inr ⟨hu, h0⟩
      · intro h
        cases h with
        | inl h0 => exact (hCover x).mpr ⟨i0, h0⟩
        | inr hr => exact hr.1
    have hSplit := cardP_disjoint_union_two F U (R i0) Urest hDisj0 hCover0
    have hDisjRest : ∀ (i j : Fin k), i ≠ j → ∀ x, ¬ (R i.succ x ∧ R j.succ x) := by
      intro i j hij x
      apply hDisj i.succ j.succ
      intro hEq
      apply hij
      exact Fin.ext (Nat.succ.inj (congrArg Fin.val hEq))
    have hCoverRest : ∀ x, Urest x ↔ ∃ i : Fin k, R i.succ x := by
      intro x
      constructor
      · rintro ⟨hu, hn0⟩
        rcases (hCover x).mp hu with ⟨⟨m, hm⟩, hRm⟩
        cases m with
        | zero => exact absurd hRm hn0
        | succ m' => exact ⟨⟨m', Nat.lt_of_succ_lt_succ hm⟩, hRm⟩
      · rintro ⟨i, hRi⟩
        refine ⟨(hCover x).mpr ⟨i.succ, hRi⟩, fun h0 => ?_⟩
        have hne : i0 ≠ i.succ := fun hEq => nomatch (congrArg Fin.val hEq)
        exact hDisj i0 i.succ hne x ⟨h0, hRi⟩
    have hIH := cardP_disjoint_union_fin F k Urest (fun i => R i.succ) hDisjRest hCoverRest
    unfold finSum
    rw [hSplit, hIH]

/-- **Pairwise-Disjoint Cover Mod-2 Summation (`cardP_vampire_mod2_disjoint_union`):**
    For any pairwise-disjoint cover `U = R₁ ⊔ R₂ ⊔ ... ⊔ R_k`,
    `cardP F U % 2 = (cardP F R₁ + ... + cardP F R_k) % 2`. -/
theorem cardP_vampire_mod2_disjoint_union
    {α : Type} (F : FiniteType α) (U : α → Prop) [DecidablePred U]
    {k : Nat} (R : Fin k → α → Prop) [∀ i, DecidablePred (R i)]
    (hDisj : ∀ (i j : Fin k), i ≠ j → ∀ x, ¬ (R i x ∧ R j x))
    (hCover : ∀ x, U x ↔ ∃ i : Fin k, R i x) :
    cardP F U % 2 = finSum k (fun i => cardP F (R i)) % 2 := by
  rw [cardP_disjoint_union_fin F k U R hDisj hCover]

/-- List-indexed pairwise-disjoint cover summation (exact and mod-2). -/
theorem cardP_disjoint_union_list {α ι : Type} (F : FiniteType α) :
    ∀ (idxs : List ι) (U : α → Prop) [DecidablePred U]
      (R : ι → α → Prop) [∀ i, DecidablePred (R i)],
      idxs.Nodup →
      (∀ i, i ∈ idxs → ∀ j, j ∈ idxs → i ≠ j → ∀ x, ¬ (R i x ∧ R j x)) →
      (∀ x, U x ↔ ∃ i, i ∈ idxs ∧ R i x) →
      cardP F U = (idxs.map (fun i => cardP F (R i))).sum
  | [], U, _, _, _, _, _, hCover =>
    cardP_eq_zero_of_forall_not F U (fun x hx =>
      let ⟨_, hm, _⟩ := (hCover x).mp hx
      nomatch hm)
  | i0 :: rest, U, _, R, _, hnd, hDisj, hCover => by
    have ⟨hi0_not, hnd_rest⟩ := nodup_cons_elim hnd
    let Urest : α → Prop := fun x => U x ∧ ¬ R i0 x
    have hDisj0 : ∀ x, ¬ (R i0 x ∧ Urest x) := fun x ⟨h0, ⟨_, hn0⟩⟩ => hn0 h0
    have hCover0 : ∀ x, U x ↔ R i0 x ∨ Urest x := by
      intro x
      constructor
      · intro hu
        by_cases h0 : R i0 x
        · exact Or.inl h0
        · exact Or.inr ⟨hu, h0⟩
      · intro h
        cases h with
        | inl h0 => exact (hCover x).mpr ⟨i0, List.Mem.head rest, h0⟩
        | inr hr => exact hr.1
    have hSplit := cardP_disjoint_union_two F U (R i0) Urest hDisj0 hCover0
    have hDisjRest : ∀ i, i ∈ rest → ∀ j, j ∈ rest → i ≠ j → ∀ x, ¬ (R i x ∧ R j x) :=
      fun i hi j hj => hDisj i (List.Mem.tail i0 hi) j (List.Mem.tail i0 hj)
    have hCoverRest : ∀ x, Urest x ↔ ∃ i, i ∈ rest ∧ R i x := by
      intro x
      constructor
      · rintro ⟨hu, hn0⟩
        rcases (hCover x).mp hu with ⟨i, hi, hRi⟩
        cases mem_cons_elim hi with
        | inl hEq => subst hEq; exact absurd hRi hn0
        | inr hm => exact ⟨i, hm, hRi⟩
      · rintro ⟨i, hi, hRi⟩
        refine ⟨(hCover x).mpr ⟨i, List.Mem.tail i0 hi, hRi⟩, fun h0 => ?_⟩
        have hne : i0 ≠ i := fun hEq => hi0_not (hEq ▸ hi)
        exact hDisj i0 (List.Mem.head rest) i (List.Mem.tail i0 hi) hne x ⟨h0, hRi⟩
    have hIH := cardP_disjoint_union_list F rest Urest R hnd_rest hDisjRest hCoverRest
    change cardP F U = cardP F (R i0) + (rest.map (fun i => cardP F (R i))).sum
    rw [hSplit, hIH]

/-- Direct bridge combining Elliot Glazer's reduction with any disjoint vampire partition:
    `cardP F (G.Reach G.s0) % 2 = (cardP F R₁ + ... + cardP F R_k) % 2`. -/
theorem card_reachable_mod2_eq_vampire_disjoint_union
    {V : Type} [DecidableEq V]
    (G : SymGameGraph V) (F : FiniteType V)
    [DecidablePred (G.Reach G.s0)]
    (h_fpf : ∀ v, G.tau v ≠ v)
    {k : Nat} (R : Fin k → V → Prop) [∀ i, DecidablePred (R i)]
    (hDisj : ∀ (i j : Fin k), i ≠ j → ∀ x, ¬ (R i x ∧ R j x))
    (hCover : ∀ x, Vampire G x ↔ ∃ i : Fin k, R i x) :
    cardP F (G.Reach G.s0) % 2 = finSum k (fun i => cardP F (R i)) % 2 := by
  rw [card_reachable_mod2_eq_vampires_mod2 G F h_fpf]
  exact cardP_vampire_mod2_disjoint_union F (Vampire G) R hDisj hCover

/-!
#### Castling-Hypercube Involution (`V10`)
-/

/-- The four individual castling-rights bits (`K`, `Q`, `k`, `q`). -/
inductive CastleBit where
  | wk | wq | bk | bq
  deriving DecidableEq, Repr

/-- Toggle a single castling-rights bit in `Checkmate.Rights`. -/
def toggleCastleBit (b : CastleBit) (r : Rights) : Rights :=
  match b with
  | .wk => { r with wk := !r.wk }
  | .wq => { r with wq := !r.wq }
  | .bk => { r with bk := !r.bk }
  | .bq => { r with bq := !r.bq }

theorem toggleCastleBit_invol (b : CastleBit) (r : Rights) :
    toggleCastleBit b (toggleCastleBit b r) = r := by
  cases b <;> cases r with
  | mk wk wq bk bq =>
    cases wk <;> cases wq <;> cases bk <;> cases bq <;> rfl

theorem toggleCastleBit_ne (b : CastleBit) (r : Rights) :
    toggleCastleBit b r ≠ r := by
  intro hEq
  cases b <;> cases r with
  | mk wk wq bk bq =>
    cases wk <;> cases wq <;> cases bk <;> cases bq <;> cases hEq

/-- State-indexed castling-bit toggle involution on `α × Rights`:
    because `bit : α → CastleBit` depends only on the non-rights component `a : α`,
    `(a, r) ↦ (a, toggleCastleBit (bit a) r)` is unconditionally a fixed-point-free involution! -/
def toggleRightsMap {α : Type} (bit : α → CastleBit) (x : α × Rights) : α × Rights :=
  (x.1, toggleCastleBit (bit x.1) x.2)

theorem toggleRightsMap_invol {α : Type} (bit : α → CastleBit) (x : α × Rights) :
    toggleRightsMap bit (toggleRightsMap bit x) = x := by
  cases x with
  | mk a r =>
    unfold toggleRightsMap
    exact congrArg (Prod.mk a) (toggleCastleBit_invol (bit a) r)

theorem toggleRightsMap_fpf {α : Type} (bit : α → CastleBit) (x : α × Rights) :
    toggleRightsMap bit x ≠ x := by
  cases x with
  | mk a r =>
    intro hEq
    exact toggleCastleBit_ne (bit a) r (congrArg Prod.snd hEq)

/-- **Castling-Hypercube Mod-2 Cancellation (`castling_hypercube_mod2_cancellation`):**
    If `S ⊆ α × Rights` contains a subset `S_free ⊆ S` on which a castling bit `bit a`
    is freely toggleable (`∀ a r, S_free (a, r) → S_free (a, toggleCastleBit (bit a) r)`),
    then `S_free` cancels out `0 mod 2` and:
    `cardP F S % 2 = cardP F (fun x => S x ∧ ¬ S_free x) % 2`. -/
theorem castling_hypercube_mod2_cancellation
    {α : Type} [DecidableEq α]
    (F : FiniteType (α × Rights))
    (S S_free : α × Rights → Prop)
    [DecidablePred S] [DecidablePred S_free]
    (bit : α → CastleBit)
    (hSub : ∀ x, S_free x → S x)
    (hToggle : ∀ a r, S_free (a, r) → S_free (a, toggleCastleBit (bit a) r)) :
    cardP F S % 2 = cardP F (fun x => S x ∧ ¬ S_free x) % 2 := by
  have hSplit := cardP_split F S S_free
  have hSubEq : cardP F (fun x => S x ∧ S_free x) = cardP F S_free :=
    cardP_congr_iff F (fun x => ⟨fun p => p.2, fun hf => ⟨hSub x hf, hf⟩⟩)
  have hInv : ∀ x : α × Rights, S_free x → S_free (toggleRightsMap bit x) := by
    intro ⟨a, r⟩ hf
    exact hToggle a r hf
  have ⟨k, hk⟩ := cardP_even_of_involution_no_fix F S_free (toggleRightsMap bit)
    (toggleRightsMap_invol bit) hInv (fun x _ => toggleRightsMap_fpf bit x)
  rw [hSplit, hSubEq, hk, two_mul_add_mod_two]

private def memBool {α : Type} [DecidableEq α] (a : α) : List α → Bool
  | [] => false
  | b :: t => if a = b then true else memBool a t

private theorem mem_of_memBool_eq_true {α : Type} [DecidableEq α] {a : α} :
    ∀ {l : List α}, memBool a l = true → a ∈ l
  | [], h => by cases h
  | b :: t, h => by
    unfold memBool at h
    split at h
    · rename_i hEq; subst hEq; exact List.Mem.head t
    · exact List.Mem.tail b (mem_of_memBool_eq_true h)

/-- Explicit 16-element list of all 4-bit castling rights masks (zero-axiom enumeration). -/
def allRights : List Rights :=
  [ ⟨false, false, false, false⟩, ⟨false, false, false, true⟩,
    ⟨false, false, true,  false⟩, ⟨false, false, true,  true⟩,
    ⟨false, true,  false, false⟩, ⟨false, true,  false, true⟩,
    ⟨false, true,  true,  false⟩, ⟨false, true,  true,  true⟩,
    ⟨true,  false, false, false⟩, ⟨true,  false, false, true⟩,
    ⟨true,  false, true,  false⟩, ⟨true,  false, true,  true⟩,
    ⟨true,  true,  false, false⟩, ⟨true,  true,  false, true⟩,
    ⟨true,  true,  true,  false⟩, ⟨true,  true,  true,  true⟩ ]

theorem mem_allRights (r : Rights) : r ∈ allRights := by
  cases r with
  | mk wk wq bk bq =>
    cases wk <;> cases wq <;> cases bk <;> cases bq <;> exact mem_of_memBool_eq_true rfl

private def forallListBool {α : Type} (p : α → Bool) : List α → Bool
  | [] => true
  | a :: t => p a && forallListBool p t

private theorem forallListBool_eq_true_iff {α : Type} (p : α → Bool) :
    ∀ (l : List α), forallListBool p l = true ↔ ∀ x, x ∈ l → p x = true
  | [] => ⟨(fun _ _ hx => nomatch hx), (fun _ => rfl)⟩
  | a :: t => by
    have ih := forallListBool_eq_true_iff p t
    unfold forallListBool
    cases hpa : p a with
    | true =>
      change forallListBool p t = true ↔ _
      constructor
      · intro ht x hx
        cases hx with
        | head => exact hpa
        | tail _ hxt => exact ih.mp ht x hxt
      · intro hall
        exact ih.mpr (fun x hx => hall x (List.Mem.tail a hx))
    | false =>
      change false = true ↔ _
      constructor
      · intro h; cases h
      · intro hall
        have h1 := hall a (List.Mem.head t)
        rw [hpa] at h1
        cases h1

/-- A castling bit `b` is freely toggleable on the entire `Rights`-fiber over `a` in `S`. -/
def FreeFiberBit {α : Type} (S : α × Rights → Prop) (a : α) (b : CastleBit) : Prop :=
  ∀ r : Rights, S (a, r) ↔ S (a, toggleCastleBit b r)

instance instDecidableFreeFiberBit {α : Type} (S : α × Rights → Prop) [DecidablePred S]
    (a : α) (b : CastleBit) : Decidable (FreeFiberBit S a b) :=
  let check : Rights → Bool := fun r => decide (S (a, r)) == decide (S (a, toggleCastleBit b r))
  if h : forallListBool check allRights = true then
    isTrue (fun r => by
      have hr := (forallListBool_eq_true_iff check allRights).mp h r (mem_allRights r)
      dsimp only [check] at hr
      by_cases h1 : S (a, r) <;> by_cases h2 : S (a, toggleCastleBit b r)
      · exact ⟨fun _ => h2, fun _ => h1⟩
      · rw [decide_of_pos h1, decide_of_neg h2] at hr; cases hr
      · rw [decide_of_neg h1, decide_of_pos h2] at hr; cases hr
      · exact ⟨fun hs => absurd hs h1, fun hs => absurd hs h2⟩)
  else
    isFalse (fun hfree => by
      apply h
      apply (forallListBool_eq_true_iff check allRights).mpr
      intro r _
      dsimp only [check]
      by_cases h1 : S (a, r)
      · rw [decide_of_pos h1, decide_of_pos ((hfree r).mp h1)]; rfl
      · rw [decide_of_neg h1, decide_of_neg (fun h2 => h1 ((hfree r).mpr h2))]; rfl)

/-- `a` has at least one freely toggleable castling bit across its `Rights`-fiber in `S`. -/
def HasFreeCastleBit {α : Type} (S : α × Rights → Prop) (a : α) : Prop :=
  FreeFiberBit S a .wk ∨ FreeFiberBit S a .wq ∨ FreeFiberBit S a .bk ∨ FreeFiberBit S a .bq

instance instDecidableHasFreeCastleBit {α : Type} (S : α × Rights → Prop) [DecidablePred S] :
    DecidablePred (HasFreeCastleBit S) :=
  fun a => inferInstanceAs (Decidable
    (FreeFiberBit S a .wk ∨ FreeFiberBit S a .wq ∨ FreeFiberBit S a .bk ∨ FreeFiberBit S a .bq))

/-- Canonical choice of first freely toggleable castling bit at `a`. -/
def pickFreeBit {α : Type} (S : α × Rights → Prop) [DecidablePred S] (a : α) : CastleBit :=
  if FreeFiberBit S a .wk then .wk
  else if FreeFiberBit S a .wq then .wq
  else if FreeFiberBit S a .bk then .bk
  else .bq

theorem freeFiberBit_pickFreeBit {α : Type} (S : α × Rights → Prop) [DecidablePred S]
    {a : α} (h : HasFreeCastleBit S a) :
    FreeFiberBit S a (pickFreeBit S a) := by
  unfold pickFreeBit
  split
  · assumption
  · split
    · assumption
    · split
      · assumption
      · rename_i hnk hnq hnbk
        rcases h with hk | hq | hbk | hbq
        · exact absurd hk hnk
        · exact absurd hq hnq
        · exact absurd hbk hnbk
        · exact hbq

/-- **Automatic Fiber-Hypercube Cancellation:**
    Every placement `a` whose `Rights`-fiber in `S` admits ANY freely toggleable castling bit
    (i.e. any positive-dimensional subcube of `{0,1}^4`) cancels automatically `0 mod 2`. -/
theorem castling_hypercube_auto_cancellation
    {α : Type} [DecidableEq α]
    (F : FiniteType (α × Rights))
    (S : α × Rights → Prop) [DecidablePred S] :
    cardP F S % 2 = cardP F (fun x => S x ∧ ¬ HasFreeCastleBit S x.1) % 2 := by
  have h := castling_hypercube_mod2_cancellation F S
    (fun x => S x ∧ HasFreeCastleBit S x.1) (pickFreeBit S)
    (fun _ hx => hx.1)
    (fun a r ⟨hS, hHas⟩ => ⟨(freeFiberBit_pickFreeBit S hHas r).mp hS, hHas⟩)
  rw [h]
  apply congrArg (· % 2)
  apply cardP_congr_iff F
  intro x
  constructor
  · rintro ⟨hS, hNot⟩
    exact ⟨hS, fun hHas => hNot ⟨hS, hHas⟩⟩
  · rintro ⟨hS, hNotHas⟩
    exact ⟨hS, fun ⟨_, hHas⟩ => hNotHas hHas⟩

/-- Direct lift of `castling_hypercube_mod2_cancellation` to FIDE `FullState Placement EP`. -/
theorem fullState_castling_hypercube_mod2_cancellation
    {Placement EP : Type} [DecidableEq Placement] [DecidableEq EP]
    (F : FiniteType (FullState Placement EP))
    (S S_free : FullState Placement EP → Prop)
    [DecidablePred S] [DecidablePred S_free]
    (bit : Placement → Color → Option EP → CastleBit)
    (hSub : ∀ s, S_free s → S s)
    (hToggle : ∀ s, S_free s →
      S_free { s with rights := toggleCastleBit (bit s.placement s.turn s.ep) s.rights }) :
    cardP F S % 2 = cardP F (fun s => S s ∧ ¬ S_free s) % 2 := by
  let ι : FullState Placement EP → FullState Placement EP :=
    fun s => { s with rights := toggleCastleBit (bit s.placement s.turn s.ep) s.rights }
  have hInvol : ∀ s, ι (ι s) = s := by
    intro ⟨p, t, r, ep⟩
    change FullState.mk p t (toggleCastleBit (bit p t ep) (toggleCastleBit (bit p t ep) r)) ep =
           FullState.mk p t r ep
    rw [toggleCastleBit_invol]
  have hFpf : ∀ s, ι s ≠ s := by
    intro ⟨p, t, r, ep⟩ hEq
    exact toggleCastleBit_ne (bit p t ep) r (congrArg FullState.rights hEq)
  have hSplit := cardP_split F S S_free
  have hSubEq : cardP F (fun s => S s ∧ S_free s) = cardP F S_free :=
    cardP_congr_iff F (fun s => ⟨fun p => p.2, fun hf => ⟨hSub s hf, hf⟩⟩)
  have ⟨k, hk⟩ := cardP_even_of_involution_no_fix F S_free ι hInvol hToggle (fun s _ => hFpf s)
  rw [hSplit, hSubEq, hk, two_mul_add_mod_two]

/-!
### Part 3: Conor's Exact Unreachable-Checkmate & Unreachable-Position Asymmetry Duality
-/

/-- Unreachable static board-legal positions: `BoardLegal v ∧ ¬ G.Reach G.s0 v`. -/
def UnreachBoardLegal {V : Type} (G : SymGameGraph V) (BoardLegal : V → Prop) (v : V) : Prop :=
  BoardLegal v ∧ ¬ G.Reach G.s0 v

/-- Reachable static White checkmates. -/
def ReachMateW {V : Type} (G : SymGameGraph V) (BoardMateW : V → Prop) (v : V) : Prop :=
  BoardMateW v ∧ G.Reach G.s0 v

/-- Reachable static Black checkmates. -/
def ReachMateB {V : Type} (G : SymGameGraph V) (BoardMateB : V → Prop) (v : V) : Prop :=
  BoardMateB v ∧ G.Reach G.s0 v

/-- Unreachable static White checkmates. -/
def UnreachMateW {V : Type} (G : SymGameGraph V) (BoardMateW : V → Prop) (v : V) : Prop :=
  BoardMateW v ∧ ¬ G.Reach G.s0 v

/-- Unreachable static Black checkmates. -/
def UnreachMateB {V : Type} (G : SymGameGraph V) (BoardMateB : V → Prop) (v : V) : Prop :=
  BoardMateB v ∧ ¬ G.Reach G.s0 v

instance instDecidableUnreachBoardLegal {V : Type} (G : SymGameGraph V) (BoardLegal : V → Prop)
    [DecidablePred BoardLegal] [DecidablePred (G.Reach G.s0)] :
    DecidablePred (UnreachBoardLegal G BoardLegal) :=
  fun v => inferInstanceAs (Decidable (BoardLegal v ∧ ¬ G.Reach G.s0 v))

instance instDecidableReachMateW {V : Type} (G : SymGameGraph V) (BoardMateW : V → Prop)
    [DecidablePred BoardMateW] [DecidablePred (G.Reach G.s0)] :
    DecidablePred (ReachMateW G BoardMateW) :=
  fun v => inferInstanceAs (Decidable (BoardMateW v ∧ G.Reach G.s0 v))

instance instDecidableReachMateB {V : Type} (G : SymGameGraph V) (BoardMateB : V → Prop)
    [DecidablePred BoardMateB] [DecidablePred (G.Reach G.s0)] :
    DecidablePred (ReachMateB G BoardMateB) :=
  fun v => inferInstanceAs (Decidable (BoardMateB v ∧ G.Reach G.s0 v))

instance instDecidableUnreachMateW {V : Type} (G : SymGameGraph V) (BoardMateW : V → Prop)
    [DecidablePred BoardMateW] [DecidablePred (G.Reach G.s0)] :
    DecidablePred (UnreachMateW G BoardMateW) :=
  fun v => inferInstanceAs (Decidable (BoardMateW v ∧ ¬ G.Reach G.s0 v))

instance instDecidableUnreachMateB {V : Type} (G : SymGameGraph V) (BoardMateB : V → Prop)
    [DecidablePred BoardMateB] [DecidablePred (G.Reach G.s0)] :
    DecidablePred (UnreachMateB G BoardMateB) :=
  fun v => inferInstanceAs (Decidable (BoardMateB v ∧ ¬ G.Reach G.s0 v))

/-- **Conor's Unreachable-Checkmate Duality Theorem (`unreachable_mate_balance_iff_reachable_mate_balance`):**
    For ANY static board-legal checkmate sets `BoardMateW, BoardMateB` exchanged by `G.tau`:
      1. `cardP F UnreachMateW + cardP F ReachMateW = cardP F UnreachMateB + cardP F ReachMateB`,
      2. `cardP F UnreachMateW = cardP F UnreachMateB ↔ cardP F ReachMateW = cardP F ReachMateB`. -/
theorem unreachable_mate_balance_iff_reachable_mate_balance
    {V : Type} [DecidableEq V]
    (G : SymGameGraph V) (F : FiniteType V)
    [DecidablePred (G.Reach G.s0)]
    (BoardMateW BoardMateB : V → Prop)
    [DecidablePred BoardMateW] [DecidablePred BoardMateB]
    (hTauMate : ∀ v, BoardMateW (G.tau v) ↔ BoardMateB v) :
    (cardP F (UnreachMateW G BoardMateW) + cardP F (ReachMateW G BoardMateW) =
     cardP F (UnreachMateB G BoardMateB) + cardP F (ReachMateB G BoardMateB)) ∧
    (cardP F (UnreachMateW G BoardMateW) = cardP F (UnreachMateB G BoardMateB) ↔
     cardP F (ReachMateW G BoardMateW) = cardP F (ReachMateB G BoardMateB)) := by
  have hSplitW :
      cardP F BoardMateW =
        cardP F (UnreachMateW G BoardMateW) + cardP F (ReachMateW G BoardMateW) := by
    rw [cardP_split F BoardMateW (G.Reach G.s0), Nat.add_comm]
    rfl
  have hSplitB :
      cardP F BoardMateB =
        cardP F (UnreachMateB G BoardMateB) + cardP F (ReachMateB G BoardMateB) := by
    rw [cardP_split F BoardMateB (G.Reach G.s0), Nat.add_comm]
    rfl
  have hEqStatic : cardP F BoardMateW = cardP F BoardMateB := by
    rw [← cardP_involution_dec F G.tau G.tau_invol BoardMateW]
    exact cardP_congr_iff F hTauMate
  have hSum :
      cardP F (UnreachMateW G BoardMateW) + cardP F (ReachMateW G BoardMateW) =
      cardP F (UnreachMateB G BoardMateB) + cardP F (ReachMateB G BoardMateB) := by
    rw [← hSplitW, ← hSplitB]
    exact hEqStatic
  refine ⟨hSum, ?_⟩
  constructor
  · intro hU
    rw [hU] at hSum
    exact nat_add_left_cancel hSum
  · intro hR
    rw [hR] at hSum
    exact nat_add_right_cancel hSum

/-- Refined checkmate-vampire duality: the paired checkmates cancel out, yielding exact `Nat`
    balance between unreachable checkmates and vampire checkmates:
    `cardP F UnreachMateW + cardP F VampMateW = cardP F UnreachMateB + cardP F VampMateB`. -/
theorem unreachable_mate_vampire_duality
    {V : Type} [DecidableEq V]
    (G : SymGameGraph V) (F : FiniteType V)
    [DecidablePred (G.Reach G.s0)]
    (BoardMateW BoardMateB : V → Prop)
    [DecidablePred BoardMateW] [DecidablePred BoardMateB]
    (hTauMate : ∀ v, BoardMateW (G.tau v) ↔ BoardMateB v) :
    cardP F (UnreachMateW G BoardMateW) + cardP F (fun v => BoardMateW v ∧ Vampire G v) =
    cardP F (UnreachMateB G BoardMateB) + cardP F (fun v => BoardMateB v ∧ Vampire G v) := by
  have hBase := (unreachable_mate_balance_iff_reachable_mate_balance G F BoardMateW BoardMateB hTauMate).1
  have hSplitRW := cardP_split F (ReachMateW G BoardMateW) (fun v => G.Reach G.s0 (G.tau v))
  have hSplitRB := cardP_split F (ReachMateB G BoardMateB) (fun v => G.Reach G.s0 (G.tau v))
  have hVampW :
      cardP F (fun v => ReachMateW G BoardMateW v ∧ ¬ G.Reach G.s0 (G.tau v)) =
      cardP F (fun v => BoardMateW v ∧ Vampire G v) :=
    cardP_congr_iff F (fun _ => ⟨fun ⟨⟨hm, hr⟩, hnr⟩ => ⟨hm, ⟨hr, hnr⟩⟩,
                                  fun ⟨hm, ⟨hr, hnr⟩⟩ => ⟨⟨hm, hr⟩, hnr⟩⟩)
  have hVampB :
      cardP F (fun v => ReachMateB G BoardMateB v ∧ ¬ G.Reach G.s0 (G.tau v)) =
      cardP F (fun v => BoardMateB v ∧ Vampire G v) :=
    cardP_congr_iff F (fun _ => ⟨fun ⟨⟨hm, hr⟩, hnr⟩ => ⟨hm, ⟨hr, hnr⟩⟩,
                                  fun ⟨hm, ⟨hr, hnr⟩⟩ => ⟨⟨hm, hr⟩, hnr⟩⟩)
  have hPairedEq :
      cardP F (fun v => ReachMateW G BoardMateW v ∧ G.Reach G.s0 (G.tau v)) =
      cardP F (fun v => ReachMateB G BoardMateB v ∧ G.Reach G.s0 (G.tau v)) := by
    rw [← cardP_involution_dec F G.tau G.tau_invol
      (fun v => ReachMateW G BoardMateW v ∧ G.Reach G.s0 (G.tau v))]
    apply cardP_congr_iff F
    intro v
    constructor
    · rintro ⟨⟨hmW, hRtau⟩, hRtt⟩
      rw [G.tau_invol v] at hRtt
      exact ⟨⟨(hTauMate v).mp hmW, hRtt⟩, hRtau⟩
    · rintro ⟨⟨hmB, hR⟩, hRtau⟩
      refine ⟨⟨(hTauMate v).mpr hmB, hRtau⟩, ?_⟩
      rw [G.tau_invol v]; exact hR
  rw [hSplitRW, hSplitRB, hVampW, hVampB, hPairedEq] at hBase
  let P := cardP F (fun v => ReachMateB G BoardMateB v ∧ G.Reach G.s0 (G.tau v))
  change cardP F (UnreachMateW G BoardMateW) + (P + cardP F (fun v => BoardMateW v ∧ Vampire G v)) =
         cardP F (UnreachMateB G BoardMateB) + (P + cardP F (fun v => BoardMateB v ∧ Vampire G v)) at hBase
  rw [Nat.add_left_comm (cardP F (UnreachMateW G BoardMateW)) P,
      Nat.add_left_comm (cardP F (UnreachMateB G BoardMateB)) P] at hBase
  exact nat_add_left_cancel hBase

/-- Specialization to a `τ`-invariant static `BoardLegal` superset of `G.Reach G.s0` intersected
    with the graph's own checkmate predicates `G.isMateW / G.isMateB`. -/
theorem unreachable_graph_mate_balance_iff_reachable_mate_balance
    {V : Type} [DecidableEq V]
    (G : SymGameGraph V) (F : FiniteType V)
    [DecidablePred (G.Reach G.s0)]
    [DecidablePred G.isMateW] [DecidablePred G.isMateB]
    (BoardLegal : V → Prop) [DecidablePred BoardLegal]
    (hBoard_tau : ∀ v, BoardLegal (G.tau v) ↔ BoardLegal v)
    (hReach_sub : ∀ v, G.Reach G.s0 v → BoardLegal v) :
    (cardP F (fun v => UnreachBoardLegal G BoardLegal v ∧ G.isMateW v) +
       cardP F (fun v => G.isMateW v ∧ G.Reach G.s0 v) =
     cardP F (fun v => UnreachBoardLegal G BoardLegal v ∧ G.isMateB v) +
       cardP F (fun v => G.isMateB v ∧ G.Reach G.s0 v)) ∧
    (cardP F (fun v => UnreachBoardLegal G BoardLegal v ∧ G.isMateW v) =
       cardP F (fun v => UnreachBoardLegal G BoardLegal v ∧ G.isMateB v) ↔
     cardP F (fun v => G.isMateW v ∧ G.Reach G.s0 v) =
       cardP F (fun v => G.isMateB v ∧ G.Reach G.s0 v)) := by
  let BMW : V → Prop := fun v => BoardLegal v ∧ G.isMateW v
  let BMB : V → Prop := fun v => BoardLegal v ∧ G.isMateB v
  have hTauMate : ∀ v, BMW (G.tau v) ↔ BMB v := fun v =>
    ⟨fun ⟨hB, hM⟩ => ⟨(hBoard_tau v).mp hB, (G.tau_mateW v).mp hM⟩,
     fun ⟨hB, hM⟩ => ⟨(hBoard_tau v).mpr hB, (G.tau_mateW v).mpr hM⟩⟩
  have hMain := unreachable_mate_balance_iff_reachable_mate_balance G F BMW BMB hTauMate
  have hUW : cardP F (UnreachMateW G BMW) =
      cardP F (fun v => UnreachBoardLegal G BoardLegal v ∧ G.isMateW v) :=
    cardP_congr_iff F (fun _ => ⟨fun ⟨⟨hB, hM⟩, hNR⟩ => ⟨⟨hB, hNR⟩, hM⟩,
                                  fun ⟨⟨hB, hNR⟩, hM⟩ => ⟨⟨hB, hM⟩, hNR⟩⟩)
  have hUB : cardP F (UnreachMateB G BMB) =
      cardP F (fun v => UnreachBoardLegal G BoardLegal v ∧ G.isMateB v) :=
    cardP_congr_iff F (fun _ => ⟨fun ⟨⟨hB, hM⟩, hNR⟩ => ⟨⟨hB, hNR⟩, hM⟩,
                                  fun ⟨⟨hB, hNR⟩, hM⟩ => ⟨⟨hB, hM⟩, hNR⟩⟩)
  have hRW : cardP F (ReachMateW G BMW) =
      cardP F (fun v => G.isMateW v ∧ G.Reach G.s0 v) :=
    cardP_congr_iff F (fun v => ⟨fun ⟨⟨_, hM⟩, hR⟩ => ⟨hM, hR⟩,
                                  fun ⟨hM, hR⟩ => ⟨⟨hReach_sub v hR, hM⟩, hR⟩⟩)
  have hRB : cardP F (ReachMateB G BMB) =
      cardP F (fun v => G.isMateB v ∧ G.Reach G.s0 v) :=
    cardP_congr_iff F (fun v => ⟨fun ⟨⟨_, hM⟩, hR⟩ => ⟨hM, hR⟩,
                                  fun ⟨hM, hR⟩ => ⟨⟨hReach_sub v hR, hM⟩, hR⟩⟩)
  rw [hUW, hUB, hRW, hRB] at hMain
  exact hMain

private theorem color_flip_eq_white_iff (c : Color) : c.flip = Color.white ↔ c = Color.black := by
  cases c with
  | white => exact ⟨(fun h => by cases h), (fun h => by cases h)⟩
  | black => exact ⟨(fun _ => rfl), (fun _ => rfl)⟩

/-- **Conor's Unreachable-Position Turn-Asymmetry Duality Theorem
    (`unreachable_turn_asymmetry_eq_vampire_turn_asymmetry`):**
    For ANY `τ`-invariant static board-legal set `BoardLegal` containing `G.Reach G.s0` and
    side-to-move function `turn` flipped by `G.tau`:
      `cardP F UnreachWTM + cardP F VampireWTM = cardP F UnreachBTM + cardP F VampireBTM`
    (exact `Nat` form of `|B_unreach^{WTM}| - |B_unreach^{BTM}| = -(|U^{WTM}| - |U^{BTM}|)`
    with zero `Int` subtraction). -/
theorem unreachable_turn_asymmetry_eq_vampire_turn_asymmetry
    {V : Type} [DecidableEq V]
    (G : SymGameGraph V) (F : FiniteType V)
    [DecidablePred (G.Reach G.s0)]
    (turn : V → Color) (hturn_tau : ∀ v, turn (G.tau v) = (turn v).flip)
    (BoardLegal : V → Prop) [DecidablePred BoardLegal]
    (hBoard_tau : ∀ v, BoardLegal (G.tau v) ↔ BoardLegal v)
    (hReach_sub : ∀ v, G.Reach G.s0 v → BoardLegal v) :
    cardP F (fun v => UnreachBoardLegal G BoardLegal v ∧ turn v = Color.white) +
      cardP F (fun v => Vampire G v ∧ turn v = Color.white) =
    cardP F (fun v => UnreachBoardLegal G BoardLegal v ∧ turn v = Color.black) +
      cardP F (fun v => Vampire G v ∧ turn v = Color.black) := by
  let BW : V → Prop := fun v => BoardLegal v ∧ turn v = Color.white
  let BB : V → Prop := fun v => BoardLegal v ∧ turn v = Color.black
  have hTauBW : ∀ v, BW (G.tau v) ↔ BB v := by
    intro v
    dsimp only [BW, BB]
    rw [hturn_tau v]
    exact ⟨fun ⟨hB, ht⟩ => ⟨(hBoard_tau v).mp hB, (color_flip_eq_white_iff (turn v)).mp ht⟩,
           fun ⟨hB, ht⟩ => ⟨(hBoard_tau v).mpr hB, (color_flip_eq_white_iff (turn v)).mpr ht⟩⟩
  have hDual := unreachable_mate_vampire_duality G F BW BB hTauBW
  have hUW : cardP F (UnreachMateW G BW) =
      cardP F (fun v => UnreachBoardLegal G BoardLegal v ∧ turn v = Color.white) :=
    cardP_congr_iff F (fun _ => ⟨fun ⟨⟨hB, ht⟩, hNR⟩ => ⟨⟨hB, hNR⟩, ht⟩,
                                  fun ⟨⟨hB, hNR⟩, ht⟩ => ⟨⟨hB, ht⟩, hNR⟩⟩)
  have hUB : cardP F (UnreachMateB G BB) =
      cardP F (fun v => UnreachBoardLegal G BoardLegal v ∧ turn v = Color.black) :=
    cardP_congr_iff F (fun _ => ⟨fun ⟨⟨hB, ht⟩, hNR⟩ => ⟨⟨hB, hNR⟩, ht⟩,
                                  fun ⟨⟨hB, hNR⟩, ht⟩ => ⟨⟨hB, ht⟩, hNR⟩⟩)
  have hVW : cardP F (fun v => BW v ∧ Vampire G v) =
      cardP F (fun v => Vampire G v ∧ turn v = Color.white) :=
    cardP_congr_iff F (fun v => ⟨fun ⟨⟨_, ht⟩, hV⟩ => ⟨hV, ht⟩,
                                  fun ⟨hV, ht⟩ => ⟨⟨hReach_sub v hV.1, ht⟩, hV⟩⟩)
  have hVB : cardP F (fun v => BB v ∧ Vampire G v) =
      cardP F (fun v => Vampire G v ∧ turn v = Color.black) :=
    cardP_congr_iff F (fun v => ⟨fun ⟨⟨_, ht⟩, hV⟩ => ⟨hV, ht⟩,
                                  fun ⟨hV, ht⟩ => ⟨⟨hReach_sub v hV.1, ht⟩, hV⟩⟩)
  rw [hUW, hUB, hVW, hVB] at hDual
  exact hDual

/-- Stratified turn-asymmetry duality across ANY `τ`-invariant layer `layer : V → L`. -/
theorem unreachable_turn_asymmetry_layer
    {V L : Type} [DecidableEq V] [DecidableEq L]
    (G : SymGameGraph V) (F : FiniteType V)
    [DecidablePred (G.Reach G.s0)]
    (turn : V → Color) (hturn_tau : ∀ v, turn (G.tau v) = (turn v).flip)
    (BoardLegal : V → Prop) [DecidablePred BoardLegal]
    (hBoard_tau : ∀ v, BoardLegal (G.tau v) ↔ BoardLegal v)
    (hReach_sub : ∀ v, G.Reach G.s0 v → BoardLegal v)
    (layer : V → L) (hlayer_tau : ∀ v, layer (G.tau v) = layer v) (ℓ : L) :
    cardP F (fun v => UnreachBoardLegal G BoardLegal v ∧ layer v = ℓ ∧ turn v = Color.white) +
      cardP F (fun v => Vampire G v ∧ layer v = ℓ ∧ turn v = Color.white) =
    cardP F (fun v => UnreachBoardLegal G BoardLegal v ∧ layer v = ℓ ∧ turn v = Color.black) +
      cardP F (fun v => Vampire G v ∧ layer v = ℓ ∧ turn v = Color.black) := by
  let BW : V → Prop := fun v => (BoardLegal v ∧ layer v = ℓ) ∧ turn v = Color.white
  let BB : V → Prop := fun v => (BoardLegal v ∧ layer v = ℓ) ∧ turn v = Color.black
  have hTauBW : ∀ v, BW (G.tau v) ↔ BB v := by
    intro v
    dsimp only [BW, BB]
    rw [hlayer_tau v, hturn_tau v]
    exact ⟨fun ⟨⟨hB, hL⟩, ht⟩ => ⟨⟨(hBoard_tau v).mp hB, hL⟩, (color_flip_eq_white_iff (turn v)).mp ht⟩,
           fun ⟨⟨hB, hL⟩, ht⟩ => ⟨⟨(hBoard_tau v).mpr hB, hL⟩, (color_flip_eq_white_iff (turn v)).mpr ht⟩⟩
  have hDual := unreachable_mate_vampire_duality G F BW BB hTauBW
  have hUW : cardP F (UnreachMateW G BW) =
      cardP F (fun v => UnreachBoardLegal G BoardLegal v ∧ layer v = ℓ ∧ turn v = Color.white) :=
    cardP_congr_iff F (fun _ => ⟨fun ⟨⟨⟨hB, hL⟩, ht⟩, hNR⟩ => ⟨⟨hB, hNR⟩, hL, ht⟩,
                                  fun ⟨⟨hB, hNR⟩, hL, ht⟩ => ⟨⟨⟨hB, hL⟩, ht⟩, hNR⟩⟩)
  have hUB : cardP F (UnreachMateB G BB) =
      cardP F (fun v => UnreachBoardLegal G BoardLegal v ∧ layer v = ℓ ∧ turn v = Color.black) :=
    cardP_congr_iff F (fun _ => ⟨fun ⟨⟨⟨hB, hL⟩, ht⟩, hNR⟩ => ⟨⟨hB, hNR⟩, hL, ht⟩,
                                  fun ⟨⟨hB, hNR⟩, hL, ht⟩ => ⟨⟨⟨hB, hL⟩, ht⟩, hNR⟩⟩)
  have hVW : cardP F (fun v => BW v ∧ Vampire G v) =
      cardP F (fun v => Vampire G v ∧ layer v = ℓ ∧ turn v = Color.white) :=
    cardP_congr_iff F (fun v => ⟨fun ⟨⟨⟨_, hL⟩, ht⟩, hV⟩ => ⟨hV, hL, ht⟩,
                                  fun ⟨hV, hL, ht⟩ => ⟨⟨⟨hReach_sub v hV.1, hL⟩, ht⟩, hV⟩⟩)
  have hVB : cardP F (fun v => BB v ∧ Vampire G v) =
      cardP F (fun v => Vampire G v ∧ layer v = ℓ ∧ turn v = Color.black) :=
    cardP_congr_iff F (fun v => ⟨fun ⟨⟨⟨_, hL⟩, ht⟩, hV⟩ => ⟨hV, hL, ht⟩,
                                  fun ⟨hV, hL, ht⟩ => ⟨⟨⟨hReach_sub v hV.1, hL⟩, ht⟩, hV⟩⟩)
  rw [hUW, hUB, hVW, hVB] at hDual
  exact hDual

/-- Exact parity corollary of static board-legal symmetry:
    for ANY `τ`-invariant `BoardLegal ⊇ G.Reach G.s0` with fixed-point-free `G.tau`,
    the unreachable board-legal count has the EXACT same parity as both the reachable count
    and the vampire count! -/
theorem unreachable_boardLegal_parity_eq_vampires_parity
    {V : Type} [DecidableEq V]
    (G : SymGameGraph V) (F : FiniteType V)
    [DecidablePred (G.Reach G.s0)]
    (h_fpf : ∀ v, G.tau v ≠ v)
    (BoardLegal : V → Prop) [DecidablePred BoardLegal]
    (hBoard_tau : ∀ v, BoardLegal (G.tau v) ↔ BoardLegal v)
    (hReach_sub : ∀ v, G.Reach G.s0 v → BoardLegal v) :
    cardP F (UnreachBoardLegal G BoardLegal) % 2 = cardP F (G.Reach G.s0) % 2 ∧
    cardP F (UnreachBoardLegal G BoardLegal) % 2 = cardP F (Vampire G) % 2 := by
  have ⟨k, hk⟩ := cardP_even_of_involution_no_fix F BoardLegal G.tau G.tau_invol
    (fun v hB => (hBoard_tau v).mpr hB) (fun v _ => h_fpf v)
  have hSplit := cardP_split F BoardLegal (G.Reach G.s0)
  have hReachEq : cardP F (fun v => BoardLegal v ∧ G.Reach G.s0 v) = cardP F (G.Reach G.s0) :=
    cardP_congr_iff F (fun v => ⟨fun p => p.2, fun hr => ⟨hReach_sub v hr, hr⟩⟩)
  rw [hReachEq] at hSplit
  have hSum : cardP F (G.Reach G.s0) + cardP F (UnreachBoardLegal G BoardLegal) = 2 * k := by
    change cardP F (G.Reach G.s0) + cardP F (fun x => BoardLegal x ∧ ¬ G.Reach G.s0 x) = 2 * k
    rw [← hSplit, hk]
  have hModEq : cardP F (UnreachBoardLegal G BoardLegal) % 2 = cardP F (G.Reach G.s0) % 2 := by
    have hModSum : (cardP F (G.Reach G.s0) + cardP F (UnreachBoardLegal G BoardLegal)) % 2 = 0 := by
      rw [hSum]
      exact Nat.mul_mod_right 2 k
    rw [Nat.add_mod] at hModSum
    have hrLt : cardP F (G.Reach G.s0) % 2 < 2 := Nat.mod_lt _ (by decide)
    have huLt : cardP F (UnreachBoardLegal G BoardLegal) % 2 < 2 := Nat.mod_lt _ (by decide)
    match hrm : cardP F (G.Reach G.s0) % 2, hum : cardP F (UnreachBoardLegal G BoardLegal) % 2 with
    | 0, 0 => rfl
    | 0, 1 => rw [hrm, hum] at hModSum; cases hModSum
    | 1, 0 => rw [hrm, hum] at hModSum; cases hModSum
    | 1, 1 => rfl
    | _ + 2, _ => rw [hrm] at hrLt; exact nomatch (Nat.not_lt_zero _ (Nat.lt_of_succ_lt_succ (Nat.lt_of_succ_lt_succ hrLt)))
    | _, _ + 2 => rw [hum] at huLt; exact nomatch (Nat.not_lt_zero _ (Nat.lt_of_succ_lt_succ (Nat.lt_of_succ_lt_succ huLt)))
  exact ⟨hModEq, hModEq.trans (card_reachable_mod2_eq_vampires_mod2 G F h_fpf)⟩

/-- **Board-Only Fixed-Point Parity Theorem (`board_only_fixed_point_parity`):**
    For ANY involution `tau` (possibly WITH fixed points, such as vertical color-flip on
    board-only placements `V_board` where side-to-move is forgotten!):
    `cardP F R % 2 = (cardP F U + cardP F Fix_tau) % 2`,
    where `U := fun x => R x ∧ ¬ R (tau x)` and `Fix_tau := fun x => R x ∧ tau x = x`. -/
theorem board_only_fixed_point_parity
    {α : Type} [DecidableEq α]
    (F : FiniteType α) (tau : α → α) (h_invol : ∀ x, tau (tau x) = x)
    (R : α → Prop) [DecidablePred R] :
    cardP F R % 2 =
      (cardP F (fun x => R x ∧ ¬ R (tau x)) +
       cardP F (fun x => R x ∧ tau x = x)) % 2 := by
  have ⟨k, hk⟩ := involution_three_way_decomp F tau h_invol R
  rw [hk, two_mul_add_mod_two]

/-- `SymGameGraph` specialization of `board_only_fixed_point_parity` (NO `h_fpf` required!). -/
theorem graph_fixed_point_parity
    {V : Type} [DecidableEq V]
    (G : SymGameGraph V) (F : FiniteType V)
    [DecidablePred (G.Reach G.s0)] :
    cardP F (G.Reach G.s0) % 2 =
      (cardP F (Vampire G) +
       cardP F (fun v => G.Reach G.s0 v ∧ G.tau v = v)) % 2 :=
  board_only_fixed_point_parity F G.tau G.tau_invol (G.Reach G.s0)

/-!
### Part 4: Non-Vacuity & Separation Witnesses
-/

section Witnesses

/-! #### Witness 1: Class-S Zero-Vampire Witness (`|Vampire| = 0`, `|Reach| = 4`, even) -/

inductive W1Node where
  | s0W | s0B | mW | mB
  deriving DecidableEq, Repr

private def w1Tau : W1Node → W1Node
  | .s0W => .s0B | .s0B => .s0W
  | .mW  => .mB  | .mB  => .mW

private def w1Turn : W1Node → Color
  | .s0W => .white | .s0B => .black
  | .mW  => .black | .mB  => .white

private def w1Edge (u v : W1Node) : Prop :=
  match u with
  | .s0W => match v with | .s0B => True | .mW => True | .s0W => False | .mB => False
  | .s0B => match v with | .s0W => True | .mB => True | .s0B => False | .mW => False
  | .mW  => False
  | .mB  => False

def witness1Graph : SymGameGraph W1Node where
  Edge := w1Edge
  s0 := .s0W
  tau := w1Tau
  tau_invol := fun v => by cases v <;> rfl
  tau_edge := fun {u v} h => by cases u <;> cases v <;> exact h
  isMateW := fun v => v = .mW
  isMateB := fun v => v = .mB
  mate_disjoint := fun v ⟨hW, hB⟩ => by rw [hW] at hB; cases hB
  tau_mateW := fun v => by
    cases v with
    | mB => exact ⟨(fun _ => rfl), (fun _ => rfl)⟩
    | s0W | s0B | mW => exact ⟨(fun h => by cases h), (fun h => by cases h)⟩

def w1Finite : FiniteType W1Node where
  elems := [.s0W, .s0B, .mW, .mB]
  nodup := by decide
  complete := fun v => by cases v <;> exact mem_of_memBool_eq_true rfl

private theorem w1Reach_all (v : W1Node) : witness1Graph.Reach .s0W v := by
  cases v with
  | s0W => exact witness1Graph.reach_refl .s0W
  | s0B => exact witness1Graph.reach_step (u := W1Node.s0W) (v := W1Node.s0B) trivial
  | mW  => exact witness1Graph.reach_step (u := W1Node.s0W) (v := W1Node.mW) trivial
  | mB  => exact ⟨SymGameGraph.Walk.cons (u := W1Node.s0W) (v := W1Node.s0B) trivial
                    (SymGameGraph.Walk.cons (u := W1Node.s0B) (v := W1Node.mB) trivial
                      (SymGameGraph.Walk.nil W1Node.mB))⟩

private instance w1ReachDec : DecidablePred (witness1Graph.Reach witness1Graph.s0) :=
  fun v => isTrue (w1Reach_all v)

/-- **Witness 1 (`witness1_zero_vampires_even_reach`):**
    Concrete Class-S `SymGameGraph` where `s0 ~> τ(s0)`, `|Vampire| = 0`, `|Reach| = 4` (even),
    instantiating `card_reachable_even_of_no_vampires` and `card_reachable_mod2_eq_vampires_mod2`. -/
theorem witness1_zero_vampires_even_reach :
    witness1Graph.Reach witness1Graph.s0 (witness1Graph.tau witness1Graph.s0) ∧
    cardP w1Finite (Vampire witness1Graph) = 0 ∧
    cardP w1Finite (witness1Graph.Reach witness1Graph.s0) = 4 ∧
    cardP w1Finite (witness1Graph.Reach witness1Graph.s0) % 2 = 0 := by
  have hTauReach : witness1Graph.Reach witness1Graph.s0 (witness1Graph.tau witness1Graph.s0) :=
    w1Reach_all .s0B
  have hFpf : ∀ v, witness1Graph.tau v ≠ v :=
    tau_fpf_of_turn_flip witness1Graph w1Turn (fun v => by cases v <;> rfl)
  have hEven := card_reachable_even_of_no_vampires witness1Graph w1Finite hFpf hTauReach
  have hVamp0 : cardP w1Finite (Vampire witness1Graph) = 0 :=
    cardP_eq_zero_of_forall_not w1Finite (Vampire witness1Graph)
      (no_vampires_of_reach_tau_s0 witness1Graph hTauReach)
  have hReach4 : cardP w1Finite (witness1Graph.Reach witness1Graph.s0) = 4 := rfl
  exact ⟨hTauReach, hVamp0, hReach4, hEven⟩

/-! #### Witness 2: Odd-Reachable Single-Vampire Witness (`|Vampire| = 1`, `|Reach| = 3`, odd) -/

inductive W2Node where
  | s0W | s0B | pW | pB
  deriving DecidableEq, Repr

private def w2Tau : W2Node → W2Node
  | .s0W => .s0B | .s0B => .s0W
  | .pW  => .pB  | .pB  => .pW

private def w2Turn : W2Node → Color
  | .s0W => .white | .s0B => .black
  | .pW  => .white | .pB  => .black

private def w2Edge (u v : W2Node) : Prop :=
  match u with
  | .s0W => match v with | .pW => True | .s0W => False | .s0B => False | .pB => False
  | .s0B => match v with | .pB => True | .s0W => False | .s0B => False | .pW => False
  | .pW  => match v with | .pB => True | .s0W => False | .s0B => False | .pW => False
  | .pB  => match v with | .pW => True | .s0W => False | .s0B => False | .pB => False

def witness2Graph : SymGameGraph W2Node where
  Edge := w2Edge
  s0 := .s0W
  tau := w2Tau
  tau_invol := fun v => by cases v <;> rfl
  tau_edge := fun {u v} h => by cases u <;> cases v <;> exact h
  isMateW := fun _ => False
  isMateB := fun _ => False
  mate_disjoint := fun _ ⟨h, _⟩ => h
  tau_mateW := fun _ => Iff.rfl

def w2Finite : FiniteType W2Node where
  elems := [.s0W, .s0B, .pW, .pB]
  nodup := by decide
  complete := fun v => by cases v <;> exact mem_of_memBool_eq_true rfl

private theorem w2Reach_iff (v : W2Node) : witness2Graph.Reach .s0W v ↔ v ≠ .s0B := by
  constructor
  · rintro ⟨w⟩ hEq
    subst hEq
    have hAux : ∀ {a b : W2Node}, witness2Graph.Walk a b → a ≠ .s0B → b ≠ .s0B := by
      intro a b w'
      induction w' with
      | nil _ => intro h; exact h
      | @cons u v _ h _ ih =>
        intro _
        apply ih
        change w2Edge u v at h
        cases u <;> cases v <;> first | exact False.elim h | decide
    exact hAux w (by decide) rfl
  · intro hne
    cases v with
    | s0W => exact witness2Graph.reach_refl .s0W
    | s0B => exact absurd rfl hne
    | pW  => exact witness2Graph.reach_step (u := W2Node.s0W) (v := W2Node.pW) trivial
    | pB  => exact ⟨SymGameGraph.Walk.cons (u := W2Node.s0W) (v := W2Node.pW) trivial
                      (SymGameGraph.Walk.cons (u := W2Node.pW) (v := W2Node.pB) trivial
                        (SymGameGraph.Walk.nil W2Node.pB))⟩

private instance w2ReachDec : DecidablePred (witness2Graph.Reach witness2Graph.s0) :=
  fun v =>
    if h : v ≠ .s0B then isTrue ((w2Reach_iff v).mpr h)
    else isFalse (fun hr => h ((w2Reach_iff v).mp hr))

/-- **Witness 2 (`witness2_one_vampire_odd_reach`):**
    Concrete 4-vertex `SymGameGraph` with `|Vampire| = 1`, `|Reach| = 3` (odd!),
    proving `|Reach| % 2 = 1` is non-vacuously realized and instantiating both
    `card_reachable_mod2_eq_vampires_mod2` and `unreachable_turn_asymmetry_eq_vampire_turn_asymmetry`. -/
theorem witness2_one_vampire_odd_reach :
    cardP w2Finite (Vampire witness2Graph) = 1 ∧
    cardP w2Finite (witness2Graph.Reach witness2Graph.s0) = 3 ∧
    cardP w2Finite (witness2Graph.Reach witness2Graph.s0) % 2 = 1 ∧
    cardP w2Finite (witness2Graph.Reach witness2Graph.s0) % 2 =
      cardP w2Finite (Vampire witness2Graph) % 2 ∧
    (cardP w2Finite (fun v => UnreachBoardLegal witness2Graph (fun _ => True) v ∧ w2Turn v = Color.white) +
       cardP w2Finite (fun v => Vampire witness2Graph v ∧ w2Turn v = Color.white) =
     cardP w2Finite (fun v => UnreachBoardLegal witness2Graph (fun _ => True) v ∧ w2Turn v = Color.black) +
       cardP w2Finite (fun v => Vampire witness2Graph v ∧ w2Turn v = Color.black)) := by
  have hFpf : ∀ v, witness2Graph.tau v ≠ v :=
    tau_fpf_of_turn_flip witness2Graph w2Turn (fun v => by cases v <;> rfl)
  have hMod := card_reachable_mod2_eq_vampires_mod2 witness2Graph w2Finite hFpf
  have hDual := unreachable_turn_asymmetry_eq_vampire_turn_asymmetry
    witness2Graph w2Finite w2Turn (fun v => by cases v <;> rfl)
    (fun _ => True) (fun _ => Iff.rfl) (fun _ _ => trivial)
  exact ⟨rfl, rfl, rfl, hMod, hDual⟩

/-! #### Witness 3: Exact `Rights` Castling-Hypercube Cancellation (`16` toggleable + `1` survivor = `17`, `1 mod 2`) -/

inductive W3Base where
  | survivorW | survivorB | cubeW | cubeB
  deriving DecidableEq, Repr

private def w3BaseFlip : W3Base → W3Base
  | .survivorW => .survivorB | .survivorB => .survivorW
  | .cubeW     => .cubeB     | .cubeB     => .cubeW

private def w3BaseTurn : W3Base → Color
  | .survivorW => .white | .survivorB => .black
  | .cubeW     => .white | .cubeB     => .black

abbrev W3Node := W3Base × Rights

private def w3Tau (x : W3Node) : W3Node :=
  (w3BaseFlip x.1, x.2.mirror)

private def w3Edge (u v : W3Node) : Prop :=
  match u.1 with
  | .survivorW =>
    match v.1 with
    | .cubeW => u.2 = Rights.all
    | .survivorW | .survivorB | .cubeB => False
  | .survivorB =>
    match v.1 with
    | .cubeB => u.2 = Rights.all
    | .survivorW | .survivorB | .cubeW => False
  | .cubeW => False
  | .cubeB => False

def witness3Graph : SymGameGraph W3Node where
  Edge := w3Edge
  s0 := (.survivorW, Rights.all)
  tau := w3Tau
  tau_invol := fun ⟨b, r⟩ => by
    unfold w3Tau
    have hb : w3BaseFlip (w3BaseFlip b) = b := by cases b <;> rfl
    have hr : r.mirror.mirror = r := Rights.mirror_mirror r
    exact Prod.ext hb hr
  tau_edge := fun {u v} h => by
    rcases u with ⟨bu, ru⟩
    rcases v with ⟨bv, rv⟩
    cases bu <;> cases bv <;> first
      | exact False.elim h
      | (change ru = Rights.all at h; subst h; rfl)
  isMateW := fun _ => False
  isMateB := fun _ => False
  mate_disjoint := fun _ ⟨h, _⟩ => h
  tau_mateW := fun _ => Iff.rfl

def w3BaseFinite : FiniteType W3Base where
  elems := [.survivorW, .survivorB, .cubeW, .cubeB]
  nodup := by decide
  complete := fun b => by cases b <;> exact mem_of_memBool_eq_true rfl

def rightsFinite : FiniteType Rights where
  elems := allRights
  nodup := by decide
  complete := mem_allRights

private def w3Elems : List W3Node :=
  allRights.map (fun r => (W3Base.survivorW, r)) ++
  allRights.map (fun r => (W3Base.survivorB, r)) ++
  allRights.map (fun r => (W3Base.cubeW, r)) ++
  allRights.map (fun r => (W3Base.cubeB, r))

def w3Finite : FiniteType W3Node where
  elems := w3Elems
  nodup := by decide
  complete := fun ⟨b, r⟩ => by
    cases b <;> cases r with
    | mk wk wq bk bq =>
      cases wk <;> cases wq <;> cases bk <;> cases bq <;> exact mem_of_memBool_eq_true rfl

private def w3ReachBool (x : W3Node) : Bool :=
  match x.1 with
  | .survivorW =>
    match x.2 with
    | ⟨true, true, true, true⟩ => true
    | ⟨false, _, _, _⟩ => false
    | ⟨true, false, _, _⟩ => false
    | ⟨true, true, false, _⟩ => false
    | ⟨true, true, true, false⟩ => false
  | .cubeW => true
  | .survivorB => false
  | .cubeB => false

private theorem w3Reach_iff (x : W3Node) :
    witness3Graph.Reach witness3Graph.s0 x ↔ w3ReachBool x = true := by
  constructor
  · rintro ⟨w⟩
    have hWalkToCubeOrStart : ∀ {a b : W3Node}, witness3Graph.Walk a b →
        a = (.survivorW, Rights.all) → w3ReachBool b = true := by
      intro a b w' ha
      cases w' with
      | nil _ => subst ha; rfl
      | @cons u v _ he rest =>
        subst ha
        rcases v with ⟨bv, rv⟩
        cases bv with
        | survivorW | survivorB | cubeB => exact False.elim he
        | cubeW =>
          cases rest with
          | nil _ => rfl
          | @cons _ v2 _ he2 _ =>
            rcases v2 with ⟨bv2, _⟩
            cases bv2 <;> exact False.elim he2
    exact hWalkToCubeOrStart w rfl
  · intro hb
    rcases x with ⟨b, r⟩
    cases b with
    | cubeW =>
      exact witness3Graph.reach_step (u := (.survivorW, Rights.all)) (v := (.cubeW, r)) rfl
    | survivorW =>
      cases r with
      | mk wk wq bk bq =>
        cases wk <;> cases wq <;> cases bk <;> cases bq <;> first
          | exact witness3Graph.reach_refl (.survivorW, Rights.all)
          | cases hb
    | survivorB => cases hb
    | cubeB => cases hb

private instance w3ReachDec : DecidablePred (witness3Graph.Reach witness3Graph.s0) :=
  fun x =>
    if h : w3ReachBool x = true then isTrue ((w3Reach_iff x).mpr h)
    else isFalse (fun hr => h ((w3Reach_iff x).mp hr))

/-- **Witness 3 (`witness3_castling_hypercube_cancellation`):**
    Concrete 64-vertex `SymGameGraph` on `W3Base × Rights` realizing `V10`'s castling-hypercube
    involution with exact counts:
      - `17` reachable positions = `17` vampires (`|Reach| = |Vampire| = 17`),
      - `16` freely toggleable castling-hypercube vampires (`S_free`, cancelling to `0 mod 2`),
      - `1` non-toggleable survivor (`Vampire \ S_free = {(survivorW, Rights.all)}`, giving `1 mod 2`),
      - instantiating `castling_hypercube_mod2_cancellation`, `castling_hypercube_auto_cancellation`,
        `cardP_mod2_eq_fixedPoints_mod2`, `cardP_vampire_mod2_disjoint_union`, and
        `card_reachable_mod2_eq_vampires_mod2`! -/
theorem witness3_castling_hypercube_cancellation :
    let S_free : W3Node → Prop := fun x => x.1 = W3Base.cubeW
    let R_part : Fin 2 → W3Node → Prop := fun i x =>
      if i.val = 0 then S_free x else (Vampire witness3Graph x ∧ ¬ S_free x)
    cardP w3Finite (witness3Graph.Reach witness3Graph.s0) = 17 ∧
    cardP w3Finite (Vampire witness3Graph) = 17 ∧
    cardP w3Finite S_free = 16 ∧
    cardP w3Finite (fun x => Vampire witness3Graph x ∧ ¬ S_free x) = 1 ∧
    cardP w3Finite (Vampire witness3Graph) % 2 =
      cardP w3Finite (fun x => Vampire witness3Graph x ∧ ¬ S_free x) % 2 ∧
    cardP w3Finite (Vampire witness3Graph) % 2 =
      cardP w3Finite (fun x => Vampire witness3Graph x ∧ ¬ HasFreeCastleBit (Vampire witness3Graph) x.1) % 2 ∧
    cardP w3Finite (witness3Graph.Reach witness3Graph.s0) % 2 =
      finSum 2 (fun i => cardP w3Finite (R_part i)) % 2 ∧
    cardP w3Finite (witness3Graph.Reach witness3Graph.s0) % 2 = 1 := by
  intro S_free R_part
  have hFpf : ∀ x, witness3Graph.tau x ≠ x :=
    tau_fpf_of_turn_flip witness3Graph (fun x => w3BaseTurn x.1) (fun ⟨b, _⟩ => by cases b <;> rfl)
  have hSub : ∀ x, S_free x → Vampire witness3Graph x := by
    intro ⟨b, r⟩ hb
    dsimp only [S_free] at hb
    subst hb
    refine ⟨(w3Reach_iff (.cubeW, r)).mpr rfl, fun htau => ?_⟩
    have h1 := (w3Reach_iff (witness3Graph.tau (.cubeW, r))).mp htau
    cases h1
  have hToggle : ∀ b r, S_free (b, r) → S_free (b, toggleCastleBit CastleBit.wk r) :=
    fun _ _ h => h
  have hCancel := castling_hypercube_mod2_cancellation w3Finite (Vampire witness3Graph) S_free
    (fun _ => CastleBit.wk) hSub hToggle
  have hAuto := castling_hypercube_auto_cancellation w3Finite (Vampire witness3Graph)
  have hDisj : ∀ (i j : Fin 2), i ≠ j → ∀ x, ¬ (R_part i x ∧ R_part j x) := by
    intro ⟨i, hi⟩ ⟨j, hj⟩ hij x ⟨h1, h2⟩
    match i, j, hi, hj with
    | 0, 0, _, _ => exact hij rfl
    | 1, 1, _, _ => exact hij rfl
    | 0, 1, _, _ => exact h2.2 h1
    | 1, 0, _, _ => exact h1.2 h2
  have hCover : ∀ x, Vampire witness3Graph x ↔ ∃ i : Fin 2, R_part i x := by
    intro x
    constructor
    · intro hv
      by_cases hf : S_free x
      · exact ⟨⟨0, by decide⟩, hf⟩
      · exact ⟨⟨1, by decide⟩, ⟨hv, hf⟩⟩
    · rintro ⟨⟨i, hi⟩, hri⟩
      match i, hi with
      | 0, _ => exact hSub x hri
      | 1, _ => exact hri.1
  have hPart := card_reachable_mod2_eq_vampire_disjoint_union witness3Graph w3Finite hFpf R_part hDisj hCover
  exact ⟨rfl, rfl, rfl, rfl, hCancel, hAuto, hPart, rfl⟩

/-- Direct confirmation that `w3Finite` yields the exact same cardinalities as
    `Checkmate.Chess.finiteTypeProd` paired with `Checkmate.Chess.finiteTypeRights`. -/
theorem witness3_matches_chess_finiteTypeRights :
    cardP (Checkmate.Chess.finiteTypeProd w3BaseFinite Checkmate.Chess.finiteTypeRights)
      (Vampire witness3Graph) = 17 :=
  (cardP_finiteType_independent
    (Checkmate.Chess.finiteTypeProd w3BaseFinite Checkmate.Chess.finiteTypeRights)
    w3Finite (Vampire witness3Graph)).trans rfl

/-! #### Witness 4: Asymmetric Unreachable Checkmate Duality (Chess960 `#746` Analog) -/

inductive W4Node where
  | s0W | s0B | mW | mB
  deriving DecidableEq, Repr

private def w4Tau : W4Node → W4Node
  | .s0W => .s0B | .s0B => .s0W
  | .mW  => .mB  | .mB  => .mW

private def w4Turn : W4Node → Color
  | .s0W => .white | .s0B => .black
  | .mW  => .black | .mB  => .white

private def w4Edge (u v : W4Node) : Prop :=
  match u with
  | .s0W => match v with | .mW => True | .s0W => False | .s0B => False | .mB => False
  | .s0B => match v with | .mB => True | .s0W => False | .s0B => False | .mW => False
  | .mW  => False
  | .mB  => False

def witness4Graph : SymGameGraph W4Node where
  Edge := w4Edge
  s0 := .s0W
  tau := w4Tau
  tau_invol := fun v => by cases v <;> rfl
  tau_edge := fun {u v} h => by cases u <;> cases v <;> exact h
  isMateW := fun v => v = .mW
  isMateB := fun v => v = .mB
  mate_disjoint := fun v ⟨hW, hB⟩ => by rw [hW] at hB; cases hB
  tau_mateW := fun v => by
    cases v with
    | mB => exact ⟨(fun _ => rfl), (fun _ => rfl)⟩
    | s0W | s0B | mW => exact ⟨(fun h => by cases h), (fun h => by cases h)⟩

def w4Finite : FiniteType W4Node where
  elems := [.s0W, .s0B, .mW, .mB]
  nodup := by decide
  complete := fun v => by cases v <;> exact mem_of_memBool_eq_true rfl

private theorem w4Reach_iff (v : W4Node) :
    witness4Graph.Reach .s0W v ↔ (v = .s0W ∨ v = .mW) := by
  constructor
  · rintro ⟨w⟩
    cases w with
    | nil _ => exact Or.inl rfl
    | @cons _ u _ he rest =>
      change w4Edge .s0W u at he
      cases u with
      | mW =>
        cases rest with
        | nil _ => exact Or.inr rfl
        | @cons _ u2 _ he2 _ =>
          change w4Edge .mW u2 at he2
          cases u2 <;> exact False.elim he2
      | s0W | s0B | mB => exact False.elim he
  · intro h
    cases h with
    | inl h0 => subst h0; exact witness4Graph.reach_refl .s0W
    | inr hm => subst hm; exact witness4Graph.reach_step (u := .s0W) (v := .mW) trivial

private instance w4ReachDec : DecidablePred (witness4Graph.Reach witness4Graph.s0) :=
  fun v =>
    if h : v = .s0W ∨ v = .mW then isTrue ((w4Reach_iff v).mpr h)
    else isFalse (fun hr => h ((w4Reach_iff v).mp hr))

/-- **Witness 4 (`witness4_asymmetric_unreachable_mate_duality`):**
    Chess960 `#746` analog where `ReachMateW = 1, ReachMateB = 0` forces
    `UnreachMateW = 0, UnreachMateB = 1` via `unreachable_mate_balance_iff_reachable_mate_balance`,
    and simultaneously verifies `unreachable_mate_vampire_duality` and
    `unreachable_turn_asymmetry_eq_vampire_turn_asymmetry`. -/
theorem witness4_asymmetric_unreachable_mate_duality :
    let BoardMateW : W4Node → Prop := fun v => v = .mW
    let BoardMateB : W4Node → Prop := fun v => v = .mB
    cardP w4Finite (ReachMateW witness4Graph BoardMateW) = 1 ∧
    cardP w4Finite (ReachMateB witness4Graph BoardMateB) = 0 ∧
    cardP w4Finite (UnreachMateW witness4Graph BoardMateW) = 0 ∧
    cardP w4Finite (UnreachMateB witness4Graph BoardMateB) = 1 ∧
    (cardP w4Finite (UnreachMateW witness4Graph BoardMateW) +
       cardP w4Finite (ReachMateW witness4Graph BoardMateW) =
     cardP w4Finite (UnreachMateB witness4Graph BoardMateB) +
       cardP w4Finite (ReachMateB witness4Graph BoardMateB)) ∧
    cardP w4Finite (UnreachMateW witness4Graph BoardMateW) ≠
      cardP w4Finite (UnreachMateB witness4Graph BoardMateB) ∧
    (cardP w4Finite (fun v => UnreachBoardLegal witness4Graph (fun _ => True) v ∧ w4Turn v = Color.white) +
       cardP w4Finite (fun v => Vampire witness4Graph v ∧ w4Turn v = Color.white) =
     cardP w4Finite (fun v => UnreachBoardLegal witness4Graph (fun _ => True) v ∧ w4Turn v = Color.black) +
       cardP w4Finite (fun v => Vampire witness4Graph v ∧ w4Turn v = Color.black)) := by
  intro BoardMateW BoardMateB
  have hTauMate : ∀ v, BoardMateW (witness4Graph.tau v) ↔ BoardMateB v :=
    witness4Graph.tau_mateW
  have hMain := unreachable_mate_balance_iff_reachable_mate_balance
    witness4Graph w4Finite BoardMateW BoardMateB hTauMate
  have hRW1 : cardP w4Finite (ReachMateW witness4Graph BoardMateW) = 1 := rfl
  have hRB0 : cardP w4Finite (ReachMateB witness4Graph BoardMateB) = 0 := rfl
  have hUW0 : cardP w4Finite (UnreachMateW witness4Graph BoardMateW) = 0 := rfl
  have hUB1 : cardP w4Finite (UnreachMateB witness4Graph BoardMateB) = 1 := rfl
  have hNeq : cardP w4Finite (UnreachMateW witness4Graph BoardMateW) ≠
      cardP w4Finite (UnreachMateB witness4Graph BoardMateB) := by
    intro hEq
    have hReq := hMain.2.mp hEq
    rw [hRW1, hRB0] at hReq
    cases hReq
  have hTurn := unreachable_turn_asymmetry_eq_vampire_turn_asymmetry
    witness4Graph w4Finite w4Turn (fun v => by cases v <;> rfl)
    (fun _ => True) (fun _ => Iff.rfl) (fun _ _ => trivial)
  exact ⟨hRW1, hRB0, hUW0, hUB1, hMain.1, hNeq, hTurn⟩

/-! #### Witness 5: Involution With Fixed Point (`V_board` Analog, `board_only_fixed_point_parity`) -/

inductive W5Node where
  | fix0 | a | b
  deriving DecidableEq, Repr

private def w5Tau : W5Node → W5Node
  | .fix0 => .fix0
  | .a    => .b
  | .b    => .a

private def w5Edge (u v : W5Node) : Prop :=
  match u with
  | .fix0 => match v with | .a => True | .b => True | .fix0 => False
  | .a    => False
  | .b    => False

def witness5Graph : SymGameGraph W5Node where
  Edge := w5Edge
  s0 := .fix0
  tau := w5Tau
  tau_invol := fun v => by cases v <;> rfl
  tau_edge := fun {u v} h => by cases u <;> cases v <;> exact h
  isMateW := fun _ => False
  isMateB := fun _ => False
  mate_disjoint := fun _ ⟨h, _⟩ => h
  tau_mateW := fun _ => Iff.rfl

def w5Finite : FiniteType W5Node where
  elems := [.fix0, .a, .b]
  nodup := by decide
  complete := fun v => by cases v <;> exact mem_of_memBool_eq_true rfl

private theorem w5Reach_all (v : W5Node) : witness5Graph.Reach .fix0 v := by
  cases v with
  | fix0 => exact witness5Graph.reach_refl .fix0
  | a    => exact witness5Graph.reach_step (u := .fix0) (v := .a) trivial
  | b    => exact witness5Graph.reach_step (u := .fix0) (v := .b) trivial

private instance w5ReachDec : DecidablePred (witness5Graph.Reach witness5Graph.s0) :=
  fun v => isTrue (w5Reach_all v)

/-- **Witness 5 (`witness5_board_only_fixed_point_parity`):**
    Concrete 3-vertex `SymGameGraph` modeling board-only `V_board` where `τ(fix0) = fix0`:
    `|Reach| = 3` (odd!), `|Vampire| = 0`, `|Fix_tau| = 1`, instantiating
    `board_only_fixed_point_parity`, `graph_fixed_point_parity`, and
    `cardP_mod2_eq_fixedPoints_mod2` (`3 % 2 = (0 + 1) % 2 = 1`). -/
theorem witness5_board_only_fixed_point_parity :
    cardP w5Finite (witness5Graph.Reach witness5Graph.s0) = 3 ∧
    cardP w5Finite (Vampire witness5Graph) = 0 ∧
    cardP w5Finite (fun v => witness5Graph.Reach witness5Graph.s0 v ∧ witness5Graph.tau v = v) = 1 ∧
    cardP w5Finite (witness5Graph.Reach witness5Graph.s0) % 2 =
      (cardP w5Finite (Vampire witness5Graph) +
       cardP w5Finite (fun v => witness5Graph.Reach witness5Graph.s0 v ∧ witness5Graph.tau v = v)) % 2 ∧
    cardP w5Finite (witness5Graph.Reach witness5Graph.s0) % 2 =
      cardP w5Finite (fun v => witness5Graph.Reach witness5Graph.s0 v ∧ witness5Graph.tau v = v) % 2 := by
  have hGraph := graph_fixed_point_parity witness5Graph w5Finite
  have hModFix := cardP_mod2_eq_fixedPoints_mod2 w5Finite (witness5Graph.Reach witness5Graph.s0)
    witness5Graph.tau witness5Graph.tau_invol (fun v _ => w5Reach_all (witness5Graph.tau v))
  exact ⟨rfl, rfl, rfl, hGraph, hModFix⟩

end Witnesses

end VampireParity
end Checkmate
