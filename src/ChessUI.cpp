#include "ChessUI.hpp"

#include <algorithm>

namespace {
    constexpr int kScaleTag = 0x5CA1E;
    constexpr int kFadeTag  = 0xFADE;
    constexpr int kTintTag  = 0x7147;
    constexpr int kPulseTag = 0x9015E;
}

CCScale9Sprite* ui::roundRect(
    CCSize const& size,
    ccColor3B color,
    GLubyte opacity,
    float radius
) {
    auto spr = CCScale9Sprite::create("square02b_001.png");
    if (!spr) spr = CCScale9Sprite::create("square02_001.png");
    if (!spr) return nullptr;

    auto orig = spr->getContentSize();

    float cap = std::max(
        1.f,
        std::min(orig.width, orig.height) / 3.f
    );

    float minSide = std::max(
        1.f,
        std::min(size.width, size.height)
    );

    float scale = std::min(
        radius / cap,
        minSide / (cap * 2.2f)
    );

    scale = std::max(scale, 0.01f);

    spr->setAnchorPoint({0.5f, 0.5f});
    spr->setContentSize({
        size.width / scale,
        size.height / scale
    });

    spr->setScale(scale);
    spr->setColor(color);
    spr->setOpacity(opacity);

    return spr;
}

void ui::fadeTo(CCNode* node, float time, GLubyte opacity) {
    if (!node) return;

    node->stopActionByTag(kPulseTag);
    node->stopActionByTag(kFadeTag);

    auto action = CCEaseSineOut::create(
        CCFadeTo::create(time, opacity)
    );

    action->setTag(kFadeTag);
    node->runAction(action);
}

void ui::pulse(
    CCNode* node,
    GLubyte low,
    GLubyte high,
    float period
) {
    if (!node) return;

    node->stopActionByTag(kFadeTag);
    node->stopActionByTag(kPulseTag);

    auto loop = CCRepeatForever::create(
        CCSequence::create(
            CCEaseSineInOut::create(
                CCFadeTo::create(period / 2.f, high)
            ),
            CCEaseSineInOut::create(
                CCFadeTo::create(period / 2.f, low)
            ),
            nullptr
        )
    );

    loop->setTag(kPulseTag);
    node->runAction(loop);
}

void ui::tintTo(
    CCNode* node,
    float time,
    ccColor3B color
) {
    if (!node) return;

    node->stopActionByTag(kTintTag);

    auto action = CCEaseSineOut::create(
        CCTintTo::create(
            time,
            color.r,
            color.g,
            color.b
        )
    );

    action->setTag(kTintTag);
    node->runAction(action);
}

// ================= HOVER BUTTON =================

HoverButton* HoverButton::create(
    CCNode* content,
    CCObject* target,
    SEL_MenuHandler selector
) {
    auto ret = new HoverButton();

    if (ret && ret->init(content, target, selector)) {
        ret->autorelease();
        return ret;
    }

    CC_SAFE_DELETE(ret);
    return nullptr;
}

bool HoverButton::init(
    CCNode* content,
    CCObject* target,
    SEL_MenuHandler selector
) {
    if (!content) return false;

    if (!CCMenuItem::initWithTarget(target, selector)) {
        return false;
    }

    auto size = content->getContentSize();

    if (size.width <= 0.f || size.height <= 0.f) {
        return false;
    }

    // The button's hitbox and visual content use the same dimensions.
    this->setContentSize(size);
    this->setAnchorPoint({0.5f, 0.5f});

    m_content = content;

    // Keep the visual content centered inside the actual menu item.
    m_content->setAnchorPoint({0.5f, 0.5f});
    m_content->setPosition({
        size.width * 0.5f,
        size.height * 0.5f
    });

    this->addChild(m_content);

    return true;
}

bool HoverButton::containsWorldPoint(CCPoint const& point) {
    if (!this->isVisible() || !this->isEnabled()) {
        return false;
    }

    auto local = this->convertToNodeSpace(point);
    auto size = this->getContentSize();

    // Match the actual menu item's local bounds.
    return local.x >= 0.f &&
           local.y >= 0.f &&
           local.x <= size.width &&
           local.y <= size.height;
}

void HoverButton::setHovered(bool hovered) {
    if (m_hovered == hovered) return;

    m_hovered = hovered;
    this->refresh();
}

void HoverButton::selected() {
    CCMenuItem::selected();

    m_pressed = true;
    this->refresh();
}

void HoverButton::unselected() {
    CCMenuItem::unselected();

    m_pressed = false;
    this->refresh();
}

void HoverButton::refresh() {
    if (!m_content) return;

    float target = m_pressed
        ? m_pressScale
        : (m_hovered ? m_hoverScale : 1.f);

    m_content->stopActionByTag(kScaleTag);

    CCActionInterval* action = m_pressed
        ? static_cast<CCActionInterval*>(
            CCEaseOut::create(
                CCScaleTo::create(0.08f, target),
                2.f
            )
        )
        : static_cast<CCActionInterval*>(
            CCEaseBackOut::create(
                CCScaleTo::create(0.25f, target)
            )
        );

    action->setTag(kScaleTag);
    m_content->runAction(action);

    bool highlight = this->isHighlighted();

    if (highlight != m_lastHighlight) {
        m_lastHighlight = highlight;

        if (m_onStateChange) {
            m_onStateChange(this, highlight);
        }
    }
}
