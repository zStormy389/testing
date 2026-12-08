#include <Geode/Geode.hpp>
#include <Geode/modify/LevelBrowserLayer.hpp>
#include <Geode/modify/MoreSearchLayer.hpp>
#include <Geode/modify/LevelSearchLayer.hpp>
#include <Geode/binding/GameLevelManager.hpp>
#include <Geode/binding/GameStatsManager.hpp>
#include <Geode/binding/GJGameLevel.hpp>
#include <Geode/binding/GJSearchObject.hpp>
#include <Geode/binding/CCMenuItemToggler.hpp>
#include "filter.hpp"

using namespace geode::prelude;

namespace {
    // Restrict the hook to ordinary online level searches, not editor,
    // saved levels, daily/weekly vaults, map packs or level-list browsers.
    bool supported(GJSearchObject* search) {
        if (!search) return false;
        switch (search->m_searchType) {
            case SearchType::Search:
            case SearchType::Downloaded:
            case SearchType::MostLiked:
            case SearchType::Trending:
            case SearchType::Recent:
            case SearchType::UsersLevels:
            case SearchType::Featured:
            case SearchType::Magic:
            case SearchType::Awarded:
            case SearchType::Followed:
            case SearchType::Friends:
            case SearchType::HallOfFame:
            case SearchType::Similar:
            case SearchType::Sent:
                return true;
            default: return false;
        }
    }

    bool hasProgress(GJGameLevel* level) {
        return level && (
            level->m_normalPercent.value() > 0 ||
            level->m_newNormalPercent2.value() > 0 ||
            level->m_practicePercent > 0 ||
            level->m_bestTime > 0 ||
            level->m_bestPoints > 0 ||
            !level->m_platformerSave.empty()
        );
    }

    bool hasDownload(GJGameLevel* level) {
        return level && !level->m_levelNotDownloaded && !level->m_levelString.empty();
    }
}

namespace {
    fresh::Mode readMode() {
        return fresh::checkboxMode(Mod::get()->getSavedValue<int>("filter-mode", 0));
    }
    void saveMode(fresh::Mode mode) {
        Mod::get()->setSavedValue("filter-mode", static_cast<int>(mode));
    }
}

// The game's helper creates both the checkbox and its label with the same
// sprites, scale, alignment and font as the built-in Advanced Options.
class $modify(BetterAdvancedOptions, MoreSearchLayer) {
    bool init() {
        if (!MoreSearchLayer::init()) return false;
        auto size = CCDirector::sharedDirector()->getWinSize();
        auto mode = readMode();
        auto zero = createToggleButton("0%", menu_selector(BetterAdvancedOptions::onZeroFilter),
            fresh::zeroChecked(mode), m_buttonMenu, {size.width / 2.f - 170.f, size.height / 2.f - 70.f});
        auto download = createToggleButton("Not Downloaded", menu_selector(BetterAdvancedOptions::onDownloadFilter),
            fresh::downloadChecked(mode), m_buttonMenu, {size.width / 2.f - 40.f, size.height / 2.f - 70.f});
        if (zero) zero->setID("zero-progress-checkbox"_spr);
        if (download) download->setID("not-downloaded-checkbox"_spr);
        return true;
    }
    void onZeroFilter(CCObject*) {
        auto mode = readMode();
        saveMode(fresh::fromChecks(!fresh::zeroChecked(mode), fresh::downloadChecked(mode)));
    }
    void onDownloadFilter(CCObject*) {
        auto mode = readMode();
        saveMode(fresh::fromChecks(fresh::zeroChecked(mode), !fresh::downloadChecked(mode)));
    }
};

class $modify(BetterSearchReset, LevelSearchLayer) {
    void clearFilters() {
        LevelSearchLayer::clearFilters();
        saveMode(fresh::Mode::All);
    }
};

// Filter only the page GD already supplied. Do not fetch additional pages,
// mutate the source array, change pagination controls, or trigger a reload.
class $modify(BetterBrowser, LevelBrowserLayer) {
    void setupLevelBrowser(CCArray* items) {
        auto mode = readMode();
        if (!items || !supported(m_searchObject) || mode == fresh::Mode::All) {
            LevelBrowserLayer::setupLevelBrowser(items);
            return;
        }

        auto filtered = CCArray::create();
        auto manager = GameLevelManager::sharedState();
        auto stats = GameStatsManager::sharedState();
        for (unsigned i = 0; i < items->count(); ++i) {
            auto object = items->objectAtIndex(i);
            auto level = typeinfo_cast<GJGameLevel*>(object);
            if (!level || level->m_levelID.value() <= 0) {
                filtered->addObject(object);
                continue;
            }
            auto id = level->m_levelID.value();
            auto saved = manager->getSavedLevel(id);
            bool progress = hasProgress(saved) || hasProgress(level) ||
                stats->hasCompletedOnlineLevel(id);
            bool downloaded = manager->hasDownloadedLevel(id) ||
                hasDownload(saved) || hasDownload(level);
            if (fresh::matches(mode, progress, downloaded)) {
                filtered->addObject(level);
            }
        }
        LevelBrowserLayer::setupLevelBrowser(filtered);
    }
};
