#include <Geode/Geode.hpp>
#include <Geode/modify/LevelBrowserLayer.hpp>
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
            auto hint = CCLabelBMFont::create("Use # for replay number", "goldFont.fnt");
            hint->setScale(.48f);
            hint->setPosition({142.5f, 63.f});
            m_mainLayer->addChild(hint);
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
        CCMenu* filterMenu = nullptr;
        ButtonSprite* modeSprite = nullptr;
        CCMenuItemSpriteExtra* modeButton = nullptr;
        CCMenu* replayMenu = nullptr;
        CCMenuItemSpriteExtra* replayButton = nullptr;
        bool ready = false;
        bool busy = false;
        bool requesting = false;
        bool inNativeLoad = false;
        bool inCallback = false;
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
        m_fields->mode = fresh::fromInt(Mod::get()->getSavedValue<int>("filter-mode", 0));
        if (!LevelBrowserLayer::init(search)) return false;
        auto size = CCDirector::sharedDirector()->getWinSize();
        if (supported(m_searchObject)) {
            auto menu = CCMenu::create();
            menu->setID("fresh-levels-menu"_spr);
            menu->setPosition({size.width / 2.f, 15.f});
            addChild(menu, 50);
            m_fields->filterMenu = menu;
            auto sprite = ButtonSprite::create("All Levels", 150, true, "bigFont.fnt", "GJ_button_01.png", 30.f, .65f);
            sprite->setScale(.62f);
            m_fields->modeSprite = sprite;
            auto button = CCMenuItemSpriteExtra::create(sprite, this, menu_selector(BetterBrowser::onCycleFilter));
            button->setID("fresh-levels-mode"_spr);
            button->setPosition({0.f, 0.f});
            menu->addChild(button);
            m_fields->modeButton = button;
        }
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
            auto sprite = CCSprite::createWithSpriteFrameName("GJ_findBtn_001.png");
            CCNode* icon = sprite;
            if (sprite) sprite->setScale(.8f);
            else {
                auto fallback = ButtonSprite::create("Find", 45, true, "bigFont.fnt", "GJ_button_01.png", 25.f, .55f);
                fallback->setScale(.72f);
                icon = fallback;
            }
            auto button = CCMenuItemSpriteExtra::create(icon, this, menu_selector(BetterBrowser::onReplaySearch));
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
        if (m_fields->filterMenu) {
            m_fields->filterMenu->setVisible(supported(m_searchObject));
            m_fields->modeSprite->setString(fresh::label(m_fields->mode));
            m_fields->modeButton->updateSprite();
            m_fields->modeButton->setEnabled(!m_fields->busy && !m_fields->nativePagePending);
        }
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
            else if (p.exhausted && count == 0) text = "No matches";
            else if (!p.full(count) && !p.exhausted) text = "More results: press next";
            else text = fmt::format("Filtered page {}", p.page + 1);
            m_countText->setString(text.c_str());
        }
    }

    void resetScan() {
        unschedule(schedule_selector(BetterBrowser::advance));
        unschedule(schedule_selector(BetterBrowser::requestTimeout));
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
        m_fields->busy = true;
        requestNext();
    }

    // Any native change of search/folder/replay mode starts a fresh scan.
    void loadPage(GJSearchObject* search) {
        if (m_fields->exiting || !search) { LevelBrowserLayer::loadPage(search); return; }
        if (m_fields->inNativeLoad) { LevelBrowserLayer::loadPage(search); return; }
        if (activeFor(search)) { start(search); return; }
        resetScan();
        m_fields->base = nullptr;
        m_fields->nativePagePending = supported(search) || replay(search);
        LevelBrowserLayer::loadPage(search);
        syncControls();
    }

    void requestNext() {
        if (!m_fields->base.data() || m_fields->exiting) return;
        auto page = m_fields->base->getPageObject(m_fields->paging.nextSource);
        if (!page) { m_fields->error = true; render(); return; }
        m_fields->raw = nullptr;
        m_fields->requesting = true;
        m_fields->requestKey = page->getKey();
        m_fields->busy = true;
        m_fields->inNativeLoad = true;
        LevelBrowserLayer::loadPage(page);
        m_fields->inNativeLoad = false;
        // A cached or local page may call setup synchronously, whereas online
        // requests finish through the native LevelManagerDelegate callbacks.
        if (m_fields->requesting && m_fields->raw.data()) consume();
        else if (!m_fields->requesting) continueOrRender();
        else {
            // A slow request gets a status message; do not overlap it with retries.
            scheduleOnce(schedule_selector(BetterBrowser::requestTimeout), 25.f);
            syncControls();
        }
    }

    void requestTimeout(float) {
        if (!m_fields->requesting || m_fields->exiting) return;
        if (m_countText) m_countText->setString("Slow response - back to cancel");
    }

    void setupLevelBrowser(CCArray* items) {
        if (m_fields->requesting && items && (m_fields->inNativeLoad || m_fields->inCallback) && (items->count() > 0 || m_fields->inCallback || (replay(m_searchObject) && m_itemCount == 0))) {
            // Native arrays are retained, never edited. This hook may also be
            // invoked to clear a loading list, so ignore an empty placeholder.
            m_fields->raw = items;
        }
        if (!m_fields->requesting && items) m_fields->nativePagePending = false;
        LevelBrowserLayer::setupLevelBrowser(items);
    }

    void loadLevelsFinished(CCArray* levels, char const* key, int type) {
        bool ours = !m_fields->exiting && m_fields->requesting && key && m_fields->requestKey == key;
        m_fields->inCallback = ours;
        LevelBrowserLayer::loadLevelsFinished(levels, key, type);
        m_fields->inCallback = false;
        if (ours && m_fields->requesting) {
            if (!m_fields->raw.data()) m_fields->raw = levels ? levels : CCArray::create();
            if (!m_fields->inNativeLoad) consume();
        } else if (!m_fields->requesting) {
            m_fields->nativePagePending = false;
            syncControls();
        }
    }

    void loadLevelsFailed(char const* key, int type) {
        bool ours = !m_fields->exiting && m_fields->requesting && key && m_fields->requestKey == key;
        LevelBrowserLayer::loadLevelsFailed(key, type);
        if (ours) {
            unschedule(schedule_selector(BetterBrowser::requestTimeout));
            m_fields->requesting = false;
            m_fields->error = true;
            if (!m_fields->inNativeLoad) render();
        } else if (!m_fields->requesting) {
            m_fields->nativePagePending = false;
            syncControls();
        }
    }

    void consume() {
        auto raw = m_fields->raw;
        if (!raw.data() || !m_fields->requesting) return;
        unschedule(schedule_selector(BetterBrowser::requestTimeout));
        m_fields->requesting = false;
        m_fields->raw = nullptr;
        auto manager = GameLevelManager::sharedState();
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
                match = fresh::matches(m_fields->mode, hasProgress(saved) || hasProgress(level), hasDownload(saved));
            }
            if (match && m_fields->paging.accept(id, timely)) m_fields->matches->addObject(level);
        }
        m_fields->paging.consumed(static_cast<int>(raw->count()), m_itemCount);
        if (!m_fields->inNativeLoad) continueOrRender();
    }

    void continueOrRender() {
        if (!m_fields->ready || m_fields->exiting) return;
        if (!m_fields->error && m_fields->paging.shouldScan(matchCount())) {
            m_fields->busy = true;
            // Don't recurse into the engine or flood GD's endpoints. At most
            // one outstanding request; a new batch requires a user action.
            unschedule(schedule_selector(BetterBrowser::advance));
            scheduleOnce(schedule_selector(BetterBrowser::advance), .65f);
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
    void onRefresh(CCObject* sender) {
        if (!active() || !m_fields->base.data()) { LevelBrowserLayer::onRefresh(sender); return; }
        if (m_fields->busy) return;
        auto base = m_fields->base;
        start(base.data());
    }
    void onBack(CCObject* sender) {
        m_fields->exiting = true;
        unschedule(schedule_selector(BetterBrowser::advance));
        unschedule(schedule_selector(BetterBrowser::requestTimeout));
        LevelBrowserLayer::onBack(sender);
    }

    void onCycleFilter(CCObject*) {
        if (!supported(m_searchObject) || m_fields->busy || m_fields->nativePagePending) return;
        Ref<GJSearchObject> search = m_searchObject->getPageObject(0);
        m_fields->mode = fresh::next(m_fields->mode);
        Mod::get()->setSavedValue("filter-mode", static_cast<int>(m_fields->mode));
        // Restore native navigation when disabling the filter.
        if (m_fields->mode == fresh::Mode::All) restoreNavigation();
        loadPage(search.data());
        syncControls();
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
            m_fields->query = fresh::normalize(query);
            if (m_fields->query.empty()) restoreNavigation();
            loadPage(search.data());
        })) popup->show();
    }
};
