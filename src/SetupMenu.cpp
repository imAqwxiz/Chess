#include "SetupMenu.hpp"
#include "ChessUI.hpp"

#include <algorithm>
#include <cmath>

using namespace theme;

namespace {
    CCNode* makeButton(std::string const& text, CCSize size) {
        auto root = CCNode::create();
        root->setContentSize(size);

        auto edge = ui::roundRect(size, kPanelEdge, 255, 10.f);
        edge->setPosition({
            size.width * 0.5f,
            size.height * 0.5f
        });
        root->addChild(edge);

        auto fill = ui::roundRect(
            {size.width - 3.f, size.height - 3.f},
            kPanel,
            255,
            9.f
        );
        fill->setPosition({
            size.width * 0.5f,
            size.height * 0.5f
        });
        root->addChild(fill);

        auto label = CCLabelBMFont::create(
            text.c_str(),
            "bigFont.fnt"
        );

        label->setAnchorPoint({0.5f, 0.5f});
        label->setPosition({
            size.width * 0.5f,
            size.height * 0.5f
        });
        label->limitLabelWidth(size.width - 16.f, 0.65f, 0.25f);

        root->addChild(label);

        return root;
    }

    void addLabel(
        CCNode* parent,
        char const* text,
        CCPoint pos,
        ccColor3B color = kMuted
    ) {
        auto label = CCLabelBMFont::create(
            text,
            "chatFont.fnt"
        );

        label->setColor(color);
        label->setScale(0.8f);
        label->setAnchorPoint({0.f, 0.5f});
        label->setPosition(pos);

        parent->addChild(label);
    }

    CCLayerColor* makeDivider(float width) {
        return CCLayerColor::create(
            {120, 80, 200, 75},
            width,
            1.f
        );
    }
}

SetupMenu* SetupMenu::create() {
    auto ret = new SetupMenu();

    if (ret && ret->init()) {
        ret->autorelease();
        return ret;
    }

    CC_SAFE_DELETE(ret);
    return nullptr;
}

CCScene* SetupMenu::scene() {
    auto scene = CCScene::create();
    scene->addChild(SetupMenu::create());
    return scene;
}

