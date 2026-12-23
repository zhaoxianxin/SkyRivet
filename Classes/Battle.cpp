#include "Battle.h"
#include <algorithm>
#include <cmath>

namespace sky {
Battle::Battle(Build player, Build opponent) {
    b2BodyDef wall;
    auto floor=world.CreateBody(&wall);
    auto box=[&](float x,float y,float w,float h) {
        b2PolygonShape shape;
        shape.SetAsBox(w,h,{x,y},0);
        floor->CreateFixture(&shape,0)->SetFriction(1.1f);
    };
    box(10,-1,12,1);
    for(int i=0;i<2;i++) {
        wall.type=b2_kinematicBody;
        wall.position.Set(i?20.55f:-.55f,5);
        gates[i]=world.CreateBody(&wall);
        b2PolygonShape side;
        side.SetAsBox(1,6);
        gates[i]->CreateFixture(&side,0);
    }
    box(10,9,12,1);
    spawn(0,player,1,3.4f,0);
    spawn(1,opponent,-1,16.6f,0);
}

void Battle::spawn(int side,Build b,int face,float x,float y) {
    Car& c=cars[side];
    c.spec=b;
    c.hp=b.health();
    c.face=face;
    if(b.gadget==1)c.shield=22+6*b.deviceRank;
    b2BodyDef def;
    def.type=b2_dynamicBody;
    def.position.Set(x,std::max(y,std::max(b.radius(0),b.radius(1))+.65f));
    def.angularDamping=2.8f;
    def.linearDamping=.14f;
    c.body=world.CreateBody(&def);
    b2FixtureDef f;
    f.filter.groupIndex=-1-side;
    f.density=b.hull==2?2.f:b.hull==1?1.15f:1.5f;
    f.friction=.35f;
    b2PolygonShape shell;
    if(b.hull==1) {
        // The tapered nose slides under taller bodies instead of hitting a box.
        float d=c.face*b.width();
        b2Vec2 wedge[]={{-d,-.48f},{d,-.38f},{d,.02f},{-.38f*d,.48f},{-d,.48f}};
        shell.Set(wedge,5);
    } else shell.SetAsBox(b.width(),.48f);
    f.shape=&shell;
    c.body->CreateFixture(&f);
    shell.SetAsBox(.55f,.35f,{-.25f*c.face,.83f},0);
    f.density=.45f;
    c.body->CreateFixture(&f);
    b2CircleShape edge;
    edge.m_radius=b.weapon==0?.56f:b.weapon==1?.43f:b.weapon==4?.37f:.35f;
    edge.m_p.Set(c.face*b.reach(),b.height());
    f.density=.34f;
    f.shape=&edge;
    c.blade=c.body->CreateFixture(&f);
    for (int i=0;i<2;++i) {
        int tire=i?b.front:b.tires;
        def.position=c.body->GetWorldPoint({c.face*(i?1.f:-1.f)*(b.width()-.48f),-.53f});
        def.angularDamping=.04f;
        auto wheel=c.wheels[i]=world.CreateBody(&def);
        edge.m_radius=b.radius(i);
        edge.m_p.SetZero();
        f.friction=tire==1?1.0f:1.8f;
        f.density=1.05f;
        wheel->CreateFixture(&f);
        b2WheelJointDef axle;
        axle.Initialize(c.body,wheel,def.position,{0,1});
        axle.frequencyHz=6;
        axle.dampingRatio=.8f;
        axle.enableMotor=true;
        axle.maxMotorTorque=tire==2?36.f:24.f;
        axle.motorSpeed=-c.face*b.speed()/b.radius(i);
        world.CreateJoint(&axle);
    }
    c.reload=b.weapon==2?.45f:b.weapon==3?.30f:0;
}

void Battle::strike(int side,b2Vec2 p) {
    auto& a=cars[side];
    auto& b=cars[1-side];
    int amount=a.spec.damage();
    const float impact[]={2.4f,8.f,4.8f,1.25f,3.4f};
    float kick=impact[a.spec.weapon];
    if (time>=12) { amount*=2; kick*=1.25f; }
    int blocked=std::min(b.shield,amount);
    b.shield-=blocked;
    amount-=blocked;
    a.damage+=std::min(amount,b.hp);
    ++a.hits;
    b.hp=std::max(0,b.hp-amount);
    hits.push_back({1-side,amount,p});
    b.body->ApplyLinearImpulseToCenter(b.body->GetMass()*b2Vec2(a.face*kick,a.spec.weapon==4?6.3f:kick*.48f),true);
    b.body->ApplyAngularImpulse(-a.face*kick*.7f,true);
    if(a.spec.weapon==4)b.body->ApplyAngularImpulse(11.f*a.face,true);
    if (a.spec.weapon!=2 && a.spec.weapon!=3)
        a.body->ApplyLinearImpulseToCenter(a.body->GetMass()*b2Vec2(-a.face*kick*.53f,.65f),true);
}

// A side view cannot show a U-turn in depth. Rebuild mirrored fixtures only
// after both cars have passed. Preserve damage, cooldowns, boosts and momentum.
void Battle::turn(int side) {
    auto& c=cars[side];
    auto p=c.body->GetPosition();
    auto velocity=c.body->GetLinearVelocity();
    int hp=c.hp, shield=c.shield;
    float timer=c.reload;
    for(auto w:c.wheels)world.DestroyBody(w);
    world.DestroyBody(c.body);
    spawn(side,c.spec,-c.face,p.x,p.y);
    c.hp=hp;
    c.shield=shield;
    c.reload=timer;
    c.recovery=0;
    c.body->SetLinearVelocity(velocity);
    for(auto w:c.wheels)w->SetLinearVelocity(velocity);
}

void Battle::ability(int side) {
    auto& c=cars[side];
    c.flash=std::max(0.f,c.flash-dt);
    if(c.spec.gadget==2 && ticks==45+c.pulses*360) {
        c.body->ApplyLinearImpulseToCenter({c.face*(30.f+c.spec.deviceRank*5.f),2},true);
        ++c.pulses;
        c.flash=.27f;
    }
    if(c.spec.gadget==3 && ticks==360*(c.pulses+1)) {
        ++c.pulses;
        int before=c.hp;
        c.hp=std::min(c.spec.health(),c.hp+12+3*c.spec.deviceRank);
        if(before!=c.hp) {
            hits.push_back({side,before-c.hp,c.body->GetPosition()});
            c.flash=.36f;
        }
    }
}
void Battle::step() {
    hits.clear();
    fired=0;
    if (winner!=-1) return;
    time=++ticks*dt;
    // In overtime the two rail stops advance on the same fixed clock as the cars.
    if(ticks==1441 || ticks==2221) {
        float v=ticks==1441?.78f:0;
        gates[0]->SetLinearVelocity({v,0});
        gates[1]->SetLinearVelocity({-v,0});
    }
    world.Step(dt,8,4);
    inset=gates[0]->GetPosition().x+1;
    auto delta=cars[0].body->GetPosition()-cars[1].body->GetPosition();
    if(cars[0].face*delta.x>5.2f) {
        turn(0);
        turn(1);
    }
    // Break a sustained vertical stack without granting a free attack.
    if(std::abs(delta.x)<1.4f && std::abs(delta.y)>1.2f)++stackedTicks;
    else stackedTicks=0;
    if(stackedTicks>=144) {
        Car& upper=cars[delta.y>0?0:1];
        upper.body->ApplyLinearImpulseToCenter(upper.body->GetMass()*b2Vec2(upper.face*6.f,4.f),true);
        stackedTicks=0;
    }
    for(int i=0;i<2;i++)ability(i);
    for (int i=0;i<2;i++) {
        Car& a=cars[i];
        auto body=a.body;
        a.reload-=dt;
        if (std::cos(body->GetAngle())<.35f) {
            a.recovery+=dt;
            if (a.recovery>.85f) {
                body->SetTransform({body->GetPosition().x,2.1f},0);
                body->SetAngularVelocity(0);
                for (int w=0;w<2;w++)
                    a.wheels[w]->SetTransform(body->GetWorldPoint({a.face*(w?1.f:-1.f)*(a.spec.width()-.48f),-.53f}),0);
                a.recovery=0;
            }
            continue;
        }
        a.recovery=0;
        if (a.reload>0) continue;
        if (a.spec.weapon==2 || a.spec.weapon==3) {
            auto dir=body->GetWorldVector({float(a.face),0});
            shots.push_back({i,body->GetWorldPoint({a.face*a.spec.reach(),a.spec.height()}),18.f*dir});
            ++fired;
            body->ApplyLinearImpulseToCenter({-6.f*a.face,0},true);
            a.reload=a.spec.weapon==3?.41f:1.04f;
        } else {
            for (auto e=body->GetContactList();e;e=e->next) {
                auto contact=e->contact;
                if (!contact->IsTouching() || e->other->GetType()!=b2_dynamicBody) continue;
                if (contact->GetFixtureA()!=a.blade && contact->GetFixtureB()!=a.blade) continue;
                b2WorldManifold m;
                contact->GetWorldManifold(&m);
                strike(i,m.points[0]);
                a.reload=a.spec.weapon==0?.54f:a.spec.weapon==4?1.28f:1.12f;
                break;
            }
        }
    }
    for (auto it=shots.begin();it!=shots.end();) {
        auto& enemy=cars[1-it->side];
        it->point+=dt*it->velocity;
        auto p=it->point;
        bool hit=false;
        for (auto f=enemy.body->GetFixtureList();f;f=f->GetNext()) hit|=f->TestPoint(p);
        for (auto w:enemy.wheels) hit|=w->GetFixtureList()->TestPoint(p);
        if (hit) strike(it->side,p);
        if (hit || p.x<inset || p.x>20-inset || p.y<0 || p.y>8) it=shots.erase(it);
        else ++it;
    }
    int left=cars[0].hp,right=cars[1].hp;
    if (!left || !right || ticks>=2400)
        winner=left==right?2:(left>right?0:1);
}
}
