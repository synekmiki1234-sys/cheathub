#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/CCScheduler.hpp>

using namespace geode::prelude;

// ---------- Ustawienia ----------
namespace Cfg {
    inline bool noclip = false, speedOn = false, safeMode = true;
    inline bool showFps = false, fpsCap = false;
    inline float speed = 1.f, fps = 60.f, defInterval = 1.0 / 60.0;
    inline CCLabelBMFont* label = nullptr;

    inline void load() {
        auto m = Mod::get();
        noclip   = m->getSavedValue<bool>("noclip", false);
        speedOn  = m->getSavedValue<bool>("speedOn", false);
        safeMode = m->getSavedValue<bool>("safeMode", true);
        showFps  = m->getSavedValue<bool>("showFps", false);
        fpsCap   = m->getSavedValue<bool>("fpsCap", false);
        speed    = m->getSavedValue<float>("speed", 1.f);
        fps      = m->getSavedValue<float>("fps", 60.f);
    }
    inline void applyFps() {
        CCDirector::get()->setAnimationInterval(fpsCap ? 1.0 / fps : defInterval);
        if (label) label->setVisible(showFps);
    }
    inline void set(std::string const& k, bool v) {
        Mod::get()->setSavedValue<bool>(k, v);
        load(); applyFps();
    }
    inline void setF(std::string const& k, float v) {
        Mod::get()->setSavedValue<float>(k, v);
        load(); applyFps();
    }
    inline bool cheating() { return noclip || (speedOn && speed != 1.f); }
}

$on_mod(Loaded) { Cfg::load(); }

// ---------- Popup (UI) ----------
class HubPopup : public Popup<> {
protected:
    CCNode* m_pages[3] = {nullptr, nullptr, nullptr};
    ButtonSprite* m_tabs[3] = {nullptr, nullptr, nullptr};
    CCLabelBMFont* m_speedLbl = nullptr;
    CCLabelBMFont* m_fpsLbl = nullptr;

    void addRow(CCNode* page, char const* key, bool value, char const* title, char const* desc, float y) {
        auto menu = CCMenu::create();
        menu->setPosition(0, 0);
        page->addChild(menu);
        auto t = CCMenuItemToggler::createWithStandardSprites(this, menu_selector(HubPopup::onToggle), 0.7f);
        t->setPosition(45, y);
        t->toggle(value);
        t->setUserObject("key", CCString::create(key));
        menu->addChild(t);
        auto l = CCLabelBMFont::create(title, "bigFont.fnt");
        l->setScale(0.5f); l->setAnchorPoint({0, 0.5f}); l->setPosition(75, y + 8);
        page->addChild(l);
        auto d = CCLabelBMFont::create(desc, "chatFont.fnt");
        d->setScale(0.6f); d->setAnchorPoint({0, 0.5f}); d->setPosition(75, y - 10);
        d->setColor({170, 190, 220});
        page->addChild(d);
    }

    CCNode* makePanel() {
        auto page = CCNode::create();
        page->setContentSize({360, 260});
        auto bg = CCScale9Sprite::create("square02b_001.png", {0, 0, 80, 80});
        bg->setContentSize({320, 150});
        bg->setColor({20, 30, 60});
        bg->setOpacity(150);
        bg->setPosition(180, 110);
        page->addChild(bg, -1);
        m_mainLayer->addChild(page);
        return page;
    }

    bool setup() override {
        this->setTitle("Cheat Hub");
        auto size = m_mainLayer->getContentSize();

        // --- Zakładka 0: Cheaty ---
        m_pages[0] = makePanel();
        addRow(m_pages[0], "noclip", Cfg::noclip, "Noclip", "Przechodzisz przez przeszkody", 150);
        addRow(m_pages[0], "safeMode", Cfg::safeMode, "Safe Mode", "Nie zapisuje ukonczenia przy cheatach", 110);

        // --- Zakładka 1: Prędkość ---
        m_pages[1] = makePanel();
        addRow(m_pages[1], "speedOn", Cfg::speedOn, "Speedhack", "Zmienia predkosc gry", 150);
        m_speedLbl = CCLabelBMFont::create("", "goldFont.fnt");
        m_speedLbl->setScale(0.6f); m_speedLbl->setPosition(180, 105);
        m_pages[1]->addChild(m_speedLbl);
        auto s1 = Slider::create(this, menu_selector(HubPopup::onSpeed), 0.8f);
        s1->setPosition(180, 80);
        s1->setValue((Cfg::speed - 0.1f) / 1.9f);
        m_pages[1]->addChild(s1);
        updSpeed();

        // --- Zakładka 2: Wydajność ---
        m_pages[2] = makePanel();
        addRow(m_pages[2], "showFps", Cfg::showFps, "Licznik FPS", "Pokazuje FPS w rogu ekranu", 150);
        addRow(m_pages[2], "fpsCap", Cfg::fpsCap, "Limit FPS", "Wlasny limit klatek na sekunde", 110);
        m_fpsLbl = CCLabelBMFont::create("", "goldFont.fnt");
        m_fpsLbl->setScale(0.6f); m_fpsLbl->setPosition(180, 75);
        m_pages[2]->addChild(m_fpsLbl);
        auto s2 = Slider::create(this, menu_selector(HubPopup::onFps), 0.8f);
        s2->setPosition(180, 52);
        s2->setValue((Cfg::fps - 30.f) / 330.f);
        m_pages[2]->addChild(s2);
        updFps();

        // --- Zakładki (przyciski) ---
        auto tabMenu = CCMenu::create();
        tabMenu->setPosition(0, 0);
        m_mainLayer->addChild(tabMenu, 5);
        char const* names[3] = {"Cheaty", "Predkosc", "Wydajnosc"};
        for (int i = 0; i < 3; i++) {
            m_tabs[i] = ButtonSprite::create(names[i], 90, true, "bigFont.fnt", "GJ_button_01.png", 28.f, 0.6f);
            auto b = CCMenuItemSpriteExtra::create(m_tabs[i], this, menu_selector(HubPopup::onTab));
            b->setTag(i);
            b->setPosition(size.width / 2 + (i - 1) * 100.f, size.height - 45);
            tabMenu->addChild(b);
        }
        this->showTab(0);
        return true;
    }