bool SetupMenu::init() {
    if (!CCLayer::init()) return false;

    this->setKeypadEnabled(true);

    const auto win = CCDirector::sharedDirector()->getWinSize();

    const float cx = win.width * 0.5f;

    // Background
    auto bg = CCLayerGradient::create(
        {48, 16, 96, 255},
        {12, 4, 30, 255}
    );

    bg->setContentSize(win);
    this->addChild(bg, -10);

    // Animated checkerboard
    constexpr float tile = 40.f;

    auto checker = CCNode::create();

    const int cols =
        static_cast<int>(std::ceil(win.width / tile)) + 3;

    const int rows =
        static_cast<int>(std::ceil(win.height / tile)) + 3;

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            if ((r + c) % 2) continue;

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
            CCMoveBy::create(
                12.f,
                {tile * 2.f, tile * 2.f}
            ),
            CCPlace::create({0.f, 0.f}),
            nullptr
        )
    ));

    this->addChild(checker, -9);

    // Header
    constexpr float barH = 34.f;

    auto bar = CCLayerColor::create(
        {14, 5, 30, 210},
        win.width,
        barH
    );

    bar->setPosition({
        0.f,
        win.height - barH
    });

    this->addChild(bar, 2);

    auto title = CCLabelBMFont::create(
        "GAME SETUP",
        "bigFont.fnt"
    );

    title->setColor(kLavender);
    title->setScale(0.55f);
    title->setPosition({
        cx,
        win.height - barH * 0.5f
    });

    this->addChild(title, 3);

    // Main menu
    auto menu = CCMenu::create();
    menu->setPosition({0.f, 0.f});
    this->addChild(menu, 10);

    // Back button
    auto back = HoverButton::create(
        makeButton("Back", {58.f, 34.f}),
        this,
        menu_selector(SetupMenu::onBack)
    );

    back->setPosition({
        42.f,
        win.height - barH - 25.f
    });

    menu->addChild(back);
    m_buttons.push_back(back);

    // Main content
    auto root = CCNode::create();
    this->addChild(root, 5);

    // Heading
    auto heading = CCLabelBMFont::create(
        "Play in person",
        "bigFont.fnt"
    );

    heading->setColor(kWhite);
    heading->setPosition({
        cx,
        win.height * 0.79f
    });

    heading->limitLabelWidth(
        win.width - 40.f,
        0.7f,
        0.3f
    );

    root->addChild(heading);

    auto subtitle = CCLabelBMFont::create(
        "Set up both sides before the game.",
        "chatFont.fnt"
    );

    subtitle->setColor(kMuted);
    subtitle->setScale(0.75f);
    subtitle->setPosition({
        cx,
        win.height * 0.79f - 25.f
    });

    root->addChild(subtitle);

    // Responsive panel
    const float panelW = std::min(
        340.f,
        win.width - 36.f
    );

    const float panelH = std::min(
        250.f,
        win.height * 0.48f
    );

    const float cy = win.height * 0.49f;

    const float panelTop = cy + panelH * 0.5f;
    const float panelBottom = cy - panelH * 0.5f;

    const float left = cx - panelW * 0.5f + 20.f;
    const float right = cx + panelW * 0.5f - 20.f;

    auto panel = ui::roundRect(
        {panelW, panelH},
        kPanel,
        245,
        12.f
    );

    panel->setPosition({cx, cy});
    root->addChild(panel);

    // -------------------------------------------------
    // BOARD ROTATION
    // -------------------------------------------------

    const float rotateY = cy + panelH * 0.36f;

    addLabel(
        root,
        "BOARD ROTATES",
        {left, rotateY}
    );

    m_rotateValue = CCLabelBMFont::create(
        "OFF",
        "bigFont.fnt"
    );

    m_rotateValue->setAnchorPoint({1.f, 0.5f});
    m_rotateValue->setColor(kMuted);
    m_rotateValue->setScale(0.48f);
    m_rotateValue->setPosition({
        right,
        rotateY
    });

    root->addChild(m_rotateValue);

    // Toggle is now on its own row, below the status.
    auto rotateBtn = HoverButton::create(
        makeButton("Toggle", {92.f, 30.f}),
        this,
        menu_selector(SetupMenu::onRotateToggle)
    );

    rotateBtn->setPosition({
        right - 46.f,
        cy + panelH * 0.20f
    });

    menu->addChild(rotateBtn);
    m_buttons.push_back(rotateBtn);

    // -------------------------------------------------
    // GAME TYPE
    // -------------------------------------------------

    const float typeY = cy + panelH * 0.13f;

    addLabel(
        root,
        "TYPE",
        {left, typeY}
    );

    m_typeValue = CCLabelBMFont::create(
        "NORMAL",
        "bigFont.fnt"
    );

    m_typeValue->setAnchorPoint({1.f, 0.5f});
    m_typeValue->setColor(kLavender);
    m_typeValue->setScale(0.42f);
    m_typeValue->setPosition({
        right,
        typeY
    });

    root->addChild(m_typeValue);

    const float typeButtonsY = cy + panelH * 0.015f;

    auto normal = HoverButton::create(
        makeButton("Normal", {112.f, 34.f}),
        this,
        menu_selector(SetupMenu::onNormal)
    );

    normal->setPosition({
        cx - 62.f,
        typeButtonsY
    });

    menu->addChild(normal);
    m_buttons.push_back(normal);

    auto chess960 = HoverButton::create(
        makeButton("Chess960", {112.f, 34.f}),
        this,
        menu_selector(SetupMenu::onChess960)
    );

    chess960->setPosition({
        cx + 62.f,
        typeButtonsY
    });

    menu->addChild(chess960);
    m_buttons.push_back(chess960);

    // Divider
    auto sep1 = makeDivider(panelW - 36.f);

    sep1->setPosition({
        left,
        cy - panelH * 0.12f
    });

    root->addChild(sep1);

    // -------------------------------------------------
    // PLAYER SIDES
    // -------------------------------------------------

    const float whiteY = cy - panelH * 0.27f;
    const float blackY = cy - panelH * 0.43f;

    addLabel(
        root,
        "WHITE",
        {left, whiteY}
    );

    addLabel(
        root,
        "BLACK",
        {left, blackY}
    );

    m_whiteName = CCLabelBMFont::create(
        "Player",
        "bigFont.fnt"
    );

    m_whiteName->setAnchorPoint({1.f, 0.5f});
    m_whiteName->setColor(kWhite);
    m_whiteName->setScale(0.48f);
    m_whiteName->setPosition({
        right,
        whiteY
    });

    root->addChild(m_whiteName);

    m_blackName = CCLabelBMFont::create(
        "Opponent",
        "bigFont.fnt"
    );

    m_blackName->setAnchorPoint({1.f, 0.5f});
    m_blackName->setColor(kWhite);
    m_blackName->setScale(0.48f);
    m_blackName->setPosition({
        right,
        blackY
    });

    root->addChild(m_blackName);

    // -------------------------------------------------
    // BOTTOM BUTTONS
    // -------------------------------------------------

    // Keep Swap sides below the panel.
    const float swapY = panelBottom - 24.f;

    auto swap = HoverButton::create(
        makeButton("Swap sides", {132.f, 32.f}),
        this,
        menu_selector(SetupMenu::onSwap)
    );

    swap->setPosition({
        cx,
        swapY
    });

    menu->addChild(swap);
    m_buttons.push_back(swap);

    // Play is visual-only for now.
    // Keep it below Swap sides with a guaranteed gap.
    const float playY = std::max(
        24.f,
        swapY - 48.f
    );

    auto play = makeButton(
        "Play",
        {
            std::min(210.f, win.width - 70.f),
            40.f
        }
    );

    play->setPosition({
        cx,
        playY
    });

    root->addChild(play);

    // Entrance animation
    root->setPosition({0.f, -18.f});

    root->runAction(CCSequence::create(
        CCDelayTime::create(0.08f),
        CCEaseExponentialOut::create(
            CCMoveTo::create(
                0.6f,
                {0.f, 0.f}
            )
        ),
        nullptr
    ));

