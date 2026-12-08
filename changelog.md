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