    void showTab(int n) {
        for (int i = 0; i < 3; i++) {
            m_pages[i]->setVisible(i == n);
            m_tabs[i]->updateBGImage(i == n ? "GJ_button_02.png" : "GJ_button_01.png");
        }
    }
    void onTab(CCObject* s) { showTab(static_cast<CCNode*>(s)->getTag()); }

    void onToggle(CCObject* s) {
        auto t = static_cast<CCMenuItemToggler*>(s);
        auto key = static_cast<CCString*>(t->getUserObject("key"))->getCString();
        Cfg::set(key, !t->isToggled());
    }
    void updSpeed() { m_speedLbl->setString(fmt::format("Predkosc: {:.2f}x", Cfg::speed).c_str()); }
    void updFps()   { m_fpsLbl->setString(fmt::format("Limit: {} FPS", (int)Cfg::fps).c_str()); }
    void onSpeed(CCObject* s) {
        float v = static_cast<SliderThumb*>(s)->getValue();
        Cfg::setF("speed", std::round((0.1f + v * 1.9f) * 20.f) / 20.f);
        updSpeed();
    }
    void onFps(CCObject* s) {
        float v = static_cast<SliderThumb*>(s)->getValue();
        Cfg::setF("fps", std::round(30.f + v * 330.f));
        updFps();
    }

public:
    static HubPopup* create() {
        auto r = new HubPopup();
        if (r && r->initAnchored(360.f, 260.f)) { r->autorelease(); return r; }
        CC_SAFE_DELETE(r);
        return nullptr;
    }
};

// ---------- Przycisk w menu głównym ----------
class $modify(HubMenu, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        if (!Cfg::label) {
            Cfg::defInterval = CCDirector::get()->getAnimationInterval();
            auto l = CCLabelBMFont::create("", "bigFont.fnt");
            l->setScale(0.4f);
            l->setAnchorPoint({0, 1});
            l->setOpacity(190);
            l->setPosition(6, CCDirector::get()->getWinSize().height - 6);
            SceneManager::get()->keepAcrossScenes(l);
            Cfg::label = l;
            Cfg::applyFps();
        }

        if (auto menu = this->getChildByID("bottom-menu")) {
            auto btn = CCMenuItemSpriteExtra::create(
                ButtonSprite::create("Hub"), this, menu_selector(HubMenu::onHub));
            btn->setID("cheathub-button");
            menu->addChild(btn);
            menu->updateLayout();
        }
        return true;
    }
    void onHub(CCObject*) { HubPopup::create()->show(); }
};

// ---------- Przycisk w menu pauzy ----------
class $modify(HubPause, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        auto menu = CCMenu::create();
        auto btn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Hub"), this, menu_selector(HubPause::onHub));
        menu->addChild(btn);
        menu->setPosition(CCDirector::get()->getWinSize().width - 45.f, 25.f);
        this->addChild(menu, 100);
    }
    void onHub(CCObject*) { HubPopup::create()->show(); }
};

// ---------- Noclip + Safe Mode ----------
class $modify(HubPlay, PlayLayer) {
    void destroyPlayer(PlayerObject* p, GameObject* o) {
        if (Cfg::noclip && o != m_anticheatSpike) return;
        PlayLayer::destroyPlayer(p, o);
    }
    void levelComplete() {
        if (Cfg::safeMode && Cfg::cheating()) m_isTestMode = true;
        PlayLayer::levelComplete();
    }
};

// ---------- Speedhack + licznik FPS ----------
class $modify(HubSched, CCScheduler) {
    void update(float dt) {
        static float acc = 0.f; static int frames = 0;
        acc += dt; frames++;
        if (acc >= 0.5f) {
            if (Cfg::label && Cfg::showFps)
                Cfg::label->setString(fmt::format("{} FPS  |  {:.1f} ms", (int)std::round(frames / acc), 1000.f * acc / frames).c_str());
            acc = 0.f; frames = 0;
        }
        CCScheduler::update(Cfg::speedOn ? dt * Cfg::speed : dt);
    }
};
