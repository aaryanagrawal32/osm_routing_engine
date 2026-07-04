# Main Routing Deep Dive: CLI Args, Filesystem, and Lambdas

This document explains the advanced C++ concepts used in `apps/routing/main_routing.cpp` in detail.

---

## 1. Command-Line Arguments: `int main(int argc, char* argv[])`

### What is it?
Normally, when you write simple C++ programs, you use `int main() { ... }` with no arguments. However, the operating system actually allows you to pass data to a program the exact moment you start it from the terminal. 

To receive this data, you must define `main` with two parameters:
- **`argc` (Argument Count):** An integer representing the number of arguments passed.
- **`argv` (Argument Vector):** An array of C-style strings (`char*`) containing the actual arguments.

### Why do we use it in this project?
When we run our router, we type this in the terminal:
```bash
./osm_router data/sample.osm 1001 1008
```
Behind the scenes, the operating system splits this command by spaces and passes it to `main`:
- `argc` = 4
- `argv[0]` = `"./osm_router"` *(The name of the program is always the first argument!)*
- `argv[1]` = `"data/sample.osm"`
- `argv[2]` = `"1001"`
- `argv[3]` = `"1008"`

This allows us to run the program for different files and different nodes *without having to recompile the code*. 

### What else can we pass?
You can pass anything! Flags (like `--verbose`), file paths, numbers, or configuration strings. It is up to you to parse `argv` (we used `std::stoll` to convert the string `"1001"` into a `long long` integer).

### If we didn't use CLI arguments, what are the alternatives?
If we used `int main()`, we would have to get the inputs in one of three ways:
1. **Interactive Prompt (`std::cin`):**
   ```cpp
   std::cout << "Enter OSM file path: ";
   std::cin >> filepath;
   ```
   *Drawback:* This requires a human to type the input every time. You can't easily automate it in a script.
2. **Hardcoding:**
   ```cpp
   std::string filepath = "data/sample.osm";
   ```
   *Drawback:* You have to change the code and recompile every time you want to route a different file.
3. **Reading a Config File:**
   The program could always look for a file named `config.json` and read the inputs from there.

---

## 2. File Paths and `std::filesystem`

### What is `std::filesystem`?
Introduced in C++17, `<filesystem>` is a standard library for manipulating files and directories across all operating systems (Windows, Mac, Linux). Before C++17, creating a folder on Windows required `#include <windows.h>` and calling `CreateDirectory()`, while Linux required `<sys/stat.h>` and `mkdir()`. `std::filesystem` unified this.

### `std::filesystem::create_directories("output")`
This function does exactly what it says: it creates a folder named `output`.
- If the folder already exists, it silently does nothing (no error).
- If you ask for `"output/routes/january"`, it will create all three nested folders at once.

### Absolute vs Relative Paths
Why do we pass `"data/sample.osm"` instead of `"C:\Users\Aaryan\Desktop\Projects\DSA\OSM_routing_engine\data\sample.osm"`?

- **Absolute Path:** The full path starting from the root of the hard drive (`C:\...`).
- **Relative Path:** A path starting from your **Current Working Directory** (the folder your terminal is in when you run the command).

We use relative paths because it makes the program **portable**. If you zip this project and send it to your friend, their computer won't have a `C:\Users\Aaryan` folder, so an absolute path would crash. By using relative paths, the program just looks for the `data/` folder right next to where it was executed.

---

## 3. Passing the Haversine Function (The Lambda Bridge)

### How are we doing it?
In `AStar.hpp`, the algorithm is designed to take a generic heuristic function:
```cpp
std::function<double(int, int)> heuristic
```
This means A* expects a function that takes two `int`s (dense IDs) and returns a `double` (distance).

However, our actual math function `haversine::distance` expects coordinates (latitudes and longitudes), not integer IDs. We need to look up the dense IDs in our `std::vector<GeoNode> nodes` array to get the coordinates.

We bridge this gap using a **Lambda Function** with a capture clause `[&nodes]`:
```cpp
auto heuristic = [&nodes](int a, int b) {
    return haversine::distance(nodes[a], nodes[b]);
};
```
- `[...]` is the capture block. `&nodes` means "give this mini-function a reference to the `nodes` vector that exists inside `main()`".
- `(int a, int b)` are the arguments A* will pass in.
- The inside of the lambda looks up the coordinates and calls the real haversine function.

We then pass this `heuristic` variable into A*.

### Is there another way to do it?
Yes. Before C++11 introduced lambdas, you had to use a **Functor** (a custom struct that overrides the `()` operator):

```cpp
// 1. Define the Functor
struct HaversineFunctor {
    const std::vector<GeoNode>& nodes; // Store a reference to nodes
    
    // Override the function call operator
    double operator()(int a, int b) const {
        return haversine::distance(nodes[a], nodes[b]);
    }
};

// 2. Use it in main()
HaversineFunctor heuristic_functor{nodes};
astar(graph, src, dst, heuristic_functor);
```
A lambda is basically just syntactic sugar that tells the compiler to secretly generate this exact Functor struct for you! Using a lambda saves you from having to type out the whole struct.

*(Note: We couldn't just use a normal global function `double my_heuristic(int a, int b)` because a normal global function cannot access the local `nodes` vector living inside `main()`).*
