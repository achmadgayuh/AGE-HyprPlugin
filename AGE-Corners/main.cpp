#include "CornersDecoration.hpp"
#include "globals.hpp"

#include <stdexcept>
#include <unordered_map>

#include <hyprland/src/desktop/state/FocusState.hpp>
#include <hyprland/src/desktop/state/WindowState.hpp>
#include <hyprland/src/desktop/view/window/Window.hpp>
#include <hyprland/src/event/EventBus.hpp>
#include <hyprland/src/render/Renderer.hpp>
#include <hyprland/src/render/decorations/DecorationPositioner.hpp>
#include <hyprland/src/version.h>

namespace AgeCorners {

void SPluginConfig::registerAll() {
    using namespace Config::Values;

    enabled = makeShared<CIntValue>(
        "plugin:age_corners:enabled",
        "0 = off (no brackets, no reserved space), 1 = on",
        1,
        SIntValueOptions{.min = 0, .max = 1, .refresh = Config::Supplementary::REFRESH_LAYOUTS}
    );
    offset    = makeShared<CIntValue>("plugin:age_corners:offset", "gap between the border and the corner brackets", 10, SIntValueOptions{.min = 0});
    length    = makeShared<CIntValue>("plugin:age_corners:length", "length of each bracket arm", 100, SIntValueOptions{.min = 1});
    thickness = makeShared<CIntValue>("plugin:age_corners:thickness", "thickness of the bracket lines", 2, SIntValueOptions{.min = 1});

    colActive   = makeShared<CColorValue>("plugin:age_corners:col.active", "bracket color on the focused window (0 = follow general:col.active_border)", 0);
    colInactive = makeShared<CColorValue>("plugin:age_corners:col.inactive", "bracket color on unfocused windows (0 = follow col.active or general:col.inactive_border)", 0);

    flashCount         = makeShared<CIntValue>("plugin:age_corners:flash_count", "times the brackets flash when a window spawns (0 = no flash)", 3, SIntValueOptions{.min = 0});
    flashDuration      = makeShared<CIntValue>("plugin:age_corners:flash_duration", "spawn flash on/off phase duration in ms", 150, SIntValueOptions{.min = 16});
    flashOnFocus       = makeShared<CIntValue>("plugin:age_corners:flash_on_focus", "flash the brackets when a window gains focus (0 = off)", 0, SIntValueOptions{.min = 0, .max = 1});
    focusFlashCount    = makeShared<CIntValue>("plugin:age_corners:focus_flash_count", "times the brackets flash when a window gains focus (0 = no flash)", 3, SIntValueOptions{.min = 0});
    focusFlashDuration = makeShared<CIntValue>("plugin:age_corners:focus_flash_duration", "focus flash on/off phase duration in ms", 150, SIntValueOptions{.min = 16});

    glow         = makeShared<CIntValue>("plugin:age_corners:glow", "draw a soft glow behind the brackets while a spawn/focus flash is running (0 = off)", 0, SIntValueOptions{.min = 0, .max = 1});
    glowSize     = makeShared<CIntValue>("plugin:age_corners:glow.size", "glow spread distance in px", 12, SIntValueOptions{.min = 0});
    glowStrength = makeShared<CFloatValue>("plugin:age_corners:glow.strength", "overall glow intensity (0..1)", 0.5F, SFloatValueOptions{.min = 0.F, .max = 1.F});
    colGlow      = makeShared<CColorValue>("plugin:age_corners:col.glow", "glow color (0 = follow the bracket's own color)", 0);

    lines          = makeShared<CIntValue>("plugin:age_corners:lines", "draw lines joining the brackets along each edge (0 = off)", 0, SIntValueOptions{.min = 0, .max = 1});
    linesThickness = makeShared<CIntValue>("plugin:age_corners:lines.thickness", "thickness of the joining lines", 1, SIntValueOptions{.min = 1});
    linesOffset    = makeShared<CIntValue>("plugin:age_corners:lines.offset", "shift the joining lines inward toward the window (px, negative = outward)", 0);
    colLines       = makeShared<CColorValue>("plugin:age_corners:col.lines", "joining line color (0 = follow the bracket's own color)", 0);

    HyprlandAPI::addConfigValueV2(g_pluginHandle, enabled);
    HyprlandAPI::addConfigValueV2(g_pluginHandle, offset);
    HyprlandAPI::addConfigValueV2(g_pluginHandle, length);
    HyprlandAPI::addConfigValueV2(g_pluginHandle, thickness);
    HyprlandAPI::addConfigValueV2(g_pluginHandle, colActive);
    HyprlandAPI::addConfigValueV2(g_pluginHandle, colInactive);
    HyprlandAPI::addConfigValueV2(g_pluginHandle, flashCount);
    HyprlandAPI::addConfigValueV2(g_pluginHandle, flashDuration);
    HyprlandAPI::addConfigValueV2(g_pluginHandle, flashOnFocus);
    HyprlandAPI::addConfigValueV2(g_pluginHandle, focusFlashCount);
    HyprlandAPI::addConfigValueV2(g_pluginHandle, focusFlashDuration);
    HyprlandAPI::addConfigValueV2(g_pluginHandle, glow);
    HyprlandAPI::addConfigValueV2(g_pluginHandle, glowSize);
    HyprlandAPI::addConfigValueV2(g_pluginHandle, glowStrength);
    HyprlandAPI::addConfigValueV2(g_pluginHandle, colGlow);
    HyprlandAPI::addConfigValueV2(g_pluginHandle, lines);
    HyprlandAPI::addConfigValueV2(g_pluginHandle, linesThickness);
    HyprlandAPI::addConfigValueV2(g_pluginHandle, linesOffset);
    HyprlandAPI::addConfigValueV2(g_pluginHandle, colLines);
}

void SPluginConfig::resetAll() {
    enabled.reset();
    offset.reset();
    length.reset();
    thickness.reset();
    colActive.reset();
    colInactive.reset();
    flashCount.reset();
    flashDuration.reset();
    flashOnFocus.reset();
    focusFlashCount.reset();
    focusFlashDuration.reset();
    glow.reset();
    glowSize.reset();
    glowStrength.reset();
    colGlow.reset();
    lines.reset();
    linesThickness.reset();
    linesOffset.reset();
    colLines.reset();
}

namespace {

std::unordered_map<Desktop::View::CWindow*, CDecoration*> g_decorations;

CHyprSignalListener g_onWindowOpen;
CHyprSignalListener g_onWindowClose;
CHyprSignalListener g_onWindowDestroy;
CHyprSignalListener g_onConfigReloaded;
CHyprSignalListener g_onPropsRefreshed;
CHyprSignalListener g_onWindowActive;

PHLWINDOWREF g_previousActiveWindow;

void damageWindowDecoration(const PHLWINDOW& pWindow) {
    if (!pWindow)
        return;

    if (const auto it = g_decorations.find(pWindow.get()); it != g_decorations.end())
        it->second->damageEntire();
}

void attachDecoration(const PHLWINDOW& pWindow, bool triggerFlash = false) {
    if (!pWindow || g_decorations.contains(pWindow.get()))
        return;

    auto deco                  = makeShared<CDecoration>(pWindow, triggerFlash);
    g_decorations[pWindow.get()] = deco.get();
    HyprlandAPI::addWindowDecoration(g_pluginHandle, pWindow, std::move(deco));
    g_pHyprRenderer->damageWindow(pWindow);
}

} // namespace

} // namespace AgeCorners

