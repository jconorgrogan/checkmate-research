import Checkmate.Reach

namespace Checkmate.Chess.C13

def HA_mate := ∀ x, U0leg x → isCheckmate x = false
def HB1 := ∀ c, Two c → ∀ x, U c x →
  isCheckmate x = false ∧ ∀ m y, Castle m → LegalMoveStep x m y → P (c.inter m.keepMask) y
def HB2 := ∀ c, One c → ∀ x, U_nc c x →
  isCheckmate x = false ∧ ∀ m y, Castle m → LegalMoveStep x m y → P0 y

variable {x y z : FidePos} {l : List RichMove} {c : Rights}

theorem tier_exit (h : HB1) (g : HB2) (hx : NoPrior x) (ht : Tier x.rights)
    (e : LegalMoveStep x m y) (hc : Castle m) : Reach (tau startPos) y := by
  by_cases hp : Reach (tau startPos) x
  · exact hp.follow (.cons e (.nil _))
  have hu : U x.rights x := ⟨rfl, by obtain ⟨_,w,_⟩ := hx; exact ⟨_,w⟩, hp⟩
  rcases ht with he|ho|hd
  · have hs := (step_mask e).1
    rw [he] at hs
    exact False.elim (hc (Rights.sub_antisymm hs (Rights.empty_sub _)))
  · exact ((g _ ho x ⟨hu,hx⟩).2 m y hc e).2.2
  · exact ((h _ hd x hu).2 m y hc e).2.2

theorem tier_down {d : Rights} (h : c ≤ d) (ht : Tier d) : Tier c := by
  revert h ht
  obtain ⟨i,j,k,l⟩ := d
  obtain ⟨u,v,w,z⟩ := c
  cases i <;> cases j <;> cases k <;> cases l <;>
    cases u <;> cases v <;> cases w <;> cases z <;> decide

theorem exit_masks (e : LegalMoveStep x m y) (hc : Castle m) :
    (Two x.rights → One y.rights) ∧ (One x.rights → y.rights = .empty) := by
  obtain ⟨a,b,rfl⟩ := (castle_iff m).mp hc
  obtain ⟨hs,he⟩ := step_mask e
  rw [he]
  generalize x.rights = d at hs ⊢
  revert hs
  obtain ⟨i,j,k,l⟩ := d
  cases a <;> cases b <;> cases i <;> cases j <;> cases k <;> cases l <;> decide

theorem no_prior_fixed (x : FidePos) : NoPrior x ↔ Reach (initial x.rights) x := by
  constructor
  · rintro ⟨l,w,hu⟩
    have a := replay w x.rights (Rights.sub_refl _)
    rw [hu,Rights.union_empty_left] at a
    exact ⟨l,a⟩
  · rintro ⟨l,w⟩
    have hu : C_used l ≤ x.rights := w.bounds.1
    have hz := w.bounds.2.2
    rw [Rights.inter_eq_left_of_sub hu] at hz
    exact ⟨_,(V9_start _).append w,by rw [used_append,(V9_data _).2.1,hz,Rights.union_empty_left]⟩

theorem after_first (h : HB1) (g : HB2) (w : Plays x l y) (hx : NoPrior x)
    (ht : Tier x.rights) (hu : C_used l ≠ .empty) : Reach (tau startPos) y := by
  induction w with
  | nil => exact False.elim (hu rfl)
  | @cons p q t a ms e tail ih =>
    by_cases hc : a.usedRights = .empty
    · rw [C_used,hc,Rights.union_empty_left] at hu
      obtain ⟨pre,wpre,hpre⟩ := hx
      have hq : NoPrior q := ⟨pre ++ [a], wpre.append (.cons e (.nil _)), by
        rw [used_append,hpre,Rights.union_empty_left,C_used,hc,Rights.union_empty_left]; rfl⟩
      exact ih hq (tier_down (by rw [(step_mask e).2]; exact Rights.inter_sub_left _ _) ht) hu
    · exact (tier_exit h g hx ht e hc).follow tail

theorem castled_pair (h : HB1) (g : HB2) (w : Plays startPos l y)
    (hu : C_used l ≠ .empty) (hc : c ≤ y.rights) (ht : Tier c) :
    Reach (tau startPos) (setCR y c) := by
  have ha : NoPrior (initial ((C_used l).union c)) := ⟨_,V9_start _,(V9_data _).2.1⟩
  exact after_first h g (replay w c hc) ha (w.tier c hc ht) hu

theorem one_bit_collapse (h : HB1) (g : HB2) (hc : One c) :
    (∀ x l, Plays startPos l x → x.rights = c → C_used l ≠ .empty → P c x) ∧
    U c = U_nc c := by
  have hp : ∀ x l, Plays startPos l x → x.rights = c → C_used l ≠ .empty → P c x := by
    intro x l w he hu
    subst c
    exact ⟨rfl,⟨_,w⟩,castled_pair h g w hu (Rights.sub_refl _) (.inr (.inl hc))⟩
  refine ⟨hp,funext fun x => propext ⟨?_,fun a => a.1⟩⟩
  intro u
  obtain ⟨l,w⟩ := u.2.1
  by_cases he : C_used l = .empty
  · exact ⟨u,l,w,he⟩
  · exact False.elim (u.2.2 (hp x l w u.1 he).2.2)

theorem zero_uncastled (h : HB1) (g : HB2) (hx : U0leg x) :
    Reach (initial .empty) x := by
  obtain ⟨l,w⟩ := hx.2.1
  have he : setCR x .empty = x := by rw [← hx.1]; rfl
  by_cases hu : C_used l = .empty
  · have a := (strip_all_iff w).mpr hu
    rw [he] at a
    exact ⟨_,a⟩
  · have a := castled_pair h g w hu (Rights.empty_sub _) (.inl rfl)
    rw [he] at a
    exact False.elim (hx.2.2 a)

theorem mate_mirror (a : HA_mate) (k : Key) (hm : Mate k) : Mate (rev k) := by
  obtain ⟨x,hx,rfl,hmat⟩ := hm
  have hh := mate_zero hmat
  have hp : Reach (tau startPos) (setCR x .empty) := by
    by_cases hb : Reach (tau startPos) (setCR x .empty)
    · exact hb
    · have hf := a _ ⟨rfl,reach_zero hx,hb⟩
      rw [hf] at hh
      contradiction
  exact ⟨_,(reach_black _).mp hp,rfl,by rw [tau_isCheckmate]; exact hh⟩

end Checkmate.Chess.C13
