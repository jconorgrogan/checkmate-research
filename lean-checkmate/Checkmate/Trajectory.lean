import Checkmate.V9Strippers

namespace Checkmate.Chess.C13

def One (c : Rights) : Prop := c = bit .K ∨ c = bit .Q ∨ c = bit .k ∨ c = bit .q
def Two (c : Rights) : Prop :=
  c = (bit .K).union (bit .k) ∨ c = (bit .Q).union (bit .q) ∨
  c = (bit .K).union (bit .q) ∨ c = (bit .Q).union (bit .k)
def Tier (c : Rights) : Prop := c = .empty ∨ One c ∨ Two c

instance (c : Rights) : Decidable (One c) := by unfold One; infer_instance
instance (c : Rights) : Decidable (Two c) := by unfold Two; infer_instance
instance (c : Rights) : Decidable (Tier c) := by unfold Tier; infer_instance

def Castle (m : RichMove) := m.usedRights ≠ .empty

theorem castle_iff (m : RichMove) : Castle m ↔ ∃ a b, m = .castle a b := by
  cases m with
  | castle a b => exact iff_of_true (by cases a <;> cases b <;> unfold Castle <;> decide) ⟨a,b,rfl⟩
  | _ => exact iff_of_false (fun h => h rfl) (by rintro ⟨_,_,h⟩; cases h)

variable {x y z : FidePos} {ms : List RichMove} {m : RichMove}

theorem step_mask (e : LegalMoveStep x m y) :
    m.usedRights ≤ x.rights ∧ y.rights = x.rights.inter m.keepMask :=
  fideChessRules.step_rights e

theorem castle_consumes (e : LegalMoveStep x (.castle a b) y) :
    (RichMove.castle a b).usedRights ≤ x.rights ∧
    y.rights = (match a with
      | .white => ⟨false,false,x.rights.bk,x.rights.bq⟩
      | .black => ⟨x.rights.wk,x.rights.wq,false,false⟩) := by
  refine ⟨(step_mask e).1, ?_⟩
  rw [(step_mask e).2]
  cases a <;> simp [Rights.inter, RichMove.keepMask]

theorem Plays.bounds (w : Plays x ms y) :
    C_used ms ≤ x.rights ∧ y.rights ≤ x.rights ∧
    (C_used ms).inter y.rights = .empty := by
  induction w with
  | nil => exact ⟨Rights.empty_sub _, Rights.sub_refl _, rfl⟩
  | @cons p q t a l e _ ih =>
    have ⟨hu,hk⟩ := step_mask e
    have hq : q.rights ≤ p.rights := hk.symm ▸ Rights.inter_sub_left _ _
    refine ⟨Rights.union_sub hu (Rights.sub_trans ih.1 hq), Rights.sub_trans ih.2.1 hq, ?_⟩
    have ht : t.rights ≤ a.keepMask :=
      Rights.sub_trans ih.2.1 (by rw [hk]; exact Rights.inter_sub_right _ _)
    have hz := Rights.inter_mono (Rights.sub_refl a.usedRights) ht
    rw [RichMove.used_cleared] at hz
    rw [C_used, Rights.inter_union_distrib_right, ih.2.2, Rights.union_empty_right]
    exact Rights.sub_antisymm hz (Rights.empty_sub _)

theorem no_castle_iff (l : List RichMove) :
    C_used l = .empty ↔ ∀ m ∈ l, ¬ Castle m := by
  induction l with
  | nil => simp [C_used]
  | cons a l ih =>
    rw [C_used, List.forall_mem_cons, ← ih]
    constructor
    · intro h
      have ha := Rights.sub_union_left a.usedRights (C_used l)
      have hb := Rights.sub_union_right a.usedRights (C_used l)
      rw [h] at ha hb
      exact ⟨fun hc => hc (Rights.sub_antisymm ha (Rights.empty_sub _)),
             Rights.sub_antisymm hb (Rights.empty_sub _)⟩
    · rintro ⟨ha,hb⟩
      have he : a.usedRights = .empty := by
        by_cases hx : a.usedRights = .empty
        · exact hx
        · exact False.elim (ha hx)
      rw [he,hb,Rights.union_empty_left]

