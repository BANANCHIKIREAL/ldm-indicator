#include <Geode/Geode.hpp>
#include <Geode/modify/LevelCell.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include <optional>
#include <string>

using namespace geode::prelude;

namespace {
constexpr ccColor3B LDM_ON_COLOR = {46, 170, 78};
constexpr ccColor3B LDM_OFF_COLOR = {190, 55, 55};
constexpr ccColor3B WHITE_BACKGROUND_COLOR = {255, 255, 255};
constexpr ccColor3B LIGHT_TEXT_COLOR = {255, 255, 255};
constexpr ccColor3B DARK_TEXT_COLOR = {25, 25, 25};
constexpr char const* SAVED_STATE_PREFIX = "level-ldm-state-";

int getLevelID(GJGameLevel* level) {
    return level ? static_cast<int>(level->m_levelID) : 0;
}

std::string savedStateKey(int levelID) {
    return std::string(SAVED_STATE_PREFIX) + std::to_string(levelID);
}

std::optional<bool> getSavedLDMState(GJGameLevel* level) {
    auto const levelID = getLevelID(level);
    if (levelID <= 0) {
        return std::nullopt;
    }

    auto const key = savedStateKey(levelID);
    if (!Mod::get()->hasSavedValue(key)) {
        return std::nullopt;
    }
    return Mod::get()->getSavedValue<bool>(key);
}

bool applySavedLDMState(GJGameLevel* level) {
    if (!level) {
        return false;
    }
    if (auto saved = getSavedLDMState(level)) {
        level->m_lowDetailModeToggled = *saved;
    }
    return level->m_lowDetailModeToggled;
}

void synchronizeSavedLevelCopies(GJGameLevel* level, bool enabled) {
    if (!level) {
        return;
    }

    level->m_lowDetailModeToggled = enabled;
    auto const levelID = getLevelID(level);
    if (levelID <= 0) {
        return;
    }

    Mod::get()->setSavedValue(savedStateKey(levelID), enabled);

    auto manager = GameLevelManager::sharedState();
    if (auto savedLevel = manager->getSavedLevel(levelID)) {
        savedLevel->m_lowDetailModeToggled = enabled;
    }
    if (auto savedDaily = manager->getSavedDailyLevelFromLevelID(levelID)) {
        savedDaily->m_lowDetailModeToggled = enabled;
    }
}

CCNode* createBadge(char const* text, CCSize const& size, float labelScale) {
    auto badge = CCNode::create();
    badge->setID("ldm-badge"_spr);
    badge->setContentSize(size);

    auto stencil = CCScale9Sprite::create("square02_001.png");
    stencil->setContentSize(size);
    stencil->setPosition(size / 2.f);

    auto background = CCClippingNode::create(stencil);
    background->setContentSize(size);
    background->setAlphaThreshold(.05f);
    background->setID("background"_spr);

    auto fill = CCLayerColor::create(
        {LDM_ON_COLOR.r, LDM_ON_COLOR.g, LDM_ON_COLOR.b, 210},
        size.width,
        size.height
    );
    fill->setID("fill"_spr);
    background->addChild(fill);
    badge->addChild(background);

    auto label = CCLabelBMFont::create(text, "bigFont.fnt");
    label->setID("label"_spr);
    label->setScale(labelScale);
    label->setPosition(badge->getContentSize() / 2.f);
    badge->addChild(label, 1);

    return badge;
}

void updateBadgeAppearance(CCNode* badge, bool ldmEnabled) {
    if (!badge) {
        return;
    }

    auto const whiteBackground = Mod::get()->getSettingValue<bool>("white-background");

    if (auto background = typeinfo_cast<CCClippingNode*>(badge->getChildByID("background"_spr))) {
        if (auto fill = typeinfo_cast<CCLayerColor*>(background->getChildByID("fill"_spr))) {
            fill->setColor(
                whiteBackground
                    ? WHITE_BACKGROUND_COLOR
                    : (ldmEnabled ? LDM_ON_COLOR : LDM_OFF_COLOR)
            );
            fill->setOpacity(whiteBackground ? 255 : 210);
        }
    }

    if (auto label = typeinfo_cast<CCLabelBMFont*>(badge->getChildByID("label"_spr))) {
        label->setString(ldmEnabled ? "LDM ON" : "LDM OFF");
        label->setColor(whiteBackground ? DARK_TEXT_COLOR : LIGHT_TEXT_COLOR);
    }
}
}

class $modify(LDMIndicatorLevelCell, LevelCell) {
    struct Fields {
        CCNode* badge = nullptr;
        CCMenuItemSpriteExtra* badgeButton = nullptr;
    };

    void onToggleLDM(CCObject*) {
        if (!m_level || !Mod::get()->getSettingValue<bool>("click-to-toggle")) {
            return;
        }

        auto const nextState = !applySavedLDMState(m_level);
        synchronizeSavedLevelCopies(m_level, nextState);
        updateLDMBadge();
    }

    void updateLDMBadge() {
        if (!m_fields->badge || !m_fields->badgeButton || !m_level) {
            return;
        }

        auto const indicatorEnabled = Mod::get()->getSettingValue<bool>("enabled") &&
            Mod::get()->getSettingValue<bool>("show-on-level-cards");
        auto const clickToToggle = Mod::get()->getSettingValue<bool>("click-to-toggle");
        m_fields->badgeButton->setVisible(indicatorEnabled);
        m_fields->badgeButton->setEnabled(indicatorEnabled && clickToToggle);
        if (indicatorEnabled) {
            updateBadgeAppearance(m_fields->badge, applySavedLDMState(m_level));
        }
    }