APICALL EXPORT std::string PLUGIN_API_VERSION() {
    return HYPRLAND_API_VERSION;
}

APICALL EXPORT PLUGIN_DESCRIPTION_INFO PLUGIN_INIT(HANDLE handle) {
    using namespace AgeCorners;

    g_pluginHandle = handle;

    if (std::string{__hyprland_api_get_hash()} != __hyprland_api_get_client_hash()) {
        HyprlandAPI::addNotification(
            g_pluginHandle,
            "[AGE-Corners] Failure: version mismatch (rebuild against running Hyprland)",
            CHyprColor{1.F, 0.2F, 0.2F, 1.F},
            5000
        );
        throw std::runtime_error("[AGE-Corners] version mismatch");
    }

    g_cfg.registerAll();

    g_onWindowOpen = Event::bus()->m_events.window.open.listen([](const PHLWINDOW& pWindow) {
        attachDecoration(pWindow, true);
    });

    g_onWindowClose = Event::bus()->m_events.window.close.listen([](const PHLWINDOW& pWindow) {
        damageWindowDecoration(pWindow);
    });

    g_onWindowDestroy = Event::bus()->m_events.window.destroy.listen([](const PHLWINDOWREF& pWindowRef) {
        if (!pWindowRef)
            return;

        if (const auto it = g_decorations.find(pWindowRef.get()); it != g_decorations.end()) {
            it->second->damageEntire();
            g_decorations.erase(it);
        }
    });

    g_onConfigReloaded = Event::bus()->m_events.config.reloaded.listen([] {
        for (const auto& [win, deco] : g_decorations)
            g_pDecorationPositioner->repositionDeco(deco);
    });

    g_onPropsRefreshed = Event::bus()->m_events.config.props_refreshed.listen([](bool) {
        for (const auto& [win, deco] : g_decorations) {
            g_pDecorationPositioner->repositionDeco(deco);
            deco->damageEntire();
        }
    });

    g_onWindowActive = Event::bus()->m_events.window.active.listen([](const PHLWINDOW& pWindow, Desktop::eFocusReason) {
        const auto prevWin = g_previousActiveWindow.lock();
        damageWindowDecoration(prevWin);

        if (g_cfg.flashOnFocus->value() > 0 && pWindow && pWindow != prevWin) {
            if (const auto it = g_decorations.find(pWindow.get()); it != g_decorations.end())
                it->second->triggerFocusFlash();
            else
                damageWindowDecoration(pWindow);
        } else {
            damageWindowDecoration(pWindow);
        }

        g_previousActiveWindow = pWindow;
    });

    g_previousActiveWindow = Desktop::focusState()->window();

    for (const auto& pWindow : Desktop::windowState()->windows()) {
        if (Desktop::View::validMapped(pWindow))
            attachDecoration(pWindow);
    }

    return {"AGE-Corners", "Corner brackets drawn outside window borders", "Achmad Gayuh", "v0.1.0"};
}

APICALL EXPORT void PLUGIN_EXIT() {
    using namespace AgeCorners;

    g_onWindowOpen.reset();
    g_onWindowClose.reset();
    g_onWindowDestroy.reset();
    g_onConfigReloaded.reset();
    g_onPropsRefreshed.reset();
    g_onWindowActive.reset();
    g_previousActiveWindow.reset();

    for (const auto& [win, deco] : g_decorations)
        HyprlandAPI::removeWindowDecoration(g_pluginHandle, deco);
    g_decorations.clear();

    g_cfg.resetAll();
}
