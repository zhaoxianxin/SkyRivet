#pragma once
#include "cocos2d.h"
#include "Battle.h"
#include <memory>

class Game final : public cocos2d::Scene {
public:
    CREATE_FUNC(Game);
    bool init() override;
    void update(float delta) override;
private:
    struct Hotspot {
        cocos2d::Rect rect;
        std::function<void()> action;
        int dragId;
    };
    struct Vehicle {
        cocos2d::Node *body;
        cocos2d::Sprite *wheels[2], *tool, *shadow, *aura, *device, *lens;
    };
    sky::Career career;
    int stage=0, theme=0;
    bool sound=true, replay=false;
    sky::Build player, enemy;
    sky::Match match;
    sky::Reward prize;
    sky::RelayRun series;
    std::array<sky::Build,3> lineup, challengers;
    int seriesWinner=-1, swapping=-1;
    float smokeClock=0;
    void chips();
    int trialBay=1;
    bool driveOnly=false;
    void trial();
    void breakApart(int side);
    cocos2d::Sprite *liveRail[2], *tether[2], *rays[2], *electric[2], *arrows[2];
    int lastSpark=-1;
    int pulsesSeen[2]{};
    cocos2d::Label* reverseTag[2];
    void relay();
    void relayHeat(bool repeat);
    void relayPodium();
    void relayBanner();
    void showStatus(int side,const sky::Car& car);
    std::string opponentName, eventName;
    cocos2d::Sprite* gate[2];
    cocos2d::Label* status;
    int pressed=-1, pointer=-1;
    cocos2d::Vec2 down;
    cocos2d::Sprite* ghost=nullptr;
    cocos2d::Node* notice=nullptr;
    void tone(const char* file,float volume=.65f);
    void toast(const std::string& msg);
    void edit(sky::Slot slot);
    void preview(sky::Build b);
    void workshop(int id);
    void supply(bool reveal=false);
    void cup();
    void scout(sky::Match m);
    void race(bool repeat);
    void returnToEvent();
    void controlsOff();
    float pending=0, countdown=0;
    bool paused=false, fast=false, settled=false;
    cocos2d::Node *ui=nullptr, *arena=nullptr, *overlay=nullptr;
    std::vector<Hotspot> controls, underlying;
    std::unique_ptr<sky::Battle> duel;
    Vehicle cars[2]{};
    cocos2d::Label *counter, *clockText, *speedText, *health[2];
    cocos2d::LayerColor *bars[2];
    cocos2d::Label* effects[2]{};
    cocos2d::Sprite* charge[2]{};
    std::vector<cocos2d::Sprite*> tracers, shells;
    void hot(float x,float y,float w,float h,std::function<void()> action,int dragId=-2);
    void save();
    void clear();
    void background();
    void garage();
    void help();
    void map();
    void modal();
    void dismiss();
    void pauseMenu();
    void start();
    void refresh();
    void result();
    void impact(const sky::Hit& hit);
    Vehicle vehicle(cocos2d::Node* parent,sky::Build spec,int side,float x,float y,float scale);
};
