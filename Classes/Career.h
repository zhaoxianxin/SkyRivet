#pragma once
#include <array>
#include <string>

namespace sky {
constexpr int stages=12, divisions=5, partCount=14, maxRank=5;
enum Slot { Hull, Rear, Front, Gun, ModuleSlot };
enum Mode { Tour, Sprint, Cup };
int partId(Slot slot,int index);
int choices(Slot slot);
int unlockAt(int id);
int watts(int id);

struct Build {
    int hull=0, tires=0, weapon=0, level=0;
    int front=tires, gadget=0, mount=1; // low, center, high
    int armorBonus=0, attackBonus=0, deviceRank=0;
    int health() const;
    int damage() const;
    float speed() const;
    float radius(int wheel) const;
    float width() const;
    float reach() const;
    float height() const { return (mount-1)*.25f; }
    int capacity() const;
    int load() const;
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
    Build equipped() const;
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
}