    void positionLDMBadge() {
        if (!m_fields->badgeButton || !m_fields->badgeButton->getParent()) {
            return;
        }

        auto parent = m_fields->badgeButton->getParent();
        if (Mod::get()->getSettingValue<bool>("anchor-cards-to-view") && m_button) {
            auto const buttonSize = m_button->getContentSize();
            auto const buttonTopWorld = m_button->convertToWorldSpace({
                buttonSize.width / 2.f,
                buttonSize.height,
            });
            auto const buttonTopInMenu = parent->convertToNodeSpace(buttonTopWorld);
            auto const badgeHeight = m_fields->badge->getContentSize().height;
            m_fields->badgeButton->setPosition({
                buttonTopInMenu.x,
                buttonTopInMenu.y + badgeHeight / 2.f + 2.f,
            });
            return;
        }

        auto const size = getContentSize();
        auto const positionX = Mod::get()->getSettingValue<int64_t>("card-position-x");
        auto const positionY = Mod::get()->getSettingValue<int64_t>("card-position-y");
        auto const manualWorld = convertToWorldSpace({
            size.width * static_cast<float>(positionX) / 100.f,
            size.height * static_cast<float>(positionY) / 100.f,
        });
        m_fields->badgeButton->setPosition(parent->convertToNodeSpace(manualWorld));
    }

    void loadFromLevel(GJGameLevel* level) {
        applySavedLDMState(level);
        LevelCell::loadFromLevel(level);

        if (!m_mainMenu) {
            return;
        }

        if (auto oldButton = m_mainMenu->getChildByID("level-card-ldm-button"_spr)) {
            oldButton->removeFromParentAndCleanup(true);
        }

        m_fields->badge = createBadge("LDM OFF", {52.f, 16.f}, .27f);
        m_fields->badgeButton = CCMenuItemSpriteExtra::create(
            m_fields->badge,
            this,
            menu_selector(LDMIndicatorLevelCell::onToggleLDM)
        );
        m_fields->badgeButton->setID("level-card-ldm-button"_spr);
        m_mainMenu->addChild(m_fields->badgeButton, 100);

        positionLDMBadge();
        updateLDMBadge();
    }

    void draw() {
        LevelCell::draw();

        positionLDMBadge();
        updateLDMBadge();
    }
};

class $modify(LDMIndicatorLevelInfoLayer, LevelInfoLayer) {
    struct Fields {
        CCNode* badge = nullptr;
        CCMenuItemSpriteExtra* badgeButton = nullptr;
    };

    void onToggleLDM(CCObject*) {
        if (!m_level || !Mod::get()->getSettingValue<bool>("click-to-toggle")) {
            return;
        }

        auto const nextState = !applySavedLDMState(m_level);
        synchronizeSavedLevelCopies(m_level, nextState);
        updateLDMBadge(0.f);
    }

    void updateLDMBadge(float) {
        if (!m_fields->badge || !m_fields->badgeButton || !m_level) {
            return;
        }

        auto const indicatorEnabled = Mod::get()->getSettingValue<bool>("enabled");
        auto const clickToToggle = Mod::get()->getSettingValue<bool>("click-to-toggle");
        m_fields->badgeButton->setVisible(indicatorEnabled);
        m_fields->badgeButton->setEnabled(indicatorEnabled && clickToToggle);
        if (!indicatorEnabled) {
            return;
        }

        updateBadgeAppearance(m_fields->badge, applySavedLDMState(m_level));

        auto const winSize = CCDirector::sharedDirector()->getWinSize();
        auto const positionX = Mod::get()->getSettingValue<int64_t>("position-x");
        auto const positionY = Mod::get()->getSettingValue<int64_t>("position-y");
        m_fields->badgeButton->setPosition({
            winSize.width * static_cast<float>(positionX) / 100.f,
            winSize.height * static_cast<float>(positionY) / 100.f,
        });
    }

    bool init(GJGameLevel* level, bool challenge) {
        applySavedLDMState(level);
        if (!LevelInfoLayer::init(level, challenge)) {
            return false;
        }
        applySavedLDMState(m_level);

        m_fields->badge = createBadge("LDM OFF", {70.f, 20.f}, .34f);
        m_fields->badge->setID("level-info-ldm-badge"_spr);

        m_fields->badgeButton = CCMenuItemSpriteExtra::create(
            m_fields->badge,
            this,
            menu_selector(LDMIndicatorLevelInfoLayer::onToggleLDM)
        );
        m_fields->badgeButton->setID("level-info-ldm-button"_spr);

        auto menu = CCMenu::create();
        menu->setID("level-info-ldm-menu"_spr);
        menu->setPosition({0.f, 0.f});
        menu->addChild(m_fields->badgeButton);
        addChild(menu, 100);

        updateLDMBadge(0.f);
        schedule(schedule_selector(LDMIndicatorLevelInfoLayer::updateLDMBadge), .1f);
        return true;
    }
};

class $modify(LDMIndicatorPlayLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        applySavedLDMState(level);
        return PlayLayer::init(level, useReplay, dontCreateObjects);
    }
};
