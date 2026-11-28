
#pragma once
#include <Geode/Geode.hpp>
#include <vector>

using namespace geode::prelude;

class HoverButton;

class PlayMenu : public CCLayer {
protected:
    bool init() override;
    void update(float dt) override;
    void keyBackClicked() override;

    void onBack(CCObject*);
    void onPlayOverTheBoard(CCObject*);
    void onEnterTransitionDidFinish() override;

    std::vector<HoverButton*> m_buttons;
    bool m_leaving = false;

public:
    static PlayMenu* create();
    static CCScene* scene();
};

