#include "PlayMenu.hpp"
#include "ChessMenu.hpp"
#include "PlayMenu.hpp"
#include "ChessUI.hpp"
#include "GameHistory.hpp"

#include <algorithm>
#include <cmath>
#include <ctime>
#include <random>
#include <string>
#include <vector>

// TEMP: shows fake rows while there are no real games, so you can check the
// layout and colors. Set to false once the board saves real games.
static constexpr bool SHOW_SAMPLE_GAMES = true;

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

    std::string getUsername() {
        std::string name = GJAccountManager::get()->m_username;
        if (name.empty()) name = GameManager::get()->m_playerName;
        if (name.empty()) name = "Player";
        return name;
    }

    std::string pickMotd(std::string const& user) {
        std::vector<std::string> motds;

        auto json = utils::file::readJson(Mod::get()->getResourcesDir() / "motd.json");
        if (json.isOk()) {
            auto arr = json.unwrap()["motds"].asArray();
            if (arr.isOk()) {
                for (auto const& m : arr.unwrap()) {
                    auto s = m.asString();
                    if (s.isOk()) motds.push_back(s.unwrap());
                }
            }
        }
        if (motds.empty()) motds.push_back("Ready for a game?");

        std::uniform_int_distribution<size_t> dist(0, motds.size() - 1);
        std::string motd = motds[dist(rng())];

        size_t pos = 0;
        while ((pos = motd.find("{user}", pos)) != std::string::npos) {
            motd.replace(pos, 6, user);
            pos += user.size();
        }
        return motd;
    }

    std::string formatDate(int64_t t) {
        std::time_t tt = static_cast<std::time_t>(t);
        std::tm* tmv = std::localtime(&tt);
        if (!tmv) return "-";
        char buf[32];
        std::strftime(buf, sizeof(buf), "%b %d", tmv);
        return buf;
    }

    void addCell(CCNode* parent, std::string const& text, float x, float y,
                 float anchorX, ccColor3B color, float maxW) {
        auto label = CCLabelBMFont::create(text.c_str(), "chatFont.fnt");
        label->setAnchorPoint({anchorX, 0.5f});
        label->setPosition({x, y});
        label->setColor(color);
        label->limitLabelWidth(maxW, 0.6f, 0.2f);
        parent->addChild(label);
    }

    // Same columns for the header and every row
    void addColumns(CCNode* row, float w, float h,
                    std::string const& user, std::string const& elo,
                    std::string const& result, std::string const& change,
                    std::string const& date,
                    ccColor3B userC, ccColor3B eloC, ccColor3B resultC,
                    ccColor3B changeC, ccColor3B dateC) {
        float y = h / 2.f;
        addCell(row, user,   w * 0.04f, y, 0.f,  userC,   w * 0.34f);
        addCell(row, elo,    w * 0.46f, y, 0.5f, eloC,    w * 0.12f);
        addCell(row, result, w * 0.60f, y, 0.5f, resultC, w * 0.13f);
        addCell(row, change, w * 0.76f, y, 0.5f, changeC, w * 0.13f);
        addCell(row, date,   w * 0.92f, y, 0.5f, dateC,   w * 0.14f);
    }

    ccColor3B resultColor(std::string const& result) {
        if (result == "Win") return kGreen;
        if (result == "Loss") return kRed;
        return kLavender;
    }

    std::vector<GameRecord> sampleGames() {
        auto now = static_cast<int64_t>(std::time(nullptr));
        constexpr int64_t day = 86400;
        // oldest first, like the real history
        return {
            {"Fischer", 2785, "Loss", -14, now - 5 * day},
            {"Tal",     2705, "Win",   11, now - 4 * day},
            {"Hikaru",  2790, "Win",    9, now - 2 * day},
            {"Magnus",  2830, "Loss", -12, now - 1 * day},
        };
    }

    // Slides a node from wherever it is now to `to`, after a short delay
    void slideIn(CCNode* node, CCPoint const& to, float delay) {
        node->runAction(CCSequence::create(
            CCDelayTime::create(delay),
            CCEaseExponentialOut::create(CCMoveTo::create(0.7f, to)),
            nullptr
        ));
    }
}

