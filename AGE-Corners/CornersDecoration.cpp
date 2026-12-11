#include "CornersDecoration.hpp"
#include "globals.hpp"

#include <algorithm>

#include <hyprland/src/config/ConfigValue.hpp>
#include <hyprland/src/config/shared/complex/ComplexDataTypes.hpp>
#include <hyprland/src/desktop/state/FocusState.hpp>
#include <hyprland/src/desktop/view/window/Window.hpp>
#include <hyprland/src/desktop/view/window/WindowPresentation.hpp>
#include <hyprland/src/managers/fullscreen/FullscreenController.hpp>
#include <hyprland/src/output/Monitor.hpp>
#include <hyprland/src/render/Context.hpp>
#include <hyprland/src/render/Renderer.hpp>
#include <hyprland/src/render/decorations/DecorationPositioner.hpp>
#include <hyprland/src/render/pass/RectPassElement.hpp>

namespace AgeCorners {

namespace {

struct SBracketBounds {
    double left;
    double right;
    double top;
    double bottom;
    double armX;
    double armY;
    double stroke;
};

CHyprColor withAlpha(const CHyprColor& color, float alpha) {
    return CHyprColor{
        static_cast<float>(color.r),
        static_cast<float>(color.g),
        static_cast<float>(color.b),
        alpha,
    };
}

CHyprColor resolveDefaultBorderColor(bool isActive) {
    static CConfigValue<Config::IComplexConfigValue> activeBorder("general:col.active_border");
    static CConfigValue<Config::IComplexConfigValue> inactiveBorder("general:col.inactive_border");

    auto* const rawVal = isActive ? activeBorder.ptr() : inactiveBorder.ptr();
    if (rawVal && rawVal->getDataType() == Config::CVD_TYPE_GRADIENT) {
        const auto* gradient = static_cast<Config::CGradientValueData*>(rawVal);
        if (!gradient->m_colors.empty())
            return gradient->m_colors.front();
    }

    return CHyprColor{1.F, 1.F, 1.F, 1.F};
}

CHyprColor resolveBracketColor(bool isActive) {
    const auto primaryVal = isActive ? g_cfg.colActive->value() : g_cfg.colInactive->value();
    if (primaryVal != 0)
        return CHyprColor{static_cast<uint64_t>(primaryVal)};

    if (!isActive) {
        if (const auto fallbackActive = g_cfg.colActive->value(); fallbackActive != 0)
            return CHyprColor{static_cast<uint64_t>(fallbackActive)};
    }

    return resolveDefaultBorderColor(isActive);
}

CHyprColor resolveGlowColor(const CHyprColor& bracketColor) {
    if (const auto customGlow = g_cfg.colGlow->value(); customGlow != 0)
        return CHyprColor{static_cast<uint64_t>(customGlow)};

    return bracketColor;
}

SBracketBounds computeBounds(const Vector2D& pos, const Vector2D& size, double outerDist, double topExtra) {
    const double stroke  = std::max<double>(g_cfg.thickness->value(), 1.0);
    const double maxArmX = (size.x + 2.0 * outerDist) * 0.5;
    const double maxArmY = (size.y + 2.0 * outerDist) * 0.5;
    const double rawLen  = static_cast<double>(g_cfg.length->value());

    return SBracketBounds{
        .left   = pos.x - outerDist,
        .right  = pos.x + size.x + outerDist,
        .top    = pos.y - outerDist - topExtra,
        .bottom = pos.y + size.y + outerDist,
        .armX   = std::clamp(rawLen, stroke, maxArmX),
        .armY   = std::clamp(rawLen, stroke, maxArmY),
        .stroke = stroke,
    };
}

} // namespace

CDecoration::CDecoration(PHLWINDOW pWindow, bool triggerSpawnFlash)
    : IHyprWindowDecoration(pWindow), m_window(pWindow) {
    if (triggerSpawnFlash)
        this->triggerSpawnFlash();
}

SDecorationPositioningInfo CDecoration::getPositioningInfo() {
    const double extent = g_cfg.offset->value() + g_cfg.thickness->value();

    SDecorationPositioningInfo info;
    info.policy   = DECORATION_POSITION_STICKY;
    info.edges    = DECORATION_EDGE_TOP | DECORATION_EDGE_BOTTOM | DECORATION_EDGE_LEFT | DECORATION_EDGE_RIGHT;
    info.priority = 9990;

    if (g_cfg.enabled->value() == 0) {
        info.desiredExtents = {{0, 0}, {0, 0}};
        info.reserved       = false;
        return info;
    }

    info.desiredExtents = {{extent, extent}, {extent, extent}};
    info.reserved       = true;
    return info;
}

void CDecoration::onPositioningReply(const SDecorationPositioningReply&) {}

eDecorationType CDecoration::getDecorationType() {
    return DECORATION_CUSTOM;
}

eDecorationLayer CDecoration::getDecorationLayer() {
    return DECORATION_LAYER_OVER;
}

uint64_t CDecoration::getDecorationFlags() {
    return DECORATION_NON_SOLID;
}

std::string CDecoration::getDisplayName() {
    return "AGE-Corners";
}

void CDecoration::startFlash(eFlashMode mode, int count, int durationMs) {
    if (count <= 0)
        return;

    m_isFlashing     = true;
    m_flashMode      = mode;
    m_flashStartTime = std::chrono::steady_clock::now();
    m_flashCycles    = count;
    m_flashPhaseMs   = std::max(durationMs, 16);
    damageEntire();
}

void CDecoration::triggerSpawnFlash() {
    startFlash(eFlashMode::SPAWN, g_cfg.flashCount->value(), g_cfg.flashDuration->value());
}

void CDecoration::triggerFocusFlash() {
    if (m_flashMode == eFlashMode::SPAWN && !isFlashExpired())
        return;

    startFlash(eFlashMode::FOCUS, g_cfg.focusFlashCount->value(), g_cfg.focusFlashDuration->value());
}

bool CDecoration::isFlashExpired() const {
    if (!m_isFlashing)
        return true;

    const auto elapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - m_flashStartTime
    ).count();

