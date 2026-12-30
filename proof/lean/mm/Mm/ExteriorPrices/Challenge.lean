import Mathlib.Algebra.BigOperators.Ring.Finset
import Mathlib.Algebra.Order.BigOperators.Group.Finset
import Mathlib.Data.Int.Basic

namespace ExteriorPrices

variable {P M F : Type*}

/-- An integer price on menu entries and its ambient incidence budget. -/
structure Step (M : Type*) where
  score : M → ℤ
  budget : ℤ

def trim (menu : Finset M) (step : Step M) : Finset M :=
  menu.filter fun m => step.score m ≤ step.budget

def retained (menu : Finset M) (steps : List (Step M)) : Finset M :=
  match steps with
  | [] => menu
  | step :: rest => retained (trim menu step) rest

def checked (menu : Finset M) (steps : List (Step M)) : Prop :=
  match steps with
  | [] => True
  | step :: rest =>
      (∀ m ∈ menu, 0 ≤ step.score m) ∧ checked (trim menu step) rest

/-- Every actual choice survives every step, and each checked budget is nonnegative. -/
def Preservation (points : Finset P) (choice : P → M)
    (menu : Finset M) (steps : List (Step M)) : Prop :=
  (∀ p ∈ points, choice p ∈ menu) →
  checked menu steps →
  (∀ step ∈ steps, (∑ p ∈ points, step.score (choice p)) = step.budget) →
  (∀ p ∈ points, choice p ∈ retained menu steps) ∧
  (∀ step ∈ steps, 0 ≤ step.budget)

/-- Use a constant feature of value one for the price on the number of points. -/
def featureScore (features : Finset F) (price : F → ℤ)
    (feature : M → F → ℤ) (entry : M) : ℤ :=
  ∑ f ∈ features, price f * feature entry f

def featureBudget (features : Finset F) (price count : F → ℤ) : ℤ :=
  ∑ f ∈ features, price f * count f

end ExteriorPrices
