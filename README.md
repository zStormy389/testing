# Better Filters v0.2.0

Experimental Windows x64 Geode mod for Geometry Dash 2.2091 and Geode 6.0.0+. Previously Fresh Levels; the mod ID stays `freshlevels.searchfilters` to replace the original rather than installing a second copy. Developer: zStormy389. This mod IS vibecoded!

## Upgrade using your existing GitHub repository

1. Extract this ZIP. Upload the contents at the root of the existing Fresh Levels repository, overwriting `CMakeLists.txt`, `mod.json`, `logo.png`, `about.md`, `README.md`, `src/main.cpp`, and `src/filter.hpp`; also add `src/paging.hpp` and `changelog.md`. The tests folder is optional for building but recommended.
2. The existing `.github/workflows/build.yml` still works; the included updated version only renames the workflow and artifact. You may edit the existing workflow to match it, but this is not required. Commit the changes together if possible.
3. Open Actions, run the Windows build if it did not start automatically, and download the new artifact after a green check. Extract the `.geode` file.
4. Close GD, replace the old `.geode` with the new package in `geode/mods`, then restart GD. Do not keep two packages with the same mod ID. Check that Better Filters v0.2.0 appears in Geode.

## Use

- Regular online searches: use the centered green button to cycle through All Levels, 0% Progress, Not Downloaded, either condition, or both. No text sits beside it. Existing server-side filters are retained using native page objects.
- Smart pagination: gathers matching entries in server order until 10 results are available, then retains overflow for subsequent filtered pages. The original result total is not a filtered total, so the top-right label shows status instead. Next/Previous use filtered pages. Arbitrary page jumps and Last Page are disabled while filtering because the number of matches is unknown until scanning. A batch scans at most 12 source pages, one at a time, with a 650 ms delay between successive native requests. If a page is incomplete and more source pages may exist, press Next again to continue filling the same page. A failed request can be retried with Next; for a slow pending request, Back exits normally. Refresh starts a new scan and re-evaluates available results, possibly using GD's own cache. All Levels restores native navigation.
- Daily, Weekly and Event replays: use the new left-side Find button beneath the archive controls. Enter a partial name (case-insensitive), numeric level ID, or #replay number, then Search. Clear restores native results. It only searches entries normally accessible in the selected archive and respects native replay filters. It does not unlock or claim replays. Numeric replay IDs are matched both in their raw and display-number forms; repeated level IDs with different replay IDs are kept distinct.
- Not Downloaded means no currently saved level data, not a lifetime history. 0% Progress retains the v0.1.0 definition including practice and platformer progress. Mode is remembered; replay search text is temporary.

## Validation and limits

The C++ standalone test exercises the matching and pagination logic without the SDK: `g++ -std=c++23 tests/filter_test.cpp -o filter-test && ./filter-test`. The complete Windows Geode SDK build and in-game hooks have NOT been tested here. Test normal and cached search pages, Next/Previous, empty and sparse pages, slow/failed requests, clearing filters, entering and leaving level details, and all three replay tabs. Native pagination and callbacks can differ between safe/vault modes or other mods; this may need another iteration. The mod uses only normal game browsing calls, retains game-provided objects, and builds separate display arrays. No intentional changes to progress, stats, downloads, account, replay unlocks or level data. The game itself may cache ordinary search responses as usual. Back up your save before testing experimental mods.

References: https://github.com/geode-sdk/bindings/blob/main/bindings/2.2091/GeometryDash.bro ; https://github.com/geode-sdk/geode/releases/tag/v6.0.0 ; https://github.com/geode-sdk/docs/blob/main/mods/configuring.md
