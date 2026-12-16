#pragma once
#include <Geode/Geode.hpp>
#include <vector>

struct DecorCfg {
    int bg = 1;
    int ground = 1;
    int palette = 0;
    int style = 5;        // 0..4 single styles, 5 = mix
    int density = 50;     // 5..100 %
    int scale = 100;      // 30..200 %
    int ceiling = 10;     // blocks
    bool nonSolid = true;
    bool randRot = true;
    bool applyBg = true;
};

extern const char* const PALETTE_NAMES[];
extern const int PALETTE_COUNT;
extern const char* const STYLE_NAMES[];
extern const int STYLE_COUNT;

std::vector<int> paletteIds(int palette);
size_t generateDecor(LevelEditorLayer* lel, DecorCfg const& cfg);
size_t undoDecor(LevelEditorLayer* lel);
void applyBackground(LevelEditorLayer* lel, DecorCfg const& cfg);
