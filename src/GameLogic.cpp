#include "Game.hpp"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <random>
#include <sstream>

// =========================================================================
// GameObject, Upgrade, GoldenCookie & SeasonPopup Methods
// =========================================================================
double GameObject::getPrice() const
{
    double p = basePrice * std::pow(1.15, amount);
    if (Game::Has("Season savings"))
        p *= 0.99;
    if (Game::Has("Santa's dominion"))
        p *= 0.99;
    return std::ceil(p);
}

void GameObject::buy()
{
    double p = getPrice();
    if (Game::cookies >= p)
    {
        Game::Spend(p);
        amount++;
        bought++;
        price = getPrice();
        if (buyFunction)
            buyFunction();
        Game::recalculateGains = 1;
        Game::BuildingsOwned++;
    }
}

void GameObject::sell()
{
    double p = std::floor(getPrice() * 0.5);
    if (amount > 0)
    {
        Game::cookies += p;
        amount--;
        price = getPrice();
        if (sellFunction)
            sellFunction();
        Game::recalculateGains = 1;
        Game::BuildingsOwned--;
    }
}

void GameObject::refresh()
{
    price = getPrice();
}

double Upgrade::getPrice() const
{
    double p = basePrice;
    if (Game::Has("Toy workshop"))
        p *= 0.95;
    if (Game::Has("Santa's dominion"))
        p *= 0.98;
    return std::ceil(p);
}

void Upgrade::buy()
{
    if (clickFunction && !clickFunction())
        return;
    double p = getPrice();
    if (Game::cookies >= p && !bought)
    {
        Game::Spend(p);
        bought = 1;
        if (buyFunction)
            buyFunction();
        Game::RebuildUpgrades();
        Game::recalculateGains = 1;
        if (hide != 3)
            Game::UpgradesOwned++;
    }
}

void Upgrade::earn()
{
    unlocked = 1;
    if (!bought)
    {
        bought = 1;
        if (buyFunction)
            buyFunction();
        Game::RebuildUpgrades();
        Game::recalculateGains = 1;
        if (hide != 3)
            Game::UpgradesOwned++;
    }
}

void Upgrade::toggle()
{
    if (!bought)
    {
        bought = 1;
        if (buyFunction)
            buyFunction();
        if (hide != 3)
            Game::UpgradesOwned++;
    }
    else
    {
        bought = 0;
        if (hide != 3)
            Game::UpgradesOwned--;
    }
    Game::RebuildUpgrades();
    Game::recalculateGains = 1;
}

namespace Game
{

    int T = 0;
    int drawT = 0;
    std::string season = "christmas";

    double cookiesEarned = 0.0;
    double cookies = 0.0;
    double cookiesd = 0.0;
    double cookiesPs = 1.0;
    double cookiesReset = 0.0;
    int frenzy = 0;
    double frenzyPower = 1.0;
    int clickFrenzy = 0;
    long long cookieClicks = 0;
    long long goldenClicks = 0;
    long long goldenClicksLocal = 0;
    long long missedGoldenClicks = 0;
    double handmadeCookies = 0.0;
    double milkProgress = 0.0;
    double milkH = 0.0;
    double milkHd = 0.0;
    double heavenlyChips = 0.0;
    int resets = 0;

    int elderWrath = 0;
    double elderWrathD = 0.0;
    int pledges = 0;
    int pledgeT = 0;
    int researchT = 0;
    int nextResearch = 0;
    double cookiesSucked = 0.0;
    double cpsSucked = 0.0;
    int wrinklersPopped = 0;
    int santaLevel = 0;
    int santaTransition = 0;
    int reindeerClicked = 0;

    int64_t startDate = 0;
    int64_t fullDate = 0;
    int64_t lastDate = 0;

    Prefs prefs;
    double computedMouseCps = 1.0;
    double globalCpsMult = 1.0;
    int64_t lastClick = 0;
    int autoclickerDetected = 0;
    int BigCookieState = 0;
    double BigCookieSize = 1.0;
    int recalculateGains = 1;

    std::vector<GameObject> Objects;
    std::unordered_map<std::string, int> ObjectIndex;
    int BuildingsOwned = 0;

    std::vector<Upgrade> Upgrades;
    std::unordered_map<std::string, int> UpgradeIndex;
    std::vector<int> UpgradesInStore;
    int UpgradesOwned = 0;

    std::vector<Achievement> Achievements;
    std::unordered_map<std::string, int> AchievementIndex;
    int AchievementsOwned = 0;

    std::vector<Wrinkler> wrinklers;
    GoldenCookie goldenCookie;
    SeasonPopup seasonPopup;
    std::vector<Particle> particles;
    std::vector<TextPopup> textParticles;

    std::string Ticker = "";
    int TickerAge = 0;
    int TickerN = 0;

    int drcTab = 0;
    std::string tvMenu = "";

    static std::mt19937 rng(1337);

    int64_t nowMs()
    {
        using namespace std::chrono;
        return duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
    }

    double rand01()
    {
        std::uniform_real_distribution<double> dist(0.0, 1.0);
        return dist(rng);
    }

    int randInt(int minVal, int maxVal)
    {
        if (maxVal <= minVal)
            return minVal;
        std::uniform_int_distribution<int> dist(minVal, maxVal);
        return dist(rng);
    }

    std::string Beautify(double what, int floats)
    {
        if (!std::isfinite(what))
            return "Infinity";
        if (what >= 1e21)
        {
            char buf[64];
            std::snprintf(buf, sizeof(buf), "%.3e", what);
            return std::string(buf);
        }
        what = std::round(what * 10000000.0) / 10000000.0;
        double intPart = std::floor(what);
        char intBuf[64];
        std::snprintf(intBuf, sizeof(intBuf), "%.0f", intPart);
        std::string raw(intBuf);
        std::string formatted;
        int count = 0;
        for (int i = (int)raw.size() - 1; i >= 0; --i)
        {
            if (count > 0 && count % 3 == 0)
                formatted.push_back(',');
            formatted.push_back(raw[i]);
            count++;
        }
        std::reverse(formatted.begin(), formatted.end());

        if (floats > 0)
        {
            double frac = what - intPart;
            long long scale = 1;
            for (int i = 0; i < floats; ++i)
                scale *= 10;
            long long fInt = (long long)std::round(frac * scale);
            if (fInt > 0)
            {
                char fBuf[32];
                std::snprintf(fBuf, sizeof(fBuf), ".%0*lld", floats, fInt);
                formatted += fBuf;
            }
        }
        return formatted;
    }

    std::string sayTime(int timeTicks, int detail)
    {
        if (timeTicks >= fps * 60 * 60 * 24 * 2 && detail < 2)
            return Beautify(timeTicks / (fps * 60 * 60 * 24)) + " days";
        if (timeTicks >= fps * 60 * 60 * 24 && detail < 2)
            return "1 day";
        if (timeTicks >= fps * 60 * 60 * 2 && detail < 3)
            return Beautify(timeTicks / (fps * 60 * 60)) + " hours";
        if (timeTicks >= fps * 60 * 60 && detail < 3)
            return "1 hour";
        if (timeTicks >= fps * 60 * 2 && detail < 4)
            return Beautify(timeTicks / (fps * 60)) + " minutes";
        if (timeTicks >= fps * 60 && detail < 4)
            return "1 minute";
        if (timeTicks >= fps * 2 && detail < 5)
            return Beautify(timeTicks / fps) + " seconds";
        if (timeTicks >= fps && detail < 5)
            return "1 second";
        return "";
    }

    // =========================================================================
    // Economics & CpS Calculations
    // =========================================================================
    void Earn(double howmuch)
    {
        cookies += howmuch;
        cookiesEarned += howmuch;
    }

    void Spend(double howmuch)
    {
        cookies -= howmuch;
    }

    void Dissolve(double howmuch)
    {
        cookies -= howmuch;
        cookiesEarned -= howmuch;
    }

