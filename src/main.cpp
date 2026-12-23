#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include "layout.hpp"

using namespace geode::prelude;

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
        createQuickPopup(
            "Auto Layout",
            "Add a new layout after your last object?",
            "Cancel", "Create",
            [this](auto, bool create) {
                if (create) this->buildLayout();
            }
        );
    }

    void buildLayout() {
        float last = 0.f;
        for (auto obj : CCArrayExt<GameObject*>(m_editorLayer->m_objects)) {
            last = std::max(last, obj->getPositionX());
        }
        double startX = std::max(last + 300.f, 465.f);
        startX = std::floor(startX / 30.0) * 30.0 + 15.0;

        auto mod = Mod::get();
        LayoutGen gen(
            startX,
            static_cast<int>(mod->getSettingValue<int64_t>("difficulty")),
            std::random_device{}()
        );
        auto data = gen.generate(
            static_cast<int>(mod->getSettingValue<int64_t>("length")),
            static_cast<int>(mod->getSettingValue<int64_t>("bpm")),
            mod->getSettingValue<bool>("ship")
        );
        // одна вставка = один шаг отмены
        this->pasteObjects(data, false, false);
    }
};
