#include "Career.h"
#include <sstream>
#include <algorithm>

namespace sky {
int choices(Slot slot) {
    constexpr int counts[]={4,5,5,8,8};
    return counts[slot];
}
int partId(Slot slot,int i) {
    if(i<0 || i>=choices(slot)) return -1;
    if(slot==Gun && i>=laser)return i==laser?20:22;
    if(slot==ModuleSlot && i>=bumper)return i==bumper?21:23;
    if(slot==Hull && i==finHull)return 19;
    if((slot==Front || slot==Rear) && i>=climber)return 17+i-climber;
    if(slot==ModuleSlot && i>=magnet)return 15+i-magnet;
    if(slot==Gun && i==mortar)return mortarId;
    if(slot==ModuleSlot) return i==0?-1:10+i;
    return (slot==Hull?0:slot==Gun?6:3)+i;
}
int unlockAt(int id) {
    constexpr int stage[]={0,0,0,0,0,0,0,0,0,2,4,0,0,3,5,7,8,1,2,6,0,0,9,10};
    return id>=0 && id<partCount?stage[id]:0;
}
int watts(int id) {
    constexpr int costs[]={0,0,0,0,0,0,4,5,6,7,6,3,4,5,7,4,3,0,0,0,7,4,5,3};
    return id>=0 && id<partCount?costs[id]:0;
}
int Build::pick(Slot s) const {
    const int ids[]={hull,tires,front,weapon,gadget};
    return ids[s];
}
void Build::set(Slot s,int i) {
    int* ids[]={&hull,&tires,&front,&weapon,&gadget};
    *ids[s]=i;
}
int Build::load() const { return watts(gunId())+watts(partId(ModuleSlot,gadget)); }
int Build::capacity() const { return hull==0?11:hull==1?9:hull==finHull?12:13; }
int Build::health() const {
    const int armor[]={130,101,166,120}, bonus[]={4,0,10,7,3};
    return armor[hull]+bonus[tires]+bonus[front]+level*10+armorBonus;
}
int Build::damage() const {
    const int power[]={15,32,20,10,26,35,54,7};
    return power[weapon]+(hull==1?3:0)+level*(weapon==laser?4:weapon==1?3:(weapon==3 || weapon==drill)?1:2)+attackBonus;
}
float Build::speed() const {
    const float drive[]={8.f,10.f,6.f,6.8f,8.8f}, modifier[]={0.f,1.5f,-1.2f,.8f};
    return (drive[tires]+drive[front])*.5f+modifier[hull];
}
float Build::radius(int w) const {
    int i=w?front:tires;
    constexpr float radii[]={.5f,.42f,.61f,.54f,.57f};
    return radii[i];
}
float Build::width() const { return hull==0?1.50f:hull==1?1.34f:hull==finHull?1.72f:1.64f; }
float Build::reach() const { return width()+(weapon==0?.45f:weapon==1?.58f:weapon==4?.52f:weapon==drill?.59f:.34f); }

Build rival(int s) {
    const Build grid[stages]={
        {1,1,1,0,0,0,0},{0,0,2,0},{2,1,0,0,2,1},{1,0,2,2,1,1,2},
        {0,2,1,3,0,2},{2,2,4,2,0,1,0},{1,1,3,5,1,0},{0,0,0,5,2,3},
        {2,2,1,6,1,2},{0,2,2,7,2,3},{1,2,0,8,1,2},{2,2,0,9,2,3}
    };
    return grid[std::max(0,std::min(stages-1,s))];
}

bool Career::unlocked(int chip) const {
    return chip>=Empty && chip<ChipCount &&
           (chip<=Guard || (chip==Jam ? relayWins>=1 || opened>=3 : relayWins>=3 || cleared>=6));
}
bool Career::install(int chip) {
    if(!unlocked(chip))return false;
    rig().chip=chip;
    return true;
}
Build Career::rated(Build b) const {
    b.level=core;
    b.armorBonus=8*ranks[partId(Hull,b.hull)]+3*(ranks[partId(Rear,b.tires)]+ranks[partId(Front,b.front)]);
    b.attackBonus=ranks[b.gunId()]*((b.weapon==3 || b.weapon==drill)?1:b.weapon==laser?6:b.weapon==1?4:2);
    b.deviceRank=b.gadget?ranks[partId(ModuleSlot,b.gadget)]:0;
    return b;
}
bool Career::available(int id) const {
    return id>=0 && id<partCount && (cleared>=unlockAt(id) || ranks[id] || copies[id]);
}
bool Career::equip(Slot s,int i) {
    if(i<0 || i>=choices(s) || (!(s==ModuleSlot && i==0) && !available(partId(s,i)))) return false;
    Build b=rig();
    b.set(s,i);
    if(b.load()>b.capacity()) return false;
    rig()=b;
    return true;
}
bool Career::upgrade() {
    if(core>=10 || coins<price()) return false;
    coins-=price();
    ++core;
    return true;
}
bool Career::fuse(int id) {
    if(!available(id) || ranks[id]>=maxRank || copies[id]<ranks[id]+1 || coins<30*(ranks[id]+1)) return false;
    int cost=++ranks[id];
    coins-=30*cost;
    copies[id]-=cost;
    return true;
}
bool Career::recycle(int id) {
    if(!available(id) || !copies[id])return false;
    // Keep the last blueprint when it is the only way to use a part.
    if(cleared<unlockAt(id) && !ranks[id] && copies[id]==1)return false;
    --copies[id];
    ++scrap;
    return true;
}
bool Career::forge(int id) {
    if(id<0 || id>=partCount || scrap<2 || ranks[id]==maxRank)return false;
    ++copies[id];
    scrap-=2;
    return true;
}
static unsigned mix(unsigned seed) {
    seed^=seed>>16; seed*=0x7feb352du;
    seed^=seed>>15; seed*=0x846ca68bu;
    return seed^(seed>>16);
}
std::array<int,3> Career::open() {
    if(!crates) return {{-1,-1,-1}};
    --crates;
    unsigned seed=mix(++opened+109*cleared+41*division);
    // Always include something usable by the active car.
    std::array<int,3> items{{rig().gunId(),int(seed%6),int(6+(seed/11)%(partCount-6))}};
    for(int id:items)++copies[id];
    return items;
}
bool Career::eligible(Match m) const {
    if(m.index<0)return false;
    if(m.mode==Relay)return m.index==relaySeed;
    if(m.mode==Tour)return m.index<stages && m.index<=cleared;
    if(m.mode==Sprint)return m.index==sprintSeed;
    if(m.mode!=Cup || division>=divisions || m.index>3 || (badges&(1<<m.index)))return false;
    return m.index<3 || (badges && (badges & (badges-1)));
}
Build Career::opponent(Match m) const {
    if(m.mode==Tour)return rival(m.index);
    unsigned seed=mix(m.mode==Sprint?unsigned(m.index):unsigned(900+division*10+m.index));
    auto roll=[&](int n){ seed=mix(seed+1);return int(seed%n); };
    int level=m.mode==Cup?2*division+(m.index==3?2:0):std::min(10,rating/120);
    Build b{roll(3),roll(3),roll(5),level,roll(3),roll(4),roll(3)};
    if(m.mode==Sprint && rating>=120) {
        b.weapon=roll(choices(Gun));
        if(roll(4)==0)b.hull=finHull;
        b.front=roll(choices(Front));
        b.tires=roll(choices(Rear));
        b.gadget=roll(choices(ModuleSlot));
    }
    if(m.mode==Cup && m.index==3) {
        constexpr Build champions[]={
            {0,2,1,2,0,1,1},{0,0,2,4,2,2,1},{2,1,4,6,0,3,0},
            {2,2,0,8,1,2,1},{2,2,3,10,2,2,1}
        };
        b=champions[division];
        b.armorBonus=12;
    }
    if(b.load()>b.capacity())b.gadget=0;
    return b;
}
Build Career::relayOpponent(int leg) const {
    // A stable opponent lineup until the series is settled, including after a restart.
    unsigned seed=mix(7919u*relaySeed+unsigned(leg));
    auto pick=[&](int n){seed=mix(seed+17); return int(seed%n);};
    Build b{pick(choices(Hull)),pick(choices(Rear)),pick(choices(Gun)),std::min(10,relayWins+leg/2),
            pick(choices(Front)),pick(choices(ModuleSlot)),pick(3)};
    if(!relayWins && relaySeed==1) {
        constexpr Build debut[]={{1,1,1,0,0,0,0},{0,0,2,0,0,1},{2,2,4,1,0,0,0}};
        b=debut[leg];
    }
    if(b.load()>b.capacity())b.gadget=0;
    if(leg==2 || relayWins>1)b.chip=1+pick(ChipCount-1);
    return b;
}

int RelayRun::advance(int winner,int playerHP,int enemyHP,int dealt) {
    if(home>=3 || away>=3 || winner<0 || winner>2)return -1;
    damage+=dealt;
    carry={{winner==0?playerHP:0,winner==1?enemyHP:0}};
    if(winner!=0)++home;
    if(winner!=1)++away;
    if(home==3 || away==3)return home==away?2:home<away?0:1;
    ++round;
    return -1;
}
bool Career::reroll() {
    if(coins<10)return false;
    ++sprintSeed; coins-=10; return true;
}
Reward Career::finish(Match m,int winner) {
    Reward r;
    if(!eligible(m) || winner<0 || winner>2)return r;
    bool won=winner==0;
    r.coins=won?55:25;
    if(won)++wins;
    if(m.mode==Tour && won && m.index==cleared) {
        r.first=true;
        r.coins=90+15*cleared++;
        r.crates=1;
    } else if(m.mode==Relay) {
        ++relaySeed;
        r.coins=won?160:40;
        if(won) {
            ++relayWins;
            r.crates=relayWins%3==0?2:1;
        }
    } else if(m.mode==Sprint) {
        ++sprintSeed;
        streak=won?streak+1:0;
        r.rating=won?20+5*std::min(4,streak-1):winner==2?0:-std::min(10,rating);
        rating+=r.rating;
        if(won && ++meter==2) { meter=0; ++r.crates; }
    } else if(m.mode==Cup && won) {
        r.first=true;
        badges|=1<<m.index;
        r.coins=85+division*15;
        if(m.index==3) {
            r.promoted=true;
            r.coins+=120;
            r.crates=2;
            ++division;
            badges=0;
        }
    }
    coins+=r.coins;
    crates+=r.crates;
    return r;
}

std::string Career::encode() const {
    std::ostringstream out;
    out<<"SR5";
    for(int n:{active,core,cleared,coins,wins,rating,streak,sprintSeed,division,badges,crates,meter,opened,scrap})
        out<<' '<<n;
    for(const auto& b:saves)out<<' '<<b.hull<<' '<<b.tires<<' '<<b.front<<' '<<b.weapon<<' '<<b.gadget<<' '<<b.mount;
    for(int i=0;i<partCount;i++)out<<' '<<copies[i];
    for(int i=0;i<partCount;i++)out<<' '<<ranks[i];
    out<<' '<<relayWins<<' '<<relaySeed;
    for(const auto& b:saves)out<<' '<<b.chip;
    return out.str();
}
bool Career::restore(const std::string& data) {
    std::istringstream in(data);
    std::string version;
    if(!(in>>version) || (version!="SR2" && version!="SR3" && version!="SR4" && version!="SR5"))return false;
    Career c;
    auto take=[&](int& n,int hi=100000000){return bool(in>>n) && n>=0 && n<=hi;};
    if(!take(c.active,2)||!take(c.core,10)||!take(c.cleared,stages)||!take(c.coins)||!take(c.wins)||
       !take(c.rating)||!take(c.streak)||!take(c.sprintSeed)||!take(c.division,divisions)||!take(c.badges,7)||
       !take(c.crates)||!take(c.meter,1)||!take(c.opened)||!take(c.scrap))return false;
    bool extended=version=="SR5", current=extended || version=="SR4";
    for(auto& b:c.saves)
        if(!take(b.hull,current?3:2)||!take(b.tires,current?4:2)||!take(b.front,current?4:2)||
           !take(b.weapon,extended?drill:version=="SR2"?4:mortar)||!take(b.gadget,extended?hopper:current?5:3)||
           !take(b.mount,2)||b.load()>b.capacity())return false;
    int count=extended?partCount:current?20:mortarId;
    for(int i=0;i<count;i++)if(!take(c.copies[i]))return false;
    for(int i=0;i<count;i++)if(!take(c.ranks[i],maxRank))return false;
    if(version!="SR2") {
        if(!take(c.relayWins)||!take(c.relaySeed)||c.relaySeed<=c.relayWins)return false;
        for(auto& b:c.saves)if(!take(b.chip,ChipCount-1)||!c.unlocked(b.chip))return false;
        if(!current && !(in>>std::ws).eof() && (!take(c.copies[mortarId]) || !take(c.ranks[mortarId],maxRank)))return false;
    }
    for(auto& b:c.saves)
        for(Slot slot:{Hull,Rear,Front,Gun,ModuleSlot}) {
            int id=partId(slot,b.pick(slot));
            if(id>=0 && !c.available(id))return false;
        }
    if(!(in>>std::ws).eof())return false;
    *this=c;
    return true;
}
}
