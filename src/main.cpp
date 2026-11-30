// =============================================================================
//  The Flame Engine  -  the mod behind my Flameperfect texture packs
//
//  Everything is switched on PER PACK by a file inside the applied texture pack:
//      flameperfect.json
//  No file (vanilla / someone else's pack) = the mod does nothing.
//
//  flameperfect.json keys (all optional):
//    "own-menu-icons":       true            title-screen icons use the player's own icons/colours
//    "menu-shader":          "file.glsl"     background shader for the main menu (static image or animated)
//    "menu-video":           "file.mpg"      MPEG-1 video as the main menu background, kept in sync with the
//                                            menu music (set "menu-music" to the video's soundtrack)
//    "menu-hide-ground":     true            hide the ground on the main menu (and on other menus with "all-menus")
//    "all-menus":            true            also draw that background on the other menus
//    "loading-background":   "file.png"      image behind the loading screen   (also: loading-bg.png)
//    "loading-shader":       "file.glsl"     animated loading screen (same format as menu-shader;
//                                            also gets "uniform float progress", 0..1 as GD loads)
//    "loading-color":        [r,g,b]         loading screen colour (when no image)
//    "loading-hide-logos":   true            no RobTop / fmod / cocos2d logos on the loading screen
//    "loading-messages":     ["...", ...]    custom loading screen messages
//    "startup-intro":        "intro.webp"    animated webp played once over the main menu at launch
//    "startup-sound":        "intro.mp3"     sound played with it (or on its own at launch if there is no intro)
//    "level-complete-flyin": true            LEVEL COMPLETE! flies into the end-screen popup
//    "chest-glow":           [r,g,b]         recolour the chest-opening glow + particles
//    "end-screen-bubbles":   "bubble.png"    bubbles rise through the end screen when it opens
//    "end-screen-color":     [r,g,b]         tint of the end-screen panel
//    "death-sound":          "x.ogg"         replaces GD's death sound (setting: Pack death sound)
//    "click-sound":          "x.ogg"         played when any button is pressed (setting: Button click sound)
//    "logo-click":           {"area":[x0,y0,x1,y1],"sound":"x.ogg","burst":{...}}   clicking that part of the main-menu
//                                            logo (fractions of it, 0,0 = bottom left) plays a sound + note burst
//    "comment-frame":        "frame.png"     a smooth 9-slice frame drawn instead of GD's comment-list border pieces
//    "comment-frame-inset":  16              its corner size in points (default 16)
//    "button-notes":         {"sprites":["a.png",..],"opacity":70,"count":3}   little pictures scattered on every
//                                            text button (each button gets its own random spots)
//    "death-burst":          {"sprites":["a.png",..],"colors":[[r,g,b],..],"count":14}   pictures that burst out where you die
//    "end-screen-burst":     same format      a shower of pictures when the level complete screen opens
//    "beat":                 {"bpm":125,"offset":0.27,"nodes":{"main-title":0.025,"profile-button":0.08}}
//                                            main-menu nodes pulse in time with the menu music (offset = first beat, seconds)
//    "end-screen-hide-message": true        no random "Awesome!" / "Not bad!" message on the level complete screen
//    "end-screen-image":     "pic.png"       a picture filling the end-screen panel, behind the text
//    "end-screen-image-opacity": 0..255      how strong that picture is (default 170)
//    "pause-color":          [r,g,b]         tint of the pause-menu panel
//    "pause-hide-background": true           no dark panel behind the pause menu
//    "pause-opacity":        0..255          how solid the pause-menu panel is (GD's is see-through)
//    "ui-brown-to":          [r,g,b]         GD's brown list outlines / text boxes become this colour
//    "loading-sound-day" / "loading-sound-night": "a.ogg"   looping sounds that crossfade with loading progress
//                            (or just put ambience/day.ogg + ambience/night.ogg in the pack)
//    "menu-music":           "song.mp3"      the pack's own menu music: main menu and every menu after it
//                            (or just put music/menu.mp3 in the pack)
//    "startup-intro" / "startup-sound": or just put intro/intro.webp + intro/intro.mp3 in the pack
//    "tint-swaps":           [{"texture":"GJ_progressBar_001","from":[0,255,0],"to":[r,g,b]}]  swap a colour GD tints a picture with
//    "end-screen-stream":    true            the same slow endless stream on the end screen
//    "pause-bubbles":        true            bubbles drift up while paused (uses end-screen-bubbles' picture)
//    "debug-layout":         true            log menu layouts + where brown tints come from (for pack makers)
//    "end-screen-icons":     ["a.png"] or ["a.png","b.png"]  1 icon = attached in front of LEVEL COMPLETE, 2 = one each side
//    "node-colors":          {"node-id":[r,g,b]}   recolour nodes by node ID (search boxes, profile boxes, other mods)
//    "list-colors":          {"list-bg"|"list-cell-odd"|"list-cell-even"|"list-cell-selected"|"comment-list-bg"|
//                             "comment-cell-odd"|"comment-cell-even"|"comment-cell-box-odd"|"comment-cell-box-even"|
//                             "comment-cell-small-odd"|"comment-cell-small-even": [r,g,b]}   GD's brown lists
//    "background-color":     [r,g,b]         GD's blue menu background tint
//    "hide-nodes":           ["Layer/node-id", ...]   hide parts of a menu, e.g. "SecretRewardsLayer/floor"
//    "links":                {"facebook"|"twitter"|"youtube"|"twitch"|"discord"|"robtop": url}
//  Reminder note: a pack can draw a "Get The Flame Engine on Geode" note off its More Games
//  button, Daily button or logo, and ship fp_moregames_clean / fp_daily_clean / fp_logo_clean
//  pictures. With the mod installed, those clean pictures are swapped in so the note disappears.
// =============================================================================
#include <Geode/Geode.hpp>
#include <Geode/ui/OverlayManager.hpp>
#include <algorithm>
#include <functional>
#include <set>
#include <Geode/utils/file.hpp>
#include <Geode/utils/web.hpp>
#include <asp/fs/std.hpp>
#include <filesystem>
#include <webp/demux.h>
#include <cstddef>
#include <cstdint>
#include "pl_mpeg.h"

using namespace geode::prelude;

// ---------------------------------------------------------------------------
// pack settings
static std::string fpFullPath(std::string const& name) {
    auto fu = CCFileUtils::sharedFileUtils();
    auto full = std::string(fu->fullPathForFilename(name.c_str(), false));
    if (!full.empty() && fu->isFileExist(full)) return full;
    // the pack's files may have moved (e.g. Texture Loader re-unpacked it): forget cached
    // locations and look again once, so the engine doesn't silently switch itself off
    fu->purgeCachedEntries();
    full = std::string(fu->fullPathForFilename(name.c_str(), false));
    if (full.empty() || !fu->isFileExist(full)) return "";
    return full;
}
// The applied pack's flameperfect.json. Cached, and only re-read when the file
// (or the applied pack) changes, so hooks that run often stay cheap.
static std::optional<matjson::Value> fpPack() {
    static std::string s_path;
    static std::filesystem::file_time_type s_time{};
    static std::optional<matjson::Value> s_json;

    auto full = fpFullPath("flameperfect.json");
    if (full.empty()) {
        s_path.clear();
        s_json = std::nullopt;
        return std::nullopt;
    }
    std::error_code ec;
    auto time = std::filesystem::last_write_time(std::filesystem::path(full), ec);
    if (full == s_path && !ec && time == s_time) return s_json;

    s_path = full;
    s_time = ec ? std::filesystem::file_time_type{} : time;
    auto res = utils::file::readJson(full);
    if (!res) {
        log::warn("Flameperfect: couldn't read {}: {}", full, res.unwrapErr());
        s_json = std::nullopt;
    } else {
        s_json = res.unwrap();
    }
    return s_json;
}
static bool fpBool(matjson::Value const& j, char const* key) {
    return j.contains(key) && j[key].asBool().unwrapOr(false);
}
static std::string fpStr(matjson::Value const& j, char const* key) {
    return j.contains(key) ? j[key].asString().unwrapOr("") : "";
}
// Pack assets come from the active texture pack only: either named in flameperfect.json,
// or dropped in a folder (music/, ambience/, intro/). If the pack doesn't have it, nothing plays.
static std::string fpPackAsset(matjson::Value const& j, char const* key, std::initializer_list<char const*> files) {
    if (key) {
        auto named = fpStr(j, key);
        if (!named.empty()) { auto full = fpFullPath(named); if (!full.empty()) return full; }
    }
    for (auto f : files) { auto full = fpFullPath(f); if (!full.empty()) return full; }
    return "";
}
static std::string fpMenuMusic(matjson::Value const& j) {
    return fpPackAsset(j, "menu-music", { "music/menu.mp3", "music/menu.ogg", "music/menu.wav" });
}
static std::optional<ccColor3B> fpColor(matjson::Value const& v) {
    if (!v.isArray() || v.size() < 3) return std::nullopt;
    auto c = [&](size_t i) { return (GLubyte)std::clamp<int64_t>(v[i].asInt().unwrapOr(255), 0, 255); };
    return ccColor3B{ c(0), c(1), c(2) };
}
static std::optional<ccColor3B> fpColorKey(matjson::Value const& j, char const* key) {
    if (!j.contains(key)) return std::nullopt;
    return fpColor(j[key]);
}

// ---------------------------------------------------------------------------
// Background node: runs a Menu-Shaders-style fragment shader full screen.
//   uniforms: vec2 resolution, float time, sampler2D sprite0..N ("//@a.png,b.png")
// --- loading ambience: a day loop and a night loop that crossfade with loading progress ---
// pack keys "loading-sound-day" / "loading-sound-night" (looping sounds)
static FMOD::Sound* s_ambSnd[2] = { nullptr, nullptr };
static FMOD::Channel* s_ambCh[2] = { nullptr, nullptr };
static float s_ambLevel[2] = { 0.f, 0.f };
static float s_bgTime = 0.f;      // shared shader clock, so the menu carries on from the loading screen
// loading -> menu handoff: if GD finishes loading before the loading scene reaches its end,
// the menu keeps showing the loading scene and finishes the change smoothly
static std::string s_loadShader;
static float s_loadEnd = 1.f;
static bool s_handoffActive = false;
static float fpSmooth(float a, float b, float x) { float t = std::clamp((x - a) / (b - a), 0.f, 1.f); return t * t * (3.f - 2.f * t); }
static void fpAmbStop() {
    for (int i = 0; i < 2; i++) {
        if (s_ambCh[i]) s_ambCh[i]->stop();
        if (s_ambSnd[i]) s_ambSnd[i]->release();
        s_ambCh[i] = nullptr; s_ambSnd[i] = nullptr;
    }
}
static void fpAmbApply(float scale) {
    auto fm = FMODAudioEngine::get();
    float v = fm ? fm->m_sfxVolume : 0.f;
    for (int i = 0; i < 2; i++) if (s_ambCh[i]) s_ambCh[i]->setVolume(v * s_ambLevel[i] * scale * 0.5f);
}
static void fpAmbStart(matjson::Value const& j) {
    fpAmbStop();
    auto fm = FMODAudioEngine::get();
    if (!fm || !fm->m_system || fm->m_sfxVolume <= 0.f) return;
    std::string paths[2] = {
        fpPackAsset(j, "loading-sound-day", { "ambience/day.ogg", "ambience/day.mp3" }),
        fpPackAsset(j, "loading-sound-night", { "ambience/night.ogg", "ambience/night.mp3" }),
    };
    for (int i = 0; i < 2; i++) {
        auto& path = paths[i];
        if (path.empty()) continue;
        if (fm->m_system->createSound(path.c_str(), FMOD_LOOP_NORMAL | FMOD_2D, nullptr, &s_ambSnd[i]) != FMOD_OK) { s_ambSnd[i] = nullptr; continue; }
        if (fm->m_system->playSound(s_ambSnd[i], nullptr, true, &s_ambCh[i]) != FMOD_OK) { s_ambCh[i] = nullptr; continue; }
        s_ambLevel[i] = i == 0 ? 1.f : 0.f;
    }
    fpAmbApply(1.f);
    for (int i = 0; i < 2; i++) if (s_ambCh[i]) s_ambCh[i]->setPaused(false);
}
// matches the loading shader: day fades out as the sky turns, night comes in for the last stretch
static void fpAmbProgress(float p) {
    s_ambLevel[0] = 1.f - fpSmooth(0.50f, 0.90f, p);
    s_ambLevel[1] = fpSmooth(0.60f, 0.95f, p);
    fpAmbApply(1.f);
}
// on the main menu the night sound keeps playing; it stops as soon as you leave the main menu
class FPAmbKeeper : public CCNode {
public:
    static FPAmbKeeper* create() { auto r = new FPAmbKeeper(); r->init(); r->autorelease(); return r; }
    void onEnter() override {
        CCNode::onEnter();
        if (!s_ambCh[1]) {                       // coming back to the menu: start the night sound again
            if (auto pj = fpPack()) { fpAmbStart(*pj); s_ambLevel[0] = 0.f; s_ambLevel[1] = 1.f; fpAmbApply(1.f); }
        }
        this->scheduleUpdate();
    }
    void update(float dt) override {
        float g = std::min(1.f, dt * 1.5f);
        s_ambLevel[0] += (0.f - s_ambLevel[0]) * g;
        s_ambLevel[1] += (1.f - s_ambLevel[1]) * g;
        fpAmbApply(1.f);
    }
    void onExit() override {
        this->unscheduleUpdate();
        fpAmbStop();
        CCNode::onExit();
    }
};



