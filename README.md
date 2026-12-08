# Better Filters v0.2.2

Experimental Windows x64 Geode mod for Geometry Dash 2.2091 and Geode 6.0.0+. Mod ID: `freshlevels.searchfilters`; developer: zStormy389. This mod IS vibecoded!

## Update an existing v0.2.0 repository

- At the repository root, replace `mod.json`, `CMakeLists.txt`, `changelog.md`, `README.md`, and `about.md` from this ZIP.
- Inside the existing `src` folder, replace `main.cpp`, `paging.hpp`, and `filter.hpp`. Do not upload those into the repository root.
- Optionally update `tests/filter_test.cpp` in the tests folder. Keep the current Actions workflow; you do not need to upload or create another workflow.
- Download the successful Actions artifact for your final commit, extract the `.geode`, close Geometry Dash and replace the existing package in `geode/mods`. Check that Geode reports v0.2.2.

## How it works

- The green button cycles through All Levels, 0% Progress, Not Downloaded, either condition, or both. The mode is remembered. The mod only reads local progress and download data for matching.
- The first source page uses the normal browser load. Extra pages use the native GameLevelManager data/cache interface, without calling the visible browser loader or forwarding intermediate callbacks. A batch draws the filtered list after collecting up to 10 results, hitting the six-source-page cap, exhausting the search, or encountering an error. Requests are one at a time with one second between sources. Press Next to continue an incomplete batch; no automatic retries. A repeated key or identical source result stops the scan. Overflow is retained for later filtered pages.
- In Daily, Weekly and Event archives, use Find to enter a name, numeric level ID or #replay number. Server-backed results use the same silent scan and local matching. Locally generated archives, when detected, use the game's native search query in one load instead; supported query formats and completeness may differ. Clear returns to the normal list. If a local archive is detected during a scan, it stops and asks you to use Find again rather than repeatedly load pages.
- This does not change level data, attempts, progress, stats, account data or unlocks. It may populate GD's normal search cache as part of browsing, and saves only the mod's filter preference.

## Validation

Run the standalone C++ tests: `g++ -std=c++23 tests/filter_test.cpp -o filter-test && ./filter-test`.

The complete Windows/Geode build and in-game behavior have not been tested here. In particular, check cached and uncached requests, callback key handling, slow requests, switching replay tabs, local archive query behavior and other mods. Verify the list does not redraw for intermediate pages. If the filtered list is blank or the status is stuck, return to the previous screen and disable the mod before trying again.

API reference: https://github.com/geode-sdk/bindings/blob/main/bindings/2.2091/GeometryDash.bro


## v0.2.2 UI polish

- Replay-search side button now uses a rounded button with a built-in magnifying-glass icon.
- Removed the replay-number helper line from the popup.
- No intended changes to filtering logic beyond v0.2.1.
