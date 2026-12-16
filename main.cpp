#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include "DecorPopup.hpp"
using namespace geode::prelude;

class $modify(DecorEditorUI, EditorUI) {
    bool init(LevelEditorLayer* lel) {
        if (!EditorUI::init(lel)) return false;

        auto spr = ButtonSprite::create("Decor", 50, true, "bigFont.fnt", "GJ_button_01.png", 30.f, 0.6f);
        auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(DecorEditorUI::onAutoDecor));
        btn->setID("auto-decor-button"_spr);

        CCMenu* menu = typeinfo_cast<CCMenu*>(this->getChildByID("undo-menu"));
        if (menu) {
            menu->addChild(btn);
            menu->updateLayout();
        } else {
            auto m = CCMenu::create();
            auto win = CCDirector::get()->getWinSize();
            m->setPosition(win.width - 45.f, win.height - 40.f);
            m->addChild(btn);
            this->addChild(m, 100);
        }
        return true;
    }

    void onAutoDecor(CCObject*) {
        DecorPopup::create(m_editorLayer)->show();
    }
};
