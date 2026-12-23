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
        assert(game.time<=20.01f);
    }
    if(game.time>=14)assert(game.inset>1.9f);
    return game.winner;
}
int main() {
    progression();
    // A raised pulse cannon used to ride over this low scoop and drive away.
    Career pass;
    pass.active=2;
    pass.rig().mount=2;
    Battle crossing(pass.equipped(),pass.opponent({Sprint,2}));
    bool turned=false;
    while(crossing.winner<0) {
        crossing.step();
        turned |= crossing.cars[0].face<0;
        assert(crossing.cars[0].face==-crossing.cars[1].face);
    }
    assert(turned && crossing.cars[0].hits>2);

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
    for(int h=0;h<3;h++) for(int r=0;r<3;r++) for(int f=0;f<3;f++)
    for(int w=0;w<5;w++) for(int d=0;d<4;d++) for(int m=0;m<3;m++) {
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
