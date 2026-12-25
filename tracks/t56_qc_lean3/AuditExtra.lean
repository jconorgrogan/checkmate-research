import Checkmate

-- Dump exact elaborated types of all 85 Wave-3 audited theorems for word-for-word Gate-2 audit!

-- Module 8: FideLoopErasure (23)
#check @Checkmate.ChessRules.Walk.clockBound_iff_clocks
#check @Checkmate.ChessRules.Walk.clockBound_iff_maxNonFinal_and_end
#check @Checkmate.ChessRules.Walk.fide75_iff_explicit
#check @Checkmate.ChessRules.Walk.mate_precedence_at_ply_150
#check @Checkmate.ChessRules.Walk.nonFinal_150_violates_fide75
#check @Checkmate.ChessRules.Walk.repCount_le_maxRep
#check @Checkmate.ChessRules.Walk.fiveFoldOk_iff_maxRep_lt_five
#check @Checkmate.ChessRules.Walk.nodup_iff_maxRep_eq_one
#check @Checkmate.ChessRules.Walk.flatten_resetSegments
#check @Checkmate.ChessRules.Walk.disjoint_states_across_reset
#check @Checkmate.ChessRules.Walk.nodup_iff_all_resetSegments_nodup
#check @Checkmate.ChessRules.Walk.eraseAllLoops_maxNonFinalClock_le
#check @Checkmate.ChessRules.Walk.eraseAllLoops_maxClock_le
#check @Checkmate.ChessRules.Walk.eraseAllLoops_maxRep_and_segments
#check @Checkmate.ChessRules.Walk.eraseAllLoops_strictly_shorter_of_dup
#check @Checkmate.ChessRules.Walk.eraseAllLoops_fide_mate_game
#check @Checkmate.ChessRules.Walk.suffixLoopErase_properties
#check @Checkmate.ChessRules.Walk.suffixLoopErase_fiveFoldOk
#check @Checkmate.ChessRules.fide_suffix_loop_erasure_splicing
#check @Checkmate.ChessRules.fide_suffix_loop_erasure_exactRights_splicing
#check @Checkmate.ChessRules.fide_global_loop_erasure_splicing_complete
#check @Checkmate.verbatim_splice_fivefold_counterexample
#check @Checkmate.ply150_mate_precedence_witness

-- Module 9: InvariantDefense (19)
#check @Checkmate.InvariantDefense.SafetyGame.infiniteHorizonSafeAtt_of_drawExit
#check @Checkmate.InvariantDefense.SafetyGame.safeFromAtt_mono_horizon
#check @Checkmate.InvariantDefense.SafetyGame.safeFromAtt_mono_threshold
#check @Checkmate.InvariantDefense.SafetyGame.infiniteHorizonSafeAtt_mono_threshold
#check @Checkmate.InvariantDefense.SafetyGame.infiniteHorizonSafeDef_mono_threshold
#check @Checkmate.InvariantDefense.SafetyGame.strategy_sound_imp_safeFromAtt
#check @Checkmate.InvariantDefense.SafetyGame.strategy_infinite_sound_imp_safe
#check @Checkmate.InvariantDefense.SafetyGame.concreteInvariant_infinite_horizon
#check @Checkmate.InvariantDefense.SafetyGame.concretePolicyInvariant_strategy_sound
#check @Checkmate.InvariantDefense.abstract_coarsening_strengthens_adversary
#check @Checkmate.InvariantDefense.abstractBFS_infinite_horizon
#check @Checkmate.InvariantDefense.abstractBFS_stateful_strategy_sound
#check @Checkmate.InvariantDefense.opening_plus_abstractBFS_infinite_horizon_att
#check @Checkmate.InvariantDefense.opening_plus_abstractBFS_infinite_horizon_def
#check @Checkmate.InvariantDefense.mirror_transfer_safeFromAtt
#check @Checkmate.InvariantDefense.both_colors_defense_of_mirror
#check @Checkmate.InvariantDefense.threeCaptures_both_colors_infinite_horizon
#check @Checkmate.InvariantDefense.fourCaptures_both_colors_and_implies_threeCaptures
#check @Checkmate.InvariantDefense.toySafety_infinite_horizon_demo

