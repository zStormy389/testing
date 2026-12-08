# Fresh Levels v0.1.0

An experimental Windows x64 Geode mod project for Geometry Dash 2.2091 and Geode 6.0.0 or compatible v6 releases. Source code only: no prebuilt `.geode` is included. The SDK/game integration has not been compiled or tested in GD.

## Build with GitHub Actions (no local compiler needed)

1. Create a repository on GitHub. Extract this ZIP and commit the contents of the FreshLevels folder (not the enclosing folder) to the repository root. Make sure `.github/workflows/build.yml` is included. You can use GitHub Desktop or Git to include the hidden folder.
2. Open Actions and select **Build Fresh Levels (Windows)**. If necessary enable Actions and click **Run workflow**. A push also triggers it.
3. If the job succeeds, open the run, download the **Fresh-Levels-Windows** artifact, and extract the `.geode` file. If the Geode build action also publishes an artifact, either artifact containing the `.geode` is fine.
4. Close GD, open the game's installation directory (Steam > Geometry Dash > Manage > Browse local files), and put the `.geode` file into `geode/mods`. Launch GD with Geode 6 installed.

## Build locally (Windows)

Follow https://docs.geode-sdk.org/getting-started/sdk/ to install the SDK, Geode CLI 4+, CMake and the Visual Studio C++ build tools. Select SDK 6.0.0, install its Windows binaries, and from this project directory run `geode build`. Install the resulting `.geode` package if the build succeeds.

## Use

Open Search and run a normal online search (including rated levels, demons, Featured or Recent). A button near the bottom of the results cycles through:

- All Levels: vanilla results (default).
- 0% Progress: no recorded normal or practice percentage, platformer best or saved platformer state. A death at 0% does not count as progress by itself.
- Not Downloaded: no local level data, even if a metadata/progress entry exists.
- 0% OR Not DL: matches either condition.
- 0% AND Not DL: matches both conditions.

The selected mode is remembered. The small counter shows visible matches / results on this page. Existing difficulty, length, star, demon and other server filters remain intact. Search pages are filtered locally; some pages may be empty, and you may need to use Next Page. Server totals remain unfiltered. No extra requests are issued to fill empty pages. 'Not downloaded' means no currently stored level data, not proof it has never been downloaded. Deleted/evicted records and separate daily/gauntlet progress can be unavailable. A platformer attempt without saved progress may count as no progress. The mod intentionally skips local/saved levels, lists, map packs and timed vaults.

## Validation

The standalone C++ filter truth-table test can be run with `g++ -std=c++23 tests/filter_test.cpp -o filter-test && ./filter-test` (or a comparable compiler). This does not test Geode integration. In-game validation should cover a fresh level, a played level with positive progress, a downloaded level with zero progress, an empty filtered page and switching back to All Levels; verify page arrows, return-from-level behavior, button placement and other mods. Back up your save before testing experimental mods. To remove, disable or uninstall through Geode (or remove the `.geode` file with GD closed).

## References

- https://github.com/geode-sdk/geode/releases/tag/v6.0.0
- https://github.com/geode-sdk/bindings/blob/main/bindings/2.2091/GeometryDash.bro
- https://github.com/geode-sdk/build-geode-mod
