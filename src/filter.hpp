#pragma once

namespace fresh {
    enum class Mode { All, ZeroProgress, NotDownloaded, Either, Both };

    constexpr Mode next(Mode mode) {
        return static_cast<Mode>((static_cast<int>(mode) + 1) % 5);
    }
    constexpr Mode fromInt(int n) {
        return n >= 0 && n <= 4 ? static_cast<Mode>(n) : Mode::All;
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
