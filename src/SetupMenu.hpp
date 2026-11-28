#pragma once
#include <Geode/Geode.hpp>
#include <vector>

using namespace geode::prelude;

class HoverButton;

class SetupMenu : public CCLayer {
protected:
    bool init() override;
    void update(float dt) override;
    void keyBackClicked() override;

    void onBack(CCObject*);
    void onRotateToggle(CCObject*);
    void onNormal(CCObject*);
    void onChess960(CCObject*);
    void onSwap(CCObject*);

    void refreshPlayers();

    std::vector<HoverButton*> m_buttons;

    CCLabelBMFont* m_rotateValue = nullptr;
    CCLabelBMFont* m_typeValue = nullptr;
    CCLabelBMFont* m_whiteName = nullptr;
    CCLabelBMFont* m_blackName = nullptr;

    bool m_boardRotates = false;
    bool m_chess960 = false;
    bool m_swapped = false;
    bool m_leaving = false;

public:
    static SetupMenu* create();
    static CCScene* scene();
};