// "Pack sound volume" setting: the pack's own menu music (incl. a menu video's song) and startup sound
static float fpPackVolume() {
    return (float)std::clamp(Mod::get()->getSettingValue<double>("pack-volume"), 0.0, 100.0) / 100.f;
}
static void fpApplyPackVolume() {
    auto pj = fpPack();
    if (!pj || fpMenuMusic(*pj).empty()) return;
    auto fm = FMODAudioEngine::get();
    if (!fm || !fm->m_backgroundMusicChannel) return;
    int n = 0;
    fm->m_backgroundMusicChannel->getNumChannels(&n);
    float v = fpPackVolume();
    for (int i = 0; i < n; i++) {
        FMOD::Channel* ch = nullptr;
        if (fm->m_backgroundMusicChannel->getChannel(i, &ch) == FMOD_OK && ch) ch->setVolume(v);
    }
}

// ---------------------------------------------------------------------------
// bursts of pictures (music notes etc.): on death, and when the level complete screen opens
static void fpBurst(CCNode* parent, CCPoint at, matjson::Value const& cfg, bool shower) {
    if (!parent || !cfg.isObject() || !cfg.contains("sprites")) return;
    std::vector<std::string> sprites;
    for (auto& v : cfg["sprites"]) { auto f = v.asString().unwrapOr(""); if (!f.empty() && !fpFullPath(f).empty()) sprites.push_back(f); }
    if (sprites.empty()) return;
    std::vector<ccColor3B> cols;
    if (cfg.contains("colors")) for (auto& c : cfg["colors"]) if (auto cc = fpColor(c)) cols.push_back(*cc);
    int count = (int)std::clamp<int64_t>(cfg.contains("count") ? cfg["count"].asInt().unwrapOr(14) : 14, 1, 60);
    auto rnd = []() { return (float)rand() / RAND_MAX; };
    auto win = CCDirector::get()->getWinSize();
    for (int i = 0; i < count; i++) {
        auto spr = CCSprite::create(sprites[rand() % sprites.size()].c_str());
        if (!spr) continue;
        if (!cols.empty()) spr->setColor(cols[rand() % cols.size()]);
        float sc = (shower ? 0.35f : 0.28f) + 0.25f * rnd();
        spr->setScale(0.f);
        spr->setRotation(-30.f + 60.f * rnd());
        float life = shower ? 2.2f + 1.2f * rnd() : 0.7f + 0.4f * rnd();
        CCPoint to;
        if (shower) {                                   // fall from above the panel, drifting sideways
            spr->setPosition(ccp(win.width * (0.1f + 0.8f * rnd()), win.height + 20.f));
            to = ccp((rnd() - 0.5f) * 80.f, -(win.height * (0.75f + 0.3f * rnd())));
            spr->runAction(CCSequence::create(CCDelayTime::create(0.6f * rnd()), CCScaleTo::create(0.15f, sc), nullptr));
        } else {                                        // burst outwards from the player
            float a = 6.2832f * (i + rnd() * 0.6f) / count, d = 45.f + 55.f * rnd();
            spr->setPosition(at);
            to = ccp(cosf(a) * d, sinf(a) * d);
            spr->runAction(CCEaseBackOut::create(CCScaleTo::create(0.18f, sc)));
        }
        parent->addChild(spr, 1000);
        spr->runAction(CCSpawn::create(
            CCEaseOut::create(CCMoveBy::create(life, to), shower ? 1.2f : 2.5f),
            CCRotateBy::create(life, (rnd() - 0.5f) * 220.f),
            CCSequence::create(CCDelayTime::create(life * 0.6f), CCFadeOut::create(life * 0.4f), nullptr),
            nullptr));
        spr->runAction(CCSequence::create(CCDelayTime::create(life + 0.7f), CCRemoveSelf::create(), nullptr));
    }
}
#include <Geode/modify/PlayerObject.hpp>
class $modify(FPPlayerObject, PlayerObject) {
    void playDeathEffect() {
        PlayerObject::playDeathEffect();
        auto pj = fpPack();
        if (!pj || !pj->contains("death-burst") || !this->getParent() || !Mod::get()->getSettingValue<bool>("pack-death-burst")) return;
        CCNode* parent = this->getParent(); CCPoint at = this->getPosition();
        while (parent && typeinfo_cast<CCSpriteBatchNode*>(parent)) { at = parent->convertToWorldSpace(at); parent = parent->getParent(); if (parent) at = parent->convertToNodeSpace(at); }
        if (parent) fpBurst(parent, at, (*pj)["death-burst"], false);
    }
};


// easter egg: clicking part of the main-menu logo plays a sound and a burst of pictures
class FPLogoClick : public CCNode {
public:
    matjson::Value m_cfg;
    void onClick(CCObject* sender) {
        auto btn = static_cast<CCNode*>(sender);
        auto snd = fpStr(m_cfg, "sound");
        if (!snd.empty()) { auto full = fpFullPath(snd); if (auto fm = FMODAudioEngine::get(); fm && !full.empty()) fm->playEffect(full, 1.f, 1.f, fpPackVolume()); }
        if (m_cfg.contains("burst")) {
            auto scene = CCDirector::get()->getRunningScene();
            if (scene) fpBurst(scene, btn->convertToWorldSpace(btn->getContentSize() / 2), m_cfg["burst"], false);
        }
        btn->stopAllActions(); btn->setScale(1.f);
        btn->runAction(CCSequence::create(CCScaleTo::create(0.06f, 1.15f), CCEaseBackOut::create(CCScaleTo::create(0.25f, 1.f)), nullptr));
    }
};

// main-menu nodes that pulse with the beat of the menu music
class FPBeat : public CCNode {
public:
    double m_bpm = 120, m_off = 0, m_own = 0;
    std::vector<std::pair<Ref<CCNode>, std::pair<float, float>>> m_nodes;   // node, (base scale, amount)
    static FPBeat* create(CCNode* root, matjson::Value const& cfg) {
        auto ret = new FPBeat();
        ret->m_bpm = cfg.contains("bpm") ? cfg["bpm"].asDouble().unwrapOr(120) : 120;
        ret->m_off = cfg.contains("offset") ? cfg["offset"].asDouble().unwrapOr(0) : 0;
        if (cfg.contains("nodes")) for (auto& item : cfg["nodes"]) {
            auto key = item.getKey(); if (!key) continue;
            auto n = root->getChildByIDRecursive(*key); if (!n) continue;
            ret->m_nodes.push_back({ Ref<CCNode>(n), { n->getScale(), (float)item.asDouble().unwrapOr(0.05) } });
        }
        ret->init(); ret->autorelease(); ret->scheduleUpdate(); return ret;
    }
    void update(float dt) override {
        double t = m_own + dt;
        auto fm = FMODAudioEngine::get();
        if (fm && fm->m_backgroundMusicChannel) {
            int n = 0; fm->m_backgroundMusicChannel->getNumChannels(&n);
            for (int i = 0; i < n; i++) {
                FMOD::Channel* ch = nullptr; bool playing = false; unsigned int ms = 0;
                if (fm->m_backgroundMusicChannel->getChannel(i, &ch) != FMOD_OK || !ch) continue;
                if (ch->isPlaying(&playing) != FMOD_OK || !playing) continue;
                if (ch->getPosition(&ms, FMOD_TIMEUNIT_MS) == FMOD_OK) { t = ms / 1000.0; break; }
            }
        }
        m_own = t;
        double beat = (t - m_off) * m_bpm / 60.0;
        double ph = beat - std::floor(beat);
        float pulse = (float)std::exp(-ph * 7.0);           // quick kick, then settle
        for (auto& [node, sa] : m_nodes) if (node) node->setScale(sa.first * (1.f + sa.second * pulse));
    }
};

// pack sounds that can be switched off: death sound swap, button click
#include <Geode/modify/FMODAudioEngine.hpp>
class $modify(FPAudio, FMODAudioEngine) {
    int playEffectAdvanced(std::string path, float speed, float p2, float volume, float pitch, bool fft, bool reverb, int startMs, int endMs,
                           int fadeIn, int fadeOut, bool loop, int effectID, bool override, bool noPreload, int channelID, int uniqueID,
                           float minInterval, int sfxGroup) {
        std::string ps = path;
        if (ps.size() >= 14 && ps.substr(ps.size() - 14) == "explode_11.ogg" && Mod::get()->getSettingValue<bool>("pack-death-sound")) {
            if (auto pj = fpPack()) {
                auto f = fpStr(*pj, "death-sound");
                auto full = f.empty() ? std::string() : fpFullPath(f);
                if (!full.empty()) path = full;
            }
        }
        return FMODAudioEngine::playEffectAdvanced(path, speed, p2, volume, pitch, fft, reverb, startMs, endMs, fadeIn, fadeOut, loop,
                                                   effectID, override, noPreload, channelID, uniqueID, minInterval, sfxGroup);
    }
};
#include <Geode/modify/CCMenuItemSpriteExtra.hpp>
static void fpButtonNotes(CCNode* spr) {
    auto pj = fpPack();
    if (!pj || !spr || !pj->contains("button-notes")) return;
    CCNode* host = nullptr;
    if (auto bs = typeinfo_cast<ButtonSprite*>(spr)) host = bs->m_BGSprite;
    else if (typeinfo_cast<SearchButton*>(spr)) host = spr;
    if (!host || host->getChildByID("button-notes"_spr)) return;
    auto cfg = (*pj)["button-notes"];
    std::vector<std::string> files;
    if (cfg.contains("sprites")) for (auto& v : cfg["sprites"]) { auto f = v.asString().unwrapOr(""); if (!f.empty() && !fpFullPath(f).empty()) files.push_back(f); }
    if (files.empty()) return;
    int count = cfg.contains("count") ? (int)cfg["count"].asInt().unwrapOr(3) : 3;
    int op = cfg.contains("opacity") ? (int)cfg["opacity"].asInt().unwrapOr(70) : 70;
    auto sz = host->getContentSize();
    if (sz.width < 20 || sz.height < 10) return;
    for (auto c : CCArrayExt<CCNode*>(host->getChildren())) if (c->getZOrder() < 2) c->setZOrder(2);   // text + icons stay on top
    auto holder = CCNode::create(); holder->setID("button-notes"_spr); holder->setContentSize(sz);
    auto rnd = []() { return (float)rand() / RAND_MAX; };
    for (int i = 0; i < count; i++) {
        auto n = CCSprite::create(files[rand() % files.size()].c_str());
        if (!n) continue;
        float h = sz.height * (0.30f + 0.15f * rnd());
        n->setScale(h / std::max(1.f, n->getContentSize().height));
        float slot = (i + 0.15f + 0.7f * rnd()) / count;            // spread along the button, a different spot every time
        n->setPosition(ccp(sz.width * (0.06f + 0.88f * slot), sz.height * (0.25f + 0.5f * rnd())));
        n->setRotation(-25.f + 50.f * rnd());
        n->setOpacity((GLubyte)std::clamp(op, 0, 255));
        holder->addChild(n);
    }
    host->addChild(holder, 1);
}
class $modify(FPButton, CCMenuItemSpriteExtra) {
    bool init(CCNode* sprite, CCNode* selected, CCObject* target, SEL_MenuHandler cb) {
        if (!CCMenuItemSpriteExtra::init(sprite, selected, target, cb)) return false;
        fpButtonNotes(sprite);
        return true;
    }
    void activate() {
        CCMenuItemSpriteExtra::activate();
        if (!Mod::get()->getSettingValue<bool>("pack-click-sound") || !m_activateSound.empty()) return;
        // looked up on every click so switching packs in game takes effect straight away
        auto pj = fpPack();
        if (!pj) return;
        auto f = fpStr(*pj, "click-sound");
        if (f.empty()) return;
        auto click = fpFullPath(f);
        if (!click.empty()) if (auto fm = FMODAudioEngine::get()) fm->playEffect(click, 1.f, 1.f, 0.6f * fpPackVolume());
    }
};
// ---------------------------------------------------------------------------
// "menu-video": an MPEG-1 video behind the main menu. The menu music is the clock:
// every frame the video is moved to wherever the song is, so sound and picture always match
// (even after leaving the main menu and coming back).
class FPVideoBG : public CCSprite {
public:
    plm_t* m_plm = nullptr;
    std::vector<uint8_t> m_rgba;
    int m_w = 0, m_h = 0;
    double m_dur = 0, m_own = 0, m_lastSong = -2.0, m_stall = 0, m_logT = 4.0;
    std::string m_music;
    static FPVideoBG* create(std::string const& file, std::string const& music) {
        auto full = fpFullPath(file);
        if (full.empty()) return nullptr;
        auto plm = plm_create_with_filename(full.c_str());
        if (!plm) { log::warn("Flame Engine: can't open menu video {}", full); return nullptr; }
        plm_set_audio_enabled(plm, 0);
        plm_set_loop(plm, 0);
        int w = plm_get_width(plm), h = plm_get_height(plm);
        if (w <= 0 || h <= 0) { plm_destroy(plm); return nullptr; }
        auto ret = new FPVideoBG();
        ret->m_plm = plm; ret->m_w = w; ret->m_h = h; ret->m_dur = plm_get_duration(plm); ret->m_music = music;
        ret->m_rgba.assign((size_t)w * h * 4, 255);   // pl_mpeg only writes r,g,b - alpha must start solid
        auto tex = new CCTexture2D();
        tex->initWithData(ret->m_rgba.data(), kCCTexture2DPixelFormat_RGBA8888, w, h, CCSize((float)w, (float)h));
        if (!ret->initWithTexture(tex)) { tex->release(); delete ret; return nullptr; }
        tex->release();
        ret->autorelease();
        auto win = CCDirector::get()->getWinSize();
        auto cs = ret->getContentSize();   // in points (GD divides by its texture scale)
        float sc = std::max(win.width / std::max(1.f, cs.width), win.height / std::max(1.f, cs.height));
        ret->setScale(sc);
        ret->setPosition(win / 2);
        ret->showFrame(plm_decode_video(plm));
        ret->scheduleUpdate();
        return ret;
    }
    ~FPVideoBG() { if (m_plm) plm_destroy(m_plm); }
    void showFrame(plm_frame_t* f) {
        if (!f) return;
        plm_frame_to_rgba(f, m_rgba.data(), m_w * 4);
        ccGLBindTexture2D(this->getTexture()->getName());
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, m_w, m_h, GL_RGBA, GL_UNSIGNED_BYTE, m_rgba.data());
    }
    void update(float dt) override {
        if (!m_plm || m_dur <= 0) return;
        // the clock: the menu music's own play position (read straight from FMOD); if that isn't
        // available or stops moving, keep time ourselves so the video never freezes
        double t = m_own + dt, songT = -1.0;
        auto fm = FMODAudioEngine::get();
        if (fm && fm->m_backgroundMusicChannel) {
            int n = 0;
            fm->m_backgroundMusicChannel->getNumChannels(&n);
            for (int i = 0; i < n; i++) {
                FMOD::Channel* ch = nullptr; bool playing = false; unsigned int ms = 0;
                if (fm->m_backgroundMusicChannel->getChannel(i, &ch) != FMOD_OK || !ch) continue;
                if (ch->isPlaying(&playing) != FMOD_OK || !playing) continue;
                if (ch->getPosition(&ms, FMOD_TIMEUNIT_MS) == FMOD_OK) { songT = ms / 1000.0; break; }
            }
        }
        if (songT >= 0.0 && (songT != m_lastSong || m_stall < 0.5)) {
            if (songT == m_lastSong) m_stall += dt; else m_stall = 0;
            m_lastSong = songT; t = songT;
        }
        m_own = t;
        m_logT += dt;
        if (m_logT > 5.0) { m_logT = 0; log::info("Flame Engine: menu video t={:.2f} song={:.2f} video={:.2f}", t, songT, plm_get_time(m_plm)); }
        t = std::fmod(t, m_dur);
        double cur = plm_get_time(m_plm);
        plm_frame_t* last = nullptr;
        if (t < cur - 0.05 || t > cur + 1.0) {           // song jumped (loop / came back to the menu): jump with it
            last = plm_seek_frame(m_plm, t, 0);
            cur = plm_get_time(m_plm);
        }
        int guard = 0;
        while (cur < t && guard++ < 8) {                    // catch up to the song
            auto f = plm_decode_video(m_plm);
            if (!f) { plm_rewind(m_plm); break; }
            last = f; cur = f->time;
        }
        if (last) showFrame(last);
    }
};

