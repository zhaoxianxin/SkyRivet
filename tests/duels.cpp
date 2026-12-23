#include "Battle.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <set>
using namespace sky;

static void progression() {
    Career c;
    assert(c.restore(c.encode()));
    assert(!c.restore("SR2 1 9999"));
    assert(!c.upgrade() && !c.finish({Tour,2},0).coins);
    assert(!c.equip(Gun,3) && !c.equip(ModuleSlot,3));
    auto loot=c.open();
    assert(loot[0]==6 && c.open()[0]==-1);
    assert(!c.fuse(6));
    assert(c.finish({Tour,0},0).coins==90 && c.upgrade() && c.coins==30);
    assert(c.fuse(6) && c.equipped().damage()==19);
    assert(c.finish({Tour,0},0).coins==55 && c.cleared==1 && c.wins==2);
    assert(c.equip(Hull,1) && c.equip(Gun,2) && !c.equip(ModuleSlot,2));
    c.copies[13]=1;
    assert(!c.recycle(13));
    c.copies[1]=2;
    assert(c.recycle(1) && c.recycle(1) && c.forge(10) && !c.forge(10));
    assert(c.equip(Gun,4) && c.equip(Front,1) && c.equip(Rear,2));
    c.active=1;
    assert(c.rig().gadget==1);
    c.active=0;
    assert(c.rig().front==1 && c.rig().tires==2);
    assert(c.reroll() && c.sprintSeed==2);
    assert(c.finish({Sprint,2},0).rating==20 && !c.finish({Sprint,2},0).coins);
    assert(c.finish({Sprint,3},0).crates==1 && c.rating==45);
    assert(c.finish({Sprint,4},1).rating==-10 && !c.streak);
    for(int d=0;d<divisions;d++) {
        assert(!c.eligible({Cup,3}));
        assert(c.finish({Cup,1},0).first && !c.finish({Cup,1},0).coins);
        assert(!c.eligible({Cup,3}));
        assert(c.finish({Cup,0},0).first && c.finish({Cup,3},0).promoted);
    }
    assert(!c.eligible({Cup,0}) && c.division==divisions);
    Career restored;
    assert(restored.restore(c.encode()) && restored.encode()==c.encode());
    assert(!restored.restore("SR2 -1") && restored.encode()==c.encode());
}
static int simulate(Build a,Build b) {
    Battle game(a,b);
    while(game.winner<0) {
        game.step();
        for(auto& car:game.cars) {
            assert(car.body->GetPosition().IsValid());
            assert(car.hp>=0 && car.hp<=car.spec.health());
            for(auto w:car.wheels)assert(w->GetPosition().IsValid());
        }
        assert(game.time<38); // Bound from arena width and wall speed, no match timer.
        assert(game.cars[0].face==1 && game.cars[1].face==-1);
    }
    if(game.closing())assert(std::abs(game.inset-(.45f+.62f*(game.time-wallDelay+dt)))<.002f);
    assert(game.winner==0 || game.winner==1);
    if(game.crushed>=0)assert(game.closing() && game.winner!=game.crushed && game.cars[game.crushed].hp==0);
    return game.winner;
}
static void relayAndChips() {
    Career c;
    // Load an untouched SR2 career, including a non-default bay and old currency.
    std::string old="SR2 2 0 0 125 0 0 0 1 0 0 1 0 0 0"
                    " 0 0 0 0 0 1 1 1 0 1 1 1 2 2 2 2 2 1";
    for(int i=0;i<28;i++)old+=" 0";
    assert(c.restore(old) && c.coins==125 && c.active==2 && c.relaySeed==1);
    assert(!c.install(-1) && !c.install(ChipCount) && !c.install(Jam));
    assert(c.install(Guard) && c.equipped().chip==Guard && c.equipped(0).chip==Empty);
    assert(!c.restore(c.encode()+" 0") && !c.restore("SR3 0"));
    auto a=c.finish({Relay,1},0);
    assert(a.coins==160 && a.crates==1 && c.relayWins==1 && c.install(Jam));
    assert(!c.finish({Relay,1},0).coins && !c.install(Rush));
    assert(c.finish({Relay,2},1).coins==40 && c.relayWins==1);
    c.finish({Relay,3},0);
    assert(c.finish({Relay,4},0).crates==2 && c.install(Rush));
    Career copy;
    assert(copy.restore(c.encode()) && copy.encode()==c.encode());
    c=Career{};
    c.opened=3;
    assert(c.install(Jam) && !c.install(Rush));
    c.cleared=6;
    assert(c.install(Rush));
    RelayRun r;
    assert(r.advance(0,53,0,108)==-1 && r.home==0 && r.away==1 && r.carry[0]==53);
    assert(r.advance(1,0,22,54)==-1 && !r.carry[0] && r.carry[1]==22);
    assert(r.advance(2,10,10,81)==-1 && !r.carry[0] && !r.carry[1]);
    assert(r.advance(0,7,0,9)==0 && r.damage==252);
    assert(r.advance(0,11,0,25)==-1 && r.damage==252);
    r.reset();
    for(int i=0;i<3;i++)assert(r.advance(2,0,0,7)==(i==2?2:-1));
    r.reset();
    for(int i=0;i<3;i++)assert(r.advance(1,0,9,4)==(i==2?1:-1));
    Build b;
    b.chip=Guard;
    Battle shield(b,{},{{24,2000}});
    shield.step();
    assert(shield.cars[0].hp==24 && shield.cars[0].shield==24 && shield.cars[1].hp==Build{}.health());
    shield.step();
    assert(shield.cars[0].shield==24 && shield.cars[0].chipUses==1);
    b.chip=Rush;
    Battle fast(b,{},{{46,0}});
    fast.cars[0].reload=1.f;
    fast.step();
    assert(fast.cars[0].reload<.99f && fast.cars[0].chipUses==1);
    b.weapon=3;
    for(int chip:{Surge,Jam}) {
        b.chip=chip;
        Battle game(b,{});
        bool seen=false;
        while(game.winner<0) {
            game.step();
            for(const auto& h:game.hits)if(h.chip==chip) {
                seen=true;
                if(chip==Surge)assert(h.damage==15);
                else assert(game.cars[1].jammed==72);
            }
        }
        assert(seen && game.cars[0].chipUses);
    }
    // Exercise complete relays and replay each leg from the same HP snapshot.
    int seriesWins=0, legs=0;
    for(int seed=1;seed<=36;seed++) {
        c.relaySeed=seed;
        c.relayWins=(seed-1)%11;
        c.core=c.relayWins;
        r.reset();
        int winner=-1;
        while(winner<0) {
            Build hero=c.equipped(r.home), rival=c.relayOpponent(r.away);
            hero.chip=1+(seed+r.home)%4;
            assert(rival.load()<=rival.capacity());
            Battle live(hero,rival,r.carry), replay(hero,rival,r.carry);
            while(live.winner<0){live.step(); replay.step();}
            assert(live.winner==replay.winner && live.cars[0].hp==replay.cars[0].hp && live.cars[1].hp==replay.cars[1].hp);
            winner=r.advance(live.winner,live.cars[0].hp,live.cars[1].hp,live.cars[0].damage);
            assert(r.round<=5);
            ++legs;
        }
        seriesWins+=winner==0;
    }
    assert(seriesWins>0 && seriesWins<36);
    printf("36 relays, %d heats with replay, %d wins\n",legs,seriesWins);
}
int main() {
    relayAndChips();
    Career newParts;
    newParts.cleared=8;
    assert(newParts.equip(Hull,finHull) && newParts.equip(Front,spring) && newParts.equip(Rear,climber));
    assert(newParts.equip(ModuleSlot,magnet) && newParts.equipped().load()==8);
    newParts.ranks[15]=2;
    assert(newParts.restore(newParts.encode()) && newParts.equipped().deviceRank==2);
    Battle pull(newParts.equipped(),{},{{0,0}},true);
    for(int j=0;j<101;j++)pull.step();
    assert(pull.cars[0].pulses==1 && pull.cars[0].flash>0);
    assert(newParts.equip(ModuleSlot,gyro) && !newParts.equipped().deviceRank);
    assert(newParts.equipped().health()==130 && newParts.equipped().capacity()==12);
    Career optical;
    assert(optical.equip(Gun,laser) && optical.equip(ModuleSlot,bumper));
    assert(optical.equipped().load()==11 && optical.restore(optical.encode()));
    assert(!optical.equip(Gun,drill) && !optical.equip(ModuleSlot,hopper));
    optical.cleared=10;
    assert(optical.equip(Gun,drill) && optical.equip(ModuleSlot,hopper));
    Battle launch(optical.equipped(),{},{{0,0}},true);
    for(int j=0;j<240;j++)launch.step();
    assert(launch.cars[0].pulses==1);
    Battle pad(Build{0,0,0,0,0,bumper},{},{{0,0}},true);
    pad.step();
    assert(!pad.cars[0].pulses);
    while(pad.cars[0].pulses==0 && pad.time<4)pad.step();
    assert(pad.cars[0].pulses==1 && pad.cars[1].body->GetLinearVelocity().x>0);
    for(int j=0;j<230;j++)pad.step();
    assert(pad.cars[0].pulses==1);
    Battle firstShot(Build{0,0,laser,0,0,bumper},Build{0,0,laser,0,0,bumper});
    while(!firstShot.fired && firstShot.time<1)firstShot.step();
    assert(firstShot.fired==2 && firstShot.cars[0].rayLife>0 && firstShot.cars[0].damage==54);
    assert((firstShot.cars[0].rayTo-firstShot.cars[0].rayFrom).Length()>2.f);
    Battle optics(Build{0,0,laser,0},{});
    optics.cars[0].reload=0;
    optics.step();
    assert(optics.cars[0].rayLife>0 && optics.cars[0].rayTo.x<17 && optics.cars[0].damage==54);
    assert(optics.shots.empty() && optics.cars[0].reload>2);
    Battle miss(Build{0,0,laser,0},{});
    miss.cars[0].body->SetTransform({3.4f,2.f},.5f);
    miss.cars[0].reload=0;
    miss.step();
    assert(miss.cars[0].rayLife>0 && miss.cars[0].damage==0 && miss.cars[0].rayTo.y<=8.01f);
    Career gunner;
    assert(partId(Gun,mortar)==mortarId && partId(ModuleSlot,1)==11);
    assert(!gunner.equip(Gun,mortar));
    gunner.scrap=2;
    gunner.coins=45;
    assert(gunner.forge(mortarId) && gunner.equip(Gun,mortar));
    assert(gunner.open()[0]==mortarId && gunner.fuse(mortarId));
    assert(gunner.equipped().damage()==37 && gunner.equipped().load()==7);
    assert(gunner.restore(gunner.encode()) && gunner.rig().weapon==mortar);
    assert(gunner.ranks[11]==0 && gunner.ranks[mortarId]==1);
    Battle arc(gunner.equipped(),Build{2,2,2,1});
    bool rising=false, falling=false, exploded=false;
    while(arc.winner<0) {
        arc.step();
        for(auto& shot:arc.shots)if(shot.arc){
            rising|=shot.velocity.y>0;
            falling|=shot.velocity.y<0;
        }
        exploded|=!arc.blasts.empty();
    }
    assert(rising && falling && exploded && arc.cars[0].hits);
    // A near miss can deal splash damage, an out-of-range blast cannot.
    Battle splash({},{});
    splash.shots.push_back({0,{16.6f,-.05f},{0,0},true});
    splash.shots.push_back({0,{10,-.05f},{0,0},true});
    splash.step();
    assert(splash.blasts.size()==2 && splash.cars[0].hits==1);
    progression();
    // A raised pulse cannon used to ride over this low scoop and drive away.
    Career pass;
    pass.active=2;
    pass.rig().mount=2;
    Battle crossing(pass.equipped(),pass.opponent({Sprint,2}));
    bool passed=false,backed=false;
    while(crossing.winner<0) {
        bool wasBacking[]={crossing.cars[0].reverse,crossing.cars[1].reverse};
        crossing.step();
        for(int i=0;i<2;i++) {
            const Car& c=crossing.cars[i];
            if(!wasBacking[i] && c.reverse) {
                bool againstWall=false;
                for(auto part:{c.body,c.wheels[0],c.wheels[1]})
                    for(auto e=part->GetContactList();e;e=e->next)
                        againstWall|=e->contact->IsTouching() && e->other->GetType()==b2_kinematicBody;
                assert(againstWall && c.motors[0]->GetMotorSpeed()*c.face>0);
            }
        }
        passed |= crossing.cars[0].body->GetPosition().x>crossing.cars[1].body->GetPosition().x;
        backed |= crossing.cars[0].reverse || crossing.cars[1].reverse;
        assert(crossing.cars[0].face==1);
        assert(crossing.cars[0].face==-crossing.cars[1].face);
    }
    assert(passed && backed && crossing.crushed>=0);
    assert(crossing.winner==1-crossing.crushed);
    printf("Overtake, wall reverse and finish %.2fs: loser by wall %d\n",crossing.time,crossing.crushed);
    // A stationary rig with 1 HP defeats a healthier rival if the latter
    // touches a closing wall first. Force a position to isolate the rule.
    auto put=[](Car& c,float x) {
        auto shift=b2Vec2(x,1.4f)-c.body->GetPosition();
        for(auto part:{c.body,c.wheels[0],c.wheels[1]}) {
            part->SetTransform(part->GetPosition()+shift,0);
            part->SetLinearVelocity({0,0});
            part->SetAngularVelocity(0);
        }
        for(auto joint:c.motors)joint->SetMotorSpeed(0);
    };
    for(int side=0;side<2;side++) {
        Build tank{2,2,2,3,2,1};
        Battle clamp(tank,tank,{{0,0}},true);
        put(clamp.cars[0],side?7.f:3.f);
        put(clamp.cars[1],side?17.f:13.f);
        clamp.cars[1-side].hp=1;
        while(clamp.winner<0) {
            clamp.step();
            if(!clamp.closing())assert(clamp.winner<0 && clamp.inset<.46f);
            assert(clamp.time<38);
        }
        assert(clamp.crushed==side && clamp.winner==1-side && clamp.cars[1-side].hp==1);
    }
    for(int priority=0;priority<2;priority++) {
        Battle same({}, {},{{0,0}},true,priority);
        while(same.time<wallDelay-1.5f*dt)same.step();
        assert(!same.closing() && same.winner<0);
        put(same.cars[0],1.85f); put(same.cars[1],18.15f);
        same.step();
        assert(same.closing() && same.winner==priority && same.crushed==1-priority);
        same.step();
        assert(same.winner==priority);
    }
    Battle longMatch({}, {},{{0,0}},true);
    put(longMatch.cars[0],7.65f);
    put(longMatch.cars[1],12.35f);
    while(longMatch.winner<0){longMatch.step();assert(longMatch.time<38);}
    assert(longMatch.time>28 && longMatch.crushed>=0);
    printf("No timer cutoff: %.2fs wall finish\n",longMatch.time);

    Career practice;
    auto state=practice.encode();
    assert(!practice.eligible({Trial,1}) && !practice.finish({Trial,1},0).coins && practice.encode()==state);
    assert(simulate({},rival(0))==0);
    Career c;
    int played=0;
    for(int i=0;i<stages+divisions*4;i++) {
        bool cup=i>=stages;
        c.division=cup?(i-stages)/4:0;
        int level=cup?2*c.division+2:std::min(i,10);
        Build enemy=c.opponent(cup?Match{Cup,(i-stages)%4}:Match{Tour,i});
        assert(enemy.load()<=enemy.capacity());
        int wins=0, attempts=0;
        for(int j=0;j<(cup?135:27);j++) {
            Build b{j/9%3,j/3%3,j%3,level};
            if(cup) {
                b.weapon=j%5;
                b.tires=b.front=j/5%3;
                b.hull=j/15%3;
                b.gadget=j/45+1;
                if(b.load()>b.capacity())continue;
            }
            ++attempts;
            wins+=simulate(b,enemy)==0;
            ++played;
        }
        printf("%s %02d: %d/%d wins\n",cup?"Cup":"Tour",cup?i-stages+1:i+1,wins,attempts);
        assert(wins>0);
    }
    int valid=0;
    for(int h=0;h<choices(Hull);h++) for(int r=0;r<choices(Rear);r++) for(int f=0;f<choices(Front);f++)
    for(int w=0;w<choices(Gun);w++) for(int d=0;d<choices(ModuleSlot);d++) for(int m=0;m<3;m++) {
        Build b{h,r,w,4,f,d,m};
        if(b.load()>b.capacity())continue;
        ++valid;
        Build opponent=c.opponent({Sprint,valid});
        assert(opponent.load()<=opponent.capacity());
        auto result=simulate(b,opponent);
        if(valid%50==0)assert(result==simulate(b,opponent));
        ++played;
    }
    printf("%d legal builds, %d primary matches\n",valid,played);
}
