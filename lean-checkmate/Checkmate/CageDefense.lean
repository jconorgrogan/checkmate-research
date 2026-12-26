import Checkmate.Cage

namespace Checkmate.Chess.C13
open Sq

private theorem black_ray (b : Board) (s t u : Sq) (df : Int)
    (i : s.offset? df 0 = some t) (j : t.offset? df 0 = some u)
    (ht : seat (b.get t)) (hu : b.get u = some .wb) :
    rayAttackedBy b s df 0 .black false = false := by
  rcases ht with ((h|h|h)|h)
  · rw [rayAttackedBy_step1_empty _ _ _ _ _ _ i h]
    unfold rayAttackedByAux
    rw [j]
    dsimp only
    rw [hu]
    rfl
  all_goals exact rayAttackedBy_blocked_step1 _ _ _ _ _ _ i h rfl

private theorem not_king {v : Option Piece} (h : seat v) :
    (v == some Piece.bk) = false := by
  rcases h with ((rfl|rfl|rfl)|rfl) <;> rfl

private theorem attack_e1 (b : Board)
    (h0 : b.get c2 ≠ some .bn) (h4 : b.get g2 ≠ some .bn)
    (h1 : b.get d2 = some .wp) (h2 : b.get e2 = some .wp)
    (h3 : b.get f2 = some .wp)
    (hc : b.get c1 = some .wb) (hf : b.get f1 = some .wb)
    (ho : seat (b.get d1)) :
    sqAttackedBy b e1 .black = ((b.get d3 == some Piece.bn) || (b.get f3 == some Piece.bn)) := by
  have hp : pawnAttackedBy b e1 .black = false := by
    change ((b.get d2 == some Piece.bp) || (b.get f2 == some Piece.bp)) = false
    rw [h1,h3]
    rfl
  have hn : knightAttackedBy b e1 .black = ((b.get d3 == some Piece.bn) || (b.get f3 == some Piece.bn)) := by
    change (((false || (b.get c2 == some Piece.bn)) || (false || (b.get d3 == some Piece.bn)) ||
      (false || (b.get f3 == some Piece.bn))) || (false || (b.get g2 == some Piece.bn))) = _
    rw [beq_false_of_ne h0,beq_false_of_ne h4]
    simp
  have hk : kingAttackedBy b e1 .black = false := by
    change ((false || (b.get d2 == some Piece.bk)) || (false || (b.get e2 == some Piece.bk)) ||
      (false || (b.get f2 == some Piece.bk)) || (b.get d1 == some Piece.bk) || (b.get f1 == some Piece.bk)) = false
    rw [h1,h2,h3,not_king ho,hf]
    rfl
  have hs : sliderAttackedBy b e1 .black = false := by
    unfold sliderAttackedBy
    rw [black_ray b e1 d1 c1 (-1) rfl rfl ho hc,
        rayAttackedBy_blocked_step1 b e1 (1) 0 .black false rfl hf rfl,
        rayAttackedBy_blocked_step1 b e1 0 1 .black false rfl h2 rfl,
        rayAttackedBy_blocked_step1 b e1 (-1) 1 .black true rfl h1 rfl,
        rayAttackedBy_blocked_step1 b e1 1 1 .black true rfl h3 rfl]
    rfl
  unfold sqAttackedBy
  rw [hp,hn,hk,hs]
  simp

