#include "../includes.hpp"
#include "record_layer.hpp"

#include <Geode/ui/OverlayManager.hpp>

// A draggable, semi-transparent button that opens the xdBot menu.
// Lives on Geode's OverlayManager so it stays on screen across scenes.
//  - Drag (moving past a small threshold) repositions it; the position is saved.
//  - Tap (no drag) toggles the xdBot menu.

namespace {
    constexpr float DRAG_THRESHOLD = 8.f;
    constexpr int TOUCH_PRIORITY = -10000;
}

class FloatingMenuButton : public CCNode, public CCTargetedTouchDelegate {
    CCNode* m_sprite = nullptr;
    bool m_touching = false;
    bool m_dragging = false;
    CCPoint m_touchStart;
    CCPoint m_nodeStart;

public:
    static FloatingMenuButton* create() {
        auto ret = new FloatingMenuButton();
        if (ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }

    bool init() override {
        if (!CCNode::init()) return false;

        auto label = CCLabelBMFont::create("xd", "bigFont.fnt");
        m_sprite = CircleButtonSprite::create(label, CircleBaseColor::Green, CircleBaseSize::Small);
        this->addChild(m_sprite);

        this->setContentSize(m_sprite->getScaledContentSize());
        this->setAnchorPoint({ 0.5f, 0.5f });
        m_sprite->setPosition(this->getContentSize() / 2);

        this->setID("floating-menu-button"_spr);
        this->setZOrder(1000);

        this->applySettings();
        this->loadPosition();
        this->scheduleUpdate();

        return true;
    }

    void onEnter() override {
        CCNode::onEnter();
        CCTouchDispatcher::get()->addTargetedDelegate(this, TOUCH_PRIORITY, true);
    }

    void onExit() override {
        CCTouchDispatcher::get()->removeDelegate(this);
        CCNode::onExit();
    }

    void applySettings() {
        auto mod = Mod::get();
        float scale = static_cast<float>(mod->getSettingValue<double>("floating_button_scale"));
        this->setScale(scale);
        this->updateOpacity();
    }

    void updateOpacity() {
        int idle = static_cast<int>(Mod::get()->getSettingValue<int64_t>("floating_button_opacity"));
        GLubyte opacity = static_cast<GLubyte>(std::clamp(m_touching ? 255 : idle, 0, 255));
        if (auto rgba = typeinfo_cast<CCRGBAProtocol*>(m_sprite)) {
            rgba->setCascadeOpacityEnabled(true);
            rgba->setOpacity(opacity);
        }
    }

    bool shouldShow() const {
        auto mod = Mod::get();
        auto& g = Global::get();

        if (!mod->getSettingValue<bool>("floating_button")) return false;
        if (mod->getSettingValue<bool>("floating_button_only_in_level") && !PlayLayer::get()) return false;
        if (g.layer) return false; // menu already open
        if (g.renderer.recording || g.renderer.recordingAudio) return false;

        return true;
    }

    void update(float) override {
        bool show = this->shouldShow();
        if (this->isVisible() != show) {
            this->setVisible(show);
            if (!show) {
                m_touching = false;
                m_dragging = false;
                this->updateOpacity();
            }
        }
    }

    CCPoint clampToScreen(CCPoint pos) {
        auto winSize = CCDirector::get()->getWinSize();
        CCSize half = this->getScaledContentSize() / 2;
        pos.x = std::clamp(pos.x, half.width, std::max(half.width, winSize.width - half.width));
        pos.y = std::clamp(pos.y, half.height, std::max(half.height, winSize.height - half.height));
        return pos;
    }

    void loadPosition() {
        auto mod = Mod::get();
        auto winSize = CCDirector::get()->getWinSize();

        CCPoint pos = { 30.f, winSize.height * 0.7f };
        if (mod->hasSavedValue("floating_button_x") && mod->hasSavedValue("floating_button_y")) {
            pos = ccp(
                mod->getSavedValue<float>("floating_button_x"),
                mod->getSavedValue<float>("floating_button_y")
            );
        }

        this->setPosition(this->clampToScreen(pos));
    }

    void savePosition() {
        auto mod = Mod::get();
        mod->setSavedValue("floating_button_x", this->getPositionX());
        mod->setSavedValue("floating_button_y", this->getPositionY());
    }

    bool isTouchInside(CCTouch* touch) {
        CCPoint local = this->convertToNodeSpace(touch->getLocation());
        CCRect rect = { CCPointZero, this->getContentSize() };
        return rect.containsPoint(local);
    }

    bool ccTouchBegan(CCTouch* touch, CCEvent*) override {
        if (!this->isVisible() || !this->getParent()) return false;
        if (!this->isTouchInside(touch)) return false;

        m_touching = true;
        m_dragging = false;
        m_touchStart = touch->getLocation();
        m_nodeStart = this->getPosition();

        this->updateOpacity();
        m_sprite->stopAllActions();
        m_sprite->runAction(CCEaseBackOut::create(CCScaleTo::create(0.15f, 1.1f)));

        return true; // swallow
    }

    void ccTouchMoved(CCTouch* touch, CCEvent*) override {
        if (!m_touching) return;

        CCPoint delta = touch->getLocation() - m_touchStart;
        if (!m_dragging && ccpLength(delta) > DRAG_THRESHOLD)
            m_dragging = true;

        if (m_dragging)
            this->setPosition(this->clampToScreen(m_nodeStart + delta));
    }

    void ccTouchEnded(CCTouch* touch, CCEvent*) override {
        if (!m_touching) return;

        bool wasDragging = m_dragging;
        this->endTouch();

        if (wasDragging) {
            this->savePosition();
            return;
        }

        this->onTap();
    }

    void ccTouchCancelled(CCTouch*, CCEvent*) override {
        if (!m_touching) return;
        bool wasDragging = m_dragging;
        this->endTouch();
        if (wasDragging) this->savePosition();
    }

    void endTouch() {
        m_touching = false;
        m_dragging = false;
        this->updateOpacity();
        m_sprite->stopAllActions();
        m_sprite->runAction(CCEaseBackOut::create(CCScaleTo::create(0.15f, 1.f)));
    }

    void onTap() {
        auto& g = Global::get();

        if (g.layer) {
            static_cast<RecordLayer*>(g.layer)->onClose(nullptr);
            return;
        }

        // Don't leave the player running behind the menu
        if (PlayLayer* pl = PlayLayer::get()) {
            if (!pl->m_isPaused && !pl->m_levelEndAnimationStarted && !pl->m_hasCompletedLevel)
                pl->pauseGame(false);
        }

        RecordLayer::openMenu();
    }
};

static FloatingMenuButton* s_floatingButton = nullptr;

static void ensureFloatingButton() {
    if (s_floatingButton && s_floatingButton->getParent()) return;

    auto overlay = OverlayManager::get();
    if (!overlay) return;

    s_floatingButton = FloatingMenuButton::create();
    if (s_floatingButton) overlay->addChild(s_floatingButton);
}

$on_game(Loaded) {
    ensureFloatingButton();
}

$execute {
    auto refresh = [] {
        if (s_floatingButton) s_floatingButton->applySettings();
    };

    listenForSettingChanges<int64_t>("floating_button_opacity", [refresh](int64_t) { refresh(); });
    listenForSettingChanges<double>("floating_button_scale", [refresh](double) {
        refresh();
        if (s_floatingButton) s_floatingButton->loadPosition();
    });
}