// One line in the recent games list. Lights up while hovered.
class GameRow : public CCNode {
public:
    static GameRow* create(GameRecord const& g, float w, float h, bool striped) {
        auto ret = new GameRow();
        if (ret->init(g, w, h, striped)) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }

    void setHovered(bool hovered) {
        if (m_hovered == hovered) return;
        m_hovered = hovered;

        ui::fadeTo(m_highlight, 0.15f, hovered ? 50 : 0);
        ui::fadeTo(m_accent, 0.15f, hovered ? 255 : 0);

        m_text->stopActionByTag(kMoveTag);
        auto move = CCEaseSineOut::create(CCMoveTo::create(0.15f, {hovered ? 4.f : 0.f, 0.f}));
        move->setTag(kMoveTag);
        m_text->runAction(move);
    }

    bool containsWorldPoint(CCPoint const& point) {
        auto local = this->convertToNodeSpace(point);
        auto size = this->getContentSize();
        return local.x >= 0.f && local.y >= 0.f && local.x <= size.width && local.y <= size.height;
    }

protected:
    static constexpr int kMoveTag = 0x40E;

    bool init(GameRecord const& g, float w, float h, bool striped) {
        if (!CCNode::init()) return false;
        this->setContentSize({w, h});

        if (striped) {
            this->addChild(CCLayerColor::create({255, 255, 255, 8}, w, h));
        }

        m_highlight = CCLayerColor::create({kAccent.r, kAccent.g, kAccent.b, 0}, w, h);
        this->addChild(m_highlight);

        m_accent = CCLayerColor::create({kLavender.r, kLavender.g, kLavender.b, 0}, 3.f, h);
        this->addChild(m_accent);

        m_text = CCNode::create();
        m_text->setContentSize({w, h});
        this->addChild(m_text);

        ccColor3B changeC = g.eloChange > 0 ? kGreen : (g.eloChange < 0 ? kRed : kLavender);
        std::string change = g.eloChange > 0
            ? "+" + std::to_string(g.eloChange)
            : std::to_string(g.eloChange);

        addColumns(m_text, w, h, g.username, std::to_string(g.elo), g.result, change,
                   formatDate(g.date), kWhite, kMuted, resultColor(g.result), changeC, kDim);
        return true;
    }

    CCLayerColor* m_highlight = nullptr;
    CCLayerColor* m_accent = nullptr;
    CCNode* m_text = nullptr;
    bool m_hovered = false;
};