class FPBackground : public CCNode {
public:
    CCGLProgram* m_prog = nullptr;
    std::vector<Ref<CCTexture2D>> m_tex;
    std::vector<GLint> m_texLoc;
    GLint m_resLoc = -1, m_timeLoc = -1, m_progLoc = -1;
    float m_progress = 0.f;      // loading progress 0..1 (only moves on the loading screen)
    float m_progressTarget = 0.f;
    float m_time = 0.f;

    static FPBackground* create(std::string const& shaderFile) {
        auto ret = new FPBackground();
        if (ret->init(shaderFile)) { ret->autorelease(); return ret; }
        delete ret;
        return nullptr;
    }
    bool init(std::string const& shaderFile) {
        if (!CCNode::init()) return false;
        auto full = fpFullPath(shaderFile);
        if (full.empty()) return false;
        auto src = utils::file::readString(full);
        if (!src) return false;
        std::string frag = src.unwrap();

        // sprites listed in "//@name.png,other.png" comments
        std::vector<std::string> sprites;
        std::istringstream lines(frag);
        for (std::string line; std::getline(lines, line);) {
            auto p = line.find("//@");
            if (p == std::string::npos) continue;
            std::stringstream names(line.substr(p + 3));
            for (std::string n; std::getline(names, n, ',');) {
                n.erase(0, n.find_first_not_of(" \t\r"));
                n.erase(n.find_last_not_of(" \t\r") + 1);
                if (!n.empty()) sprites.push_back(n);
            }
        }

        static char const* vert =
            "attribute vec4 a_position;\n"
            "void main() { gl_Position = a_position; }\n";
        m_prog = new CCGLProgram();
        if (!m_prog->initWithVertexShaderByteArray(vert, frag.c_str())) {
            log::error("Flameperfect: menu shader failed to compile ({})", shaderFile);
            m_prog->release(); m_prog = nullptr; return false;
        }
        m_prog->addAttribute(kCCAttributeNamePosition, kCCVertexAttrib_Position);
        if (!m_prog->link()) {
            log::error("Flameperfect: menu shader failed to link ({})", shaderFile);
            m_prog->release(); m_prog = nullptr; return false;
        }
        m_prog->updateUniforms();
        GLuint p = m_prog->getProgram();
        m_resLoc = glGetUniformLocation(p, "resolution");
        m_timeLoc = glGetUniformLocation(p, "time");
        m_progLoc = glGetUniformLocation(p, "progress");
        for (size_t i = 0; i < sprites.size(); i++) {
            auto spr = CCSprite::create(sprites[i].c_str());
            if (!spr || !spr->getTexture()) continue;
            m_tex.push_back(spr->getTexture());
            m_texLoc.push_back(glGetUniformLocation(p, fmt::format("sprite{}", i).c_str()));
        }
        this->setContentSize(CCDirector::get()->getWinSize());
        this->setID("background"_spr);
        m_time = s_bgTime;
        this->scheduleUpdate();
        return true;
    }
    ~FPBackground() override { if (m_handoff) s_handoffActive = false; if (m_prog) m_prog->release(); }
    void update(float dt) override {
        // one shared clock, moved forward once per frame (several backgrounds can be alive at
        // once - e.g. a menu under a popup - and each used to push it forward, so it ran too fast)
        static unsigned int s_lastFrame = 0;
        auto frame = CCDirector::get()->getTotalFrames();
        if (frame != s_lastFrame) { s_lastFrame = frame; s_bgTime = std::fmod(s_bgTime + dt, 3600.f); }
        m_time = s_bgTime;
        if (m_handoff) {
            m_hand += dt;
            float len = std::max(1.5f, (1.f - m_handFrom) * 6.f);
            float k = fpSmooth(0.f, len, m_hand);
            m_progress = m_handFrom + (1.f - m_handFrom) * k;
            fpAmbProgress(m_progress);
            if (k >= 1.f) { m_handoff = false; s_handoffActive = false; }
            return;
        }
        // ease towards the real progress at a gentle pace, so the scene glides instead of jumping
        m_progress += (m_progressTarget - m_progress) * std::min(1.f, dt * 1.6f);
        // GD lags while loading, so never fall far behind the real progress: every stage still shows
        m_progress = std::max(m_progress, m_progressTarget - 0.08f);
        if (m_isLoading) { fpAmbProgress(m_progress); s_loadEnd = m_progress; }
    }
    bool m_isLoading = false;
    bool m_handoff = false;
    float m_handFrom = 0.f, m_hand = 0.f;
    void draw() override {
        if (!m_prog) return;
        ccGLUseProgram(m_prog->getProgram());
        GLint vp[4]; glGetIntegerv(GL_VIEWPORT, vp);
        if (m_resLoc >= 0) glUniform2f(m_resLoc, (float)vp[2], (float)vp[3]);
        if (m_timeLoc >= 0) glUniform1f(m_timeLoc, m_time);
        if (m_progLoc >= 0) glUniform1f(m_progLoc, m_progress);
        for (size_t i = 0; i < m_tex.size(); i++) {
            ccGLBindTexture2DN((GLuint)i, m_tex[i]->getName());
            if (m_texLoc[i] >= 0) glUniform1i(m_texLoc[i], (GLint)i);
        }
        ccGLBlendFunc(GL_ONE, GL_ZERO);
        static GLfloat const quad[] = { -1.f, -1.f, 1.f, -1.f, -1.f, 1.f, 1.f, 1.f };
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        ccGLEnableVertexAttribs(kCCVertexAttribFlag_Position);
        glVertexAttribPointer(kCCVertexAttrib_Position, 2, GL_FLOAT, GL_FALSE, 0, quad);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        CC_INCREMENT_GL_DRAWS(1);
        ccGLBlendFunc(CC_BLEND_SRC, CC_BLEND_DST);
        ccGLBindTexture2DN(0, 0);
    }
};

// file name a texture was loaded from ("" if unknown)
static std::string fpTextureName(CCTexture2D* tex) {
    if (!tex) return "";
    auto dict = CCTextureCache::sharedTextureCache()->m_pTextures;
    if (!dict) return "";
    for (auto [key, obj] : CCDictionaryExt<std::string, CCTexture2D*>(dict)) {
        if (obj == tex) return key;
    }
    return "";
}

static void fpDumpTree(CCNode* root, char const* label);

// ---------------------------------------------------------------------------
// GD's brown UI tints: list outlines, text-box fills and other rounded boxes are white
// "square" / commentBorder pictures that GD tints brown in code, so a texture pack can't recolour them.
// With "ui-brown-to": [r,g,b] those brown tints become that colour (darker browns
// become a matching darker shade). Only touches the rounded-box pictures, never icons.
#include <Geode/modify/CCSprite.hpp>

static std::optional<ccColor3B> s_brownTo;
static bool s_debugLayout = false;
static std::unordered_map<CCTexture2D*, bool> s_squareTex;

// "tint-swaps": [{"texture": "GJ_progressBar_001", "from": [0,255,0], "to": [r,g,b]}]
// GD colours some white pictures in code (like the level progress bars); this swaps that colour.
struct FPTintSwap { std::string texture; ccColor3B from; ccColor3B to; };
static std::vector<FPTintSwap> s_tintSwaps;
static std::unordered_map<CCTexture2D*, std::string> s_texNames;

static void fpRefreshBrown() {
    auto pj = fpPack();
    s_brownTo = pj ? fpColorKey(*pj, "ui-brown-to") : std::nullopt;
    s_tintSwaps.clear();
    s_texNames.clear();
    if (pj && pj->contains("tint-swaps") && (*pj)["tint-swaps"].isArray()) {
        for (auto& item : (*pj)["tint-swaps"]) {
            auto from = fpColorKey(item, "from");
            auto to = fpColorKey(item, "to");
            if (!from || !to) continue;
            std::string tex = item.contains("texture") ? item["texture"].asString().unwrapOr("") : "";
            s_tintSwaps.push_back({ tex, *from, *to });
        }
    }
    s_debugLayout = pj && fpBool(*pj, "debug-layout");
}
static bool fpIsBrown(ccColor3B c) {
    return c.r > c.g && c.g > c.b && c.r - c.b >= 50 && c.r <= 230 && c.b <= 120;
}
static bool fpIsSquareTexture(CCTexture2D* tex) {
    if (!tex) return false;
    auto it = s_squareTex.find(tex);
    if (it != s_squareTex.end()) return it->second;
    auto name = fpTextureName(tex);
    auto slash = name.find_last_of("/\\");
    if (slash != std::string::npos) name = name.substr(slash + 1);
    bool square = name.rfind("square0", 0) == 0 || name.rfind("GJ_square", 0) == 0
        || name.rfind("commentBorder", 0) == 0;
    s_squareTex[tex] = square;
    return square;
}

static bool fpTextureMatches(CCTexture2D* tex, std::string const& want) {
    if (want.empty()) return true;
    if (!tex) return false;
    auto it = s_texNames.find(tex);
    if (it == s_texNames.end()) it = s_texNames.emplace(tex, fpTextureName(tex)).first;
    return it->second.find(want) != std::string::npos;
}

class $modify(FPSprite, CCSprite) {
    void setColor(ccColor3B const& color) {
        for (auto& sw : s_tintSwaps) {
            if (color.r == sw.from.r && color.g == sw.from.g && color.b == sw.from.b
                && fpTextureMatches(this->getTexture(), sw.texture)) {
                CCSprite::setColor(sw.to);
                return;
            }
        }
        if (s_debugLayout && fpIsBrown(color)) {
            // pack-maker debugging: report where brown tints come from (once each)
            static std::set<std::string> seen;
            auto tex = fpTextureName(this->getTexture());
            auto slash = tex.find_last_of("/\\");
            if (slash != std::string::npos) tex = tex.substr(slash + 1);
            auto parent = this->getParent();
            auto key = fmt::format("{},{},{} {} {}", color.r, color.g, color.b, tex,
                parent ? std::string(getObjectName(parent)) : std::string("-"));
            if (seen.insert(key).second) log::info("Flameperfect brown tint: {} parent-id='{}'", key, parent ? parent->getID() : "");
        }
        if (s_brownTo && fpIsBrown(color) && fpIsSquareTexture(this->getTexture())) {
            auto lum = [](ccColor3B c) { return 0.30f * c.r + 0.59f * c.g + 0.11f * c.b; };
            float k = std::clamp(lum(color) / lum({ 130, 64, 32 }), 0.2f, 1.0f);
            auto ch = [&](GLubyte v) { return (GLubyte)std::clamp((int)(v * k + 0.5f), 0, 255); };
            CCSprite::setColor({ ch(s_brownTo->r), ch(s_brownTo->g), ch(s_brownTo->b) });
            return;
        }
        CCSprite::setColor(color);
    }
};

