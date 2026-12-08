# Better Filters v0.4.0 (simplified reset)

Windows x64, Geometry Dash 2.2091, Geode 6.0.0. Developer: zStormy389. Mod ID: `freshlevels.searchfilters` (unchanged).

## Update an existing repository

1. Upload and commit `mod.json`, `CMakeLists.txt`, `README.md`, `about.md`, and `changelog.md` in the repository root.
2. In the existing `src` directory, upload and commit `main.cpp` and `filter.hpp`. The older `paging.hpp` is no longer used; delete it if you want to clean up the repository. The CMake target explicitly compiles only `src/main.cpp`.
3. Optional: replace `tests/filter_test.cpp` inside `tests`. Keep your existing working GitHub Actions workflow and logo.
4. Open the successful build for the final source commit, download the artifact, extract the `.geode`, close GD and replace the old package in `geode/mods`.

## Behavior

- 0% requires no recorded progress (including practice and completed online levels).
- Not Downloaded checks GD's current local download records and available level data, not a lifetime history.
- Both checked requires both conditions. Neither checked is vanilla. Native Clear Filters resets the selection.
- Each page is filtered in original order, without changing other pages or the source array. Gaps and empty pages are expected. The mod never initiates additional page loads or changes the normal page controls.
- No replay features or results-screen buttons remain. Only the filter preference is written by this mod.

## Validation

`g++ -std=c++23 tests/filter_test.cpp -o filter-test && ./filter-test`

Standalone predicate tests and page separation examples are included. The complete Geode build and in-game behavior still need verification. Check native checkbox layout and toggling, clear filters, sparse/empty pages and normal arrow availability. The game itself may still load a page normally when navigating.
