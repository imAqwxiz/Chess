#pragma once
#include <Geode/Geode.hpp>
#include <functional>

using namespace geode::prelude;

// Shared colors for the purple theme
namespace theme {
    inline const ccColor3B kWhite     {255, 255, 255};
    inline const ccColor3B kLavender  {196, 162, 255};
    inline const ccColor3B kMuted     {160, 140, 200};
    inline const ccColor3B kDim       {120, 104, 160};
    inline const ccColor3B kAccent    {150,  80, 255};
    inline const ccColor3B kAccentHi  {178, 118, 255};
    inline const ccColor3B kPanel     { 26,  12,  50};
    inline const ccColor3B kPanelEdge {120,  80, 200};
    inline const ccColor3B kGreen     { 96, 228, 140};
    inline const ccColor3B kRed       {255,  96, 120};
    inline const ccColor3B kBoardLight{205, 175, 255};
    inline const ccColor3B kBoardDark { 98,  52, 170};
}

namespace ui {
    // Rounded rectangle made from the tintable white GD square.
    // `radius` is roughly the corner radius in points.
    CCScale9Sprite* roundRect(CCSize const& size, ccColor3B color, GLubyte opacity, float radius = 8.f);

    // Moves an RGBA node to an opacity / color without stacking up old tweens.
    // fadeTo and pulse cancel each other, so a node only ever runs one.
    void fadeTo(CCNode* node, float time, GLubyte opacity);
    void pulse(CCNode* node, GLubyte low, GLubyte high, float period);
    void tintTo(CCNode* node, float time, ccColor3B color);
}

// A menu button that reacts to the mouse hovering over it (desktop) and to
// being held down (all platforms, including touch screens).
// The visuals live in `getContent()`, which is scaled instead of the button
// itself so the hit box never jitters while it animates.
class HoverButton : public CCMenuItem {
public:
    using StateCallback = std::function<void(HoverButton*, bool highlighted)>;

    static HoverButton* create(CCNode* content, CCObject* target, SEL_MenuHandler selector);

    void setHovered(bool hovered);
    bool isHighlighted() const { return m_hovered || m_pressed; }
    bool containsWorldPoint(CCPoint const& point);

    void setOnStateChange(StateCallback cb) { m_onStateChange = std::move(cb); }
    void setHoverScale(float scale) { m_hoverScale = scale; }
    void setPressScale(float scale) { m_pressScale = scale; }

    CCNode* getContent() const { return m_content; }

    void selected() override;
    void unselected() override;

protected:
    bool init(CCNode* content, CCObject* target, SEL_MenuHandler selector);
    void refresh();

    CCNode* m_content = nullptr;
    bool m_hovered = false;
    bool m_pressed = false;
    bool m_lastHighlight = false;
    float m_hoverScale = 1.07f;
    float m_pressScale = 0.94f;
    StateCallback m_onStateChange;
};
