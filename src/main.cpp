#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/ui/TextInput.hpp>
#include <algorithm>

using namespace geode::prelude;

struct Stat { char const* name; char const* key; };
static constexpr Stat STATS[] = {
    {"Diamonds", "13"}, {"Orbs", "14"}, {"Secret Coins", "8"}, {"User Coins", "12"},
    {"Stars", "6"}, {"Moons", "28"}, {"Shards", "29"}, {"Demon Keys", "21"}
};

static void addButton(CCMenu* menu, char const* text, CCPoint pos, std::function<void()> action) {
    auto sprite = ButtonSprite::create(text);
    sprite->setScale(.55f);
    auto button = CCMenuItemExt::createSpriteExtra(sprite, [action](auto) { action(); });
    button->setPosition(pos);
    menu->addChild(button);
}

class StatPopup : public Popup {
    TextInput* m_amount = nullptr;

    int amount() {
        return numFromString<int>(m_amount->getString()).unwrapOr(0);
    }

    bool init() {
        if (!Popup::init(380.f, 290.f)) return false;
        this->setTitle("Stat Buttons");

        m_amount = TextInput::create(140.f, "Amount");
        m_amount->setCommonFilter(CommonFilter::Uint);
        m_amount->setString("100");
        m_amount->setPosition({190.f, 240.f});
        m_mainLayer->addChild(m_amount);

        float y = 208.f;
        for (auto const& stat : STATS) {
            auto label = CCLabelBMFont::create("", "bigFont.fnt");
            label->setAnchorPoint({0.f, .5f});
            label->setPosition({18.f, y});
            m_mainLayer->addChild(label);

            auto refresh = [label, stat] {
                auto value = GameStatsManager::sharedState()->getStat(stat.key);
                label->setString(fmt::format("{}: {}", stat.name, value).c_str());
                label->limitLabelWidth(170.f, .4f, .1f);
            };
            auto set = [refresh, stat](int64_t value) {
                auto clamped = std::clamp<int64_t>(value, 0, 999999999);
                GameStatsManager::sharedState()->setStat(stat.key, static_cast<int>(clamped));
                GameManager::sharedState()->save(false);
                refresh();
            };
            auto current = [stat]() -> int64_t {
                return GameStatsManager::sharedState()->getStat(stat.key);
            };

            addButton(m_buttonMenu, "-", {225.f, y}, [this, set, current] { set(current() - amount()); });
            addButton(m_buttonMenu, "+", {265.f, y}, [this, set, current] { set(current() + amount()); });
            addButton(m_buttonMenu, "Set", {325.f, y}, [this, set] { set(amount()); });
            refresh();
            y -= 26.f;
        }
        return true;
    }

public:
    static StatPopup* create() {
        auto ret = new StatPopup();
        if (ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

static std::string versionText() {
    return Mod::get()->getSavedValue<std::string>("version-text", "2.2091");
}

class VersionPopup : public Popup {
    TextInput* m_input = nullptr;
    CCLabelBMFont* m_target = nullptr;

    bool init(CCLabelBMFont* target) {
        if (!Popup::init(240.f, 140.f)) return false;
        m_target = target;
        this->setTitle("Version Text");
        m_input = TextInput::create(160.f, "Version");
        m_input->setString(versionText());
        m_input->setPosition({120.f, 75.f});
        m_mainLayer->addChild(m_input);
        addButton(m_buttonMenu, "Save", {120.f, 30.f}, [this] {
            std::string text = m_input->getString();
            Mod::get()->setSavedValue("version-text", text);
            m_target->setString(("v" + text).c_str());
            this->onClose(nullptr);
        });
        return true;
    }

public:
    static VersionPopup* create(CCLabelBMFont* target) {
        auto ret = new VersionPopup();
        if (ret->init(target)) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

class $modify(StatMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        auto size = CCDirector::sharedDirector()->getWinSize();
        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        this->addChild(menu, 10);

        addButton(menu, "Stats", {40.f, size.height / 2}, [] { StatPopup::create()->show(); });

        auto label = CCLabelBMFont::create(("v" + versionText()).c_str(), "goldFont.fnt");
        label->setScale(.6f);
        auto button = CCMenuItemExt::createSpriteExtra(label, [label](auto) {
            VersionPopup::create(label)->show();
        });
        button->setPosition({45.f, size.height / 2 - 35.f});
        menu->addChild(button);
        return true;
    }
};

#include <Geode/modify/LevelPage.hpp>

class $modify(CreatePage, LevelPage) {
    struct Fields {
        std::vector<Ref<CCNode>> hidden;
        Ref<CCMenu> menu;
    };

    void updateDynamicPage(GJGameLevel* level) {
        for (auto& node : m_fields->hidden) node->setVisible(true);
        m_fields->hidden.clear();
        if (m_fields->menu) m_fields->menu->setVisible(false);

        LevelPage::updateDynamicPage(level);
        if (level->m_levelID.value() != -1) return;

        for (auto child : CCArrayExt<CCNode*>(this->getChildren())) {
            if (child != m_fields->menu.data() && child->isVisible()) {
                child->setVisible(false);
                m_fields->hidden.push_back(child);
            }
        }

        if (!m_fields->menu) {
            auto size = CCDirector::sharedDirector()->getWinSize();
            auto menu = CCMenu::create();
            menu->setPosition({0.f, 0.f});
            addButton(menu, "Create Level", {size.width / 2, size.height / 2}, [] {
                auto newLevel = GameLevelManager::sharedState()->createNewLevel();
                CCDirector::sharedDirector()->replaceScene(
                    CCTransitionFade::create(.5f, EditLevelLayer::scene(newLevel)));
            });
            this->addChild(menu, 20);
            m_fields->menu = menu;
        }
        m_fields->menu->setVisible(true);
    }
};