// ---------------------------------------------------------------------------
// Mod reminder on the logo: packs draw a "get the mod" banner off the GEOMETRY DASH
// logo (using the frame offset). With the mod installed, swap in the clean logo.
static CCSprite* fpFindSprite(CCNode* node, char const* frame, int depth = 0) {
    if (!node || depth > 6) return nullptr;
    for (auto child : CCArrayExt<CCNode*>(node->getChildren())) {
        if (auto spr = typeinfo_cast<CCSprite*>(child)) {
            if (cocos::isSpriteFrameName(spr, frame)) return spr;
        }
        if (auto found = fpFindSprite(child, frame, depth + 1)) return found;
    }
    return nullptr;
}
static void fpCleanLogo(CCNode* layer) {
    if (fpFullPath("fp_logo_clean.png").empty()) return;
    auto logo = fpFindSprite(layer, "GJ_logo_001.png");
    if (!logo) return;
    if (auto clean = CCSprite::create("fp_logo_clean.png")) {
        logo->setDisplayFrame(clean->displayFrame());
    }
}

// ---------------------------------------------------------------------------
// Loading screen
#include <Geode/modify/LoadingLayer.hpp>

static void fpStartIntro(matjson::Value const& j);
static std::string s_loadingMsg;


// which pack features exist -> saved values the settings page uses to grey out toggles that do nothing
static void fpUpdateFeatureFlags() {
    auto pj = fpPack();
    auto has = [&](std::initializer_list<char const*> keys) {
        if (!pj) return false;
        for (auto k : keys) if (pj->contains(k)) return true;
        return false;
    };
    auto mod = Mod::get();
    mod->setSavedValue<bool>("fp-has-intro", has({ "startup-intro", "startup-sound" }) || !fpFullPath("intro/intro.webp").empty());
    mod->setSavedValue<bool>("fp-has-sound", has({ "menu-music", "startup-sound", "click-sound", "death-sound" }) || !fpFullPath("music/menu.mp3").empty());
    mod->setSavedValue<bool>("fp-has-video", has({ "menu-video" }));
    mod->setSavedValue<bool>("fp-has-beat", has({ "beat" }));
    mod->setSavedValue<bool>("fp-has-death-sound", has({ "death-sound" }));
    mod->setSavedValue<bool>("fp-has-death-burst", has({ "death-burst" }));
    mod->setSavedValue<bool>("fp-has-click-sound", has({ "click-sound" }));
    mod->setSavedValue<bool>("fp-has-own-icons", pj && fpBool(*pj, "own-menu-icons"));
}

class $modify(FPLoadingLayer, LoadingLayer) {
    bool init(bool refresh) {
        if (!LoadingLayer::init(refresh)) return false;

        s_squareTex.clear();
        fpRefreshBrown();
        fpUpdateFeatureFlags();
        fpCleanLogo(this);
        auto pj = fpPack();
        matjson::Value j = pj ? *pj : matjson::Value();
        if (pj && !refresh) fpStartIntro(j);

        if (pj && fpBool(j, "loading-hide-logos")) {
            std::function<void(CCNode*)> hide = [&](CCNode* n) {
                for (auto c : CCArrayExt<CCNode*>(n->getChildren())) {
                    if (isSpriteFrameName(c, "RobTopLogoBig_001.png") || isSpriteName(c, "fmodLogo.png") || isSpriteName(c, "cocos2DxLogo.png") ||
                        c->getID() == "robtop-logo" || c->getID() == "fmod-logo" || c->getID() == "cocos2d-logo") c->setVisible(false);
                    else hide(c);
                }
            };
            hide(this);
        }
        CCSprite* oldBg = nullptr;   // GD's background = game_bg_01 tinted (0,102,255)
        for (auto child : CCArrayExt<CCNode*>(this->getChildren())) {
            auto spr = typeinfo_cast<CCSprite*>(child);
            if (!spr) continue;
            auto c = spr->getColor();
            if (c.r == 0 && c.g == 102 && c.b == 255) { oldBg = spr; break; }
        }
        int minZ = 0;
        for (auto child : CCArrayExt<CCNode*>(this->getChildren())) minZ = std::min(minZ, child->getZOrder());

        // animated loading screen: same kind of shader as the menu background
        std::string shader = pj ? fpStr(j, "loading-shader") : "";
        if (!shader.empty()) {
            if (auto bg = FPBackground::create(shader)) {
                bg->setID("loading-shader"_spr);
                bg->m_isLoading = true;
                s_loadShader = shader;
                s_loadEnd = 0.f;
                fpAmbStart(j);
                if (oldBg) oldBg->setVisible(false);
                this->addChild(bg, minZ - 1);
                return true;
            }
        }

        std::string image = pj ? fpStr(j, "loading-background") : "";
        if (image.empty() && !fpFullPath("loading-bg.png").empty()) image = "loading-bg.png";
        if (!image.empty() && !fpFullPath(image).empty()) {
            if (auto bg = CCSprite::create(image.c_str())) {
                auto win = CCDirector::get()->getWinSize();
                auto sz = bg->getContentSize();
                bg->setScale(std::max(win.width / sz.width, win.height / sz.height));
                bg->setPosition(win / 2);
                bg->setID("loading-bg"_spr);
                int z = 0;
                for (auto child : CCArrayExt<CCNode*>(this->getChildren())) z = std::min(z, child->getZOrder());
                if (oldBg) oldBg->setVisible(false);
                this->addChild(bg, z - 1);
            }
        } else if (pj && oldBg) {
            if (auto col = fpColorKey(j, "loading-color")) oldBg->setColor(*col);
        }
        return true;
    }
    void updateProgress(int progress) {
        LoadingLayer::updateProgress(progress);
        // shaders can read this as "uniform float progress" (0 at the start, 1 when loaded)
        if (auto bg = typeinfo_cast<FPBackground*>(this->getChildByID("loading-shader"_spr))) {
            bg->m_progressTarget = std::clamp(progress / 100.f, 0.f, 1.f);
        }
    }
    char const* getLoadingString() {
        auto pj = fpPack();
        if (pj && pj->contains("loading-messages")) {
            auto msgs = (*pj)["loading-messages"];
            if (msgs.isArray() && msgs.size() > 0) {
                s_loadingMsg = msgs[rand() % msgs.size()].asString().unwrapOr("");
                if (!s_loadingMsg.empty()) return s_loadingMsg.c_str();
            }
        }
        return LoadingLayer::getLoadingString();
    }
};

// ---------------------------------------------------------------------------
// Main menu: own icons, background, mod reminder, social links
#include <Geode/modify/GameManager.hpp>
class $modify(FPGameManager, GameManager) {
    void fadeInMenuMusic() {
        if (auto pj = fpPack()) {
            auto music = fpMenuMusic(*pj);
            if (!music.empty()) {
                auto fm = FMODAudioEngine::get();
                if (fm && !fm->isMusicPlaying(music, 0)) fm->playMusic(music, true, 1.0f, 0);
                fpApplyPackVolume();
                return;
            }
        }
        GameManager::fadeInMenuMusic();
    }
};

#include <Geode/modify/MenuGameLayer.hpp>
#include <Geode/modify/MenuLayer.hpp>

static void fpApplyMyIcons(PlayerObject* p) {
    auto gm = GameManager::get();
    if (!p || !gm) return;
    int cube = gm->activeIconForType(IconType::Cube);
    if (p->m_isShip) {
        p->updatePlayerShipFrame(gm->activeIconForType(IconType::Ship));
        p->updatePlayerFrame(cube);
    } else if (p->m_isBall) {
        p->updatePlayerRollFrame(gm->activeIconForType(IconType::Ball));
    } else if (p->m_isBird) {
        p->updatePlayerBirdFrame(gm->activeIconForType(IconType::Ufo));
        p->updatePlayerFrame(cube);
    } else if (p->m_isDart) {
        p->updatePlayerDartFrame(gm->activeIconForType(IconType::Wave));
    } else if (p->m_isRobot) {
        p->updatePlayerRobotFrame(gm->activeIconForType(IconType::Robot));
    } else if (p->m_isSpider) {
        p->updatePlayerSpiderFrame(gm->activeIconForType(IconType::Spider));
    } else if (p->m_isSwing) {
        p->updatePlayerSwingFrame(gm->activeIconForType(IconType::Swing));
    } else {
        p->updatePlayerFrame(cube);
    }
    p->setColor(gm->colorForIdx(gm->getPlayerColor()));
    p->setSecondColor(gm->colorForIdx(gm->getPlayerColor2()));
    if (gm->getPlayerGlow()) {
        p->enableCustomGlowColor(gm->colorForIdx(gm->getPlayerGlowColor()));
        p->updateGlowColor();
    }
}

class $modify(FPMenuGameLayer, MenuGameLayer) {
    void resetPlayer() {
        MenuGameLayer::resetPlayer();
        auto pj = fpPack();
        if (pj && fpBool(*pj, "own-menu-icons") && Mod::get()->getSettingValue<bool>("own-menu-icons")) fpApplyMyIcons(m_playerObject);
    }
};

static CCMenuItemSpriteExtra* fpFindButton(CCNode* node, char const* frame, int depth = 0) {
    if (!node || depth > 6) return nullptr;
    for (auto child : CCArrayExt<CCNode*>(node->getChildren())) {
        if (auto btn = typeinfo_cast<CCMenuItemSpriteExtra*>(child)) {
            if (cocos::isSpriteFrameName(btn->getNormalImage(), frame)) return btn;
        }
        if (auto found = fpFindButton(child, frame, depth + 1)) return found;
    }
    return nullptr;
}

static bool fpOpenLink(char const* key) {
    auto pj = fpPack();
    if (!pj || !pj->contains("links")) return false;
    auto links = (*pj)["links"];
    if (!links.contains(key)) return false;
    auto url = links[key].asString();
    if (!url) return false;
    web::openLinkInBrowser(url.unwrap());
    return true;
}

// ---------------------------------------------------------------------------
// Updates: The Flame Engine isn't on the Geode index, so it checks GitHub itself.
// Once per launch (only with a Flameperfect pack applied) it looks at the latest
// release; if it's newer it asks, downloads the .geode into geode/mods, and the new
// version loads next time GD starts. "Later" asks again next launch.
static bool s_introRunning = false;
static std::optional<std::pair<std::string, std::string>> s_pendingUpdate;   // tag, download url
static std::optional<arc::TaskHandle<void>> s_updateTask;

static void fpDownloadUpdate(std::string tag, std::string url) {
    auto target = (dirs::getModsDir() / "flameperfect.flameperfect.geode").toStdPath().unwrapOr(std::filesystem::path{});
    if (target.empty()) return;
    s_updateTask = async::spawn(
        web::WebRequest().userAgent("flame-engine-updater").followRedirects(true).timeout(asp::Duration::fromSecs(60)).get(url),
        [tag, target](web::WebResponse res) {
            std::error_code ec;
            auto tmp = target;
            tmp += ".download";
            if (!res.ok() || !res.into(tmp.string())) {
                FLAlertLayer::create("The Flame Engine", "Couldn't download the update. Try again next time you open GD.", "OK")->show();
                return;
            }
            std::filesystem::rename(tmp, target, ec);
            if (ec) {
                std::filesystem::remove(tmp, ec);
                FLAlertLayer::create("The Flame Engine", "Couldn't install the update. Try again next time you open GD.", "OK")->show();
                return;
            }
            FLAlertLayer::create("The Flame Engine", fmt::format("Updated to <cy>{}</c>! Restart GD to finish.", tag), "OK")->show();
        }
    );
}

static void fpShowPendingUpdate() {
    if (!s_pendingUpdate || s_introRunning) return;
    auto [tag, url] = *s_pendingUpdate;
    s_pendingUpdate.reset();
    createQuickPopup("The Flame Engine",
        fmt::format("A new version (<cy>{}</c>) is out.\nUpdate now?", tag),
        "Later", "Update",
        [tag, url](FLAlertLayer*, bool update) {
            if (update) fpDownloadUpdate(tag, url);
        });
}

static void fpCheckForUpdate() {
    static bool s_checked = false;
    if (s_checked || !Mod::get()->getSettingValue<bool>("check-updates")) return;
    s_checked = true;
    s_updateTask = async::spawn(
        web::WebRequest()
            .userAgent("flame-engine-updater")
            .header("Accept", "application/vnd.github+json")
            .timeout(asp::Duration::fromSecs(10))
            .get("https://api.github.com/repos/flameperfect/flameperfect-mod/releases/latest"),
        [](web::WebResponse res) {
            if (!res.ok()) return;
            auto json = res.json();
            if (!json) return;
            auto tag = (*json)["tag_name"].asString().unwrapOr("");
            if (tag.empty()) return;
            auto latest = VersionInfo::parse(tag.starts_with("v") ? tag.substr(1) : tag);
            if (!latest || !(Mod::get()->getVersion() < latest.unwrap())) return;
            std::string url;
            if ((*json)["assets"].isArray()) {
                for (auto& a : (*json)["assets"]) {
                    if (a["name"].asString().unwrapOr("") == "flameperfect.flameperfect.geode") {
                        url = a["browser_download_url"].asString().unwrapOr("");
                    }
                }
            }
            if (url.empty()) return;
            s_pendingUpdate = std::make_pair(tag, url);
            fpShowPendingUpdate();
        }
    );
}

