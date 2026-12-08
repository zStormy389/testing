# Better Filters v0.3.0

Experimental Windows x64 mod for Geometry Dash 2.2091 and Geode 6.0.0+. By zStormy389. This mod IS vibecoded!

## Update

At the repository root replace `mod.json`, `CMakeLists.txt`, `README.md`, `changelog.md`, `about.md`. Inside `src` replace `main.cpp`, `filter.hpp`, `paging.hpp`. Inside `tests` optionally replace `filter_test.cpp`. Keep your current workflow. Commit and download the successful Actions artifact for the final commit. Close GD, replace the existing `.geode` file in `geode/mods`, and restart.

## Use

- Online search: open Advanced Options and tick 0%, Not Downloaded, or both. Both means AND. Neither means normal GD results. 0% excludes recorded normal/practice or platformer progress and known completions; Not Downloaded checks GD's download record and available saved data. Clear Filters clears the mod's selections. Other native filters are retained. A batch checks up to six online source pages, one request at a time, one second apart. Next continues an incomplete batch. No automatic retry loops.
- Replay search: use the square search button in Daily, Weekly or Event. Enter a name, ID or replay number. Local archives search the game's saved timed-level dictionary plus visible entries without loading each page; results may differ from the native subfilter and do not include unsaved archive entries. Server-backed archives use the original archive search object, check up to 12 source pages per batch and display matches after the batch. Next continues a sparse search. Clear returns to the stock list.
- This is a read-only browsing utility except for its own filter preference. It uses GD's native search cache. It does not intentionally change levels, progress, stats, account data or unlocks.

## Validation

Standalone tests: `g++ -std=c++23 tests/filter_test.cpp -o filter-test && ./filter-test`. The Windows build and in-game placement, native toggle callback behavior, local archive completeness, callback handling and other mod interactions still need validation.
