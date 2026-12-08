#include <Geode/Geode.hpp>
#include <Geode/modify/LevelBrowserLayer.hpp>
#include <Geode/binding/GameLevelManager.hpp>
#include <Geode/binding/GJGameLevel.hpp>
#include <Geode/binding/GJSearchObject.hpp>
#include <Geode/binding/ButtonSprite.hpp>
#include <Geode/binding/CCMenuItemSpriteExtra.hpp>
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

class $modify(FreshBrowser, LevelBrowserLayer) {
    struct Fields {
        fresh::Mode mode = fresh::Mode::All;
        Ref<CCArray> originalPage;
        CCMenu* filterMenu = nullptr;
        ButtonSprite* buttonSprite = nullptr;
        CCLabelBMFont* countLabel = nullptr;
        bool ready = false;
    };

    bool init(GJSearchObject* search) {
        m_fields->mode = fresh::fromInt(Mod::get()->getSavedValue<int>("filter-mode", 0));
        if (!LevelBrowserLayer::init(search)) return false;

        if (!supported(m_searchObject)) return true;
        auto size = CCDirector::sharedDirector()->getWinSize();
        auto menu = CCMenu::create();
        menu->setID("fresh-levels-menu"_spr);
        menu->setPosition({size.width / 2.f, 15.f});
        addChild(menu, 50);
        m_fields->filterMenu = menu;

        // A fixed-size native GD button avoids changing the touch target
        // when the mode label changes.
        auto sprite = ButtonSprite::create("All Levels", 150, true, "bigFont.fnt", "GJ_button_01.png", 30.f, .65f);
        sprite->setScale(.62f);
        m_fields->buttonSprite = sprite;
        auto button = CCMenuItemSpriteExtra::create(sprite, this, menu_selector(FreshBrowser::onCycleFilter));
        button->setID("fresh-levels-mode"_spr);
        button->setPosition({-24.f, 0.f});
        menu->addChild(button);

        auto count = CCLabelBMFont::create("", "goldFont.fnt");
        count->setScale(.42f);
        count->setAnchorPoint({0.f, .5f});
        count->setPosition({29.f, 0.f});
        menu->addChild(count);
        m_fields->countLabel = count;
        m_fields->ready = true;
        // init may already have requested or displayed the first page.
        if (m_fields->originalPage.data()) {
            auto page = m_fields->originalPage;
            this->setupLevelBrowser(page.data());
        } else {
            updateFilterUI(0, 0, false);
        }
        return true;
    }

    void updateFilterUI(unsigned shown, unsigned total, bool loaded) {
        if (!m_fields->ready) return;
        m_fields->filterMenu->setVisible(supported(m_searchObject));
        m_fields->buttonSprite->setString(fresh::label(m_fields->mode));
        if (!loaded || m_fields->mode == fresh::Mode::All) {
            m_fields->countLabel->setString("");
        } else {
            auto text = fmt::format("{}/{}", shown, total);
            m_fields->countLabel->setString(text.c_str());
        }
    }

    void onCycleFilter(CCObject*) {
        m_fields->mode = fresh::next(m_fields->mode);
        Mod::get()->setSavedValue("filter-mode", static_cast<int>(m_fields->mode));
        // Keep a retained reference across the rebuild; never mutate the
        // server's cached result array or the local level database.
        auto page = m_fields->originalPage;
        if (page.data()) {
            this->setupLevelBrowser(page.data());
        } else {
            updateFilterUI(0, 0, false);
        }
    }

    void setupLevelBrowser(CCArray* items) {
        if (!supported(m_searchObject)) {
            m_fields->originalPage = nullptr;
            LevelBrowserLayer::setupLevelBrowser(items);
            updateFilterUI(0, 0, false);
            return;
        }
        if (!items) {
            m_fields->originalPage = nullptr;
            LevelBrowserLayer::setupLevelBrowser(items);
            updateFilterUI(0, 0, false);
            return;
        }

        // Retain the unfiltered source, including when the filter is off.
        if (m_fields->originalPage.data() != items) m_fields->originalPage = items;
        auto mode = m_fields->mode;
        if (mode == fresh::Mode::All) {
            LevelBrowserLayer::setupLevelBrowser(items);
            updateFilterUI(items->count(), items->count(), true);
            return;
        }

        auto filtered = CCArray::create();
        auto manager = GameLevelManager::sharedState();
        for (unsigned i = 0; i < items->count(); ++i) {
            auto object = items->objectAtIndex(i);
            auto level = typeinfo_cast<GJGameLevel*>(object);
            // Preserve unknown cell types rather than casting unsafely.
            if (!level || level->m_levelID.value() <= 0) {
                filtered->addObject(object);
                continue;
            }
            auto saved = manager->getSavedLevel(level->m_levelID.value());
            auto progress = hasProgress(saved) || hasProgress(level);
            auto downloaded = hasDownload(saved);
            if (fresh::matches(mode, progress, downloaded)) filtered->addObject(level);
        }
        auto shown = filtered->count();
        auto total = items->count();
        LevelBrowserLayer::setupLevelBrowser(filtered);
        updateFilterUI(shown, total, true);
    }
};