// ---------------------------------------------------------------------------
// Startup intro: plays the pack's animated .webp (+ optional sound) once, over the
// main menu, the first time it opens. Click to skip. Menu music waits until it ends.
class FPIntro : public CCLayer {
public:
    std::vector<uint8_t> m_data;
    WebPAnimDecoder* m_dec = nullptr;
    CCSprite* m_spr = nullptr;
    CCLayerColor* m_black = nullptr;
    int m_w = 0, m_h = 0;
    int m_nextTs = 0;           // ms at which the frame on screen ends
    float m_time = 0.f;
    bool m_started = false, m_done = false, m_pausedMusic = false;
    std::string m_soundPath;
    FMOD::Sound* m_sound = nullptr;
    FMOD::Channel* m_channel = nullptr;

    static FPIntro* create(std::string const& webp, std::string const& sound) {
        auto ret = new FPIntro();
        if (ret->init(webp, sound)) { ret->autorelease(); return ret; }
        delete ret;
        return nullptr;
    }
    ~FPIntro() override {
        if (m_dec) WebPAnimDecoderDelete(m_dec);
        this->resumeMusic();
        if (m_sound) {
            bool playing = false;
            if (!m_channel || m_channel->isPlaying(&playing) != FMOD_OK || !playing) m_sound->release();
        }
    }
    bool init(std::string const& webp, std::string const& sound) {
        if (!CCLayer::init()) return false;
        auto bytes = utils::file::readBinary(webp);
        if (!bytes) return false;
        m_data = bytes.unwrap();
        WebPData wd{ m_data.data(), m_data.size() };
        WebPAnimDecoderOptions opts;
        if (!WebPAnimDecoderOptionsInit(&opts)) return false;
        opts.color_mode = MODE_RGBA;
        opts.use_threads = 1;
        m_dec = WebPAnimDecoderNew(&wd, &opts);
        if (!m_dec) return false;
        WebPAnimInfo info;
        if (!WebPAnimDecoderGetInfo(m_dec, &info) || info.frame_count == 0) return false;
        m_w = (int)info.canvas_width;
        m_h = (int)info.canvas_height;
        uint8_t* buf = nullptr;
        if (!WebPAnimDecoderGetNext(m_dec, &buf, &m_nextTs)) return false;

        auto tex = new CCTexture2D();
        if (!tex->initWithData(buf, kCCTexture2DPixelFormat_RGBA8888, m_w, m_h, CCSize((float)m_w, (float)m_h))) {
            tex->release();
            return false;
        }
        tex->autorelease();

        auto win = CCDirector::get()->getWinSize();
        m_black = CCLayerColor::create({ 0, 0, 0, 255 });
        this->addChild(m_black);
        m_spr = CCSprite::createWithTexture(tex);
        auto sz = m_spr->getContentSize();
        m_spr->setScale(std::max(win.width / sz.width, win.height / sz.height));
        m_spr->setPosition(win / 2);
        this->addChild(m_spr);
        m_soundPath = sound;

        this->setID("startup-intro"_spr);
        this->setTouchEnabled(true);
        this->setTouchMode(kCCTouchesOneByOne);
        this->scheduleUpdate();
        return true;
    }
    void registerWithTouchDispatcher() override {
        CCTouchDispatcher::get()->addTargetedDelegate(this, -1000, true);
    }
    bool ccTouchBegan(CCTouch*, CCEvent*) override {
        this->finish(true);
        return true;
    }
    void resumeMusic() {
        if (!m_pausedMusic) return;
        m_pausedMusic = false;
        auto fm = FMODAudioEngine::get();
        if (fm && fm->m_backgroundMusicChannel) fm->m_backgroundMusicChannel->setPaused(false);
    }
    void start() {
        auto fm = FMODAudioEngine::get();
        if (!fm) return;
        if (fm->m_backgroundMusicChannel) {
            fm->m_backgroundMusicChannel->setPaused(true);
            m_pausedMusic = true;
        }
        if (!m_soundPath.empty() && fm->m_system && fm->m_sfxVolume > 0.f) {
            if (fm->m_system->createSound(m_soundPath.c_str(), FMOD_DEFAULT, nullptr, &m_sound) == FMOD_OK && m_sound) {
                if (fm->m_system->playSound(m_sound, nullptr, false, &m_channel) == FMOD_OK && m_channel) {
                    m_channel->setVolume(fm->m_sfxVolume * fpPackVolume());
                } else {
                    m_channel = nullptr;
                }
            }
        }
    }
    void update(float dt) override {
        if (m_done) return;
        // the first frame after loading is a long one: start the clock from the next
        if (!m_started) { m_started = true; this->start(); return; }
        m_time += std::min(dt, 0.1f);
        // keep the picture in sync with the sound
        if (m_channel) {
            bool playing = false;
            unsigned int ms = 0;
            if (m_channel->isPlaying(&playing) == FMOD_OK && playing
                && m_channel->getPosition(&ms, FMOD_TIMEUNIT_MS) == FMOD_OK) {
                m_time = ms / 1000.f;
            }
        }
        int now = (int)(m_time * 1000.f);
        uint8_t* buf = nullptr;
        while (now >= m_nextTs && WebPAnimDecoderHasMoreFrames(m_dec)) {
            int ts = 0;
            if (!WebPAnimDecoderGetNext(m_dec, &buf, &ts)) break;
            m_nextTs = ts;
        }
        if (buf) {
            ccGLBindTexture2D(m_spr->getTexture()->getName());
            glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
            glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, m_w, m_h, GL_RGBA, GL_UNSIGNED_BYTE, buf);
        }
        if (!WebPAnimDecoderHasMoreFrames(m_dec) && now >= m_nextTs) this->finish(false);
    }
    void finish(bool skipped) {
        if (m_done) return;
        m_done = true;
        this->unscheduleUpdate();
        this->setTouchEnabled(false);
        if (skipped && m_channel) m_channel->stop();
        this->resumeMusic();
        m_spr->runAction(CCFadeOut::create(0.35f));
        m_black->runAction(CCFadeOut::create(0.35f));
        s_introRunning = false;
        fpShowPendingUpdate();
        this->runAction(CCSequence::create(
            CCDelayTime::create(0.4f),
            CCRemoveSelf::create(),
            nullptr));
    }
};

static bool s_introPlayed = false;
// Startup intro: plays as soon as GD starts (over the loading screen) and keeps playing
// across the switch to the main menu, so it IS the start-up rather than coming after it.
static void fpStartIntro(matjson::Value const& j) {
    if (s_introPlayed) return;
    s_introPlayed = true;
    auto intro = fpPackAsset(j, "startup-intro", { "intro/intro.webp" });
    if (intro.empty()) {
        if (!fpStr(j, "startup-intro").empty()) log::warn("Flame Engine: intro file not found: {}", fpStr(j, "startup-intro"));
        // no animation, just a startup sound: play it once as the game opens
        auto snd = fpPackAsset(j, "startup-sound", { "intro/intro.mp3", "intro/intro.ogg", "intro/intro.wav" });
        auto fm = FMODAudioEngine::get();
        if (!snd.empty() && fm && fm->m_system && fm->m_sfxVolume > 0.f && Mod::get()->getSettingValue<bool>("play-intro")) {
            FMOD::Sound* sound = nullptr; FMOD::Channel* ch = nullptr;
            if (fm->m_system->createSound(snd.c_str(), FMOD_DEFAULT | FMOD_2D, nullptr, &sound) == FMOD_OK &&
                fm->m_system->playSound(sound, nullptr, false, &ch) == FMOD_OK && ch) {
                ch->setVolume(fm->m_sfxVolume * fpPackVolume());
                log::info("Flame Engine: startup sound playing");
            }
        }
        return;
    }
    if (!Mod::get()->getSettingValue<bool>("play-intro")) return;
    auto layer = FPIntro::create(intro, fpPackAsset(j, "startup-sound", { "intro/intro.mp3", "intro/intro.ogg", "intro/intro.wav" }));
    if (!layer) { log::warn("Flame Engine: startup intro couldn't be opened ({})", intro); return; }
    s_introRunning = true;
    Ref<FPIntro> keep = layer;
    // the overlay is drawn above every scene and survives the switch from loading to the menu
    OverlayManager::get()->addChild(keep, 100000);
    log::info("Flame Engine: startup intro playing");
}

class $modify(FPMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        s_squareTex.clear();
        fpRefreshBrown();
        fpUpdateFeatureFlags();
        auto pj = fpPack();
        if (!pj) return true;
        auto j = *pj;

        // check GitHub for a newer version (once per launch)
        fpCheckForUpdate();

        // loading ambience: night sound carries over into the menu, then fades out
        if (!fpPackAsset(j, "loading-sound-night", { "ambience/night.ogg", "ambience/night.mp3" }).empty()) {
            this->addChild(FPAmbKeeper::create());
        }

        // startup intro (normally already started on the loading screen)
        fpStartIntro(j);

        // Mod reminder: packs draw a "get the mod" banner off one of these pictures
        // (using the frame offset, so it shows in the top-right corner). With the mod
        // installed, swap in the clean picture. setDisplayFrame also resets the offset.
        fpCleanLogo(this);
        auto cleanButton = [this](char const* frame, char const* cleanFile) {
            if (fpFullPath(cleanFile).empty()) return;
            auto btn = fpFindButton(this, frame);
            if (!btn) return;
            auto clean = CCSprite::create(cleanFile);
            auto spr = typeinfo_cast<CCSprite*>(btn->getNormalImage());
            if (!clean || !spr) return;
            spr->setDisplayFrame(clean->displayFrame());
            btn->setContentSize(spr->getScaledContentSize());
            spr->setPosition(btn->getContentSize() / 2);
        };
        cleanButton("GJ_moreGamesBtn_001.png", "fp_moregames_clean.png");
        cleanButton("GJ_dailyRewardBtn_001.png", "fp_daily_clean.png");

        // background: a video (in time with the menu music) ...
        if (j.contains("logo-click")) {
            if (auto title = this->getChildByIDRecursive("main-title"); title && title->getParent()) {
                auto cfg = j["logo-click"]; float a[4] = { 0.f, 0.f, 1.f, 1.f };
                if (cfg.contains("area")) { int i = 0; for (auto& v : cfg["area"]) if (i < 4) a[i++] = (float)v.asDouble().unwrapOr(0); }
                auto sz = title->getContentSize();
                auto box = CCNode::create(); box->setContentSize(CCSize(sz.width * (a[2] - a[0]), sz.height * (a[3] - a[1])));
                auto holder = new FPLogoClick(); holder->init(); holder->autorelease(); holder->m_cfg = cfg;
                auto btn = CCMenuItemSpriteExtra::create(box, holder, menu_selector(FPLogoClick::onClick));
                btn->m_scaleMultiplier = 1.f;
                btn->setID("logo-click"_spr);
                auto menu = CCMenu::create(); menu->setPosition(0, 0); menu->setContentSize(sz); menu->ignoreAnchorPointForPosition(false);
                menu->setAnchorPoint(title->getAnchorPoint()); menu->setPosition(title->getPosition()); menu->setScale(title->getScale());
                menu->addChild(holder);
                btn->setPosition(ccp(sz.width * (a[0] + a[2]) / 2, sz.height * (a[1] + a[3]) / 2));
                menu->addChild(btn);
                title->getParent()->addChild(menu, title->getZOrder() + 1);
            }
        }
        if (j.contains("beat") && Mod::get()->getSettingValue<bool>("menu-beat")) this->addChild(FPBeat::create(this, j["beat"]));
        // keep the pack music at the "Pack sound volume" setting while on the main menu (applies live)
        if (!fpMenuMusic(j).empty()) {
            this->runAction(CCRepeatForever::create(CCSequence::create(
                CallFuncExt::create([]() { fpApplyPackVolume(); }), CCDelayTime::create(0.25f), nullptr)));
        }
        if (auto vid = fpStr(j, "menu-video"); !vid.empty() && m_menuGameLayer && Mod::get()->getSettingValue<bool>("menu-video")) {
            if (auto v = FPVideoBG::create(vid, fpMenuMusic(j))) {
                auto mgl = m_menuGameLayer;
                int z = 0;
                for (auto child : CCArrayExt<CCNode*>(mgl->getChildren())) z = std::min(z, child->getZOrder());
                mgl->addChild(v, z - 1);
                if (mgl->m_backgroundSprite) mgl->m_backgroundSprite->setVisible(false);
                if (fpBool(j, "menu-hide-ground") && mgl->m_groundLayer) mgl->m_groundLayer->setVisible(false);
                Ref<MenuLayer> self = this;
                Loader::get()->queueInMainThread([self]() { if (self->m_menuGameLayer) self->m_menuGameLayer->setVisible(true); });
                return true;
            }
        }
        // ... or a shader
        auto shader = fpStr(j, "menu-shader");
        static bool s_handedOff = false;
        bool handoff = false;   // the menu always shows its own (night) scene
        s_handedOff = true;
        if (!shader.empty() && m_menuGameLayer) {
            if (auto bg = FPBackground::create(handoff ? s_loadShader : shader)) {
                if (handoff) {
                    bg->m_handoff = true;
                    bg->m_handFrom = s_loadEnd;
                    bg->m_progress = s_loadEnd;
                    s_handoffActive = true;
                }
                auto mgl = m_menuGameLayer;
                int z = 0;
                for (auto child : CCArrayExt<CCNode*>(mgl->getChildren())) z = std::min(z, child->getZOrder());
                mgl->addChild(bg, z - 1);
                if (mgl->m_backgroundSprite) mgl->m_backgroundSprite->setVisible(false);
                if (fpBool(j, "menu-hide-ground") && mgl->m_groundLayer) mgl->m_groundLayer->setVisible(false);
                // if Menu Shaders is still installed it hides this layer - keep ours visible
                Ref<MenuLayer> self = this;
                Loader::get()->queueInMainThread([self]() {
                    if (self->m_menuGameLayer) self->m_menuGameLayer->setVisible(true);
                });
            }
        }
        return true;
    }
    void onFacebook(CCObject* s) { if (!fpOpenLink("facebook")) MenuLayer::onFacebook(s); }
    void onTwitter(CCObject* s)  { if (!fpOpenLink("twitter"))  MenuLayer::onTwitter(s); }
    void onYouTube(CCObject* s)  { if (!fpOpenLink("youtube"))  MenuLayer::onYouTube(s); }
    void onTwitch(CCObject* s)   { if (!fpOpenLink("twitch"))   MenuLayer::onTwitch(s); }
    void onDiscord(CCObject* s)  { if (!fpOpenLink("discord"))  MenuLayer::onDiscord(s); }
    void onRobTop(CCObject* s)   { if (!fpOpenLink("robtop"))   MenuLayer::onRobTop(s); }
};

