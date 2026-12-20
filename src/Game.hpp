#pragma once
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <SDL2/SDL_image.h>
#include <string>
#include <vector>
#include <unordered_map>
#include <functional>
#include <cmath>
#include <cstdint>

struct GameObject {
    int id = 0;
    std::string name;
    std::string displayName;
    std::string single;
    std::string plural;
    std::string actionName;
    std::string desc;
    std::string pic;
    std::string icon;
    std::string background;
    double basePrice = 0.0;
    double price = 0.0;
    double totalCookies = 0.0;
    double storedCps = 0.0;
    double storedTotalCps = 0.0;
    int amount = 0;
    int bought = 0;

    std::function<double()> cpsFunc;
    std::function<void()> buyFunction = nullptr;
    std::function<void()> sellFunction = nullptr;

    double getPrice() const;
    void buy();
    void sell();
    void refresh();
};

struct Upgrade {
    int id = 0;
    std::string name;
    std::string desc;
    double basePrice = 0.0;
    int iconX = 0;
    int iconY = 0;
    int unlocked = 0;
    int bought = 0;
    int hide = 0; // 0=show, 3=secret/debug
    int debug = 0;
    double order = 0.0;
    std::string type = ""; // "", "cookie"
    double power = 0.0;

    std::function<void()> buyFunction = nullptr;
    std::function<bool()> clickFunction = nullptr;

    double getPrice() const;
    void buy();
    void earn();
    void toggle();
};

struct Achievement {
    int id = 0;
    std::string name;
    std::string desc;
    int iconX = 0;
    int iconY = 0;
    int won = 0;
    int disabled = 0;
    int hide = 0; // 0=show, 1=hide desc, 2=hide all, 3=shadow
    double order = 0.0;
    std::string category = "none";
};

struct Wrinkler {
    int id = 0;
    double close = 0.0;
    double sucked = 0.0;
    int phase = 0; // 0=inactive, 1=approaching, 2=attached
    double x = 0.0;
    double y = 0.0;
    double r = 0.0;
    double hurt = 0.0;
    int hp = 3;
};

struct GoldenCookie {
    double x = 0.0, y = 0.0;
    int life = 0;
    int time = 0;
    int minTime = 0;
    int maxTime = 0;
    double dur = 13.0;
    int toDie = 1;
    int wrath = 0;
    int chain = 0;
    std::string last = "";

    void reset();
    int getMinTime() const;
    int getMaxTime() const;
    void spawn(int screenW, int screenH);
    void update(int screenW, int screenH);
    std::string chooseOutcome();
    void click();
};

struct SeasonPopup {
    double x = 0.0, y = 0.0;
    int life = 0;
    int time = 0;
    int minTime = 0;
    int maxTime = 0;
    double dur = 4.0;
    int toDie = 1;
    std::string type = "";

    void reset();
    int getMinTime() const;
    int getMaxTime() const;
    void spawn(int screenW, int screenH);
    void update(int screenW, int screenH);
    void click();
};

struct Particle {
    double x = 0.0, y = 0.0;
    double xd = 0.0, yd = 0.0;
    int z = 0;
    double size = 1.0;
    double dur = 2.0;
    int life = -1;
    double r = 0.0;
    std::string pic = "smallCookies.png";
    int picId = 0;
    std::string text = "";
};

struct TextPopup {
    double x = 0.0, y = 0.0;
    int life = -1;
    std::string text = "";
};

struct Prefs {
    int particles = 1;
    int numbers = 1;
    int autosave = 1;
    int milk = 1;
    int fancy = 1;
    int cursors = 1;
};

namespace Game {
    constexpr double version = 1.0403;
    constexpr int fps = 30;

    extern int T;
    extern int drawT;
    extern std::string season;