    double ComputeCps(double base, double add, int mult, double bonus)
    {
        return ((base + add) * std::pow(2.0, mult) + bonus);
    }

    double mouseCps()
    {
        double add = 0.0;
        if (Has("Thousand fingers"))
            add += 0.1;
        if (Has("Million fingers"))
            add += 0.5;
        if (Has("Billion fingers"))
            add += 2.0;
        if (Has("Trillion fingers"))
            add += 10.0;
        if (Has("Quadrillion fingers"))
            add += 20.0;
        if (Has("Quintillion fingers"))
            add += 100.0;
        if (Has("Sextillion fingers"))
            add += 200.0;

        double num = 0.0;
        for (const auto &o : Objects)
            num += o.amount;
        if (ObjectIndex.count("Cursor"))
            num -= Objects[ObjectIndex["Cursor"]].amount;
        add *= num;

        if (Has("Plastic mouse"))
            add += cookiesPs * 0.01;
        if (Has("Iron mouse"))
            add += cookiesPs * 0.01;
        if (Has("Titanium mouse"))
            add += cookiesPs * 0.01;
        if (Has("Adamantium mouse"))
            add += cookiesPs * 0.01;
        if (Has("Unobtainium mouse"))
            add += cookiesPs * 0.01;

        double mult = 1.0;
        if (Has("Santa's helpers"))
            mult *= 1.1;
        if (clickFrenzy > 0)
            mult *= 777.0;

        return mult * ComputeCps(1.0, Has("Reinforced index finger"),
                                 Has("Carpal tunnel prevention cream") + Has("Ambidextrous"), add);
    }

    double HowMuchPrestige(double cookiesVal)
    {
        double p = cookiesVal / 1000000000000.0;
        return std::max(0.0, std::floor((-1.0 + std::sqrt(1.0 + 8.0 * p)) / 2.0));
    }

    void CalculatePrestige()
    {
        heavenlyChips = HowMuchPrestige(cookiesReset);
    }

