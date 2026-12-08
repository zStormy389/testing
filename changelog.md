# v0.4.0

- Rebuilt around the original v0.1.0 page-by-page filtering approach.
- Kept only the native-style 0% and Not Downloaded checkboxes in Advanced Options; both checked means both conditions must match.
- Removed all replay-search features, result-screen filter buttons, automatic pagination, page filling, extra network requests, retry loops and custom loading messages.
- Each vanilla results page is filtered separately, in its original order. Pages may be sparse or empty; use the normal arrows to navigate.
- The native Clear Filters action clears both added options.
- Retained mod ID, name, developer, logo and Discord link.
- No intentional modification of level data, stats, progress or downloads.

# v0.3.0

- Moved 0% and Not Downloaded into Advanced Options as two independent native checkboxes; removed the green cycling button. Both checked means both conditions must match. Clear Filters resets both. The old OR mode resets to no filter.
- Improved progress matching with the existing online completion record, and download matching with GD's native download record as well as saved level data.
- Changed the replay search button to an equal-width-and-height rounded button with the native search icon when available.
- Local replay search now reads saved timed-level entries in the selected Daily, Weekly or Event category and displays matches directly, instead of submitting a native query that may be ignored. Local search is limited to saved entries and may differ from the native history subfilter.
- Server-backed replay searches use the original archive search object and collect results without intermediate visible reloads. A batch checks at most 12 pages, with Next continuing if needed.
- Preserved the existing mod ID, branding, Discord link and earlier changelog. No intentional changes to stats, levels, progress or unlocks.

# v0.2.2

- Replaced the replay-search sidebar button with a rounded icon button and a built-in magnifying-glass symbol, avoiding the missing-texture square.
- Removed the "Use # for replay number" helper text from the replay-search popup.
- Kept the rest of the replay-search popup and online/replay filtering behavior the same.

# v0.2.1

- Fixed the cause of repeated visible page reloads: only the first source page uses the native browser loader; later source pages use GD's data requests/cache and are collected without forwarding their callbacks to the visible browser.
- Online and server-backed replay searches draw a new filtered result list after the scan batch, not after every intermediate response.
- Reduced each batch to six source pages with a one-second interval. Continue with Next if a sparse search needs more pages.
- Stop scans when a source key or page contents repeat; no automatic retry after an error or timeout.
- Locally generated replay lists use a single native query when detected, rather than automatic page scanning. Native name/ID support may differ by tab; replay-number matching is not guaranteed on local lists.
- Kept existing mod ID, logo, developer, Discord link and search filters. No intentional level, progress, stat, or replay-unlock changes.

# v0.2.0

- Renamed Fresh Levels to Better Filters; developer is now zStormy389.
- New progression-chart icon and Discord community link.
- Centered the green filter button; removed the adjacent yellow match count.
- Smart pagination fills up to 10 results from successive source pages, retaining overflow for the next filtered page.
- Duplicate prevention, one native request at a time, 650 ms minimum between successive scans, and 12 source pages per batch. Press Next to continue an incomplete page after a batch limit or retryable failure.
- Added search in Daily, Weekly and Event replay/safe browsers (name, level ID, or #replay number), with Clear to return to the normal list.
- Existing mod ID retained for upgrades. No intentional changes to levels, statistics, progress, or replay unlock state.

# v0.1.0

- Initial five-mode local level-results filter.
