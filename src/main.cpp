// FIRELINE  -  top-down action RPG shooter (C++17, SDL2 + SDL2_image + SDL2_ttf)
// Vertical slice v0.1: title, story with SKIP, Chapter 1 gameplay, level-up cards, 5 languages, easter eggs.
// Desktop test:  ./fireline            Headless screenshots:  ./fireline --shots outdir  (SDL_VIDEODRIVER=dummy)
#include <SDL.h>
#include <SDL_image.h>
#include <SDL_ttf.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <map>
#include <random>
#include <string>
#include <vector>

#include "i18n.h"

// ------------------------------------------------------------------ globals
static int gW = 1280;
static const int gH = 720;
static const float WORLD_W = 2600, WORLD_H = 1700;
static SDL_Window* gWin = nullptr;
static SDL_Renderer* gR = nullptr;
static TTF_Font *fS = nullptr, *fM = nullptr, *fL = nullptr;
static std::mt19937 gRng(42);
static std::string gShotDir;
static bool gQuit = false;

static float rnd(float a, float b) { return a + (b - a) * (gRng() & 0xFFFFFF) / 16777215.0f; }
static float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }

static std::string asset(const std::string& p) {
#ifdef __ANDROID__
    return p;  // SDL reads relative paths from the APK assets folder
#else
    return "assets/" + p;
#endif
}

// ------------------------------------------------------------------ textures & text
struct Tex { SDL_Texture* t = nullptr; int w = 0, h = 0; };
static std::map<std::string, Tex> gTex;
static std::map<std::string, Tex> gTextCache;

static Tex& tex(const std::string& name) {
    auto it = gTex.find(name);
    if (it != gTex.end()) return it->second;
    Tex t;
    SDL_Surface* s = IMG_Load(asset("img/" + name).c_str());
    if (s) {
        t.t = SDL_CreateTextureFromSurface(gR, s);
        t.w = s->w; t.h = s->h;
        SDL_FreeSurface(s);
        SDL_SetTextureBlendMode(t.t, SDL_BLENDMODE_BLEND);
    } else {
        SDL_Log("missing image: %s", name.c_str());
    }
    gTex[name] = t;
    return gTex[name];
}

static void blit(const std::string& n, float cx, float cy, float w, float h, double ang = 0,
                 SDL_RendererFlip fl = SDL_FLIP_NONE, Uint8 a = 255, const SDL_Rect* src = nullptr,
                 SDL_Color tint = {255, 255, 255, 255}) {
    Tex& t = tex(n);
    if (!t.t) return;
    SDL_SetTextureAlphaMod(t.t, a);
    SDL_SetTextureColorMod(t.t, tint.r, tint.g, tint.b);
    SDL_FRect d = {cx - w / 2, cy - h / 2, w, h};
    SDL_RenderCopyExF(gR, t.t, src, &d, ang, nullptr, fl);
    SDL_SetTextureColorMod(t.t, 255, 255, 255);
}

static void blitFrame(const std::string& n, int frames, int fr, float cx, float cy, float w, double ang = 0,
                      SDL_RendererFlip fl = SDL_FLIP_NONE, Uint8 a = 255, SDL_Color tint = {255, 255, 255, 255}) {
    Tex& t = tex(n);
    if (!t.t) return;
    int fw = t.w / frames;
    SDL_Rect s = {fr * fw, 0, fw, t.h};
    blit(n, cx, cy, w, w * t.h / fw, ang, fl, a, &s, tint);
}

static void panel9(const std::string& n, float x, float y, float w, float h, int m = 48, float cs = 36) {
    Tex& t = tex(n);
    if (!t.t) return;
    int sx[3] = {0, m, t.w - m}, sw[3] = {m, t.w - 2 * m, m};
    float dx[3] = {x, x + cs, x + w - cs}, dw[3] = {cs, w - 2 * cs, cs};
    for (int j = 0; j < 3; j++)
        for (int i = 0; i < 3; i++) {
            SDL_Rect s = {sx[i], sx[j], sw[i], sw[j]};
            s.y = (j == 0) ? 0 : (j == 1 ? m : t.h - m);
            s.h = (j == 1) ? t.h - 2 * m : m;
            SDL_FRect d = {dx[i], (j == 0 ? y : (j == 1 ? y + cs : y + h - cs)), dw[i], (j == 1 ? h - 2 * cs : cs)};
            SDL_RenderCopyF(gR, t.t, &s, &d);
        }
}

