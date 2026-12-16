#include "DecorPopup.hpp"
using namespace geode::prelude;

static DecorCfg g_cfg;

DecorPopup* DecorPopup::create(LevelEditorLayer* lel) {
    auto ret = new DecorPopup();
    if (ret->initAnchored(300.f, 270.f, lel)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

// rows: 0 background, 1 ground, 2 palette, 3 style, 4 ceiling
bool DecorPopup::setup(LevelEditorLayer* lel) {
    m_lel = lel;
    this->setTitle("Auto Decor");
    auto menu = CCMenu::create();
    menu->setPosition(0, 0);
    m_mainLayer->addChild(menu);

    float w = m_size.width, h = m_size.height;
    const char* names[5] = {"Background", "Ground", "Palette", "Style", "Ceiling"};
    for (int r = 0; r < 5; r++) {
        float y = h - 55.f - r * 28.f;
        auto name = CCLabelBMFont::create(names[r], "goldFont.fnt");
        name->setScale(0.5f);
        name->setAnchorPoint({0, 0.5f});
        name->setPosition(15.f, y);
        m_mainLayer->addChild(name);

        m_labels[r] = CCLabelBMFont::create("", "bigFont.fnt");
        m_labels[r]->setScale(0.45f);
        m_labels[r]->setPosition(w - 90.f, y);
        m_mainLayer->addChild(m_labels[r]);

        for (int d = 0; d < 2; d++) {
            auto spr = CCSprite::createWithSpriteFrameName("edit_leftBtn_001.png");
            spr->setScale(0.8f);
            if (d == 1) spr->setFlipX(true);
            auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(DecorPopup::onArrow));
            btn->setTag(r * 2 + d);
            btn->setPosition(d == 0 ? w - 150.f : w - 30.f, y);
            menu->addChild(btn);
        }
    }

    // sliders
    float y = h - 55.f - 5 * 28.f;
    auto dn = CCLabelBMFont::create("Density", "goldFont.fnt");
    dn->setScale(0.5f); dn->setAnchorPoint({0, 0.5f}); dn->setPosition(15.f, y);
    m_mainLayer->addChild(dn);
    m_densLabel = CCLabelBMFont::create("", "bigFont.fnt");
    m_densLabel->setScale(0.35f); m_densLabel->setPosition(w - 25.f, y);
    m_mainLayer->addChild(m_densLabel);
    auto sd = Slider::create(this, menu_selector(DecorPopup::onDensity), 0.6f);
    sd->setPosition(w - 110.f, y);
    sd->setValue((g_cfg.density - 5) / 95.f);
    m_mainLayer->addChild(sd);

    y -= 26.f;
    auto sn = CCLabelBMFont::create("Scale", "goldFont.fnt");
    sn->setScale(0.5f); sn->setAnchorPoint({0, 0.5f}); sn->setPosition(15.f, y);
    m_mainLayer->addChild(sn);
    m_scaleLabel = CCLabelBMFont::create("", "bigFont.fnt");
    m_scaleLabel->setScale(0.35f); m_scaleLabel->setPosition(w - 25.f, y);
    m_mainLayer->addChild(m_scaleLabel);
    auto ss = Slider::create(this, menu_selector(DecorPopup::onScale), 0.6f);
    ss->setPosition(w - 110.f, y);
    ss->setValue((g_cfg.scale - 30) / 170.f);
    m_mainLayer->addChild(ss);

    // toggles
    y -= 28.f;
    const char* tn[3] = {"Non-solid", "Rotate", "Apply BG"};
    bool tv[3] = {g_cfg.nonSolid, g_cfg.randRot, g_cfg.applyBg};
    for (int i = 0; i < 3; i++) {
        float x = 25.f + i * 95.f;
        auto t = CCMenuItemToggler::createWithStandardSprites(this, menu_selector(DecorPopup::onToggle), 0.5f);
        t->toggle(tv[i]);
        t->setTag(i);
        t->setPosition(x, y);
        menu->addChild(t);
        auto l = CCLabelBMFont::create(tn[i], "bigFont.fnt");
        l->setScale(0.3f); l->setAnchorPoint({0, 0.5f}); l->setPosition(x + 14.f, y);
        m_mainLayer->addChild(l);
    }

    // buttons
    auto gen = CCMenuItemSpriteExtra::create(ButtonSprite::create("Generate"), this, menu_selector(DecorPopup::onGenerate));
    gen->setPosition(w / 2 - 70.f, 30.f);
    menu->addChild(gen);
    auto bg = CCMenuItemSpriteExtra::create(ButtonSprite::create("BG only", 70, true, "bigFont.fnt", "GJ_button_04.png", 30.f, 0.6f), this, menu_selector(DecorPopup::onBg));
    bg->setPosition(w / 2 + 25.f, 30.f);
    menu->addChild(bg);
    auto un = CCMenuItemSpriteExtra::create(ButtonSprite::create("Undo", 50, true, "bigFont.fnt", "GJ_button_06.png", 30.f, 0.6f), this, menu_selector(DecorPopup::onUndo));
    un->setPosition(w / 2 + 100.f, 30.f);
    menu->addChild(un);

    m_status = CCLabelBMFont::create("", "chatFont.fnt");
    m_status->setScale(0.6f);
    m_status->setPosition(w / 2, 8.f);
    m_mainLayer->addChild(m_status);

    this->refresh();
    return true;
}

void DecorPopup::refresh() {
    m_labels[0]->setString(fmt::format("{}", g_cfg.bg).c_str());
    m_labels[1]->setString(fmt::format("{}", g_cfg.ground).c_str());
    m_labels[2]->setString(PALETTE_NAMES[g_cfg.palette]);
    m_labels[3]->setString(STYLE_NAMES[g_cfg.style]);
    m_labels[4]->setString(fmt::format("{}", g_cfg.ceiling).c_str());
    m_densLabel->setString(fmt::format("{}%", g_cfg.density).c_str());
    m_scaleLabel->setString(fmt::format("{}%", g_cfg.scale).c_str());
}

static int wrap(int v, int lo, int hi) {
    if (v < lo) return hi;
    if (v > hi) return lo;
    return v;
}

void DecorPopup::onArrow(CCObject* s) {
    int tag = static_cast<CCNode*>(s)->getTag();
    int row = tag / 2, d = (tag % 2 == 0) ? -1 : 1;
    switch (row) {
        case 0: g_cfg.bg = wrap(g_cfg.bg + d, 1, 20); break;
        case 1: g_cfg.ground = wrap(g_cfg.ground + d, 1, 17); break;
        case 2: g_cfg.palette = wrap(g_cfg.palette + d, 0, PALETTE_COUNT - 1); break;
        case 3: g_cfg.style = wrap(g_cfg.style + d, 0, STYLE_COUNT - 1); break;
        case 4: g_cfg.ceiling = wrap(g_cfg.ceiling + d, 4, 40); break;
    }
    this->refresh();
}

void DecorPopup::onDensity(CCObject* s) {
    float v = static_cast<SliderThumb*>(s)->getValue();
    g_cfg.density = 5 + (int)(v * 95.f);
    this->refresh();
}

void DecorPopup::onScale(CCObject* s) {
    float v = static_cast<SliderThumb*>(s)->getValue();
    g_cfg.scale = 30 + (int)(v * 170.f);
    this->refresh();
}

void DecorPopup::onToggle(CCObject* s) {
    auto t = static_cast<CCMenuItemToggler*>(s);
    bool newVal = !t->isToggled(); // callback fires before state flips
    switch (t->getTag()) {
        case 0: g_cfg.nonSolid = newVal; break;
        case 1: g_cfg.randRot = newVal; break;
        case 2: g_cfg.applyBg = newVal; break;
    }
}

void DecorPopup::onGenerate(CCObject*) {
    size_t n = generateDecor(m_lel, g_cfg);
    m_status->setString(fmt::format("Created {} objects", n).c_str());
}

void DecorPopup::onUndo(CCObject*) {
    size_t n = undoDecor(m_lel);
    m_status->setString(fmt::format("Removed {} objects", n).c_str());
}

void DecorPopup::onBg(CCObject*) {
    applyBackground(m_lel, g_cfg);
    m_status->setString("Background applied");
}
