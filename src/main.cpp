#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/ui/TextInput.hpp>
#include <Geode/ui/Notification.hpp>
#include "layout.hpp"
#include "prompt.hpp"

using namespace geode::prelude;

class PromptPopup : public geode::Popup {
protected:
    EditorUI* m_ui = nullptr;
    TextInput* m_input = nullptr;

    bool init(EditorUI* ui) {
        if (!Popup::init(360.f, 170.f)) return false;
        m_ui = ui;
        this->setTitle("Auto Layout");

        m_input = TextInput::create(320.f, "extreme demon only wave 40 sec");
        m_input->setCommonFilter(CommonFilter::Any);
        m_input->setMaxCharCount(120);
        m_mainLayer->addChildAtPosition(m_input, Anchor::Center, ccp(0.f, 8.f));

        auto button = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Create", "bigFont.fnt", "GJ_button_01.png", .8f),
            this, menu_selector(PromptPopup::onCreate)
        );
        m_buttonMenu->addChildAtPosition(button, Anchor::Bottom, ccp(0.f, 30.f));
        return true;
    }

    void onCreate(CCObject*);

public:
    static PromptPopup* create(EditorUI* ui) {
        auto ret = new PromptPopup();
        if (ret->init(ui)) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

static void buildLayout(EditorUI* ui, std::string const& prompt) {
    auto mod = Mod::get();
    Config base;
    base.length = static_cast<int>(mod->getSettingValue<int64_t>("length"));
    base.bpm = static_cast<int>(mod->getSettingValue<int64_t>("bpm"));
    base.difficulty = static_cast<int>(mod->getSettingValue<int64_t>("difficulty"));
    base.height = static_cast<int>(mod->getSettingValue<int64_t>("height"));
    base.wave = mod->getSettingValue<bool>("wave");
    Config c = parsePrompt(prompt, base);

    float last = 0.f;
    for (auto obj : CCArrayExt<GameObject*>(ui->m_editorLayer->m_objects)) {
        last = std::max(last, obj->getPositionX());
    }
    double startX = std::max(last + 300.f, 465.f);
    startX = std::floor(startX / 30.0) * 30.0 + 15.0;

    // триллион вариантов: seed от 1 до 1 000 000 000 000
    std::random_device rd;
    std::mt19937_64 mix((static_cast<std::uint64_t>(rd()) << 32) ^ rd());
    std::uint64_t seed = c.seed ? c.seed : 1 + mix() % 1000000000000ULL;
    LayoutGen gen(startX, c.difficulty, seed);
    gen.height = c.height;
    gen.offset = c.offset / 1000.0;
    gen.wave = c.wave;
    gen.cube = c.cube;
    gen.spikes = c.spikes;
    gen.orbs = c.orbs;
    gen.pads = c.pads;
    gen.platforms = c.platforms;

    // одна вставка = один шаг отмены
    ui->pasteObjects(gen.generate(c.length, c.bpm), false, false);

    Notification::create(fmt::format(
        "{} | {} sec | {} | seed {}",
        levelInfo(c.difficulty).name, c.length,
        c.wave ? (c.cube ? "cube+wave" : "wave") : "cube", seed
    ), NotificationIcon::None, 5.f)->show();
}

void PromptPopup::onCreate(CCObject*) {
    buildLayout(m_ui, m_input->getString());
    this->onClose(nullptr);
}

class $modify(AutoLayoutUI, EditorUI) {
    bool init(LevelEditorLayer* editor) {
        if (!EditorUI::init(editor)) return false;

        auto sprite = ButtonSprite::create("Layout", "bigFont.fnt", "GJ_button_02.png", .8f);
        sprite->setScale(.55f);
        auto button = CCMenuItemSpriteExtra::create(
            sprite, this, menu_selector(AutoLayoutUI::onLayout)
        );
        button->setID("layout-button"_spr);

        // своё меню слева сверху, чтобы не накладываться на чужие кнопки
        auto menu = CCMenu::create();
        menu->setID("layout-menu"_spr);
        auto size = CCDirector::get()->getWinSize();
        menu->setPosition({ 90.f, size.height - 60.f });
        menu->addChild(button);
        this->addChild(menu, 10);
        return true;
    }

    void onLayout(CCObject*) {
        PromptPopup::create(this)->show();
    }
};