// ---------------------------------------------------------------------------
// Other menus: pack background behind every menu that uses GJ_gradientBG,
// plus node recolours (e.g. Integrated Demonlist's brown search bar)
#include <Geode/modify/CCLayer.hpp>
#include <Geode/modify/CustomListView.hpp>
#include <Geode/modify/GJListLayer.hpp>
#include <Geode/modify/GJCommentListLayer.hpp>
#include <Geode/modify/ProfilePage.hpp>

// "node-colors": recolour nodes by their node ID (other mods' things, search boxes, ...)
static void fpApplyNodeColors(CCNode* root) {
    auto pj = fpPack();
    if (!root || !pj || !pj->contains("node-colors")) return;
    for (auto& item : (*pj)["node-colors"]) {
        auto key = item.getKey();
        if (!key) continue;
        auto node = root->getChildByIDRecursive(*key);
        if (!node) continue;
        auto rgba = typeinfo_cast<CCRGBAProtocol*>(node);
        auto col = fpColor(item);
        if (rgba && col) rgba->setColor(*col);
    }
}

// "list-colors": GD's brown list panels and rows, in the pack's colours.
static std::optional<ccColor3B> fpListColor(char const* key) {
    auto pj = fpPack();
    if (!key || !pj || !pj->contains("list-colors")) return std::nullopt;
    auto lc = (*pj)["list-colors"];
    if (!lc.contains(key)) return std::nullopt;
    return fpColor(lc[key]);
}
static void fpColorCell(TableViewCell* cell) {
    if (!cell || !cell->m_backgroundLayer) return;
    auto c = cell->m_backgroundLayer->getColor();
    auto is = [&](int r, int g, int b) { return c.r == r && c.g == g && c.b == b; };
    bool comment = typeinfo_cast<CommentCell*>(cell) != nullptr;
    char const* row = nullptr;
    char const* box = nullptr;
    if (is(161, 88, 44))      { row = comment ? "comment-cell-odd" : "list-cell-odd";   box = comment ? "comment-cell-box-odd" : nullptr; }
    else if (is(194, 114, 62)) { row = comment ? "comment-cell-even" : "list-cell-even"; box = comment ? "comment-cell-box-even" : nullptr; }
    else if (comment && is(156, 85, 42)) row = "comment-cell-small-odd";
    else if (comment && is(144, 79, 39)) row = "comment-cell-small-even";
    else if (is(230, 150, 10)) row = "list-cell-selected";
    if (!row) return;
    if (auto col = fpListColor(row)) cell->m_backgroundLayer->setColor(*col);
    if (box) {
        if (auto col = fpListColor(box)) {
            if (auto rgba = typeinfo_cast<CCRGBAProtocol*>(cell->getChildByIDRecursive("background"))) rgba->setColor(*col);
        }
    }
}

class $modify(FPCustomListView, CustomListView) {
    void setupList(float y) {
        CustomListView::setupList(y);
        if (!m_tableView || !m_tableView->m_cellArray) return;
        for (auto cell : CCArrayExt<TableViewCell*>(m_tableView->m_cellArray)) fpColorCell(cell);
    }
};

class $modify(FPGJListLayer, GJListLayer) {
    bool init(BoomListView* list, char const* title, ccColor4B color, float w, float h, int type) {
        if (!GJListLayer::init(list, title, color, w, h, type)) return false;
        auto c = this->getColor();
        if (c.r == 191 && c.g == 114 && c.b == 62) {
            if (auto col = fpListColor("list-bg")) this->setColor(*col);
        }
        return true;
    }
};

class $modify(FPGJCommentListLayer, GJCommentListLayer) {
    bool init(BoomListView* list, char const* title, ccColor4B color, float w, float h, bool blueBorder) {
        if (!GJCommentListLayer::init(list, title, color, w, h, blueBorder)) return false;
        auto c = this->getColor();
        if (c.r == 191 && c.g == 114 && c.b == 62) {
            if (auto col = fpListColor("comment-list-bg")) this->setColor(*col);
        }
        // a smooth rounded frame instead of GD's four border pieces
        if (auto pj = fpPack()) {
            auto file = fpStr(*pj, "comment-frame");
            if (!file.empty() && !fpFullPath(file).empty()) {
                CCRect box; bool any = false;
                for (auto ch : CCArrayExt<CCNode*>(this->getChildren())) {
                    auto spr = typeinfo_cast<CCSprite*>(ch);
                    if (!spr) continue;
                    if (!(isSpriteFrameName(spr, "GJ_commentTop_001.png") || isSpriteFrameName(spr, "GJ_commentSide_001.png") ||
                          isSpriteFrameName(spr, "GJ_commentTop2_001.png") || isSpriteFrameName(spr, "GJ_commentSide2_001.png"))) continue;
                    auto bb = spr->boundingBox();
                    if (!any) { box = bb; any = true; }
                    else {
                        float x0 = std::min(box.getMinX(), bb.getMinX()), y0 = std::min(box.getMinY(), bb.getMinY());
                        float x1 = std::max(box.getMaxX(), bb.getMaxX()), y1 = std::max(box.getMaxY(), bb.getMaxY());
                        box = CCRect(x0, y0, x1 - x0, y1 - y0);
                    }
                    spr->setVisible(false);
                }
                if (any) {
                    float in = 16.f;
                    if (pj->contains("comment-frame-inset")) in = (float)(*pj)["comment-frame-inset"].asDouble().unwrapOr(16.0);
                    auto tmp = CCSprite::create(file.c_str());
                    if (tmp) {
                        auto ts = tmp->getContentSize();
                        auto frame = CCScale9Sprite::create(file.c_str(), CCRect(0, 0, ts.width, ts.height), CCRect(in, in, ts.width - 2 * in, ts.height - 2 * in));
                        if (frame) {
                            frame->setContentSize(box.size);
                            frame->setAnchorPoint(ccp(0, 0));
                            frame->setPosition(box.origin);
                            frame->setID("comment-frame"_spr);
                            this->addChild(frame, 10);
                        }
                    }
                }
            }
        }
        return true;
    }
};

// profiles fill in after they download, so colour them again once loaded
class $modify(FPProfilePage, ProfilePage) {
    void loadPageFromUserInfo(GJUserScore* score) {
        ProfilePage::loadPageFromUserInfo(score);
        fpApplyNodeColors(this);
    }
};

// Other mods' menus build GD-style brown panels themselves (a brown CCLayerColor list background,
// brown search bars) without going through GD's list classes: recolour those by colour too.
// a colour the pack already chose for a list (so it is never recoloured again)
static bool fpIsPackListColor(ccColor3B c) {
    for (auto k : { "list-bg", "list-cell-odd", "list-cell-even", "list-cell-selected", "comment-list-bg", "comment-cell-odd", "comment-cell-even",
                    "comment-cell-box-odd", "comment-cell-box-even", "comment-cell-small-odd", "comment-cell-small-even" }) {
        if (auto col = fpListColor(k); col && col->r == c.r && col->g == c.g && col->b == c.b) return true;
    }
    return false;
}
static void fpRebrownTree(CCNode* node, int depth = 0) {
    if (!node || depth > 8) return;
    // each panel is recoloured once: our own colours are brown too, so a second pass would keep darkening them
    bool done = node->getUserObject("fp-rebrowned"_spr) != nullptr;
    if (done) { for (auto child : CCArrayExt<CCNode*>(node->getChildren())) fpRebrownTree(child, depth + 1); return; }
    auto mark = [](CCNode* n) { n->setUserObject("fp-rebrowned"_spr, CCNode::create()); };
    if (auto lc = typeinfo_cast<CCLayerColor*>(node)) {
        if (auto c0 = lc->getColor(); c0.r == 191 && c0.g == 114 && c0.b == 62 || c0.r == 161 && c0.g == 88 && c0.b == 44 ||
            c0.r == 194 && c0.g == 114 && c0.b == 62 || fpIsBrown(c0)) mark(lc);
        auto c = lc->getColor();
        if (c.r == 191 && c.g == 114 && c.b == 62) { if (auto col = fpListColor("list-bg")) lc->setColor(*col); }
        else if (c.r == 161 && c.g == 88 && c.b == 44) { if (auto col = fpListColor("list-cell-odd")) lc->setColor(*col); }
        else if (c.r == 194 && c.g == 114 && c.b == 62) { if (auto col = fpListColor("list-cell-even")) lc->setColor(*col); }
        else if (fpIsBrown(c) && !fpIsPackListColor(c)) {
            // other brown panels mods draw themselves: the pack's list colour, kept as light/dark as the original
            if (auto col = fpListColor("list-bg")) {
                auto lum = [](ccColor3B x) { return 0.30f * x.r + 0.59f * x.g + 0.11f * x.b; };
                float k = std::clamp(lum(c) / lum({ 191, 114, 62 }), 0.3f, 1.3f);
                auto ch = [&](GLubyte v) { return (GLubyte)std::clamp((int)(v * k + 0.5f), 0, 255); };
                lc->setColor(ccColor3B{ ch(col->r), ch(col->g), ch(col->b) });
            }
        }
    } else if (s_brownTo && !typeinfo_cast<CCLabelBMFont*>(node)) {
        if (auto rgba = typeinfo_cast<CCRGBAProtocol*>(node)) {
            auto c = rgba->getColor();
            bool square = false;
            if (auto spr = typeinfo_cast<CCSprite*>(node)) square = fpIsSquareTexture(spr->getTexture());
            else if (typeinfo_cast<CCScale9Sprite*>(node)) square = true;
            if (square && fpIsBrown(c) && !fpIsPackListColor(c) && !(c.r == s_brownTo->r && c.g == s_brownTo->g && c.b == s_brownTo->b)) {
                mark(node);
                auto lum = [](ccColor3B x) { return 0.30f * x.r + 0.59f * x.g + 0.11f * x.b; };
                float k = std::clamp(lum(c) / lum({ 130, 64, 32 }), 0.2f, 1.0f);
                auto ch = [&](GLubyte v) { return (GLubyte)std::clamp((int)(v * k + 0.5f), 0, 255); };
                rgba->setColor(ccColor3B{ ch(s_brownTo->r), ch(s_brownTo->g), ch(s_brownTo->b) });
            }
        }
    }
    for (auto child : CCArrayExt<CCNode*>(node->getChildren())) fpRebrownTree(child, depth + 1);
}

