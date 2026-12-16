#include "Decor.hpp"
#include <random>
#include <unordered_set>
#include <sstream>
#include <cmath>

using namespace geode::prelude;

const char* const PALETTE_NAMES[] = {"Circles", "Blocks", "Spikes", "Saws", "Custom"};
const int PALETTE_COUNT = 5;
const char* const STYLE_NAMES[] = {"Top edge", "Ground", "Ceiling", "Floating", "Pillars", "Mix all"};
const int STYLE_COUNT = 6;

static std::vector<Ref<GameObject>> s_last;

std::vector<int> paletteIds(int palette) {
    switch (palette) {
        case 0: return {15, 16, 17, 18, 19};
        case 1: return {1, 2, 3, 4, 5, 6, 7};
        case 2: return {8, 39, 103};
        case 3: return {88, 89, 98};
        default: {
            std::vector<int> out;
            std::stringstream ss(Mod::get()->getSettingValue<std::string>("custom-ids"));
            std::string tok;
            while (std::getline(ss, tok, ',')) {
                try { int v = std::stoi(tok); if (v > 0) out.push_back(v); } catch (...) {}
            }
            if (out.empty()) out = {15, 16, 17};
            return out;
        }
    }
}

static long long key(int gx, int gy) {
    return (static_cast<long long>(gx) << 32) ^ static_cast<unsigned int>(gy);
}

void applyBackground(LevelEditorLayer* lel, DecorCfg const& cfg) {
    if (!lel || !lel->m_levelSettings) return;
    lel->m_levelSettings->m_background = cfg.bg;
    lel->m_levelSettings->m_ground = cfg.ground;
    lel->updateOptions();
}

size_t generateDecor(LevelEditorLayer* lel, DecorCfg const& cfg) {
    if (!lel || !lel->m_objects) return 0;
    if (cfg.applyBg) applyBackground(lel, cfg);

    int seed = static_cast<int>(Mod::get()->getSettingValue<int64_t>("seed"));
    std::mt19937 rng(seed ? seed : std::random_device{}());
    auto chance = [&](float p) { return std::uniform_real_distribution<float>(0.f, 1.f)(rng) < p; };
    auto rnd = [&](float a, float b) { return std::uniform_real_distribution<float>(a, b)(rng); };

    auto ids = paletteIds(cfg.palette);
    auto pick = [&]() { return ids[std::uniform_int_distribution<size_t>(0, ids.size() - 1)(rng)]; };

    // collect level info
    std::unordered_set<long long> occupied;
    std::vector<GameObject*> solids;
    float minX = 1e9f, maxX = -1e9f;
    for (auto* obj : CCArrayExt<GameObject*>(lel->m_objects)) {
        auto p = obj->getPosition();
        minX = std::min(minX, p.x);
        maxX = std::max(maxX, p.x);
        occupied.insert(key((int)std::floor(p.x / 30.f), (int)std::floor(p.y / 30.f)));
        if (obj->m_objectType == GameObjectType::Solid) solids.push_back(obj);
    }
    if (minX > maxX) { minX = 0.f; maxX = 3000.f; }
    minX = std::max(0.f, minX - 150.f);
    maxX += 150.f;

    float dens = cfg.density / 100.f;
    float sc = cfg.scale / 100.f;
    float ceilY = cfg.ceiling * 30.f;

    std::vector<Ref<GameObject>> created;

    auto place = [&](float x, float y, float rot, float s) {
        int gx = (int)std::floor(x / 30.f), gy = (int)std::floor(y / 30.f);
        if (occupied.count(key(gx, gy))) return;
        auto* obj = lel->createObject(pick(), ccp(x, y), false);
        if (!obj) return;
        obj->updateCustomScaleX(s);
        obj->updateCustomScaleY(s);
        obj->setRotation(rot);
        if (cfg.nonSolid) obj->m_isNoTouch = true;
        created.push_back(obj);
    };

    int style = cfg.style;
    auto on = [&](int s) { return style == s || style == 5; };

    // 0: top edge of solid blocks
    if (on(0)) {
        for (auto* o : solids) {
            auto p = o->getPosition();
            int gx = (int)std::floor(p.x / 30.f), gy = (int)std::floor(p.y / 30.f);
            if (occupied.count(key(gx, gy + 1))) continue;
            if (!chance(dens * 0.5f)) continue;
            float s = sc * rnd(0.5f, 1.f);
            place(p.x, p.y + 15.f + 15.f * s, cfg.randRot ? rnd(-12.f, 12.f) : 0.f, s);
        }
    }
    // 1: ground line
    if (on(1)) {
        float step = 30.f * (1.f + (1.f - dens) * 5.f);
        for (float x = minX; x < maxX; x += step) {
            float s = sc * rnd(0.6f, 1.1f);
            place(x + rnd(-8.f, 8.f), 15.f * s, 0.f, s);
        }
    }
    // 2: ceiling
    if (on(2)) {
        float step = 30.f * (1.f + (1.f - dens) * 5.f);
        for (float x = minX; x < maxX; x += step) {
            float s = sc * rnd(0.6f, 1.1f);
            place(x + rnd(-8.f, 8.f), ceilY - 15.f * s, 180.f, s);
        }
    }
    // 3: floating
    if (on(3)) {
        int count = (int)((maxX - minX) / 30.f * dens * 0.4f);
        for (int i = 0; i < count; i++) {
            float s = sc * rnd(0.3f, 0.9f);
            place(rnd(minX, maxX), rnd(60.f, std::max(90.f, ceilY - 30.f)),
                  cfg.randRot ? rnd(0.f, 360.f) : 0.f, s);
        }
    }
    // 4: pillars
    if (on(4)) {
        float step = 30.f * (6.f + (1.f - dens) * 30.f);
        for (float x = minX; x < maxX; x += step) {
            int h = std::uniform_int_distribution<int>(2, 6)(rng);
            for (int j = 0; j < h; j++) {
                place(x, 15.f + 30.f * sc * j, 0.f, sc);
            }
        }
    }

    s_last.clear();
    auto* arr = CCArray::create();
    for (auto& o : created) { s_last.push_back(o); arr->addObject(o); }
    if (lel->m_editorUI && arr->count()) lel->m_editorUI->selectObjects(arr, true);
    return created.size();
}

size_t undoDecor(LevelEditorLayer* lel) {
    if (!lel) return 0;
    size_t n = 0;
    if (lel->m_editorUI) lel->m_editorUI->deselectAll();
    for (auto& o : s_last) {
        if (o && lel->m_objects && lel->m_objects->containsObject(o)) {
            lel->removeObject(o, true);
            n++;
        }
    }
    s_last.clear();
    return n;
}
