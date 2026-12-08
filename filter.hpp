#pragma once

namespace fresh {
    // Preserve existing saved numeric values. Retire old OR mode (3).
    enum class Mode { All = 0, ZeroProgress = 1, NotDownloaded = 2, Both = 4 };
    constexpr Mode checkboxMode(int stored) {
        switch (stored) {
            case 1: return Mode::ZeroProgress;
            case 2: return Mode::NotDownloaded;
            case 4: return Mode::Both;
            default: return Mode::All;
        }
    }
    constexpr bool zeroChecked(Mode mode) {
        return mode == Mode::ZeroProgress || mode == Mode::Both;
    }
    constexpr bool downloadChecked(Mode mode) {
        return mode == Mode::NotDownloaded || mode == Mode::Both;
    }
    constexpr Mode fromChecks(bool zero, bool download) {
        return zero ? (download ? Mode::Both : Mode::ZeroProgress)
                    : (download ? Mode::NotDownloaded : Mode::All);
    }
    constexpr bool matches(Mode mode, bool progress, bool downloaded) {
        return (!zeroChecked(mode) || !progress) &&
               (!downloadChecked(mode) || !downloaded);
    }
}
