import Mm.CapTen.Challenge
import Mathlib.Algebra.BigOperators.Ring.Finset
import Mathlib.Algebra.Order.BigOperators.Group.Finset
import Mathlib.Tactic.NormNum

namespace CapTen

open scoped BigOperators

private theorem residue_ne_two (k : ℕ) (c : Fin 10 → ℕ) (hp : Pencil k c) :
    k % 3 ≠ 2 := by
  intro hmod
  have lower (i : Fin 10) : 2 ≤ c i := by
    have hi := hp.residues i
    omega
  have total : 20 ≤ ∑ i, c i := by
    calc
      20 = ∑ _i : Fin 10, (2 : ℕ) := by norm_num
      _ ≤ ∑ i, c i := Finset.sum_le_sum fun i _ => lower i
  have htotal := hp.total
  have hsize := hp.max_size
  omega

theorem nonExceptional : NonExceptional := by
  intro k c hp
  have hm := residue_ne_two k c hp
  refine ⟨?_, ?_, ?_⟩
  · intro h
    exact hm (by simp [h])
  · intro h
    exact hm (by simp [h])
  · intro i h
    apply hm
    simpa [h] using (hp.residues i).symm

private theorem allowed_sizes (k : ℕ) (c : Fin 10 → ℕ) (hp : Pencil k c) :
    k = 9 ∨ k = 10 ∨ k = 12 ∨ k = 13 := by
  obtain ⟨hne8, hne11, _⟩ := nonExceptional k c hp
  have hlo := hp.min_size
  have hhi := hp.max_size
  omega

private theorem cost_mod_zero (c : Fin 10 → ℕ) (hcap : ∀ i, c i ≤ 4)
    (hmod : ∀ i, c i % 3 = 0) : localCost c = ∑ i, c i := by
  unfold localCost
  apply Finset.sum_congr rfl
  intro i _
  have hm := hmod i
  have hb := hcap i
  have hv : c i = 0 ∨ c i = 3 := by omega
  rcases hv with hv | hv <;> rw [hv] <;> decide

private theorem cost_mod_one (c : Fin 10 → ℕ) (hcap : ∀ i, c i ≤ 4)
    (hmod : ∀ i, c i % 3 = 1) : localCost c + 20 = 2 * (∑ i, c i) := by
  calc
    localCost c + 20 = ∑ i : Fin 10, ((c i).choose 2 + 2) := by
      simp [localCost, Finset.sum_add_distrib]
    _ = ∑ i : Fin 10, 2 * c i := by
      apply Finset.sum_congr rfl
      intro i _
      have hm := hmod i
      have hb := hcap i
      have hv : c i = 1 ∨ c i = 4 := by omega
      rcases hv with hv | hv <;> rw [hv] <;> decide
    _ = 2 * (∑ i, c i) := by rw [Finset.mul_sum]

theorem localCosts : LocalCosts := by
  intro k c hp hcap
  rcases allowed_sizes k c hp with rfl | rfl | rfl | rfl
  · have eq := cost_mod_zero c hcap hp.residues
    rw [eq, hp.total]
    decide
  · have eq := cost_mod_one c hcap hp.residues
    rw [hp.total] at eq
    have target : costAt 10 = 0 := by decide
    omega
  · have eq := cost_mod_zero c hcap hp.residues
    rw [eq, hp.total]
    decide
  · have eq := cost_mod_one c hcap hp.residues
    rw [hp.total] at eq
    have target : costAt 13 = 24 := by decide
    omega

theorem countBound : CountBound := by
  intro n₉ n₁₀ n₁₂ n₁₃ total first second
  omega

private theorem weighted_count (k : Fin 127 → ℕ) (n w : ℕ) :
    (∑ x : Fin 127, if k x = n then w else 0) = w * countAt k n := by
  unfold countAt
  rw [← Finset.sum_filter]
  simp [Nat.mul_comm]

private theorem count_partition (k : Fin 127 → ℕ) (c : Fin 127 → Fin 10 → ℕ)
    (hp : ∀ x, Pencil (k x) (c x)) :
    countAt k 9 + countAt k 10 + countAt k 12 + countAt k 13 = 127 := by
  calc
    countAt k 9 + countAt k 10 + countAt k 12 + countAt k 13 =
        ∑ x : Fin 127, ((if k x = 9 then 1 else 0) + (if k x = 10 then 1 else 0) +
          (if k x = 12 then 1 else 0) + (if k x = 13 then 1 else 0)) := by
      simp only [Finset.sum_add_distrib, weighted_count, one_mul]
    _ = ∑ _x : Fin 127, (1 : ℕ) := by
      apply Finset.sum_congr rfl
      intro x _
      rcases allowed_sizes (k x) (c x) (hp x) with h | h | h | h <;> simp [h]
    _ = 127 := by simp

theorem globalBound : GlobalBound := by
  intro k c hp hcap hfirst hsecond
  have eq : totalCost c = 6 * countAt k 9 + 18 * countAt k 12 + 24 * countAt k 13 := by
    calc
      totalCost c = ∑ x, costAt (k x) :=
        Finset.sum_congr rfl fun x _ => localCosts (k x) (c x) (hp x) (hcap x)
      _ = _ := by simp only [costAt, Finset.sum_add_distrib, weighted_count]
  rw [eq]
  exact countBound _ _ _ _ (count_partition k c hp) hfirst hsecond

theorem impossible : Impossible := by
  intro k c hp hcap hfirst hsecond hdemand
  have hbound := globalBound k c hp hcap hfirst hsecond
  omega

#print axioms nonExceptional
#print axioms localCosts
#print axioms countBound
#print axioms globalBound
#print axioms impossible

end CapTen
