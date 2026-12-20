#include "GameRender.hpp"
#include "Game.hpp"
#include <SDL2/SDL_image.h>
#include <unordered_map>
#include <cmath>
#include <cstdio>

namespace GameRender
{

    // Dual-renderer texture caches (each SDL_Renderer on Wii U owns its own GPU textures)
    static std::unordered_map<std::string, SDL_Texture *> tvTex;
    static std::unordered_map<std::string, SDL_Texture *> drcTex;

    static TTF_Font *fontLarge = nullptr;
    static TTF_Font *fontMed = nullptr;
    static TTF_Font *fontSmall = nullptr;
    static TTF_Font *fontTiny = nullptr;

    static SDL_Texture *loadTex(SDL_Renderer *ren, std::unordered_map<std::string, SDL_Texture *> &cache, const std::string &filename)
    {
        auto it = cache.find(filename);
        if (it != cache.end())
            return it->second;
        std::string path = "fs:/vol/content/img/" + filename;
        SDL_Surface *surf = IMG_Load(path.c_str());
        if (!surf)
        {
            cache[filename] = nullptr;
            return nullptr;
        }
        SDL_Texture *tex = SDL_CreateTextureFromSurface(ren, surf);
        SDL_FreeSurface(surf);
        cache[filename] = tex;
        return tex;
    }

    bool InitAssets(SDL_Renderer *tvRen, SDL_Renderer *drcRen)
    {
        fontLarge = TTF_OpenFont("fs:/vol/content/font.ttf", 26);
        fontMed = TTF_OpenFont("fs:/vol/content/font.ttf", 19);
        fontSmall = TTF_OpenFont("fs:/vol/content/font.ttf", 14);
        fontTiny = TTF_OpenFont("fs:/vol/content/font.ttf", 12);

        const char *preload[] = {
            "perfectCookie.png", "imperfectCookie.png", "goldCookie.png", "wrathCookie.png",
            "icons.png", "bgBlue.jpg", "grandmas1.jpg", "grandmas2.jpg", "grandmas3.jpg",
            "darkNoise.png", "shine.png", "shadedBorders.png", "shadedBordersGold.png",
            "shadedBordersRed.png", "smallCookies.png", "cursor.png", "wrinkler.png",
            "winterWrinkler.png", "milkWave.png", "chocolateMilkWave.png", "raspberryWave.png",
            "orangeWave.png", "caramelWave.png", "santa.png", "frostedReindeer.png",
            "panelVertical.png", "panelHorizontal.png", "storeTile.jpg", "upgradeFrame.png",
            "cursoricon.png", "grandmaIcon.png", "grandmaIconB.png", "grandmaIconC.png",
            "grandmaIconD.png", "farmIcon.png", "factoryIcon.png", "mineIcon.png",
            "shipmentIcon.png", "alchemylabIcon.png", "portalIcon.png", "timemachineIcon.png",
            "antimattercondenserIcon.png", "grandma.png", "farm.png", "factory.png",
            "mine.png", "shipment.png", "alchemylab.png", "portal.png", "timemachine.png",
            "antimattercondenser.png", "grandmaBackground.png", "farmBackground.png",
            "factoryBackground.png", "mineBackground.png", "shipmentBackground.png",
            "alchemylabBackground.png", "portalBackground.png", "timemachineBackground.png",
            "antimattercondenserBackground.png"};

        for (const char *p : preload)
        {
            loadTex(tvRen, tvTex, p);
            loadTex(drcRen, drcTex, p);
        }
        return true;
    }

    void FreeAssets()
    {
        for (auto &kv : tvTex)
            if (kv.second)
                SDL_DestroyTexture(kv.second);
        for (auto &kv : drcTex)
            if (kv.second)
                SDL_DestroyTexture(kv.second);
        tvTex.clear();
        drcTex.clear();
        if (fontLarge)
            TTF_CloseFont(fontLarge);
        if (fontMed)
            TTF_CloseFont(fontMed);
        if (fontSmall)
            TTF_CloseFont(fontSmall);
        if (fontTiny)
            TTF_CloseFont(fontTiny);
    }

    struct CachedText { SDL_Texture* tex; int w; int h; };
static std::unordered_map<std::string, CachedText> staticTextCache;
static std::unordered_map<std::string, CachedText> dynamicTextCache;

static void drawText(SDL_Renderer* ren, TTF_Font* font, const std::string& txt, int x, int y, SDL_Color col, bool center = false, int maxW = 0, bool isDynamic = false) {
    if (!font || txt.empty()) return;
    char keyBuf[64];
    std::snprintf(keyBuf, sizeof(keyBuf), "%p_%d_%02x%02x%02x_", (void*)font, maxW, col.r, col.g, col.b);
    std::string key = std::string(keyBuf) + txt;

    auto& cache = isDynamic ? dynamicTextCache : staticTextCache;
    auto it = cache.find(key);
    if (it == cache.end()) {
        if (isDynamic && cache.size() > 64) {
            for (auto& kv : cache) if (kv.second.tex) SDL_DestroyTexture(kv.second.tex);
            cache.clear();
        } else if (!isDynamic && cache.size() > 600) {
            for (auto& kv : cache) if (kv.second.tex) SDL_DestroyTexture(kv.second.tex);
            cache.clear();
        }
        SDL_Surface* surf = (maxW > 0)
            ? TTF_RenderUTF8_Blended_Wrapped(font, txt.c_str(), col, maxW)
            : TTF_RenderUTF8_Blended(font, txt.c_str(), col);
        if (!surf) return;
        SDL_Texture* tex = SDL_CreateTextureFromSurface(ren, surf);
        it = cache.emplace(std::move(key), CachedText{tex, surf->w, surf->h}).first;
        SDL_FreeSurface(surf);
    }
    if (!it->second.tex) return;
    SDL_Rect dst = { x, y, it->second.w, it->second.h };
    if (center) dst.x -= it->second.w / 2;
    SDL_RenderCopy(ren, it->second.tex, nullptr, &dst);
}

static void drawTiled(SDL_Renderer *ren, SDL_Texture *tex, int x, int y, int w, int h, int tileW, int tileH)
    {
        if (!tex)
            return;
        for (int ty = y; ty < y + h; ty += tileH)
        {
            for (int tx = x; tx < x + w; tx += tileW)
            {
                SDL_Rect dst = {tx, ty, tileW, tileH};
                SDL_RenderCopy(ren, tex, nullptr, &dst);
            }
        }
    }

