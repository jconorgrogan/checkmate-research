import Checkmate.CageDefense

namespace Checkmate.Chess.C13
open CageExitCutset VampireParity

def keys : FiniteType Key := finiteTypeProd finiteTypeBoard finiteTypeColor

def wins (winner : Color) (n p : Nat) (k : Key) :=
  Mate k ∧ k.2 = winner.flip ∧ k.1.pieceCount = n ∧ k.1.pawnCount = p

instance decWins (a : Color) (n p : Nat) (k : Key) : Decidable (wins a n p k) := by
  unfold wins; infer_instance

def W (n p : Nat) := cardP keys (wins .white n p)
def B (n p : Nat) := cardP keys (wins .black n p)

theorem universal_WB (a : HA_mate) (n p : Nat) : W n p = B n p := by
  unfold W B
  rw [← cardP_involution_dec keys rev rev_invol (wins .black n p)]
  apply cardP_congr_iff
  intro k
  have hv : Mate (rev k) ↔ Mate k := by
    refine ⟨fun h => ?_,mate_mirror a k⟩
    have hh := mate_mirror a _ h
    rwa [rev_invol] at hh
  unfold wins
  rw [hv]
  cases k with
  | mk b c => cases c <;> simp [rev]

theorem effective_none {b : Board} (hb : noEP b) (c : Color) (s : Sq) :
    effectiveEp? b c s = none := by
  unfold effectiveEp?
  split
  · rename_i he
    obtain ⟨f,hf⟩ := (hasLegalEpCapture_eq_true_iff ..).mp he
    simp only [isEpCaptureLegal,isEpPseudoLegal,Bool.and_eq_true,beq_iff_eq] at hf
    obtain ⟨⟨⟨⟨⟨⟨_,hr⟩,_⟩,hp⟩,_⟩,_⟩,_⟩ := hf
    exfalso
    cases c with
    | white => exact of_decide_eq_true (List.all_eq_true.mp hb.1 f (Sq.mem_all f)) hr hp
    | black => exact of_decide_eq_true (List.all_eq_true.mp hb.2 f (Sq.mem_all f)) hr hp
  · rfl

theorem ep_unique {s x : FidePos} (hs : s.ep = none) (w : Reach s x)
    (hb : noEP x.placement) : x.ep = none := by
  obtain ⟨_,w⟩ := w
  rcases last_step w with rfl | ⟨p,m,_,e⟩
  · exact hs
  rw [e.2] at hb ⊢
  cases m with
  | doublePawn f t => exact effective_none hb p.turn.flip (doublePushEpSq p.turn f)
  | _ => rfl

def canonical (k : Key) : FidePos := ⟨k.1,k.2,.empty,none⟩

theorem projection_exact (a : HA_exit) (h : HB1) (g : HB2) (x : FidePos) :
    U0leg x ↔ ∃ k, (R k ∧ ¬ R (rev k)) ∧ canonical k = x := by
  constructor
  · intro u
    have hg := confined a h g u
    have ep := hg.2.1
    refine ⟨project x,⟨⟨x,u.2.1,rfl⟩,?_⟩,?_⟩
    · rintro ⟨y,hy,hk⟩
      have eq : project (tau y) = project x := by rw [project_tau,hk,rev_invol]
      have hb : noEP (tau y).placement := by
        rw [show (tau y).placement = x.placement from congrArg Prod.fst eq]
        exact hg.2.2.1
      have he := ep_unique (s := tau startPos) rfl hy.mirror hb
      have hz : setCR (tau y) .empty = x := by
        unfold setCR
        rw [show (tau y).placement = x.placement from congrArg Prod.fst eq,
            show (tau y).turn = x.turn from congrArg Prod.snd eq, he, ← ep, ← u.1]
      exact u.2.2 (hz ▸ reach_zero_black hy.mirror)
    · unfold canonical project
      dsimp only
      rw [← ep,← u.1]
  · rintro ⟨k,⟨⟨y,hy,rfl⟩,hn⟩,rfl⟩
    have u : U0leg (setCR y .empty) :=
      ⟨rfl,reach_zero hy,fun hb => hn ⟨_, (reach_black _).mp hb,rfl⟩⟩
    have ep : y.ep = none := (confined a h g u).2.1
    have he : canonical (project y) = setCR y .empty := by
      unfold canonical project setCR
      rw [ep]
    rwa [he]

private theorem remove_one {α : Type} {x : α} {r : List α} (hr : r.Nodup) (hm : x ∈ r) :
    ∃ t : List α, t.Nodup ∧ r.length = t.length + 1 ∧ ∀ y, y ∈ t ↔ y ≠ x ∧ y ∈ r := by
  induction r with
  | nil => cases hm
  | cons b l ih =>
    obtain ⟨hn,hl⟩ := List.nodup_cons.mp hr
    rcases List.mem_cons.mp hm with rfl|h
    · refine ⟨l,hl,rfl,?_⟩
      intro y
      rw [List.mem_cons]
      exact ⟨fun hy => ⟨fun he => hn (he ▸ hy),.inr hy⟩,
        fun ⟨ne,hy⟩ => hy.resolve_left ne⟩
    obtain ⟨t,ht,he,hiff⟩ := ih hl h
    refine ⟨b :: t,List.nodup_cons.mpr ⟨fun hb => hn ((hiff b).mp hb).2,ht⟩,
      congrArg Nat.succ he,?_⟩
    intro y
    rw [List.mem_cons,List.mem_cons,hiff]
    constructor
    · rintro (rfl|⟨ne,hy⟩)
      · exact ⟨fun e => hn (e.symm ▸ h),.inl rfl⟩
      · exact ⟨ne,.inr hy⟩
    · rintro ⟨ne,hb|hy⟩
      · exact .inl hb
      · exact .inr ⟨ne,hy⟩