    return m_flashCycles <= 0 || (elapsedMs / m_flashPhaseMs) >= (m_flashCycles * 2);
}

float CDecoration::evaluateFlashAlpha() {
    if (!m_isFlashing)
        return 1.F;

    if (isFlashExpired()) {
        m_isFlashing = false;
        m_flashMode  = eFlashMode::NONE;
        return 1.F;
    }

    const auto elapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - m_flashStartTime
    ).count();

    damageEntire();
    return ((elapsedMs / m_flashPhaseMs) % 2 == 0) ? 1.F : 0.F;
}

double CDecoration::computeExtraTopReserved() const {
    const auto pWindow = m_window.lock();
    if (!pWindow)
        return 0.0;

    const double totalTop = g_pDecorationPositioner->getWindowDecorationReserved(m_window).topLeft.y;
    const double ownTop   = pWindow->presentation().borderSize() + g_cfg.offset->value() + g_cfg.thickness->value();
    return std::max(0.0, totalTop - ownTop);
}

std::array<CBox, 8> CDecoration::buildCornerRects(const Vector2D& pos, const Vector2D& size, double outerDist, double topExtra) const {
    const auto b = computeBounds(pos, size, outerDist, topExtra);

    return {
        CBox{b.left, b.top, b.armX, b.stroke},
        CBox{b.left, b.top + b.stroke, b.stroke, b.armY - b.stroke},
        CBox{b.right - b.armX, b.top, b.armX, b.stroke},
        CBox{b.right - b.stroke, b.top + b.stroke, b.stroke, b.armY - b.stroke},
        CBox{b.left, b.bottom - b.stroke, b.armX, b.stroke},
        CBox{b.left, b.bottom - b.armY, b.stroke, b.armY - b.stroke},
        CBox{b.right - b.armX, b.bottom - b.stroke, b.armX, b.stroke},
        CBox{b.right - b.stroke, b.bottom - b.armY, b.stroke, b.armY - b.stroke},
    };
}

std::array<CBox, 4> CDecoration::buildEdgeLineRects(const Vector2D& pos, const Vector2D& size, double outerDist, double topExtra) const {
    const auto   b          = computeBounds(pos, size, outerDist, topExtra);
    const double lineStroke = std::min(static_cast<double>(std::max<Config::INTEGER>(g_cfg.linesThickness->value(), 1)), b.stroke);
    const double spanW      = std::max(0.0, (b.right - b.armX) - (b.left + b.armX));
    const double spanH      = std::max(0.0, (b.bottom - b.armY) - (b.top + b.armY));
    const double inset      = static_cast<double>(g_cfg.linesOffset->value());

    return {
        CBox{b.left + b.armX, b.top + inset, spanW, lineStroke},
        CBox{b.left + b.armX, b.bottom - lineStroke - inset, spanW, lineStroke},
        CBox{b.left + inset, b.top + b.armY, lineStroke, spanH},
        CBox{b.right - lineStroke - inset, b.top + b.armY, lineStroke, spanH},
    };
}

void CDecoration::renderGlowHalo(Render::CRenderContext& ctx, const CBox& box, const CHyprColor& baseColor, float alpha) const {
    static constexpr int kGlowSteps = 4;

    const float spread   = static_cast<float>(std::max<Config::INTEGER>(g_cfg.glowSize->value(), 0));
    const float strength = std::clamp(g_cfg.glowStrength->value(), 0.F, 1.F);
    if (spread <= 0.F || strength <= 0.F || alpha <= 0.F)
        return;

    for (int step = kGlowSteps; step >= 1; --step) {
        const float ratio      = static_cast<float>(step) / kGlowSteps;
        const float layerAlpha = strength * alpha * (1.F - ratio) / kGlowSteps;
        if (layerAlpha <= 0.F)
            continue;

        CRectPassElement::SRectData rectData;
        rectData.box   = CBox{box}.expand(spread * ratio);
        rectData.color = withAlpha(baseColor, layerAlpha);
        ctx.m_pass.add(makeUnique<CRectPassElement>(rectData));
    }
}

