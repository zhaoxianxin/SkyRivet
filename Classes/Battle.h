#pragma once
#include <Box2D/Box2D.h>
#include "Career.h"
#include <vector>

namespace sky {
constexpr float dt = 1.f / 120;
struct Car {
    Build spec;
    int hp, face;
    b2Body* body;
    b2Body* wheels[2];
    b2Fixture* blade;
    float reload=0, recovery=0;
    int shield=0, pulses=0;
    float flash=0;
    int hits=0, damage=0;
};
struct Shot { int side; b2Vec2 point, velocity; };
struct Hit { int side, damage; b2Vec2 point; };
class Battle {
public:
    Battle(Build player, Build opponent);
    void step();
    std::array<Car,2> cars{};
    std::vector<Shot> shots;
    std::vector<Hit> hits;
    float time=0;
    float inset=.45f;
    int fired=0;
    int winner=-1; // 0 player, 1 opponent, 2 draw
private:
    b2World world{b2Vec2(0,-18)};
    int ticks=0;
    b2Body* gates[2]{};
    void ability(int side);
    int stackedTicks=0;
    void spawn(int side, Build build,int face,float x,float y);
    void turn(int side);
    void strike(int side,b2Vec2 point);
};
}