    static void drawIcon(SDL_Renderer *ren, SDL_Texture *icons, int col, int row, int x, int y, int size = 48)
    {
        if (!icons)
            return;
        SDL_Rect src = {col * 48, row * 48, 48, 48};
        SDL_Rect dst = {x, y, size, size};
        SDL_RenderCopy(ren, icons, &src, &dst);
    }

    // Shared Left-Pane Cookie & Milk Renderer (Used on TV Left Column & DRC Tab 0)
    static void drawCookieZone(SDL_Renderer *ren, std::unordered_map<std::string, SDL_Texture *> &cache, int zoneX, int zoneY, int zoneW, int zoneH)
    {
        SDL_Rect clip = {zoneX, zoneY, zoneW, zoneH};
        SDL_RenderSetClipRect(ren, &clip);

        // Background (Blue or Grandma flesh stages)
        const char *bgName = "bgBlue.jpg";
        if (Game::elderWrath >= 3)
            bgName = "grandmas3.jpg";
        else if (Game::elderWrath == 2)
            bgName = "grandmas2.jpg";
        else if (Game::elderWrath == 1)
            bgName = "grandmas1.jpg";
        drawTiled(ren, loadTex(ren, cache, bgName), zoneX, zoneY, zoneW, zoneH, 512, 512);

        int cx = zoneX + zoneW / 2;
        int cy = zoneY + (int)(zoneH * 0.44f);

        // Rotating Shine
        SDL_Texture *shine = loadTex(ren, cache, "shine.png");
        if (shine)
        {
            int s = (zoneW < 400) ? 340 : 440;
            SDL_Rect dst = {cx - s / 2, cy - s / 2, s, s};
            double angle = std::fmod(Game::T * 0.5, 360.0);
            SDL_SetTextureAlphaMod(shine, 130);
            SDL_RenderCopyEx(ren, shine, nullptr, &dst, angle, nullptr, SDL_FLIP_NONE);
            SDL_SetTextureAlphaMod(shine, 255);
        }

        // Orbiting Cursors
        if (Game::prefs.cursors && Game::ObjectIndex.count("Cursor"))
        {
            SDL_Texture *curTex = loadTex(ren, cache, "cursor.png");
            int amt = std::min(200, Game::Objects[Game::ObjectIndex["Cursor"]].amount);
            for (int i = 0; i < amt; ++i)
            {
                int ring = i / 50;
                double a = std::fmod(i + 0.5 * ring, 50.0) / 50.0;
                double deg = -(a * 360.0) - (Game::prefs.fancy ? Game::T * 0.1 : 0.0);
                double rad = deg * M_PI / 180.0;
                double dist = 115.0 + ring * 14.0;
                int px = cx + (int)(std::sin(rad) * dist) - 16;
                int py = cy + (int)(std::cos(rad) * dist) - 16;
                if (curTex)
                {
                    SDL_Rect dst = {px, py, 32, 32};
                    SDL_RenderCopyEx(ren, curTex, nullptr, &dst, -deg + 180.0, nullptr, SDL_FLIP_NONE);
                }
            }
        }

        // Big Cookie
        const char *cookieSprite = (Game::elderWrath > 0) ? "imperfectCookie.png" : "perfectCookie.png";
        SDL_Texture *cookieTex = loadTex(ren, cache, cookieSprite);
        if (cookieTex)
        {
            int baseSize = (zoneW < 400) ? 210 : 230;
            int sz = (int)(baseSize * Game::BigCookieSize);
            SDL_Rect dst = {cx - sz / 2, cy - sz / 2, sz, sz};
            SDL_RenderCopy(ren, cookieTex, nullptr, &dst);
        }

        // Wrinklers
        SDL_Texture *wTex = loadTex(ren, cache, (Game::season == "christmas") ? "winterWrinkler.png" : "wrinkler.png");
        if (wTex)
        {
            for (const auto &w : Game::wrinklers)
            {
                if (w.phase > 0)
                {
                    double d = 105.0 * (2.0 - w.close);
                    double rad = w.r * M_PI / 180.0;
                    int wx = cx + (int)(std::sin(rad) * d);
                    int wy = cy + (int)(std::cos(rad) * d);
                    SDL_Rect dst = {wx - 40, wy - 10, 80, 160};
                    SDL_Point pivot = {40, 10};
                    SDL_SetTextureAlphaMod(wTex, (Uint8)(w.close * 255));
                    SDL_RenderCopyEx(ren, wTex, nullptr, &dst, -w.r, &pivot, SDL_FLIP_NONE);
                    SDL_SetTextureAlphaMod(wTex, 255);
                }
            }
        }

        // Santa (Bottom-Left)
        if (Game::Has("A festive hat"))
        {
            SDL_Texture *santaTex = loadTex(ren, cache, "santa.png");
            if (santaTex)
            {
                SDL_Rect src = {96 * Game::santaLevel, 0, 96, 96};
                SDL_Rect dst = {zoneX + 8, zoneY + zoneH - 104, 96, 96};
                SDL_RenderCopy(ren, santaTex, &src, &dst);
            }
        }

        // Milk Wave Overlay
        if (Game::prefs.milk && Game::milkHd > 0.01)
        {
            const char *milkPics[] = {"milkWave.png", "chocolateMilkWave.png", "raspberryWave.png", "orangeWave.png", "caramelWave.png"};
            int mIdx = std::min(4, (int)std::floor(Game::milkProgress));
            SDL_Texture *mTex = loadTex(ren, cache, milkPics[mIdx]);
            if (mTex)
            {
                int waveShift = (Game::T * 2) % 480;
                int milkY = zoneY + zoneH - (int)(Game::milkHd * zoneH);
                SDL_SetTextureAlphaMod(mTex, 215);
                drawTiled(ren, mTex, zoneX - 480 + waveShift, milkY, zoneW + 960, zoneH - (milkY - zoneY) + 480, 480, 480);
                SDL_SetTextureAlphaMod(mTex, 255);
            }
        }

        // Falling Cookie Particles & +Click Numbers
        SDL_Texture *smallCookie = loadTex(ren, cache, "smallCookies.png");
        for (const auto &p : Game::particles)
        {
            if (p.life != -1)
            {
                int px = zoneX + (int)p.x;
                int py = zoneY + (int)p.y;
                if (!p.text.empty())
                {
                    drawText(ren, fontMed, p.text, px, py, SDL_Color{255, 255, 255, 255}, true);
                }
                else if (smallCookie)
                {
                    SDL_Rect src = {(p.picId % 8) * 64, 0, 64, 64};
                    int sz = (int)(48 * p.size);
                    SDL_Rect dst = {px - sz / 2, py - sz / 2, sz, sz};
                    SDL_RenderCopyEx(ren, smallCookie, &src, &dst, p.r, nullptr, SDL_FLIP_NONE);
                }
            }
        }

        // Cookie Banner (Top of Left Pane)
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(ren, 0, 0, 0, 140);
        SDL_Rect banner = {zoneX, zoneY + 18, zoneW, 64};
        SDL_RenderFillRect(ren, &banner);

        SDL_Color white = {255, 255, 255, 255};
        SDL_Color subCol = (Game::cpsSucked > 0) ? SDL_Color{255, 110, 110, 255} : SDL_Color{200, 230, 255, 255};
        drawText(ren, fontLarge, Game::Beautify(std::round(Game::cookiesd)) + " cookies", cx, zoneY + 22, white, true, 0, true);
        drawText(ren, fontSmall, "per second: " + Game::Beautify(Game::cookiesPs * (1.0 - Game::cpsSucked), 1), cx, zoneY + 54, subCol, true, 0, true);
        // Shaded Borders
        const char *borderPic = "shadedBorders.png";
        if (Game::clickFrenzy > 0 || (Game::frenzy > 0 && Game::frenzyPower >= 1.0))
            borderPic = "shadedBordersGold.png";
        else if (Game::frenzy > 0)
            borderPic = "shadedBordersRed.png";
        SDL_Texture *borderTex = loadTex(ren, cache, borderPic);
        if (borderTex)
        {
            SDL_Rect bDst = {zoneX, zoneY, zoneW, zoneH};
            SDL_RenderCopy(ren, borderTex, nullptr, &bDst);
        }
        SDL_RenderSetClipRect(ren, nullptr);
    }
    // =========================================================================
    // TV RENDER (1280x720 Desktop 3-Column Layout + Left-Stick/Wiimote Cursor)
    // =========================================================================
    void RenderTV(SDL_Renderer *ren, RenderState &rs)
    {
        SDL_SetRenderDrawColor(ren, 12, 18, 28, 255);
        SDL_RenderClear(ren);
        rs.showTooltip = false;
        // 1. Left Column (0..380): Big Cookie, Milk, Cursors, Wrinklers, Santa
        drawCookieZone(ren, tvTex, 0, 0, 380, 720);
        // 2. Middle Column (396..964): Top News Ticker + Visual Building Rows / Menu
        SDL_Texture *darkNoise = loadTex(ren, tvTex, "darkNoise.png");
        drawTiled(ren, darkNoise, 396, 0, 568, 720, 256, 256);
        // Top Bar / News Ticker & Menu Tabs
        SDL_SetRenderDrawColor(ren, 0, 0, 0, 190);
        SDL_Rect tickerRect = {396, 0, 568, 86};
        SDL_RenderFillRect(ren, &tickerRect);
        drawText(ren, fontSmall, Game::Ticker, 680, 10, SDL_Color{235, 235, 235, 255}, true, 540);
        // TV Top Navigation Buttons (Buildings | Options | Stats | Reset)
        const char *tabLabels[] = {"Buildings", "Options", "Stats", "Ascend"};
        const char *tabKeys[] = {"", "prefs", "stats", "reset"};
        for (int i = 0; i < 4; ++i)
        {
            SDL_Rect btn = {412 + i * 136, 54, 126, 26};
            bool active = (Game::tvMenu == tabKeys[i]);
            SDL_SetRenderDrawColor(ren, active ? 90 : 35, active ? 130 : 45, active ? 175 : 65, 255);
            SDL_RenderFillRect(ren, &btn);
            SDL_SetRenderDrawColor(ren, 180, 180, 180, 255);
            SDL_RenderDrawRect(ren, &btn);
            drawText(ren, fontSmall, tabLabels[i], btn.x + 63, btn.y + 4, SDL_Color{255, 255, 255, 255}, true);
        }
        SDL_Rect midClip = {396, 90, 568, 630};
        SDL_RenderSetClipRect(ren, &midClip);
        if (Game::tvMenu == "")
        {
            // Building Visual Rows (Grandma -> Antimatter Condenser)
            int yOff = 96 - (int)rs.tvScrollMiddle;
            for (size_t i = 1; i < Game::Objects.size(); ++i)
            {
                const auto &obj = Game::Objects[i];
                if (obj.amount <= 0)
                    continue;
                SDL_Rect rowRect = {404, yOff, 552, 92};
                SDL_Texture *bgTex = loadTex(ren, tvTex, obj.background + ".png");
                if (bgTex)
                    drawTiled(ren, bgTex, rowRect.x, rowRect.y, rowRect.w, rowRect.h, 256, 92);
                SDL_Texture *spriteTex = loadTex(ren, tvTex, obj.pic + ".png");
                int drawCount = std::min(obj.amount, 28);
                for (int k = 0; k < drawCount; ++k)
                {
                    int sx = rowRect.x + 12 + (k % 14) * 36 + (k / 14) * 14;
                    int sy = rowRect.y + 12 + (k / 14) * 26;
                    if (spriteTex)
                    {
                        SDL_Rect sDst = {sx, sy, 48, 48};
                        SDL_RenderCopy(ren, spriteTex, nullptr, &sDst);
                    }
                }
                // Info badge & Sell 1 button
                SDL_SetRenderDrawColor(ren, 0, 0, 0, 175);
                SDL_Rect badge = {rowRect.x + 6, rowRect.y + 62, 340, 24};
                SDL_RenderFillRect(ren, &badge);
                drawText(ren, fontTiny, obj.name + ": " + std::to_string(obj.amount) + " (" + Game::Beautify(obj.storedTotalCps, 1) + " CpS)",
                         badge.x + 6, badge.y + 4, SDL_Color{255, 255, 255, 255});
                SDL_Rect sellBtn = {rowRect.x + 476, rowRect.y + 62, 68, 24};
                SDL_SetRenderDrawColor(ren, 120, 40, 40, 230);
                SDL_RenderFillRect(ren, &sellBtn);
                drawText(ren, fontTiny, "Sell 1", sellBtn.x + 34, sellBtn.y + 4, SDL_Color{255, 255, 255, 255}, true);
                yOff += 100;
            }
        }
        else if (Game::tvMenu == "prefs")
        {
            int y = 110;
            drawText(ren, fontLarge, "Options & Save", 420, y, SDL_Color{255, 255, 255, 255});
            y += 45;
            const char *opts[] = {
                Game::prefs.particles ? "Particles: ON" : "Particles: OFF",
                Game::prefs.numbers ? "Click Numbers: ON" : "Click Numbers: OFF",
                Game::prefs.milk ? "Milk Wave: ON" : "Milk Wave: OFF",
                Game::prefs.cursors ? "Cursors: ON" : "Cursors: OFF",
                "Save Game to SD Card",
                "Wipe Save (Hard Reset)"};
            for (int i = 0; i < 6; ++i)
            {
                SDL_Rect b = {420, y + i * 48, 300, 38};
                SDL_SetRenderDrawColor(ren, (i == 5) ? 130 : 45, 55, 75, 255);
                SDL_RenderFillRect(ren, &b);
                SDL_RenderDrawRect(ren, &b);
                drawText(ren, fontMed, opts[i], b.x + 14, b.y + 8, SDL_Color{255, 255, 255, 255});
            }
        }
        else if (Game::tvMenu == "stats")
        {
            int y = 110;
            drawText(ren, fontLarge, "Statistics", 420, y, SDL_Color{255, 255, 255, 255});
            y += 40;
            drawText(ren, fontSmall, "Cookies in bank: " + Game::Beautify(Game::cookies), 420, y, SDL_Color{220, 220, 220, 255});
            y += 24;
            drawText(ren, fontSmall, "Cookies baked (this game): " + Game::Beautify(Game::cookiesEarned), 420, y, SDL_Color{220, 220, 220, 255});
            y += 24;
            drawText(ren, fontSmall, "Cookies baked (all time): " + Game::Beautify(Game::cookiesEarned + Game::cookiesReset), 420, y, SDL_Color{220, 220, 220, 255});
            y += 24;
            drawText(ren, fontSmall, "Buildings owned: " + std::to_string(Game::BuildingsOwned), 420, y, SDL_Color{220, 220, 220, 255});
            y += 24;
            drawText(ren, fontSmall, "Cookies per second: " + Game::Beautify(Game::cookiesPs, 1), 420, y, SDL_Color{220, 220, 220, 255});
            y += 24;
            drawText(ren, fontSmall, "Cookies per click: " + Game::Beautify(Game::computedMouseCps, 1), 420, y, SDL_Color{220, 220, 220, 255});
            y += 24;
            drawText(ren, fontSmall, "Cookie clicks: " + Game::Beautify((double)Game::cookieClicks), 420, y, SDL_Color{220, 220, 220, 255});
            y += 24;
            drawText(ren, fontSmall, "Golden cookie clicks: " + std::to_string(Game::goldenClicks), 420, y, SDL_Color{220, 220, 220, 255});
            y += 24;
            drawText(ren, fontSmall, "Heavenly chips: " + Game::Beautify(Game::heavenlyChips), 420, y, SDL_Color{150, 220, 255, 255});
            y += 24;
            drawText(ren, fontSmall, "Upgrades unlocked: " + std::to_string(Game::UpgradesOwned) + "/" + std::to_string(Game::Upgrades.size()), 420, y, SDL_Color{220, 220, 220, 255});
            y += 24;
            drawText(ren, fontSmall, "Achievements unlocked: " + std::to_string(Game::AchievementsOwned) + "/" + std::to_string(Game::Achievements.size()), 420, y, SDL_Color{220, 220, 220, 255});
            y += 24;
        }
        else if (Game::tvMenu == "reset")
        {
            double nextChips = Game::HowMuchPrestige(Game::cookiesEarned + Game::cookiesReset);
            double gain = std::max(0.0, nextChips - Game::heavenlyChips);
            drawText(ren, fontLarge, "Ascend / Soft Reset", 420, 120, SDL_Color{255, 220, 120, 255});
            drawText(ren, fontSmall, "Resetting sacrifices your cookies and buildings, but keeps your achievements and grants Heavenly Chips (+2% CpS each).", 420, 165, SDL_Color{220, 220, 220, 255}, false, 500);
            drawText(ren, fontMed, "Heavenly chips on reset: +" + Game::Beautify(gain), 420, 230, SDL_Color{120, 255, 160, 255});
            SDL_Rect confirmBtn = {420, 280, 240, 44};
            SDL_SetRenderDrawColor(ren, 40, 120, 70, 255);
            SDL_RenderFillRect(ren, &confirmBtn);
            SDL_RenderDrawRect(ren, &confirmBtn);
            drawText(ren, fontMed, "Reset Now", confirmBtn.x + 120, confirmBtn.y + 10, SDL_Color{255, 255, 255, 255}, true);
        }
        SDL_RenderSetClipRect(ren, nullptr);
        // Vertical Panel Separators
        SDL_Texture *sepV = loadTex(ren, tvTex, "panelVertical.png");
        if (sepV)
        {
            drawTiled(ren, sepV, 380, 0, 16, 720, 16, 256);
            drawTiled(ren, sepV, 964, 0, 16, 720, 16, 256);
        }
        // 3. Right Column (980..1280): Store (Upgrades Grid + 10 Buildings)
        drawTiled(ren, darkNoise, 980, 0, 300, 720, 256, 256);
        drawText(ren, fontLarge, "Store", 1130, 8, SDL_Color{255, 255, 255, 255}, true);
        // Upgrades Grid (Top 2 rows = up to 10 crates)
        SDL_Texture *iconsTex = loadTex(ren, tvTex, "icons.png");
        SDL_Texture *frameTex = loadTex(ren, tvTex, "upgradeFrame.png");
        int maxCrates = std::min(10, (int)Game::UpgradesInStore.size());
        for (int i = 0; i < maxCrates; ++i)
        {
            int uId = Game::UpgradesInStore[i];
            const auto &up = Game::Upgrades[uId];
            int cx = 980 + (i % 5) * 60;
            int cy = 44 + (i / 5) * 60;
            bool afford = Game::cookies >= up.getPrice();
            SDL_SetRenderDrawColor(ren, afford ? 40 : 15, afford ? 40 : 15, afford ? 45 : 20, 255);
            SDL_Rect box = {cx, cy, 60, 60};
            SDL_RenderFillRect(ren, &box);
            if (iconsTex)
            {
                SDL_SetTextureAlphaMod(iconsTex, afford ? 255 : 120);
                drawIcon(ren, iconsTex, up.iconX, up.iconY, cx + 6, cy + 6, 48);
                SDL_SetTextureAlphaMod(iconsTex, 255);
            }
            if (frameTex)
                SDL_RenderCopy(ren, frameTex, nullptr, &box);
            if (rs.tvCursorX >= cx && rs.tvCursorX < cx + 60 && rs.tvCursorY >= cy && rs.tvCursorY < cy + 60)
            {
                rs.showTooltip = true;
                rs.hoverTitle = up.name;
                rs.hoverPrice = Game::Beautify(up.getPrice());
                rs.hoverDesc = up.desc;
            }
        }
        // Store Buildings List (y = 172..720)
        SDL_Texture *storeTile = loadTex(ren, tvTex, "storeTile.jpg");
        SDL_Rect storeClip = {980, 172, 300, 548};
        SDL_RenderSetClipRect(ren, &storeClip);
        for (size_t i = 0; i < Game::Objects.size(); ++i)
        {
            const auto &obj = Game::Objects[i];
            int by = 172 + (int)i * 54 - (int)rs.tvScrollRight;
            SDL_Rect card = {980, by, 300, 54};
            bool afford = Game::cookies >= obj.getPrice();
            if (storeTile)
            {
                SDL_Rect src = {0, (int)(i % 4) * 64, 300, 64};
                SDL_SetTextureAlphaMod(storeTile, afford ? 255 : 135);
                SDL_RenderCopy(ren, storeTile, &src, &card);
                SDL_SetTextureAlphaMod(storeTile, 255);
            }
            const char *iconFile = obj.icon.c_str();
            if (obj.name == "Grandma")
            {
                const char *gIcons[] = {"grandmaIcon.png", "grandmaIconB.png", "grandmaIconC.png", "grandmaIconD.png"};
                iconFile = gIcons[std::min(3, Game::elderWrath)];
            }
            else
            {
                static std::string tmpIcon;
                tmpIcon = obj.icon + ".png";
                iconFile = tmpIcon.c_str();
            }
            SDL_Texture *bIcon = loadTex(ren, tvTex, iconFile);
            if (bIcon)
            {
                SDL_Rect iDst = {984, by + 3, 48, 48};
                SDL_RenderCopy(ren, bIcon, nullptr, &iDst);
            }
            SDL_Color nameCol = afford ? SDL_Color{255, 255, 255, 255} : SDL_Color{170, 170, 170, 255};
            SDL_Color priceCol = afford ? SDL_Color{105, 255, 105, 255} : SDL_Color{255, 105, 105, 255};
            drawText(ren, fontMed, obj.name, 1040, by + 5, nameCol);
            drawText(ren, fontSmall, Game::Beautify(obj.getPrice()), 1040, by + 29, priceCol);
            if (obj.amount > 0)
            {
                drawText(ren, fontLarge, std::to_string(obj.amount), 1235, by + 12, SDL_Color{220, 220, 220, 160});
            }
            if (rs.tvCursorX >= card.x && rs.tvCursorX < card.x + card.w && rs.tvCursorY >= card.y && rs.tvCursorY < card.y + card.h)
            {
                rs.showTooltip = true;
                rs.hoverTitle = obj.name + " (owned: " + std::to_string(obj.amount) + ")";
                rs.hoverPrice = Game::Beautify(obj.getPrice());
                rs.hoverDesc = obj.desc + " Each produces " + Game::Beautify(obj.storedCps, 1) + " CpS.";
            }
        }
        SDL_RenderSetClipRect(ren, nullptr);
        // Golden Cookie / Wrath Cookie & Reindeer Popups
        if (Game::goldenCookie.life > 0)
        {
            SDL_Texture *gTex = loadTex(ren, tvTex, Game::goldenCookie.wrath ? "wrathCookie.png" : "goldCookie.png");
            if (gTex)
            {
                SDL_Rect dst = {(int)Game::goldenCookie.x, (int)Game::goldenCookie.y, 96, 96};
                SDL_RenderCopy(ren, gTex, nullptr, &dst);
            }
        }
        if (Game::seasonPopup.life > 0)
        {
            SDL_Texture *rTex = loadTex(ren, tvTex, "frostedReindeer.png");
            if (rTex)
            {
                SDL_Rect dst = {(int)Game::seasonPopup.x, (int)Game::seasonPopup.y, 128, 128};
                SDL_RenderCopy(ren, rTex, nullptr, &dst);
            }
        }
        // Floating Text Popups (Bottom Center)
        int popY = 660;
        for (const auto &tp : Game::textParticles)
        {
            if (tp.life != -1)
            {
                drawText(ren, fontMed, tp.text, 640 + (int)tp.x, popY, SDL_Color{255, 240, 150, 255}, true);
                popY -= 32;
            }
        }
        // Hover Tooltip Box
        if (rs.showTooltip)
        {
            int tx = std::min(910, std::max(10, (int)rs.tvCursorX - 340));
            int ty = std::min(580, std::max(10, (int)rs.tvCursorY));
            SDL_Rect tt = {tx, ty, 330, 115};
            SDL_SetRenderDrawColor(ren, 12, 10, 10, 240);
            SDL_RenderFillRect(ren, &tt);
            SDL_SetRenderDrawColor(ren, 200, 180, 90, 255);
            SDL_RenderDrawRect(ren, &tt);
            drawText(ren, fontSmall, rs.hoverTitle, tx + 10, ty + 8, SDL_Color{255, 255, 255, 255});
            drawText(ren, fontSmall, "Cost: " + rs.hoverPrice, tx + 10, ty + 28, SDL_Color{110, 255, 110, 255});
            drawText(ren, fontTiny, rs.hoverDesc, tx + 10, ty + 50, SDL_Color{210, 210, 210, 255}, false, 310);
        }
        // TV Virtual Cursor (cursor.png)
        SDL_Texture *handCur = loadTex(ren, tvTex, "cursor.png");
        if (handCur)
        {
            SDL_Rect cDst = {(int)rs.tvCursorX - 6, (int)rs.tvCursorY - 2, 32, 32};
            SDL_RenderCopy(ren, handCur, nullptr, &cDst);
        }
    }
    // =========================================================================
    // GAMEPAD (DRC) RENDER (854x480 Mobile Tabbed View - Touch Controlled)
    // =========================================================================
    void RenderDRC(SDL_Renderer *ren, RenderState &rs)
    {
        SDL_SetRenderDrawColor(ren, 15, 20, 30, 255);
        SDL_RenderClear(ren);
        SDL_Texture *darkNoise = loadTex(ren, drcTex, "darkNoise.png");
        // 1. Compact Top Overlay (y = 0..76)
        drawTiled(ren, darkNoise, 0, 0, 854, 76, 256, 256);
        drawText(ren, fontLarge, Game::Beautify(std::round(Game::cookiesd)) + " cookies  (" + Game::Beautify(Game::cookiesPs * (1.0 - Game::cpsSucked), 1) + " CpS)",
                 427, 8, SDL_Color{255, 255, 255, 255}, true);
        drawText(ren, fontSmall, Game::Ticker, 427, 44, SDL_Color{200, 215, 235, 255}, true, 820);
        // 2. Active Mobile Tab Body (y = 76..420)
        if (Game::drcTab == 0)
        {
            // Tab 0: Big Cookie & Touch Targets
            drawCookieZone(ren, drcTex, 0, 76, 854, 344);
            if (Game::goldenCookie.life > 0)
            {
                SDL_Texture *gTex = loadTex(ren, drcTex, Game::goldenCookie.wrath ? "wrathCookie.png" : "goldCookie.png");
                if (gTex)
                {
                    int gx = (int)(Game::goldenCookie.x * (854.0 / 1280.0));
                    int gy = 84 + (int)(Game::goldenCookie.y * (320.0 / 720.0));
                    SDL_Rect dst = {gx, gy, 84, 84};
                    SDL_RenderCopy(ren, gTex, nullptr, &dst);
                }
            }
            if (Game::seasonPopup.life > 0)
            {
                SDL_Texture *rTex = loadTex(ren, drcTex, "frostedReindeer.png");
                if (rTex)
                {
                    int rx = (int)(Game::seasonPopup.x * (854.0 / 1280.0));
                    SDL_Rect dst = {rx, 180, 104, 104};
                    SDL_RenderCopy(ren, rTex, nullptr, &dst);
                }
            }
        }
        else if (Game::drcTab == 1)
        {
            // Tab 1: Buildings Overview & Quick Sell
            drawTiled(ren, darkNoise, 0, 76, 854, 344, 256, 256);
            for (size_t i = 0; i < Game::Objects.size(); ++i)
            {
                const auto &obj = Game::Objects[i];
                int col = (int)(i % 2);
                int row = (int)(i / 2);
                int bx = 18 + col * 415;
                int by = 88 + row * 64;
                SDL_Rect card = {bx, by, 402, 56};
                SDL_SetRenderDrawColor(ren, obj.amount > 0 ? 42 : 25, obj.amount > 0 ? 58 : 32, obj.amount > 0 ? 78 : 42, 255);
                SDL_RenderFillRect(ren, &card);
                SDL_RenderDrawRect(ren, &card);
                drawText(ren, fontMed, obj.name + " (" + std::to_string(obj.amount) + ")", bx + 12, by + 6, SDL_Color{255, 255, 255, 255});
                drawText(ren, fontSmall, Game::Beautify(obj.storedTotalCps, 1) + " CpS", bx + 12, by + 31, SDL_Color{150, 225, 255, 255});
                if (obj.amount > 0)
                {
                    SDL_Rect sell = {bx + 322, by + 12, 68, 32};
                    SDL_SetRenderDrawColor(ren, 140, 45, 45, 255);
                    SDL_RenderFillRect(ren, &sell);
                    drawText(ren, fontSmall, "Sell 1", sell.x + 34, sell.y + 7, SDL_Color{255, 255, 255, 255}, true);
                }
            }
        }
        else if (Game::drcTab == 2)
        {
            // Tab 2: Store (Upgrades Row + 2x5 Building Touch Grid)
            drawTiled(ren, darkNoise, 0, 76, 854, 344, 256, 256);
            SDL_Texture *iconsTex = loadTex(ren, drcTex, "icons.png");
            SDL_Texture *frameTex = loadTex(ren, drcTex, "upgradeFrame.png");
            int maxU = std::min(13, (int)Game::UpgradesInStore.size());
            for (int i = 0; i < maxU; ++i)
            {
                int uId = Game::UpgradesInStore[i];
                const auto &up = Game::Upgrades[uId];
                int ux = 16 + i * 63;
                int uy = 84;
                bool afford = Game::cookies >= up.getPrice();
                SDL_Rect box = {ux, uy, 60, 60};
                if (iconsTex)
                {
                    SDL_SetTextureAlphaMod(iconsTex, afford ? 255 : 120);
                    drawIcon(ren, iconsTex, up.iconX, up.iconY, ux + 6, uy + 6, 48);
                    SDL_SetTextureAlphaMod(iconsTex, 255);
                }
                if (frameTex)
                    SDL_RenderCopy(ren, frameTex, nullptr, &box);
            }
            for (size_t i = 0; i < Game::Objects.size(); ++i)
            {
                const auto &obj = Game::Objects[i];
                int col = (int)(i % 2);
                int row = (int)(i / 2);
                int bx = 18 + col * 415;
                int by = 152 + row * 52;
                bool afford = Game::cookies >= obj.getPrice();
                SDL_Rect card = {bx, by, 402, 46};
                SDL_SetRenderDrawColor(ren, afford ? 48 : 28, afford ? 75 : 35, afford ? 105 : 48, 255);
                SDL_RenderFillRect(ren, &card);
                SDL_RenderDrawRect(ren, &card);
                SDL_Color pCol = afford ? SDL_Color{105, 255, 105, 255} : SDL_Color{255, 105, 105, 255};
                drawText(ren, fontMed, obj.name, bx + 12, by + 4, SDL_Color{255, 255, 255, 255});
                drawText(ren, fontSmall, Game::Beautify(obj.getPrice()), bx + 12, by + 24, pCol);
                drawText(ren, fontLarge, std::to_string(obj.amount), bx + 350, by + 8, SDL_Color{230, 230, 230, 200});
            }
        }
        else if (Game::drcTab == 3)
        {
            // Tab 3: Mobile Menu & Save Actions
            drawTiled(ren, darkNoise, 0, 76, 854, 344, 256, 256);
            drawText(ren, fontLarge, "Cookie Clicker v1.0403 Wii U", 427, 94, SDL_Color{255, 255, 255, 255}, true);
            drawText(ren, fontSmall, "All-Time Baked: " + Game::Beautify(Game::cookiesEarned + Game::cookiesReset) + " | Heavenly Chips: " + Game::Beautify(Game::heavenlyChips),
                     427, 130, SDL_Color{160, 220, 255, 255}, true);
            const char *mBtns[] = {"Save to SD Card", "Soft Reset (Ascend)", "Toggle Particles", "Toggle Milk"};
            for (int i = 0; i < 4; ++i)
            {
                int bx = 117 + (i % 2) * 320;
                int by = 180 + (i / 2) * 80;
                SDL_Rect b = {bx, by, 300, 60};
                SDL_SetRenderDrawColor(ren, 45, 70, 100, 255);
                SDL_RenderFillRect(ren, &b);
                SDL_RenderDrawRect(ren, &b);
                drawText(ren, fontMed, mBtns[i], bx + 150, by + 18, SDL_Color{255, 255, 255, 255}, true);
            }
        }
        // 3. Bottom 4 Focus Buttons (y = 420..480)
        const char *tabs[] = {"Cookie", "Buildings", "Store", "Menu"};
        for (int i = 0; i < 4; ++i)
        {
            SDL_Rect tRect = {i * 213, 420, (i == 3) ? 215 : 213, 60};
            bool active = (Game::drcTab == i);
            SDL_SetRenderDrawColor(ren, active ? 70 : 25, active ? 115 : 32, active ? 165 : 45, 255);
            SDL_RenderFillRect(ren, &tRect);
            SDL_SetRenderDrawColor(ren, 140, 140, 140, 255);
            SDL_RenderDrawRect(ren, &tRect);
            drawText(ren, fontLarge, tabs[i], tRect.x + tRect.w / 2, 435, SDL_Color{255, 255, 255, 255}, true);
        }
    }
    // =========================================================================
    // Input Dispatchers (TV Cursor vs GamePad Touch)
    // =========================================================================
    void HandleTVClick(RenderState &rs)
    {
        int mx = (int)rs.tvCursorX;
        int my = (int)rs.tvCursorY;
        // 1. Golden Cookie / Reindeer
        if (Game::goldenCookie.life > 0 && mx >= Game::goldenCookie.x && mx <= Game::goldenCookie.x + 96 &&
            my >= Game::goldenCookie.y && my <= Game::goldenCookie.y + 96)
        {
            Game::goldenCookie.click();
            return;
        }
        if (Game::seasonPopup.life > 0 && mx >= Game::seasonPopup.x && mx <= Game::seasonPopup.x + 128 &&
            my >= Game::seasonPopup.y && my <= Game::seasonPopup.y + 128)
        {
            Game::seasonPopup.click();
            return;
        }
        // 2. Left Column (0..380): Santa, Wrinklers, Big Cookie
        if (mx < 380)
        {
            if (Game::Has("A festive hat") && mx >= 8 && mx <= 104 && my >= 616 && my <= 712)
            {
                Game::HandleSantaClick();
                return;
            }
            if (Game::HandleWrinklerClick(mx, my))
                return;
            int dx = mx - 190;
            int dy = my - (int)(720 * 0.44f);
            if (dx * dx + dy * dy <= 125 * 125)
            {
                Game::BigCookieState = 1;
                Game::ClickCookie(mx, my);
                return;
            }
        }
        // 3. Middle Column (396..964): Top Tabs & Menu/Sell Actions
        if (mx >= 396 && mx <= 964)
        {
            const char *tabKeys[] = {"", "prefs", "stats", "reset"};
            for (int i = 0; i < 4; ++i)
            {
                int bx = 412 + i * 136;
                if (mx >= bx && mx <= bx + 126 && my >= 54 && my <= 80)
                {
                    Game::tvMenu = tabKeys[i];
                    return;
                }
            }
            if (Game::tvMenu == "" && my >= 90)
            {
                int yOff = 96 - (int)rs.tvScrollMiddle;
                for (size_t i = 1; i < Game::Objects.size(); ++i)
                {
                    if (Game::Objects[i].amount <= 0)
                        continue;
                    if (mx >= 880 && mx <= 948 && my >= yOff + 62 && my <= yOff + 86)
                    {
                        Game::Objects[i].sell();
                        return;
                    }
                    yOff += 100;
                }
            }
            else if (Game::tvMenu == "prefs")
            {
                for (int i = 0; i < 6; ++i)
                {
                    int by = 155 + i * 48;
                    if (mx >= 420 && mx <= 720 && my >= by && my <= by + 38)
                    {
                        if (i == 0)
                            Game::prefs.particles = !Game::prefs.particles;
                        else if (i == 1)
                            Game::prefs.numbers = !Game::prefs.numbers;
                        else if (i == 2)
                            Game::prefs.milk = !Game::prefs.milk;
                        else if (i == 3)
                            Game::prefs.cursors = !Game::prefs.cursors;
                        else if (i == 4)
                            Game::SaveToSD();
                        else if (i == 5)
                            Game::HardReset();
                        return;
                    }
                }
            }
            else if (Game::tvMenu == "reset")
            {
                if (mx >= 420 && mx <= 660 && my >= 280 && my <= 324)
                {
                    Game::Reset(false);
                    Game::tvMenu = "";
                    return;
                }
            }
        }
        // 4. Right Column (980..1280): Upgrades & Buildings
        if (mx >= 980)
        {
            int maxCrates = std::min(10, (int)Game::UpgradesInStore.size());
            for (int i = 0; i < maxCrates; ++i)
            {
                int cx = 980 + (i % 5) * 60;
                int cy = 44 + (i / 5) * 60;
                if (mx >= cx && mx < cx + 60 && my >= cy && my < cy + 60)
                {
                    Game::Upgrades[Game::UpgradesInStore[i]].buy();
                    return;
                }
            }
            if (my >= 172)
            {
                for (size_t i = 0; i < Game::Objects.size(); ++i)
                {
                    int by = 172 + (int)i * 54 - (int)rs.tvScrollRight;
                    if (my >= by && my < by + 54)
                    {
                        Game::Objects[i].buy();
                        return;
                    }
                }
            }
        }
    }
    void HandleDRCTouch(float normX, float normY, RenderState &rs)
    {
        int tx = (int)(normX * 854.0f);
        int ty = (int)(normY * 480.0f);
        // Bottom 4 Navigation Tabs (y = 420..480)
        if (ty >= 420)
        {
            Game::drcTab = std::min(3, std::max(0, tx / 213));
            return;
        }
        if (Game::drcTab == 0 && ty >= 76)
        {
            if (Game::goldenCookie.life > 0)
            {
                int gx = (int)(Game::goldenCookie.x * (854.0 / 1280.0));
                int gy = 84 + (int)(Game::goldenCookie.y * (320.0 / 720.0));
                if (tx >= gx && tx <= gx + 84 && ty >= gy && ty <= gy + 84)
                {
                    Game::goldenCookie.click();
                    return;
                }
            }
            if (Game::seasonPopup.life > 0)
            {
                int rx = (int)(Game::seasonPopup.x * (854.0 / 1280.0));
                if (tx >= rx && tx <= rx + 104 && ty >= 180 && ty <= 284)
                {
                    Game::seasonPopup.click();
                    return;
                }
            }
            if (Game::Has("A festive hat") && tx >= 8 && tx <= 104 && ty >= 316 && ty <= 412)
            {
                Game::HandleSantaClick();
                return;
            }
            int cx = 427;
            int cy = 76 + (int)(344 * 0.44f);
            int dx = tx - cx;
            int dy = ty - cy;
            if (dx * dx + dy * dy <= 115 * 115)
            {
                Game::BigCookieState = 1;
                Game::ClickCookie(190.0, 290.0);
            }
        }
        else if (Game::drcTab == 1)
        {
            for (size_t i = 0; i < Game::Objects.size(); ++i)
            {
                int col = (int)(i % 2);
                int row = (int)(i / 2);
                int bx = 18 + col * 415;
                int by = 88 + row * 64;
                if (Game::Objects[i].amount > 0 && tx >= bx + 322 && tx <= bx + 390 && ty >= by + 12 && ty <= by + 44)
                {
                    Game::Objects[i].sell();
                    return;
                }
            }
        }
        else if (Game::drcTab == 2)
        {
            int maxU = std::min(13, (int)Game::UpgradesInStore.size());
            for (int i = 0; i < maxU; ++i)
            {
                int ux = 16 + i * 63;
                if (tx >= ux && tx <= ux + 60 && ty >= 84 && ty <= 144)
                {
                    Game::Upgrades[Game::UpgradesInStore[i]].buy();
                    return;
                }
            }
            for (size_t i = 0; i < Game::Objects.size(); ++i)
            {
                int col = (int)(i % 2);
                int row = (int)(i / 2);
                int bx = 18 + col * 415;
                int by = 152 + row * 52;
                if (tx >= bx && tx <= bx + 402 && ty >= by && ty <= by + 46)
                {
                    Game::Objects[i].buy();
                    return;
                }
            }
        }
        else if (Game::drcTab == 3)
        {
            for (int i = 0; i < 4; ++i)
            {
                int bx = 117 + (i % 2) * 320;
                int by = 180 + (i / 2) * 80;
                if (tx >= bx && tx <= bx + 300 && ty >= by && ty <= by + 60)
                {
                    if (i == 0)
                        Game::SaveToSD();
                    else if (i == 1)
                    {
                        Game::Reset(false);
                        Game::drcTab = 0;
                    }
                    else if (i == 2)
                        Game::prefs.particles = !Game::prefs.particles;
                    else if (i == 3)
                        Game::prefs.milk = !Game::prefs.milk;
                    return;
                }
            }
        }
    }
} // namespace GameRender