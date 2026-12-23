#include "Battle.h"
#include <algorithm>
#include <cmath>

namespace sky {
Battle::Battle(Build player, Build opponent, std::array<int,2> carry,bool driveOnly,int priority)
    : driveOnly(driveOnly),priority(priority&1) {
    b2BodyDef wall;
    auto floor=floorBody=world.CreateBody(&wall);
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
    for(int i=0;i<2;i++)if(carry[i]>0)cars[i].hp=std::min(carry[i],cars[i].hp);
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
    f.density=b.hull==2?2.f:b.hull==1?1.15f:b.hull==finHull?1.32f:1.5f;
    f.friction=.35f;
    b2PolygonShape shell;
    if(b.hull==1) {
        // The tapered nose slides under taller bodies instead of hitting a box.
        float d=c.face*b.width();
        b2Vec2 wedge[]={{-d,-.48f},{d,-.38f},{d,.02f},{-.38f*d,.48f},{-d,.48f}};
        shell.Set(wedge,5);
    } else if(b.hull==finHull) {
        float d=c.face*b.width();
        b2Vec2 keel[]={{-d,.42f},{-.78f*d,-.4f},{.88f*d,-.4f},{d,-.12f},{.55f*d,.32f},{-.6f*d,.42f}};
        shell.Set(keel,6);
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
        f.friction=tire==1?1.0f:tire==climber?3.4f:1.8f;
        f.restitution=tire==spring?.42f:.0f;
        f.density=1.05f;
        wheel->CreateFixture(&f);
        b2WheelJointDef axle;
        axle.Initialize(c.body,wheel,def.position,{0,1});
        axle.frequencyHz=tire==spring?4.2f:6.f;
        axle.dampingRatio=tire==spring?.43f:.8f;
        axle.enableMotor=true;
        axle.maxMotorTorque=tire==2?36.f:tire==climber?49.f:24.f;
        axle.motorSpeed=-c.face*b.speed()/b.radius(i);
        c.motors[i]=static_cast<b2WheelJoint*>(world.CreateJoint(&axle));
    }
    c.reload=b.weapon==2?.45f:b.weapon==3?.30f:b.weapon==mortar?.55f:b.weapon==laser?.50f:0;
}

void Battle::strike(int side,b2Vec2 p) {
    auto& a=cars[side];
    auto& b=cars[1-side];
    int amount=a.spec.damage();
    const float impact[]={2.4f,8.f,4.8f,1.25f,3.4f,5.6f,3.3f,.72f};
    float kick=impact[a.spec.weapon];
    if(winner>=0 || driveOnly)return;
    int proc=Empty;
    if(a.spec.chip==Surge && (a.hits+1)%3==0) {
        amount+=amount/2;
        proc=Surge;
    } else if(a.spec.chip==Jam && ticks>=a.readyAt) {
        // Interruption prevents starting a new attack. Flying shots are unaffected.
        b.jammed=72;
        a.readyAt=ticks+384;
        proc=Jam;
    }
    if(proc!=Empty)++a.chipUses;
    int blocked=std::min(b.shield,amount);
    b.shield-=blocked;
    amount-=blocked;
    a.damage+=std::min(amount,b.hp);
    ++a.hits;
    b.hp=std::max(0,b.hp-amount);
    if(!b.hp)winner=side;
    hits.push_back({1-side,amount,p,proc});
    b.body->ApplyLinearImpulseToCenter(b.body->GetMass()*b2Vec2(a.face*kick,a.spec.weapon==4?6.3f:kick*.48f),true);
    b.body->ApplyAngularImpulse(-a.face*kick*.7f,true);
    if(a.spec.weapon==4)b.body->ApplyAngularImpulse(11.f*a.face,true);
    if (a.spec.weapon!=2 && a.spec.weapon!=3 && a.spec.weapon!=mortar && a.spec.weapon!=laser)
        a.body->ApplyLinearImpulseToCenter(a.body->GetMass()*b2Vec2(-a.face*kick*.53f,.65f),true);
}

// Broad-phase proxy AABBs include a swept margin. Recompute at the actual
// transform so a chassis, weapon or tire grazing the rail counts equally.
float Battle::clearance(int side) const {
    const Car& c=cars[side];
    float gap=20;
    for(auto body:{c.body,c.wheels[0],c.wheels[1]}) {
        for(auto f=body->GetFixtureList();f;f=f->GetNext()) {
            b2AABB box;
            f->GetShape()->ComputeAABB(&box,body->GetTransform(),0);
            gap=std::min(gap,std::min(box.lowerBound.x-inset,20-inset-box.upperBound.x));
        }
    }
    return gap;
}
bool Battle::against(int side,int wall) const {
    const Car& c=cars[side];
    for(auto body:{c.body,c.wheels[0],c.wheels[1]})
        for(auto e=body->GetContactList();e;e=e->next)
            if(e->other==gates[wall] && e->contact->IsTouching())return true;
    return false;
}
void Battle::steer(int side) {
    auto& c=cars[side];
    float gap=c.face*(cars[1-side].body->GetPosition().x-c.body->GetPosition().x);
    bool reverse=c.reverse;
    if(reverse && (gap>.8f || against(side,side)))reverse=false;
    if(!reverse && gap<0 && against(side,1-side))reverse=true;
    if(reverse==c.reverse)return;
    c.reverse=reverse;
    for(int i=0;i<2;i++)
        c.motors[i]->SetMotorSpeed((reverse?1.f:-1.f)*c.face*c.spec.speed()/c.spec.radius(i));
}
void Battle::crush(int side) {
    crushed=side;
    cars[side].hp=0;
    cars[side].shield=0;
    winner=1-side;
}

// Query the pad at its current transform. No extra solid fixture blocks
// the main weapon and the spring cannot be triggered by floor or wall.
void Battle::springContact(int side) {
    Car& c=cars[side];
    Car& target=cars[1-side];
    b2PolygonShape pad;
    pad.SetAsBox(.41f,.31f,{c.face*(c.spec.reach()+.23f),-.32f},0);
    for(auto part:{target.body,target.wheels[0],target.wheels[1]})
        for(auto f=part->GetFixtureList();f;f=f->GetNext()) {
            if(!b2TestOverlap(&pad,0,f->GetShape(),0,c.body->GetTransform(),part->GetTransform()))continue;
            auto dir=c.body->GetWorldVector({float(c.face),.21f});
            float force=10.8f+1.25f*c.spec.deviceRank;
            target.body->ApplyLinearImpulseToCenter((force*target.body->GetMass())*dir,true);
            c.body->ApplyLinearImpulseToCenter((-2.4f*c.body->GetMass())*dir,true);
            c.springReady=ticks+252;
            c.flash=.31f;
            ++c.pulses;
            return;
        }
}

// A tilted emitter can miss. Clip the ray at the closest enemy fixture or
// arena boundary. Remember the firing line briefly so even 2x play shows it.
void Battle::fireLaser(int side) {
    Car& c=cars[side];
    auto& target=cars[1-side];
    auto dir=c.body->GetWorldVector({float(c.face),0});
    b2RayCastInput ray;
    ray.p1=c.body->GetWorldPoint({c.face*c.spec.reach(),c.spec.height()});
    ray.p2=ray.p1+32.f*dir;
    ray.maxFraction=1;
    bool hit=false;
    auto test=[&](b2Body* body,bool enemy) {
        for(auto f=body->GetFixtureList();f;f=f->GetNext()) {
            b2RayCastOutput result;
            if(f->TestPoint(ray.p1)) { ray.maxFraction=0; hit=enemy; }
            else if(f->RayCast(&result,ray,0) && result.fraction<ray.maxFraction) {
                ray.maxFraction=result.fraction;
                hit=enemy;
            }
        }
    };
    test(target.body,true);
    for(auto w:target.wheels)test(w,true);
    for(auto wall:gates)test(wall,false);
    test(floorBody,false);
    c.rayFrom=ray.p1;
    c.rayTo=ray.p1+ray.maxFraction*(ray.p2-ray.p1);
    c.rayLife=.34f;
    ++fired;
    if(hit)strike(side,c.rayTo);
}
void Battle::ability(int side) {
    auto& c=cars[side];
    c.flash=std::max(0.f,c.flash-dt);
    if(c.jammed>0)--c.jammed;
    if(c.hp>0 && !c.chipUses) {
        bool guard=c.spec.chip==Guard && 5*c.hp<=2*c.spec.health();
        bool rush=c.spec.chip==Rush && 2*c.hp<=c.spec.health();
        if(guard || rush) {
            if(guard)c.shield+=24;
            ++c.chipUses;
            hits.push_back({side,0,c.body->GetPosition(),c.spec.chip});
        }
    }
    c.rayLife=std::max(0.f,c.rayLife-dt);
    if(c.spec.gadget==bumper && ticks>=c.springReady)springContact(side);
    if(c.spec.gadget==hopper && !c.pulses && c.body->GetPosition().y<1.65f &&
       std::abs(c.body->GetPosition().x-cars[1-side].body->GetPosition().x)<6.5f) {
        c.body->ApplyLinearImpulseToCenter(c.body->GetMass()*b2Vec2(2.f*c.face,9.6f+.5f*c.spec.deviceRank),true);
        ++c.pulses;
        c.flash=.46f;
    }
    if(c.spec.gadget==magnet && ticks==100+c.pulses*336) {
        auto other=cars[1-side].body;
        b2Vec2 pull=c.body->GetWorldCenter()-other->GetWorldCenter();
        if(pull.Normalize()>.5f) {
            b2Vec2 impulse=(22.f+c.spec.deviceRank*4.f)*pull;
            other->ApplyLinearImpulseToCenter(impulse,true);
            c.body->ApplyLinearImpulseToCenter(-.35f*impulse,true);
            c.flash=.23f;
        }
        ++c.pulses;
    }
    if(c.spec.gadget==gyro) {
        float tilt=std::sin(c.body->GetAngle());
        float torque=-tilt*(65.f+9.f*c.spec.deviceRank)-9.f*c.body->GetAngularVelocity();
        c.body->ApplyTorque(std::max(-110.f,std::min(110.f,torque)),true);
        if(std::abs(tilt)>.34f)c.flash=.08f;
    }
    if(c.spec.gadget==2 && ticks==45+c.pulses*360) {
        c.body->ApplyLinearImpulseToCenter({c.face*(c.reverse?-1.f:1.f)*(30.f+c.spec.deviceRank*5.f),2},true);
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
    blasts.clear();
    fired=0;
    if (winner!=-1) return;
    time=++ticks*dt;
    // Keep the gates solid throughout the countdown. No HP comparison,
    // doubled damage or match timeout. The rails move until first contact.
    float before[2]={0,0};
    if(closing()) {
        for(int i=0;i<2;i++)before[i]=clearance(i);
        if(ticks==wallTick) {
            gates[0]->SetLinearVelocity({.62f,0});
            gates[1]->SetLinearVelocity({-.62f,0});
        }
    }
    world.Step(dt,8,4);
    inset=gates[0]->GetPosition().x+1;
    if(closing()) {
        float arrival[2]={2,2};
        for(int i=0;i<2;i++) {
            float now=clearance(i);
            bool touch=against(i,0) || against(i,1);
            if(before[i]<=0)arrival[i]=0;
            else if(now<=0)arrival[i]=before[i]/(before[i]-now);
            else if(touch)arrival[i]=1;
        }
        if(arrival[0]<=1 || arrival[1]<=1) {
            int loser=arrival[0]<arrival[1]?0:1;
            // On indistinguishable first contact use damage, then the seeded
            // pre-race draw. Never choose a winner based on remaining HP.
            if(arrival[0]==arrival[1])
                loser=cars[0].damage==cars[1].damage?1-priority:cars[0].damage<cars[1].damage?0:1;
            crush(loser);
            return;
        }
    }
    for(int i=0;i<2;i++)steer(i);
    auto delta=cars[0].body->GetPosition()-cars[1].body->GetPosition();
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
        a.reload-=dt*(a.spec.chip==Rush && a.chipUses?1.5f:1.f);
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
        if (driveOnly || a.reload>0 || a.jammed>0) continue;
        if(a.spec.weapon==laser) {
            fireLaser(i);
            a.reload=2.45f;
        } else if(a.spec.weapon==mortar) {
            // Aim once at launch. A moving target can escape the blast.
            auto muzzle=body->GetWorldPoint({a.face*(a.spec.reach()+.15f),a.spec.height()+.36f});
            float gap=cars[1-i].body->GetPosition().x-muzzle.x;
            float flight=.77f+.024f*std::min(14.f,std::abs(gap));
            float vx=std::max(-14.f,std::min(14.f,gap/flight));
            shots.push_back({i,muzzle,{vx,10.5f*flight},true});
            ++fired;
            body->ApplyLinearImpulseToCenter({-3.f*a.face,-7},true);
            a.reload=1.55f;
        } else if (a.spec.weapon==2 || a.spec.weapon==3) {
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
                if(a.spec.weapon==drill)body->ApplyLinearImpulseToCenter({4.4f*a.face,0},true);
                a.reload=a.spec.weapon==drill?.23f:a.spec.weapon==0?.54f:a.spec.weapon==4?1.28f:1.12f;
                break;
            }
        }
    }
    for (auto it=shots.begin();it!=shots.end();) {
        auto& enemy=cars[1-it->side];
        if(it->arc)it->velocity.y-=21.f*dt;
        it->point+=dt*it->velocity;
        auto p=it->point;
        bool hit=false;
        for (auto f=enemy.body->GetFixtureList();f;f=f->GetNext()) hit|=f->TestPoint(p);
        for (auto w:enemy.wheels) hit|=w->GetFixtureList()->TestPoint(p);
        bool edge=p.x<inset || p.x>20-inset || p.y<0 || p.y>8;
        if(it->arc && (hit || edge)) {
            blasts.push_back(p);
            if((enemy.body->GetPosition()-p).LengthSquared()<=2.4f*2.4f)hit=true;
        }
        if(hit)strike(it->side,p);
        if(hit || edge)it=shots.erase(it);
        else ++it;
    }

}
}
