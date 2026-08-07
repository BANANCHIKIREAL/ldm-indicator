#include <Geode/Geode.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include <eclipse.eclipse-menu/include/eclipse.hpp>

#include "CategoryExt.hpp"

using namespace geode::prelude;

namespace {
constexpr int ENABLED_TAG = 1;
constexpr int CLICK_TO_TOGGLE_TAG = 2;
constexpr int WHITE_BACKGROUND_TAG = 3;
constexpr int LEVEL_CARDS_TAG = 4;
constexpr int ANCHOR_CARDS_TAG = 5;

char const* settingKeyForTag(int tag) {
    switch (tag) {
        case ENABLED_TAG: return "enabled";
        case CLICK_TO_TOGGLE_TAG: return "click-to-toggle";
        case WHITE_BACKGROUND_TAG: return "white-background";
        case LEVEL_CARDS_TAG: return "show-on-level-cards";
        case ANCHOR_CARDS_TAG: return "anchor-cards-to-view";
        default: return nullptr;
    }
}

class QOLSettingsController final : public CCNode {
public:
    static QOLSettingsController* create() {
        auto controller = new QOLSettingsController();
        if (controller && controller->init()) {
            controller->autorelease();
            return controller;
        }
        CC_SAFE_DELETE(controller);
        return nullptr;
    }

    void onToggle(CCObject* sender) {
        auto toggle = typeinfo_cast<CCMenuItemToggler*>(sender);
        if (!toggle) {
            return;
        }

        if (auto key = settingKeyForTag(toggle->getTag())) {
            Mod::get()->setSettingValue<bool>(key, toggle->isToggled());
        }
    }

    void onOpenFullSettings(CCObject*) {
        geode::openSettingsPopup(Mod::get());
    }
};

void addQOLToggle(
    CCMenu* menu,
    QOLSettingsController* controller,
    char const* title,
    char const* settingKey,
    int tag,
    float y
) {
    auto toggle = CCMenuItemToggler::createWithStandardSprites(
        controller,
        menu_selector(QOLSettingsController::onToggle),
        .65f
    );
    toggle->setTag(tag);
    toggle->toggle(Mod::get()->getSettingValue<bool>(settingKey));
    toggle->setPosition({48.f, y});
    menu->addChild(toggle);

    auto label = CCLabelBMFont::create(title, "bigFont.fnt");
    label->setAnchorPoint({0.f, .5f});
    label->setPosition({68.f, y});
    label->setScale(.38f);
    menu->addChild(label);
}

void populateQOLSettings(CCMenu* menu) {
    auto controller = QOLSettingsController::create();
    menu->addChild(controller);

    auto title = CCLabelBMFont::create("LDM Indicator", "goldFont.fnt");
    title->setPosition({170.f, 228.f});
    title->setScale(.65f);
    menu->addChild(title);

    addQOLToggle(menu, controller, "Enable Indicator", "enabled", ENABLED_TAG, 190.f);
    addQOLToggle(menu, controller, "Click to Toggle LDM", "click-to-toggle", CLICK_TO_TOGGLE_TAG, 160.f);
    addQOLToggle(menu, controller, "White Background", "white-background", WHITE_BACKGROUND_TAG, 130.f);
    addQOLToggle(menu, controller, "Show on Level Cards", "show-on-level-cards", LEVEL_CARDS_TAG, 100.f);
    addQOLToggle(menu, controller, "Anchor Above View", "anchor-cards-to-view", ANCHOR_CARDS_TAG, 70.f);

    auto settingsLabel = CCLabelBMFont::create("Open Full Settings", "bigFont.fnt");
    settingsLabel->setScale(.42f);
    auto settingsButton = CCMenuItemSpriteExtra::create(
        settingsLabel,
        controller,
        menu_selector(QOLSettingsController::onOpenFullSettings)
    );
    settingsButton->setPosition({170.f, 34.f});
    menu->addChild(settingsButton);
}

void registerEclipseSettings() {
    auto tab = eclipse::MenuTab::find("LDM Indicator");
    for (auto key : {
        "enabled",
        "click-to-toggle",
        "white-background",
        "show-on-level-cards",
        "anchor-cards-to-view",
    }) {
        if (auto setting = Mod::get()->getSetting(key)) {
            tab.addModSettingToggle(setting);
        }
    }
    tab.addButton("Open Full Settings", [] {
        geode::openSettingsPopup(Mod::get());
    });
}

void registerQOLModSettings() {
    qolmod::ext::addCustomCategory({
        .apiVersion = 1,
        .displayName = "LDM Indicator",
        .iconSpr = (Mod::get()->getResourcesDir() / "qol-icon.png").string(),
        .categoryID = "bananchikireal.ldm-indicator/settings",
        .customFunc = [](CCMenu* menu) {
            populateQOLSettings(menu);
        },
    });
}
}

$execute {
    if (Loader::get()->isModLoaded("eclipse.eclipse-menu")) {
        registerEclipseSettings();
    }
    if (Loader::get()->isModLoaded("thesillydoggo.qolmod")) {
        registerQOLModSettings();
    }
}