-- Module 10: CastlingNecessity (18)
#check @Checkmate.ChessRules.Walk.isNoCastle_iff_forall_moves
#check @Checkmate.ChessRules.Walk.walk_executesCastle_iff_usedRights_ne_empty
#check @Checkmate.ChessRules.Walk.walk_not_executesCastle_iff_isNoCastle
#check @Checkmate.ChessRules.Walk.walk_executesCastle_iff_castleCount_pos
#check @Checkmate.ChessRules.Walk.walk_executesCastle_iff_hasCastlingSplit
#check @Checkmate.noCastle_descent_imp_all_n_p_equality
#check @Checkmate.sa19_imp_all_n_p_equality
#check @Checkmate.global_castling_necessity_from_stratified_noCastle
#check @Checkmate.noCastle_descent_path_castling_necessity
#check @Checkmate.sa19_path_castling_necessity
#check @Checkmate.fide_path_castling_necessity
#check @Checkmate.CoupledMateSystem.full_W_B_decompose
#check @Checkmate.CoupledMateSystem.asymmetry_reduces_to_castlingForced
#check @Checkmate.CoupledMateSystem.unmatched_implies_castlingForced
#check @Checkmate.CoupledMateSystem.full_universalPairing_iff_castlingForced_paired
#check @Checkmate.CoupledMateSystem.stratum_asymmetry_reduces_to_castlingForced
#check @Checkmate.castlingForced_nonempty_compatible_with_universalPairing
#check @Checkmate.noCastle_pairing_not_sufficient_for_full_colorEquality

-- Module 11: Partition30p13p (25)
#check @Checkmate.Partition30p13p.File.abcd_efgh_partition
#check @Checkmate.Partition30p13p.File.abcd_efgh_disjoint
#check @Checkmate.Partition30p13p.Shape13.allValid_length
#check @Checkmate.Partition30p13p.Shape13.allValid_nodup
#check @Checkmate.Partition30p13p.Shape13.mem_allValid_iff
#check @Checkmate.Partition30p13p.homeClassA_count
#check @Checkmate.Partition30p13p.homeClassB_count
#check @Checkmate.Partition30p13p.homeClassA_disjoint_B
#check @Checkmate.Partition30p13p.homeShapes_derived_count
#check @Checkmate.Partition30p13p.all54_valid_and_nodup
#check @Checkmate.Partition30p13p.all54_entries_consistent
#check @Checkmate.Partition30p13p.homeShapes54_eq_derived
#check @Checkmate.Partition30p13p.interruption_shape_partition
#check @Checkmate.Partition30p13p.interruption_branch_partition
#check @Checkmate.Partition30p13p.fiftyFour_shape_exact_decompositions
#check @Checkmate.Partition30p13p.layout_ceiling_accounting
#check @Checkmate.Partition30p13p.flagship_abd_exact
#check @Checkmate.Partition30p13p.quadrant_partition_exhaustive_disjoint
#check @Checkmate.Partition30p13p.every_30p13p_history_in_54_shapes
#check @Checkmate.Partition30p13p.quadrant_shape_membership
#check @Checkmate.Partition30p13p.exclusive_shape_quadrant_forcing
#check @Checkmate.Partition30p13p.four_quadrant_closure_imp_full_30p13p_closure
#check @Checkmate.Partition30p13p.partial_quadrant_eliminations
#check @Checkmate.Partition30p13p.four_quadrant_closure_imp_30p13p_colorEquality
#check @Checkmate.Partition30p13p.q3_q4_exact_ledger_identities