    // Core Economy
    extern double cookiesEarned;
    extern double cookies;
    extern double cookiesd;
    extern double cookiesPs;
    extern double cookiesReset;
    extern int frenzy;
    extern double frenzyPower;
    extern int clickFrenzy;
    extern long long cookieClicks;
    extern long long goldenClicks;
    extern long long goldenClicksLocal;
    extern long long missedGoldenClicks;
    extern double handmadeCookies;
    extern double milkProgress;
    extern double milkH;
    extern double milkHd;
    extern double heavenlyChips;
    extern int resets;

    // Grandmapocalypse & Seasonal
    extern int elderWrath;
    extern double elderWrathD;
    extern int pledges;
    extern int pledgeT;
    extern int researchT;
    extern int nextResearch;
    extern double cookiesSucked;
    extern double cpsSucked;
    extern int wrinklersPopped;
    extern int santaLevel;
    extern int santaTransition;
    extern int reindeerClicked;

    // Timestamps (ms)
    extern int64_t startDate;
    extern int64_t fullDate;
    extern int64_t lastDate;

    extern Prefs prefs;
    extern double computedMouseCps;
    extern double globalCpsMult;
    extern int64_t lastClick;
    extern int autoclickerDetected;
    extern int BigCookieState; // 0=idle, 1=down, 2=hover
    extern double BigCookieSize;
    extern int recalculateGains;

    // Collections
    extern std::vector<GameObject> Objects;
    extern std::unordered_map<std::string, int> ObjectIndex;
    extern int BuildingsOwned;

    extern std::vector<Upgrade> Upgrades;
    extern std::unordered_map<std::string, int> UpgradeIndex;
    extern std::vector<int> UpgradesInStore;
    extern int UpgradesOwned;

    extern std::vector<Achievement> Achievements;
    extern std::unordered_map<std::string, int> AchievementIndex;
    extern int AchievementsOwned;

    extern std::vector<Wrinkler> wrinklers;
    extern GoldenCookie goldenCookie;
    extern SeasonPopup seasonPopup;
    extern std::vector<Particle> particles;
    extern std::vector<TextPopup> textParticles;

    extern std::string Ticker;
    extern int TickerAge;
    extern int TickerN;

    // UI State (Mobile DRC Tabs & TV Menus)
    // DRC tabs: 0=Cookie, 1=Buildings, 2=Store, 3=Menu
    extern int drcTab;
    // TV menu: ""=Buildings, "prefs"=Options, "stats"=Stats, "log"=Updates
    extern std::string tvMenu;

    // Helper functions
    std::string Beautify(double what, int floats = 0);
    std::string sayTime(int timeTicks, int detail = 0);
    int64_t nowMs();
    double rand01();
    int randInt(int minVal, int maxVal);

    void InitData();
    void Init();
    void Logic(int tvW, int tvH, int drcW, int drcH);
    void CalculateGains();
    double ComputeCps(double base, double add, int mult, double bonus = 0.0);
    double mouseCps();
    void Earn(double howmuch);
    void Spend(double howmuch);
    void Dissolve(double howmuch);
    void ClickCookie(double clickX, double clickY);

    double HowMuchPrestige(double cookiesVal);
    void CalculatePrestige();

    void Unlock(const std::string& name);
    void UnlockList(const std::vector<std::string>& names);
    void Lock(const std::string& name);
    int Has(const std::string& name);
    int HasUnlocked(const std::string& name);
    void RebuildUpgrades();
    void SetResearch(const std::string& name);

    void Win(const std::string& name);
    int HasAchiev(const std::string& name);

    void UpdateGrandmapocalypse(double cookieOriginX, double cookieOriginY);
    void ResetWrinklers();
    void CollectWrinklers();
    bool HandleWrinklerClick(double mx, double my);
    bool HandleSantaClick();

    void particleAdd(double x = -999, double y = -999, double xd = 0, double yd = 0, double size = 1.0, double dur = 2.0, int z = 0, const std::string& pic = "smallCookies.png", const std::string& text = "");
    void Popup(const std::string& text);
    void getNewTicker();

    void Reset(bool bypass = false);
    void HardReset();
    std::string WriteSaveString();
    void SaveToSD();
    bool LoadFromSD();
    bool LoadSaveString(const std::string& rawB64);
}
