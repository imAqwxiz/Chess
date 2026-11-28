#pragma once
#include <Geode/Geode.hpp>
#include <vector>

using namespace geode::prelude;

class HoverButton;
class GameRow;

class ChessMenu : public CCLayer {
protected:
    bool init() override;
    void update(float dt) override;
    void keyBackClicked() override;
    void onBack(CCObject*);
    void onPlay(CCObject*);

    bool isCovered();

    // Owned by the node tree, these are just for hover checks
    std::vector<HoverButton*> m_buttons;
    std::vector<GameRow*> m_rows;
    ScrollLayer* m_scroll = nullptr;
    bool m_leaving = false;

public:
    void onEnterTransitionDidFinish() override;
    static ChessMenu* create();
    static CCScene* scene();
};