    void CalculateGains()
    {
        cookiesPs = 0.0;
        double mult = 1.0;

        for (const auto &up : Upgrades)
        {
            if (up.bought > 0 && up.type == "cookie")
            {
                mult += up.power * 0.01;
            }
        }
        mult += Has("Specialized chocolate chips") * 0.01;
        mult += Has("Designer cocoa beans") * 0.02;
        mult += Has("Underworld ovens") * 0.03;
        mult += Has("Exotic nuts") * 0.04;
        mult += Has("Arcane sugar") * 0.05;

        if (Has("Increased merriness"))
            mult += 0.15;
        if (Has("Improved jolliness"))
            mult += 0.15;
        if (Has("A lump of coal"))
            mult += 0.01;
        if (Has("An itchy sweater"))
            mult += 0.01;
        if (Has("Santa's dominion"))
            mult += 0.5;
        if (Has("Santa's legacy"))
            mult += (santaLevel + 1) * 0.1;

        CalculatePrestige();
        double heavenlyMult = 0.0;
        if (Has("Heavenly chip secret"))
            heavenlyMult += 0.05;
        if (Has("Heavenly cookie stand"))
            heavenlyMult += 0.20;
        if (Has("Heavenly bakery"))
            heavenlyMult += 0.25;
        if (Has("Heavenly confectionery"))
            heavenlyMult += 0.25;
        if (Has("Heavenly key"))
            heavenlyMult += 0.25;
        mult += heavenlyChips * 0.02 * heavenlyMult;

        for (auto &obj : Objects)
        {
            obj.storedCps = obj.cpsFunc ? obj.cpsFunc() : 0.0;
            obj.storedTotalCps = obj.amount * obj.storedCps;
            cookiesPs += obj.storedTotalCps;
        }

        double milkMult = Has("Santa's milk and cookies") ? 1.05 : 1.0;
        if (Has("Kitten helpers"))
            mult *= (1.0 + milkProgress * 0.05 * milkMult);
        if (Has("Kitten workers"))
            mult *= (1.0 + milkProgress * 0.1 * milkMult);
        if (Has("Kitten engineers"))
            mult *= (1.0 + milkProgress * 0.2 * milkMult);
        if (Has("Kitten overseers"))
            mult *= (1.0 + milkProgress * 0.2 * milkMult);

        double rawCookiesPs = cookiesPs * mult;
        const char *cpsNames[] = {"Casual baking", "Hardcore baking", "Steady tasty stream", "Cookie monster", "Mass producer", "Cookie vortex", "Cookie pulsar", "Cookie quasar", "A world filled with cookies", "Let's never bake again"};
        const double cpsVals[] = {1, 10, 100, 1000, 10000, 1000000, 10000000, 100000000, 10000000000.0, 1000000000000.0};
        for (int i = 0; i < 10; ++i)
        {
            if (rawCookiesPs >= cpsVals[i])
                Win(cpsNames[i]);
        }
        if (frenzy > 0)
            mult *= frenzyPower;
        double sucked = 1.0;
        for (const auto &w : wrinklers)
        {
            if (w.phase == 2)
                sucked -= 1.0 / 20.0;
        }
        cpsSucked = (1.0 - sucked);
        if (Has("Elder Covenant"))
            mult *= 0.95;
        globalCpsMult = mult;
        cookiesPs *= globalCpsMult;
        computedMouseCps = mouseCps();
        recalculateGains = 0;
    }
    void ClickCookie(double clickX, double clickY)
    {
        int64_t now = nowMs();
        if (now - lastClick >= 1000 / 250)
        {
            if (now - lastClick < 1000 / 15)
            {
                autoclickerDetected += fps;
                if (autoclickerDetected >= fps * 5)
                    Win("Uncanny clicker");
            }
            Earn(computedMouseCps);
            handmadeCookies += computedMouseCps;
            if (prefs.particles)
            {
                particleAdd();
                particleAdd(clickX, clickY, rand01() * 4.0 - 2.0, rand01() * -2.0 - 2.0, rand01() * 0.5 + 0.2, 1.0, 2);
            }
            if (prefs.numbers)
            {
                particleAdd(clickX + rand01() * 8.0 - 4.0, clickY - 8.0 + rand01() * 8.0 - 4.0,
                            0.0, -2.0, 1.0, 4.0, 2, "", "+" + Beautify(computedMouseCps, 1));
            }
            cookieClicks++;
        }
        lastClick = now;
    }
    // =========================================================================
    // Upgrades & Achievements Helpers
    // =========================================================================
    void Unlock(const std::string &name)
    {
        auto it = UpgradeIndex.find(name);
        if (it != UpgradeIndex.end())
        {
            Upgrade &up = Upgrades[it->second];
            if (up.unlocked == 0)
            {
                up.unlocked = 1;
                RebuildUpgrades();
                recalculateGains = 1;
            }
        }
    }
    void UnlockList(const std::vector<std::string> &names)
    {
        for (const auto &n : names)
            Unlock(n);
    }
    void Lock(const std::string &name)
    {
        auto it = UpgradeIndex.find(name);
        if (it != UpgradeIndex.end())
        {
            Upgrade &up = Upgrades[it->second];
            if (up.bought == 1 && up.hide != 3)
                UpgradesOwned--;
            up.unlocked = 0;
            up.bought = 0;
            RebuildUpgrades();
            recalculateGains = 1;
        }
    }
    int Has(const std::string &name)
    {
        auto it = UpgradeIndex.find(name);
        return (it != UpgradeIndex.end()) ? Upgrades[it->second].bought : 0;
    }
    int HasUnlocked(const std::string &name)
    {
        auto it = UpgradeIndex.find(name);
        return (it != UpgradeIndex.end()) ? Upgrades[it->second].unlocked : 0;
    }
    void RebuildUpgrades()
    {
        UpgradesInStore.clear();
        for (const auto &up : Upgrades)
        {
            if (!up.bought && up.unlocked)
            {
                UpgradesInStore.push_back(up.id);
            }
        }
        std::sort(UpgradesInStore.begin(), UpgradesInStore.end(), [](int a, int b)
                  { return Upgrades[a].basePrice < Upgrades[b].basePrice; });
    }
    void SetResearch(const std::string &name)
    {
        auto it = UpgradeIndex.find(name);
        if (it != UpgradeIndex.end())
        {
            int baseResearch = fps * 60 * 30;
            researchT = baseResearch;
            if (Has("Persistent memory"))
                researchT = (int)std::ceil(baseResearch / 10.0);
            if (Has("Ultrascience"))
                researchT = fps * 5;
            nextResearch = it->second;
            Popup("Research has begun.");
        }
    }
    void Win(const std::string &name)
    {
        auto it = AchievementIndex.find(name);
        if (it != AchievementIndex.end())
        {
            Achievement &ac = Achievements[it->second];
            if (ac.won == 0)
            {
                ac.won = 1;
                Popup("Achievement unlocked: " + ac.name);
                if (ac.hide != 3)
                    AchievementsOwned++;
                recalculateGains = 1;
            }
        }
    }
    int HasAchiev(const std::string &name)
    {
        auto it = AchievementIndex.find(name);
        return (it != AchievementIndex.end()) ? Achievements[it->second].won : 0;
    }
    // =========================================================================
    // Base64 & Bit Compression (1:1 v1.0403 Save Compatibility)
    // =========================================================================
    static const std::string b64Chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    static std::string base64Encode(const std::string &in)
    {
        std::string out;
        int val = 0, valb = -6;
        for (unsigned char c : in)
        {
            val = (val << 8) + c;
            valb += 8;
            while (valb >= 0)
            {
                out.push_back(b64Chars[(val >> valb) & 0x3F]);
                valb -= 6;
            }
        }
        if (valb > -6)
            out.push_back(b64Chars[((val << 8) >> (valb + 8)) & 0x3F]);
        while (out.size() % 4)
            out.push_back('=');
        return out;
    }
    static std::string base64Decode(const std::string &in)
    {
        std::vector<int> T(256, -1);
        for (int i = 0; i < 64; i++)
            T[(unsigned char)b64Chars[i]] = i;
        std::string out;
        int val = 0, valb = -8;
        for (unsigned char c : in)
        {
            if (T[c] == -1)
                break;
            val = (val << 6) + T[c];
            valb += 6;
            if (valb >= 0)
            {
                out.push_back(char((val >> valb) & 0xFF));
                valb -= 8;
            }
        }
        return out;
    }
    static uint64_t CompressBin(const std::vector<int> &arr)
    {
        uint64_t res = 1;
        for (int i = (int)arr.size() - 1; i >= 0; --i)
        {
            res = (res << 1) | (arr[i] ? 1ULL : 0ULL);
        }
        res = (res << 1) | 1ULL;
        return res;
    }
    static std::vector<int> UncompressBin(uint64_t num)
    {
        std::vector<int> bits;
        while (num > 0)
        {
            bits.push_back((int)(num & 1ULL));
            num >>= 1;
        }
        if (!bits.empty())
            bits.erase(bits.begin()); // shift()
        if (!bits.empty())
            bits.pop_back(); // pop()
        return bits;
    }
    static std::string CompressLargeBin(const std::vector<int> &arr)
    {
        std::ostringstream oss;
        std::vector<int> chunk;
        bool first = true;
        for (int bit : arr)
        {
            chunk.push_back(bit);
            if (chunk.size() >= 50)
            {
                if (!first)
                    oss << ';';
                oss << CompressBin(chunk);
                chunk.clear();
                first = false;
            }
        }
        if (!chunk.empty())
        {
            if (!first)
                oss << ';';
            oss << CompressBin(chunk);
        }
        return oss.str();
    }
    static std::vector<int> UncompressLargeBin(const std::string &str)
    {
        std::vector<int> result;
        std::stringstream ss(str);
        std::string item;
        while (std::getline(ss, item, ';'))
        {
            if (item.empty())
                continue;
            uint64_t val = std::strtoull(item.c_str(), nullptr, 10);
            auto bits = UncompressBin(val);
            result.insert(result.end(), bits.begin(), bits.end());
        }
        return result;
    }
    std::string WriteSaveString()
    {
        lastDate = nowMs();
        std::ostringstream ss;
        ss << version << "||"
           << startDate << ";" << fullDate << ";" << lastDate << "|"
           << (prefs.particles ? '1' : '0')
           << (prefs.numbers ? '1' : '0')
           << (prefs.autosave ? '1' : '0')
           << '1'
           << (prefs.milk ? '1' : '0')
           << (prefs.fancy ? '1' : '0')
           << '0'
           << (prefs.cursors ? '1' : '0') << "|"
           << cookies << ";" << cookiesEarned << ";" << cookieClicks << ";" << goldenClicks << ";"
           << handmadeCookies << ";" << missedGoldenClicks << ";0;0;" << cookiesReset << ";"
           << elderWrath << ";" << pledges << ";" << pledgeT << ";" << nextResearch << ";"
           << researchT << ";" << resets << ";" << goldenClicksLocal << ";" << cookiesSucked << ";"
           << wrinklersPopped << ";" << santaLevel << ";" << reindeerClicked << "|";
        for (const auto &obj : Objects)
        {
            ss << obj.amount << "," << obj.bought << "," << (long long)std::floor(obj.totalCookies) << ",0;";
        }
        ss << "|";
        std::vector<int> upBits;
        for (const auto &up : Upgrades)
        {
            upBits.push_back(std::min(up.unlocked, 1));
            upBits.push_back(std::min(up.bought, 1));
        }
        ss << CompressLargeBin(upBits) << "|";
        std::vector<int> acBits;
        for (const auto &ac : Achievements)
        {
            acBits.push_back(std::min(ac.won, 1));
        }
        ss << CompressLargeBin(acBits);
        return base64Encode(ss.str()) + "!END!";
    }
    bool LoadSaveString(const std::string &rawB64)
    {
        size_t endPos = rawB64.find("!END!");
        std::string b64 = (endPos != std::string::npos) ? rawB64.substr(0, endPos) : rawB64;
        std::string decoded = base64Decode(b64);
        if (decoded.empty())
            return false;
        std::vector<std::string> sections;
        std::stringstream ss(decoded);
        std::string seg;
        while (std::getline(ss, seg, '|'))
            sections.push_back(seg);
        if (sections.size() < 6)
            return false;
        auto splitChar = [](const std::string &s, char delim)
        {
            std::vector<std::string> out;
            std::stringstream sub(s);
            std::string tok;
            while (std::getline(sub, tok, delim))
                out.push_back(tok);
            return out;
        };
        auto dates = splitChar(sections[2], ';');
        if (dates.size() >= 3)
        {
            startDate = std::stoll(dates[0]);
            fullDate = std::stoll(dates[1]);
            lastDate = std::stoll(dates[2]);
        }
        if (sections[3].size() >= 8)
        {
            prefs.particles = sections[3][0] - '0';
            prefs.numbers = sections[3][1] - '0';
            prefs.autosave = sections[3][2] - '0';
            prefs.milk = sections[3][4] - '0';
            prefs.fancy = sections[3][5] - '0';
            prefs.cursors = sections[3][7] - '0';
        }
        auto stats = splitChar(sections[4], ';');
        if (stats.size() >= 20)
        {
            cookies = std::stod(stats[0]);
            cookiesEarned = std::stod(stats[1]);
            cookieClicks = std::stoll(stats[2]);
            goldenClicks = std::stoll(stats[3]);
            handmadeCookies = std::stod(stats[4]);
            missedGoldenClicks = std::stoll(stats[5]);
            cookiesReset = std::stod(stats[8]);
            elderWrath = std::stoi(stats[9]);
            pledges = std::stoi(stats[10]);
            pledgeT = std::stoi(stats[11]);
            nextResearch = std::stoi(stats[12]);
            researchT = std::stoi(stats[13]);
            resets = std::stoi(stats[14]);
            goldenClicksLocal = std::stoll(stats[15]);
            cookiesSucked = std::stod(stats[16]);
            wrinklersPopped = std::stoi(stats[17]);
            santaLevel = std::stoi(stats[18]);
            reindeerClicked = std::stoi(stats[19]);
        }
        auto blds = splitChar(sections[5], ';');
        BuildingsOwned = 0;
        for (size_t i = 0; i < Objects.size() && i < blds.size(); ++i)
        {
            if (blds[i].empty())
                continue;
            auto vals = splitChar(blds[i], ',');
            if (vals.size() >= 3)
            {
                Objects[i].amount = std::stoi(vals[0]);
                Objects[i].bought = std::stoi(vals[1]);
                Objects[i].totalCookies = std::stod(vals[2]);
                Objects[i].refresh();
                BuildingsOwned += Objects[i].amount;
            }
        }
        if (sections.size() > 6 && !sections[6].empty())
        {
            auto upBits = UncompressLargeBin(sections[6]);
            UpgradesOwned = 0;
            for (size_t i = 0; i < Upgrades.size() && (i * 2 + 1) < upBits.size(); ++i)
            {
                Upgrades[i].unlocked = upBits[i * 2];
                Upgrades[i].bought = upBits[i * 2 + 1];
                if (Upgrades[i].bought && Upgrades[i].hide != 3)
                    UpgradesOwned++;
            }
        }
        if (sections.size() > 7 && !sections[7].empty())
        {
            auto acBits = UncompressLargeBin(sections[7]);
            AchievementsOwned = 0;
            for (size_t i = 0; i < Achievements.size() && i < acBits.size(); ++i)
            {
                Achievements[i].won = acBits[i];
                if (Achievements[i].won && Achievements[i].hide != 3)
                    AchievementsOwned++;
            }
        }
        ResetWrinklers();
        CalculateGains();
        if (Has("Perfect idling"))
        {
            double offlineSec = (nowMs() - lastDate) / 1000.0;
            double earned = offlineSec * cookiesPs;
            if (earned > 0.0)
            {
                Earn(earned);
                Popup("Earned " + Beautify(earned) + " cookies while away");
            }
        }
        goldenCookie.reset();
        seasonPopup.reset();
        Upgrades[UpgradeIndex["Elder Pledge"]].basePrice = std::pow(8.0, std::min(pledges + 2, 14));
        RebuildUpgrades();
        TickerAge = 0;
        frenzy = 0;
        frenzyPower = 1.0;
        clickFrenzy = 0;
        recalculateGains = 1;
        Popup("Game loaded");
        return true;
    }
    void SaveToSD()
    {
        std::string data = WriteSaveString();
        std::ofstream out("sd:/wiiu/apps/CookieClickerWiiU/save.txt", std::ios::binary);
        if (!out.is_open())
        {
            out.open("sd:/CookieClickerWiiU_save.txt", std::ios::binary);
        }
        if (out.is_open())
        {
            out << data;
            out.close();
            Popup("Game saved");
        }
    }
    bool LoadFromSD()
    {
        std::ifstream in("sd:/wiiu/apps/CookieClickerWiiU/save.txt", std::ios::binary);
        if (!in.is_open())
        {
            in.open("sd:/CookieClickerWiiU_save.txt", std::ios::binary);
        }
        if (!in.is_open())
            return false;
        std::string data((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        in.close();
        return LoadSaveString(data);
    }
} // namespace Game

    // =========================================================================
    // Golden Cookie & Season Popup (Reindeer)
    // =========================================================================
    void GoldenCookie::reset()
    {
        life = 1;
        time = 0;
        minTime = getMinTime();
        maxTime = getMaxTime();
        dur = 13.0;
        toDie = 1;
        last = "";
        chain = 0;
    }

    int GoldenCookie::getMinTime() const
    {
        double m = 5.0;
        if (Game::Has("Lucky day"))
            m /= 2.0;
        if (Game::Has("Serendipity"))
            m /= 2.0;
        if (chain > 0)
            m = 0.05;
        if (Game::Has("Gold hoard"))
            m = 0.01;
        return (int)std::ceil(Game::fps * 60.0 * m);
    }

    int GoldenCookie::getMaxTime() const
    {
        double m = 15.0;
        if (Game::Has("Lucky day"))
            m /= 2.0;
        if (Game::Has("Serendipity"))
            m /= 2.0;
        if (chain > 0)
            m = 0.05;
        if (Game::Has("Gold hoard"))
            m = 0.01;
        return (int)std::ceil(Game::fps * 60.0 * m);
    }

    void GoldenCookie::spawn(int screenW, int screenH)
    {
        if ((Game::elderWrath == 1 && Game::rand01() < 0.33) ||
            (Game::elderWrath == 2 && Game::rand01() < 0.66) ||
            (Game::elderWrath == 3))
        {
            wrath = 1;
        }
        else
        {
            wrath = 0;
        }

        int maxX = std::max(128, screenW - 380);
        int maxY = std::max(128, screenH - 128);
        x = Game::randInt(32, maxX);
        y = Game::randInt(32, maxY);

        double d = 13.0;
        if (Game::Has("Lucky day"))
            d *= 2.0;
        if (Game::Has("Serendipity"))
            d *= 2.0;
        if (chain > 0)
            d = std::max(1.0, 10.0 / chain);
        dur = d;
        life = (int)std::ceil(Game::fps * dur);
        time = 0;
        toDie = 0;
    }

    void GoldenCookie::update(int screenW, int screenH)
    {
        if (toDie == 0 && life <= 0)
        {
            double ratio = std::max(0.0, (double)(time - minTime) / std::max(1, maxTime - minTime));
            if (Game::rand01() < std::pow(ratio, 5.0))
            {
                spawn(screenW, screenH);
            }
        }
        if (life > 0)
        {
            life--;
            if (life == 0 || toDie == 1)
            {
                if (life == 0)
                    chain = 0;
                if (toDie == 0)
                    Game::missedGoldenClicks++;
                toDie = 0;
                life = 0;
            }
        }
        else
        {
            time++;
        }
    }

    std::string GoldenCookie::chooseOutcome()
    {
        std::vector<std::string> list;
        if (wrath > 0)
        {
            list = {"clot", "multiply cookies", "ruin cookies"};
        }
        else
        {
            list = {"frenzy", "multiply cookies"};
        }
        if (wrath > 0 && Game::rand01() < 0.3)
        {
            list.push_back("blood frenzy");
            list.push_back("chain cookie");
        }
        else if (Game::rand01() < 0.01 && Game::cookiesEarned >= 100000.0)
        {
            list.push_back("chain cookie");
        }
        if (Game::rand01() < 0.1)
            list.push_back("click frenzy");

        if (!last.empty() && Game::rand01() < 0.8)
        {
            auto it = std::find(list.begin(), list.end(), last);
            if (it != list.end() && list.size() > 1)
                list.erase(it);
        }
        if (Game::rand01() < 0.0001)
            list.push_back("blab");

        return list[Game::randInt(0, (int)list.size() - 1)];
    }

    void GoldenCookie::click()
    {
        if (life <= 0)
            return;
        toDie = 1;
        Game::goldenClicks++;
        Game::goldenClicksLocal++;

        if (Game::goldenClicks >= 1)
            Game::Win("Golden cookie");
        if (Game::goldenClicks >= 7)
        {
            Game::Win("Lucky cookie");
            Game::Unlock("Lucky day");
        }
        if (Game::goldenClicks >= 27)
        {
            Game::Win("A stroke of luck");
            Game::Unlock("Serendipity");
        }
        if (Game::goldenClicks >= 77)
        {
            Game::Win("Fortune");
            Game::Unlock("Get lucky");
        }
        if (Game::goldenClicks >= 777)
            Game::Win("Leprechaun");
        if (Game::goldenClicks >= 7777)
            Game::Win("Black cat's paw");

        std::string choice = chooseOutcome();
        if (chain > 0)
            choice = "chain cookie";
        last = choice;
        if (choice != "chain cookie")
            chain = 0;

        if (choice == "frenzy")
        {
            int secs = 77 + 77 * Game::Has("Get lucky");
            Game::frenzy = Game::fps * secs;
            Game::frenzyPower = 7.0;
            Game::recalculateGains = 1;
            Game::Popup("Frenzy: CpS x7 for " + std::to_string(secs) + "s!");
        }
        else if (choice == "multiply cookies")
        {
            double moni = std::min(Game::cookies * 0.1, Game::cookiesPs * 60.0 * 20.0) + 13.0;
            Game::Earn(moni);
            Game::Popup("Lucky! +" + Game::Beautify(moni) + " cookies!");
        }
        else if (choice == "ruin cookies")
        {
            double moni = std::min(Game::cookies * 0.05, Game::cookiesPs * 60.0 * 10.0) + 13.0;
            moni = std::min(Game::cookies, moni);
            Game::Spend(moni);
            Game::Popup("Ruin! Lost " + Game::Beautify(moni) + " cookies!");
        }
        else if (choice == "blood frenzy")
        {
            int secs = 6 + 6 * Game::Has("Get lucky");
            Game::frenzy = Game::fps * secs;
            Game::frenzyPower = 666.0;
            Game::recalculateGains = 1;
            Game::Popup("Elder frenzy: CpS x666 for " + std::to_string(secs) + "s!");
        }
        else if (choice == "clot")
        {
            int secs = 66 + 66 * Game::Has("Get lucky");
            Game::frenzy = Game::fps * secs;
            Game::frenzyPower = 0.5;
            Game::recalculateGains = 1;
            Game::Popup("Clot: CpS halved for " + std::to_string(secs) + "s!");
        }
        else if (choice == "click frenzy")
        {
            int secs = 13 + 13 * Game::Has("Get lucky");
            Game::clickFrenzy = Game::fps * secs;
            Game::recalculateGains = 1;
            Game::Popup("Click frenzy! Clicking x777 for " + std::to_string(secs) + "s!");
        }
        else if (choice == "chain cookie")
        {
            chain++;
            char digit = wrath ? '6' : '7';
            std::string sMoni(chain, digit);
            std::string sNext(chain + 1, digit);
            double moni = std::strtod(sMoni.c_str(), nullptr);
            double nextMoni = std::strtod(sNext.c_str(), nullptr);
            if ((Game::rand01() < 0.01 || nextMoni >= Game::cookies * 0.25 || nextMoni > Game::cookiesPs * 60.0 * 60.0 * 6.0) && chain > 4)
            {
                chain = 0;
                Game::Popup("Cookie chain: +" + Game::Beautify(moni) + " cookies! (Chain over)");
            }
            else
            {
                Game::Popup("Cookie chain: +" + Game::Beautify(moni) + " cookies!");
            }
            Game::Earn(moni);
        }
        else if (choice == "blab")
        {
            Game::Popup("Thanks for clicking!");
        }

        minTime = getMinTime();
        maxTime = getMaxTime();
    }

    void SeasonPopup::reset()
    {
        life = 1;
        time = 0;
        minTime = getMinTime();
        maxTime = getMaxTime();
        dur = 4.0;
        toDie = 1;
        type = "";
    }

    int SeasonPopup::getMinTime() const
    {
        double m = 3.0;
        if (Game::Has("Reindeer baking grounds"))
            m /= 2.0;
        if (Game::Has("Reindeer season"))
            m = 0.01;
        return (int)std::ceil(Game::fps * 60.0 * m);
    }

    int SeasonPopup::getMaxTime() const
    {
        double m = 6.0;
        if (Game::Has("Reindeer baking grounds"))
            m /= 2.0;
        if (Game::Has("Reindeer season"))
            m = 0.01;
        return (int)std::ceil(Game::fps * 60.0 * m);
    }

    void SeasonPopup::spawn(int screenW, int screenH)
    {
        x = -128.0;
        y = Game::randInt(128, std::max(140, screenH - 128));
        double d = 4.0;
        if (Game::Has("Weighted sleighs"))
            d *= 2.0;
        dur = d;
        life = (int)std::ceil(Game::fps * dur);
        time = 0;
        toDie = 0;
    }

    void SeasonPopup::update(int screenW, int screenH)
    {
        if (toDie == 0 && life <= 0)
        {
            double ratio = std::max(0.0, (double)(time - minTime) / std::max(1, maxTime - minTime));
            if (Game::rand01() < std::pow(ratio, 5.0) && Game::season == "christmas")
            {
                type = "reindeer";
                spawn(screenW, screenH);
            }
        }
        if (life > 0)
        {
            life--;
            double progress = 1.0 - (double)life / (Game::fps * dur);
            x = progress * screenW - 128.0;
            if (life == 0 || toDie == 1)
            {
                toDie = 0;
                life = 0;
            }
        }
        else
        {
            time++;
        }
    }

    void SeasonPopup::click()
    {
        if (life <= 0)
            return;
        toDie = 1;
        if (type == "reindeer")
        {
            Game::reindeerClicked++;
            double moni = std::max(25.0, Game::cookiesPs * 60.0);
            if (Game::Has("Ho ho ho-flavored frosting"))
                moni *= 2.0;
            Game::Earn(moni);

            double failRate = 0.8;
            if (Game::HasAchiev("Let it snow"))
                failRate = 0.6;
            if (Game::Has("Santa's bottomless bag"))
                failRate *= 0.9;

            std::string extra = "";
            if (Game::rand01() > failRate)
            {
                const char *cDrops[] = {"Christmas tree biscuits", "Snowflake biscuits", "Snowman biscuits", "Mistletoe biscuits", "Candy cane biscuits", "Bell biscuits", "Present biscuits"};
                std::string c = cDrops[Game::randInt(0, 6)];
                if (!Game::HasUnlocked(c) && !Game::Has(c))
                {
                    Game::Unlock(c);
                    extra = " + " + c + "!";
                }
            }
            const char *names[] = {"Dasher", "Dancer", "Prancer", "Vixen", "Comet", "Cupid", "Donner", "Blitzen", "Rudolph"};
            std::string rName = names[Game::randInt(0, 8)];
            Game::Popup("Found " + rName + "! +" + Game::Beautify(moni) + " cookies" + extra);
        }
        minTime = getMinTime();
        maxTime = getMaxTime();
    }

namespace Game {


    // =========================================================================
    // Grandmapocalypse, Wrinklers & Santa
    // =========================================================================
    void ResetWrinklers()
    {
        wrinklers.clear();
        for (int i = 0; i < 10; ++i)
        {
            Wrinkler w;
            w.id = i;
            wrinklers.push_back(w);
        }
    }

    void CollectWrinklers()
    {
        for (auto &w : wrinklers)
            w.hp = 0;
    }

    void UpdateGrandmapocalypse(double cookieOriginX, double cookieOriginY)
    {
        if (Has("Elder Covenant") || Objects[ObjectIndex["Grandma"]].amount == 0)
        {
            elderWrath = 0;
        }
        else if (pledgeT > 0)
        {
            pledgeT--;
            if (pledgeT == 0)
            {
                Lock("Elder Pledge");
                Unlock("Elder Pledge");
                elderWrath = 1;
            }
        }
        else
        {
            if (Has("One mind") && elderWrath == 0)
                elderWrath = 1;
            int maxWrath = Has("One mind") + Has("Communal brainsweep") + Has("Elder Pact");
            if (rand01() < 0.001 && elderWrath < maxWrath)
                elderWrath++;
            if (Has("Elder Pact") && !HasUnlocked("Elder Pledge"))
            {
                Lock("Elder Pledge");
                Unlock("Elder Pledge");
            }
        }
        elderWrathD += ((elderWrath + 1) - elderWrathD) * 0.001;
        double spawnChance = Has("Wrinkler doormat") ? 0.1 : 0.0001;
        for (auto &w : wrinklers)
        {
            if (w.phase == 0 && elderWrath > 0 && rand01() < spawnChance)
            {
                w.phase = 1;
                w.hp = 3;
            }
            if (w.phase > 0)
            {
                w.close = std::min(1.0, w.close + (1.0 / fps) / 10.0);
            }
            else
            {
                w.close = 0.0;
            }
            if (w.close >= 1.0 && w.phase == 1)
            {
                w.phase = 2;
                recalculateGains = 1;
            }
            if (w.phase == 2)
            {
                w.sucked += ((cookiesPs / fps) * cpsSucked);
            }
            if (w.phase > 0)
            {
                double d = 128.0 * (2.0 - w.close) + std::cos(T * 0.05 + w.id) * 4.0;
                w.r = ((double)w.id / wrinklers.size()) * 360.0 + std::sin(T * 0.05 + w.id) * 4.0;
                double rad = w.r * M_PI / 180.0;
                w.x = cookieOriginX + std::sin(rad) * d;
                w.y = cookieOriginY + std::cos(rad) * d;
                w.r += std::sin(T * 0.09 + w.id) * 4.0;
                if (rand01() < 0.01)
                    w.hurt = std::max(w.hurt, rand01());
            }
            if (w.hurt > 0.0)
            {
                w.hurt = std::max(0.0, w.hurt - 5.0 / fps);
                w.r += (std::sin(T * 1.0) * w.hurt) * 18.0;
            }
            if (w.hp <= 0 && w.phase > 0)
            {
                wrinklersPopped++;
                recalculateGains = 1;
                w.phase = 0;
                w.close = 0.0;
                w.hurt = 0.0;
                w.hp = 3;
                w.sucked *= 1.1;
                if (w.sucked > 0.5)
                {
                    Popup("Exploded a wrinkler: +" + Beautify(w.sucked) + " cookies!");
                    double failRate = HasAchiev("Spooky cookies") ? 0.8 : 0.95;
                    if (Has("Santa's bottomless bag"))
                        failRate = 0.9;
                    if (rand01() > failRate)
                    {
                        const char* hDrops[] = {"Skull cookies", "Ghost cookies", "Bat cookies", "Slime cookies", "Pumpkin cookies", "Eyeball cookies", "Spider cookies"};
                        std::string hc = hDrops[randInt(0, 6)];
                        if (!HasUnlocked(hc) && !Has(hc))
                        {
                            Unlock(hc);
                            Popup("Found: " + hc + "!");
                        }
                    }
                }
                Earn(w.sucked);
                w.sucked = 0.0;
            }
        }
    }
    bool HandleWrinklerClick(double mx, double my)
    {
        for (auto &w : wrinklers)
        {
            if (w.phase > 0)
            {
                double dx = mx - w.x;
                double dy = my - w.y;
                if (dx * dx + dy * dy <= 65.0 * 65.0)
                {
                    w.hurt = 1.0;
                    w.hp--;
                    return true;
                }
            }
        }
        return false;
    }
    bool HandleSantaClick()
    {
        if (!Has("A festive hat"))
            return false;
        double cost = std::pow((double)(santaLevel + 1), (double)(santaLevel + 1));
        if (cookies >= cost && santaLevel < 14)
        {
            Spend(cost);
            santaLevel = (santaLevel + 1) % 15;
            if (santaLevel == 14)
            {
                Unlock("Santa's dominion");
                Popup("You are granted Santa's dominion!");
            }
            santaTransition = 1;
            const char *drops[] = {"Increased merriness", "Improved jolliness", "A lump of coal", "An itchy sweater", "Reindeer baking grounds", "Weighted sleighs", "Ho ho ho-flavored frosting", "Season savings", "Toy workshop", "Naughty list", "Santa's bottomless bag", "Santa's helpers", "Santa's legacy", "Santa's milk and cookies"};
            std::vector<std::string> avail;
            for (const char *d : drops)
            {
                if (!HasUnlocked(d))
                    avail.push_back(d);
            }
            if (!avail.empty())
            {
                std::string chosen = avail[randInt(0, (int)avail.size() - 1)];
                Unlock(chosen);
                Popup("Santa dropped: " + chosen + "!");
            }
            if (santaLevel >= 6)
                Win("Coming to town");
            if (santaLevel >= 14)
                Win("All hail Santa");
            recalculateGains = 1;
        }
        return true;
    }
    // =========================================================================
    // Particles, Popups & News Ticker
    // =========================================================================
    void particleAdd(double x, double y, double xd, double yd, double size, double dur, int z, const std::string &pic, const std::string &text)
    {
        int bestIdx = 0;
        int highest = -1;
        for (int i = 0; i < (int)particles.size(); ++i)
        {
            if (particles[i].life == -1)
            {
                bestIdx = i;
                break;
            }
            if (particles[i].life > highest)
            {
                highest = particles[i].life;
                bestIdx = i;
            }
        }
        Particle &p = particles[bestIdx];
        p.life = 0;
        p.x = (x < -900) ? randInt(20, 360) : x;
        p.y = (y < -900) ? -32.0 : y;
        p.xd = xd;
        p.yd = yd;
        p.size = size;
        p.dur = dur;
        p.z = z;
        p.r = randInt(0, 359);
        p.picId = randInt(0, 9999);
        p.pic = pic;
        p.text = text;
    }
    void Popup(const std::string &text)
    {
        int bestIdx = 0;
        int highest = -1;
        for (int i = 0; i < (int)textParticles.size(); ++i)
        {
            if (textParticles[i].life == -1)
            {
                bestIdx = i;
                break;
            }
            if (textParticles[i].life > highest)
            {
                highest = textParticles[i].life;
                bestIdx = i;
            }
        }
        textParticles[bestIdx].life = 0;
        textParticles[bestIdx].text = text;
        textParticles[bestIdx].x = randInt(-20, 20);
        textParticles[bestIdx].y = 0;
    }
    void getNewTicker()
    {
        std::vector<std::string> list;
        if (cookiesEarned < 5)
            list.push_back("You feel like making cookies. But nobody wants to eat your cookies.");
        else if (cookiesEarned < 50)
            list.push_back("Your first batch goes to the trash. The neighborhood raccoon barely touches it.");
        else if (cookiesEarned < 100)
            list.push_back("Your family accepts to try some of your cookies.");
        else if (cookiesEarned < 500)
            list.push_back("Your cookies are popular in the neighborhood.");
        else if (cookiesEarned < 1000)
            list.push_back("People are starting to talk about your cookies.");
        else if (cookiesEarned < 10000)
            list.push_back("Your cookies are renowned in the whole town!");
        else if (cookiesEarned < 100000)
            list.push_back("There are now museums dedicated to your cookies.");
        else if (cookiesEarned < 1000000)
            list.push_back("The whole planet is enjoying your cookies!");
        else
            list.push_back("Elder gods from the whole cosmos have awoken to taste your cookies.");
        if (Objects[ObjectIndex["Grandma"]].amount > 0)
        {
            list.push_back("\"Moist cookies.\" - grandma");
list.push_back("\"We're nice grandmas.\" - grandma");
list.push_back("\"Come give grandma a kiss.\" - grandma");
        }
        if (Objects[ObjectIndex["Farm"]].amount > 0)
            list.push_back("News: cookie farms release harmful chocolate in our rivers, says scientist!");
        if (Objects[ObjectIndex["Factory"]].amount > 0)
            list.push_back("News: cookie factories linked to global warming!");
        if (Objects[ObjectIndex["Mine"]].amount > 0)
            list.push_back("News: chocolate mines found to cause earthquakes and sink holes!");
        if (Objects[ObjectIndex["Shipment"]].amount > 0)
            list.push_back("News: massive chocolate planet found with 99.8% certified pure dark chocolate core!");
        if (Objects[ObjectIndex["Alchemy lab"]].amount > 0)
            list.push_back("News: national gold reserves dwindle as precious mineral is turned to cookies!");
        if (Objects[ObjectIndex["Portal"]].amount > 0)
            list.push_back("News: unsettling creatures emerge from dimensional portals!");
        if (Objects[ObjectIndex["Time machine"]].amount > 0)
            list.push_back("News: time machines used in unlawful time tourism!");
        if (Objects[ObjectIndex["Antimatter condenser"]].amount > 0)
            list.push_back("News: researchers conclude the cookie industry needs \"more magnets\".");
        if (season == "christmas" && cookiesEarned >= 1000)
            list.push_back("News: bearded maniac spotted speeding on flying sleigh! Investigation pending.");
        if (elderWrath > 0 && (pledges == 0 || rand01() < 0.5))
        {
            list.clear();
            if (elderWrath == 1)
                list.push_back("News: processions of old ladies sighted around cookie facilities!");
            if (elderWrath == 2)
                list.push_back("News: sightings of old ladies with glowing eyes terrify local population!");
            if (elderWrath == 3)
                list.push_back("News: writhing mass of flesh and dough engulfs whole city!");
        }
        TickerAge = fps * 10;
        Ticker = list[randInt(0, (int)list.size() - 1)];
        TickerN++;
    }
    // =========================================================================
    // Reset & Main 30-TPS Simulation Tick
    // =========================================================================
    void Reset(bool bypass)
    {
        if (!bypass)
        {
            if (cookiesEarned >= 1000000.0)
                Win("Sacrifice");
            if (cookiesEarned >= 1000000000.0)
                Win("Oblivion");
            if (cookiesEarned >= 1000000000000.0)
                Win("From scratch");
            if (cookiesEarned >= 1000000000000000.0)
                Win("Nihilism");
        }
        cookiesReset += cookiesEarned;
        cookies = 0.0;
        cookiesEarned = 0.0;
        cookieClicks = 0;
        goldenClicksLocal = 0;
        handmadeCookies = 0.0;
        frenzy = 0;
        frenzyPower = 1.0;
        clickFrenzy = 0;
        pledges = 0;
        pledgeT = 0;
        elderWrath = 0;
        nextResearch = 0;
        researchT = 0;
        startDate = nowMs();
        lastDate = nowMs();
        cookiesSucked = 0.0;
        wrinklersPopped = 0;
        ResetWrinklers();
        santaLevel = 0;
        reindeerClicked = 0;
        resets++;
        Upgrades[UpgradeIndex["Elder Pledge"]].basePrice = std::pow(8.0, std::min(pledges + 2, 14));
        for (auto &obj : Objects)
        {
            obj.amount = 0;
            obj.bought = 0;
            obj.totalCookies = 0.0;
            obj.refresh();
        }
        for (auto &up : Upgrades)
        {
            up.unlocked = 0;
            up.bought = 0;
        }
        BuildingsOwned = 0;
        UpgradesOwned = 0;
        RebuildUpgrades();
        TickerAge = 0;
        recalculateGains = 1;
        goldenCookie.reset();
        seasonPopup.reset();
        if (!bypass)
        {
            double prev = heavenlyChips;
            CalculatePrestige();
            double gained = heavenlyChips - prev;
            Popup("Game reset! +" + Beautify(gained) + " heavenly chips!");
        }
    }
    void HardReset()
    {
        for (auto &ac : Achievements)
            ac.won = 0;
        AchievementsOwned = 0;
        goldenClicks = 0;
        missedGoldenClicks = 0;
        Reset(true);
        resets = 0;
        fullDate = nowMs();
        cookiesReset = 0.0;
        CalculatePrestige();
        Popup("Save wiped!");
    }
    void Init()
    {
        particles.resize(50);
        textParticles.resize(20);
        ResetWrinklers();
        startDate = nowMs();
        fullDate = nowMs();
        lastDate = nowMs();
        InitData();
        goldenCookie.reset();
        seasonPopup.reset();
        if (!LoadFromSD())
        {
            CalculateGains();
            RebuildUpgrades();
        }
    }
    void Logic(int tvW, int tvH, int drcW, int drcH)
    {
        if (Has("A festive hat") && santaTransition > 0)
        {
            santaTransition++;
            if (santaTransition >= fps / 2)
                santaTransition = 0;
        }
        UpdateGrandmapocalypse(190.0, 290.0);
        if (BigCookieState == 1)
            BigCookieSize += (0.98 - BigCookieSize) * 0.5;
        else if (BigCookieState == 2)
            BigCookieSize += (1.05 - BigCookieSize) * 0.5;
        else
            BigCookieSize += (1.0 - BigCookieSize) * 0.5;
        for (auto &p : particles)
        {
            if (p.life != -1)
            {
                if (p.text.empty())
                    p.yd += 0.2 + rand01() * 0.1;
                p.x += p.xd;
                p.y += p.yd;
                p.life++;
                if (p.life >= fps * p.dur)
                    p.life = -1;
            }
        }
        for (auto &tp : textParticles)
        {
            if (tp.life != -1)
            {
                tp.life++;
                if (tp.life >= fps * 4)
                    tp.life = -1;
            }
        }
        milkProgress = AchievementsOwned / 25.0;
        if (milkProgress >= 0.5)
            Unlock("Kitten helpers");
        if (milkProgress >= 1.0)
            Unlock("Kitten workers");
        if (milkProgress >= 2.0)
            Unlock("Kitten engineers");
        if (milkProgress >= 3.0)
            Unlock("Kitten overseers");
        milkH = std::min(1.0, milkProgress) * 0.35;
        milkHd += (milkH - milkHd) * 0.02;
        if (autoclickerDetected > 0)
            autoclickerDetected--;
        if (researchT > 0)
            researchT--;
        if (researchT == 0 && nextResearch > 0)
        {
            Unlock(Upgrades[nextResearch].name);
            Popup("Researched: " + Upgrades[nextResearch].name);
            nextResearch = 0;
            researchT = -1;
        }
        if (recalculateGains)
            CalculateGains();
        Earn(cookiesPs / fps);
        if (cpsSucked > 0.0)
        {
            Dissolve((cookiesPs / fps) * cpsSucked);
            cookiesSucked += (cookiesPs / fps) * cpsSucked;
        }
        for (auto &obj : Objects)
        {
            obj.totalCookies += obj.storedTotalCps / fps;
        }
        if (cookies > 0 && cookiesPs > 0 && prefs.particles)
        {
            int interval = std::max(1, (int)std::ceil(fps / std::min(10.0, cookiesPs)));
            if (T % interval == 0)
                particleAdd();
        }
        if (frenzy > 0)
        {
            frenzy--;
            if (frenzy < 1)
                recalculateGains = 1;
        }
        if (clickFrenzy > 0)
        {
            clickFrenzy--;
            if (clickFrenzy < 1)
                recalculateGains = 1;
        }
        if (T % fps == 0 && rand01() < (1.0 / 500000.0))
            Win("Just plain lucky");
        if (T % (fps * 5) == 0)
        {
            int64_t timePlayed = nowMs() - startDate;
            if (cookiesEarned >= 1000000.0 && !Has("Heavenly chip secret"))
            {
                if (timePlayed <= 1000 * 60 * 35)
                    Win("Speed baking I");
                if (timePlayed <= 1000 * 60 * 25)
                    Win("Speed baking II");
                if (timePlayed <= 1000 * 60 * 15)
                    Win("Speed baking III");
            }
            if (cookiesEarned >= 9999999.0)
                UnlockList({"Oatmeal raisin cookies", "Peanut butter cookies", "Plain cookies", "Sugar cookies"});
            if (cookiesEarned >= 99999999.0)
                UnlockList({"Coconut cookies", "White chocolate cookies", "Macadamia nut cookies"});
            if (cookiesEarned >= 999999999.0)
                UnlockList({"Double-chip cookies", "White chocolate macadamia nut cookies", "All-chocolate cookies"});
            if (cookiesEarned >= 9999999999.0)
                UnlockList({"Dark chocolate-coated cookies", "White chocolate-coated cookies"});
            if (cookiesEarned >= 99999999999.0)
                UnlockList({"Eclipse cookies", "Zebra cookies"});
            if (cookiesEarned >= 999999999999.0)
                UnlockList({"Snickerdoodles", "Stroopwafels", "Macaroons"});
            if (cookiesEarned >= 999999999999.0 && Has("Snickerdoodles") && Has("Stroopwafels") && Has("Macaroons"))
            {
                Unlock("Empire biscuits");
                if (Has("Empire biscuits"))
                    Unlock("British tea biscuits");
                if (Has("British tea biscuits"))
                    Unlock("Chocolate british tea biscuits");
                if (Has("Chocolate british tea biscuits"))
                    Unlock("Round british tea biscuits");
                if (Has("Round british tea biscuits"))
                    Unlock("Round chocolate british tea biscuits");
                if (Has("Round chocolate british tea biscuits"))
                    Unlock("Round british tea biscuits with heart motif");
                if (Has("Round british tea biscuits with heart motif"))
                    Unlock("Round chocolate british tea biscuits with heart motif");
            }
            if (cookiesEarned >= 9999999999999.0)
            {
                UnlockList({"Madeleines", "Palmiers", "Palets", "Sables"});
                if (heavenlyChips >= 1)
                    Unlock("Caramoas");
                if (heavenlyChips >= 2)
                    Unlock("Sagalongs");
                if (heavenlyChips >= 3)
                    Unlock("Shortfoils");
                if (heavenlyChips >= 4)
                    Unlock("Win mints");
                if (heavenlyChips >= 10)
                    Unlock("Fig gluttons");
                if (heavenlyChips >= 100)
                    Unlock("Loreols");
                if (heavenlyChips >= 500)
                    Unlock("Jaffa cakes");
                if (heavenlyChips >= 2000)
                    Unlock("Grease's cups");
            }
            if (cookiesEarned >= 99999999999999.0)
                UnlockList({"Gingerbread men", "Gingerbread trees"});
            if (heavenlyChips > 0)
            {
                Unlock("Heavenly chip secret");
                if (Has("Heavenly chip secret"))
                    Unlock("Heavenly cookie stand");
                if (Has("Heavenly cookie stand"))
                    Unlock("Heavenly bakery");
                if (Has("Heavenly bakery"))
                    Unlock("Heavenly confectionery");
                if (Has("Heavenly confectionery"))
                    Unlock("Heavenly key");
                if (Has("Heavenly key"))
                    Win("Wholesome");
            }
            const char *moneyNames[] = {"Wake and bake", "Making some dough", "So baked right now", "Fledgling bakery", "Affluent bakery", "World-famous bakery", "Cosmic bakery", "Galactic bakery", "Universal bakery", "Timeless bakery", "Infinite bakery", "Immortal bakery", "You can stop now", "Cookies all the way down", "Overdose", "How?"};
            const double moneyVals[] = {1, 100, 1000, 10000, 100000, 1000000, 10000000, 100000000, 1000000000.0, 10000000000.0, 100000000000.0, 1000000000000.0, 10000000000000.0, 100000000000000.0, 1000000000000000.0, 10000000000000000.0};
            for (int i = 0; i < 16; ++i)
            {
                if (cookiesEarned >= moneyVals[i])
                    Win(moneyNames[i]);
            }
            int bOwned = 0;
            bool oneOfEach = true, mathematician = true, base10 = true, centennial = true;
            int totalObjs = (int)Objects.size();
            for (const auto &obj : Objects)
            {
                bOwned += obj.amount;
                if (obj.amount == 0)
                    oneOfEach = false;
                if (obj.amount < std::min(128.0, std::pow(2.0, (totalObjs - obj.id) - 1)))
                    mathematician = false;
                if (obj.amount < (totalObjs - obj.id) * 10)
                    base10 = false;
                if (obj.amount < 100)
                    centennial = false;
            }
            if (oneOfEach)
                Win("One with everything");
            if (mathematician)
                Win("Mathematician");
            if (base10)
                Win("Base 10");
            if (centennial)
                Win("Centennial");
            if (cookiesEarned >= 1000000.0 && cookieClicks <= 15)
                Win("Neverclick");
            if (cookiesEarned >= 1000000.0 && cookieClicks <= 0)
                Win("True Neverclick");
            if (handmadeCookies >= 1000.0)
            {
                Win("Clicktastic");
                Unlock("Plastic mouse");
            }
            if (handmadeCookies >= 100000.0)
            {
                Win("Clickathlon");
                Unlock("Iron mouse");
            }
            if (handmadeCookies >= 10000000.0)
            {
                Win("Clickolympics");
                Unlock("Titanium mouse");
            }
            if (handmadeCookies >= 1000000000.0)
            {
                Win("Clickorama");
                Unlock("Adamantium mouse");
            }
            if (handmadeCookies >= 100000000000.0)
            {
                Win("Clickasmic");
                Unlock("Unobtainium mouse");
            }
            if (Has("Skull cookies") && Has("Ghost cookies") && Has("Bat cookies") && Has("Slime cookies") && Has("Pumpkin cookies") && Has("Eyeball cookies") && Has("Spider cookies"))
                Win("Spooky cookies");
            if (wrinklersPopped >= 1)
                Win("Itchscratcher");
            if (wrinklersPopped >= 50)
                Win("Wrinklesquisher");
            if (wrinklersPopped >= 200)
                Win("Moistburster");
            if (cookiesEarned >= 25.0)
                Unlock("A festive hat");
            if (Has("Christmas tree biscuits") && Has("Snowflake biscuits") && Has("Snowman biscuits") && Has("Mistletoe biscuits") && Has("Candy cane biscuits") && Has("Bell biscuits") && Has("Present biscuits"))
                Win("Let it snow");
            if (reindeerClicked >= 1)
                Win("Oh deer");
            if (reindeerClicked >= 50)
                Win("Sleigh of hand");
            if (reindeerClicked >= 200)
                Win("Reindeer sleigher");
            if (bOwned >= 100)
                Win("Builder");
            if (bOwned >= 400)
                Win("Architect");
            if (bOwned >= 800)
                Win("Engineer");
            if (UpgradesOwned >= 20)
                Win("Enhancer");
            if (UpgradesOwned >= 50)
                Win("Augmenter");
            if (UpgradesOwned >= 100)
                Win("Upgrader");
            if (UpgradesOwned == 0 && cookiesEarned >= 1000000000.0)
                Win("Hardcore");
            if (heavenlyChips >= 1 && Has("Bingo center/Research facility"))
                Unlock("Persistent memory");
            int gTypes = Has("Farmer grandmas") + Has("Worker grandmas") + Has("Miner grandmas") + Has("Cosmic grandmas") + Has("Transmuted grandmas") + Has("Altered grandmas") + Has("Grandmas' grandmas") + Has("Antigrandmas");
            if (gTypes >= 7)
                Win("Elder");
            if (Objects[ObjectIndex["Grandma"]].amount >= 6 && !Has("Bingo center/Research facility") && HasAchiev("Elder"))
            {
                Unlock("Bingo center/Research facility");
            }
            if (pledges > 0)
                Win("Elder nap");
            if (pledges >= 5)
                Win("Elder slumber");
            if (pledges >= 10)
                Unlock("Sacrificial rolling pins");
            if (milkProgress > 0.1 && (720 * 0.4 + 128 - 16) > ((1.0 - milkHd) * 720))
                Win("Cookie-dunker");
        }
        cookiesd += (cookies - cookiesd) * 0.3;
        TickerAge--;
        if (TickerAge <= 0 || Ticker.empty())
            getNewTicker();
        goldenCookie.update(tvW, tvH);
        seasonPopup.update(tvW, tvH);
        if (T % (fps * 60) == 0 && T > fps * 10 && prefs.autosave)
            SaveToSD();
        T++;
        drawT++;
    }
} // namespace Game
