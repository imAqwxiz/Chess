#include "SetupMenu.hpp"
#include "PlayMenu.hpp"
#include "ChessUI.hpp"

#include <algorithm>
#include <cmath>
#include <random>

using namespace theme;

namespace {
    std::mt19937& rng() {
        static std::mt19937 r{std::random_device{}()};
        return r;
    }

    float randf(float lo, float hi) {
        std::uniform_real_distribution<float> dist(lo, hi);
        return dist(rng());
    }

    void slideIn(CCNode* node, CCPoint const& target, float delay) {
        node->runAction(CCSequence::create(
            CCDelayTime::create(delay),
            CCEaseExponentialOut::create(
                CCMoveTo::create(0.7f, target)
            ),
            nullptr
        ));
    }
}

PlayMenu* PlayMenu::create() {
    auto ret = new PlayMenu();

    if (ret && ret->init()) {
        ret->autorelease();
        return ret;
    }

    CC_SAFE_DELETE(ret);
    return nullptr;
}

CCScene* PlayMenu::scene() {
    auto scene = CCScene::create();
    scene->addChild(PlayMenu::create());
    return scene;
}

bool PlayMenu::init() {
    if (!CCLayer::init()) return false;

    this->setKeypadEnabled(true);

    auto win = CCDirector::sharedDirector()->getWinSize();

    // ================= BACKGROUND =================

    auto bg = CCLayerGradient::create(
        {48, 16, 96, 255},
        {12, 4, 30, 255}
    );
    bg->setContentSize(win);
    this->addChild(bg, -10);

    // Animated checkerboard
    constexpr float tile = 40.f;

    auto checker = CCNode::create();

    int cols = static_cast<int>(std::ceil(win.width / tile)) + 3;
    int rows = static_cast<int>(std::ceil(win.height / tile)) + 3;

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            if ((r + c) % 2 != 0) continue;

            auto sq = CCLayerColor::create(
                {255, 255, 255, 7},
                tile,
                tile
            );

            sq->setPosition({
                (c - 2) * tile,
                (r - 2) * tile
            });

            checker->addChild(sq);
        }
    }

    checker->runAction(CCRepeatForever::create(
        CCSequence::create(
            CCMoveBy::create(12.f, {tile * 2.f, tile * 2.f}),
            CCPlace::create({0.f, 0.f}),
            nullptr
        )
    ));

    this->addChild(checker, -9);

    // Glows
    auto leftGlow = CCLayerGradient::create(
        {140, 60, 255, 70},
        {140, 60, 255, 0},
        {1.f, 0.f}
    );

    leftGlow->setContentSize({
        win.width * 0.6f,
        win.height
    });

    this->addChild(leftGlow, -8);

    auto bottomGlow = CCLayerGradient::create(
        {120, 50, 230, 80},
        {120, 50, 230, 0},
        {0.f, 1.f}
    );

    bottomGlow->setContentSize({
        win.width,
        110.f
    });

    this->addChild(bottomGlow, -8);

    // Floating particles
    for (int i = 0; i < 18; ++i) {
        float size = randf(2.f, 5.f);
        float x = randf(0.f, win.width);
        float duration = randf(7.f, 13.f);

        auto peak = static_cast<GLubyte>(
            randf(60.f, 150.f)
        );

        auto spark = CCLayerColor::create(
            {210, 180, 255, 0},
            size,
            size
        );

        spark->setPosition({x, -10.f});

        auto rise = CCSpawn::create(
            CCMoveBy::create(
                duration,
                {randf(-30.f, 30.f), win.height + 20.f}
            ),
            CCSequence::create(
                CCFadeTo::create(duration * 0.25f, peak),
                CCDelayTime::create(duration * 0.45f),
                CCFadeTo::create(duration * 0.3f, 0),
                nullptr
            ),
            nullptr
        );

        spark->runAction(CCRepeatForever::create(
            CCSequence::create(
                CCDelayTime::create(randf(0.f, 5.f)),
                CCPlace::create({x, -10.f}),
                rise,
                nullptr
            )
        ));

        this->addChild(spark, -7);
    }

    // ================= TOP BAR =================

    constexpr float barH = 34.f;

    auto topRoot = CCNode::create();
    this->addChild(topRoot, 10);

    auto bar = CCLayerColor::create(
        {14, 5, 30, 210},
        win.width,
        barH
    );

    bar->setPosition({
        0.f,
        win.height - barH
    });

    topRoot->addChild(bar);

    auto barGlow = CCLayerGradient::create(
        {170, 110, 255, 70},
        {170, 110, 255, 0}
    );

    barGlow->setContentSize({
        win.width,
        10.f
    });

    barGlow->setPosition({
        0.f,
        win.height - barH - 10.f
    });

    topRoot->addChild(barGlow);

    auto barLine = CCLayerColor::create(
        {180, 130, 255, 220},
        win.width,
        1.f
    );

    barLine->setPosition({
        0.f,
        win.height - barH
    });

    topRoot->addChild(barLine);

    auto pageLabel = CCLabelBMFont::create(
        "GAME MODES",
        "bigFont.fnt"
    );

    pageLabel->setColor(kLavender);
    pageLabel->setScale(0.55f);
    pageLabel->setPosition({
        win.width / 2.f,
        win.height - barH / 2.f
    });

    topRoot->addChild(pageLabel);

    topRoot->setPosition({0.f, 20.f});
    slideIn(topRoot, {0.f, 0.f}, 0.05f);

    // ================= BACK BUTTON =================

    auto menu = CCMenu::create();
    menu->setPosition({0.f, 0.f});
    this->addChild(menu, 20);

    constexpr float backS = 36.f;

    auto backContent = CCNode::create();
    backContent->setContentSize({backS, backS});

    auto backGlow = ui::roundRect(
        {backS + 10.f, backS + 10.f},
        kAccent,
        0,
        12.f
    );

    backGlow->setPosition({
        backS / 2.f,
        backS / 2.f
    });

    backContent->addChild(backGlow);

    auto backEdge = ui::roundRect(
        {backS, backS},
        kPanelEdge,
        220,
        10.f
    );

    backEdge->setPosition({
        backS / 2.f,
        backS / 2.f
    });

    backContent->addChild(backEdge);

    auto backFill = ui::roundRect(
        {backS - 2.f, backS - 2.f},
        kPanel,
        255,
        9.f
    );

    backFill->setPosition({
        backS / 2.f,
        backS / 2.f
    });

    backContent->addChild(backFill);

    if (auto arrow = CCSprite::createWithSpriteFrameName(
        "GJ_arrow_03_001.png"
    )) {
        arrow->setScale(
            22.f / arrow->getContentHeight()
        );

        arrow->setPosition({
            backS / 2.f,
            backS / 2.f
        });

        backContent->addChild(arrow);
    }

    auto backBtn = HoverButton::create(
        backContent,
        this,
        menu_selector(PlayMenu::onBack)
    );

    backBtn->setHoverScale(1.12f);

    backBtn->setOnStateChange(
        [backGlow, backEdge](HoverButton*, bool on) {
            ui::fadeTo(
                backGlow,
                0.18f,
                on ? 150 : 0
            );

            ui::tintTo(
                backEdge,
                0.18f,
                on ? kLavender : kPanelEdge
            );
        }
    );

    backBtn->setPosition({
        28.f,
        win.height - barH - 26.f
    });

    menu->addChild(backBtn);
    m_buttons.push_back(backBtn);

    // ================= PAGE CONTENT =================

    auto content = CCNode::create();
    this->addChild(content, 5);

    // Heading
    auto heading = CCLabelBMFont::create(
        "Choose your game mode",
        "bigFont.fnt"
    );

    heading->setColor(kWhite);
    heading->limitLabelWidth(
        win.width - 60.f,
        0.75f,
        0.3f
    );

    heading->setPosition({
        win.width / 2.f,
        win.height * 0.68f
    });

    content->addChild(heading);

    auto subtitle = CCLabelBMFont::create(
        "Select how you want to play.",
        "chatFont.fnt"
    );

    subtitle->setColor(kMuted);
    subtitle->setPosition({
        win.width / 2.f,
        win.height * 0.68f - 28.f
    });

    content->addChild(subtitle);

    // ================= PLAY OVER THE BOARD CARD =================

    float cardW = std::min(330.f, win.width - 50.f);
    constexpr float cardH = 86.f;

    float cardX = win.width / 2.f;
    float cardY = win.height * 0.43f;

    auto card = CCNode::create();
    card->setContentSize({cardW, cardH});
    card->setAnchorPoint({0.5f, 0.5f});
    card->setPosition({cardX, cardY});

    content->addChild(card);

    // Card glow
    auto cardGlow = ui::roundRect(
        {cardW + 18.f, cardH + 18.f},
        kAccent,
        45,
        16.f
    );

    cardGlow->setPosition({
        cardW / 2.f,
        cardH / 2.f
    });

    card->addChild(cardGlow);
    ui::pulse(cardGlow, 25, 65, 3.f);

    // Card edge
    auto cardEdge = ui::roundRect(
        {cardW, cardH},
        kPanelEdge,
        230,
        12.f
    );

    cardEdge->setPosition({
        cardW / 2.f,
        cardH / 2.f
    });

    card->addChild(cardEdge);

    // Card background
    auto cardFill = ui::roundRect(
        {cardW - 3.f, cardH - 3.f},
        kPanel,
        250,
        11.f
    );

    cardFill->setPosition({
        cardW / 2.f,
        cardH / 2.f
    });

    card->addChild(cardFill);

    // Chess icon
    auto icon = CCLabelBMFont::create(
        "CHESS",
        "bigFont.fnt"
    );

    icon->setColor(kLavender);
    icon->setScale(0.45f);
    icon->setPosition({
        42.f,
        cardH / 2.f
    });

    card->addChild(icon);

    // Main option title
    auto optionTitle = CCLabelBMFont::create(
        "Play Over the Board",
        "bigFont.fnt"
    );

    optionTitle->setAnchorPoint({0.f, 0.5f});
    optionTitle->setColor(kWhite);
    optionTitle->setScale(0.48f);
    optionTitle->limitLabelWidth(
        cardW - 115.f,
        0.48f,
        0.25f
    );

    optionTitle->setPosition({
        78.f,
        cardH / 2.f + 10.f
    });

    card->addChild(optionTitle);

    // Description
    auto description = CCLabelBMFont::create(
        "Play chess on a standard board.",
        "chatFont.fnt"
    );

    description->setAnchorPoint({0.f, 0.5f});
    description->setColor(kMuted);
    description->setScale(0.65f);
    description->limitLabelWidth(
        cardW - 115.f,
        0.65f,
        0.2f
    );

    description->setPosition({
        78.f,
        cardH / 2.f - 12.f
    });

    card->addChild(description);

    // Coming soon label
    auto coming = CCLabelBMFont::create(
        "COMING SOON",
        "chatFont.fnt"
    );

    coming->setColor(kLavender);
    coming->setScale(0.55f);
    coming->setPosition({
        cardW - 52.f,
        13.f
    });

    card->addChild(coming);

    // Small decorative accent
    auto accent = CCLayerColor::create(
        {kAccentHi.r, kAccentHi.g, kAccentHi.b, 255},
        3.f,
        cardH - 24.f
    );

    accent->setPosition({10.f, 12.f});
    card->addChild(accent);

    // Card click area
    auto cardMenu = CCMenu::create();
    cardMenu->setPosition({0.f, 0.f});
    content->addChild(cardMenu, 20);

    auto hitArea = CCLayerColor::create(
        {0, 0, 0, 0},
        cardW,
        cardH
    );

    auto cardButton = HoverButton::create(
        hitArea,
        this,
        menu_selector(PlayMenu::onPlayOverTheBoard)
    );

    cardButton->setPosition({cardX, cardY});
    cardMenu->addChild(cardButton);
    m_buttons.push_back(cardButton);

    // Entrance animation
    content->setPosition({0.f, -35.f});

    content->runAction(CCSequence::create(
        CCDelayTime::create(0.12f),
        CCEaseExponentialOut::create(
            CCMoveTo::create(0.65f, {0.f, 0.f})
        ),
        nullptr
    ));

#ifdef GEODE_IS_DESKTOP
    this->scheduleUpdate();
#endif

    return true;
}

// ================= INPUT =================

void PlayMenu::update(float) {
#ifdef GEODE_IS_DESKTOP
    auto mouse = geode::cocos::getMousePos();

    for (auto btn : m_buttons) {
        btn->setHovered(
            btn->isEnabled() &&
            btn->containsWorldPoint(mouse)
        );
    }
#endif
}

void PlayMenu::onBack(CCObject*) {
    if (m_leaving) return;

    m_leaving = true;

    CCDirector::sharedDirector()->popSceneWithTransition(
        0.5f,
        PopTransition::kPopTransitionFade
    );
}

void PlayMenu::keyBackClicked() {
    this->onBack(nullptr);
}


void PlayMenu::onPlayOverTheBoard(CCObject*) {
    if (m_leaving) return;

    m_leaving = true;

    CCDirector::sharedDirector()->pushScene(
        CCTransitionFade::create(
            0.5f,
            SetupMenu::scene()
        )
    );
}

void PlayMenu::onEnterTransitionDidFinish() {
    CCLayer::onEnterTransitionDidFinish();
    m_leaving = false;
}
