# 04 — include/Timer.hpp

**Source file:** [include/Timer.hpp](../../include/Timer.hpp)
**Complexity:** O(1) per call — all timing operations take constant time
**Role:** A lightweight utility class that wraps `std::chrono` to measure elapsed wall-clock time in milliseconds. Used in `main_routing.cpp` to print per-stage timing output.

---

## Part 0 — Prerequisites: `std::chrono`

`std::chrono` is the C++ standard library for time measurement. It lives in `<chrono>`.

Key types and functions:

| Type / Function | What it is |
|---|---|
| `std::chrono::high_resolution_clock` | Built-in clock type with the finest available tick resolution (nanoseconds on most systems) |
| `std::chrono::high_resolution_clock::now()` | Built-in static method — returns the current time as a `time_point` |
| `std::chrono::time_point<Clock>` | Built-in type — represents a specific moment in time |
| `std::chrono::duration<Rep, Period>` | Built-in type — represents a time interval; `Rep` is the numeric type, `Period` is the ratio (e.g., `std::milli` = 1/1000 of a second) |
| `.count()` | Built-in method on `duration` — returns the raw numeric value |

**Why `high_resolution_clock`?** On modern systems, this clock has nanosecond precision. For measuring pipeline stages that take fractions of a millisecond, coarser clocks like `steady_clock` or `system_clock` may not have enough resolution.

---

## Part 1 — Line-by-Line Walkthrough

```cpp
#pragma once
```
**Compiler directive (not standard but universally supported).** Tells the compiler to include this file only once per translation unit, even if it's `#include`-d multiple times. This prevents duplicate class definition errors.

```cpp
#include <chrono>
```
**Standard library header.** Brings in the entire `std::chrono` namespace containing the clock types, `time_point`, and `duration` templates.

```cpp
class Timer {
```
**User-defined class.** `Timer` is the name of our timing utility. It is not inside any namespace because it is a generic utility that does not belong specifically to the `osm::` or `algorithms::` domains.

```cpp
private:
    std::chrono::time_point<std::chrono::high_resolution_clock> start_time;
```
**User-defined member variable:** `start_time`. Its type is `std::chrono::time_point<std::chrono::high_resolution_clock>` — a built-in template type parameterized by the clock type. This stores the moment in time when the timer was started. It is `private` so external code cannot accidentally modify it.

```cpp
public:
    Timer() {
        start_time = std::chrono::high_resolution_clock::now();
    }
```
**User-defined constructor.** Runs automatically when a `Timer` object is created (`Timer t;` or `Timer t{};`). `std::chrono::high_resolution_clock::now()` is a **built-in static method** that returns the current timestamp. By capturing the time in the constructor, the timer starts automatically the instant the object is created — this is the **RAII pattern** (Resource Acquisition Is Initialization).

```cpp
    void reset() {
        start_time = std::chrono::high_resolution_clock::now();
    }
```
**User-defined method.** Resets the internal reference point to "now", allowing the same `Timer` object to be reused for multiple stages. In `main_routing.cpp`, `timer.reset()` is called between the parse stage and the A* search stage.

```cpp
    double elapsed_ms() const {
        auto end_time = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double, std::milli> elapsed = end_time - start_time;
        return elapsed.count();
    }
```
**User-defined method.** Computes the time elapsed since `start_time`.

- **`auto end_time`** — captures the current timestamp.
- **`end_time - start_time`** — the subtraction of two `time_point` values is a built-in operation that yields a `duration` object.
- **`std::chrono::duration<double, std::milli>`** — a built-in template specialization: `double` says "store the value as a floating-point number", `std::milli` says "the unit is milliseconds (1/1000 of a second)". The assignment converts the raw duration into this unit.
- **`.count()`** — built-in method that extracts the raw `double` value from the `duration`, e.g., `0.6894`.
- `const` on the method signature means it does not modify any member variables.

---

## Part 2 — Worked Example: Timing a Parse Stage

```cpp
Timer timer;                                  // start_time = T₀
OSMParser::parse(filepath, graph, nodes, mapper);   // takes ~0.69 ms
double ms = timer.elapsed_ms();               // end_time = T₁; returns T₁ - T₀ = 0.6894
std::cout << "Time: " << ms << " ms\n";      // prints: Time: 0.6894 ms

timer.reset();                                // start_time = T₁ (now at A* start)
AStarResult r = astar(graph, src, dst, h);   // takes ~0.14 ms
double astar_ms = timer.elapsed_ms();        // returns 0.1367
```

---

## Key Takeaways

| Concept | Detail |
|---|---|
| RAII Timer | Time starts automatically on construction, no explicit "start" call needed |
| `high_resolution_clock` | Best precision available; nanosecond resolution on modern hardware |
| `duration<double, std::milli>` | Converts raw ticks into human-readable milliseconds |
| `reset()` | Allows one `Timer` object to measure multiple sequential stages |
| `const` method | `elapsed_ms()` is read-only — it cannot accidentally change `start_time` |
