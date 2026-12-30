import Mm.PairCenters.Challenge
import Mathlib.Algebra.BigOperators.Ring.Finset
import Mathlib.Algebra.Order.BigOperators.Group.Finset
import Mathlib.Tactic.NormNum
import Mathlib.Tactic.Ring

open scoped BigOperators

namespace PairCenters

private theorem saturation (x : Fin 157 → ℕ) (centers : ℕ)
    (hbound : ∀ p, x p ≤ 12) (hfirst : (∑ p, x p) = 12 * centers)
    (hsecond : (∑ p, x p * x p) = 144 * centers) :
    (∀ p, x p = 0 ∨ x p = 12) ∧ ((Finset.univ.filter fun p => x p = 12).card = centers) := by
  have hupper : (∑ p, 12 * x p) = 144 * centers := by
    rw [← Finset.mul_sum, hfirst]
    ring
  have hvalues (p : Fin 157) : x p = 0 ∨ x p = 12 := by
    by_contra! hp
    have hxpos : 0 < x p := Nat.pos_of_ne_zero hp.1
    have hxlt : x p < 12 := lt_of_le_of_ne (hbound p) hp.2
    have hstrict : (∑ p, x p * x p) < ∑ p, 12 * x p := by
      refine Finset.sum_lt_sum (fun q _ => Nat.mul_le_mul_right (x q) (hbound q)) ?_
      exact ⟨p, Finset.mem_univ p, Nat.mul_lt_mul_of_pos_right hxlt hxpos⟩
    rw [hsecond, hupper] at hstrict
    exact (lt_irrefl _ hstrict)
  refine ⟨hvalues, ?_⟩
  let upper := Finset.univ.filter fun p => x p = 12
  have hindicator :
      (∑ p, x p) = ∑ p, if x p = 12 then 12 else 0 := by
    refine Finset.sum_congr rfl (fun p _ => ?_)
    rcases hvalues p with hp | hp <;> simp [hp]
  change upper.card = centers
  have hcount : (∑ _p ∈ upper, (12 : ℕ)) = 12 * centers := by
    dsimp only [upper]
    rw [Finset.sum_filter, ← hindicator]
    exact hfirst
  simp only [Finset.sum_const, Nat.nsmul_eq_mul] at hcount
  omega

private theorem saturation_shifted (m x : Fin 157 → ℕ) (base centers : ℕ)
    (hshift : ∀ p, m p = x p + base) (hbound : ∀ p, x p ≤ 12)
    (hfirst : (∑ p, x p) = 12 * centers) (hsecond : (∑ p, x p * x p) = 144 * centers) :
    (∀ p, m p = base ∨ m p = 12 + base) ∧
      ((Finset.univ.filter fun p => m p = 12 + base).card = centers) := by
  obtain ⟨hvalues, hcount⟩ := saturation x centers hbound hfirst hsecond
  refine ⟨fun p => ?_, ?_⟩
  · rw [hshift p]
    rcases hvalues p with hp | hp <;> simp [hp]
  · have hfilter : (Finset.univ.filter fun p => m p = 12 + base) =
        (Finset.univ.filter fun p => x p = 12) := by
      ext p
      simp [hshift p]
    rw [hfilter, hcount]

theorem opposite_pair : OppositePair := by
  intro m hbound hmod hfirst hsecond
  let x : Fin 157 → ℕ := fun p => m p - 2
  have hshift (p : Fin 157) : m p = x p + 2 := by
    have hp := hmod p
    dsimp [x]
    omega
  have hxbound (p : Fin 157) : x p ≤ 12 := by
    have hp := hbound p
    dsimp [x]
    omega
  have hxfirst : (∑ p, x p) = 24 := by
    have hsum : (∑ p, (x p + 2)) = 338 := by simpa only [← hshift] using hfirst
    rw [Finset.sum_add_distrib] at hsum
    have hconst : (∑ _p : Fin 157, (2 : ℕ)) = 314 := by norm_num
    omega
  have hxsecond : (∑ p, x p * x p) = 288 := by
    have hterm (p : Fin 157) : m p * (m p - 1) = x p * x p + 3 * x p + 2 := by
      have hpred : m p - 1 = x p + 1 := by rw [hshift p]; omega
      rw [hpred, hshift p]
      ring
    simp_rw [hterm] at hsecond
    rw [Finset.sum_add_distrib, Finset.sum_add_distrib, ← Finset.mul_sum, hxfirst] at hsecond
    have hconst : (∑ _p : Fin 157, (2 : ℕ)) = 314 := by norm_num
    omega
  exact saturation_shifted m x 2 2 hshift hxbound hxfirst hxsecond

theorem zero_coordinate : ZeroCoordinate := by
  intro c hbound hmod hfirst hsecond
  let x : Fin 157 → ℕ := fun p => c p - 1
  have hshift (p : Fin 157) : c p = x p + 1 := by
    have hp := hmod p
    dsimp [x]
    omega
  have hxbound (p : Fin 157) : x p ≤ 12 := by
    have hp := hbound p
    dsimp [x]
    omega
  have hxfirst : (∑ p, x p) = 12 := by
    have hsum : (∑ p, (x p + 1)) = 169 := by simpa only [← hshift] using hfirst
    rw [Finset.sum_add_distrib] at hsum
    have hconst : (∑ _p : Fin 157, (1 : ℕ)) = 157 := by norm_num
    omega
  have hxsecond : (∑ p, x p * x p) = 144 := by
    have hterm (p : Fin 157) : c p * (c p - 1) = x p * x p + x p := by
      have hpred : c p - 1 = x p := rfl
      rw [hpred, hshift p]
      ring
    simp_rw [hterm] at hsecond
    rw [Finset.sum_add_distrib, hxfirst] at hsecond
    omega
  exact saturation_shifted c x 1 1 hshift hxbound hxfirst hxsecond

#print axioms opposite_pair
#print axioms zero_coordinate

end PairCenters
