#include "GameUI.h"

void Game::map() {
    theme=0;
    clear();
    art(ui,"locker",640,358,1070,613);
    text(ui,"云轨巡回赛",180,122,37,gold,0,true);
    text(ui,to_string(career.cleared)+" / 12  已通关",659,122,25,mint);
    button(ui,"返回车库",1009,126,213);
    hot(1009,126,220,89,[this]{garage();});
    for(int i=0;i<stages;i++) {
        float x=288+235*(i%4),y=244+118*(i/4);
        bool locked=i>career.cleared;
        art(ui,stage==i?"go":locked?"flat":"selected",x,y,219,111);
        auto col=locked?muted:stage==i?navy:white;
        text(ui,two(i+1)+"   "+names[i],x,y-22,24,col,.5,true);
        text(ui,locked?"未解锁":i<career.cleared?"已通关 · 重赛":"挑战",x,y+16,21,col);
        if(!locked)hot(x,y,219,110,[this,i]{stage=i;scout({Tour,i});});
    }
    text(ui,"前 10 站逐步解锁底盘和零件    /    第 9 站 · 螺旋钻    /    第 10 站 · 跃升气囊",640,589,22,muted);
}
void Game::cup() {
    theme=2;
    clear();
    art(ui,"locker",640,353,1180,610);
    bool finished=career.division==divisions;
    art(ui,"cup",133,118,65);
    text(ui,finished?"云轨总冠军":string("云轨联赛   /   ")+leagues[career.division],190,117,33,gold,0,true);
    button(ui,"返回车库",1060,124,214);
    hot(1060,124,222,93,[this]{garage();});
    for(int i=0;i<divisions;i++) {
        float x=229+205*i;
        slab(ui,x-92,203,184,6,i<career.division?mint:i==career.division?gold:navy);
        text(ui,leagues[i],x,241,22,i<career.division?mint:i==career.division?gold:muted);
    }
    if(finished) {
        art(ui,"cup",640,377,163);
        text(ui,"五组冠军全部拿下！",640,505,33,gold,.5,true);
        text(ui,"快速对战继续挑战更高积分",640,571,24,white);
        return;
    }
    for(int i=0;i<4;i++) {
        float x=232+i*272;
        Match m{Cup,i};
        bool won=career.badges&(1<<i), ready=career.eligible(m);
        auto b=career.opponent(m);
        art(ui,won?"pick":"part",x,422,253,275);
        text(ui,i==3?"守关车":names[(career.division*3+i)%stages],x,327,25,i==3?gold:white,.5,true);
        vehicle(ui,b,1,x+12,409,.66f);
        text(ui,won?"已击败":ready?"挑战":"未解锁",x,504,24,won?mint:ready?gold:muted,.5,true);
        if(ready)hot(x,422,254,274,[this,m]{scout(m);});
    }
    text(ui,"击败任意两名选手后挑战守关车，晋级可获得 2 箱补给",640,598,23,muted);
}
void Game::scout(Match m) {
    if(!career.eligible(m)){garage();return;}
    match=m;
    theme=m.mode==Cup?4:m.mode==Sprint?1:m.index/4;
    clear();
    player=career.equipped();
    enemy=career.opponent(m);
    if(m.mode==Tour) {
        opponentName=names[m.index];
        eventName="第 "+two(m.index+1)+" 站";
    } else if(m.mode==Sprint) {
        opponentName=string(names[(m.index*7)%stages])+" · AI";
        eventName="快速对战";
    } else {
        opponentName=m.index==3?"守关车":names[(career.division*3+m.index)%stages];
        eventName=leagues[career.division];
    }
    art(ui,"stats",640,77,629,100);
    text(ui,eventName+"    /    赛前侦察",640,72,32,white,.5,true);
    for(int i=0;i<2;i++) {
        float x=i?962:318;
        auto b=i?enemy:player;
        art(ui,"stand",x,382,533);
        vehicle(ui,b,i,x+(i?30:-30),367-1.32f*(34+32*(b.radius(0)+b.radius(1))),1.32f);
        art(ui,"stats",x,490,524,129);
        text(ui,i?opponentName:"我的战车",x-219,462,25,i?coral:mint,0,true);
        text(ui,"耐久 "+to_string(b.health())+"   伤害 "+to_string(b.damage()),x+222,462,22,white,1);
        text(ui,titleOf(b.gunId())+"    /    "+mounts[b.mount]+"    /    "+titleOf(partId(ModuleSlot,b.gadget)),x,507,22,muted);
    }
    art(ui,"mini",640,308,116,102);
    art(ui,"stats",640,165,568,69);
    string advice;
    if(enemy.gadget==bumper)advice="反弹方块会弹开近身车辆，试试远程火力";
    else if(enemy.weapon==laser)advice="激光蓄能慢，抢先撞歪对方的炮口";
    else if(enemy.weapon==drill)advice="螺旋钻擅长贴身输出，用反弹方块拉开距离";
    else if(enemy.gadget==3)advice="对方会自动修复，尝试用重击快速破防";
    else if(enemy.weapon==mortar)advice="榴炮会瞄准发射时的位置，保持移动可避开爆炸";
    else if(enemy.weapon==4)advice="小心掀翻铲，试试把前轮换成小轮";
    else if(enemy.weapon==2 || enemy.weapon==3)advice="对方会远射，用护盾挡住第一轮炮火";
    else if(enemy.weapon==1)advice="对方重击会击退，远程武器更易保持输出";
    else advice="锯片贴身才有威力，试试用冲击锤拉开距离";
    text(ui,advice,640,161,21,white);
    for(int bay=0;bay<3;bay++) {
        float x=83+90*bay;
        bool active=bay==career.active;
        art(ui,active?"go":"flat",x,77,86,69);
        text(ui,"车 "+to_string(bay+1),x,73,19,active?navy:white,.5,true);
        hot(x,77,89,74,[this,bay,m]{career.active=bay;save();scout(m);});
    }
    text(ui,"VS",640,302,41,gold,.5,true);
    button(ui,"回车库",169,631,214);
    hot(169,631,222,91,[this]{garage();});
    if(m.mode==Sprint) {
        text(ui,"积分 "+to_string(career.rating)+"    连胜 "+to_string(career.streak)+"    补给 "+to_string(career.meter)+"/2",466,625,22,white);
        button(ui,"换对手  10",780,631,217);
        hot(780,631,222,91,[this]{
            if(!career.reroll()){toast("更换对手需要 10 金币");return;}
            save();scout({Sprint,career.sprintSeed});
        });
    } else {
        button(ui,"选对手",409,631,207);
        hot(409,631,211,91,[this]{returnToEvent();});
        text(ui,m.mode==Tour && m.index==career.cleared?"首胜奖励    金币 + 补给箱":"自动驾驶   /   胜负看搭配",719,627,23,white);
    }
    button(ui,"出  战",1070,630,281,true);
    hot(1070,630,290,95,[this]{start();});
}
void Game::returnToEvent() {
    if(match.mode==Trial)trial();
    else if(match.mode==Cup)cup();
    else if(match.mode==Sprint)scout({Sprint,career.sprintSeed});
    else map();
}