static void fillRect(float x, float y, float w, float h, SDL_Color c) {
    SDL_SetRenderDrawBlendMode(gR, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(gR, c.r, c.g, c.b, c.a);
    SDL_FRect r = {x, y, w, h};
    SDL_RenderFillRectF(gR, &r);
}

static Tex textTex(TTF_Font* f, const std::string& s, SDL_Color c, int wrap) {
    std::string key = std::to_string((long long)(intptr_t)f) + "|" + std::to_string(c.r) + "," + std::to_string(c.g) + "," +
                      std::to_string(c.b) + "|" + std::to_string(wrap) + "|" + s;
    auto it = gTextCache.find(key);
    if (it != gTextCache.end()) return it->second;
    if (gTextCache.size() > 260) {
        for (auto& kv : gTextCache) if (kv.second.t) SDL_DestroyTexture(kv.second.t);
        gTextCache.clear();
    }
    Tex t;
    SDL_Surface* sf = wrap > 0 ? TTF_RenderUTF8_Blended_Wrapped(f, s.c_str(), c, wrap) : TTF_RenderUTF8_Blended(f, s.c_str(), c);
    if (sf) {
        t.t = SDL_CreateTextureFromSurface(gR, sf);
        t.w = sf->w; t.h = sf->h;
        SDL_FreeSurface(sf);
    }
    gTextCache[key] = t;
    return t;
}

// align: 0 left, 1 center, 2 right (x). vmid: y is the vertical centre instead of the top.
static void text(TTF_Font* f, const std::string& s, float x, float y, SDL_Color c = {255, 255, 255, 255}, int align = 0,
                 int wrap = 0, bool vmid = false, Uint8 alpha = 255) {
    if (s.empty()) return;
    for (int pass = 0; pass < 2; pass++) {
        SDL_Color col = pass == 0 ? SDL_Color{20, 16, 36, 255} : c;
        Tex t = textTex(f, s, col, wrap);
        if (!t.t) return;
        float ox = pass == 0 ? 2.f : 0.f, oy = pass == 0 ? 3.f : 0.f;
        float px = (align == 1 ? x - t.w / 2.f : (align == 2 ? x - t.w : x)) + ox;
        float py = (vmid ? y - t.h / 2.f : y) + oy;
        SDL_SetTextureAlphaMod(t.t, alpha);
        SDL_FRect d = {px, py, (float)t.w, (float)t.h};
        SDL_RenderCopyF(gR, t.t, nullptr, &d);
    }
}

// ------------------------------------------------------------------ audio (tiny software mixer, 22050 Hz mono s16)
struct Sound { Uint8* buf = nullptr; Uint32 len = 0; };
struct Voice { const Sound* s = nullptr; Uint32 pos = 0; bool loop = false; float vol = 1; bool active = false; };
static std::map<std::string, Sound> gSnd;
static Voice gVoices[16];
static SDL_AudioDeviceID gAudio = 0;
static float gMusicVol = 0.55f, gSfxVol = 0.8f;

static void audioCb(void*, Uint8* out, int len) {
    SDL_memset(out, 0, len);
    int16_t* o = (int16_t*)out;
    int n = len / 2;
    for (auto& v : gVoices) {
        if (!v.active || !v.s) continue;
        const int16_t* src = (const int16_t*)v.s->buf;
        Uint32 total = v.s->len / 2;
        for (int i = 0; i < n; i++) {
            if (v.pos >= total) {
                if (v.loop) v.pos = 0; else { v.active = false; break; }
            }
            int m = o[i] + (int)(src[v.pos++] * v.vol);
            o[i] = (int16_t)(m > 32767 ? 32767 : (m < -32768 ? -32768 : m));
        }
    }
}

static const Sound* snd(const std::string& path) {
    auto it = gSnd.find(path);
    if (it != gSnd.end()) return it->second.buf ? &it->second : nullptr;
    Sound s;
    SDL_AudioSpec spec;
    if (!SDL_LoadWAV(asset(path).c_str(), &spec, &s.buf, &s.len)) { SDL_Log("missing sound: %s", path.c_str()); s.buf = nullptr; }
    gSnd[path] = s;
    return s.buf ? &gSnd[path] : nullptr;
}

static void sfx(const char* name, float vol = 1.f) {
    if (!gAudio) return;
    const Sound* s = snd(std::string("sfx/") + name + ".wav");
    if (!s) return;
    SDL_LockAudioDevice(gAudio);
    for (int i = 1; i < 16; i++)
        if (!gVoices[i].active) { gVoices[i] = {s, 0, false, vol * gSfxVol, true}; break; }
    SDL_UnlockAudioDevice(gAudio);
}

static std::string gMusicName;
static void music(const char* name) {
    if (!gAudio || gMusicName == name) return;
    const Sound* s = snd(std::string("music/") + name + ".wav");
    if (!s) return;
    gMusicName = name;
    SDL_LockAudioDevice(gAudio);
    gVoices[0] = {s, 0, true, gMusicVol, true};
    SDL_UnlockAudioDevice(gAudio);
}

// ------------------------------------------------------------------ input
static float gPtrX = 0, gPtrY = 0;
static bool gPtrDown = false, gClick = false;
static float gClickX = 0, gClickY = 0;
static long long gJoyId = -99, gFireId = -99;
static float gJoyOx = 0, gJoyOy = 0, gJoyKx = 0, gJoyKy = 0, gJoyX = 0, gJoyY = 0;
static bool gJoyOn = false, gDashReq = false, gPauseReq = false;
static bool gSimFire = false;
static float gSimMx = 0, gSimMy = 0;

static bool uiButton(float cx, float cy, float w, float h, const char* up, const char* down, const std::string& label = "",
                     TTF_Font* f = nullptr, float labelDx = 0) {
    auto inside = [&](float px, float py) { return std::fabs(px - cx) < w / 2 && std::fabs(py - cy) < h / 2; };
    bool pressed = gPtrDown && inside(gPtrX, gPtrY);
    blit(pressed ? down : up, cx, cy, w, h);
    if (!label.empty() && f) text(f, label, cx + labelDx, cy - (pressed ? 0 : 5) + 2, {255, 255, 255, 255}, 1, 0, true);
    if (gClick && inside(gClickX, gClickY)) { gClick = false; sfx("click", 0.8f); return true; }
    return false;
}

// ------------------------------------------------------------------ game types
enum State { ST_TITLE, ST_STORY, ST_PLAY, ST_LEVELUP, ST_PAUSE, ST_CLEAR, ST_OVER };
static State gState = ST_TITLE;
static float gStateT = 0;

struct Player {
    float x = 0, y = 0, hp = 100, maxhp = 100, speed = 250, dmg = 10, rate = 3.4f, cd = 0, ang = 0, anim = 0, inv = 0,
          dashT = 0, dashCd = 0, idle = 0, xp = 0, xpNext = 14, dx = 1, dy = 0;
    int level = 1;
    bool moving = false;
};
struct Enemy { int type; float x, y, hp, maxhp, speed, anim, hurt, atkCd, ph; };
struct Bullet { float x, y, vx, vy, life, dmg; bool pip; };
struct Gem { float x, y, t; bool heart; };
struct Fx { int kind; float x, y, t; };
struct Decor { int kind; float x, y, s; bool flip; };
struct Ember { float x, y, vy, s, ph; };

static Player P;
static float pipX = 0, pipY = 0, pipVx = 1;
static std::vector<Enemy> gEnemies;
static std::vector<Bullet> gBullets;
static std::vector<Gem> gGems;
static std::vector<Fx> gFx;
static std::vector<Decor> gDecor;
static std::vector<Ember> gEmbers;
static float gSpawnT = 0, gTime = 0, gShake = 0, gFade = 0, gToastT = 0, gPipFireCd = 0;
static int gKills = 0;
static const int KILL_TARGET = 40;
static std::string gToast;
static bool gPipMode = false, gPipSleepToast = false;
static int gLogoTaps = 0;
static int gCards[3] = {0, 1, 2};

struct EType { const char* sheet; float size, hp, speed, dmg, xp, r; };
static const EType ET[3] = {{"wisp.png", 112, 22, 95, 8, 3, 34}, {"brute.png", 176, 95, 60, 17, 10, 56}, {"drone.png", 124, 30, 140, 10, 5, 38}};

static void toast(const std::string& s, float t = 2.5f) { gToast = s; gToastT = t; }

// ------------------------------------------------------------------ story
struct Line { int who; const char* portrait; Str str; const char* bg; };
static const Line INTRO[] = {
    {0, "", S_INTRO1, "bg_intro.png"},
    {1, "portrait_rin_neutral.png", S_INTRO2, "bg_intro.png"},
    {2, "portrait_pip_shock.png", S_INTRO3, "bg_intro.png"},
    {1, "portrait_rin_determined.png", S_INTRO4, "bg_intro.png"},
    {2, "portrait_pip_happy.png", S_INTRO5, "bg_intro.png"},
    {0, "", S_INTRO6, "bg_breach.png"},
};
static const Line OUTRO[] = {
    {2, "portrait_pip_shock.png", S_OUTRO1, "bg_breach.png"},
    {1, "portrait_rin_determined.png", S_OUTRO2, "bg_breach.png"},
    {0, "", S_OUTRO3, "bg_menu.png"},
};
static const Line* gScript = nullptr;
static int gScriptN = 0, gLineIdx = 0;
static float gLineT = 0;
static std::function<void()> gOnStoryDone;

static void setState(State s) { gState = s; gStateT = 0; gFade = 1.0f; }

static void startStory(const Line* sc, int n, std::function<void()> done) {
    gScript = sc; gScriptN = n; gLineIdx = 0; gLineT = 0; gOnStoryDone = done;
    music("story");
    setState(ST_STORY);
}
static void endStory() { auto f = gOnStoryDone; gOnStoryDone = nullptr; if (f) f(); }
static void nextLine() {
    sfx("blip", 0.7f);
    if (++gLineIdx >= gScriptN) endStory(); else gLineT = 0;
}

// ------------------------------------------------------------------ world setup
static void genDecor() {
    std::mt19937 r(1234);
    gDecor.clear();
    for (int i = 0; i < 90; i++) {
        Decor d;
        d.kind = r() % 4;
        d.x = 90 + (r() % 1000) / 1000.f * (WORLD_W - 180);
        d.y = 330 + (r() % 1000) / 1000.f * (WORLD_H - 420);
        d.s = 100 + (r() % 60);
        d.flip = r() & 1;
        if (std::fabs(d.x - WORLD_W / 2) < 260 && std::fabs(d.y - 1000) < 220) continue;
        gDecor.push_back(d);
    }
}

static void resetRun() {
    P = Player();
    P.x = WORLD_W / 2; P.y = 1000;
    pipX = P.x - 60; pipY = P.y - 40;
    gEnemies.clear(); gBullets.clear(); gGems.clear(); gFx.clear();
    gSpawnT = 1.0f; gTime = 0; gKills = 0; gShake = 0;
    gJoyId = gFireId = -99; gJoyOn = false;
    gPipSleepToast = false;
}

static void startPlay() {
    resetRun();
    music("battle");
    setState(ST_PLAY);
    toast(T(S_CH1), 3.0f);
}

static void gotoTitle() { music("menu"); setState(ST_TITLE); }

// ------------------------------------------------------------------ gameplay
static void addFx(int kind, float x, float y) { gFx.push_back({kind, x, y, 0}); }

static void spawnEnemy() {
    if (gEnemies.size() >= 28) return;
    float r = rnd(0, 1);
    int type = 0;
    if (gKills >= 8) type = r < 0.55f ? 0 : (r < 0.8f ? 2 : 1);
    else if (gKills >= 4 && r < 0.3f) type = 2;
    float a = rnd(0, 6.2832f), d = rnd(650, 820);
    float x = clampf(P.x + std::cos(a) * d, 80, WORLD_W - 80), y = clampf(P.y + std::sin(a) * d, 320, WORLD_H - 80);
    const EType& e = ET[type];
    float sc = 1.0f + 0.05f * (P.level - 1);
    gEnemies.push_back({type, x, y, e.hp * sc, e.hp * sc, e.speed, rnd(0, 6), 0, 0.5f, rnd(0, 6)});
}

static int nearestEnemy(float x, float y, float maxd) {
    int best = -1; float bd = maxd * maxd;
    for (size_t i = 0; i < gEnemies.size(); i++) {
        float dx = gEnemies[i].x - x, dy = gEnemies[i].y - y, d = dx * dx + dy * dy;
        if (d < bd) { bd = d; best = (int)i; }
    }
    return best;
}

static void killEnemy(size_t i) {
    Enemy& e = gEnemies[i];
    addFx(1, e.x, e.y);
    gGems.push_back({e.x, e.y, 0, false});
    if (rnd(0, 1) < 0.07f) gGems.push_back({e.x + 20, e.y + 10, 0, true});
    sfx("die", 0.8f);
    gKills++;
    gShake = std::max(gShake, 0.12f);
    gEnemies.erase(gEnemies.begin() + i);
}

static void fireBullet(float x, float y, float ang, float dmg, bool pip) {
    gBullets.push_back({x, y, std::cos(ang) * 760, std::sin(ang) * 760, 0.9f, dmg, pip});
}

static void drawLevelUpPrep() {
    int pool[4] = {0, 1, 2, 3};
    std::shuffle(pool, pool + 4, gRng);
    for (int i = 0; i < 3; i++) gCards[i] = pool[i];
}

static void applyUpgrade(int id) {
    if (id == 0) P.dmg *= 1.25f;
    if (id == 1) P.rate *= 1.18f;
    if (id == 2) P.speed *= 1.12f;
    if (id == 3) { P.maxhp += 20; P.hp = std::min(P.maxhp, P.hp + 40); }
}

static void updatePlay(float dt) {
    gTime += dt;
    // --- input -> movement
    const Uint8* k = SDL_GetKeyboardState(nullptr);
    float mx = gJoyX, my = gJoyY;
    if (k[SDL_SCANCODE_A] || k[SDL_SCANCODE_LEFT]) mx -= 1;
    if (k[SDL_SCANCODE_D] || k[SDL_SCANCODE_RIGHT]) mx += 1;
    if (k[SDL_SCANCODE_W] || k[SDL_SCANCODE_UP]) my -= 1;
    if (k[SDL_SCANCODE_S] || k[SDL_SCANCODE_DOWN]) my += 1;
    mx += gSimMx; my += gSimMy;
    float ml = std::sqrt(mx * mx + my * my);
    if (ml > 1) { mx /= ml; my /= ml; ml = 1; }
    P.moving = ml > 0.12f;
    bool fire = gFireId != -99 || k[SDL_SCANCODE_SPACE] || gSimFire;
    if (k[SDL_SCANCODE_LSHIFT]) gDashReq = true;
    if (P.moving) { P.dx = mx / ml; P.dy = my / ml; }
    if (P.moving || fire) P.idle = 0; else P.idle += dt;

    // --- dash
    P.dashCd = std::max(0.f, P.dashCd - dt);
    if (gDashReq && P.dashCd <= 0) {
        P.dashT = 0.18f; P.dashCd = 1.2f; P.inv = std::max(P.inv, 0.25f);
        sfx("dash", 0.7f);
    }
    gDashReq = false;
    float sp = P.speed * (P.moving ? ml : 0);
    if (P.dashT > 0) { P.dashT -= dt; sp = 900; if (!P.moving) { mx = P.dx; my = P.dy; ml = 1; } }
    float vx = P.moving || P.dashT > 0 ? (P.moving ? mx / ml : P.dx) * sp : 0;
    float vy = P.moving || P.dashT > 0 ? (P.moving ? my / ml : P.dy) * sp : 0;
    P.x = clampf(P.x + vx * dt, 60, WORLD_W - 60);
    P.y = clampf(P.y + vy * dt, 300, WORLD_H - 60);
    if (P.moving) P.anim += dt * 10 * (0.6f + 0.4f * ml);
    P.anim += dt * 3;
    P.inv = std::max(0.f, P.inv - dt);

    // --- aim & fire
    int tgt = nearestEnemy(P.x, P.y, 700);
    float aim = tgt >= 0 ? std::atan2(gEnemies[tgt].y - P.y, gEnemies[tgt].x - P.x) : std::atan2(P.dy, P.dx);
    float da = aim - P.ang;
    while (da > 3.1416f) da -= 6.2832f;
    while (da < -3.1416f) da += 6.2832f;
    P.ang += da * std::min(1.f, 18 * dt);
    P.cd -= dt;
    if (fire && P.cd <= 0) {
        P.cd = 1.f / P.rate;
        fireBullet(P.x + std::cos(P.ang) * 66, P.y + std::sin(P.ang) * 66, tgt >= 0 ? aim : P.ang, P.dmg, false);
        sfx("shoot", 0.45f);
    }

    // --- Pip
    float ta = P.ang + 2.5f;
    float tx = P.x + std::cos(ta) * 90, ty = P.y + std::sin(ta) * 90;
    float ox = pipX;
    pipX += (tx - pipX) * std::min(1.f, 5 * dt);
    pipY += (ty - pipY) * std::min(1.f, 5 * dt);
    if (std::fabs(pipX - ox) > 0.2f) pipVx = pipX - ox;
    if (gPipMode) {
        gPipFireCd -= dt;
        int pt = nearestEnemy(pipX, pipY, 650);
        if (pt >= 0 && gPipFireCd <= 0) {
            gPipFireCd = 0.55f;
            fireBullet(pipX, pipY, std::atan2(gEnemies[pt].y - pipY, gEnemies[pt].x - pipX), P.dmg * 0.7f, true);
            sfx("shoot", 0.25f);
        }
    }
    if (P.idle > 8 && !gPipSleepToast) { gPipSleepToast = true; toast(T(S_ZZZ), 3); }
    if (P.idle < 1) gPipSleepToast = false;

    // --- spawn
    gSpawnT -= dt;
    if (gSpawnT <= 0 && gKills < KILL_TARGET) { spawnEnemy(); gSpawnT = std::max(0.45f, 1.4f - gKills * 0.02f); }

    // --- bullets
    for (size_t i = 0; i < gBullets.size();) {
        Bullet& b = gBullets[i];
        b.x += b.vx * dt; b.y += b.vy * dt; b.life -= dt;
        bool dead = b.life <= 0;
        for (size_t j = 0; j < gEnemies.size() && !dead; j++) {
            Enemy& e = gEnemies[j];
            float dx = e.x - b.x, dy = e.y - b.y, rr = ET[e.type].r + 10;
            if (dx * dx + dy * dy < rr * rr) {
                e.hp -= b.dmg; e.hurt = 0.1f;
                e.x += b.vx * 0.02f; e.y += b.vy * 0.02f;
                addFx(0, b.x, b.y);
                sfx("hit", 0.35f);
                dead = true;
                if (e.hp <= 0) killEnemy(j);
            }
        }
        if (dead) gBullets.erase(gBullets.begin() + i); else i++;
    }

    // --- enemies
    for (auto& e : gEnemies) {
        const EType& t = ET[e.type];
        e.anim += dt * 6; e.hurt = std::max(0.f, e.hurt - dt); e.atkCd -= dt; e.ph += dt;
        float dx = P.x - e.x, dy = P.y - e.y, d = std::sqrt(dx * dx + dy * dy) + 0.001f;
        float nx = dx / d, ny = dy / d;
        float wob = (e.type == 2 ? 0.9f : 0.25f) * std::sin(e.ph * 3);
        float sx = nx - ny * wob, sy = ny + nx * wob;
        e.x += sx * e.speed * dt; e.y += sy * e.speed * dt;
        if (d < t.r + 24 && e.atkCd <= 0 && P.inv <= 0) {
            P.hp -= t.dmg; P.inv = 0.7f; e.atkCd = 0.9f; gShake = 0.25f;
            sfx("hurt", 0.8f);
            e.x -= nx * 40; e.y -= ny * 40;
        }
    }
    for (size_t i = 0; i < gEnemies.size(); i++)
        for (size_t j = i + 1; j < gEnemies.size(); j++) {
            float dx = gEnemies[j].x - gEnemies[i].x, dy = gEnemies[j].y - gEnemies[i].y, d = std::sqrt(dx * dx + dy * dy) + 0.001f;
            float min = ET[gEnemies[i].type].r + ET[gEnemies[j].type].r - 10;
            if (d < min) {
                float push = (min - d) * 0.5f;
                gEnemies[i].x -= dx / d * push; gEnemies[i].y -= dy / d * push;
                gEnemies[j].x += dx / d * push; gEnemies[j].y += dy / d * push;
            }
        }

    // --- gems
    for (size_t i = 0; i < gGems.size();) {
        Gem& g = gGems[i];
        g.t += dt;
        float dx = P.x - g.x, dy = P.y - g.y, d = std::sqrt(dx * dx + dy * dy) + 0.001f;
        if (d < 170 || g.t > 6) { float s = 420 + (170 - std::min(d, 170.f)) * 3; g.x += dx / d * s * dt; g.y += dy / d * s * dt; }
        if (d < 36) {
            if (g.heart) { P.hp = std::min(P.maxhp, P.hp + 25); sfx("pickup", 0.8f); }
            else { P.xp += 4; sfx("pickup", 0.5f); }
            gGems.erase(gGems.begin() + i);
        } else i++;
    }
    if (P.xp >= P.xpNext) {
        P.xp -= P.xpNext; P.level++; P.xpNext = 14 + P.level * 9;
        drawLevelUpPrep();
        sfx("levelup", 0.9f);
        setState(ST_LEVELUP);
        gFade = 0;
    }

    // --- fx
    for (size_t i = 0; i < gFx.size();) {
        gFx[i].t += dt;
        if (gFx[i].t > (gFx[i].kind == 0 ? 0.22f : 0.4f)) gFx.erase(gFx.begin() + i); else i++;
    }
    gShake = std::max(0.f, gShake - dt);

    // --- end conditions
    if (P.hp <= 0) { sfx("gameover", 1.f); music("story"); setState(ST_OVER); gFade = 0; }
    else if (gKills >= KILL_TARGET && gEnemies.empty()) {
        sfx("clear", 1.f);
        startStory(OUTRO, 3, [] { setState(ST_CLEAR); });
    }
}

// ------------------------------------------------------------------ rendering: world
static void hsv(float h, SDL_Color& c) {
    float r = std::fabs(std::fmod(h * 6, 6) - 3) - 1, g = 2 - std::fabs(std::fmod(h * 6, 6) - 2), b = 2 - std::fabs(std::fmod(h * 6, 6) - 4);
    c.r = (Uint8)(clampf(r, 0, 1) * 255); c.g = (Uint8)(clampf(g, 0, 1) * 255); c.b = (Uint8)(clampf(b, 0, 1) * 255);
}

static void drawWorld() {
    float shx = gShake > 0 ? rnd(-1, 1) * gShake * 22 : 0, shy = gShake > 0 ? rnd(-1, 1) * gShake * 22 : 0;
    float camx = clampf(P.x - gW / 2.f, 0, WORLD_W - gW) + shx, camy = clampf(P.y - gH / 2.f, 0, WORLD_H - gH) + shy;
    fillRect(0, 0, (float)gW, (float)gH, {20, 14, 40, 255});
    int tx0 = (int)std::floor(camx / 256), ty0 = (int)std::floor(camy / 256);
    for (int ty = ty0; ty <= ty0 + gH / 256 + 1; ty++)
        for (int tx = tx0; tx <= tx0 + gW / 256 + 1; tx++) {
            if (tx < 0 || ty < 0 || tx * 256 >= WORLD_W || ty * 256 >= WORLD_H) continue;
            int v = (tx * 7 + ty * 13 + (tx * ty)) & 3;
            blit("ground_" + std::to_string(v) + ".png", tx * 256 - camx + 128, ty * 256 - camy + 128, 257, 257);
        }
    // the Fireline wall: dark band + animated flames along the top of the world
    fillRect(0, 0 - camy, (float)gW, 250, {24, 16, 44, 255});
    int fr = (int)(gTime * 8) & 3;
    for (float fx = -64 + std::floor(camx / 128) * 128; fx < camx + gW + 128; fx += 128) {
        blitFrame("flame.png", 4, (fr + (int)(fx / 128)) & 3, fx + 64 - camx, 235 - camy, 180);
        blitFrame("flame.png", 4, (fr + 2 + (int)(fx / 128)) & 3, fx + 64 - camx, 190 - camy, 150, 0, SDL_FLIP_NONE, 220);
    }
    fillRect(0, 250 - camy, (float)gW, 70, {255, 140, 60, 40});

    struct Item { float y; std::function<void()> fn; };
    std::vector<Item> items;
    static const char* dn[4] = {"rock_0.png", "rock_1.png", "crystal.png", "bush.png"};
    for (auto& d : gDecor) {
        float sx = d.x - camx, sy = d.y - camy;
        if (sx < -150 || sx > gW + 150 || sy < -150 || sy > gH + 150) continue;
        Decor dd = d;
        items.push_back({d.y, [=] { blit(dn[dd.kind], sx, sy, dd.s, dd.s, 0, dd.flip ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE); }});
    }
    for (auto& g : gGems) {
        float sx = g.x - camx, sy = g.y - camy + std::sin(g.t * 5) * 4;
        bool h = g.heart;
        items.push_back({g.y, [=] { blit(h ? "heart.png" : "gem.png", sx, sy, 48, 48); }});
    }
    for (auto& e : gEnemies) {
        Enemy ee = e;
        float sx = e.x - camx, sy = e.y - camy;
        items.push_back({e.y, [=] {
            const EType& t = ET[ee.type];
            SDL_Color tint = ee.hurt > 0 ? SDL_Color{255, 140, 140, 255} : SDL_Color{255, 255, 255, 255};
            blitFrame(t.sheet, 4, (int)ee.anim & 3, sx, sy, t.size, 0, P.x < ee.x ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE, 255, tint);
            if (ee.hp < ee.maxhp) {
                float w = t.size * 0.6f;
                fillRect(sx - w / 2, sy - t.size * 0.55f, w, 7, {20, 16, 36, 220});
                fillRect(sx - w / 2 + 1, sy - t.size * 0.55f + 1, (w - 2) * ee.hp / ee.maxhp, 5, {255, 100, 90, 255});
            }
        }});
    }
    {
        float sx = P.x - camx, sy = P.y - camy;
        items.push_back({P.y, [=] {
            bool blink = P.inv > 0 && ((int)(P.inv * 20) & 1);
            Uint8 a = blink ? 110 : 255;
            if (P.moving || P.dashT > 0) blitFrame("rin_walk.png", 6, (int)P.anim % 6, sx, sy, 160, P.ang * 57.2958, SDL_FLIP_NONE, a);
            else blitFrame("rin_idle.png", 4, (int)P.anim % 4, sx, sy, 160, P.ang * 57.2958, SDL_FLIP_NONE, a);
        }});
        float px = pipX - camx, py = pipY - camy;
        items.push_back({pipY, [=] {
            blitFrame("pip_idle.png", 4, (int)(gTime * 6) & 3, px, py + std::sin(gTime * 4) * 5, 96, 0, pipVx < 0 ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
            if (P.idle > 8) text(fS, "Zzz", px + 24, py - 56 - std::fmod(gTime * 12, 18.f), {200, 230, 255, 255}, 0);
        }});
    }
    std::sort(items.begin(), items.end(), [](const Item& a, const Item& b) { return a.y < b.y; });
    for (auto& it : items) it.fn();
    for (auto& b : gBullets) {
        SDL_Color c = {255, 170, 80, 255};
        if (gPipMode) hsv(std::fmod(gTime * 1.5f + b.x * 0.002f, 1.f), c);
        blit("bullet.png", b.x - camx, b.y - camy, b.pip ? 52 : 64, b.pip ? 52 : 64, 0, SDL_FLIP_NONE, 255, nullptr, c);
    }
    for (auto& f : gFx) {
        if (f.kind == 0) blitFrame("fx_hit.png", 4, std::min(3, (int)(f.t / 0.055f)), f.x - camx, f.y - camy, 80);
        else blitFrame("fx_puff.png", 5, std::min(4, (int)(f.t / 0.08f)), f.x - camx, f.y - camy, 150);
    }
}

// ------------------------------------------------------------------ rendering: HUD
static void drawHud() {
    float hp = clampf(P.hp / P.maxhp, 0, 1);
    SDL_Color hc = hp > 0.5f ? SDL_Color{90, 220, 120, 255} : (hp > 0.25f ? SDL_Color{255, 190, 70, 255} : SDL_Color{240, 80, 80, 255});
    fillRect(24, 20, 340, 28, {20, 16, 36, 220});
    fillRect(28, 24, 332 * hp, 20, hc);
    text(fS, "HP " + std::to_string((int)std::ceil(std::max(0.f, P.hp))), 36, 34, {255, 255, 255, 255}, 0, 0, true);
    fillRect(24, 54, 340, 16, {20, 16, 36, 220});
    fillRect(27, 57, 334 * clampf(P.xp / P.xpNext, 0, 1), 10, {80, 220, 210, 255});
    text(fS, std::string(T(S_LEVEL)) + " " + std::to_string(P.level), 372, 62, {255, 230, 140, 255}, 0, 0, true);
    text(fM, std::string(T(S_KILLS)) + " " + std::to_string(gKills) + "/" + std::to_string(KILL_TARGET), gW / 2.f, 18, {255, 255, 255, 255}, 1);
    if (gToastT > 0) text(fM, gToast, gW / 2.f, 70, {255, 226, 140, 255}, 1, 0, false, (Uint8)(255 * std::min(1.f, gToastT)));

    // touch controls
    bool fp = gFireId != -99;
    blit(fp ? "btn_fire_down.png" : "btn_fire_up.png", gW - 130.f, 570, 190, 190);
    blit(P.dashCd > 0 ? "btn_dash_down.png" : "btn_dash_up.png", gW - 330.f, 630, 130, 130, 0, SDL_FLIP_NONE, P.dashCd > 0 ? 140 : 255);
    blit("btn_pause_up.png", gW - 60.f, 56, 76, 76);
    if (gJoyOn) {
        blit("joy_base.png", gJoyOx, gJoyOy, 200, 200);
        blit("joy_knob.png", gJoyKx, gJoyKy, 100, 100);
    } else {
        blit("joy_base.png", 190, 560, 200, 200, 0, SDL_FLIP_NONE, 120);
        blit("joy_knob.png", 190, 560, 100, 100, 0, SDL_FLIP_NONE, 120);
    }
}

// ------------------------------------------------------------------ rendering: screens
static void drawBgCover(const std::string& n, float zoom = 1.f, float panx = 0) {
    float w = gW * zoom, h = w * 9 / 16;
    blit(n, gW / 2.f + panx, gH / 2.f, w, h);
}

static void drawTitle(float dt) {
    for (auto& e : gEmbers) {
        e.y -= e.vy * dt; e.ph += dt;
        if (e.y < -20) { e.y = gH + 20; e.x = rnd(0, (float)gW); }
    }
    drawBgCover("bg_menu.png", 1.02f + 0.01f * std::sin(gStateT * 0.5f));
    for (auto& e : gEmbers)
        blit("bullet.png", e.x + std::sin(e.ph * 2) * 12, e.y, e.s, e.s, 0, SDL_FLIP_NONE, 200, nullptr, {255, 170, 80, 255});
    float ly = 190 + std::sin(gStateT * 2) * 6;
    blit("logo.png", gW / 2.f, ly, 760, 253);
    // easter egg: tap the logo 7 times
    if (gClick && std::fabs(gClickX - gW / 2.f) < 380 && std::fabs(gClickY - ly) < 120) {
        gClick = false;
        if (++gLogoTaps >= 7) {
            gLogoTaps = 0; gPipMode = !gPipMode;
            sfx("secret", 1.f);
            toast(gPipMode ? T(S_PIPMODE) : "Pip Mode off", 3);
        } else sfx("blip", 0.6f);
    }
    blitFrame("rin_idle.png", 4, (int)(gStateT * 4) & 3, 250, 560, 300, -20);
    blitFrame("pip_idle.png", 4, (int)(gStateT * 6) & 3, 400, 470 + std::sin(gStateT * 3) * 8, 150);
    if (uiButton(gW / 2.f + 80, 470, 420, 123, "btn_pill_up.png", "btn_pill_down.png", T(S_PLAY), fL)) {
        resetRun();
        startStory(INTRO, 6, [] { startPlay(); });
    }
    if (uiButton(gW - 90.f, gH - 90.f, 96, 96, "btn_lang_up.png", "btn_lang_down.png")) {
        gLangCur = (gLangCur + 1) % L_COUNT;
        std::string f = [] { char* p = SDL_GetPrefPath("Fireline", "Fireline"); std::string s = p ? std::string(p) + "settings.txt" : ""; if (p) SDL_free(p); return s; }();
        if (!f.empty()) if (FILE* fp = fopen(f.c_str(), "w")) { fprintf(fp, "%d\n", gLangCur); fclose(fp); }
    }
    text(fM, kLangName[gLangCur], gW - 150.f, gH - 90.f, {255, 255, 255, 255}, 2, 0, true);
    text(fS, "v0.1", 14, gH - 34, {255, 255, 255, 160});
    if (gToastT > 0) text(fM, gToast, gW / 2.f, 330, {255, 226, 140, 255}, 1, 0, false, (Uint8)(255 * std::min(1.f, gToastT)));
}

static void drawStory(float dt) {
    gLineT += dt;
    const Line& L = gScript[gLineIdx];
    drawBgCover(L.bg, 1.0f + 0.03f * std::min(1.f, gLineT / 6.f));
    fillRect(0, 0, (float)gW, (float)gH, {0, 0, 0, 40});
    float px = 40, py = gH - 250.f, pw = gW - 80.f, ph = 220;
    panel9("panel_dialog.png", px, py, pw, ph);
    float tx = px + 40;
    if (L.who) {
        blit(L.portrait, px + 150, py - 10, 230, 230);
        tx = px + 300;
        text(fM, L.who == 1 ? "Rin" : "Pip", tx, py + 22, L.who == 1 ? SDL_Color{255, 190, 110, 255} : SDL_Color{130, 240, 255, 255});
    }
    float a = clampf(gLineT / 0.25f, 0, 1);
    text(fM, T(L.str), tx, py + (L.who ? 66 : 50), {255, 255, 255, 255}, 0, (int)(px + pw - 40 - tx), false, (Uint8)(255 * a));
    if (std::fmod(gLineT, 1.f) < 0.6f) text(fS, std::string(T(S_TAP)) + "  >", px + pw - 30, py + ph - 44, {255, 210, 130, 255}, 2);
    // SKIP button (always visible): ends the whole cutscene
    text(fS, T(S_SKIP), gW - 190.f, 50, {255, 255, 255, 255}, 2, 0, true);
    if (uiButton(gW - 100.f, 52, 150, 66, "btn_skip_up.png", "btn_skip_down.png")) { sfx("skip", 0.8f); endStory(); return; }
    if (gClick) { gClick = false; nextLine(); }
}

static void drawOverlayTitle(const std::string& t, SDL_Color c) {
    fillRect(0, 0, (float)gW, (float)gH, {10, 8, 24, 170});
    panel9("panel_dialog.png", gW / 2.f - 360, 120, 720, 440);
    text(fL, t, gW / 2.f, 170, c, 1);
}

static void drawLevelUp() {
    fillRect(0, 0, (float)gW, (float)gH, {10, 8, 24, 190});
    text(fL, T(S_LEVELUP), gW / 2.f, 100, {255, 226, 140, 255}, 1);
    static const Str names[4] = {S_UP_DMG, S_UP_RATE, S_UP_SPEED, S_UP_HP};
    static const char* vals[4] = {"+25%", "+18%", "+12%", "+20 HP"};
    for (int i = 0; i < 3; i++) {
        int id = gCards[i];
        float cx = gW / 2.f + (i - 1) * 330, cy = 390, w = 300, h = 380;
        bool inside = [&] { return std::fabs(gPtrX - cx) < w / 2 && std::fabs(gPtrY - cy) < h / 2; }();
        float lift = (gPtrDown && inside) ? 6 : 0;
        panel9("panel_card.png", cx - w / 2, cy - h / 2 + lift, w, h);
        const char* icons[4] = {"btn_fire_up.png", "fx_hit.png", "btn_dash_up.png", "heart.png"};
        if (id == 1) blitFrame("fx_hit.png", 4, 0, cx, cy - 70 + lift, 120);
        else blit(icons[id], cx, cy - 70 + lift, 120, 120);
        text(fM, T(names[id]), cx, cy + 30 + lift, {255, 255, 255, 255}, 1, (int)w - 30);
        text(fL, vals[id], cx, cy + 100 + lift, {255, 226, 140, 255}, 1);
        if (gClick && std::fabs(gClickX - cx) < w / 2 && std::fabs(gClickY - cy) < h / 2) {
            gClick = false; applyUpgrade(id); sfx("pickup", 1.f); setState(ST_PLAY); gFade = 0;
        }
    }
}

// ------------------------------------------------------------------ main loop pieces
static void frameUpdate(float dt) {
    gStateT += dt;
    gToastT = std::max(0.f, gToastT - dt);
    gFade = std::max(0.f, gFade - dt * 2.2f);
    SDL_SetRenderDrawColor(gR, 0, 0, 0, 255);
    SDL_RenderClear(gR);
    switch (gState) {
        case ST_TITLE: drawTitle(dt); break;
        case ST_STORY: drawStory(dt); break;
        case ST_PLAY:
            updatePlay(dt);
            if (gState == ST_PLAY || gState == ST_LEVELUP || gState == ST_OVER) { drawWorld(); drawHud(); }
            if (gPauseReq) { gPauseReq = false; if (gState == ST_PLAY) setState(ST_PAUSE); }
            break;
        case ST_LEVELUP: drawWorld(); drawHud(); drawLevelUp(); break;
        case ST_PAUSE:
            drawWorld(); drawHud();
            drawOverlayTitle("II", {255, 255, 255, 255});
            if (uiButton(gW / 2.f, 330, 380, 111, "btn_pill_up.png", "btn_pill_down.png", T(S_NEXT), fM)) setState(ST_PLAY);
            if (uiButton(gW / 2.f, 460, 380, 111, "btn_pill2_up.png", "btn_pill2_down.png", T(S_MENU), fM)) gotoTitle();
            break;
        case ST_CLEAR:
            drawWorld();
            drawOverlayTitle(T(S_CH1_CLEAR), {255, 226, 140, 255});
            text(fM, std::string(T(S_KILLS)) + ": " + std::to_string(gKills) + "   " + T(S_LEVEL) + " " + std::to_string(P.level), gW / 2.f, 260, {255, 255, 255, 255}, 1);
            if (uiButton(gW / 2.f, 440, 380, 111, "btn_pill_up.png", "btn_pill_down.png", T(S_MENU), fM)) gotoTitle();
            break;
        case ST_OVER:
            drawWorld();
            drawOverlayTitle(T(S_GAMEOVER), {255, 140, 120, 255});
            if (uiButton(gW / 2.f, 330, 380, 111, "btn_pill_up.png", "btn_pill_down.png", T(S_RETRY), fM)) startPlay();
            if (uiButton(gW / 2.f, 460, 380, 111, "btn_pill2_up.png", "btn_pill2_down.png", T(S_MENU), fM)) gotoTitle();
            break;
    }
    if (gFade > 0) fillRect(0, 0, (float)gW, (float)gH, {0, 0, 0, (Uint8)(255 * std::min(1.f, gFade))});
    gClick = false;
}

static void toLogical(float nx, float ny, float& lx, float& ly) {
    int ww, wh;
    SDL_GetWindowSize(gWin, &ww, &wh);
    SDL_RenderWindowToLogical(gR, (int)(nx * ww), (int)(ny * wh), &lx, &ly);
}

static void ptrDown(long long id, float x, float y) {
    gPtrDown = true; gPtrX = x; gPtrY = y;
    if (gState != ST_PLAY) return;
    auto near = [&](float cx, float cy, float r) { return (x - cx) * (x - cx) + (y - cy) * (y - cy) < r * r; };
    if (near(gW - 130.f, 570, 115) && gFireId == -99) gFireId = id;
    else if (near(gW - 330.f, 630, 85)) gDashReq = true;
    else if (near(gW - 60.f, 56, 50)) gPauseReq = true;
    else if (x < gW * 0.5f && y > 110 && gJoyId == -99) {
        gJoyId = id; gJoyOn = true; gJoyOx = gJoyKx = x; gJoyOy = gJoyKy = y; gJoyX = gJoyY = 0;
    }
}
static void ptrMove(long long id, float x, float y) {
    gPtrX = x; gPtrY = y;
    if (id == gJoyId) {
        float dx = x - gJoyOx, dy = y - gJoyOy, d = std::sqrt(dx * dx + dy * dy);
        float m = std::min(d, 90.f);
        if (d > 0.01f) { gJoyKx = gJoyOx + dx / d * m; gJoyKy = gJoyOy + dy / d * m; gJoyX = dx / d * m / 90.f; gJoyY = dy / d * m / 90.f; }
    }
}
static void ptrUp(long long id, float x, float y) {
    gPtrDown = false;
    gClick = true; gClickX = x; gClickY = y;
    if (id == gJoyId) { gJoyId = -99; gJoyOn = false; gJoyX = gJoyY = 0; }
    if (id == gFireId) gFireId = -99;
}

static void loadPrefs() {
    // default language from the phone's locale, then the saved choice
    gLangCur = L_EN;
    if (SDL_Locale* loc = SDL_GetPreferredLocales()) {
        for (int i = 0; loc[i].language; i++) {
            bool found = false;
            for (int l = 0; l < L_COUNT; l++) if (!std::strcmp(loc[i].language, kLangCode[l])) { gLangCur = l; found = true; break; }
            if (found) break;
        }
        SDL_free(loc);
    }
    char* p = SDL_GetPrefPath("Fireline", "Fireline");
    if (p) {
        std::string f = std::string(p) + "settings.txt";
        SDL_free(p);
        if (FILE* fp = fopen(f.c_str(), "r")) { int l; if (fscanf(fp, "%d", &l) == 1 && l >= 0 && l < L_COUNT) gLangCur = l; fclose(fp); }
    }
}

static void shot(const char* name) {
    SDL_Surface* s = SDL_CreateRGBSurfaceWithFormat(0, gW, gH, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!s) return;
    SDL_RenderReadPixels(gR, nullptr, SDL_PIXELFORMAT_ARGB8888, s->pixels, s->pitch);
    IMG_SavePNG(s, (gShotDir + "/" + name + ".png").c_str());
    SDL_FreeSurface(s);
}

int main(int argc, char** argv) {
    for (int i = 1; i < argc; i++) if (!std::strcmp(argv[i], "--shots") && i + 1 < argc) gShotDir = argv[++i];

    SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS, "0");
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");
    SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
    SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON, "1");
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) != 0) { SDL_Log("SDL_Init: %s", SDL_GetError()); return 1; }
    IMG_Init(IMG_INIT_PNG);
    TTF_Init();

    Uint32 wf = SDL_WINDOW_SHOWN;