private theorem attack_d1 (b : Board)
    (h0 : b.get b2 ≠ some .bn) (h4 : b.get f2 ≠ some .bn)
    (h1 : b.get c2 = some .wp) (h2 : b.get d2 = some .wp)
    (h3 : b.get e2 = some .wp)
    (hc : b.get c1 = some .wb) (hf : b.get f1 = some .wb)
    (ho : seat (b.get e1)) :
    sqAttackedBy b d1 .black = ((b.get c3 == some Piece.bn) || (b.get e3 == some Piece.bn)) := by
  have hp : pawnAttackedBy b d1 .black = false := by
    change ((b.get c2 == some Piece.bp) || (b.get e2 == some Piece.bp)) = false
    rw [h1,h3]
    rfl
  have hn : knightAttackedBy b d1 .black = ((b.get c3 == some Piece.bn) || (b.get e3 == some Piece.bn)) := by
    change (((false || (b.get b2 == some Piece.bn)) || (false || (b.get c3 == some Piece.bn)) ||
      (false || (b.get e3 == some Piece.bn))) || (false || (b.get f2 == some Piece.bn))) = _
    rw [beq_false_of_ne h0,beq_false_of_ne h4]
    simp
  have hk : kingAttackedBy b d1 .black = false := by
    change ((false || (b.get c2 == some Piece.bk)) || (false || (b.get d2 == some Piece.bk)) ||
      (false || (b.get e2 == some Piece.bk)) || (b.get c1 == some Piece.bk) || (b.get e1 == some Piece.bk)) = false
    rw [h1,h2,h3,not_king ho,hc]
    rfl
  have hs : sliderAttackedBy b d1 .black = false := by
    unfold sliderAttackedBy
    rw [black_ray b d1 e1 f1 (1) rfl rfl ho hf,
        rayAttackedBy_blocked_step1 b d1 (-1) 0 .black false rfl hc rfl,
        rayAttackedBy_blocked_step1 b d1 0 1 .black false rfl h2 rfl,
        rayAttackedBy_blocked_step1 b d1 (-1) 1 .black true rfl h1 rfl,
        rayAttackedBy_blocked_step1 b d1 1 1 .black true rfl h3 rfl]
    rfl
  unfold sqAttackedBy
  rw [hp,hn,hk,hs]
  simp

private theorem old {b : Board} {p : Piece} {s t : Sq} {v : Option Piece}
    (h : (b.set s v).get t = some p) (hne : v ≠ some p) : b.get t = some p := by
  by_cases he : s = t
  · subst t; rw [Board.get_set_same] at h; contradiction
  rwa [Board.get_set_ne _ he] at h

private theorem old_pair {b : Board} {s t f u : Sq} {v : Option Piece}
    (hne : s ≠ t) (a : ((b.set f none).set u v).get s = some .bn)
    (d : ((b.set f none).set u v).get t = some .bn) :
    b.get s = some .bn ∨ b.get t = some .bn := by
  by_cases he : u = s
  · subst u; rw [Board.get_set_ne _ hne] at d; exact .inr (old d (by decide))
  rw [Board.get_set_ne _ he] at a
  exact .inl (old a (by decide))

private def SingleCheck (b : Board) :=
  ∀ k s t, b.get k = some .wk → s ≠ t → knightOffset s k → knightOffset t k →
    b.get s = some .bn → b.get t ≠ some .bn

private theorem one_change (b : Board) (m : RichMove) (nc : inCheck b .white = false)
    (nm : ¬ Castle m) : SingleCheck (applyBoard b .black m) := by
  intro k s t hk hn hs ht h1 h2
  have prev : b.get k = some .wk ∧ (b.get s = some .bn ∨ b.get t = some .bn) := by
    cases m with
    | castle c a => exact False.elim (nm ((castle_iff _).mpr ⟨c,a,rfl⟩))
    | enPassant f u =>
      exact ⟨old (old (old hk (by decide)) (by decide)) (by decide),
        .inl (old (old (old h1 (by decide)) (by decide)) (by decide))⟩
    | _ =>
      exact ⟨old (old hk (by intro h; cases h)) (by decide),old_pair hn h1 h2⟩
  have knight : knightAttackedBy b k .black = true := by
    apply (knightAttackedBy_eq_true_iff ..).mpr
    exact prev.2.elim (fun h => ⟨s,h,hs⟩) (fun h => ⟨t,h,ht⟩)
  have h := (inCheck_eq_false_iff ..).mp nc k prev.1
  change sqAttackedBy b k .black = false at h
  simp [sqAttackedBy,knight] at h

private theorem seat_not_white {v : Option Piece} (h : seat v) : v ≠ some .wk := by
  rcases h with ((rfl|rfl|rfl)|rfl) <;> decide

private theorem not_bn {v : Option Piece} (h : v = some .wp) : v ≠ some .bn := by
  subst v; decide