void CDecoration::draw(Render::CRenderContext& ctx, PHLMONITOR pMonitor, float const&, const Render::SWindowRenderPresentation& presentation) {
    if (m_isFlashing && isFlashExpired()) {
        m_isFlashing = false;
        m_flashMode  = eFlashMode::NONE;
    }

    const auto pWindow = m_window.lock();
    if (!pWindow || !Desktop::View::validMapped(pWindow) || pWindow->isHidden())
        return;

    m_lastMonitor = pMonitor;

    if (g_cfg.enabled->value() == 0 || Fullscreen::controller()->isFullscreen(pWindow))
        return;

    const float flashAlpha = evaluateFlashAlpha();
    if (flashAlpha <= 0.F)
        return;

    const bool       isActive = Desktop::focusState()->isWindowActive(pWindow);
    const CHyprColor rawColor = resolveBracketColor(isActive);
    const CHyprColor color    = withAlpha(rawColor, static_cast<float>(rawColor.a) * flashAlpha);
    if (color.a <= 0.F)
        return;

    const CHyprColor glowColor  = resolveGlowColor(color);
    const double     outerDist  = pWindow->presentation().borderSize() + g_cfg.offset->value() + g_cfg.thickness->value();
    const double     topExtra   = computeExtraTopReserved();
    const Vector2D   viewOffset = presentation.floatingOffset + presentation.workspaceOffset - pMonitor->m_position;
    const bool       drawGlow   = (g_cfg.glow->value() != 0) && m_isFlashing;

    const Vector2D winPos  = pWindow->position(Desktop::View::IGeometric::GEOMETRIC_CURRENT);
    const Vector2D winSize = pWindow->size(Desktop::View::IGeometric::GEOMETRIC_CURRENT);

    if (g_cfg.lines->value() != 0) {
        CHyprColor lineColor = color;
        if (const auto customLine = g_cfg.colLines->value(); customLine != 0) {
            const CHyprColor parsed{static_cast<uint64_t>(customLine)};
            lineColor = withAlpha(parsed, static_cast<float>(parsed.a) * flashAlpha);
        }

        if (lineColor.a > 0.F) {
            for (auto rect : buildEdgeLineRects(winPos, winSize, outerDist, topExtra)) {
                if (rect.w <= 0 || rect.h <= 0)
                    continue;

                CRectPassElement::SRectData rectData;
                rectData.box   = rect.translate(viewOffset).scale(pMonitor->m_scale).round();
                rectData.color = lineColor;
                ctx.m_pass.add(makeUnique<CRectPassElement>(rectData));
            }
        }
    }

    for (auto rect : buildCornerRects(winPos, winSize, outerDist, topExtra)) {
        const CBox scaledRect = rect.translate(viewOffset).scale(pMonitor->m_scale).round();

        if (drawGlow)
            renderGlowHalo(ctx, scaledRect, glowColor, color.a);

        CRectPassElement::SRectData rectData;
        rectData.box   = scaledRect;
        rectData.color = color;
        ctx.m_pass.add(makeUnique<CRectPassElement>(rectData));
    }
}

void CDecoration::updateWindow(PHLWINDOW) {
    damageEntire();
}

void CDecoration::damageEntire() {
    const auto pWindow = m_window.lock();
    if (!pWindow) {
        if (const auto pMonitor = m_lastMonitor.lock())
            g_pHyprRenderer->damageMonitor(pMonitor);
        else if (m_hasCachedDamage)
            g_pHyprRenderer->damageBox(m_cachedDamageBox);
        return;
    }

    const double glowExpand  = (g_cfg.glow->value() != 0) ? std::max<Config::INTEGER>(g_cfg.glowSize->value(), 0) : 0;
    const double linesExpand = (g_cfg.lines->value() != 0) ? std::max<Config::INTEGER>(-g_cfg.linesOffset->value(), 0) : 0;
    const double totalExpand = pWindow->presentation().borderSize() + g_cfg.offset->value() + g_cfg.thickness->value() + std::max(glowExpand, linesExpand);

    CBox damageBox = pWindow->geometricBox(Desktop::View::IGeometric::GEOMETRIC_CURRENT);
    damageBox.translate(pWindow->presentation().floatingOffset()).expand(totalExpand);

    const double topExtra = computeExtraTopReserved();
    damageBox.y -= topExtra;
    damageBox.h += topExtra;

    m_cachedDamageBox = damageBox;
    m_hasCachedDamage = true;

    g_pHyprRenderer->damageBox(damageBox);
}

} // namespace AgeCorners
