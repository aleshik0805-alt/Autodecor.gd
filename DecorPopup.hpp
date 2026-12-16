#pragma once
#include <Geode/Geode.hpp>
#include "Decor.hpp"

class DecorPopup : public geode::Popup<LevelEditorLayer*> {
protected:
    LevelEditorLayer* m_lel = nullptr;
    cocos2d::CCLabelBMFont* m_labels[6] = {};
    cocos2d::CCLabelBMFont* m_densLabel = nullptr;
    cocos2d::CCLabelBMFont* m_scaleLabel = nullptr;
    cocos2d::CCLabelBMFont* m_status = nullptr;

    bool setup(LevelEditorLayer* lel) override;
    void refresh();
    void onArrow(cocos2d::CCObject*);
    void onDensity(cocos2d::CCObject*);
    void onScale(cocos2d::CCObject*);
    void onToggle(cocos2d::CCObject*);
    void onGenerate(cocos2d::CCObject*);
    void onUndo(cocos2d::CCObject*);
    void onBg(cocos2d::CCObject*);

public:
    static DecorPopup* create(LevelEditorLayer* lel);
};