private theorem uniqueSeat {b : Board} (h : side b) {s : Sq} (e : b.get s = some .wk) :
    s = e1 ∨ s = d1 := by
  have a := h.2.2.2.2.2.2.2.2
  exact of_decide_eq_true ((List.all_eq_true.mp a) s (Sq.mem_all s)) e

private theorem evasion {b : Board} {c : Rights} {ep : Option Sq} {f t k : Sq}
    (hf : b.get f = some .wp) (ht : b.get t = some .bn)
    (geom : (!(t.rank == pawnPromoRank .white) && pawnMoveGeom .white f t true) = true)
    (hu : ∀ s, b.get s = some .wk → s = k)
    (safe : sqAttackedBy ((b.set f none).set t (some .wp)) k .black = false) :
    isCheckmate ⟨b,.white,c,ep⟩ = false := by
  let x : FidePos := ⟨b,.white,c,ep⟩
  have he : isLegalMove x (.normal f t .pawn true) = true := by
    have hi : inCheck ((b.set f none).set t (some .wp)) .white = false := by
      apply (inCheck_eq_false_iff ..).mpr
      intro s hs
      rw [hu s (old (old hs (by decide)) (by decide))]
      exact safe
    simp only [x,isLegalMove,isPseudoLegal,targetOk,applyBoard,hf,ht,geom,hi]
    rfl
  cases hm : isCheckmate x with
  | false => rfl
  | true => exact False.elim (fideChessRules.legal_step_not_mate
      (show LegalMoveStep x (.normal f t .pawn true) _ from ⟨he,rfl⟩) hm)

private theorem defense {b : Board} (c : Rights) (ep : Option Sq)
    (h : side b) (sc : SingleCheck b) : isCheckmate ⟨b,.white,c,ep⟩ = false := by
  by_cases check : inCheck b .white = true
  · obtain ⟨k,hk,ha⟩ := (inCheck_eq_true_iff ..).mp check
    change sqAttackedBy b k .black = true at ha
    obtain ⟨hb2,hc2,hd2,he2,hf2,hg2,hc,hf,hw⟩ := h.1
    rcases hw with ⟨he,ho⟩|⟨hd,ho'⟩
    · have hu : ∀ u, b.get u = some .wk → u = e1 := by
        intro u hget
        rcases uniqueSeat h hget with rfl|rfl
        · rfl
        · exact False.elim (seat_not_white ho hget)
      obtain rfl := hu k hk
      rw [attack_e1 b (not_bn hc2) (not_bn hg2) hd2 he2 hf2 hc hf ho, Bool.or_eq_true] at ha
      rcases ha with hl|hr
      · have ht := beq_iff_eq.mp hl
        have neg := sc e1 d3 f3 hk (by decide)
          (by unfold knightOffset; decide) (by unfold knightOffset; decide) ht
        apply evasion hc2 ht (by decide) hu
        rw [attack_e1]
        all_goals simp (disch := decide) only [Board.get_set_same, Board.get_set_ne, beq_false_of_ne neg] <;>
          first | rfl | decide | assumption | apply not_bn; assumption
      · have ht := beq_iff_eq.mp hr
        have neg := sc e1 f3 d3 hk (by decide)
          (by unfold knightOffset; decide) (by unfold knightOffset; decide) ht
        apply evasion hg2 ht (by decide) hu
        rw [attack_e1]
        all_goals simp (disch := decide) only [Board.get_set_same, Board.get_set_ne, beq_false_of_ne neg] <;>
          first | rfl | decide | assumption | apply not_bn; assumption
    · have ho : seat (b.get e1) := .inl ho'
      have hu : ∀ u, b.get u = some .wk → u = d1 := by
        intro u hget
        rcases uniqueSeat h hget with rfl|rfl
        · exact False.elim (seat_not_white ho hget)
        · rfl
      obtain rfl := hu k hk
      rw [attack_d1 b (not_bn hb2) (not_bn hf2) hc2 hd2 he2 hc hf ho, Bool.or_eq_true] at ha
      rcases ha with hl|hr
      · have ht := beq_iff_eq.mp hl
        have neg := sc d1 c3 e3 hk (by decide)
          (by unfold knightOffset; decide) (by unfold knightOffset; decide) ht
        apply evasion hb2 ht (by decide) hu
        rw [attack_d1]
        all_goals simp (disch := decide) only [Board.get_set_same, Board.get_set_ne, beq_false_of_ne neg] <;>
          first | rfl | decide | assumption | apply not_bn; assumption
      · have ht := beq_iff_eq.mp hr
        have neg := sc d1 e3 c3 hk (by decide)
          (by unfold knightOffset; decide) (by unfold knightOffset; decide) ht
        apply evasion hf2 ht (by decide) hu
        rw [attack_d1]
        all_goals simp (disch := decide) only [Board.get_set_same, Board.get_set_ne, beq_false_of_ne neg] <;>
          first | rfl | decide | assumption | apply not_bn; assumption
  · simp [isCheckmate,show inCheck b .white = false from Bool.eq_false_iff.mpr check]

