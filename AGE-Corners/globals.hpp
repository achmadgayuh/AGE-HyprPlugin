#pragma once

#include <hyprland/src/config/values/types/ColorValue.hpp>
#include <hyprland/src/config/values/types/FloatValue.hpp>
#include <hyprland/src/config/values/types/IntValue.hpp>
#include <hyprland/src/plugins/PluginAPI.hpp>

namespace AgeCorners {

inline HANDLE g_pluginHandle = nullptr;

struct SPluginConfig {
    SP<Config::Values::CIntValue>   enabled;
    SP<Config::Values::CIntValue>   offset;
    SP<Config::Values::CIntValue>   length;
    SP<Config::Values::CIntValue>   thickness;
    SP<Config::Values::CColorValue> colActive;
    SP<Config::Values::CColorValue> colInactive;

    SP<Config::Values::CIntValue>   flashCount;
    SP<Config::Values::CIntValue>   flashDuration;
    SP<Config::Values::CIntValue>   flashOnFocus;
    SP<Config::Values::CIntValue>   focusFlashCount;
    SP<Config::Values::CIntValue>   focusFlashDuration;

    SP<Config::Values::CIntValue>   glow;
    SP<Config::Values::CIntValue>   glowSize;
    SP<Config::Values::CFloatValue> glowStrength;
    SP<Config::Values::CColorValue> colGlow;

    SP<Config::Values::CIntValue>   lines;
    SP<Config::Values::CIntValue>   linesThickness;
    SP<Config::Values::CIntValue>   linesOffset;
    SP<Config::Values::CColorValue> colLines;

    void registerAll();
    void resetAll();
};

inline SPluginConfig g_cfg;

} // namespace AgeCorners
