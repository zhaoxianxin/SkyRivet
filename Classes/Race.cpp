#include "GameUI.h"

void Game::start() {
    if(career.eligible(match))race(false);
}
void Game::race(bool repeat) {
    clear();
    replay=repeat;
    smokeClock=0;
    bool team=match.mode==Relay;
    int priority=(match.index+int(match.mode)+(team?series.round:0))&1;
    duel.reset(new Battle(player,enemy,team?series.carry:std::array<int,2>{{0,0}},
                          match.mode==Trial && driveOnly,priority));
    pending=0;
    countdown=1.5f;
    // Fit the same 20 m world to every phone. The outer gate edges are
    // at x=-52 and x=1332. Scale about the center of the running surface.
    const float zoom=Director::getInstance()->getWinSize().width/1384.f;
    auto frame=group(ui,640*(1-zoom),185*(1-zoom));
    frame->setScale(zoom);
    arena=group(frame);
    lastSpark=-1;
    art(arena,"track",640,715,1920);
    for(int i=0;i<2;++i) {
        gate[i]=art(arena,"gate",0,430,81);
        gate[i]->setFlippedX(i==1);
        liveRail[i]=art(arena,"rail",0,355,45,375);
        liveRail[i]->setFlippedX(i==1);
        liveRail[i]->setVisible(false);
        electric[i]=art(arena,"arc",0,351,68,364);
        arrows[i]=art(arena,"warning",0,303,115);
        for(auto node:{electric[i],arrows[i]}) {
            node->setVisible(false);
            node->setFlippedX(i==1);
        }
        pulsesSeen[i]=0;
        reverseTag[i]=text(arena,"倒车",i?1010:270,240,22,gold,.5,true);
        reverseTag[i]->enableShadow(Color4B(15,24,38,255),Size(2,-3),0);
        reverseTag[i]->setVisible(false);
        auto& c=duel->cars[i];
        cars[i]=vehicle(arena,c.spec,i,0,0,1);
        tether[i]=c.spec.gadget==magnet?art(arena,"beam",0,0,1,9):nullptr;
        if(tether[i])tether[i]->setOpacity(153);
        rays[i]=c.spec.weapon==laser?art(arena,"laser",0,0,1,30):nullptr;
        float x=i?1005:275;
        art(ui,"stats",x,92,480,118);
        string name=i?opponentName:team?"车库 "+to_string(series.order[series.home]+1):"我的战车";
        text(ui,name,x-210,69,25,i?coral:mint,0,true);
        health[i]=text(ui,"",x+205,68,23,white,1,true);
        slab(ui,x-210,98,420,18,navy);
        bars[i]=slab(ui,x-210,98,420,18,i?coral:mint);
        for(int j=1;j<10;j++)slab(ui,x-210+42*j,98,2,18,navy,90);
        int chip=c.spec.chip;
        effects[i]=nullptr;
        charge[i]=nullptr;
        if(chip || (i?player:enemy).chip==Jam) {
            float cx=x+(i?65:-65);
            art(ui,"flat",cx,178,298,63);
            charge[i]=art(ui,"chip"+to_string(chip),cx-107,174,43);
            effects[i]=text(ui,"",cx+19,174,19,tints[chip],.5,true);
        }
        if(team) {
            int active=i?series.away:series.home;
            for(int j=0;j<3;j++) {
                float px=x+(i?-1:1)*(114+39*j);
                slab(ui,px-16,159,32,20,navy);
                slab(ui,px-13,162,26,14,j<active?Color3B(68,78,105):j==active?gold:i?coral:mint);
            }
        }
    }
    art(ui,"flat",640,91,209,116);
    text(ui,replay?"回放":eventName,640,63,21,muted);
    clockText=text(ui,to_string(wallDelay),640,104,39,gold,.5,true);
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
    status=text(ui,replay?"战斗回放    /    不重复结算":"倒计时结束后缩场    /    先碰红墙出局",640,636,22,white);
    if(!replay && match.mode==Trial && driveOnly)status->setString("试车场   /   停用武器，测试推力和撞墙淘汰");
    if(team) {
        string progress="剩余战车    "+to_string(3-series.home)+"   :   "+to_string(3-series.away);
        status->setString(replay?"车队接力回放    /    "+progress:progress+"     ·     胜方耐久保留");
    }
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
void Game::showStatus(int side,const Car& car) {
    auto label=effects[side];
    if(!label)return;
    int chip=car.spec.chip;
    string value=chipNames[chip];
    if(car.jammed)value="受到干扰 · 暂停攻击";
    else if(chip==Surge)value+="   "+to_string(car.hits%3)+" / 3";
    else if(chip==Guard)value+=car.chipUses?"   已触发":"   待命";
    else if(chip==Rush)value+=car.chipUses?"   加速中":"   待命";
    else if(chip==Jam) {
        int left=std::max(0,car.readyAt-int(std::round(duel->time/dt)));
        value+=left?"   "+to_string((left+119)/120)+" 秒":"   就绪";
    }
    if(label->getString()!=value) {
        label->setString(value);
        label->setColor(car.jammed?coral:tints[chip]);
        charge[side]->setOpacity(car.jammed?120:255);
    }
}
void Game::refresh() {
    for(int i=0;i<2;i++) {
        auto& c=duel->cars[i];
        auto& v=cars[i];
        showStatus(i,c);
        gate[i]->setPositionX(i?1280-duel->inset*64+40:duel->inset*64-40);
        liveRail[i]->setPositionX(i?1280-duel->inset*64+15:duel->inset*64-15);
        liveRail[i]->setVisible(duel->closing());
        float inner=i?1280-duel->inset*64:duel->inset*64;
        float direction=i?-1.f:1.f;
        float wave=.5f+.5f*std::sin(duel->time*10);
        bool warning=duel->time>=wallDelay-3 && duel->winner<0;
        arrows[i]->setVisible(warning);
        arrows[i]->setPositionX(inner+direction*(87+26*wave));
        arrows[i]->setOpacity(uint8_t(94+113*wave));
        electric[i]->setVisible(duel->closing());
        electric[i]->setPositionX(inner+direction*7);
        electric[i]->setOpacity(uint8_t(134+111*wave));
        electric[i]->setFlippedY(int(duel->time*17)%2!=0);
        if(rays[i]) {
            auto start=pos(c.rayFrom), end=pos(c.rayTo);
            rays[i]->setVisible(c.rayLife>0);
            rays[i]->setScaleY((10.f+27.f*c.rayLife/.34f)/rays[i]->getContentSize().height);
            rays[i]->setPosition((start+end)*.5f);
            rays[i]->setScaleX(start.distance(end)/rays[i]->getContentSize().width);
            rays[i]->setRotation(-CC_RADIANS_TO_DEGREES((end-start).getAngle()));
            rays[i]->setOpacity(uint8_t(std::min(255.f,255*c.rayLife/.14f)));
            float charge=std::min(1.f,std::max(0.f,1.f-c.reload/1.38f));
            if(c.rayLife>0)charge=1;
            v.lens->setScale((14+35*charge)/v.lens->getContentSize().width);
            v.lens->setOpacity(uint8_t(65+190*charge));
        }
        if(c.spec.gadget==bumper) {
            float extension=c.flash>0?std::sin(c.flash*10.13f):0;
            v.device->setPositionX(c.spec.reach()*64+13+extension*19);
            v.device->setScaleX((62+extension*40)/v.device->getContentSize().width);
            v.device->setColor(c.springReady*dt>duel->time+.32f?muted:white);
            if(pulsesSeen[i]!=c.pulses) {
                pulsesSeen[i]=c.pulses;
                auto impactPos=pos(c.body->GetWorldPoint({c.face*(c.spec.reach()+.39f),-.32f}));
                auto effect=art(arena,"shock",impactPos.x,720-impactPos.y,68);
                effect->setColor(mint);
                effect->runAction(Sequence::create(Spawn::create(ScaleBy::create(.3f,3.3f),FadeOut::create(.33f),nullptr),RemoveSelf::create(),nullptr));
                auto tag=text(arena,"反弹",impactPos.x,720-impactPos.y-98,30,mint,.5,true);
                tag->enableShadow(Color4B(16,28,58,240),Size(3,-4),0);
                tag->runAction(Sequence::create(MoveBy::create(.31f,{0,28}),FadeOut::create(.18f),RemoveSelf::create(),nullptr));
                tone("clank.wav",.53f);
            }
        }
        reverseTag[i]->setVisible(c.reverse && duel->winner<0);
        reverseTag[i]->setPosition(std::max(95.f,std::min(1185.f,c.body->GetPosition().x*64)),pos(c.body->GetPosition()).y+120);
        if(v.aura)v.aura->setVisible((c.spec.gadget==1 && c.shield>0) || c.flash>0);
        if(tether[i]) {
            auto from=pos(c.body->GetWorldCenter()), to=pos(duel->cars[1-i].body->GetWorldCenter());
            float gap=to.distance(from);
            tether[i]->setVisible(c.flash>0 && gap>30 && duel->winner<0);
            tether[i]->setPosition((from+to)*.5f);
            tether[i]->setScaleX(gap/tether[i]->getContentSize().width);
            tether[i]->setRotation(-CC_RADIANS_TO_DEGREES((to-from).getAngle()));
        }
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
    for(auto s:shells)s->setVisible(false);
    size_t beamIndex=0,shellIndex=0;
    for(const auto& shot:duel->shots) {
        auto& pool=shot.arc?shells:tracers;
        size_t j=shot.arc?shellIndex++:beamIndex++;
        if(j==pool.size())pool.push_back(art(arena,shot.arc?"shell":"beam",0,0,shot.arc?54:71));
        pool[j]->setVisible(true);
        pool[j]->setPosition(pos(shot.point));
        pool[j]->setRotation(-CC_RADIANS_TO_DEGREES(std::atan2(shot.velocity.y,shot.velocity.x)));
    }
    int remaining=std::max(0,wallDelay-int(duel->time));
    string sec=duel->closing()?"缩场":two(remaining);
    if(clockText->getString()!=sec)clockText->setString(sec);
    if(remaining<=3 && !duel->closing()) {
        clockText->setColor(coral);
        status->setColor(gold);
        status->setString("即将缩场    /    远离两侧墙壁");
        float pulse=.5f+.5f*std::cos(duel->time*12.56f);
        for(auto wall:gate)wall->setColor(Color3B(255,110+int(145*pulse),90+int(165*pulse)));
    }
    if(duel->closing()) {
        int tick=int((duel->time-wallDelay)*8);
        if(tick!=lastSpark && duel->winner<0) {
            if(lastSpark<0) {
                tone("zap.wav",.86f);
                auto alarm=text(ui,"红墙启动",640,249,49,gold,.5,true);
                alarm->enableShadow(Color4B(150,39,22,255),Size(4,-5),0);
                alarm->runAction(Sequence::create(DelayTime::create(.54f),FadeOut::create(.32f),RemoveSelf::create(),nullptr));
            }
            lastSpark=tick;
            for(int i=0;i<2;i++)for(int j=0;j<3;j++) {
                float x=i?1280-duel->inset*64:duel->inset*64;
                auto spark=art(arena,"spark",x,527-(tick*17+j*53)%32,13+j*3);
                if(j==1)spark->setColor(coral);
                Vec2 fly{(i?-1.f:1.f)*(38+(tick*5+j*19)%49),float(45+(tick*7+j*41)%68)};
                spark->runAction(Sequence::create(Spawn::create(MoveBy::create(.37f,fly),
                    RotateBy::create(.37f,155),ScaleTo::create(.37f,0),nullptr),RemoveSelf::create(),nullptr));
            }
        }
        for(auto wall:gate)wall->setColor(Color3B(255,83,64));
        clockText->setColor(coral);
        status->setColor(gold);
        status->setString(duel->crushed>=0?(duel->crushed?"对手触墙爆碎":"我方触墙爆碎"):"红墙收缩中    /    先触墙者出局");
    }
}
void Game::impact(const Hit& hit) {
    auto p=pos(hit.point);
    int side=hit.side?1:-1;
    if(hit.chip) {
        bool defense=hit.chip==Guard || hit.chip==Rush;
        int owner=defense?hit.side:1-hit.side;
        auto src=pos(duel->cars[owner].body->GetPosition());
        auto tint=tints[hit.chip];
        auto pulse=art(arena,"shock",src.x,720-src.y,76);
        pulse->setColor(tint);
        pulse->runAction(Sequence::create(Spawn::create(ScaleBy::create(.4f,4.f),FadeOut::create(.42f),nullptr),
                                         RemoveSelf::create(),nullptr));
        float x=std::max(150.f,std::min(1130.f,src.x));
        auto tag=text(arena,chipNames[hit.chip],x,std::max(217.f,720-src.y-164),28,tint,.5,true);
        tag->enableShadow(Color4B(15,25,49,255),Size(3,-3),0);
        tag->runAction(Sequence::create(MoveBy::create(.4f,{0,22}),FadeOut::create(.32f),RemoveSelf::create(),nullptr));
        if(defense)return;
    }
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
    smokeClock-=delta;
    if(smokeClock<=0) {
        smokeClock=.105f;
        for(auto& c:duel->cars) {
            auto w=pos(c.wheels[0]->GetPosition());
            bool damaged=3*c.hp<c.spec.health();
            if(!damaged && (fabsf(c.body->GetLinearVelocity().x)<3.f || w.y>231))continue;
            if(damaged)w=pos(c.body->GetWorldPoint({-.75f*c.face,.4f}));
            auto puff=art(arena,"vapor",w.x-c.face*25,720-w.y+(damaged?0:18),damaged?37:24);
            if(damaged)puff->setColor(Color3B(82,71,93));
            puff->setOpacity(damaged?160:125);
            puff->runAction(Sequence::create(Spawn::create(MoveBy::create(.43f,{-c.face*48.f,damaged?66.f:13.f}),
                ScaleBy::create(.43f,1.9f),FadeOut::create(.43f),nullptr),RemoveSelf::create(),nullptr));
        }
    }
    pending+=delta*(fast?2:1);
    while(pending>=dt && duel->winner<0) {
        pending-=dt;
        duel->step();
        if(duel->fired)tone("zap.wav",.65f);
        for(auto point:duel->blasts) {
            auto p=pos(point);
            auto ring=art(arena,"shock",p.x,720-p.y,64);
            ring->setColor(gold);
            ring->runAction(Sequence::create(Spawn::create(ScaleBy::create(.32f,4.8f),
                FadeOut::create(.35f),nullptr),RemoveSelf::create(),nullptr));
        }
        for(const auto& h:duel->hits)impact(h);
    }
    refresh();
    if(duel->winner>=0) {
        settled=true;
        controlsOff();
        seriesWinner=duel->winner;
        if(match.mode==Relay)
            seriesWinner=series.advance(duel->winner,duel->cars[0].hp,duel->cars[1].hp,duel->cars[0].damage);
        if(!replay && seriesWinner>=0 && match.mode!=Trial) {
            prize=career.finish(match,seriesWinner);
            if(match.mode==Tour && duel->winner==0)stage=std::min(match.index+1,stages-1);
            save();
        }
        for(int i=0;i<2;i++)if(duel->cars[i].hp==0) {
            if(duel->crushed==i)breakApart(i);
            auto p=duel->cars[i].body->GetPosition();
            for(int j=0;j<16;j++) {
                auto spark=art(arena,"spark",64*p.x,535-64*p.y,62+j*3);
                if(j%3==0)spark->setColor(coral);
                auto d=Vec2::forAngle(.3927f*j)*(104+6*j);
                spark->runAction(Sequence::create(Spawn::create(
                    EaseSineOut::create(MoveBy::create(.48f,d)),ScaleTo::create(.5f,0),nullptr),
                    RemoveSelf::create(),nullptr));
            }
            if(duel->crushed!=i)cars[i].body->runAction(RotateBy::create(.46f,i?67:-67));
        }
        if(seriesWinner<0)relayBanner();
        else scheduleOnce([this](float){result();},duel->crushed>=0?1.22f:.58f,"podium");
    }
}
void Game::result() {
    if(match.mode==Relay){relayPodium();return;}
    bool won=duel->winner==0, draw=duel->winner==2;
    modal();
    string title=draw?"势均力敌":won?(prize.promoted?"联赛晋级":prize.first && match.mode==Tour && match.index==stages-1?"全线通关":"对战胜利"):"挑战失败";
    if(duel->crushed>=0)title=won?"对手触墙 · 获胜":"触墙爆碎 · 落败";
    text(overlay,replay?"回放结束  /  "+title:title,640,165,41,won?gold:white,.5,true);
    text(overlay,eventName+"   ·   "+opponentName+"   ·   "+StringUtils::format("%.1f 秒",duel->time),640,226,24,muted);
    auto& c=duel->cars[0];
    text(overlay,"命中 "+to_string(c.hits)+" 次      输出 "+to_string(c.damage)+"      剩余耐久 "+to_string(c.hp),640,287,25);
    string bonus="金币 +"+to_string(prize.coins);
    if(prize.crates)bonus+="     补给箱 +"+to_string(prize.crates);
    if(match.mode==Sprint)bonus+="     积分 "+signedNumber(prize.rating);
    if(match.mode==Trial)bonus="试车场不消耗资源，也不发放奖励";
    text(overlay,replay?"回放不重复发放奖励":bonus,640,353,30,gold,.5,true);
    string note=won?"奖励已存入车库":"调整前后轮径或武器高度再试试";
    if(!won && c.hits==0)note="未能命中，试试调整武器高度或改用远射";
    else if(!won && c.spec.gadget==0)note="还有空挂架，安装护盾可以抵挡首轮伤害";
    else if(!won && c.spec.chip==Empty)note="试试装上应急力场芯片，低耐久时获得护盾";
    else if(c.spec.chip)note=string(chipNames[c.spec.chip])+" 触发 "+to_string(c.chipUses)+" 次    ·    "+note;
    if(match.mode==Sprint)note="连胜 "+to_string(career.streak)+"   /   积分 "+to_string(career.rating)+"   /   补给 "+to_string(career.meter)+" / 2";
    if(prize.first && match.mode==Tour && match.index<10) {
        const char* reward[]={"攀岩轮","双管速射 · 弹簧轮","维修舱","掀翻铲","弧光榴炮",
                              career.relayWins<3?"双鳍艇 · 极限超频":"双鳍艇","牵引磁环","平衡陀螺","螺旋钻","跃升气囊"};
        note=string("巡回赛解锁  ")+reward[match.index];
    }
    if(prize.promoted)note=career.division==divisions?"已获得云轨总冠军":string("已晋级 · ")+leagues[career.division];
    if(match.mode==Trial)note=driveOnly?"推力测试    /    主武器停用":"实战测试    /    可回车库调整两台车的配置";
    if(duel->crushed>=0 && (!prize.first || !won))note=won?"对手先碰到红墙，护盾无法阻挡爆炸":"先碰到红墙出局，试试抓地更强的轮组";
    text(overlay,note,640,424,23,mint);
    button(overlay,"回车库",409,537,200);
    button(overlay,"回放",625,537,196);
    string action=match.mode==Sprint?"下一场":match.mode==Cup?"联赛":!won?"再战":match.index+1<stages?"下一站":"赛程";
    if(match.mode==Trial)action="再试车";
    button(overlay,action,857,537,228,true);
    hot(409,537,204,92,[this]{garage();});
    hot(625,537,198,92,[this]{race(true);});
    hot(857,537,234,92,[this,won]{
        if(match.mode!=Tour || (won && match.index+1>=stages)){returnToEvent();return;}
        scout({Tour,match.index+(won?1:0)});
    });
}

// Scatter the car's own painted panels, weapon and wheels. Keep the Box2D
// world frozen after contact so the presentation cannot change the result.
void Game::breakApart(int side) {
    auto& v=cars[side];
    auto p=v.body->getPosition();
    float inward=p.x<640?1.f:-1.f;
    tone("clank.wav",.97f);
    auto fling=[&](Sprite* bit,int i) {
        float dx=inward*(78+((i*83)%291)), height=103+(i*59)%227;
        ccBezierConfig arc;
        arc.controlPoint_1={dx*.33f,height};
        arc.controlPoint_2={dx*.66f,height-15};
        arc.endPosition={dx,-170.f-float(i%4)*40.f};
        float t=.72f+.07f*(i%4);
        bit->runAction(Sequence::create(Spawn::create(BezierBy::create(t,arc),
            RotateBy::create(t,(i%2?1.f:-1.f)*(210+i*32)),
            Sequence::create(DelayTime::create(t*.61f),FadeOut::create(t*.39f),nullptr),nullptr),
            RemoveSelf::create(),nullptr));
    };
    auto tex=Director::getInstance()->getTextureCache()->addImage(bodyName(duel->cars[side].spec,side)+".png");
    auto size=tex->getContentSize();
    for(int j=0;j<12;j++) {
        int x=j%4,y=j/4;
        auto bit=Sprite::createWithTexture(tex,{x*size.width/4,y*size.height/3,size.width/4,size.height/3});
        arena->addChild(bit);
        bit->setPosition(p.x+(side?-1:1)*(x-1.5f)*64,p.y+(1-y)*66);
        bit->setFlippedX(side==1);
        bit->setScale(256/size.width);
        fling(bit,j);
    }
    auto tool=art(arena,"tool"+to_string(duel->cars[side].spec.weapon),p.x,720-p.y,96);
    tool->setFlippedX(side==1);
    fling(tool,12);
    for(int j=0;j<2;j++)fling(v.wheels[j],13+j);
    v.shadow->setVisible(false);
    v.body->setVisible(false);
    auto blast=art(arena,"shock",p.x,720-p.y,95);
    blast->runAction(Sequence::create(Spawn::create(ScaleBy::create(.36f,5),FadeOut::create(.38f),nullptr),RemoveSelf::create(),nullptr));
    auto callout=text(ui,side?"对手触墙爆碎":"我方触墙爆碎",640,284,49,side?gold:coral,.5,true);
    callout->enableShadow(Color4B(16,21,48,255),Size(4,-5),0);
    callout->runAction(Sequence::create(DelayTime::create(.65f),FadeOut::create(.34f),RemoveSelf::create(),nullptr));
}