class $modify(FPLayer, CCLayer) {
    void fpRebrownTick(float) { fpRebrownTree(this); }
    void onEnter() {
        CCLayer::onEnter();
        auto pj = fpPack();
        if (!pj) return;
        auto j = *pj;
        if (typeinfo_cast<CCScene*>(this->getParent()) && !typeinfo_cast<GJBaseGameLayer*>(this)) {
            fpRebrownTree(this);
            // lists fill in after they download: check again a few times
            this->schedule(schedule_selector(FPLayer::fpRebrownTick), 0.5f, 6, 0.3f);
        }

        fpApplyNodeColors(this);

        // "hide-nodes": ["SecretRewardsLayer/floor", ...] hides that node on that menu
        if (j.contains("hide-nodes") && j["hide-nodes"].isArray()) {
            std::string cls = std::string(getObjectName(this));
            if (auto p = cls.rfind("::"); p != std::string::npos) cls = cls.substr(p + 2);
            for (auto& item : j["hide-nodes"]) {
                auto entry = item.asString().unwrapOr("");
                auto slash = entry.find('/');
                if (slash == std::string::npos || entry.substr(0, slash) != cls) continue;
                if (auto node = this->getChildByIDRecursive(entry.substr(slash + 1))) node->setVisible(false);
            }
        }
        if (typeinfo_cast<CCScene*>(this->getParent()) && fpBool(j, "debug-layout")) {
            fpDumpTree(this, std::string(getObjectName(this)).c_str());
        }

        // GD's blue menu background tint (when the pack shader isn't drawn there)
        if (auto col = fpColorKey(j, "background-color")) {
            if (auto bg = typeinfo_cast<CCSprite*>(this->getChildByID("background"))) {
                auto c = bg->getColor();
                if (c.r == 0 && c.g == 102 && c.b == 255) bg->setColor(*col);
            }
        }

        if (fpBool(j, "all-menus") && !typeinfo_cast<MenuLayer*>(this) && !this->getChildByID("background"_spr)) {
            auto shader = fpStr(j, "menu-shader");
            if (shader.empty()) return;
            for (auto child : CCArrayExt<CCNode*>(this->getChildren())) {
                auto spr = typeinfo_cast<CCSprite*>(child);
                if (!spr || !cocos::isSpriteName(spr, "GJ_gradientBG.png")) continue;
                if (auto bg = FPBackground::create(shader)) {
                    this->addChild(bg, spr->getZOrder() - 1);
                    spr->setVisible(false);
                }
                fpDumpTree(this, std::string(getObjectName(this)).c_str());
                break;
            }
        }

        // other mods' menus (e.g. BetterInfo) draw their own full-screen picture instead of
        // GJ_gradientBG: replace the lowest full-screen sprite on top-level menu layers too
        if (fpBool(j, "all-menus") && !this->getChildByID("background"_spr)
            && typeinfo_cast<CCScene*>(this->getParent())
            && !typeinfo_cast<MenuLayer*>(this) && !typeinfo_cast<GJBaseGameLayer*>(this)
            && !typeinfo_cast<LoadingLayer*>(this) && !typeinfo_cast<FLAlertLayer*>(this)) {
            auto shader = fpStr(j, "menu-shader");
            auto win = CCDirector::get()->getWinSize();
            CCSprite* full = nullptr;
            for (auto child : CCArrayExt<CCNode*>(this->getChildren())) {
                auto spr = typeinfo_cast<CCSprite*>(child);
                if (!spr || !spr->isVisible()) continue;
                auto box = spr->boundingBox();
                if (box.size.width < win.width * 0.9f || box.size.height < win.height * 0.9f) continue;
                // only GD's own level backgrounds (game_bg_XX), so special art (shops, vaults) stays
                if (fpTextureName(spr->getTexture()).find("game_bg_") == std::string::npos) continue;
                if (!full || spr->getZOrder() < full->getZOrder()) full = spr;
            }
            if (full && !shader.empty()) {
                if (auto bg = FPBackground::create(shader)) {
                    this->addChild(bg, full->getZOrder() - 1);
                    full->setVisible(false);
                }
                fpDumpTree(this, std::string(getObjectName(this)).c_str());
            }
        }

        // menus that got the pack background: also hide their ground strip
        // (e.g. the coloured floor under the main levels), so the background shows to the bottom
        if (fpBool(j, "menu-hide-ground") && this->getChildByID("background"_spr)) {
            for (auto child : CCArrayExt<CCNode*>(this->getChildren())) {
                if (typeinfo_cast<GJGroundLayer*>(child)) child->setVisible(false);
            }
        }
    }
};

// ---------------------------------------------------------------------------
// LEVEL COMPLETE! flies into the end-screen popup
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/EndLevelLayer.hpp>

static CCSprite* fpFindComplete(CCNode* node, int depth = 0) {
    if (!node || depth > 7) return nullptr;
    for (auto child : CCArrayExt<CCNode*>(node->getChildren())) {
        if (auto spr = typeinfo_cast<CCSprite*>(child)) {
            if (cocos::isSpriteFrameName(spr, "GJ_levelComplete_001.png")) return spr;
        }
        if (auto found = fpFindComplete(child, depth + 1)) return found;
    }
    return nullptr;
}

static Ref<CCSprite> s_completeText = nullptr;

class $modify(FPPlayLayer, PlayLayer) {
    void togglePracticeMode(bool practice) {
        if (Mod::get()->getSettingValue<bool>("practice-music-sync")) this->m_practiceMusicSync = true;
        PlayLayer::togglePracticeMode(practice);
    }

    void showCompleteText() {
        s_completeText = nullptr;
        PlayLayer::showCompleteText();
        auto pj = fpPack();
        if (pj && fpBool(*pj, "level-complete-flyin")) s_completeText = fpFindComplete(this);
    }
    void resetLevel() {
        s_completeText = nullptr;
        if (Mod::get()->getSettingValue<bool>("practice-music-sync")) this->m_practiceMusicSync = true;
        PlayLayer::resetLevel();
    }
    void onQuit() { s_completeText = nullptr; PlayLayer::onQuit(); }
};

static float fpWorldScale(CCNode* n) {
    float s = 1.f;
    for (auto p = n; p; p = p->getParent()) s *= p->getScale();
    return s;
}

class FPFlyNode : public CCNode {
public:
    Ref<CCSprite> m_fly;
    Ref<CCSprite> m_title;
    CCPoint m_startPos;
    float m_startScale = 1.f;
    float m_time = 0.f;
    float m_duration = 0.65f;

    static FPFlyNode* create(CCSprite* fly, CCSprite* title) {
        auto ret = new FPFlyNode();
        ret->m_fly = fly;
        ret->m_title = title;
        ret->init();
        ret->autorelease();
        return ret;
    }
    bool init() override {
        if (!CCNode::init()) return false;
        m_startPos = m_fly->getParent()->convertToWorldSpace(m_fly->getPosition());
        m_startScale = fpWorldScale(m_fly);
        m_fly->stopAllActions();
        m_fly->retain();
        m_fly->removeFromParentAndCleanup(false);
        m_fly->setPosition(m_startPos);
        m_fly->setScale(m_startScale);
        m_fly->setOpacity(255);
        m_fly->setVisible(true);
        this->addChild(m_fly);
        m_fly->release();
        m_title->setOpacity(0);
        this->scheduleUpdate();
        return true;
    }
    void update(float dt) override {
        m_time += dt;
        float t = std::min(m_time / m_duration, 1.f);
        float e = 1.f - (1.f - t) * (1.f - t) * (1.f - t);
        if (!m_title || !m_title->getParent()) { this->removeFromParent(); return; }
        CCPoint target = m_title->getParent()->convertToWorldSpace(m_title->getPosition());
        float targetScale = fpWorldScale(m_title);
        m_fly->setPosition(m_startPos + (target - m_startPos) * e);
        m_fly->setScale(m_startScale + (targetScale - m_startScale) * e);
        if (t >= 1.f) {
            m_title->setOpacity(255);
            this->unscheduleUpdate();
            this->removeFromParent();
        }
    }
};

// custom icons either side of the LEVEL COMPLETE title (pack key "end-screen-icons")
static void fpAddEndIcons(CCNode* root) {
    auto pj = fpPack();
    if (!pj || !pj->contains("end-screen-icons")) return;
    auto list = (*pj)["end-screen-icons"];
    if (!list.isArray() || list.size() == 0) return;
    CCSprite* title = fpFindComplete(root);
    if (!title) title = typeinfo_cast<CCSprite*>(root->getChildByIDRecursive("level-complete-text"));
    if (!title) title = typeinfo_cast<CCSprite*>(root->getChildByIDRecursive("complete-message"));
    if (!title || !title->getParent()) {
        static bool logged = false;
        if (!logged) {
            logged = true;
            log::warn("Flameperfect: end-screen-icons: LEVEL COMPLETE title not found. Children:");
            std::function<void(CCNode*, int)> dump = [&](CCNode* n, int d) {
                for (auto c : CCArrayExt<CCNode*>(n->getChildren())) {
                    auto spr = typeinfo_cast<CCSprite*>(c);
                    log::warn("{}{} id='{}' pos=({:.0f},{:.0f}) size=({:.0f},{:.0f}){}", std::string(d * 2, ' '),
                        getObjectName(c), c->getID(), c->getPositionX(), c->getPositionY(),
                        c->getScaledContentSize().width, c->getScaledContentSize().height,
                        spr ? " [sprite]" : "");
                    if (d < 3) dump(c, d + 1);
                }
            };
            dump(root, 0);
        }
        return;
    }
    auto parent = title->getParent();
    if (parent->getChildByID("end-icon-left"_spr)) return;

    auto titleSize = title->getScaledContentSize();
    auto pop = [](CCSprite* icon, float scale, float delay) {
        icon->setScale(0.f);
        icon->runAction(CCSequence::create(
            CCDelayTime::create(delay),
            CCEaseBackOut::create(CCScaleTo::create(0.35f, scale)),
            nullptr
        ));
    };

    if (list.size() == 1) {
        // one icon: attached to the front of the title, same height as the text;
        // the title shifts right so the pair stays centred in the popup
        auto file = list[0].asString().unwrapOr("");
        if (file.empty() || fpFullPath(file).empty()) return;
        auto icon = CCSprite::create(file.c_str());
        if (!icon) return;
        float h = titleSize.height * 0.95f;
        float scale = h / std::max(1.f, icon->getContentSize().height);
        float w = icon->getContentSize().width * scale;
        float gap = 4.f;
        auto centre = title->getPosition();
        title->setPositionX(centre.x + (w + gap) / 2);
        icon->setPosition(ccp(centre.x - (titleSize.width + gap) / 2, centre.y));
        icon->setID("end-icon-left"_spr);
        parent->addChild(icon, title->getZOrder());
        pop(icon, scale, 0.15f);
        return;
    }

    // two icons: one either side of the title, bobbing gently
    for (int i = 0; i < 2; i++) {
        auto file = list[i].asString().unwrapOr("");
        if (file.empty() || fpFullPath(file).empty()) continue;
        auto icon = CCSprite::create(file.c_str());
        if (!icon) continue;
        float target = titleSize.height;
        float scale = target / std::max(1.f, icon->getContentSize().height);
        float side = i == 0 ? -1.f : 1.f;
        icon->setPosition(title->getPosition() + ccp(side * (titleSize.width / 2 + target / 2 + 6.f), 0));
        icon->setID(i == 0 ? "end-icon-left"_spr : "end-icon-right"_spr);
        parent->addChild(icon, title->getZOrder());
        pop(icon, scale, 0.15f + 0.1f * i);
        float dy = i == 0 ? 3.f : -3.f;
        icon->runAction(CCRepeatForever::create(CCSequence::create(
            CCEaseSineInOut::create(CCMoveBy::create(0.9f, ccp(0, dy))),
            CCEaseSineInOut::create(CCMoveBy::create(0.9f, ccp(0, -dy))),
            nullptr
        )));
    }
}

// log a layer's node tree once (used to plan pack designs for popups)
static void fpDumpTree(CCNode* root, char const* label) {
    static std::set<std::string> done;
    if (!root || done.count(label)) return;
    auto pj = fpPack();
    if (!pj || !fpBool(*pj, "debug-layout")) return;
    done.insert(label);
    log::info("Flameperfect layout dump: {}", label);
    std::function<void(CCNode*, int)> dump = [&](CCNode* n, int d) {
        for (auto c : CCArrayExt<CCNode*>(n->getChildren())) {
            auto spr = typeinfo_cast<CCSprite*>(c);
            auto tex = spr ? fpTextureName(spr->getTexture()) : std::string();
            auto slash = tex.find_last_of("/\\");
            if (slash != std::string::npos) tex = tex.substr(slash + 1);
            log::info("{}{} id='{}' z={} pos=({:.0f},{:.0f}) size=({:.0f},{:.0f}) col=({},{},{}) {}", std::string(d * 2, ' '),
                getObjectName(c), c->getID(), c->getZOrder(), c->getPositionX(), c->getPositionY(),
                c->getScaledContentSize().width, c->getScaledContentSize().height,
                typeinfo_cast<CCRGBAProtocol*>(c) ? (int)typeinfo_cast<CCRGBAProtocol*>(c)->getColor().r : -1,
                typeinfo_cast<CCRGBAProtocol*>(c) ? (int)typeinfo_cast<CCRGBAProtocol*>(c)->getColor().g : -1,
                typeinfo_cast<CCRGBAProtocol*>(c) ? (int)typeinfo_cast<CCRGBAProtocol*>(c)->getColor().b : -1,
                tex);
            if (d < 8) dump(c, d + 1);
        }
    };
    dump(root, 1);
}

