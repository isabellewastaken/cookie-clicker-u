#include "Game.hpp"
#include <algorithm>

namespace Game
{

    static double g_order = 0.0;
    static std::string g_type = "";
    static double g_power = 0.0;

    static GameObject &AddObject(const std::string &name, const std::string &commonName, const std::string &desc,
                                 const std::string &pic, const std::string &icon, const std::string &bg,
                                 double price, std::function<double()> cpsFunc,
                                 std::function<void()> buyFunc = nullptr)
    {
        GameObject obj;
        obj.id = (int)Objects.size();
        obj.name = name;
        obj.displayName = name;

        size_t p1 = commonName.find('|');
        size_t p2 = commonName.find('|', p1 + 1);
        obj.single = commonName.substr(0, p1);
        obj.plural = commonName.substr(p1 + 1, p2 - p1 - 1);
        obj.actionName = commonName.substr(p2 + 1);

        obj.desc = desc;
        obj.pic = pic;
        obj.icon = icon;
        obj.background = bg;
        obj.basePrice = price;
        obj.price = price;
        obj.cpsFunc = cpsFunc;
        obj.buyFunction = buyFunc;

        Objects.push_back(obj);
        ObjectIndex[name] = obj.id;
        return Objects.back();
    }

    static Upgrade &AddUpgrade(const std::string &name, const std::string &desc, double price,
                               int ix, int iy, std::function<void()> buyFunc = nullptr)
    {
        Upgrade up;
        up.id = (int)Upgrades.size();
        up.name = name;
        up.desc = desc;
        up.basePrice = price;
        up.iconX = ix;
        up.iconY = iy;
        up.buyFunction = buyFunc;
        up.order = g_order + up.id * 0.001;
        up.type = g_type;
        up.power = g_power;

        Upgrades.push_back(up);
        UpgradeIndex[name] = up.id;
        return Upgrades.back();
    }

    static Achievement &AddAchievement(const std::string &name, const std::string &desc,
                                       int ix, int iy, int hide = 0, const std::string &cat = "none")
    {
        Achievement ac;
        ac.id = (int)Achievements.size();
        ac.name = name;
        ac.desc = desc;
        ac.iconX = ix;
        ac.iconY = iy;
        ac.hide = hide;
        ac.order = g_order + ac.id * 0.001;
        ac.category = cat;

        Achievements.push_back(ac);
        AchievementIndex[name] = ac.id;
        return Achievements.back();
    }