private theorem equal_size {α : Type} {l r : List α} (hl : l.Nodup)
    (hr : r.Nodup) (he : ∀ x, x ∈ l ↔ x ∈ r) : l.length = r.length := by
  induction l generalizing r with
  | nil =>
    cases r with
    | nil => rfl
    | cons x xs => exact False.elim (List.not_mem_nil ((he x).mpr List.mem_cons_self))
  | cons x xs ih =>
    obtain ⟨hn,ht⟩ := List.nodup_cons.mp hl
    have hm := (he x).mp List.mem_cons_self
    obtain ⟨t,hnodup,hlen,hiff⟩ := remove_one hr hm
    rw [hlen,List.length_cons]
    apply congrArg Nat.succ
    apply ih ht hnodup
    intro y
    rw [hiff,← he,List.mem_cons]
    exact ⟨fun hy => ⟨fun e => hn (e ▸ hy),.inr hy⟩,
      fun ⟨ne,hy⟩ => hy.resolve_left ne⟩

private theorem count_image {α β : Type} (F : FiniteType α) (G : FiniteType β)
    (f : α → β) (inj : ∀ x y, f x = f y → x = y)
    (A : α → Prop) (D : β → Prop) [DecidablePred A] [DecidablePred D]
    (eq : ∀ y, D y ↔ ∃ x, A x ∧ f x = y) : cardP F A = cardP G D := by
  unfold cardP FiniteType.card
  rw [← List.length_map (f := f)]
  apply equal_size
  · exact List.Pairwise.map f (fun x y ne e => ne (inj x y e))
      (List.Nodup.sublist List.filter_sublist F.nodup)
  · exact List.Nodup.sublist List.filter_sublist G.nodup
  intro x
  simp only [List.mem_map,List.mem_filter,decide_eq_true_eq,F.complete,G.complete,true_and]
  exact (eq x).symm

theorem vampire_count (a : HA_exit) (h : HB1) (g : HB2) :
    cardP keys (fun k => R k ∧ ¬ R (rev k)) = cardP finiteTypeFidePos U0leg :=
  count_image keys finiteTypeFidePos canonical (fun _ _ e => congrArg project e)
    _ _ (projection_exact a h g)

private theorem parity_aux {α : Type} [DecidableEq α] (F : FiniteType α)
    (A : α → Prop) [DecidablePred A] (f : α → α)
    (inv : ∀ x, f (f x) = x) (free : ∀ x, f x ≠ x) :
    cardP F A % 2 = cardP F (fun x => A x ∧ ¬ A (f x)) % 2 := by
  obtain ⟨n,hn⟩ := cardP_even_of_involution_no_fix F (fun k => A k ∧ A (f k))
    f inv (fun k hk => ⟨hk.2,by rw [inv]; exact hk.1⟩) (fun k _ => free k)
  rw [cardP_split F A (fun k => A (f k)),hn,
    Nat.add_mod,Nat.mul_mod_right,Nat.zero_add,Nat.mod_mod]

theorem board_parity (a : HA_exit) (h : HB1) (g : HB2) :
    cardP keys R % 2 = cardP finiteTypeFidePos U0leg % 2 :=
  (parity_aux keys R rev rev_invol rev_free).trans
    (congrArg (fun k => k % 2) (vampire_count a h g))

theorem board_only_master (a : HA_exit) (h : HB1) (g : HB2) :
    (∀ k, Mate k → Mate (rev k)) ∧
    (∀ n p, W n p = B n p) ∧
    cardP keys R % 2 = cardP finiteTypeFidePos U0leg % 2 ∧
    (∀ c, One c → U c = U_nc c) := by
  have m := exits_imply_mate a h g
  exact ⟨mate_mirror m,universal_WB m,board_parity a h g,fun _ hc => (one_bit_collapse h g hc).2⟩

/-- Both starters restricted to zero rights from the outset. -/
def PureP0 (x : FidePos) := Reach (initial .empty) x ∧ Reach (tau (initial .empty)) x
def PureU0 (x : FidePos) := Reach (initial .empty) x ∧ ¬ Reach (tau (initial .empty)) x

def PureExits := ∀ x l, Plays (initial .empty) l x → Inside l →
  ∀ m y, LegalMoveStep x m y → ¬ C0W1 y → PureP0 y

theorem pure_exits_suffice (a : PureExits) : HA_exit := by
  intro x l w hi m y e he
  obtain ⟨⟨_,u⟩,⟨_,v⟩⟩ := a x l w hi m y e he
  exact ⟨Rights.sub_antisymm u.bounds.2.1 (Rights.empty_sub _),
    ⟨_,(V9_start _).append u⟩,⟨_,(V9_tau _).append v⟩⟩

theorem full_to_pure (h : HB1) (g : HB2) (x : FidePos) (hx : U0leg x) : PureU0 x := by
  refine ⟨zero_uncastled h g hx,?_⟩
  rintro ⟨_,v⟩
  exact hx.2.2 ⟨_,(V9_tau _).append v⟩

theorem pure_mate_bridge (a : ∀ x, PureU0 x → isCheckmate x = false) (h : HB1) (g : HB2) :
    (∀ k, Mate k → Mate (rev k)) ∧ (∀ n p, W n p = B n p) := by
  have m : HA_mate := fun x u => a x (full_to_pure h g x u)
  exact ⟨mate_mirror m,universal_WB m⟩

end Checkmate.Chess.C13
