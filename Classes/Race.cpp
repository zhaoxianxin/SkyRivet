#include "GameUI.h"

void Game::start() {
    if(career.eligible(match))race(false);
}
void Game::race(bool repeat) {
    clear();
    replay=repeat;
    duel.reset(new Battle(player,enemy));
    pending=0;
    countdown=1.5f;
    arena=group(ui);
    art(arena,"track",640,715,1920);
    for(int i=0;i<2;++i) {
        gate[i]=art(arena,"gate",0,430,81);
        gate[i]->setFlippedX(i==1);
        auto& c=duel->cars[i];
        cars[i]=vehicle(arena,c.spec,i,0,0,1);
        float x=i?1005:275;
        art(ui,"stats",x,92,480,118);
        text(ui,i?opponentName:"我的战车",x-210,69,27,i?coral:mint,0,true);
        health[i]=text(ui,"",x+205,68,23,white,1,true);
        slab(ui,x-210,98,420,18,navy);
        bars[i]=slab(ui,x-210,98,420,18,i?coral:mint);
        for(int j=1;j<10;j++)slab(ui,x-210+42*j,98,2,18,navy,90);
    }
    art(ui,"flat",640,91,209,116);
    text(ui,replay?"回放":eventName,640,63,21,muted);
    clockText=text(ui,"20",640,104,39,gold,.5,true);
    counter=text(ui,"准备",640,305,72,white,.5,true);
    counter->enableShadow(Color4B(25,48,77,230),Size(5,-7),0);
    art(ui,"mini",136,625,140,77);
    text(ui,"暂 停",136,621,26);
    hot(136,625,150,94,[this]{pauseMenu();});
    art(ui,"mini",1144,625,140,77);
    speedText=text(ui,"1×",1144,620,30,gold,.5,true);
    hot(1144,625,150,94,[this]{
        fast=!fast;
        speedText->setString(fast?"2×":"1×");
    });
    status=text(ui,replay?"战斗回放    /    不重复结算":"自动对战    /    最后 8 秒收窄轨道",640,636,22,white);
    refresh();
}
void Game::pauseMenu() {
    paused=true;
    for(auto& v:cars)v.tool->pause();
    arena->pause();
    modal();
    text(overlay,"中场暂停",640,218,44,gold,.5,true);
    text(overlay,replay?"回放不影响已领取的奖励":"返回车库将放弃本场对战",640,307,27,muted);
    button(overlay,"返回车库",487,451,236);
    button(overlay,"继续对战",788,451,258,true);
    hot(487,451,244,100,[this]{garage();});
    hot(788,451,264,100,[this]{for(auto& v:cars)v.tool->resume();arena->resume();dismiss();});
}
void Game::refresh() {
    for(int i=0;i<2;i++) {
        auto& c=duel->cars[i];
        auto& v=cars[i];
        gate[i]->setPositionX(i?1280-duel->inset*64+40:duel->inset*64-40);
        if(v.aura)v.aura->setVisible(c.shield>0 || c.flash>0);
        auto p=pos(c.body->GetPosition());
        v.body->setPosition(p);
        v.body->setScaleX(float(c.face));
        v.body->setRotation(-CC_RADIANS_TO_DEGREES(c.body->GetAngle()));
        v.shadow->setPosition(p.x,182);
        for(int j=0;j<2;j++) {
            auto w=c.wheels[j];
            v.wheels[j]->setPosition(pos(w->GetPosition()));
            v.wheels[j]->setRotation(-CC_RADIANS_TO_DEGREES(w->GetAngle()));
        }
        float width=420.f*c.hp/c.spec.health();
        bars[i]->setContentSize({width,18});
        if(i)bars[i]->setPositionX(1215-width);
        string hp=to_string(c.hp)+" / "+to_string(c.spec.health());
        if(c.shield)hp+=" +"+to_string(c.shield);
        if(health[i]->getString()!=hp)health[i]->setString(hp);
    }
    for(auto s:tracers)s->setVisible(false);
    for(size_t j=0;j<duel->shots.size();j++) {
        auto shot=duel->shots[j];
        if(j==tracers.size()) tracers.push_back(art(arena,"beam",0,0,71));
        tracers[j]->setVisible(true);
        tracers[j]->setPosition(pos(shot.point));
        tracers[j]->setRotation(-CC_RADIANS_TO_DEGREES(std::atan2(shot.velocity.y,shot.velocity.x)));
    }
    string sec=two(std::max(0,20-int(duel->time)));
    if(clockText->getString()!=sec)clockText->setString(sec);
    if(duel->time>=12 && clockText->getColor()!=coral) {
        clockText->setColor(coral);
        status->setColor(gold);
        status->setString("轨道收窄    /    双倍伤害");
    }
}
void Game::impact(const Hit& hit) {
    auto p=pos(hit.point);
    int side=hit.side?1:-1;
    auto l=text(arena,hit.damage?signedNumber(-hit.damage):"格挡",p.x+side*64,720-p.y-93,39,
                hit.damage>0?white:mint,.5,true);
    l->enableShadow(Color4B(165,49,36,255),Size(4,-5),0);
    l->runAction(Sequence::create(Spawn::create(MoveBy::create(.62f,{side*20.f,80}),
        FadeOut::create(.62f),nullptr),RemoveSelf::create(),nullptr));
    if(hit.damage<=0)return;
    if(!hit.side || duel->hits.front().side==1)tone("clank.wav",.56f);
    for(int k=0;k<10;++k) {
        auto s=art(arena,"spark",p.x,720-p.y,k?14+k:72);
        if(k%2)s->setColor(coral);
        auto d=Vec2::forAngle(.62832f*k)*(k?70+7*k:1);
        s->runAction(Sequence::create(Spawn::create(EaseSineOut::create(MoveBy::create(.25f,d)),
            ScaleTo::create(.25f,0),RotateBy::create(.25f,128),nullptr),RemoveSelf::create(),nullptr));
    }
    arena->stopAllActions();
    arena->setPosition(0,0);
    arena->runAction(Sequence::create(MoveTo::create(.035f,{side*7.f,4}),
        MoveTo::create(.04f,{-side*4.f,-2}),MoveTo::create(.05f,Vec2::ZERO),nullptr));
}
void Game::update(float delta) {
    if(!duel || paused || settled)return;
    delta=std::min(delta,.1f);
    if(countdown>0) {
        countdown-=delta;
        if(countdown<=.66f && counter->getString()!="开战")counter->setString("开战");
        if(countdown<=0)counter->setVisible(false);
        return;
    }
    pending+=delta*(fast?2:1);
    while(pending>=dt && duel->winner<0) {
        pending-=dt;
        duel->step();
        if(duel->fired)tone("zap.wav",.65f);
        for(const auto& h:duel->hits)impact(h);
    }
    refresh();
    if(duel->winner>=0) {
        settled=true;
        controlsOff();
        if(!replay) {
            prize=career.finish(match,duel->winner);
            if(match.mode==Tour && duel->winner==0)stage=std::min(match.index+1,stages-1);
            save();
        }
        for(int i=0;i<2;i++)if(duel->cars[i].hp==0) {
            auto p=duel->cars[i].body->GetPosition();
            for(int j=0;j<16;j++) {
                auto spark=art(arena,"spark",64*p.x,535-64*p.y,62+j*3);
                if(j%3==0)spark->setColor(coral);
                auto d=Vec2::forAngle(.3927f*j)*(104+6*j);
                spark->runAction(Sequence::create(Spawn::create(
                    EaseSineOut::create(MoveBy::create(.48f,d)),ScaleTo::create(.5f,0),nullptr),
                    RemoveSelf::create(),nullptr));
            }
            cars[i].body->runAction(RotateBy::create(.46f,i?67:-67));
        }
        scheduleOnce([this](float){result();},.58f,"podium");
    }
}
void Game::result() {
    bool won=duel->winner==0, draw=duel->winner==2;
    modal();
    string title=draw?"势均力敌":won?(prize.promoted?"联赛晋级":prize.first && match.mode==Tour && match.index==stages-1?"全线通关":"对战胜利"):"挑战失败";
    text(overlay,replay?"回放结束  /  "+title:title,640,165,41,won?gold:white,.5,true);
    text(overlay,eventName+"   ·   "+opponentName+"   ·   "+StringUtils::format("%.1f 秒",duel->time),640,226,24,muted);
    auto& c=duel->cars[0];
    text(overlay,"命中 "+to_string(c.hits)+" 次      输出 "+to_string(c.damage)+"      剩余耐久 "+to_string(c.hp),640,287,25);
    string bonus="金币 +"+to_string(prize.coins);
    if(prize.crates)bonus+="     补给箱 +"+to_string(prize.crates);
    if(match.mode==Sprint)bonus+="     积分 "+signedNumber(prize.rating);
    text(overlay,replay?"回放不重复发放奖励":bonus,640,353,30,gold,.5,true);
    string note=won?"奖励已存入车库":"调整前后轮径或武器高度再试试";
    if(match.mode==Sprint)note="连胜 "+to_string(career.streak)+"   /   积分 "+to_string(career.rating)+"   /   补给 "+to_string(career.meter)+" / 2";
    if(prize.first && match.mode==Tour && match.index>=1 && match.index<=3)
        note="巡回赛解锁  "+titleOf(match.index==1?9:match.index==2?13:10);
    if(prize.promoted)note=career.division==divisions?"已获得云轨总冠军":string("已晋级 · ")+leagues[career.division];
    text(overlay,note,640,424,23,mint);
    button(overlay,"回车库",409,537,200);
    button(overlay,"回放",625,537,196);
    string action=match.mode==Sprint?"下一场":match.mode==Cup?"联赛":!won?"再战":match.index+1<stages?"下一站":"赛程";
    button(overlay,action,857,537,228,true);
    hot(409,537,204,92,[this]{garage();});
    hot(625,537,198,92,[this]{race(true);});
    hot(857,537,234,92,[this,won]{
        if(match.mode!=Tour || (won && match.index+1>=stages)){returnToEvent();return;}
        scout({Tour,match.index+(won?1:0)});
    });
}
