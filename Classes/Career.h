#pragma once
#include <array>
#include <string>

namespace sky {
constexpr int stages=12, divisions=5, partCount=24, maxRank=5;
constexpr int mortar=5, mortarId=14; // Keep 11..13 assigned to devices in SR2 saves.
constexpr int magnet=4, gyro=5, climber=3, spring=4, finHull=3;
constexpr int laser=6, drill=7, bumper=6, hopper=7;
enum Slot { Hull, Rear, Front, Gun, ModuleSlot };
enum Mode { Tour, Sprint, Cup, Relay, Trial };
enum Chip { Empty, Surge, Guard, Jam, Rush, ChipCount };
int partId(Slot slot,int index);
int choices(Slot slot);
int unlockAt(int id);
int watts(int id);

struct Build {
    int hull=0, tires=0, weapon=0, level=0;
    int front=tires, gadget=0, mount=1; // low, center, high
    int armorBonus=0, attackBonus=0, deviceRank=0;
    int chip=Empty;
    int health() const;
    int damage() const;
    float speed() const;
    float radius(int wheel) const;
    float width() const;
    float reach() const;
    float height() const { return (mount-1)*.25f; }
    int capacity() const;
    int load() const;
    int gunId() const { return partId(Gun,weapon); }
    int pick(Slot slot) const;
    void set(Slot slot,int value);
};
Build rival(int stage);
struct Match { Mode mode=Tour; int index=0; };
struct Reward {
    int coins=0, rating=0, crates=0;
    bool first=false, promoted=false;
};
struct Career {
    std::array<Build,3> saves{{Build{},Build{1,1,1,0,0,1},Build{2,2,2,0,2,2}}};
    int active=0, core=0, cleared=0, coins=0, wins=0;
    int rating=0, streak=0, sprintSeed=1, division=0, badges=0;
    int crates=1, meter=0, opened=0, scrap=0;
    std::array<int,partCount> copies{}, ranks{};
    Build& rig() { return saves[active]; }
    int relayWins=0, relaySeed=1;
    bool unlocked(int chip) const;
    bool install(int chip);
    Build rated(Build b) const;
    Build equipped(int bay) const { return rated(saves[bay]); }
    Build equipped() const { return equipped(active); }
    Build relayOpponent(int leg) const;
    bool available(int id) const;
    bool equip(Slot slot,int item);
    int price() const { return 60+30*core; }
    bool upgrade();
    bool fuse(int id);
    bool recycle(int id);
    bool forge(int id);
    std::array<int,3> open();
    bool eligible(Match m) const;
    Build opponent(Match m) const;
    Reward finish(Match m,int winner);
    bool reroll();
    std::string encode() const;
    bool restore(const std::string& data);
};

// Position in a three-car relay. Only hull HP carries over between heats.
// Values of 0 in carry mean a fresh car. A tied heat retires both cars.
struct RelayRun {
    std::array<int,3> order{{0,1,2}};
    int home=0, away=0, round=1, damage=0;
    std::array<int,2> carry{{0,0}};
    void reset() { home=away=damage=0; round=1; carry={{0,0}}; }
    int advance(int winner, int playerHP, int enemyHP, int dealt);
};
}
