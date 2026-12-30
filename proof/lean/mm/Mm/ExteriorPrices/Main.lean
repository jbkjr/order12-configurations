import Mm.ExteriorPrices.Challenge

namespace ExteriorPrices

variable {P M F : Type*}

private theorem one_step {points : Finset P} {choice : P → M}
    {menu : Finset M} {step : Step M}
    (inMenu : ∀ p ∈ points, choice p ∈ menu)
    (nonnegative : ∀ m ∈ menu, 0 ≤ step.score m)
    (total : (∑ p ∈ points, step.score (choice p)) = step.budget) :
    (∀ p ∈ points, choice p ∈ trim menu step) ∧ 0 ≤ step.budget := by
  have pointwise : ∀ p ∈ points, 0 ≤ step.score (choice p) :=
    fun p hp => nonnegative (choice p) (inMenu p hp)
  constructor
  · intro p hp
    refine Finset.mem_filter.mpr ⟨inMenu p hp, ?_⟩
    rw [← total]
    exact Finset.single_le_sum (f := fun q => step.score (choice q)) pointwise hp
  · rw [← total]
    exact Finset.sum_nonneg pointwise

theorem preserve (points : Finset P) (choice : P → M)
    (menu : Finset M) (steps : List (Step M)) :
    Preservation points choice menu steps := by
  induction steps generalizing menu with
  | nil =>
      intro inMenu _ _
      exact ⟨inMenu, by simp⟩
  | cons step rest ih =>
      intro inMenu passes totals
      change (∀ m ∈ menu, 0 ≤ step.score m) ∧ checked (trim menu step) rest at passes
      have current := one_step inMenu passes.1 (totals step List.mem_cons_self)
      have remaining := ih (trim menu step) current.1 passes.2
        (fun price hp => totals price (List.mem_cons_of_mem step hp))
      refine ⟨remaining.1, ?_⟩
      intro price hp
      rcases List.mem_cons.mp hp with rfl | hp
      · exact current.2
      · exact remaining.2 price hp

theorem no_negative_budget {points : Finset P} {choice : P → M}
    {menu : Finset M} {steps : List (Step M)} {final : Step M}
    (inMenu : ∀ p ∈ points, choice p ∈ menu)
    (passes : checked menu steps)
    (totals : ∀ step ∈ steps, (∑ p ∈ points, step.score (choice p)) = step.budget)
    (finalChecked : final ∈ steps) (negative : final.budget < 0) : False :=
  (not_lt_of_ge ((preserve points choice menu steps inMenu passes totals).2 final finalChecked))
    negative

theorem feature_total (points : Finset P) (choice : P → M)
    (features : Finset F) (price count : F → ℤ) (feature : M → F → ℤ)
    (counts : ∀ f ∈ features, (∑ p ∈ points, feature (choice p) f) = count f) :
    (∑ p ∈ points, featureScore features price feature (choice p)) =
      featureBudget features price count := by
  unfold featureScore featureBudget
  rw [Finset.sum_comm]
  exact Finset.sum_congr rfl fun f hf => by rw [← Finset.mul_sum, counts f hf]

#print axioms preserve
#print axioms no_negative_budget
#print axioms feature_total

end ExteriorPrices
