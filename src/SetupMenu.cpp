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
        edge->setPosition({size.width / 2.f, size.height / 2.f});
        root->addChild(edge);

        auto fill = ui::roundRect(
            {size.width - 3.f, size.height - 3.f},
            kPanel, 255, 9.f
        );
        fill->setPosition({size.width / 2.f, size.height / 2.f});
        root->addChild(fill);

        auto label = CCLabelBMFont::create(text.c_str(), "bigFont.fnt");
        label->limitLabelWidth(size.width - 12.f, 0.65f, 0.25f);
        label->setPosition({size.width / 2.f, size.height / 2.f});
        root->addChild(label);

        return root;
    }

    void addLabel(CCNode* parent, char const* text,
                  CCPoint pos, ccColor3B color = kMuted) {
        auto label = CCLabelBMFont::create(text, "chatFont.fnt");
        label->setColor(color);
        label->setScale(0.8f);
        label->setAnchorPoint({0.f, 0.5f});
        label->setPosition(pos);
        parent->addChild(label);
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

    auto win = CCDirector::sharedDirector()->getWinSize();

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

    int cols = static_cast<int>(std::ceil(win.width / tile)) + 3;
    int rows = static_cast<int>(std::ceil(win.height / tile)) + 3;

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            if ((r + c) % 2) continue;

            auto sq = CCLayerColor::create(
                {255, 255, 255, 7}, tile, tile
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

    // Header
    constexpr float barH = 34.f;

    auto bar = CCLayerColor::create(
        {14, 5, 30, 210}, win.width, barH
    );
    bar->setPosition({0.f, win.height - barH});
    this->addChild(bar, 2);

    auto title = CCLabelBMFont::create(
        "GAME SETUP", "bigFont.fnt"
    );
    title->setColor(kLavender);
    title->setScale(0.55f);
    title->setPosition({
        win.width / 2.f,
        win.height - barH / 2.f
    });
    this->addChild(title, 3);

    // Menus
    auto menu = CCMenu::create();
    menu->setPosition({0.f, 0.f});
    this->addChild(menu, 10);

    auto back = HoverButton::create(
        makeButton("Back", {58.f, 34.f}),
        this,
        menu_selector(SetupMenu::onBack)
    );

    back->setPosition({42.f, win.height - barH - 25.f});
    menu->addChild(back);
    m_buttons.push_back(back);

    // Main content
    auto root = CCNode::create();
    this->addChild(root, 5);

    auto heading = CCLabelBMFont::create(
        "Play in person", "bigFont.fnt"
    );
    heading->setColor(kWhite);
    heading->setPosition({
        win.width / 2.f,
        win.height * 0.79f
    });
    heading->limitLabelWidth(win.width - 40.f, 0.7f, 0.3f);
    root->addChild(heading);

    auto subtitle = CCLabelBMFont::create(
        "Set up both sides before the game.",
        "chatFont.fnt"
    );
    subtitle->setColor(kMuted);
    subtitle->setScale(0.75f);
    subtitle->setPosition({
        win.width / 2.f,
        win.height * 0.79f - 25.f
    });
    root->addChild(subtitle);

    // Settings panel
    float panelW = std::min(340.f, win.width - 36.f);
    float panelH = std::min(250.f, win.height * 0.46f);

    float cx = win.width / 2.f;
    float cy = win.height * 0.49f;

    auto panel = ui::roundRect(
        {panelW, panelH}, kPanel, 245, 12.f
    );
    panel->setPosition({cx, cy});
    root->addChild(panel);

    float left = cx - panelW / 2.f + 20.f;
    float right = cx + panelW / 2.f - 20.f;

    // Board rotation
    addLabel(root, "BOARD ROTATES",
        {left, cy + panelH / 2.f - 29.f});

    m_rotateValue = CCLabelBMFont::create(
        "OFF", "bigFont.fnt"
    );
    m_rotateValue->setAnchorPoint({1.f, 0.5f});
    m_rotateValue->setColor(kMuted);
    m_rotateValue->setScale(0.48f);
    m_rotateValue->setPosition({
        right, cy + panelH / 2.f - 29.f
    });
    root->addChild(m_rotateValue);

    auto rotateBtn = HoverButton::create(
        makeButton("Toggle", {92.f, 30.f}),
        this,
        menu_selector(SetupMenu::onRotateToggle)
    );

    rotateBtn->setPosition({
        right - 46.f,
        cy + panelH / 2.f - 61.f
    });

    menu->addChild(rotateBtn);
    m_buttons.push_back(rotateBtn);

    // Divider
    auto sep1 = CCLayerColor::create(
        {120, 80, 200, 75}, panelW - 36.f, 1.f
    );
    sep1->setPosition({
        left, cy + panelH / 2.f - 82.f
    });
    root->addChild(sep1);

    // Game type
    addLabel(root, "TYPE", {left, cy + 31.f});

    m_typeValue = CCLabelBMFont::create(
        "NORMAL", "bigFont.fnt"
    );
    m_typeValue->setAnchorPoint({1.f, 0.5f});
    m_typeValue->setColor(kLavender);
    m_typeValue->setScale(0.42f);
    m_typeValue->setPosition({right, cy + 31.f});
    root->addChild(m_typeValue);

    auto normal = HoverButton::create(
        makeButton("Normal", {112.f, 34.f}),
        this,
        menu_selector(SetupMenu::onNormal)
    );
    normal->setPosition({cx - 62.f, cy - 2.f});
    menu->addChild(normal);
    m_buttons.push_back(normal);

    auto chess960 = HoverButton::create(
        makeButton("Chess960", {112.f, 34.f}),
        this,
        menu_selector(SetupMenu::onChess960)
    );
    chess960->setPosition({cx + 62.f, cy - 2.f});
    menu->addChild(chess960);
    m_buttons.push_back(chess960);

    // Divider
    auto sep2 = CCLayerColor::create(
        {120, 80, 200, 75}, panelW - 36.f, 1.f
    );
    sep2->setPosition({left, cy - 32.f});
    root->addChild(sep2);

    // Players
    addLabel(root, "WHITE", {left, cy - 58.f});
    addLabel(root, "BLACK", {left, cy - 91.f});

    m_whiteName = CCLabelBMFont::create(
        "Player", "bigFont.fnt"
    );
    m_whiteName->setAnchorPoint({1.f, 0.5f});
    m_whiteName->setColor(kWhite);
    m_whiteName->setScale(0.48f);
    m_whiteName->setPosition({right, cy - 58.f});
    root->addChild(m_whiteName);

    m_blackName = CCLabelBMFont::create(
        "Opponent", "bigFont.fnt"
    );
    m_blackName->setAnchorPoint({1.f, 0.5f});
    m_blackName->setColor(kWhite);
    m_blackName->setScale(0.48f);
    m_blackName->setPosition({right, cy - 91.f});
    root->addChild(m_blackName);

    auto swap = HoverButton::create(
        makeButton("Swap sides", {132.f, 32.f}),
        this,
        menu_selector(SetupMenu::onSwap)
    );

    swap->setPosition({
        cx, cy - panelH / 2.f - 22.f
    });

    menu->addChild(swap);
    m_buttons.push_back(swap);

    // Play button: deliberately visual-only for now.
    auto play = makeButton(
        "Play",
        {std::min(210.f, win.width - 70.f), 44.f}
    );
    play->setPosition({
        cx, std::max(38.f, win.height * 0.105f)
    });
    root->addChild(play);

    auto note = CCLabelBMFont::create(
        "Board preview is the next step",
        "chatFont.fnt"
    );
    note->setColor(kDim);
    note->setScale(0.62f);
    note->setPosition({
        cx, std::max(16.f, win.height * 0.045f)
    });
    root->addChild(note);

    // Entrance animation
    root->setPosition({0.f, -24.f});
    root->runAction(CCSequence::create(
        CCDelayTime::create(0.08f),
        CCEaseExponentialOut::create(
            CCMoveTo::create(0.6f, {0.f, 0.f})
        ),
        nullptr
    ));

#ifdef GEODE_IS_DESKTOP
    this->scheduleUpdate();
#endif

    return true;
}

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