ChessMenu* ChessMenu::create() {
    auto ret = new ChessMenu();
    if (ret && ret->init()) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

CCScene* ChessMenu::scene() {
    auto scene = CCScene::create();
    scene->addChild(ChessMenu::create());
    return scene;
}

bool ChessMenu::init() {
    if (!CCLayer::init()) return false;
    this->setKeypadEnabled(true);

    auto win = CCDirector::sharedDirector()->getWinSize();
    auto user = getUsername();

    auto games = GameHistory::load();
    if (games.empty() && SHOW_SAMPLE_GAMES) games = sampleGames();

    // ================= background =================
    auto bg = CCLayerGradient::create({48, 16, 96, 255}, {12, 4, 30, 255});
    bg->setContentSize(win);
    this->addChild(bg, -10);

    // Faint checkerboard that drifts diagonally forever. It moves exactly two
    // tiles and snaps back, which looks identical, so the loop is seamless.
    constexpr float tile = 40.f;
    auto checker = CCNode::create();
    int cols = static_cast<int>(std::ceil(win.width / tile)) + 3;
    int rows = static_cast<int>(std::ceil(win.height / tile)) + 3;
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            if ((r + c) % 2 != 0) continue;
            auto sq = CCLayerColor::create({255, 255, 255, 7}, tile, tile);
            sq->setPosition({(c - 2) * tile, (r - 2) * tile});
            checker->addChild(sq);
        }
    }
    checker->runAction(CCRepeatForever::create(CCSequence::create(
        CCMoveBy::create(12.f, {tile * 2.f, tile * 2.f}),
        CCPlace::create({0.f, 0.f}),
        nullptr
    )));
    this->addChild(checker, -9);

    // Soft glows from the left and from the bottom
    auto leftGlow = CCLayerGradient::create({140, 60, 255, 70}, {140, 60, 255, 0}, {1.f, 0.f});
    leftGlow->setContentSize({win.width * 0.6f, win.height});
    this->addChild(leftGlow, -8);

    auto bottomGlow = CCLayerGradient::create({120, 50, 230, 80}, {120, 50, 230, 0}, {0.f, 1.f});
    bottomGlow->setContentSize({win.width, 110.f});
    this->addChild(bottomGlow, -8);

    // Little glowing squares floating up
    for (int i = 0; i < 18; ++i) {
        float size = randf(2.f, 5.f);
        float x = randf(0.f, win.width);
        float dur = randf(7.f, 13.f);
        auto peak = static_cast<GLubyte>(randf(60.f, 150.f));

        auto spark = CCLayerColor::create({210, 180, 255, 0}, size, size);
        spark->setPosition({x, -10.f});

        auto rise = CCSpawn::create(
            CCMoveBy::create(dur, {randf(-30.f, 30.f), win.height + 20.f}),
            CCSequence::create(
                CCFadeTo::create(dur * 0.25f, peak),
                CCDelayTime::create(dur * 0.45f),
                CCFadeTo::create(dur * 0.3f, 0),
                nullptr
            ),
            nullptr
        );
        spark->runAction(CCRepeatForever::create(CCSequence::create(
            CCDelayTime::create(randf(0.f, 5.f)),
            CCPlace::create({x, -10.f}),
            rise,
            nullptr
        )));
        this->addChild(spark, -7);
    }

    // ================= MOTD bar =================
    constexpr float barH = 34.f;
    auto topRoot = CCNode::create();
    this->addChild(topRoot, 10);

    auto bar = CCLayerColor::create({14, 5, 30, 210}, win.width, barH);
    bar->setPosition({0.f, win.height - barH});
    topRoot->addChild(bar);

    auto barGlow = CCLayerGradient::create({170, 110, 255, 70}, {170, 110, 255, 0});
    barGlow->setContentSize({win.width, 10.f});
    barGlow->setPosition({0.f, win.height - barH - 10.f});
    topRoot->addChild(barGlow);

    auto barLine = CCLayerColor::create({180, 130, 255, 220}, win.width, 1.f);
    barLine->setPosition({0.f, win.height - barH});
    topRoot->addChild(barLine);

    auto motd = CCLabelBMFont::create(pickMotd(user).c_str(), "bigFont.fnt");
    motd->limitLabelWidth(win.width - 100.f, 0.5f, 0.2f);
    motd->setPosition({win.width / 2.f, win.height - barH / 2.f});
    topRoot->addChild(motd);

    topRoot->setPosition({0.f, barH + 12.f});
    slideIn(topRoot, {0.f, 0.f}, 0.1f);

    // ================= layout numbers =================
    float panelW = std::min(330.f, win.width * 0.58f);
    float panelX = win.width - panelW - 15.f;
    float panelTop = win.height - barH - 40.f;
    float panelBottom = 15.f;
    float panelH = panelTop - panelBottom;
    float leftCx = panelX / 2.f;

    // ================= back button =================
    auto menu = CCMenu::create();
    menu->setPosition({0.f, 0.f});
    this->addChild(menu, 6);

    constexpr float backS = 36.f;
    auto backContent = CCNode::create();
    backContent->setContentSize({backS, backS});

    auto backGlow = ui::roundRect({backS + 10.f, backS + 10.f}, kAccent, 0, 12.f);
    backGlow->setPosition({backS / 2.f, backS / 2.f});
    backContent->addChild(backGlow);

    auto backEdge = ui::roundRect({backS, backS}, kPanelEdge, 220, 10.f);
    backEdge->setPosition({backS / 2.f, backS / 2.f});
    backContent->addChild(backEdge);

    auto backFill = ui::roundRect({backS - 2.f, backS - 2.f}, kPanel, 255, 9.f);
    backFill->setPosition({backS / 2.f, backS / 2.f});
    backContent->addChild(backFill);

    if (auto arrow = CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png")) {
        arrow->setScale(22.f / arrow->getContentHeight());
        arrow->setPosition({backS / 2.f, backS / 2.f});
        backContent->addChild(arrow);
    }

    auto backBtn = HoverButton::create(backContent, this, menu_selector(ChessMenu::onBack));
    backBtn->setHoverScale(1.12f);
    backBtn->setOnStateChange([backGlow, backEdge](HoverButton*, bool on) {
        ui::fadeTo(backGlow, 0.18f, on ? 150 : 0);
        ui::tintTo(backEdge, 0.18f, on ? kLavender : kPanelEdge);
    });
    backBtn->setPosition({28.f, win.height - barH - 26.f});
    menu->addChild(backBtn);
    m_buttons.push_back(backBtn);

    // ================= left column =================
    auto leftRoot = CCNode::create();
    this->addChild(leftRoot, 4);

    float colTop = (panelBottom + (win.height - barH)) / 2.f + 103.f;

    // Mini chessboard logo, gently floating and rocking
    constexpr float sq = 8.f;
    constexpr float boardPx = sq * 8.f;
    constexpr float frame = boardPx + 8.f;

    auto boardRoot = CCNode::create();
    boardRoot->setContentSize({frame, frame});
    boardRoot->setAnchorPoint({0.5f, 0.5f});
    boardRoot->setPosition({leftCx, colTop - frame / 2.f});
    leftRoot->addChild(boardRoot);

    auto boardGlow = ui::roundRect({frame + 22.f, frame + 22.f}, kAccent, 60, 18.f);
    boardGlow->setPosition({frame / 2.f, frame / 2.f});
    boardRoot->addChild(boardGlow);
    ui::pulse(boardGlow, 40, 110, 2.4f);

    auto boardFrame = ui::roundRect({frame, frame}, {58, 28, 104}, 255, 8.f);
    boardFrame->setPosition({frame / 2.f, frame / 2.f});
    boardRoot->addChild(boardFrame);

    auto lightSquares = CCLayerColor::create(
        {kBoardLight.r, kBoardLight.g, kBoardLight.b, 255}, boardPx, boardPx
    );
    lightSquares->setPosition({4.f, 4.f});
    boardRoot->addChild(lightSquares);

    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 8; ++c) {
            if ((r + c) % 2 != 0) continue; // a1 is a dark square
            auto dark = CCLayerColor::create({kBoardDark.r, kBoardDark.g, kBoardDark.b, 255}, sq, sq);
            dark->setPosition({4.f + c * sq, 4.f + r * sq});
            boardRoot->addChild(dark);
        }
    }

    boardRoot->runAction(CCRepeatForever::create(CCSequence::create(
        CCEaseSineInOut::create(CCMoveBy::create(1.8f, {0.f, 4.f})),
        CCEaseSineInOut::create(CCMoveBy::create(1.8f, {0.f, -4.f})),
        nullptr
    )));
    boardRoot->runAction(CCRepeatForever::create(CCSequence::create(
        CCEaseSineInOut::create(CCRotateTo::create(2.6f, -4.f)),
        CCEaseSineInOut::create(CCRotateTo::create(2.6f, 4.f)),
        nullptr
    )));

    // Title: "GD" in white, "Chess" in lavender
    float titleY = colTop - frame - 24.f;

    auto gdLabel = CCLabelBMFont::create("GD", "bigFont.fnt");
    auto chessLabel = CCLabelBMFont::create("Chess", "bigFont.fnt");
    chessLabel->setColor(kLavender);

    float gdW = gdLabel->getContentSize().width;
    float titleW = gdW + chessLabel->getContentSize().width;
    float titleH = std::max(gdLabel->getContentSize().height, chessLabel->getContentSize().height);

    auto titleRoot = CCNode::create();
    titleRoot->setContentSize({titleW, titleH});
    titleRoot->setAnchorPoint({0.5f, 0.5f});

    gdLabel->setAnchorPoint({0.f, 0.5f});
    gdLabel->setPosition({0.f, titleH / 2.f});
    titleRoot->addChild(gdLabel);

    chessLabel->setAnchorPoint({0.f, 0.5f});
    chessLabel->setPosition({gdW, titleH / 2.f});
    titleRoot->addChild(chessLabel);

    titleRoot->setScale(std::min(0.95f, (panelX - 30.f) / titleW));
    titleRoot->setPosition({leftCx, titleY});
    leftRoot->addChild(titleRoot);

    auto subtitle = CCLabelBMFont::create(("Playing as " + user).c_str(), "chatFont.fnt");
    subtitle->setColor(kMuted);
    subtitle->limitLabelWidth(panelX - 30.f, 0.7f, 0.2f);
    subtitle->setPosition({leftCx, titleY - 22.f});
    leftRoot->addChild(subtitle);

    // Play button
    auto leftMenu = CCMenu::create();
    leftMenu->setPosition({0.f, 0.f});
    leftRoot->addChild(leftMenu);

    float btnW = std::min(160.f, panelX - 30.f);
    constexpr float btnH = 44.f;
    float playY = titleY - 62.f;

    auto playContent = CCNode::create();
    playContent->setContentSize({btnW, btnH});

    auto playShadow = ui::roundRect({btnW, btnH}, {0, 0, 0}, 110, 12.f);
    playShadow->setPosition({btnW / 2.f, btnH / 2.f - 3.f});
    playContent->addChild(playShadow);

    auto playGlow = ui::roundRect({btnW + 18.f, btnH + 18.f}, kAccent, 60, 18.f);
    playGlow->setPosition({btnW / 2.f, btnH / 2.f});
    playContent->addChild(playGlow);
    ui::pulse(playGlow, 40, 120, 2.f);

    auto playEdge = ui::roundRect({btnW, btnH}, {214, 180, 255}, 255, 12.f);
    playEdge->setPosition({btnW / 2.f, btnH / 2.f});
    playContent->addChild(playEdge);

    auto playFill = ui::roundRect({btnW - 3.f, btnH - 3.f}, kAccent, 255, 11.f);
    playFill->setPosition({btnW / 2.f, btnH / 2.f});
    playContent->addChild(playFill);

    auto playSheen = ui::roundRect({btnW - 12.f, btnH * 0.38f}, kWhite, 30, 7.f);
    playSheen->setPosition({btnW / 2.f, btnH * 0.72f});
    playContent->addChild(playSheen);

    auto playLabel = CCLabelBMFont::create("Play", "bigFont.fnt");
    playLabel->limitLabelWidth(btnW - 20.f, 0.75f, 0.3f);
    playLabel->setPosition({btnW / 2.f, btnH / 2.f + 1.f});
    playContent->addChild(playLabel);

    auto playBtn = HoverButton::create(playContent, this, menu_selector(ChessMenu::onPlay));
    playBtn->setOnStateChange([playGlow, playFill, playSheen](HoverButton*, bool on) {
        if (on) {
            ui::fadeTo(playGlow, 0.2f, 200);
            ui::fadeTo(playSheen, 0.2f, 60);
        } else {
            ui::pulse(playGlow, 40, 120, 2.f);
            ui::fadeTo(playSheen, 0.2f, 30);
        }
        ui::tintTo(playFill, 0.2f, on ? kAccentHi : kAccent);
    });
    playBtn->setPosition({leftCx, playY});
    leftMenu->addChild(playBtn);
    m_buttons.push_back(playBtn);

    // Win / loss / draw chips
    int wins = 0, losses = 0, draws = 0;
    for (auto const& g : games) {
        if (g.result == "Win") ++wins;
        else if (g.result == "Loss") ++losses;
        else if (g.result == "Draw") ++draws;
    }

    struct Chip { std::string text; ccColor3B color; };
    Chip chips[] = {
        {"W " + std::to_string(wins),   kGreen},
        {"L " + std::to_string(losses), kRed},
        {"D " + std::to_string(draws),  kLavender},
    };

    constexpr float chipW = 44.f;
    constexpr float chipH = 18.f;
    constexpr float chipGap = 6.f;
    float chipY = playY - btnH / 2.f - 20.f;
    float chipX = leftCx - (chipW * 3.f + chipGap * 2.f) / 2.f + chipW / 2.f;

    for (auto const& chip : chips) {
        auto edge = ui::roundRect({chipW + 2.f, chipH + 2.f}, chip.color, 90, 7.f);
        edge->setPosition({chipX, chipY});
        leftRoot->addChild(edge);

        auto body = ui::roundRect({chipW, chipH}, kPanel, 235, 6.f);
        body->setPosition({chipX, chipY});
        leftRoot->addChild(body);

        auto label = CCLabelBMFont::create(chip.text.c_str(), "chatFont.fnt");
        label->setColor(chip.color);
        label->limitLabelWidth(chipW - 8.f, 0.65f, 0.2f);
        label->setPosition({chipX, chipY});
        leftRoot->addChild(label);

        chipX += chipW + chipGap;
    }

    leftRoot->setPosition({-50.f, 0.f});
    slideIn(leftRoot, {0.f, 0.f}, 0.15f);

    // ================= recent games panel =================
    auto panelRoot = CCNode::create();
    this->addChild(panelRoot, 3);

    auto headingBar = CCLayerColor::create({kAccentHi.r, kAccentHi.g, kAccentHi.b, 255}, 3.f, 14.f);
    headingBar->setPosition({panelX, panelTop + 11.f});
    panelRoot->addChild(headingBar);

    auto heading = CCLabelBMFont::create("Recent games", "bigFont.fnt");
    heading->setAnchorPoint({0.f, 0.5f});
    heading->setScale(0.45f);
    heading->setPosition({panelX + 9.f, panelTop + 18.f});
    panelRoot->addChild(heading);

    std::string countText = games.size() == 1
        ? "1 game"
        : std::to_string(games.size()) + " games";
    auto count = CCLabelBMFont::create(countText.c_str(), "chatFont.fnt");
    count->setAnchorPoint({1.f, 0.5f});
    count->setColor(kMuted);
    count->setScale(0.6f);
    count->setPosition({panelX + panelW, panelTop + 17.f});
    panelRoot->addChild(count);

    CCPoint panelCenter{panelX + panelW / 2.f, panelBottom + panelH / 2.f};

    auto panelEdge = ui::roundRect({panelW + 2.f, panelH + 2.f}, kPanelEdge, 170, 10.f);
    panelEdge->setPosition(panelCenter);
    panelRoot->addChild(panelEdge);

    auto panelBody = ui::roundRect({panelW, panelH}, kPanel, 235, 9.f);
    panelBody->setPosition(panelCenter);
    panelRoot->addChild(panelBody);

    constexpr float inset = 4.f;
    constexpr float headerH = 22.f;
    float innerX = panelX + inset;
    float innerW = panelW - inset * 2.f;

    auto header = CCNode::create();
    header->setContentSize({innerW, headerH});
    header->setPosition({innerX, panelTop - inset - headerH});
    header->addChild(CCLayerColor::create({255, 255, 255, 10}, innerW, headerH));
    addColumns(header, innerW, headerH, "User", "Elo", "Result", "+/-", "Date",
               kMuted, kMuted, kMuted, kMuted, kMuted);
    panelRoot->addChild(header);

    auto headerLine = CCLayerColor::create({kAccent.r, kAccent.g, kAccent.b, 140}, innerW, 1.f);
    headerLine->setPosition({innerX, panelTop - inset - headerH - 1.f});
    panelRoot->addChild(headerLine);

    float listH = panelH - inset * 2.f - headerH - 1.f;
    constexpr float rowH = 24.f;

    panelRoot->setPosition({60.f, 0.f});
    slideIn(panelRoot, {0.f, 0.f}, 0.2f);

