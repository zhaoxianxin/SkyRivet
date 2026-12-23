#include "GameUI.h"

void Game::relay() {
    theme=4;
    clear();
    art(ui,"stats",295,76,500,98);
    art(ui,"relay",106,76,87);
    text(ui,"车队接力",165,72,35,gold,0,true);
    text(ui,"胜场  "+to_string(career.relayWins),500,72,23,white,1);
    button(ui,"返回车库",1126,76,220);
    hot(1126,76,226,91,[this]{swapping=-1;garage();});
    art(ui,"stats",773,76,421,85);
    text(ui,"胜车保留耐久   /   装置每局重置",773,71,22,mint);
    for(int side=0;side<2;side++) {
        float y=245+217*side;
        art(ui,"mini",105,y,118,188);
        text(ui,side?"对":"我",105,y-30,30,side?coral:mint,.5,true);
        text(ui,"方",105,y+20,30,side?coral:mint,.5,true);
        for(int j=0;j<3;j++) {
            int bay=series.order[j];
            auto b=side?career.relayOpponent(j):career.equipped(bay);
            float x=353+352*j;
            bool on=!side && j==swapping;
            art(ui,on?"selected":"part",x,y,343,210);
            text(ui,two(j+1),x-130,y-67,23,side?coral:mint,0,true);
            string title=side?names[(career.relaySeed*3+j)%stages]:"车库 "+to_string(bay+1);
            text(ui,title,x,y-68,23,white,.5,true);
            if(b.chip)art(ui,"chip"+to_string(b.chip),x+119,y-66,40);
            vehicle(ui,b,side,x+(side?13:-13),y+4,.68f);
            text(ui,titleOf(b.gunId())+"   ·   耐久 "+to_string(b.health())+"   ·   伤害 "+to_string(b.damage()),
                 x,y+65,19,on?white:muted);
            if(!side)hot(x,y,342,210,[this,j]{
                if(swapping<0)swapping=j;
                else {std::swap(series.order[swapping],series.order[j]);swapping=-1;}
                relay();
            });
        }
    }
    art(ui,"stats",461,634,827,104);
    text(ui,swapping<0?"依次点选两辆己方战车可交换顺序":"已选第 "+to_string(swapping+1)+" 辆，点另一辆交换，点自身取消",
         459,612,23,white,.5,true);
    string next=(career.relayWins+1)%3?"1 箱补给":"2 箱补给";
    if(!career.unlocked(Jam))next+="  ·  解锁静电脉冲";
    else if(!career.unlocked(Rush) && career.relayWins==2)next+="  ·  解锁极限超频";
    text(ui,"胜利奖励    160 金币  +  "+next,459,649,21,gold);
    button(ui,"接力出战",1064,636,340,true);
    hot(1064,636,340,98,[this]{
        swapping=-1;
        match={Relay,career.relaySeed};
        for(int j=0;j<3;j++) {
            lineup[j]=career.equipped(series.order[j]);
            challengers[j]=career.relayOpponent(j);
        }
        series.reset();
        relayHeat(false);
    });
}
void Game::relayHeat(bool repeat) {
    bool speed=series.round>1 && fast;
    player=lineup[series.home];
    enemy=challengers[series.away];
    opponentName=names[(match.index*3+series.away)%stages];
    eventName="接力  "+two(series.round);
    race(repeat);
    if(speed){fast=true;speedText->setString("2×");}
}
void Game::relayBanner() {
    string title=duel->winner==2?"双方换车":duel->winner==0?"击破！继续迎战":"下一辆战车出场";
    if(duel->crushed>=0)title="换车准备";
    art(ui,"stats",640,273,560,124);
    text(ui,title,640,249,32,duel->winner==0?gold:white,.5,true);
    string hint=duel->winner==2?"两队各消耗一辆战车":
        string(duel->winner==0?"我方":"对方")+"保留 "+to_string(series.carry[duel->winner])+" 点耐久";
    text(ui,hint,640,293,22,mint);
    scheduleOnce([this](float){relayHeat(replay);},1.18f,"nextHeat");
}
void Game::relayPodium() {
    modal();
    string title=seriesWinner==0?"接力夺冠":seriesWinner==1?"接力惜败":"接力平局";
    text(overlay,replay?"回放结束  /  "+title:title,640,165,40,seriesWinner==0?gold:white,.5,true);
    text(overlay,"共 "+to_string(series.round)+" 局     ·     车队总伤害 "+to_string(series.damage),640,226,24,muted);
    text(overlay,"我方击破   "+to_string(series.away)+"    /    对方击破   "+to_string(series.home),640,285,29,white,.5,true);
    string bonus="金币 +"+to_string(prize.coins);
    if(prize.crates)bonus+="     补给箱 +"+to_string(prize.crates);
    text(overlay,replay?"回放不重复结算":bonus,640,348,28,gold,.5,true);
    string note="接力累计 "+to_string(career.relayWins)+" 胜    /    每 3 胜额外获得 1 箱";
    if(seriesWinner==0 && career.relayWins==1 && career.opened<3)note="已解锁战术芯片 · 静电脉冲";
    if(seriesWinner==0 && career.relayWins==3 && career.cleared<6)note="已解锁战术芯片 · 极限超频";
    text(overlay,note,640,421,23,mint);
    button(overlay,"回车库",409,537,200);
    button(overlay,"整场回放",625,537,200);
    button(overlay,"下一场",857,537,228,true);
    hot(409,537,204,92,[this]{garage();});
    hot(625,537,202,92,[this]{series.reset();relayHeat(true);});
    hot(857,537,234,92,[this]{relay();});
}