theorem last_step {s t : FidePos} {l : List RichMove} (w : Plays s l t) :
    s = t ∨ ∃ x m, Reach s x ∧ LegalMoveStep x m t := by
  induction w with
  | nil => exact .inl rfl
  | cons e _ ih =>
    right
    rcases ih with rfl | ⟨x,m,⟨_,a⟩,he⟩
    · exact ⟨_,_,⟨_,.nil _⟩,e⟩
    · exact ⟨_,m,⟨_,.cons e a⟩,he⟩

private theorem prev_safe {x : FidePos} (w : Reach (initial .empty) x) :
    inCheck x.placement x.turn.flip = false := by
  obtain ⟨_,w⟩ := w
  rcases last_step w with rfl|⟨p,m,_,e⟩
  · decide +kernel
  rw [e.2]
  change inCheck (applyBoard p.placement p.turn m) p.turn.flip.flip = false
  rw [Color.flip_flip]
  exact Bool.not_eq_true' _ |>.mp ((Bool.and_eq_true ..).mp e.1).2

private theorem defend_step {x y : FidePos} {m : RichMove}
    (e : LegalMoveStep x m y) (h : side y.placement) (ht : y.turn = .white)
    (hr : x.rights = .empty) (nc : inCheck x.placement x.turn.flip = false) :
    isCheckmate y = false := by
  have hm : ¬ Castle m := by
    have hs := (step_mask e).1
    rw [hr] at hs
    exact fun hc => hc (Rights.sub_antisymm hs (Rights.empty_sub _))
  have hp : x.turn = .black := by
    rw [e.2] at ht
    change x.turn.flip = .white at ht
    cases hh : x.turn <;> rw [hh] at ht <;> first | rfl | contradiction
  have hs : SingleCheck y.placement := by
    rw [e.2]
    change SingleCheck (applyBoard x.placement x.turn m)
    rw [hp] at nc ⊢
    exact one_change _ _ nc hm
  have a := defense y.rights y.ep h hs
  rw [← ht] at a
  exact a

theorem cage_no_mate {x : FidePos} (w : Reach (initial .empty) x) (hx : C0W1 x) :
    isCheckmate x = false := by
  obtain ⟨_,w⟩ := w
  rcases last_step w with rfl|⟨p,m,hp,e⟩
  · decide +kernel
  have hr : p.rights = .empty := by
    obtain ⟨_,a⟩ := hp
    exact Rights.sub_antisymm a.bounds.2.1 (Rights.empty_sub _)
  cases ht : x.turn with
  | white => exact defend_step e hx.2.2.2.2.1 ht hr (prev_safe hp)
  | black =>
    rw [← tau_isCheckmate]
    apply defend_step (tau_legalMoveStep e) hx.2.2.2.2.2
    · change x.turn.flip = .white; rw [ht]; rfl
    · change p.rights.mirror = _; rw [hr]; rfl
    · change inCheck p.placement.mirror p.turn.flip.flip = false
      rw [inCheck_mirror]
      exact prev_safe hp

theorem exits_imply_mate (a : HA_exit) (h : HB1) (g : HB2) : HA_mate :=
  fun _ u => cage_no_mate (zero_uncastled h g u) (confined a h g u)

end Checkmate.Chess.C13