#ifdef __ANDROID__
    wf |= SDL_WINDOW_FULLSCREEN;
#endif
    gWin = SDL_CreateWindow("Fireline", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1280, 720, wf);
    if (!gWin) { SDL_Log("window: %s", SDL_GetError()); return 1; }
    gR = SDL_CreateRenderer(gWin, -1, gShotDir.empty() ? (SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC) : SDL_RENDERER_SOFTWARE);
    if (!gR) gR = SDL_CreateRenderer(gWin, -1, SDL_RENDERER_SOFTWARE);
    if (!gR) { SDL_Log("renderer: %s", SDL_GetError()); return 1; }
    int ww, wh;
    SDL_GetWindowSize(gWin, &ww, &wh);
    gW = (int)clampf(720.f * ww / std::max(1, wh), 1280, 1600);
    SDL_RenderSetLogicalSize(gR, gW, gH);
    SDL_SetRenderDrawBlendMode(gR, SDL_BLENDMODE_BLEND);

    fS = TTF_OpenFont(asset("fonts/DejaVuSans.ttf").c_str(), 24);
    fM = TTF_OpenFont(asset("fonts/DejaVuSans-Bold.ttf").c_str(), 32);
    fL = TTF_OpenFont(asset("fonts/DejaVuSans-Bold.ttf").c_str(), 46);
    if (!fS || !fM || !fL) { SDL_Log("font: %s", TTF_GetError()); return 1; }

    SDL_AudioSpec want = {}, have;
    want.freq = 22050; want.format = AUDIO_S16SYS; want.channels = 1; want.samples = 1024; want.callback = audioCb;
    gAudio = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);
    if (gAudio) SDL_PauseAudioDevice(gAudio, 0);

    loadPrefs();
    genDecor();
    for (int i = 0; i < 40; i++) gEmbers.push_back({rnd(0, (float)gW), rnd(0, (float)gH), rnd(20, 70), rnd(14, 34), rnd(0, 6)});
    resetRun();
    gotoTitle();

    Uint64 last = SDL_GetPerformanceCounter();
    long long frame = 0;
    while (!gQuit) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            float lx, ly;
            switch (e.type) {
                case SDL_QUIT: gQuit = true; break;
                case SDL_FINGERDOWN: toLogical(e.tfinger.x, e.tfinger.y, lx, ly); ptrDown(e.tfinger.fingerId, lx, ly); break;
                case SDL_FINGERMOTION: toLogical(e.tfinger.x, e.tfinger.y, lx, ly); ptrMove(e.tfinger.fingerId, lx, ly); break;
                case SDL_FINGERUP: toLogical(e.tfinger.x, e.tfinger.y, lx, ly); ptrUp(e.tfinger.fingerId, lx, ly); break;
                case SDL_MOUSEBUTTONDOWN:
                    if (e.button.which != SDL_TOUCH_MOUSEID) { SDL_RenderWindowToLogical(gR, e.button.x, e.button.y, &lx, &ly); ptrDown(-1, lx, ly); }
                    break;
                case SDL_MOUSEMOTION:
                    if (e.motion.which != SDL_TOUCH_MOUSEID) { SDL_RenderWindowToLogical(gR, e.motion.x, e.motion.y, &lx, &ly); ptrMove(-1, lx, ly); }
                    break;
                case SDL_MOUSEBUTTONUP:
                    if (e.button.which != SDL_TOUCH_MOUSEID) { SDL_RenderWindowToLogical(gR, e.button.x, e.button.y, &lx, &ly); ptrUp(-1, lx, ly); }
                    break;
                case SDL_KEYDOWN:
                    if (e.key.repeat) break;
                    if (e.key.keysym.sym == SDLK_ESCAPE || e.key.keysym.sym == SDLK_AC_BACK) {
                        if (gState == ST_PLAY) gPauseReq = true;
                        else if (gState == ST_PAUSE) setState(ST_PLAY);
                        else if (gState == ST_STORY) { sfx("skip", 0.8f); endStory(); }
                    } else if ((e.key.keysym.sym == SDLK_RETURN || e.key.keysym.sym == SDLK_SPACE) && gState == ST_STORY) nextLine();
                    break;
                case SDL_APP_WILLENTERBACKGROUND: if (gState == ST_PLAY) gPauseReq = true; break;
            }
        }
        Uint64 now = SDL_GetPerformanceCounter();
        float dt = (float)(now - last) / (float)SDL_GetPerformanceFrequency();
        last = now;
        if (dt > 0.05f) dt = 0.05f;

        if (!gShotDir.empty()) {  // scripted run for screenshots
            dt = 1.f / 60;
            if (frame == 6) shot("01_title");
            if (frame == 8) { gPipMode = false; resetRun(); startStory(INTRO, 6, [] { startPlay(); }); }
            if (frame == 60) shot("02_story_narration");
            if (frame == 61) nextLine();
            if (frame == 120) shot("03_story_rin");
            if (frame == 121) nextLine();
            if (frame == 180) shot("04_story_pip");
            if (frame == 181) endStory();
            if (frame > 200 && frame < 1200) { gSimFire = true; gSimMx = std::cos(frame * 0.02f) * 0.8f; gSimMy = std::sin(frame * 0.02f) * 0.8f; }
            if (frame == 620) shot("05_play");
            if (frame == 700) { P.xp = P.xpNext; }
            if (frame == 730) shot("06_levelup");
            if (frame == 731 && gState == ST_LEVELUP) { applyUpgrade(gCards[0]); setState(ST_PLAY); }
            if (frame == 1000) { shot("07_play2"); gKills = 12; }
            if (frame == 1010) { P.hp = 0; }
            if (frame == 1080) { shot("08_gameover"); gQuit = true; }
        }
        frameUpdate(dt);
        SDL_RenderPresent(gR);
        frame++;
    }
    if (gAudio) SDL_CloseAudioDevice(gAudio);
    SDL_Quit();
    return 0;
}
