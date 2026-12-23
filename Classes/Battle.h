#pragma once
#include <Box2D/Box2D.h>
#include "Career.h"
#include <vector>

namespace sky {
constexpr float dt = 1.f / 120;
constexpr int wallDelay=20, wallTick=120*wallDelay;
struct Car {
    Build spec;
    int hp, face;
    b2Body* body;
    b2Body* wheels[2];
    b2Fixture* blade;
    b2WheelJoint* motors[2];
    bool reverse=false;
    int springReady=0;
    float rayLife=0;
    b2Vec2 rayFrom{0,0}, rayTo{0,0};
    float reload=0, recovery=0;
    int shield=0, pulses=0;
    float flash=0;
    int hits=0, damage=0;
    int chipUses=0, jammed=0, readyAt=0;
};
struct Shot { int side; b2Vec2 point, velocity; bool arc=false; };
struct Hit { int side, damage; b2Vec2 point; int chip=Empty; };
class Battle {
public:
    Battle(Build player, Build opponent, std::array<int,2> carry={{0,0}},bool driveOnly=false,int priority=0);
    void step();
    std::array<Car,2> cars{};
    std::vector<Shot> shots;
    std::vector<Hit> hits;
    std::vector<b2Vec2> blasts;
    float time=0;
    float inset=.45f;
    int fired=0, crushed=-1;
    bool closing() const { return ticks>=wallTick; }
    int winner=-1; // The first lethal hit or live rail contact decides the duel.
private:
    b2World world{b2Vec2(0,-18)};
    int ticks=0;
    b2Body* gates[2]{};
    b2Body* floorBody=nullptr;
    void ability(int side);
    void springContact(int side);
    void fireLaser(int side);
    int stackedTicks=0;
    void spawn(int side, Build build,int face,float x,float y);
    bool driveOnly;
    int priority;
    float clearance(int side) const;
    bool against(int side,int wall) const;
    void steer(int side);
    void crush(int side);
    void strike(int side,b2Vec2 point);
};
}
