#include "Career.h"
#include <sstream>
#include <algorithm>

namespace sky {
int choices(Slot slot) {
    constexpr int counts[]={3,3,3,5,4};
    return counts[slot];
}
int partId(Slot slot,int i) {
    if(i<0 || i>=choices(slot)) return -1;
    if(slot==ModuleSlot) return i==0?-1:10+i;
    return (slot==Hull?0:slot==Gun?6:3)+i;
}
int unlockAt(int id) { return id==9?2:id==10?4:id==13?3:0; }
int watts(int id) {
    constexpr int costs[]={0,0,0,0,0,0,4,5,6,7,6,3,4,5};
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
int Build::load() const { return watts(6+weapon)+watts(partId(ModuleSlot,gadget)); }
int Build::capacity() const { return hull==0?11:hull==1?9:13; }
int Build::health() const {
    const int armor[]={130,101,166}, bonus[]={4,0,10};
    return armor[hull]+bonus[tires]+bonus[front]+level*10+armorBonus;
}
int Build::damage() const {
    const int power[]={15,32,20,10,26};
    return power[weapon]+(hull==1?3:0)+level*(weapon==1?3:weapon==3?1:2)+attackBonus;
}
float Build::speed() const {
    const float drive[]={8.f,10.f,6.f}, modifier[]={0.f,1.5f,-1.2f};
    return (drive[tires]+drive[front])*.5f+modifier[hull];
}
float Build::radius(int w) const {
    int i=w?front:tires;
    return i==0?.50f:i==1?.42f:.61f;
}
float Build::width() const { return hull==0?1.50f:hull==1?1.34f:1.64f; }
float Build::reach() const { return width()+(weapon==0?.45f:weapon==1?.58f:weapon==4?.52f:.34f); }

Build rival(int s) {
    const Build grid[stages]={
        {1,1,1,0,0,0,0},{0,0,2,0},{2,1,0,0,2,1},{1,0,2,2,1,1,2},
        {0,2,1,3,0,2},{2,2,4,2,0,1,0},{1,1,3,5,1,0},{0,0,0,5,2,3},
        {2,2,1,6,1,2},{0,2,2,7,2,3},{1,2,0,8,1,2},{2,2,0,9,2,3}
    };
    return grid[std::max(0,std::min(stages-1,s))];
}

Build Career::equipped() const {
    Build b=saves[active];
    b.level=core;
    b.armorBonus=8*ranks[b.hull]+3*(ranks[3+b.tires]+ranks[3+b.front]);
    b.attackBonus=ranks[6+b.weapon]*(b.weapon==3?1:b.weapon==1?4:2);
    b.deviceRank=b.gadget?ranks[10+b.gadget]:0;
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
    std::array<int,3> items{{6+rig().weapon,int(seed%6),int(6+(seed/11)%8)}};
    for(int id:items)++copies[id];
    return items;
}
bool Career::eligible(Match m) const {
    if(m.index<0)return false;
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
    out<<"SR2";
    for(int n:{active,core,cleared,coins,wins,rating,streak,sprintSeed,division,badges,crates,meter,opened,scrap})
        out<<' '<<n;
    for(const auto& b:saves)out<<' '<<b.hull<<' '<<b.tires<<' '<<b.front<<' '<<b.weapon<<' '<<b.gadget<<' '<<b.mount;
    for(int v:copies)out<<' '<<v;
    for(int v:ranks)out<<' '<<v;
    return out.str();
}
bool Career::restore(const std::string& data) {
    std::istringstream in(data);
    std::string version;
    if(!(in>>version) || version!="SR2")return false;
    Career c;
    auto take=[&](int& n,int hi=100000000){return bool(in>>n) && n>=0 && n<=hi;};
    if(!take(c.active,2)||!take(c.core,10)||!take(c.cleared,stages)||!take(c.coins)||!take(c.wins)||
       !take(c.rating)||!take(c.streak)||!take(c.sprintSeed)||!take(c.division,divisions)||!take(c.badges,7)||
       !take(c.crates)||!take(c.meter,1)||!take(c.opened)||!take(c.scrap))return false;
    for(auto& b:c.saves)
        if(!take(b.hull,2)||!take(b.tires,2)||!take(b.front,2)||!take(b.weapon,4)||!take(b.gadget,3)||
           !take(b.mount,2)||b.load()>b.capacity())return false;
    for(auto& n:c.copies)if(!take(n))return false;
    for(auto& n:c.ranks)if(!take(n,maxRank))return false;
    for(auto& b:c.saves)if(!c.available(6+b.weapon) || (b.gadget && !c.available(10+b.gadget)))return false;
    if(!(in>>std::ws).eof())return false;
    *this=c;
    return true;
}
}
