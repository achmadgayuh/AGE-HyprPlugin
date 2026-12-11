#pragma once

#include <array>
#include <chrono>
#include <cstdint>
#include <string>

#include <hyprland/src/desktop/DesktopTypes.hpp>
#include <hyprland/src/render/decorations/IHyprWindowDecoration.hpp>

namespace AgeCorners {

class CDecoration final : public IHyprWindowDecoration {
  public:
    explicit CDecoration(PHLWINDOW pWindow, bool triggerSpawnFlash = false);
    ~CDecoration() override = default;

    SDecorationPositioningInfo getPositioningInfo() override;
    void                       onPositioningReply(const SDecorationPositioningReply& reply) override;
    void                       draw(Render::CRenderContext& ctx, PHLMONITOR pMonitor, float const& a, const Render::SWindowRenderPresentation& presentation) override;
    eDecorationType            getDecorationType() override;
    void                       updateWindow(PHLWINDOW pWindow) override;
    void                       damageEntire() override;
    eDecorationLayer           getDecorationLayer() override;
    uint64_t                   getDecorationFlags() override;
    std::string                getDisplayName() override;

    void triggerSpawnFlash();
    void triggerFocusFlash();

  private:
    enum class eFlashMode : uint8_t {
        NONE = 0,
        FOCUS,
        SPAWN,
    };

    double              computeExtraTopReserved() const;
    std::array<CBox, 8> buildCornerRects(const Vector2D& pos, const Vector2D& size, double outerDist, double topExtra) const;
    std::array<CBox, 4> buildEdgeLineRects(const Vector2D& pos, const Vector2D& size, double outerDist, double topExtra) const;
    void                renderGlowHalo(Render::CRenderContext& ctx, const CBox& box, const CHyprColor& baseColor, float alpha) const;

    void  startFlash(eFlashMode mode, int count, int durationMs);
    bool  isFlashExpired() const;
    float evaluateFlashAlpha();

    PHLWINDOWREF                          m_window;
    PHLMONITORREF                         m_lastMonitor;

    CBox                                  m_cachedDamageBox;
    bool                                  m_hasCachedDamage = false;

    bool                                  m_isFlashing     = false;
    eFlashMode                            m_flashMode      = eFlashMode::NONE;
    std::chrono::steady_clock::time_point m_flashStartTime;
    int                                   m_flashCycles    = 0;
    int                                   m_flashPhaseMs   = 0;
};

} // namespace AgeCorners
