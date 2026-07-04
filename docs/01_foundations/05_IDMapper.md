# 05 — include/osm/IDMapper.hpp

**Source file:** [include/osm/IDMapper.hpp](../../include/osm/IDMapper.hpp)
**Complexity:** All public methods are O(1) average case
**Role:** Solves the core memory problem of working with OSM data. Converts sparse, unpredictable 64-bit OSM node IDs into compact, sequential integers (0, 1, 2, …) that can safely be used as array indices.

---

## Part 0 — Prerequisites

### The Problem: Why 64-bit IDs Cannot Be Array Indices

OpenStreetMap assigns each node a globally unique 64-bit integer ID. Real-world examples:

```text
OSM ID: 4,294,967,296   (Node near London)
OSM ID: 7,823,641,092   (Node in Mumbai)
OSM ID: 9,000,000,001   (Node in Tokyo)
```

If you tried to use these directly as array indices:
```cpp
GeoNode nodes[9000000001]; // Would require ~72 GB of RAM. Infeasible!
```

### The Solution: Dense Re-indexing

As we encounter each OSM ID for the first time during parsing, we assign it the **next available integer** (0, 1, 2, …):

```text
First seen: OSM 4294967296 → Dense ID 0
Second seen: OSM 7823641092 → Dense ID 1
Third seen: OSM 9000000001 → Dense ID 2
```

Now `nodes[0]`, `nodes[1]`, `nodes[2]` is perfectly safe — O(N) memory for N nodes.

### `std::unordered_map` vs `std::map`

| | `std::unordered_map` | `std::map` |
|---|---|---|
| Structure | Hash table | Red-black BST |
| Lookup | O(1) average | O(log N) |
| Insert | O(1) average | O(log N) |
| Iteration order | Undefined | Sorted by key |
| Use here | ✅ Yes — speed matters during parsing | ❌ Slower |

---

## Part 1 — Line-by-Line Walkthrough

```cpp
#pragma once
#include <unordered_map>
#include <vector>
#include <stdexcept>
```
Standard library includes: `unordered_map` for O(1) hash map, `vector` for the reverse lookup array, `stdexcept` for `std::out_of_range`.

```cpp
namespace osm {
```
**User-defined namespace.** All OSM-specific code lives in the `osm::` namespace to avoid name collisions with other libraries. The closing `} // namespace osm` appears at the end of the file.

```cpp
class IDMapper {
    std::unordered_map<long long, int> osm_to_dense_;
    std::vector<long long>             dense_to_osm_;
    int                                next_id_ = 0;
```
Three **user-defined private member variables**:
- `osm_to_dense_` — maps OSM ID (64-bit `long long`) → dense ID (`int`). Used during parsing to look up or assign dense IDs.
- `dense_to_osm_` — the reverse map: index with a dense ID, get the OSM ID. Stored as a `vector` for O(1) random access.
- `next_id_` — a counter that starts at 0 and increments each time a new OSM ID is registered. Trailing underscore `_` is a convention marking private member variables.

```cpp
    int getOrCreate(long long osm_id) {
        auto it = osm_to_dense_.find(osm_id);
```
**User-defined method.** `find()` is a **built-in method** of `std::unordered_map` — it returns an iterator to the found element, or `osm_to_dense_.end()` if not found. `auto` lets the compiler deduce the iterator type automatically (it would be `std::unordered_map<long long,int>::iterator`).

```cpp
        if (it != osm_to_dense_.end()) {
            return it->second;
        }
```
If the OSM ID was already registered, `it` points to the key-value pair. `it->second` is the **built-in way to access the value** in a map pair (`.first` is the key, `.second` is the value). We return the existing dense ID immediately without creating a new one.

```cpp
        int dense_id = next_id_++;
        osm_to_dense_[osm_id] = dense_id;
        dense_to_osm_.push_back(osm_id);
        return dense_id;
```
If the OSM ID is new:
- **`next_id_++`** — post-increment: assigns `next_id_`'s current value to `dense_id`, then increments `next_id_`. If `next_id_` was 3, `dense_id` becomes 3 and `next_id_` becomes 4.
- **`osm_to_dense_[osm_id] = dense_id`** — inserts into the hash map (built-in `operator[]` on `unordered_map`).
- **`dense_to_osm_.push_back(osm_id)`** — appends to the vector (built-in method). Since dense IDs are 0, 1, 2… and we always append in order, `dense_to_osm_[dense_id]` will always correctly give back the original OSM ID.

```cpp
    int getDense(long long osm_id) const {
        auto it = osm_to_dense_.find(osm_id);
        if (it != osm_to_dense_.end()) {
            return it->second;
        }
        throw std::out_of_range("OSM ID not registered in IDMapper.");
    }
```
**User-defined method.** Unlike `getOrCreate`, this method throws if the ID doesn't exist. `const` after the parameter list signals this method does not mutate any member variables. `std::out_of_range` is a **built-in exception** from `<stdexcept>`.

```cpp
    long long getOSM(int dense_id) const {
        if (dense_id < 0 || dense_id >= static_cast<int>(dense_to_osm_.size())) {
            throw std::out_of_range("Dense ID out of range in IDMapper.");
        }
        return dense_to_osm_[dense_id];
    }
```
**User-defined method.** The bounds check `dense_id < 0 || dense_id >= size()` prevents undefined behavior. `static_cast<int>` converts the `size_t` (unsigned) return of `.size()` to `int` for safe comparison with the signed `dense_id`. `dense_to_osm_[dense_id]` is O(1) vector random access.

---

## Part 2 — Worked Example: Step-by-Step State Trace

Parsing the first two ways of `sample.osm`:

```text
Initial state:
  osm_to_dense_ = {}
  dense_to_osm_ = []
  next_id_ = 0

getOrCreate(1001):
  → not found in map
  → dense_id = 0 (next_id_ becomes 1)
  → osm_to_dense_ = {1001: 0}
  → dense_to_osm_ = [1001]
  → returns 0

getOrCreate(1002):
  → not found
  → dense_id = 1 (next_id_ becomes 2)
  → osm_to_dense_ = {1001: 0, 1002: 1}
  → dense_to_osm_ = [1001, 1002]
  → returns 1

getOrCreate(1001):  ← same ID seen again!
  → FOUND at iterator → returns 0 immediately
  → state unchanged
```

---

## Key Takeaways

| Method | Complexity | Behaviour |
|---|---|---|
| `getOrCreate` | O(1) avg | Creates mapping if new; returns existing if seen before |
| `getDense` | O(1) avg | Lookup only; throws if not registered |
| `getOSM` | O(1) | Reverse lookup; throws if out of range |
| `size` | O(1) | Returns `next_id_` — total unique IDs registered |
| `contains` | O(1) avg | Read-only existence check; no throw |