    void InitData()
    {
        Objects.clear();
        ObjectIndex.clear();
        Upgrades.clear();
        UpgradeIndex.clear();
        Achievements.clear();
        AchievementIndex.clear();

        // =========================================================================
        // 10 BUILDINGS (1:1 v1.0403)
        // =========================================================================
        AddObject("Cursor", "cursor|cursors|clicked", "Autoclicks once every 10 seconds.", "cursor", "cursoricon", "", 15.0, []()
                  {
                  double add = 0.0;
                  if (Has("Thousand fingers")) add += 0.1;
                  if (Has("Million fingers")) add += 0.5;
                  if (Has("Billion fingers")) add += 2.0;
                  if (Has("Trillion fingers")) add += 10.0;
                  if (Has("Quadrillion fingers")) add += 20.0;
                  if (Has("Quintillion fingers")) add += 100.0;
                  if (Has("Sextillion fingers")) add += 200.0;
                  double num = 0.0;
                  for (const auto& o : Objects) {
                      if (o.name != "Cursor") num += o.amount;
                  }
                  add *= num;
                  return ComputeCps(0.1, Has("Reinforced index finger") * 0.1,
                                    Has("Carpal tunnel prevention cream") + Has("Ambidextrous"), add); }, []()
                  {
                  int amt = Objects[ObjectIndex["Cursor"]].amount;
                  if (amt >= 1) UnlockList({"Reinforced index finger", "Carpal tunnel prevention cream"});
                  if (amt >= 10) Unlock("Ambidextrous");
                  if (amt >= 20) Unlock("Thousand fingers");
                  if (amt >= 40) Unlock("Million fingers");
                  if (amt >= 80) Unlock("Billion fingers");
                  if (amt >= 120) Unlock("Trillion fingers");
                  if (amt >= 160) Unlock("Quadrillion fingers");
                  if (amt >= 200) Unlock("Quintillion fingers");
                  if (amt >= 240) Unlock("Sextillion fingers");

                  if (amt >= 1) Win("Click");
                  if (amt >= 2) Win("Double-click");
                  if (amt >= 50) Win("Mouse wheel");
                  if (amt >= 100) Win("Of Mice and Men");
                  if (amt >= 200) Win("The Digital"); });

        const int SpecialGrandmaUnlock = 15;

        auto &grandma = AddObject("Grandma", "grandma|grandmas|baked", "A nice grandma to bake more cookies.", "grandma", "grandmaIcon", "grandmaBackground", 100.0, []()
                                  {
                  int mult = 0;
                  if (Has("Farmer grandmas")) mult++;
                  if (Has("Worker grandmas")) mult++;
                  if (Has("Miner grandmas")) mult++;
                  if (Has("Cosmic grandmas")) mult++;
                  if (Has("Transmuted grandmas")) mult++;
                  if (Has("Altered grandmas")) mult++;
                  if (Has("Grandmas' grandmas")) mult++;
                  if (Has("Antigrandmas")) mult++;
                  if (Has("Bingo center/Research facility")) mult += 2;
                  if (Has("Ritual rolling pins")) mult++;
                  if (Has("Naughty list")) mult++;
                  double add = 0.0;
                  if (Has("One mind")) add += Objects[ObjectIndex["Grandma"]].amount * 0.02;
                  if (Has("Communal brainsweep")) add += Objects[ObjectIndex["Grandma"]].amount * 0.02;
                  if (Has("Elder Pact")) add += Objects[ObjectIndex["Portal"]].amount * 0.05;
                  return ComputeCps(0.5, Has("Forwards from grandma") * 0.3 + add,
                                    Has("Steel-plated rolling pins") + Has("Lubricated dentures") +
                                    Has("Prune juice") + Has("Double-thick glasses") + mult); }, []()
                                  {
                  int amt = Objects[ObjectIndex["Grandma"]].amount;
                  if (amt >= 1) UnlockList({"Forwards from grandma", "Steel-plated rolling pins"});
                  if (amt >= 10) Unlock("Lubricated dentures");
                  if (amt >= 50) Unlock("Prune juice");
                  if (amt >= 100) Unlock("Double-thick glasses");

                  if (amt >= 1) Win("Grandma's cookies");
                  if (amt >= 50) Win("Sloppy kisses");
                  if (amt >= 100) Win("Retirement home");
                  if (amt >= 150) Win("Friend of the ancients");
                  if (amt >= 200) Win("Ruler of the ancients"); });
        grandma.sellFunction = []()
        {
            Win("Just wrong");
            if (Objects[ObjectIndex["Grandma"]].amount == 0)
            {
                Lock("Elder Pledge");
                CollectWrinklers();
                pledgeT = 0;
            }
        };

        AddObject("Farm", "farm|farms|harvested", "Grows cookie plants from cookie seeds.", "farm", "farmIcon", "farmBackground", 500.0, []()
                  { return ComputeCps(4.0, Has("Cheap hoes") * 1.0,
                                      Has("Fertilizer") + Has("Cookie trees") +
                                          Has("Genetically-modified cookies") + Has("Gingerbread scarecrows")); }, []()
                  {
                  int amt = Objects[ObjectIndex["Farm"]].amount;
                  if (amt >= 1) UnlockList({"Cheap hoes", "Fertilizer"});
                  if (amt >= 10) Unlock("Cookie trees");
                  if (amt >= 50) Unlock("Genetically-modified cookies");
                  if (amt >= 100) Unlock("Gingerbread scarecrows");
                  if (amt >= SpecialGrandmaUnlock && Objects[ObjectIndex["Grandma"]].amount > 0) Unlock("Farmer grandmas");
                  if (amt >= 1) Win("My first farm");
                  if (amt >= 50) Win("Reap what you sow");
                  if (amt >= 100) Win("Farm ill"); });

        AddObject("Factory", "factory|factories|mass-produced", "Produces large quantities of cookies.", "factory", "factoryIcon", "factoryBackground", 3000.0, []()
                  { return ComputeCps(10.0, Has("Sturdier conveyor belts") * 4.0,
                                      Has("Child labor") + Has("Sweatshop") +
                                          Has("Radium reactors") + Has("Recombobulators")); }, []()
                  {
                  int amt = Objects[ObjectIndex["Factory"]].amount;
                  if (amt >= 1) UnlockList({"Sturdier conveyor belts", "Child labor"});
                  if (amt >= 10) Unlock("Sweatshop");
                  if (amt >= 50) Unlock("Radium reactors");
                  if (amt >= 100) Unlock("Recombobulators");
                  if (amt >= SpecialGrandmaUnlock && Objects[ObjectIndex["Grandma"]].amount > 0) Unlock("Worker grandmas");
                  if (amt >= 1) Win("Production chain");
                  if (amt >= 50) Win("Industrial revolution");
                  if (amt >= 100) Win("Global warming"); });

        AddObject("Mine", "mine|mines|mined", "Mines out cookie dough and chocolate chips.", "mine", "mineIcon", "mineBackground", 10000.0, []()
                  { return ComputeCps(40.0, Has("Sugar gas") * 10.0,
                                      Has("Megadrill") + Has("Ultradrill") +
                                          Has("Ultimadrill") + Has("H-bomb mining")); }, []()
                  {
                  int amt = Objects[ObjectIndex["Mine"]].amount;
                  if (amt >= 1) UnlockList({"Sugar gas", "Megadrill"});
                  if (amt >= 10) Unlock("Ultradrill");
                  if (amt >= 50) Unlock("Ultimadrill");
                  if (amt >= 100) Unlock("H-bomb mining");
if (amt >= SpecialGrandmaUnlock && Objects[ObjectIndex["Grandma"]].amount > 0) Unlock("Miner grandmas");
if (amt >= 1) Win("You know the drill");
if (amt >= 50) Win("Excavation site");
if (amt >= 100) Win("Hollow the planet"); });
        AddObject("Shipment", "shipment|shipments|shipped", "Brings in fresh cookies from the cookie planet.", "shipment", "shipmentIcon", "shipmentBackground", 40000.0, []() { return ComputeCps(100.0, Has("Vanilla nebulae") * 30.0,
                                                                                                                                                                                              Has("Wormholes") + Has("Frequent flyer") +
                                                                                                                                                                                                  Has("Warp drive") + Has("Chocolate monoliths")); }, []() {
int amt = Objects[ObjectIndex["Shipment"]].amount;
if (amt >= 1) UnlockList({"Vanilla nebulae", "Wormholes"});
if (amt >= 10) Unlock("Frequent flyer");
if (amt >= 50) Unlock("Warp drive");
if (amt >= 100) Unlock("Chocolate monoliths");
if (amt >= SpecialGrandmaUnlock && Objects[ObjectIndex["Grandma"]].amount > 0) Unlock("Cosmic grandmas");
if (amt >= 1) Win("Expedition");
if (amt >= 50) Win("Galactic highway");
if (amt >= 100) Win("Far far away"); });
        AddObject("Alchemy lab", "alchemy lab|alchemy labs|transmuted", "Turns gold into cookies!", "alchemylab", "alchemylabIcon", "alchemylabBackground", 200000.0, []() { return ComputeCps(400.0, Has("Antimony") * 100.0,
                                                                                                                                                                                          Has("Essence of dough") + Has("True chocolate") +
                                                                                                                                                                                              Has("Ambrosia") + Has("Aqua crustulae")); }, []() {
int amt = Objects[ObjectIndex["Alchemy lab"]].amount;
if (amt >= 1) UnlockList({"Antimony", "Essence of dough"});
if (amt >= 10) Unlock("True chocolate");
if (amt >= 50) Unlock("Ambrosia");
if (amt >= 100) Unlock("Aqua crustulae");
if (amt >= SpecialGrandmaUnlock && Objects[ObjectIndex["Grandma"]].amount > 0) Unlock("Transmuted grandmas");
if (amt >= 1) Win("Transmutation");
if (amt >= 50) Win("Transmogrification");
if (amt >= 100) Win("Gold member"); });
        AddObject("Portal", "portal|portals|retrieved", "Opens a door to the Cookieverse.", "portal", "portalIcon", "portalBackground", 1666666.0, []() { return ComputeCps(6666.0, Has("Ancient tablet") * 1666.0,
                                                                                                                                                                       Has("Insane oatling workers") + Has("Soul bond") +
                                                                                                                                                                           Has("Sanity dance") + Has("Brane transplant")); }, []() {
int amt = Objects[ObjectIndex["Portal"]].amount;
if (amt >= 1) UnlockList({"Ancient tablet", "Insane oatling workers"});
if (amt >= 10) Unlock("Soul bond");
if (amt >= 50) Unlock("Sanity dance");
if (amt >= 100) Unlock("Brane transplant");
if (amt >= SpecialGrandmaUnlock && Objects[ObjectIndex["Grandma"]].amount > 0) Unlock("Altered grandmas");
if (amt >= 1) Win("A whole new world");
if (amt >= 50) Win("Now you're thinking");
if (amt >= 100) Win("Dimensional shift"); });
        AddObject("Time machine", "time machine|time machines|recovered", "Brings cookies from the past, before they were even eaten.", "timemachine", "timemachineIcon", "timemachineBackground", 123456789.0, []() { return ComputeCps(98765.0, Has("Flux capacitors") * 9876.0,
                                                                                                                                                                                                                                    Has("Time paradox resolver") + Has("Quantum conundrum") +
                                                                                                                                                                                                                                        Has("Causality enforcer") + Has("Yestermorrow comparators")); }, []() {
int amt = Objects[ObjectIndex["Time machine"]].amount;
if (amt >= 1) UnlockList({"Flux capacitors", "Time paradox resolver"});
if (amt >= 10) Unlock("Quantum conundrum");
if (amt >= 50) Unlock("Causality enforcer");
if (amt >= 100) Unlock("Yestermorrow comparators");
if (amt >= SpecialGrandmaUnlock && Objects[ObjectIndex["Grandma"]].amount > 0) Unlock("Grandmas' grandmas");
if (amt >= 1) Win("Time warp");
if (amt >= 50) Win("Alternate timeline");
if (amt >= 100) Win("Rewriting history"); });
        AddObject("Antimatter condenser", "antimatter condenser|antimatter condensers|condensed", "Condenses the antimatter in the universe into cookies.", "antimattercondenser", "antimattercondenserIcon", "antimattercondenserBackground", 3999999999.0, []() { return ComputeCps(999999.0, Has("Sugar bosons") * 99999.0,
                                                                                                                                                                                                                                                                                 Has("String theory") + Has("Large macaron collider") +
                                                                                                                                                                                                                                                                                     Has("Big bang bake") + Has("Reverse cyclotrons")); }, []() {
int amt = Objects[ObjectIndex["Antimatter condenser"]].amount;
if (amt >= 1) UnlockList({"Sugar bosons", "String theory"});
if (amt >= 10) Unlock("Large macaron collider");
if (amt >= 50) Unlock("Big bang bake");
if (amt >= 100) Unlock("Reverse cyclotrons");
if (amt >= SpecialGrandmaUnlock && Objects[ObjectIndex["Grandma"]].amount > 0) Unlock("Antigrandmas");
if (amt >= 1) Win("Antibatter");
if (amt >= 50) Win("Quirky quarks");
if (amt >= 100) Win("It does matter!"); });
        // =========================================================================
        // ALL UPGRADES (EXACT ORDER & IDs FOR SAVE COMPATIBILITY)
        // =========================================================================
        const double tier1 = 10.0, tier2 = 100.0, tier3 = 1000.0, tier4 = 50000.0, tier5 = 1000000.0;
        g_order = 100;
        AddUpgrade("Reinforced index finger", "The mouse gains +1 cookie per click. Cursors gain +0.1 base CpS.", 100, 0, 0);
        AddUpgrade("Carpal tunnel prevention cream", "The mouse and cursors are twice as efficient.", 400, 0, 0);
        AddUpgrade("Ambidextrous", "The mouse and cursors are twice as efficient.", 10000, 0, 6);
        AddUpgrade("Thousand fingers", "The mouse and cursors gain +0.1 cookies for each non-cursor object owned.", 500000, 0, 6);
        AddUpgrade("Million fingers", "The mouse and cursors gain +0.5 cookies for each non-cursor object owned.", 50000000, 1, 6);
        AddUpgrade("Billion fingers", "The mouse and cursors gain +2 cookies for each non-cursor object owned.", 500000000, 2, 6);
        AddUpgrade("Trillion fingers", "The mouse and cursors gain +10 cookies for each non-cursor object owned.", 5000000000.0, 3, 6);
        g_order = 200;
        AddUpgrade("Forwards from grandma", "Grandmas gain +0.3 base CpS.", 100.0 * tier1, 1, 0);
        AddUpgrade("Steel-plated rolling pins", "Grandmas are twice as efficient.", 100.0 * tier2, 1, 0);
        AddUpgrade("Lubricated dentures", "Grandmas are twice as efficient.", 100.0 * tier3, 1, 1);
        g_order = 300;
        AddUpgrade("Cheap hoes", "Farms gain +1 base CpS.", 500.0 * tier1, 2, 0);
        AddUpgrade("Fertilizer", "Farms are twice as efficient.", 500.0 * tier2, 2, 0);
        AddUpgrade("Cookie trees", "Farms are twice as efficient.", 500.0 * tier3, 2, 1);
        g_order = 400;
        AddUpgrade("Sturdier conveyor belts", "Factories gain +4 base CpS.", 3000.0 * tier1, 4, 0);
        AddUpgrade("Child labor", "Factories are twice as efficient.", 3000.0 * tier2, 4, 0);
        AddUpgrade("Sweatshop", "Factories are twice as efficient.", 3000.0 * tier3, 4, 1);
        g_order = 500;
        AddUpgrade("Sugar gas", "Mines gain +10 base CpS.", 10000.0 * tier1, 3, 0);
        AddUpgrade("Megadrill", "Mines are twice as efficient.", 10000.0 * tier2, 3, 0);
        AddUpgrade("Ultradrill", "Mines are twice as efficient.", 10000.0 * tier3, 3, 1);
        g_order = 600;
        AddUpgrade("Vanilla nebulae", "Shipments gain +30 base CpS.", 40000.0 * tier1, 5, 0);
        AddUpgrade("Wormholes", "Shipments are twice as efficient.", 40000.0 * tier2, 5, 0);
        AddUpgrade("Frequent flyer", "Shipments are twice as efficient.", 40000.0 * tier3, 5, 1);
        g_order = 700;
        AddUpgrade("Antimony", "Alchemy labs gain +100 base CpS.", 200000.0 * tier1, 6, 0);
        AddUpgrade("Essence of dough", "Alchemy labs are twice as efficient.", 200000.0 * tier2, 6, 0);
        AddUpgrade("True chocolate", "Alchemy labs are twice as efficient.", 200000.0 * tier3, 6, 1);
        g_order = 800;
        AddUpgrade("Ancient tablet", "Portals gain +1,666 base CpS.", 1666666.0 * tier1, 7, 0);
        AddUpgrade("Insane oatling workers", "Portals are twice as efficient.", 1666666.0 * tier2, 7, 0);
        AddUpgrade("Soul bond", "Portals are twice as efficient.", 1666666.0 * tier3, 7, 1);
        g_order = 900;
        AddUpgrade("Flux capacitors", "Time machines gain +9,876 base CpS.", 1234567890.0, 8, 0);
        AddUpgrade("Time paradox resolver", "Time machines are twice as efficient.", 9876543210.0, 8, 0);
        AddUpgrade("Quantum conundrum", "Time machines are twice as efficient.", 98765456789.0, 8, 1);
        g_order = 20000;
        AddUpgrade("Kitten helpers", "You gain more CpS the more milk you have.", 9000000.0, 1, 7);
        AddUpgrade("Kitten workers", "You gain more CpS the more milk you have.", 9000000000.0, 2, 7);
        g_order = 10000;
        g_type = "cookie";
        g_power = 5;
        AddUpgrade("Oatmeal raisin cookies", "Cookie production multiplier +5%.", 99999999.0, 0, 3);
        AddUpgrade("Peanut butter cookies", "Cookie production multiplier +5%.", 99999999.0, 1, 3);
        AddUpgrade("Plain cookies", "Cookie production multiplier +5%.", 99999999.0, 2, 3);
        AddUpgrade("Coconut cookies", "Cookie production multiplier +5%.", 999999999.0, 3, 3);
        AddUpgrade("White chocolate cookies", "Cookie production multiplier +5%.", 999999999.0, 4, 3);
        AddUpgrade("Macadamia nut cookies", "Cookie production multiplier +5%.", 999999999.0, 5, 3);
        g_power = 10;
        AddUpgrade("Double-chip cookies", "Cookie production multiplier +10%.", 99999999999.0, 6, 3);
        g_power = 5;
        AddUpgrade("Sugar cookies", "Cookie production multiplier +5%.", 99999999.0, 7, 3);
        g_power = 10;
        AddUpgrade("White chocolate macadamia nut cookies", "Cookie production multiplier +10%.", 99999999999.0, 8, 3);
        AddUpgrade("All-chocolate cookies", "Cookie production multiplier +10%.", 99999999999.0, 9, 3);
        g_type = "";
        g_power = 0;
        g_order = 100;
        AddUpgrade("Quadrillion fingers", "The mouse and cursors gain +20 cookies for each non-cursor object owned.", 50000000000.0, 3, 6);
        g_order = 200;
        AddUpgrade("Prune juice", "Grandmas are twice as efficient.", 100.0 * tier4, 1, 2);
        g_order = 300;
        AddUpgrade("Genetically-modified cookies", "Farms are twice as efficient.", 500.0 * tier4, 2, 2);
        g_order = 400;
        AddUpgrade("Radium reactors", "Factories are twice as efficient.", 3000.0 * tier4, 4, 2);
        g_order = 500;
        AddUpgrade("Ultimadrill", "Mines are twice as efficient.", 10000.0 * tier4, 3, 2);
        g_order = 600;
        AddUpgrade("Warp drive", "Shipments are twice as efficient.", 40000.0 * tier4, 5, 2);
        g_order = 700;
        AddUpgrade("Ambrosia", "Alchemy labs are twice as efficient.", 200000.0 * tier4, 6, 2);
        g_order = 800;
        AddUpgrade("Sanity dance", "Portals are twice as efficient.", 1666666.0 * tier4, 7, 2);
        g_order = 900;
        AddUpgrade("Causality enforcer", "Time machines are twice as efficient.", 1234567890000.0, 8, 2);
        g_order = 5000;
        AddUpgrade("Lucky day", "Golden cookies appear twice as often and stay twice as long.", 777777777.0, 10, 1);
        AddUpgrade("Serendipity", "Golden cookies appear twice as often and stay twice as long.", 77777777777.0, 10, 1);
        g_order = 20000;
        AddUpgrade("Kitten engineers", "You gain more CpS the more milk you have.", 9000000000000.0, 3, 7);
        g_order = 10000;
        g_type = "cookie";
        g_power = 15;
        AddUpgrade("Dark chocolate-coated cookies", "Cookie production multiplier +15%.", 999999999999.0, 10, 3);
        AddUpgrade("White chocolate-coated cookies", "Cookie production multiplier +15%.", 999999999999.0, 11, 3);
        g_type = "";
        g_power = 0;
        g_order = 250;
        AddUpgrade("Farmer grandmas", "Grandmas are twice as efficient.", 500.0 * tier2, 10, 9);
        AddUpgrade("Worker grandmas", "Grandmas are twice as efficient.", 3000.0 * tier2, 10, 9);
        AddUpgrade("Miner grandmas", "Grandmas are twice as efficient.", 10000.0 * tier2, 10, 9);
        AddUpgrade("Cosmic grandmas", "Grandmas are twice as efficient.", 40000.0 * tier2, 10, 9);
        AddUpgrade("Transmuted grandmas", "Grandmas are twice as efficient.", 200000.0 * tier2, 10, 9);
        AddUpgrade("Altered grandmas", "Grandmas are twice as efficient.", 1666666.0 * tier2, 10, 9);
        AddUpgrade("Grandmas' grandmas", "Grandmas are twice as efficient.", 123456789.0 * tier2, 10, 9);
        g_order = 14000;
        AddUpgrade("Bingo center/Research facility", "Grandmas are 4 times as efficient. Regularly unlocks new upgrades.", 100000000000.0, 11, 9,
                   []() { SetResearch("Specialized chocolate chips"); });
        g_order = 15000;
        AddUpgrade("Specialized chocolate chips", "[Research] Cookie production multiplier +1%.", 10000000000.0, 0, 9, []() { SetResearch("Designer cocoa beans"); });
        AddUpgrade("Designer cocoa beans", "[Research] Cookie production multiplier +2%.", 20000000000.0, 1, 9, []() { SetResearch("Ritual rolling pins"); });
        AddUpgrade("Ritual rolling pins", "[Research] Grandmas are twice as efficient.", 40000000000.0, 2, 9, []() { SetResearch("Underworld ovens"); });
        AddUpgrade("Underworld ovens", "[Research] Cookie production multiplier +3%.", 80000000000.0, 3, 9, []() { SetResearch("One mind"); });
        AddUpgrade("One mind", "[Research] Each grandma gains +1 base CpS for every 50 grandmas.", 160000000000.0, 4, 9, []() { elderWrath = 1; SetResearch("Exotic nuts"); });
        AddUpgrade("Exotic nuts", "[Research] Cookie production multiplier +4%.", 320000000000.0, 5, 9, []() { SetResearch("Communal brainsweep"); });
        AddUpgrade("Communal brainsweep", "[Research] Each grandma gains another +1 base CpS for every 50 grandmas.", 640000000000.0, 6, 9, []() { elderWrath = 2; SetResearch("Arcane sugar"); });
        AddUpgrade("Arcane sugar", "[Research] Cookie production multiplier +5%.", 1280000000000.0, 7, 9, []() { SetResearch("Elder Pact"); });
        AddUpgrade("Elder Pact", "[Research] Each grandma gains +1 base CpS for every 20 portals.", 2560000000000.0, 8, 9, []() { elderWrath = 3; });
        auto &pledge = AddUpgrade("Elder Pledge", "[Repeatable] Contains the wrath of the elders, at least for a while.", 1.0, 9, 9, []() {
            elderWrath = 0;
            pledges++;
            pledgeT = fps * 60 * (Has("Sacrificial rolling pins") ? 60 : 30);
            Upgrades[UpgradeIndex["Elder Pledge"]].basePrice = std::pow(8.0, std::min(pledges + 2, 14));
            Unlock("Elder Covenant");
            CollectWrinklers();
        });
        pledge.hide = 3;
        g_order = 150;
        AddUpgrade("Plastic mouse", "Clicking gains +1% of your CpS.", 50000.0, 11, 0);
        AddUpgrade("Iron mouse", "Clicking gains +1% of your CpS.", 5000000.0, 11, 0);
        AddUpgrade("Titanium mouse", "Clicking gains +1% of your CpS.", 500000000.0, 11, 1);
        AddUpgrade("Adamantium mouse", "Clicking gains +1% of your CpS.", 50000000000.0, 11, 2);
        g_order = 40000;
        auto &u1 = AddUpgrade("Ultrascience", "Research takes only 5 seconds.", 7.0, 9, 2);
        u1.hide = 3;
        u1.debug = 1;
        g_order = 10000;
        g_type = "cookie";
        g_power = 15;
        AddUpgrade("Eclipse cookies", "Cookie production multiplier +15%.", 9999999999999.0, 0, 4);
        AddUpgrade("Zebra cookies", "Cookie production multiplier +15%.", 9999999999999.0, 1, 4);
        g_type = "";
        g_power = 0;
        g_order = 100;
        AddUpgrade("Quintillion fingers", "The mouse and cursors gain +100 cookies for each non-cursor object owned.", 50000000000000.0, 3, 6);
        g_order = 40000;
        auto &u2 = AddUpgrade("Gold hoard", "Golden cookies appear really often.", 7.0, 10, 1);
        u2.hide = 3;
        u2.debug = 1;
        g_order = 15000;
        auto &cov = AddUpgrade("Elder Covenant", "[Switch] Puts a permanent end to the elders' wrath, at the price of 5% of your CpS.", 66666666666666.0, 8, 9, []() {
            pledgeT = 0;
            Lock("Revoke Elder Covenant");
            Unlock("Revoke Elder Covenant");
            Lock("Elder Pledge");
            Win("Elder calm");
            CollectWrinklers();
        });
        cov.hide = 3;
        auto &rev = AddUpgrade("Revoke Elder Covenant", "[Switch] You will get 5% of your CpS back, but the grandmatriarchs will return.", 6666666666.0, 8, 9, []() {
            Lock("Elder Covenant");
            Unlock("Elder Covenant");
        });
        rev.hide = 3;
        g_order = 5000;
        AddUpgrade("Get lucky", "Golden cookie effects last twice as long.", 77777777777777.0, 10, 1);
        g_order = 15000;
        AddUpgrade("Sacrificial rolling pins", "Elder pledge lasts twice as long.", 2888888888888.0, 2, 9);
        g_order = 10000;
        g_type = "cookie";
        g_power = 15;
        AddUpgrade("Snickerdoodles", "Cookie production multiplier +15%.", 99999999999999.0, 2, 4);
        AddUpgrade("Stroopwafels", "Cookie production multiplier +15%.", 99999999999999.0, 3, 4);
        AddUpgrade("Macaroons", "Cookie production multiplier +15%.", 99999999999999.0, 4, 4);
        g_type = "";
        g_power = 0;
        g_order = 40000;
        auto &u3 = AddUpgrade("Neuromancy", "Can toggle upgrades on and off at will in the stats menu.", 7.0, 4, 9);
        u3.hide = 3;
        u3.debug = 1;
        g_order = 10000;
        g_type = "cookie";
        g_power = 15;
        AddUpgrade("Empire biscuits", "Cookie production multiplier +15%.", 99999999999999.0, 5, 4);
        AddUpgrade("British tea biscuits", "Cookie production multiplier +15%.", 99999999999999.0, 6, 4);
        AddUpgrade("Chocolate british tea biscuits", "Cookie production multiplier +15%.", 99999999999999.0, 7, 4);
        AddUpgrade("Round british tea biscuits", "Cookie production multiplier +15%.", 99999999999999.0, 8, 4);
        AddUpgrade("Round chocolate british tea biscuits", "Cookie production multiplier +15%.", 99999999999999.0, 9, 4);
        AddUpgrade("Round british tea biscuits with heart motif", "Cookie production multiplier +15%.", 99999999999999.0, 10, 4);
        AddUpgrade("Round chocolate british tea biscuits with heart motif", "Cookie production multiplier +15%.", 99999999999999.0, 11, 4);
        g_type = "";
        g_power = 0;
        g_order = 1000;
        AddUpgrade("Sugar bosons", "Antimatter condensers gain +99,999 base CpS.", 3999999999.0 * tier1, 13, 0);
        AddUpgrade("String theory", "Antimatter condensers are twice as efficient.", 3999999999.0 * tier2, 13, 0);
        AddUpgrade("Large macaron collider", "Antimatter condensers are twice as efficient.", 3999999999.0 * tier3, 13, 1);
        AddUpgrade("Big bang bake", "Antimatter condensers are twice as efficient.", 3999999999.0 * tier4, 13, 2);
        g_order = 250;
        AddUpgrade("Antigrandmas", "Grandmas are twice as efficient.", 3999999999.0 * tier2, 10, 9);
        g_order = 10000;
        g_type = "cookie";
        g_power = 20;
        AddUpgrade("Madeleines", "Cookie production multiplier +20%.", 199999999999999.0, 12, 3);
        AddUpgrade("Palmiers", "Cookie production multiplier +20%.", 199999999999999.0, 13, 3);
        AddUpgrade("Palets", "Cookie production multiplier +20%.", 199999999999999.0, 12, 4);
        AddUpgrade("Sables", "Cookie production multiplier +20%.", 199999999999999.0, 13, 4);
        g_type = "";
        g_power = 0;
        g_order = 20000;
        AddUpgrade("Kitten overseers", "You gain more CpS the more milk you have.", 900000000000000.0, 8, 7);
        g_order = 100;
        AddUpgrade("Sextillion fingers", "The mouse and cursors gain +200 cookies for each non-cursor object owned.", 500000000000000.0, 12, 13);
        g_order = 200;
        AddUpgrade("Double-thick glasses", "Grandmas are twice as efficient.", 100.0 * tier5, 1, 13);
        g_order = 300;
        AddUpgrade("Gingerbread scarecrows", "Farms are twice as efficient.", 500.0 * tier5, 2, 13);
        g_order = 400;
        AddUpgrade("Recombobulators", "Factories are twice as efficient.", 3000.0 * tier5, 4, 13);
        g_order = 500;
        AddUpgrade("H-bomb mining", "Mines are twice as efficient.", 10000.0 * tier5, 3, 13);
        g_order = 600;
        AddUpgrade("Chocolate monoliths", "Shipments are twice as efficient.", 40000.0 * tier5, 5, 13);
        g_order = 700;
        AddUpgrade("Aqua crustulae", "Alchemy labs are twice as efficient.", 200000.0 * tier5, 6, 13);
        g_order = 800;
        AddUpgrade("Brane transplant", "Portals are twice as efficient.", 1666666.0 * tier5, 7, 13);
        g_order = 900;
        AddUpgrade("Yestermorrow comparators", "Time machines are twice as efficient.", 123456789.0 * tier5, 8, 13);
        g_order = 1000;
        AddUpgrade("Reverse cyclotrons", "Antimatter condensers are twice as efficient.", 3999999999.0 * tier5, 13, 13);
        g_order = 150;
        AddUpgrade("Unobtainium mouse", "Clicking gains +1% of your CpS.", 5000000000000.0, 11, 13);
        g_order = 10000;
        g_type = "cookie";
        g_power = 25;
        AddUpgrade("Caramoas", "Cookie production multiplier +25%.", 999999999999999.0, 14, 4);
        AddUpgrade("Sagalongs", "Cookie production multiplier +25%.", 999999999999999.0, 15, 3);
        AddUpgrade("Shortfoils", "Cookie production multiplier +25%.", 999999999999999.0, 15, 4);
        AddUpgrade("Win mints", "Cookie production multiplier +25%.", 999999999999999.0, 14, 3);
        g_type = "";
        g_power = 0;
        g_order = 40000;
        auto &u4 = AddUpgrade("Perfect idling", "You keep producing cookies even while the game is closed.", 7.0, 10, 0);
        u4.hide = 3;
        u4.debug = 1;
        g_order = 10000;
        g_type = "cookie";
        g_power = 25;
        AddUpgrade("Fig gluttons", "Cookie production multiplier +25%.", 999999999999999.0, 17, 4);
        AddUpgrade("Loreols", "Cookie production multiplier +25%.", 999999999999999.0, 16, 3);
        AddUpgrade("Jaffa cakes", "Cookie production multiplier +25%.", 999999999999999.0, 17, 3);
        AddUpgrade("Grease's cups", "Cookie production multiplier +25%.", 999999999999999.0, 16, 4);
        g_type = "";
        g_power = 0;
        g_order = 30000;
        AddUpgrade("Heavenly chip secret", "Unlocks 5% of the potential of your heavenly chips.", 11.0, 19, 7);
        AddUpgrade("Heavenly cookie stand", "Unlocks 25% of the potential of your heavenly chips.", 1111.0, 18, 7);
        AddUpgrade("Heavenly bakery", "Unlocks 50% of the potential of your heavenly chips.", 111111.0, 17, 7);
        AddUpgrade("Heavenly confectionery", "Unlocks 75% of the potential of your heavenly chips.", 11111111.0, 16, 7);
        AddUpgrade("Heavenly key", "Unlocks 100% of the potential of your heavenly chips.", 1111111111.0, 15, 7);
        g_order = 10100;
        g_type = "cookie";
        g_power = 20;
        AddUpgrade("Skull cookies", "Cookie production multiplier +20%.", 444444444444.0, 12, 8);
        AddUpgrade("Ghost cookies", "Cookie production multiplier +20%.", 444444444444.0, 13, 8);
        AddUpgrade("Bat cookies", "Cookie production multiplier +20%.", 444444444444.0, 14, 8);
        AddUpgrade("Slime cookies", "Cookie production multiplier +20%.", 444444444444.0, 15, 8);
        AddUpgrade("Pumpkin cookies", "Cookie production multiplier +20%.", 444444444444.0, 16, 8);
        AddUpgrade("Eyeball cookies", "Cookie production multiplier +20%.", 444444444444.0, 17, 8);
        AddUpgrade("Spider cookies", "Cookie production multiplier +20%.", 444444444444.0, 18, 8);
        g_type = "";
        g_power = 0;
        g_order = 14000;
        AddUpgrade("Persistent memory", "Subsequent research will be 10 times as fast.", 100000000000.0, 9, 2);
        g_order = 40000;
        auto &u5 = AddUpgrade("Wrinkler doormat", "Wrinklers spawn much more frequently.", 7.0, 19, 8);
        u5.hide = 3;
        u5.debug = 1;
        g_order = 10200;
        g_type = "cookie";
        g_power = 20;
        AddUpgrade("Christmas tree biscuits", "Cookie production multiplier +20%.", 252525252525.0, 12, 10);
        AddUpgrade("Snowflake biscuits", "Cookie production multiplier +20%.", 252525252525.0, 13, 10);
        AddUpgrade("Snowman biscuits", "Cookie production multiplier +20%.", 252525252525.0, 14, 10);
        AddUpgrade("Mistletoe biscuits", "Cookie production multiplier +20%.", 252525252525.0, 15, 10);
        AddUpgrade("Candy cane biscuits", "Cookie production multiplier +20%.", 252525252525.0, 16, 10);
        AddUpgrade("Bell biscuits", "Cookie production multiplier +20%.", 252525252525.0, 17, 10);
        AddUpgrade("Present biscuits", "Cookie production multiplier +20%.", 252525252525.0, 18, 10);
        g_type = "";
        g_power = 0;
        g_order = 10000;
        g_type = "cookie";
        g_power = 25;
        AddUpgrade("Gingerbread men", "Cookie production multiplier +25%.", 9999999999999999.0, 18, 4);
        AddUpgrade("Gingerbread trees", "Cookie production multiplier +25%.", 9999999999999999.0, 18, 3);
        g_type = "";
        g_power = 0;
        g_order = 25000;
        AddUpgrade("A festive hat", "Unlocks... something.", 25.0, 19, 9, []() {
            const char *drops[] = {"Increased merriness", "Improved jolliness", "A lump of coal", "An itchy sweater", "Reindeer baking grounds", "Weighted sleighs", "Ho ho ho-flavored frosting", "Season savings", "Toy workshop", "Naughty list", "Santa's bottomless bag", "Santa's helpers", "Santa's legacy", "Santa's milk and cookies"};
            std::string drop = drops[randInt(0, 13)];
            Unlock(drop);
            Popup("In the festive hat, you find... " + drop + "!");
        });
        AddUpgrade("Increased merriness", "Cookie production multiplier +15%.", 2525.0, 17, 9);
        AddUpgrade("Improved jolliness", "Cookie production multiplier +15%.", 2525.0, 17, 9);
        AddUpgrade("A lump of coal", "Cookie production multiplier +1%.", 2525.0, 13, 9);
        AddUpgrade("An itchy sweater", "Cookie production multiplier +1%.", 2525.0, 14, 9);
        AddUpgrade("Reindeer baking grounds", "Reindeer appear twice as frequently.", 2525.0, 12, 9);
        AddUpgrade("Weighted sleighs", "Reindeer are twice as slow.", 2525.0, 12, 9);
        AddUpgrade("Ho ho ho-flavored frosting", "Reindeer give twice as much.", 2525.0, 12, 9);
        AddUpgrade("Season savings", "All buildings are 1% cheaper.", 2525.0, 16, 9, []() { for (auto& o : Objects) o.refresh(); });
        AddUpgrade("Toy workshop", "All upgrades are 5% cheaper.", 2525.0, 16, 9, []() { RebuildUpgrades(); });
        AddUpgrade("Naughty list", "Grandmas are twice as productive.", 2525.0, 15, 9);
        AddUpgrade("Santa's bottomless bag", "Random drops are 10% more common.", 2525.0, 19, 9);
        AddUpgrade("Santa's helpers", "Clicking is 10% more powerful.", 2525.0, 19, 9);
        AddUpgrade("Santa's legacy", "Cookie production multiplier +10% per Santa level.", 2525.0, 19, 9);
        AddUpgrade("Santa's milk and cookies", "Milk is 5% more powerful.", 2525.0, 19, 9);
        g_order = 40000;
        auto &u6 = AddUpgrade("Reindeer season", "Reindeer spawn much more frequently.", 7.0, 12, 9);
        u6.hide = 3;
        u6.debug = 1;
        g_order = 25000;
        AddUpgrade("Santa's dominion", "Cookie production multiplier +50%. Buildings 1% cheaper, upgrades 2% cheaper.", 2525252525252525.0, 19, 10);
        // =========================================================================
        // ALL ACHIEVEMENTS (EXACT ORDER & IDs FOR SAVE COMPATIBILITY)
        // =========================================================================
        g_order = 100;
        const char *moneyNames[] = {"Wake and bake", "Making some dough", "So baked right now", "Fledgling bakery", "Affluent bakery", "World-famous bakery", "Cosmic bakery", "Galactic bakery", "Universal bakery", "Timeless bakery", "Infinite bakery", "Immortal bakery", "You can stop now", "Cookies all the way down", "Overdose", "How?"};
        const double moneyVals[] = {1, 100, 1000, 10000, 100000, 1000000, 10000000, 100000000, 1000000000.0, 10000000000.0, 100000000000.0, 1000000000000.0, 10000000000000.0, 100000000000000.0, 1000000000000000.0, 10000000000000000.0};
        for (int i = 0; i < 16; i++)
        {
            AddAchievement(moneyNames[i], "Bake " + Beautify(moneyVals[i]) + " cookies.", (i == 15 ? 11 : std::min(10, i)), 5, 2);
        }
        g_order = 200;
        const char *cpsNames[] = {"Casual baking", "Hardcore baking", "Steady tasty stream", "Cookie monster", "Mass producer", "Cookie vortex", "Cookie pulsar", "Cookie quasar", "A world filled with cookies", "Let's never bake again"};
        const double cpsVals[] = {1, 10, 100, 1000, 10000, 1000000, 10000000, 100000000, 10000000000.0, 1000000000000.0};
        for (int i = 0; i < 10; i++)
        {
            AddAchievement(cpsNames[i], "Bake " + Beautify(cpsVals[i]) + " cookies per second.", i, 5, 2);
        }
        g_order = 30000;
        AddAchievement("Sacrifice", "Reset your game with 1 million cookies baked.", 11, 6, 2);
        AddAchievement("Oblivion", "Reset your game with 1 billion cookies baked.", 11, 6, 2);
        AddAchievement("From scratch", "Reset your game with 1 trillion cookies baked.", 11, 6, 2);
        g_order = 31000;
        AddAchievement("Neverclick", "Make 1 million cookies by only having clicked 15 times.", 12, 0, 2);
        g_order = 1000;
        AddAchievement("Clicktastic", "Make 1,000 cookies from clicking.", 11, 0);
        AddAchievement("Clickathlon", "Make 100,000 cookies from clicking.", 11, 1);
        AddAchievement("Clickolympics", "Make 10,000,000 cookies from clicking.", 11, 1);
        AddAchievement("Clickorama", "Make 1,000,000,000 cookies from clicking.", 11, 2);
        g_order = 1050;
        AddAchievement("Click", "Have 1 cursor.", 0, 0);
        AddAchievement("Double-click", "Have 2 cursors.", 0, 6);
        AddAchievement("Mouse wheel", "Have 50 cursors.", 1, 6);
        AddAchievement("Of Mice and Men", "Have 100 cursors.", 2, 6);
        AddAchievement("The Digital", "Have 200 cursors.", 3, 6);
        g_order = 1100;
        AddAchievement("Just wrong", "Sell a grandma.", 10, 9, 2);
        AddAchievement("Grandma's cookies", "Have 1 grandma.", 1, 0);
        AddAchievement("Sloppy kisses", "Have 50 grandmas.", 1, 1);
        AddAchievement("Retirement home", "Have 100 grandmas.", 1, 2);
        g_order = 1200;
        AddAchievement("My first farm", "Have 1 farm.", 2, 0);
        AddAchievement("Reap what you sow", "Have 50 farms.", 2, 1);
        AddAchievement("Farm ill", "Have 100 farms.", 2, 2);
        g_order = 1300;
        AddAchievement("Production chain", "Have 1 factory.", 4, 0);
        AddAchievement("Industrial revolution", "Have 50 factories.", 4, 1);
        AddAchievement("Global warming", "Have 100 factories.", 4, 2);
        g_order = 1400;
        AddAchievement("You know the drill", "Have 1 mine.", 3, 0);
        AddAchievement("Excavation site", "Have 50 mines.", 3, 1);
        AddAchievement("Hollow the planet", "Have 100 mines.", 3, 2);
        g_order = 1500;
        AddAchievement("Expedition", "Have 1 shipment.", 5, 0);
        AddAchievement("Galactic highway", "Have 50 shipments.", 5, 1);
        AddAchievement("Far far away", "Have 100 shipments.", 5, 2);
        g_order = 1600;
        AddAchievement("Transmutation", "Have 1 alchemy lab.", 6, 0);
        AddAchievement("Transmogrification", "Have 50 alchemy labs.", 6, 1);
        AddAchievement("Gold member", "Have 100 alchemy labs.", 6, 2);
        g_order = 1700;
        AddAchievement("A whole new world", "Have 1 portal.", 7, 0);
        AddAchievement("Now you're thinking", "Have 50 portals.", 7, 1);
        AddAchievement("Dimensional shift", "Have 100 portals.", 7, 2);
        g_order = 1800;
        AddAchievement("Time warp", "Have 1 time machine.", 8, 0);
        AddAchievement("Alternate timeline", "Have 50 time machines.", 8, 1);
        AddAchievement("Rewriting history", "Have 100 time machines.", 8, 2);
        g_order = 7000;
        AddAchievement("One with everything", "Have at least 1 of every building.", 4, 6, 2);
        AddAchievement("Mathematician", "Have at least 1 of the most expensive object, 2 of the next, 4 of the next...", 7, 6, 2);
        AddAchievement("Base 10", "Have at least 10 of the most expensive object, 20 of the next, 30 of the next...", 8, 6, 2);
        g_order = 10000;
        AddAchievement("Golden cookie", "Click a golden cookie.", 10, 1, 1);
        AddAchievement("Lucky cookie", "Click 7 golden cookies.", 10, 1, 1);
        AddAchievement("A stroke of luck", "Click 27 golden cookies.", 10, 1, 1);
        g_order = 30200;
        AddAchievement("Cheated cookies taste awful", "Hack in some cookies.", 10, 6, 3);
        g_order = 30001;
        AddAchievement("Uncanny clicker", "Click really, really fast.", 12, 0, 2);
        g_order = 5000;
        AddAchievement("Builder", "Own 100 buildings.", 4, 6, 1);
        AddAchievement("Architect", "Own 400 buildings.", 5, 6, 1);
        g_order = 6000;
        AddAchievement("Enhancer", "Purchase 20 upgrades.", 9, 0, 1);
        AddAchievement("Augmenter", "Purchase 50 upgrades.", 9, 1, 1);
        g_order = 11000;
        AddAchievement("Cookie-dunker", "Dunk the cookie.", 4, 7, 2);
        g_order = 10000;
        AddAchievement("Fortune", "Click 77 golden cookies.", 10, 1, 1);
        g_order = 31000;
        AddAchievement("True Neverclick", "Make 1 million cookies with no cookie clicks.", 12, 0, 3);
        g_order = 20000;
        AddAchievement("Elder nap", "Appease the grandmatriarchs at least once.", 8, 9, 2);
        AddAchievement("Elder slumber", "Appease the grandmatriarchs at least 5 times.", 8, 9, 2);
        g_order = 1150;
        AddAchievement("Elder", "Own at least 7 grandma types.", 10, 9, 2);
        g_order = 20000;
        AddAchievement("Elder calm", "Declare a covenant with the grandmatriarchs.", 8, 9, 2);
        g_order = 5000;
        AddAchievement("Engineer", "Own 800 buildings.", 6, 6, 1);
        g_order = 10000;
        AddAchievement("Leprechaun", "Click 777 golden cookies.", 10, 1, 1);
        AddAchievement("Black cat's paw", "Click 7777 golden cookies.", 10, 1, 3);
        g_order = 30000;
        AddAchievement("Nihilism", "Reset your game with 1 quadrillion cookies baked.", 11, 6, 2);
        g_order = 1900;
        AddAchievement("Antibatter", "Have 1 antimatter condenser.", 13, 0);
        AddAchievement("Quirky quarks", "Have 50 antimatter condensers.", 13, 1);
        AddAchievement("It does matter!", "Have 100 antimatter condensers.", 13, 2);
        g_order = 6000;
        AddAchievement("Upgrader", "Purchase 100 upgrades.", 9, 2, 1);
        g_order = 7000;
        AddAchievement("Centennial", "Have at least 100 of everything.", 9, 6, 2);
        g_order = 30500;
        AddAchievement("Hardcore", "Get to 1 billion cookies baked with no upgrades purchased.", 12, 6, 3);
        g_order = 30600;
        AddAchievement("Speed baking I", "Get to 1 million cookies baked in 35 minutes (no heavenly upgrades).", 12, 5, 3);
        AddAchievement("Speed baking II", "Get to 1 million cookies baked in 25 minutes (no heavenly upgrades).", 13, 5, 3);
        AddAchievement("Speed baking III", "Get to 1 million cookies baked in 15 minutes (no heavenly upgrades).", 14, 5, 3);
        g_order = 61000;
        AddAchievement("Getting even with the oven", "Defeat the Sentient Furnace in the factory dungeons.", 12, 7, 3, "dungeon");
        AddAchievement("Now this is pod-smashing", "Defeat the Ascended Baking Pod in the factory dungeons.", 12, 7, 3, "dungeon");
        AddAchievement("Chirped out", "Find and defeat Chirpy, the dysfunctioning alarm bot.", 13, 7, 3, "dungeon");
        AddAchievement("Follow the white rabbit", "Find and defeat the elusive sugar bunny.", 14, 7, 3, "dungeon");
        g_order = 1000;
        AddAchievement("Clickasmic", "Make 100,000,000,000 cookies from clicking.", 11, 13);
        g_order = 1100;
        AddAchievement("Friend of the ancients", "Have 150 grandmas.", 1, 13);
        AddAchievement("Ruler of the ancients", "Have 200 grandmas.", 1, 13);
        g_order = 32000;
        AddAchievement("Wholesome", "Unlock 100% of your heavenly chips power.", 15, 7, 2);
        g_order = 33000;
        AddAchievement("Just plain lucky", "You have 1 chance in 500,000 every second of earning this achievement.", 15, 6, 3);
        g_order = 21000;
        AddAchievement("Itchscratcher", "Burst 1 wrinkler.", 19, 8, 2);
        AddAchievement("Wrinklesquisher", "Burst 50 wrinklers.", 19, 8, 2);
        AddAchievement("Moistburster", "Burst 200 wrinklers.", 19, 8, 2);
        g_order = 22000;
        AddAchievement("Spooky cookies", "Unlock every Halloween-themed cookie.", 12, 8, 2);
        g_order = 22100;
        AddAchievement("Coming to town", "Reach Santa's 7th form.", 18, 9, 2);
        AddAchievement("All hail Santa", "Reach Santa's final form.", 19, 10, 2);
        AddAchievement("Let it snow", "Unlock every Christmas-themed cookie.", 19, 9, 2);
        AddAchievement("Oh deer", "Pop 1 reindeer.", 12, 9, 2);
        AddAchievement("Sleigh of hand", "Pop 50 reindeer.", 12, 9, 2);
        AddAchievement("Reindeer sleigher", "Pop 200 reindeer.", 12, 9, 2);
    }
} // namespace Game