#ifdef GEODE_IS_DESKTOP
    // Mouse hover only exists on desktop. On touch screens the buttons
    // light up while held instead (see HoverButton::selected).
    this->scheduleUpdate();
#endif

    if (games.empty()) {
        auto empty = CCLabelBMFont::create("No games played yet", "chatFont.fnt");
        empty->setColor(kMuted);
        empty->setScale(0.7f);
        empty->setPosition({innerX + innerW / 2.f, panelBottom + inset + listH / 2.f});
        panelRoot->addChild(empty);
        return true;
    }

    // ---- scrolling list (newest first) ----
    m_scroll = ScrollLayer::create({innerW, listH});
    m_scroll->setPosition({innerX, panelBottom + inset});
    panelRoot->addChild(m_scroll);

    int i = 0;
    for (auto it = games.rbegin(); it != games.rend(); ++it, ++i) {
        auto row = GameRow::create(*it, innerW, rowH, i % 2 == 1);
        m_scroll->m_contentLayer->addChild(row);
        m_rows.push_back(row);
    }
    m_scroll->m_contentLayer->setLayout(
        ColumnLayout::create()
            ->setAxisReverse(true)
            ->setAxisAlignment(AxisAlignment::End)
            ->setAutoGrowAxis(listH)
            ->setGap(0.f)
    );
    m_scroll->m_contentLayer->updateLayout();
    m_scroll->moveToTop();

    return true;
}