#ifdef GEODE_IS_DESKTOP
    this->scheduleUpdate();
#endif

    return true;
}

// -------------------------------------------------
// BUTTON CALLBACKS
// -------------------------------------------------

void SetupMenu::onRotateToggle(CCObject*) {
    m_boardRotates = !m_boardRotates;

    m_rotateValue->setString(
        m_boardRotates ? "ON" : "OFF"
    );

    m_rotateValue->setColor(
        m_boardRotates ? kGreen : kMuted
    );
}

void SetupMenu::onNormal(CCObject*) {
    m_chess960 = false;
    m_typeValue->setString("NORMAL");
}

void SetupMenu::onChess960(CCObject*) {
    m_chess960 = true;
    m_typeValue->setString("CHESS960");
}

void SetupMenu::onSwap(CCObject*) {
    m_swapped = !m_swapped;
    refreshPlayers();
}

void SetupMenu::refreshPlayers() {
    m_whiteName->setString(
        m_swapped ? "Opponent" : "Player"
    );

    m_blackName->setString(
        m_swapped ? "Player" : "Opponent"
    );
}

void SetupMenu::update(float) {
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

void SetupMenu::onBack(CCObject*) {
    if (m_leaving) return;

    m_leaving = true;

    CCDirector::sharedDirector()->popSceneWithTransition(
        0.5f,
        PopTransition::kPopTransitionFade
    );
}

void SetupMenu::keyBackClicked() {
    this->onBack(nullptr);
}