theorem no_second_castle (w : Plays x (.castle a b :: ms) y) :
    ∀ d, RichMove.castle a d ∉ ms := by
  cases w with
  | @cons _ q _ _ _ e tail =>
    intro d h
    have sub : ∀ l : List RichMove, RichMove.castle a d ∈ l →
        (RichMove.castle a d).usedRights ≤ C_used l := by
      intro l
      induction l with
      | nil => simp
      | cons u l ih =>
        intro hm
        rcases List.mem_cons.mp hm with hu | hv
        · subst u; exact Rights.sub_union_left _ _
        · exact Rights.sub_trans (ih hv) (Rights.sub_union_right _ _)
    have hs := Rights.sub_trans (sub ms h) tail.bounds.1
    rw [(castle_consumes e).2] at hs
    cases a <;> cases d <;> simp [LE.le,Rights.sub,RichMove.usedRights] at hs

theorem castle_tier (a : Color) (b : CastleSide) (c : Rights) :
    c ≤ (RichMove.castle a b).keepMask → Tier c →
    (One ((RichMove.castle a b).usedRights.union c) ∧ c = .empty) ∨
    (Two ((RichMove.castle a b).usedRights.union c) ∧ One c) := by
  obtain ⟨i,j,k,l⟩ := c
  cases a <;> cases b <;> cases i <;> cases j <;> cases k <;> cases l <;> decide

theorem Plays.tier (w : Plays x ms y) (c : Rights) (hc : c ≤ y.rights) (ht : Tier c) :
    Tier ((C_used ms).union c) := by
  induction w with
  | nil => rwa [C_used,Rights.union_empty_left]
  | @cons p q t a l e tail ih =>
    rw [C_used, Rights.union_assoc]
    by_cases h : a.usedRights = .empty
    · rw [h, Rights.union_empty_left]; exact ih hc
    obtain ⟨i,j,rfl⟩ := (castle_iff a).mp h
    have hs := Rights.union_sub tail.bounds.1 (Rights.sub_trans hc tail.bounds.2.1)
    rw [(step_mask e).2] at hs
    rcases castle_tier i j _ (Rights.sub_trans hs (Rights.inter_sub_right _ _)) (ih hc) with h|h
    · exact .inr (.inl h.1)
    · exact .inr (.inr h.1)

def setCR (p : FidePos) (c : Rights) : FidePos := {p with rights := c}

theorem replay (w : Plays startPos ms y) (c : Rights) (hc : c ≤ y.rights) :
    Plays (initial ((C_used ms).union c)) ms (setCR y c) := by
  have h := w.restrict ((C_used ms).union c) (Rights.sub_union_left _ _)
  have he : mask y ((C_used ms).union c) = setCR y c := by
    unfold mask setCR
    rw [Rights.inter_comm, Rights.inter_union_distrib_right, w.bounds.2.2,
        Rights.union_empty_left, Rights.inter_eq_left_of_sub hc]
  rw [he] at h
  exact h

theorem trajectory_reduction (w : Plays startPos ms y) :
    Tier (C_used ms) ∧
    (C_used ms = .empty ↔ ∀ m ∈ ms, ¬ Castle m) ∧
    Plays startPos (V9 (C_used ms)) (initial (C_used ms)) ∧
    Plays (initial (C_used ms)) ms (setCR y .empty) ∧
    Plays startPos (V9 (C_used ms) ++ ms) (setCR y .empty) := by
  have ht := w.tier .empty (Rights.empty_sub _) (.inl rfl)
  have h := replay w .empty (Rights.empty_sub _)
  rw [Rights.union_empty_right] at ht h
  exact ⟨ht, no_castle_iff _, V9_start _, h, (V9_start _).append h⟩

theorem strip_all_iff (w : Plays startPos ms y) :
    Plays (initial .empty) ms (setCR y .empty) ↔ C_used ms = .empty := by
  constructor
  · intro h; exact Rights.sub_antisymm h.bounds.1 (Rights.empty_sub _)
  · intro h
    have hw := (trajectory_reduction w).2.2.2.1
    rwa [h] at hw

end Checkmate.Chess.C13