-- Also check axioms on EVERY remaining public theorem in Wave 3 not listed in AxiomCheck.lean!
#print axioms Checkmate.listMax_nil
#print axioms Checkmate.listMax_cons
#print axioms Checkmate.le_listMax_of_mem
#print axioms Checkmate.listMax_le_iff
#print axioms Checkmate.listMax_append
#print axioms Checkmate.ChessRules.Walk.clocks_eq_nonFinalClocks_append_endClock
#print axioms Checkmate.ChessRules.Walk.maxClock_eq_max_nonFinal_end
#print axioms Checkmate.ChessRules.Walk.nonFinalClocks_append
#print axioms Checkmate.ChessRules.Walk.maxNonFinalClock_append
#print axioms Checkmate.ChessRules.Walk.maxNonFinalClock_mono
#print axioms Checkmate.ChessRules.Walk.maxClock_mono
#print axioms Checkmate.ChessRules.Walk.maxNonFinalClock_mirror
#print axioms Checkmate.ChessRules.Walk.castStart_maxNonFinalClock
#print axioms Checkmate.ChessRules.Walk.castStart_endClock_fide
#print axioms Checkmate.ChessRules.Walk.castStart_length
#print axioms Checkmate.ChessRules.Walk.castStart_states
#print axioms Checkmate.ChessRules.Walk.length_mirror
#print axioms Checkmate.ChessRules.Walk.maxRep_le_iff
#print axioms Checkmate.ChessRules.Walk.maxRep_pos
#print axioms Checkmate.ChessRules.Walk.nodup_iff_maxRep_le_one
#print axioms Checkmate.ChessRules.Walk.maxRep_mirror
#print axioms Checkmate.ChessRules.Walk.castStart_maxRep
#print axioms Checkmate.ChessRules.Walk.resetSegments_ne_nil
#print axioms Checkmate.ChessRules.Walk.progress_bounds_of_mem_states
#print axioms Checkmate.ChessRules.Walk.resetSegments_all_nonempty
#print axioms Checkmate.ChessRules.Walk.maxNonFinalClock_le_cons
#print axioms Checkmate.ChessRules.Walk.splitAtMem_maxNonFinalClock_le
#print axioms Checkmate.ChessRules.FIDEMateGame.mirror_length
#print axioms Checkmate.ChessRules.FIDEMateGame.mirror_maxRep
#print axioms Checkmate.DemoPlace.mirror_invol
#print axioms Checkmate.DemoMove.mirror_invol
#print axioms Checkmate.ChainPlace.mirror_invol
#print axioms Checkmate.ChainMove.mirror_invol
#print axioms Checkmate.InvariantDefense.SafetyGame.not_isDefeat_of_drawExit
#print axioms Checkmate.InvariantDefense.SafetyGame.not_isDefeat_of_defStep
#print axioms Checkmate.InvariantDefense.SafetyGame.drawExit_att_closed
#print axioms Checkmate.InvariantDefense.SafetyGame.drawExit_def_closed
#print axioms Checkmate.InvariantDefense.SafetyGame.drawExit_mono
#print axioms Checkmate.InvariantDefense.SafetyGame.isDefeat_anti
#print axioms Checkmate.InvariantDefense.SafetyGame.infiniteHorizonSafeDef_of_drawExit
#print axioms Checkmate.ChessRules.isCastlingMoveB_eq_true_iff
#print axioms Checkmate.ChessRules.Walk.moves_append
#print axioms Checkmate.Partition30p13p.length_flatMap_eq_sum
#print axioms Checkmate.Partition30p13p.filter_flatMap
#print axioms Checkmate.Partition30p13p.nodup_flatMap_of_disjoint
#print axioms Checkmate.Partition30p13p.File.eqB_eq_true_iff
#print axioms Checkmate.Partition30p13p.File.all_complete
#print axioms Checkmate.Partition30p13p.File.all_nodup
#print axioms Checkmate.Partition30p13p.Shape13.eqB_eq_true_iff
#print axioms Checkmate.Partition30p13p.Shape13.memB_eq_true_iff
#print axioms Checkmate.Partition30p13p.Shape13.nodup_of_nodupB
#print axioms Checkmate.Partition30p13p.Shape13.allEmptyPairs_nodup
#print axioms Checkmate.Partition30p13p.Shape13.allValid_all_valid
#print axioms Checkmate.Partition30p13p.Shape13.mem_allEmptyPairs_iff