// bubbles rising through the end-screen popup when it opens (pack key "end-screen-bubbles")
static void fpEndBubbles(CCNode* root) {
    auto pj = fpPack();
    if (!pj) return;
    auto file = fpStr(*pj, "end-screen-bubbles");
    if (file.empty() || fpFullPath(file).empty() || root->getChildByID("bubbles"_spr)) return;
    auto holder = CCNode::create();
    holder->setID("bubbles"_spr);
    root->addChild(holder, 100);
    auto win = CCDirector::get()->getWinSize();
    for (int i = 0; i < 26; i++) {
        auto b = CCSprite::create(file.c_str());
        if (!b) return;
        float r = (float)rand() / RAND_MAX;
        float scale = 0.25f + 0.55f * ((float)rand() / RAND_MAX);
        float x = win.width / 2 + (r - 0.5f) * 360.f;
        float y = win.height / 2 - 120.f - 20.f * ((float)rand() / RAND_MAX);
        float rise = 150.f + 130.f * ((float)rand() / RAND_MAX);
        float time = 1.3f + 1.0f * ((float)rand() / RAND_MAX);
        float delay = 0.25f + 0.6f * ((float)rand() / RAND_MAX);
        b->setPosition(ccp(x, y));
        b->setScale(scale);
        b->setOpacity(0);
        holder->addChild(b);
        float wob = (rand() % 2 ? 1.f : -1.f) * (6.f + 6.f * r);
        b->runAction(CCSequence::create(
            CCDelayTime::create(delay),
            CCSpawn::create(
                CCFadeTo::create(0.15f, 220),
                CCEaseSineOut::create(CCMoveBy::create(time, ccp(0, rise))),
                CCSequence::create(CCMoveBy::create(time / 3, ccp(wob, 0)), CCMoveBy::create(time / 3, ccp(-2 * wob, 0)), CCMoveBy::create(time / 3, ccp(wob, 0)), nullptr),
                CCSequence::create(CCDelayTime::create(time * 0.6f), CCFadeOut::create(time * 0.4f), nullptr),
                nullptr
            ),
            CCRemoveSelf::create(),
            nullptr
        ));
    }
}

// tint a popup's dark panel (keeps its see-through opacity)
static void fpTint(CCNode* root, char const* id, char const* key) {
    auto pj = fpPack();
    if (!pj || !root) return;
    auto col = fpColorKey(*pj, key);
    if (!col) return;
    if (auto node = typeinfo_cast<CCRGBAProtocol*>(root->getChildByIDRecursive(id))) node->setColor(*col);
}

// a slow, endless stream of bubbles (pause menu). When given a panel node they rise inside that panel
// only (and hide with it), otherwise across the whole screen.
static void fpBubbleStream(CCNode* root, std::string const& file, float minScale = 0.25f, float scaleRange = 0.45f) {
    if (!root || file.empty() || fpFullPath(file).empty() || root->getChildByID("bubble-stream"_spr)) return;
    auto holder = CCNode::create();
    holder->setID("bubble-stream"_spr);
    auto area = root->getContentSize();
    bool panel = area.width > 1.f && area.height > 1.f && !typeinfo_cast<CCLayer*>(root);
    if (!panel) area = CCDirector::get()->getWinSize();
    root->addChild(holder, panel ? 1 : -1);
    auto spawn = [holder, file, area, panel, minScale, scaleRange]() {
        auto b = CCSprite::create(file.c_str());
        if (!b) return;
        float r = (float)rand() / RAND_MAX;
        float scale = minScale + scaleRange * ((float)rand() / RAND_MAX);
        float time = 5.f + 4.f * ((float)rand() / RAND_MAX);
        float inset = panel ? 0.10f : 0.08f;
        float h = b->getContentSize().height * scale;
        b->setPosition(ccp(area.width * (inset + (1.f - 2.f * inset) * r), panel ? h * 0.6f : -10.f));
        b->setScale(scale);
        b->setOpacity(0);
        holder->addChild(b);
        float wob = (rand() % 2 ? 1.f : -1.f) * (5.f + 8.f * r);
        float rise = panel ? area.height - h * 1.2f : area.height + 20.f;
        b->runAction(CCSpawn::create(
            CCSequence::create(CCFadeTo::create(0.6f, 160), CCDelayTime::create(std::max(0.f, time - 1.8f)), CCFadeOut::create(1.2f), nullptr),
            CCMoveBy::create(time, ccp(0, rise)),
            CCRepeat::create(CCSequence::create(CCMoveBy::create(0.8f, ccp(wob, 0)), CCMoveBy::create(0.8f, ccp(-wob, 0)), nullptr), (unsigned)(time / 1.6f)),
            nullptr
        ));
        b->runAction(CCSequence::create(CCDelayTime::create(time), CCRemoveSelf::create(), nullptr));
    };
    holder->runAction(CCRepeatForever::create(CCSequence::create(
        CallFuncExt::create(spawn), CCDelayTime::create(0.55f), nullptr
    )));
}

// a node another mod added (its ID has a mod prefix like "absolllute.megahack/...")
static bool fpModNode(CCNode* n) {
    auto id = n->getID();
    return id.find('/') != std::string::npos || id.find('.') != std::string::npos;
}
// a picture filling the end-screen panel, clipped to it, behind the text and buttons
static void fpHideEndMessage(EndLevelLayer* self) {
    auto pj = fpPack();
    if (!pj || !fpBool(*pj, "end-screen-hide-message")) return;
    CCNode* root = self->m_mainLayer ? (CCNode*)self->m_mainLayer : (CCNode*)self;
    for (auto id : { "end-text", "complete-message", "end-message" })
        if (auto n = root->getChildByIDRecursive(id); n && !typeinfo_cast<CCSprite*>(n)) n->setVisible(false);
    // fallback: the message is a lone text line ending in ! / . / ? (stats all have a ':')
    std::function<void(CCNode*, int)> walk = [&](CCNode* n, int d) {
        for (auto c : CCArrayExt<CCNode*>(n->getChildren())) {
            if (auto l = typeinfo_cast<CCLabelBMFont*>(c)) {
                std::string t = l->getString() ? l->getString() : "";
                int letters = 0;
                for (unsigned char ch : t) if (std::isalpha(ch)) letters++;
                // only real words ("Awesome!", "Not bad!") - never other mods' dots or tiny markers
                // (Mega Hack's cheat indicator sits next to its version label)
                if (letters >= 3 && !fpModNode(c) && t.find(':') == std::string::npos &&
                    (t.back() == '!' || t.back() == '.' || t.back() == '?')) l->setVisible(false);
            } else if (typeinfo_cast<TextArea*>(c)) {
                if (!fpModNode(c)) c->setVisible(false);
            } else if (d < 3) walk(c, d + 1);
        }
    };
    walk(root, 0);
}

static void fpEndImage(EndLevelLayer* self) {
    auto pj = fpPack();
    if (!pj) return;
    auto file = fpStr(*pj, "end-screen-image");
    if (file.empty() || fpFullPath(file).empty()) return;
    CCNode* panel = self->m_listLayer;                  // the pink panel itself
    if (!panel || panel->getChildByID("end-image"_spr)) return;
    auto pic = CCSprite::create(file.c_str());
    if (!pic) return;
    auto box = panel->getContentSize();
    auto stencil = CCLayerColor::create(ccc4(255, 255, 255, 255), box.width, box.height);
    auto clip = CCClippingNode::create(stencil);
    clip->setID("end-image"_spr);
    clip->setContentSize(box);
    clip->setPosition(ccp(0, 0));
    auto ps = pic->getContentSize();
    pic->setScale(std::max(box.width / ps.width, box.height / ps.height));
    pic->setPosition(ccp(box.width / 2.f, box.height / 2.f));
    int op = 170;
    if (pj->contains("end-screen-image-opacity")) op = (int)std::clamp<int64_t>((*pj)["end-screen-image-opacity"].asInt().unwrapOr(170), 0, 255);
    pic->setOpacity(0);
    pic->runAction(CCFadeTo::create(0.5f, (GLubyte)op));
    clip->addChild(pic);
    // everything else in the panel (borders, text, other mods' bits like Mega Hack's cheat dot) stays on top
    Ref<CCNode> pr = panel; Ref<CCNode> cr = clip;
    auto lift = [pr, cr]() {
        for (auto c : CCArrayExt<CCNode*>(pr->getChildren())) if (c != cr && c->getZOrder() < 1) pr->reorderChild(c, 1);
    };
    lift();
    panel->addChild(clip, 0);                           // above the panel colour, under its borders
    // mods that add to the panel a moment later get lifted too
    clip->runAction(CCSequence::create(CCDelayTime::create(0.05f), CallFuncExt::create(lift),
                                       CCDelayTime::create(0.5f), CallFuncExt::create(lift), nullptr));
}

class $modify(FPEndLevelLayer, EndLevelLayer) {
    void customSetup() {
        EndLevelLayer::customSetup();
        // the popup is fully built after customSetup; add the icons on the next frame
        Ref<EndLevelLayer> self = this;
        Loader::get()->queueInMainThread([self]() {
            fpAddEndIcons(self->m_mainLayer ? (CCNode*)self->m_mainLayer : (CCNode*)self.data());
            fpTint(self.data(), "background", "end-screen-color");
            fpEndImage(self.data());
            fpHideEndMessage(self.data());
            fpDumpTree(self.data(), "EndLevelLayer");
        });
    }
    void showLayer(bool instant) {
        EndLevelLayer::showLayer(instant);
        fpAddEndIcons(this->m_mainLayer ? (CCNode*)this->m_mainLayer : (CCNode*)this);
        fpEndBubbles(this);
        fpHideEndMessage(this);
        if (auto pj = fpPack(); pj && pj->contains("end-screen-burst")) fpBurst(this, CCPointZero, (*pj)["end-screen-burst"], true);
        if (auto pj = fpPack(); pj && fpBool(*pj, "end-screen-stream"))
            fpBubbleStream(this, fpStr(*pj, "end-screen-bubbles"));
        if (!s_completeText || !s_completeText->getParent()) return;
        auto title = fpFindComplete(this->m_mainLayer ? (CCNode*)this->m_mainLayer : (CCNode*)this);
        if (!title) return;
        auto scene = CCDirector::get()->getRunningScene();
        if (!scene) return;
        scene->addChild(FPFlyNode::create(s_completeText, title), 10000);
        s_completeText = nullptr;
    }
};

#include <Geode/modify/PauseLayer.hpp>
class $modify(FPPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        Ref<PauseLayer> self = this;
        Loader::get()->queueInMainThread([self]() {
            fpTint(self.data(), "background", "pause-color");
            if (auto pj = fpPack()) {
                if (pj->contains("pause-opacity")) {
                    auto op = (GLubyte)std::clamp<int64_t>((*pj)["pause-opacity"].asInt().unwrapOr(255), 0, 255);
                    if (auto bg = typeinfo_cast<CCRGBAProtocol*>(self->getChildByIDRecursive("background"))) bg->setOpacity(op);
                }
            }
            if (auto pj = fpPack()) {
                if (fpBool(*pj, "pause-hide-background")) {
                    if (auto bg = self->getChildByID("background")) bg->setVisible(false);
                }
            }
            if (auto pj = fpPack()) {
                if (fpBool(*pj, "pause-bubbles")) {
                    // inside the pause panel only, so they hide with it (eye button) and never float over the level
                    auto panel = self->getChildByIDRecursive("background");
                    fpBubbleStream(panel ? panel : (CCNode*)self.data(), fpStr(*pj, "end-screen-bubbles"), 0.55f, 0.45f);
                }
            }
            fpDumpTree(self.data(), "PauseLayer");
        });
    }
};

// ---------------------------------------------------------------------------
// Chest opening: recolour GD's blue glow / light / particles to the pack colour
#include <Geode/modify/RewardUnlockLayer.hpp>

static ccColor3B s_glow = { 255, 120, 20 };
static bool fpIsBlue(ccColor3B c) { return c.b > c.r + 50 && c.b >= c.g; }
static bool fpIsBlue4(ccColor4F c) { return c.b > c.r + 0.2f && c.b >= c.g; }
static ccColor3B fpTint(ccColor3B c) {
    float v = std::max({ c.r, c.g, c.b }) / 255.f;
    return { (GLubyte)std::min(255.f, s_glow.r * v + 20 * v), (GLubyte)(s_glow.g * v), (GLubyte)(s_glow.b * v) };
}
static ccColor4F fpTint4(ccColor4F c) {
    float v = std::max({ c.r, c.g, c.b });
    return { std::min(1.f, s_glow.r / 255.f * v + 0.08f), s_glow.g / 255.f * v, s_glow.b / 255.f * v, c.a };
}
static void fpRecolor(CCNode* node, int depth = 0) {
    if (!node || depth > 8) return;
    if (auto ps = typeinfo_cast<CCParticleSystem*>(node)) {
        if (fpIsBlue4(ps->getStartColor())) ps->setStartColor(fpTint4(ps->getStartColor()));
        if (fpIsBlue4(ps->getEndColor())) ps->setEndColor(fpTint4(ps->getEndColor()));
    } else if (auto spr = typeinfo_cast<CCSprite*>(node)) {
        if (fpIsBlue(spr->getColor())) spr->setColor(fpTint(spr->getColor()));
    }
    for (auto child : CCArrayExt<CCNode*>(node->getChildren())) fpRecolor(child, depth + 1);
}

class $modify(FPRewardUnlockLayer, RewardUnlockLayer) {
    struct Fields { float m_left = 0.f; };
    void startRecolor() {
        auto pj = fpPack();
        if (!pj) return;
        auto col = fpColorKey(*pj, "chest-glow");
        if (!col) return;
        s_glow = *col;
        m_fields->m_left = 6.f;
        this->schedule(schedule_selector(FPRewardUnlockLayer::recolorTick), 0.f);
    }
    void recolorTick(float dt) {
        fpRecolor(this);
        m_fields->m_left -= dt;
        if (m_fields->m_left <= 0.f) this->unschedule(schedule_selector(FPRewardUnlockLayer::recolorTick));
    }
    void step2() { RewardUnlockLayer::step2(); startRecolor(); }
    void step3() { RewardUnlockLayer::step3(); startRecolor(); }
    void playRewardEffect() { RewardUnlockLayer::playRewardEffect(); startRecolor(); }
};
