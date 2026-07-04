# 03 — tests/osm/test_idmapper.cpp

**Source file:** [tests/osm/test_idmapper.cpp](../../tests/osm/test_idmapper.cpp)
**Role:** Unit tests for `IDMapper`, verifying the core ID compression invariants: dense IDs start at 0, are stable, are unique per OSM ID, support round-trip lookup, and count correctly.

---

## Part 0 — GoogleTest Macros Used

| Macro | Meaning |
|---|---|
| `EXPECT_EQ(a, b)` | a must equal b |
| `EXPECT_NE(a, b)` | a must NOT equal b |

`9999999999LL` — the `LL` suffix forces the integer literal to be `long long` (64-bit), not `int` (32-bit). Without it, `9999999999` would overflow a 32-bit integer.

---

## Part 1 — Test-by-Test Walkthrough

### TC1: `IDMapper.FirstIDIsZero`
```cpp
IDMapper m;
EXPECT_EQ(m.getOrCreate(9999999999LL), 0);
```
**What it tests:** The very first ID registered always gets dense ID 0 (the counter starts at 0). This ensures the dense IDs form a 0-indexed sequence compatible with vector indexing.

### TC2: `IDMapper.SameIDReturnsSameDense`
```cpp
int first  = m.getOrCreate(123456789LL);
int second = m.getOrCreate(123456789LL);
EXPECT_EQ(first, second);
```
**What it tests:** Idempotency — calling `getOrCreate` multiple times with the same OSM ID must return the *same* dense ID every time. This is crucial during parsing where the same node ID may appear in multiple ways.

### TC3: `IDMapper.DifferentIDsGetDifferentDense`
```cpp
int a = m.getOrCreate(111LL);
int b = m.getOrCreate(222LL);
EXPECT_NE(a, b);
```
**What it tests:** Injectivity — two different OSM IDs must map to two different dense IDs. If they shared a dense ID, graph edges would be incorrectly merged.

### TC4: `IDMapper.RoundTrip`
```cpp
long long original = 4294967296LL;  // 2^32 — larger than max int!
int dense = m.getOrCreate(original);
EXPECT_EQ(m.getOSM(dense), original);
```
**What it tests:** The reverse mapping. `getOSM(getOrCreate(id))` must return the original OSM ID. `4294967296` (2^32) is specifically chosen because it doesn't fit in a 32-bit int, proving that 64-bit IDs are handled correctly.

### TC5: `IDMapper.SizeTracksCorrectly`
```cpp
m.getOrCreate(1LL);
m.getOrCreate(2LL);
m.getOrCreate(1LL);  // duplicate
EXPECT_EQ(m.size(), 2);
```
**What it tests:** That `size()` counts unique OSM IDs, not total calls. The duplicate `1LL` should not increment the counter.

---

## Key Takeaways

| Test | Invariant Verified |
|---|---|
| TC1 | Dense IDs start at 0 |
| TC2 | Same input → same output (idempotent) |
| TC3 | Different inputs → different outputs (injective) |
| TC4 | Correct round-trip: `getOSM(getOrCreate(id)) == id` |
| TC5 | `size()` counts unique IDs, not total insertions |
