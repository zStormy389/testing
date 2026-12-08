#include <Geode/Geode.hpp>
#include <Geode/modify/LevelBrowserLayer.hpp>
#include <Geode/modify/MoreSearchLayer.hpp>
#include <Geode/modify/LevelSearchLayer.hpp>
#include <Geode/binding/CCMenuItemToggler.hpp>
#include <Geode/binding/GameStatsManager.hpp>
#include <Geode/binding/GameLevelManager.hpp>
#include <Geode/binding/GJGameLevel.hpp>
#include <Geode/binding/GJSearchObject.hpp>
#include <Geode/binding/ButtonSprite.hpp>
#include <Geode/binding/CCMenuItemSpriteExtra.hpp>
#include "filter.hpp"
#include "paging.hpp"
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>
#include <functional>
#include <vector>
#include <Geode/cocos/draw_nodes/CCDrawNode.h>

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

    bool replay(GJSearchObject* search) {
        if (!search) return false;
        switch (search->m_searchType) {
            case SearchType::DailySafe: case SearchType::WeeklySafe: case SearchType::EventSafe:
            case SearchType::DailyVault: case SearchType::WeeklyVault: case SearchType::EventVault:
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
    int replayCategory(SearchType type) {
        switch (type) {
            case SearchType::DailySafe: case SearchType::DailyVault: return 0;
            case SearchType::WeeklySafe: case SearchType::WeeklyVault: return 1;
            case SearchType::EventSafe: case SearchType::EventVault: return 2;
            default: return -1;
        }
    }
    int replayID(GJGameLevel* level) {
        int daily = level->m_dailyID.value();
        // Local saved entries have the full timed ID; the server's recall
        // ID may have a different representation. Prefer the full ID here.
        return daily > 0 ? daily : level->m_recallDailyID;
    }

    // Use a native rounded-button background with an exactly square footprint.
    // Keep the icon separate so resizing the background cannot stretch the glass.
    CCNode* makeReplayIcon() {
        constexpr float side = 34.f;
        auto wrapper = CCNode::create();
        wrapper->setContentSize({side, side});
        wrapper->setAnchorPoint({.5f, .5f});
        auto base = ButtonSprite::create("", 32, true, "bigFont.fnt", "GJ_button_02.png", 32.f, .65f);
        auto bs = base->getContentSize();
        if (bs.width > 0.f && bs.height > 0.f) {
            base->setScaleX(side / bs.width);
            base->setScaleY(side / bs.height);
        }
        base->setPosition({side / 2.f, side / 2.f});
        wrapper->addChild(base);
        auto cache = CCSpriteFrameCache::sharedSpriteFrameCache();
        if (cache->spriteFrameByName("GJ_searchIcon_001.png")) {
            auto icon = CCSprite::createWithSpriteFrameName("GJ_searchIcon_001.png");
            auto sz = icon->getContentSize();
            if (sz.width > 0 && sz.height > 0)
                icon->setScale(23.f / std::max(sz.width, sz.height));
            icon->setPosition({side / 2.f, side / 2.f});
            wrapper->addChild(icon, 2);
        } else {
            auto glass = CCDrawNode::create();
            ccColor4F black{0.f, 0.f, 0.f, 1.f};
            ccColor4F white{1.f, 1.f, 1.f, 1.f};
            ccColor4F clear{0.f, 0.f, 0.f, 0.f};
            glass->drawCircle({-2.f, 2.f}, 7.f, clear, 3.f, black, 28);
            glass->drawSegment({3.f, -3.f}, {9.f, -9.f}, 3.f, black);
            glass->drawCircle({-2.f, 2.f}, 7.f, clear, 1.5f, white, 28);
            glass->drawSegment({3.f, -3.f}, {9.f, -9.f}, 1.5f, white);
            glass->setPosition({side / 2.f, side / 2.f});
            wrapper->addChild(glass, 2);
        }
        return wrapper;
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

namespace {
    class ReplaySearchPopup : public Popup {
        TextInput* m_input = nullptr;
        std::function<void(std::string)> m_apply;
        bool initSearch(std::string const& query, std::function<void(std::string)> apply) {
            if (!Popup::init(285.f, 155.f)) return false;
            m_apply = std::move(apply);
            setTitle("Search Replays");
            m_input = TextInput::create(235.f, "Level name or ID");
            m_input->setCommonFilter(CommonFilter::Any);
            m_input->setMaxCharCount(80);
            m_input->setString(query);
            m_input->setPosition({142.5f, 91.f});
            m_mainLayer->addChild(m_input);
            auto actions = CCMenu::create();
            actions->setPosition({0.f, 0.f});
            m_mainLayer->addChild(actions, 100);
            auto add = [&](char const* label, float x, SEL_MenuHandler selector) {
                auto sprite = ButtonSprite::create(label, 95, true, "bigFont.fnt", "GJ_button_01.png", 30.f, .65f);
                sprite->setScale(.82f);
                auto btn = CCMenuItemSpriteExtra::create(sprite, this, selector);
                btn->setPosition({x, 30.f});
                actions->addChild(btn);
            };
            add("Clear", 76.f, menu_selector(ReplaySearchPopup::onClear));
            add("Search", 209.f, menu_selector(ReplaySearchPopup::onApply));
            return true;
        }
        void submit(std::string query) {
            // Keep callback and its retained browser alive across popup teardown.
            auto apply = m_apply;
            Popup::onClose(nullptr);
            if (apply) apply(std::move(query));
        }
        void onApply(CCObject*) { submit(m_input->getString()); }
        void onClear(CCObject*) { submit({}); }
    public:
        static ReplaySearchPopup* create(std::string const& query, std::function<void(std::string)> apply) {
            auto ret = new ReplaySearchPopup();
            if (ret->initSearch(query, std::move(apply))) { ret->autorelease(); return ret; }
            delete ret;
            return nullptr;
        }
    };
}

class $modify(BetterBrowser, LevelBrowserLayer) {
    struct Fields {
        fresh::Mode mode = fresh::Mode::All;
        std::string query;
        Ref<GJSearchObject> base;
        Ref<CCArray> matches;
        Ref<CCArray> raw;
        fresh::Paging paging;
        CCMenu* replayMenu = nullptr;
        CCMenuItemSpriteExtra* replayButton = nullptr;
        bool ready = false;
        bool busy = false;
        bool requesting = false;
        bool inNativeLoad = false;
        bool inCallback = false;
        bool silent = false;
        bool localReplay = false;
        bool insideVanilla = false;
        bool firstPageWasLocal = false;
        bool localSearchResults = false;
        int responseTotal = 0;
        Ref<GJSearchObject> pendingPage;
        std::unordered_set<std::string> silentKeys;
        bool error = false;
        bool exiting = false;
        bool nativePagePending = false;
        std::string requestKey;
    };

    bool activeFor(GJSearchObject* search) {
        return (supported(search) && m_fields->mode != fresh::Mode::All) ||
            (replay(search) && !m_fields->query.empty());
    }
    bool active() { return activeFor(m_searchObject); }
    unsigned matchCount() { return m_fields->matches.data() ? m_fields->matches->count() : 0; }

    bool init(GJSearchObject* search) {
        m_fields->mode = readMode();
        if (!LevelBrowserLayer::init(search)) return false;
        auto size = CCDirector::sharedDirector()->getWinSize();
        if (replay(m_searchObject)) {
            auto menu = CCMenu::create();
            menu->setID("replay-search-menu"_spr);
            // Native safe-time toggle is the third button on the left. Use its
            // world position if Node IDs is installed, otherwise the stock slot.
            CCPoint pos{30.f, size.height / 2.f - 10.f};
            if (auto time = getChildByIDRecursive("safe-time-button")) {
                pos = convertToNodeSpace(time->convertToWorldSpace({time->getContentSize().width / 2.f, time->getContentSize().height / 2.f}));
                pos.y -= 35.f;
            }
            menu->setPosition(pos);
            addChild(menu, 50);
            auto button = CCMenuItemSpriteExtra::create(makeReplayIcon(), this, menu_selector(BetterBrowser::onReplaySearch));
            button->setID("replay-search-button"_spr);
            button->setPosition({0.f, 0.f});
            menu->addChild(button);
            m_fields->replayMenu = menu;
            m_fields->replayButton = button;
        }
        m_fields->ready = true;
        if (active() && m_fields->base.data() && !m_fields->requesting) {
            // A cached first page may have completed synchronously in init.
            continueOrRender();
        } else syncControls();
        return true;
    }

    void syncControls() {
        if (!m_fields->ready) return;
        if (m_fields->replayMenu) {
            m_fields->replayMenu->setVisible(replay(m_searchObject));
            m_fields->replayButton->setEnabled(!m_fields->busy && !m_fields->nativePagePending);
        }
        if (!active()) return;
        auto& p = m_fields->paging;
        auto count = matchCount();
        bool busy = m_fields->busy;
        if (m_rightArrow) {
            m_rightArrow->setVisible(!busy && p.hasNext(count));
            m_rightArrow->setEnabled(!busy && p.hasNext(count));
        }
        if (m_leftArrow) {
            m_leftArrow->setVisible(!busy && p.page > 0);
            m_leftArrow->setEnabled(!busy && p.page > 0);
        }
        if (m_pageBtn) { m_pageBtn->setVisible(false); m_pageBtn->setEnabled(false); }
        if (m_lastBtn) { m_lastBtn->setVisible(false); m_lastBtn->setEnabled(false); }
        if (m_refreshBtn) m_refreshBtn->setEnabled(!busy);
        if (m_countText) {
            std::string text;
            if (busy) text = fmt::format("Searching... ({})", p.nextSource + 1);
            else if (m_fields->error) text = "Search failed - retry";
            else if (m_fields->localSearchResults) text = fmt::format("Saved matches: {}", count);
            else if (p.exhausted && count == 0) text = "No matches";
            else if (!p.full(count) && !p.exhausted) text = "More results: press next";
            else text = fmt::format("Filtered page {}", p.page + 1);
            m_countText->setString(text.c_str());
        }
    }

    void resetScan() {
        unschedule(schedule_selector(BetterBrowser::advance));
        unschedule(schedule_selector(BetterBrowser::requestTimeout));
        unschedule(schedule_selector(BetterBrowser::finishSilent));
        m_fields->silent = false;
        m_fields->pendingPage = nullptr;
        m_fields->responseTotal = 0;
        m_fields->firstPageWasLocal = false;
        m_fields->localSearchResults = false;
        m_fields->nativePagePending = false;
        m_fields->paging = {};
        m_fields->matches = CCArray::create();
        m_fields->raw = nullptr;
        m_fields->error = false;
        m_fields->requesting = false;
        m_fields->busy = false;
        m_fields->requestKey.clear();
    }

    void start(GJSearchObject* search) {
        // Retain the input while replacing the browser's search object.
        Ref<GJSearchObject> original = search;
        resetScan();
        m_fields->base = original->getPageObject(0);
        if (!m_fields->base.data()) { LevelBrowserLayer::loadPage(original.data()); return; }
        m_fields->base->m_searchMode = original->m_searchMode;
        m_fields->base->m_searchQuery = original->m_searchQuery;
        m_fields->busy = true;
        requestNext();
    }

    // Only an explicit native navigation/filter change loads the visible browser.
    void loadPage(GJSearchObject* search) {
        if (m_fields->exiting || !search) { LevelBrowserLayer::loadPage(search); return; }
        if (m_fields->inNativeLoad || m_fields->insideVanilla) { LevelBrowserLayer::loadPage(search); return; }
        // An in-flight scan must finish before a second request can start.
        if (m_fields->busy && m_fields->requesting) return;
        if (replay(search) && m_searchObject &&
            (search->m_searchType != m_searchObject->m_searchType || search->m_searchMode != m_searchObject->m_searchMode)) {
            m_fields->query.clear();
            m_fields->localReplay = false;
        }
        if (activeFor(search)) {
            if (replay(search) && m_fields->localReplay && m_fields->ready) searchLocalReplay(search);
            else start(search);
            return;
        }
        resetScan();
        m_fields->base = nullptr;
        m_fields->nativePagePending = supported(search) || replay(search);
        m_fields->silentKeys.erase(std::string(search->getKey()));
        m_fields->insideVanilla = true;
        LevelBrowserLayer::loadPage(search);
        m_fields->insideVanilla = false;
        syncControls();
    }

    static int parseTotal(std::string_view info) {
        return fresh::parseTotal(info);
    }

    void requestNext() {
        if (!m_fields->base.data() || m_fields->exiting || m_fields->requesting) return;
        Ref<GJSearchObject> page = m_fields->base->getPageObject(m_fields->paging.nextSource);
        if (!page.data()) { m_fields->error = true; render(); return; }
        page->m_searchMode = m_fields->base->m_searchMode;
        page->m_searchQuery = m_fields->base->m_searchQuery;
        auto key = std::string(page->getKey());
        if (!m_fields->paging.beginKey(key)) {
            m_fields->paging.exhausted = true;
            render();
            return;
        }
        m_fields->raw = nullptr;
        m_fields->pendingPage = page;
        m_fields->requesting = true;
        m_fields->requestKey = key;
        m_fields->responseTotal = 0;
        m_fields->busy = true;
        auto manager = GameLevelManager::sharedState();
        if (m_fields->paging.nextSource == 0 && !(m_fields->ready && replay(m_fields->base.data()))) {
            // Exactly one native load initializes the browser. No subsequent
            // source page is allowed to call this function automatically.
            m_fields->silent = false;
            m_fields->silentKeys.erase(key);
            m_fields->inNativeLoad = true;
            LevelBrowserLayer::loadPage(page.data());
            m_fields->inNativeLoad = false;
            if (m_fields->requesting && m_fields->raw.data()) consume();
            else if (!m_fields->requesting) continueOrRender();
        } else {
            // Reuse GD's native search object and cache, but do not call
            // LevelBrowserLayer::loadPage or replace the current search object.
            m_fields->silent = true;
            m_fields->silentKeys.insert(key);
            if (auto cached = manager->getStoredOnlineLevels(key.c_str())) {
                m_fields->raw = cached;
                finishSilent(0.f);
                return;
            }
            if (manager->m_levelManagerDelegate && manager->m_levelManagerDelegate != static_cast<LevelManagerDelegate*>(this)) {
                failScan();
                return;
            }
            manager->m_levelManagerDelegate = static_cast<LevelManagerDelegate*>(this);
            // If GD already has this exact key in flight, wait for its result.
            if (!manager->isDLActive(key.c_str())) manager->getOnlineLevels(page.data());
        }
        if (m_fields->requesting) {
            unschedule(schedule_selector(BetterBrowser::requestTimeout));
            scheduleOnce(schedule_selector(BetterBrowser::requestTimeout), 25.f);
            syncControls();
        }
    }

    void requestTimeout(float) {
        if (!m_fields->requesting || m_fields->exiting) return;
        if (m_fields->silent) failScan();
        else if (m_countText) m_countText->setString("Slow response - back to cancel");
    }

    void failScan() {
        unschedule(schedule_selector(BetterBrowser::requestTimeout));
        unschedule(schedule_selector(BetterBrowser::finishSilent));
        m_fields->requesting = false;
        m_fields->pendingPage = nullptr;
        m_fields->raw = nullptr;
        m_fields->paging.cancelKey(m_fields->requestKey);
        m_fields->error = true;
        if (!m_fields->inNativeLoad) render();
    }

    void setupLevelBrowser(CCArray* items) {
        if (m_fields->requesting && !m_fields->silent && items && (m_fields->inNativeLoad || m_fields->inCallback) && (items->count() > 0 || m_fields->inCallback || (replay(m_searchObject) && m_itemCount == 0))) {
            m_fields->raw = items;
            if (replay(m_searchObject) && m_fields->inNativeLoad &&
                !GameLevelManager::sharedState()->getStoredOnlineLevels(m_fields->requestKey.c_str()))
                m_fields->firstPageWasLocal = true;
        }
        if (!m_fields->requesting && items) {
            m_fields->nativePagePending = false;
            if (m_fields->insideVanilla && replay(m_searchObject) && items->count() > 0) {
                auto key = std::string(m_searchObject->getKey());
                m_fields->localReplay = !GameLevelManager::sharedState()->getStoredOnlineLevels(key.c_str());
            }
        }
        LevelBrowserLayer::setupLevelBrowser(items);
    }

    void setupPageInfo(std::string info, char const* key) {
        if (key && m_fields->silentKeys.contains(key)) {
            if (m_fields->requesting && m_fields->silent && m_fields->requestKey == key)
                m_fields->responseTotal = parseTotal(info);
            return; // never touch the visible page for a background result
        }
        LevelBrowserLayer::setupPageInfo(info, key);
    }

    void loadLevelsFinished(CCArray* levels, char const* key, int type) {
        if (key && m_fields->silentKeys.contains(key)) {
            if (!m_fields->exiting && m_fields->requesting && m_fields->silent && m_fields->requestKey == key) {
                m_fields->raw = levels ? levels : CCArray::create();
                // Allow GD's page-info/cache callback to finish first.
                unschedule(schedule_selector(BetterBrowser::finishSilent));
                scheduleOnce(schedule_selector(BetterBrowser::finishSilent), 0.f);
            }
            return; // do not forward to the visible browser
        }
        bool ours = !m_fields->exiting && m_fields->requesting && !m_fields->silent && key && m_fields->requestKey == key;
        m_fields->inCallback = ours;
        LevelBrowserLayer::loadLevelsFinished(levels, key, type);
        m_fields->inCallback = false;
        if (ours && m_fields->requesting) {
            if (!m_fields->raw.data()) m_fields->raw = levels ? levels : CCArray::create();
            if (!m_fields->inNativeLoad) consume();
        } else if (!m_fields->requesting) {
            m_fields->nativePagePending = false;
            if (replay(m_searchObject) && !m_fields->insideVanilla && key && GameLevelManager::sharedState()->getStoredOnlineLevels(key)) m_fields->localReplay = false;
            syncControls();
        }
    }

    void loadLevelsFailed(char const* key, int type) {
        if (key && m_fields->silentKeys.contains(key)) {
            if (!m_fields->exiting && m_fields->requesting && m_fields->silent && m_fields->requestKey == key) failScan();
            return;
        }
        bool ours = !m_fields->exiting && m_fields->requesting && key && m_fields->requestKey == key;
        LevelBrowserLayer::loadLevelsFailed(key, type);
        if (ours) failScan();
        else if (!m_fields->requesting) {
            m_fields->nativePagePending = false;
            syncControls();
        }
    }

    void finishSilent(float) {
        if (!m_fields->requesting || !m_fields->silent || !m_fields->raw.data() || m_fields->exiting) return;
        if (m_fields->responseTotal <= 0) {
            if (auto info = GameLevelManager::sharedState()->getPageInfo(m_fields->requestKey.c_str()))
                m_fields->responseTotal = parseTotal(info);
        }
        consume();
    }

    void consume() {
        auto raw = m_fields->raw;
        if (!raw.data() || !m_fields->requesting) return;
        unschedule(schedule_selector(BetterBrowser::requestTimeout));
        m_fields->requesting = false;
        m_fields->pendingPage = nullptr;
        m_fields->raw = nullptr;
        auto manager = GameLevelManager::sharedState();
        std::vector<std::string> identities;
        for (unsigned i = 0; i < raw->count(); ++i) {
            auto level = typeinfo_cast<GJGameLevel*>(raw->objectAtIndex(i));
            if (!level || level->m_levelID.value() <= 0) continue;
            int id = level->m_levelID.value();
            int timely = 0;
            bool match;
            if (replay(m_fields->base.data())) {
                timely = level->m_recallDailyID > 0 ? level->m_recallDailyID : level->m_dailyID.value();
                match = fresh::replayMatches(m_fields->query, level->m_levelName, id, timely);
            } else {
                auto saved = manager->getSavedLevel(id);
                bool progress = hasProgress(saved) || hasProgress(level) ||
                    GameStatsManager::sharedState()->hasCompletedOnlineLevel(id);
                bool downloaded = manager->hasDownloadedLevel(id) || hasDownload(saved) || hasDownload(level);
                match = fresh::matches(m_fields->mode, progress, downloaded);
            }
            identities.push_back(std::to_string(id) + ":" + std::to_string(timely));
            if (match && m_fields->paging.accept(id, timely)) m_fields->matches->addObject(level);
        }
        // If the server returns the same page under a different key, stop.
        std::sort(identities.begin(), identities.end());
        std::string signature;
        for (auto const& identity : identities) signature += identity + ";";
        bool repeated = !m_fields->paging.acceptPage(signature);
        int total = m_fields->silent ? m_fields->responseTotal : m_itemCount;
        if (!m_fields->silent) {
            if (auto info = manager->getPageInfo(m_fields->requestKey.c_str())) {
                auto cachedTotal = parseTotal(info);
                if (cachedTotal > 0) total = cachedTotal;
            }
        }
        m_fields->paging.consumed(static_cast<int>(raw->count()), total);
        if (repeated || m_fields->firstPageWasLocal) m_fields->paging.exhausted = true;
        if (m_fields->firstPageWasLocal) {
            m_fields->localReplay = true;
            // Defer until native loadPage has returned; then use all locally
            // available entries rather than just its first slice.
        }
        if (!m_fields->inNativeLoad) continueOrRender();
    }

    void continueOrRender() {
        if (!m_fields->ready || m_fields->exiting) return;
        if (m_fields->firstPageWasLocal && replay(m_fields->base.data())) {
            auto base = m_fields->base;
            searchLocalReplay(base.data());
            return;
        }
        if (!m_fields->error && m_fields->paging.shouldScan(matchCount(), replay(m_fields->base.data()) ? fresh::replayBatchLimit : fresh::batchLimit)) {
            m_fields->busy = true;
            // Don't recurse into the engine or flood GD's endpoints. At most
            // one outstanding request; a new batch requires a user action.
            unschedule(schedule_selector(BetterBrowser::advance));
            scheduleOnce(schedule_selector(BetterBrowser::advance), 1.0f);
            syncControls();
        } else render();
    }
    void advance(float) {
        if (!m_fields->busy || m_fields->requesting || m_fields->exiting) return;
        requestNext();
    }

    void render() {
        if (!m_fields->ready || !m_fields->base.data() || m_fields->exiting) return;
        m_fields->busy = false;
        auto& p = m_fields->paging;
        auto count = matchCount();
        if (p.exhausted && p.page > 0 && p.start() >= count) --p.page;
        auto page = CCArray::create();
        for (auto i = p.start(); i < std::min<std::size_t>(p.end(), count); ++i)
            page->addObject(m_fields->matches->objectAtIndex(static_cast<unsigned>(i)));
        LevelBrowserLayer::setupLevelBrowser(page);
        syncControls();
    }

    void onNextPage(CCObject* sender) {
        if (!active() || !m_fields->base.data()) { LevelBrowserLayer::onNextPage(sender); return; }
        if (m_fields->busy) return;
        auto& p = m_fields->paging;
        if (!p.hasNext(matchCount())) return;
        // Continue filling the same incomplete page after a scan cap or error.
        if (p.full(matchCount())) ++p.page;
        p.batch = 0;
        m_fields->error = false;
        continueOrRender();
    }
    void onPrevPage(CCObject* sender) {
        if (!active() || !m_fields->base.data()) { LevelBrowserLayer::onPrevPage(sender); return; }
        if (m_fields->busy || m_fields->paging.page <= 0) return;
        --m_fields->paging.page;
        render();
    }
    void onGoToPage(CCObject* sender) {
        if (!active()) LevelBrowserLayer::onGoToPage(sender);
    }
    void onGoToLastPage(CCObject* sender) {
        if (!active()) LevelBrowserLayer::onGoToLastPage(sender);
    }
    void onSafeMode(CCObject* sender) {
        if (m_fields->busy || m_fields->nativePagePending) return;
        if (replay(m_searchObject) && !m_fields->query.empty()) {
            m_fields->query.clear();
            restoreNavigation();
            resetScan();
            m_fields->base = nullptr;
            m_fields->localReplay = false;
        }
        LevelBrowserLayer::onSafeMode(sender);
    }
    void onRefresh(CCObject* sender) {
        if (!active() || !m_fields->base.data()) { LevelBrowserLayer::onRefresh(sender); return; }
        if (m_fields->busy) return;
        auto base = m_fields->base;
        if (m_fields->localSearchResults) searchLocalReplay(base.data());
        else start(base.data());
    }
    void onBack(CCObject* sender) {
        m_fields->exiting = true;
        unschedule(schedule_selector(BetterBrowser::advance));
        unschedule(schedule_selector(BetterBrowser::requestTimeout));
        unschedule(schedule_selector(BetterBrowser::finishSilent));
        LevelBrowserLayer::onBack(sender);
    }

    void searchLocalReplay(GJSearchObject* search) {
        Ref<GJSearchObject> original = search;
        Ref<CCArray> visible = m_levels;
        resetScan();
        m_fields->base = original->getPageObject(0);
        if (!m_fields->base.data()) return;
        m_fields->base->m_searchMode = original->m_searchMode;
        m_fields->localSearchResults = true;
        int category = replayCategory(original->m_searchType);
        std::vector<GJGameLevel*> found;
        auto add = [&](GJGameLevel* level, bool visibleEntry) {
            if (!level || level->m_levelID.value() <= 0) return;
            int timed = replayID(level);
            if (!visibleEntry && fresh::timedCategory(timed) != category) return;
            int id = level->m_levelID.value();
            if (fresh::replayMatches(m_fields->query, level->m_levelName, id, timed) &&
                m_fields->paging.accept(id, timed)) found.push_back(level);
        };
        // Search the entire local timed-level dictionary, not only the visible
        // ten results. Do not edit entries or call any unlock/download API.
        if (visible.data()) for (unsigned i = 0; i < visible->count(); ++i)
            add(typeinfo_cast<GJGameLevel*>(visible->objectAtIndex(i)), true);
        if (auto dict = GameLevelManager::sharedState()->m_dailyLevels) {
            CCDictElement* entry = nullptr;
            CCDICT_FOREACH(dict, entry) {
                add(typeinfo_cast<GJGameLevel*>(entry->getObject()), false);
            }
        }
        std::stable_sort(found.begin(), found.end(), [](GJGameLevel* a, GJGameLevel* b) {
            return replayID(a) > replayID(b);
        });
        for (auto level : found) m_fields->matches->addObject(level);
        m_fields->paging.exhausted = true;
        render();
    }
    void restoreNavigation() {
        if (m_pageBtn) { m_pageBtn->setVisible(true); m_pageBtn->setEnabled(true); }
        if (m_lastBtn) m_lastBtn->setEnabled(true);
        if (m_rightArrow) m_rightArrow->setEnabled(true);
        if (m_leftArrow) m_leftArrow->setEnabled(true);
        if (m_refreshBtn) m_refreshBtn->setEnabled(true);
    }
    void onReplaySearch(CCObject*) {
        if (!replay(m_searchObject) || m_fields->busy || m_fields->nativePagePending) return;
        Ref<LevelBrowserLayer> keep = this;
        if (auto popup = ReplaySearchPopup::create(m_fields->query, [this, keep](std::string query) {
            if (!replay(m_searchObject) || m_fields->busy || m_fields->exiting) return;
            Ref<GJSearchObject> search = m_searchObject->getPageObject(0);
            if (!search.data()) return;
            search->m_searchMode = m_searchObject->m_searchMode;
            m_fields->query = fresh::normalize(query);
            if (m_fields->query.empty()) {
                restoreNavigation();
                loadPage(search.data());
            } else if (m_fields->localReplay || m_fields->localSearchResults) {
                searchLocalReplay(search.data());
            } else {
                // Always keep the original archive search query and mode.
                // Do not pass a name to a native archive endpoint that may
                // ignore it; match actual returned replay entries locally.
                start(search.data());
            }
        })) popup->show();
    }
};