bool ChessMenu::isCovered() {
    // While a transition is playing, the running scene is the transition,
    // not our scene, so this also blocks hover during fades.
    auto scene = CCDirector::sharedDirector()->getRunningScene();
    if (!scene || scene != this->getParent()) return true;

    for (auto child : scene->getChildrenExt()) {
        if (child != this && child->isVisible() && typeinfo_cast<FLAlertLayer*>(child)) {
            return true;
        }
    }
    return false;
}

void ChessMenu::update(float) {
#ifdef GEODE_IS_DESKTOP
    bool covered = this->isCovered();
    auto mouse = geode::cocos::getMousePos();

    for (auto btn : m_buttons) {
        btn->setHovered(!covered && btn->isEnabled() && btn->containsWorldPoint(mouse));
    }

    // Rows scrolled out of view are clipped, so only count the visible area
    bool inList = false;
    if (!covered && m_scroll) {
        auto local = m_scroll->convertToNodeSpace(mouse);
        auto size = m_scroll->getContentSize();
        inList = local.x >= 0.f && local.y >= 0.f && local.x <= size.width && local.y <= size.height;
    }
    for (auto row : m_rows) {
        row->setHovered(inList && row->containsWorldPoint(mouse));
    }
#endif
}

void ChessMenu::onEnterTransitionDidFinish() {
    CCLayer::onEnterTransitionDidFinish();
    m_leaving = false;
}

void ChessMenu::onPlay(CCObject*) {
    if (m_leaving) return;

    m_leaving = true;

    CCDirector::sharedDirector()->pushScene(
        CCTransitionFade::create(0.5f, PlayMenu::scene())
    );
}

void ChessMenu::onBack(CCObject*) {
    // Spamming back (or Esc) would otherwise pop more than one scene
    if (m_leaving) return;
    m_leaving = true;
    CCDirector::sharedDirector()->popSceneWithTransition(0.5f, PopTransition::kPopTransitionFade);
}

void ChessMenu::keyBackClicked() {
    this->onBack(nullptr);
}
