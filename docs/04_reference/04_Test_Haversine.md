# 04 — tests/osm/test_haversine.cpp

**Source file:** [tests/osm/test_haversine.cpp](../../tests/osm/test_haversine.cpp)
**Role:** Unit tests for the Haversine distance formula, using real-world geographic benchmarks to verify correctness.

---

## Part 0 — New GoogleTest Macro

| Macro | Meaning |
|---|---|
| `EXPECT_NEAR(a, b, tolerance)` | Passes if `|a - b| <= tolerance`. Used for floating-point comparisons where exact equality is unreasonable. |
| `EXPECT_DOUBLE_EQ(a, b)` | Strict floating-point equality (within 4 ULPs — units in the last place). |
| `EXPECT_GE(a, b)` | Passes if `a >= b` |
| `EXPECT_GT(a, b)` | Passes if `a > b` |
| `EXPECT_LT(a, b)` | Passes if `a < b` |

---

## Part 1 — Test-by-Test Walkthrough

### TC1: `Haversine.LondonToParis`
```cpp
double d = haversine::distance(51.5074, -0.1278, 48.8566, 2.3522);
EXPECT_NEAR(d, 341.0, 5.0);
```
**What it tests:** A real-world benchmark (London to Paris ≈ 341 km). The 5.0 km tolerance accounts for the difference between the Haversine sphere approximation and Earth's actual ellipsoidal shape. This is the "ground truth" test — if Haversine gets London-Paris wrong, something is fundamentally broken.

### TC2: `Haversine.SamePoint`
```cpp
double d = haversine::distance(22.3149, 87.3105, 22.3149, 87.3105);
EXPECT_DOUBLE_EQ(d, 0.0);
```
**What it tests:** The trivial case — zero distance between identical points. When `Δlat=0` and `Δlon=0`, the formula should yield exactly 0. `EXPECT_DOUBLE_EQ` checks this without floating-point tolerance (the math produces exactly 0.0 in this case).

### TC3: `Haversine.IsSymmetric`
```cpp
double d1 = haversine::distance(22.3149, 87.3105, 22.3200, 87.3150);
double d2 = haversine::distance(22.3200, 87.3150, 22.3149, 87.3105);
EXPECT_DOUBLE_EQ(d1, d2);
```
**What it tests:** The distance function is symmetric (commutative): `distance(A, B) == distance(B, A)`. This is a mathematical property of the formula. If it fails, there is an argument-ordering bug in the implementation.

### TC4: `Haversine.AlwaysNonNegative`
```cpp
EXPECT_GE(haversine::distance(0, 0, -10, -10), 0.0);
```
**What it tests:** Distance is always ≥ 0, even for points in the southern hemisphere (negative latitude). Since the formula computes squares and `sqrt`, the result is always non-negative.

### TC5: `Haversine.CampusScaleDistance`
```cpp
double d = haversine::distance(22.3149, 87.3105, 22.3194, 87.3098);
EXPECT_GT(d, 0.4);
EXPECT_LT(d, 0.7);
```
**What it tests:** Two points about 500 metres apart on the IIT KGP campus. Verifies the formula works correctly at the small scales relevant to our routing engine. The `[0.4, 0.7]` range bounds the realistic answer given the coordinates.

---

## Key Takeaways

| Test | Property Verified |
|---|---|
| TC1 | Real-world accuracy against known benchmark |
| TC2 | Same-point edge case = exactly 0 |
| TC3 | Mathematical symmetry |
| TC4 | Output is always non-negative |
| TC5 | Correct at city/campus scale |