// Use actual garage builds without changing the active loadout or economy.
void Game::trial() {
    theme=4;
    clear();
    art(ui,"stats",640,73,506,93);
    text(ui,"试车场    /    本地对练",640,69,31,gold,.5,true);
    button(ui,"返回车库",168,73,225);
    hot(168,73,225,92,[this]{garage();});
    for(int i=0;i<2;i++) {
        float x=i?954:326;
        int bay=i?trialBay:career.active;
        auto b=career.equipped(bay);
        art(ui,"stand",x,361,546);
        vehicle(ui,b,i,x+(i?30:-30),355-1.32f*(34+32*(b.radius(0)+b.radius(1))),1.32f);
        art(ui,"stats",x,454,558,108);
        text(ui,string(i?"陪练":"我方")+" · 车库 "+to_string(bay+1),x,431,25,i?coral:mint,.5,true);
        text(ui,titleOf(b.gunId())+"   /   "+titleOf(partId(ModuleSlot,b.gadget))+"   /   "+chipNames[b.chip],x,470,21);
    }
    art(ui,"mini",640,288,117,99);
    text(ui,"VS",640,282,42,white,.5,true);
    for(int i=0;i<3;i++) {
        float x=795+160*i;
        art(ui,i==trialBay?"go":"flat",x,548,154,67);
        text(ui,"车库 "+to_string(i+1),x,544,22,i==trialBay?navy:white,.5,true);
        hot(x,548,158,73,[this,i]{trialBay=i;trial();});
    }
    art(ui,"stats",326,548,550,65);
    text(ui,"点选右侧陪练车    /    不消耗资源",326,544,21,white);
    for(int i=0;i<2;i++) {
        float x=322+630*i;
        button(ui,i?"推力测试 · 停火":"实战测试",x,637,438,i==0);
        hot(x,637,440,96,[this,i]{
            driveOnly=i==1;
            match={Trial,trialBay};
            eventName=driveOnly?"推力测试":"实战测试";
            player=career.equipped();
            enemy=career.equipped(trialBay);
            opponentName="陪练车 "+to_string(trialBay+1);
            prize={};
            race(false);
        });
    }
}
