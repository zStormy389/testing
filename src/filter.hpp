#pragma once

namespace fresh {
    enum class Mode { All, ZeroProgress, NotDownloaded, Either, Both };

    constexpr Mode next(Mode mode) {
        return static_cast<Mode>((static_cast<int>(mode) + 1) % 5);
    }
    constexpr Mode fromInt(int n) {
        return n >= 0 && n <= 4 ? static_cast<Mode>(n) : Mode::All;
    }
    // The old OR mode has no two-checkbox equivalent. Migrate it to All.
    constexpr Mode checkboxMode(int stored) {
        auto mode = fromInt(stored);
        return mode == Mode::Either ? Mode::All : mode;
    }
    constexpr bool zeroChecked(Mode mode) { return mode == Mode::ZeroProgress || mode == Mode::Both; }
    constexpr bool downloadChecked(Mode mode) { return mode == Mode::NotDownloaded || mode == Mode::Both; }
    constexpr Mode fromChecks(bool zero, bool download) {
        return zero ? (download ? Mode::Both : Mode::ZeroProgress) : (download ? Mode::NotDownloaded : Mode::All);
    }
    constexpr const char* label(Mode mode) {
        switch (mode) {
            case Mode::ZeroProgress: return "0% Progress";
            case Mode::NotDownloaded: return "Not Downloaded";
            case Mode::Either: return "0% OR Not DL";
            case Mode::Both: return "0% AND Not DL";
            default: return "All Levels";
        }
    }
    constexpr bool matches(Mode mode, bool hasProgress, bool downloaded) {
        switch (mode) {
            case Mode::ZeroProgress: return !hasProgress;
            case Mode::NotDownloaded: return !downloaded;
            case Mode::Either: return !hasProgress || !downloaded;
            case Mode::Both: return !hasProgress && !downloaded;
            default: return true;
        }
    }
}
