# The C++ Compilation Process & Running the Project

This document explains exactly how C++ source code becomes a runnable program, and how our CMake-based project handles this automatically.

---

## Part 1: The 4 Stages of C++ Compilation

When you press "build" or type a compile command, the C++ compiler (like GCC, Clang, or MSVC) performs four distinct steps on every `.cpp` file.

### 1. Preprocessing
Before looking at any real C++ code, the **Preprocessor** runs. It looks for lines starting with `#`.
- `#include "Graph.hpp"`: The preprocessor literally deletes this line, opens `Graph.hpp`, copies all the text inside it, and pastes it directly into the `.cpp` file.
- `#define PI 3.14`: It finds every instance of the word `PI` and replaces it with `3.14`.
- **Output:** A massive, single text file called a Translation Unit (usually with a `.i` extension, though it's hidden).

### 2. Compilation
The compiler takes the massive preprocessed text file and translates the C++ syntax into **Assembly Code** (low-level instructions specific to your CPU architecture, like x86 or ARM).
- It checks for syntax errors (missing semicolons, wrong types).
- It optimizes the code (removing unused variables, speeding up loops).
- **Output:** An Assembly file (`.s`).

### 3. Assembly
The Assembler reads the Assembly code and translates it directly into binary **Machine Code** (1s and 0s).
- **Output:** An **Object File** (`.obj` on Windows, `.o` on Linux/Mac).
- *Crucial detail:* If you have 5 `.cpp` files, you get 5 separate `.obj` files. They are not connected yet. If `main.cpp` called `OSMParser::parse`, the `main.obj` file just leaves a blank placeholder saying "I need the address of `parse` later."

### 4. Linking
The **Linker** takes all the separate `.obj` files and any third-party libraries (like `pugixml`) and stitches them together into the final executable.
- It finds all the blank placeholders left by the Assembler and fills them in with the actual memory addresses of the functions.
- If a function was declared in a header but never defined in any `.cpp` file, the Linker crashes with an **Unresolved External Symbol** error.
- If a function was defined twice, the Linker crashes with a **Multiple Definition** (ODR) error.
- **Output:** The final executable (`osm_router.exe` on Windows, `osm_router` on Linux/Mac).

---

## Part 2: How Our Project is Compiled (CMake)

Manually typing the compiler commands for a project with multiple files, test suites, and third-party libraries is a nightmare. Instead, we use **CMake**, a build system generator.

### Step 1: Configuration (`cmake -B build`)
When you run this command, CMake reads our `CMakeLists.txt` files.
- It sees `FetchContent` and downloads `pugixml` and `googletest` from the internet.
- It sees `add_executable(osm_router apps/routing/main_routing.cpp src/osm/OSMParser.cpp ...)`.
- It generates the native build files for your specific computer (e.g., Visual Studio project files on Windows, or Makefiles on Linux). The `-B build` part tells it to put all these generated files inside a folder named `build/`.

### Step 2: Building (`cmake --build build`)
When you run this command, CMake tells your computer's actual compiler (MSVC, GCC, etc.) to start the 4-stage compilation process described above.
- It compiles `pugixml`.
- It compiles `OSMParser.cpp` and `GeoJSONExporter.cpp` into object files.
- It compiles `main_routing.cpp` into an object file.
- It links them all together into `osm_router.exe`.

Because we separated `.hpp` and `.cpp` files, if you later change just `main_routing.cpp` and run `cmake --build build` again, the compiler is smart enough to **only** recompile `main_routing.cpp` and reuse the old `.obj` files for the parser. This makes subsequent builds incredibly fast.

---

## Part 3: How to Run the Project

Once the project is compiled, the executable files are placed inside the `build/` directory structure. 

### 1. Running the Main Routing Application
You must execute the program from the terminal, providing the required command-line arguments (OSM file, source ID, destination ID).

**On Windows (Powershell/CMD):**
```powershell
# Execute the router using the synthetic test data
.\build\apps\routing\Debug\osm_router.exe data\sample.osm 1001 1008
```
*(Note: If using a single-configuration generator like MinGW/Ninja, it might just be `.\build\apps\routing\osm_router.exe` without the `Debug\` folder).*

### 2. Running the Test Suite
We use CTest (bundled with CMake) to run all the GoogleTest executables automatically.

**On Windows:**
```powershell
# Go into the build directory
cd build
# Run all tests
ctest --output-on-failure -C Debug
# Go back to the root directory
cd ..
```

### 3. Using the Visualizer
After running the main routing application, it will generate an `output/route.geojson` file in your current folder.
1. Open the file `visualizer/map.html` directly in any web browser (Chrome, Edge, Firefox) by double-clicking it in your file explorer.
2. Click the "Choose File" button on the map.
3. Select the `output/route.geojson` file.
4. The map will automatically zoom to IIT Kharagpur and display your calculated route in red!
