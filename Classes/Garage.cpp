#include "GameUI.h"

void Game::preview(Build b) {
    art(ui,"stand",350,428,650);
    float scale=1.78f, ground=417;
    float h0=b.radius(0)*64, h1=b.radius(1)*64;
    float y=ground-(34+(h0+h1)*.5f)*scale;
    auto v=vehicle(ui,b,0,307,y,scale);
    v.shadow->setPositionY(720-ground);
    v.wheels[0]->setPositionY(720-ground+h0*scale);
    v.wheels[1]->setPositionY(720-ground+h1*scale);
    float pitch=std::atan2(h1-h0,128*(b.width()-.48f));
    v.body->setRotation(-CC_RADIANS_TO_DEGREES(pitch));
    v.body->runAction(RepeatForever::create(Sequence::create(
        EaseSineInOut::create(MoveBy::create(.85f,{0,4})),
        EaseSineInOut::create(MoveBy::create(.85f,{0,-4})),nullptr)));
    art(ui,"stats",350,533,604,102);
    string stats[]={to_string(b.health()),to_string(b.damage()),StringUtils::format("%.1f",b.speed())};
    const char* captions[]={"耐久","单次伤害","速度"};
    for(int i=0;i<3;i++) {
        float x=150+i*200;
        if(i)slab(ui,x-100,500,2,56,muted,65);
        text(ui,captions[i],x,511,20,muted);
        text(ui,stats[i],x,547,33,i==1?gold:mint,.5,true);
    }
}

void Game::garage() {
    theme=3;
    clear();
    auto b=career.equipped();
    art(ui,"stats",183,66,285,92);
    art(ui,"mark",88,64,76);
    auto logo=text(ui,"云轨擂台",134,54,42,white,0,true);
    logo->setSkewX(10);
    logo->enableShadow(Color4B(15,36,66,235),Size(4,-6),0);
    text(ui,"S K Y R I V E T",140,90,16,gold,0,true);
    for(int i=0;i<3;++i) {
        float x=391+106*i;
        bool on=i==career.active;
        art(ui,on?"go":"flat",x,66,101,66);
        text(ui,"车库 "+to_string(i+1),x,62,21,on?navy:white,.5,true);
        hot(x,66,104,82,[this,i]{career.active=i;save();garage();});
    }
    art(ui,career.crates?"selected":"flat",785,66,198,67);
    art(ui,"crate",731,60,55);
    text(ui,"补给 "+to_string(career.crates),812,61,23,white,.5,true);
    hot(785,66,196,78,[this]{supply();});
    art(ui,"flat",980,66,177,67);
    art(ui,"coin",933,61,38);
    text(ui,to_string(career.coins),1004,61,25,gold,.5,true);
    art(ui,"mini",1116,66,75,67);
    text(ui,sound?"音效":"静音",1116,61,20,sound?mint:muted);
    hot(1116,66,82,76,[this]{sound=!sound;save();garage();});
    art(ui,"mini",1201,66,75,67);
    text(ui,"?",1201,61,33,white,.5,true);
    hot(1201,66,81,77,[this]{help();});
    preview(b);

    art(ui,"board",963,352,553,474);
    text(ui,"装配台",725,161,30,white,0,true);
    art(ui,"selected",906,164,145,59);
    text(ui,"试车场",906,159,22,mint,.5,true);
    hot(906,164,147,61,[this]{trialBay=(career.active+1)%3;trial();});
    art(ui,"bolt",996,160,32);
    text(ui,"功率  "+to_string(b.load())+" / "+to_string(b.capacity()),1196,161,23,gold,1,true);
    for(int i=0;i<5;i++) {
        auto slot=Slot(i);
        int id=partId(slot,b.pick(slot));
        float y=226+i*71;
        art(ui,"tile",963,y,506,72);
        icon(ui,id,764,y-4,47);
        text(ui,slots[i],819,y-5,21,muted,0);
        text(ui,titleOf(id),891,y-6,25,white,0,true);
        string detail;
        if(i==Gun) detail=mounts[b.mount];
        else if(id>=0)detail="Lv."+to_string(career.ranks[id]+1);
        else detail="选装";
        text(ui,detail,1134,y-5,20,mint,1);
        art(ui,"arrow",1178,y-4,20);
        hot(963,y,504,70,[this,slot]{edit(slot);});
    }
    hot(304,237,245,147,[this]{edit(Hull);});
    hot(550,308,153,156,[this]{edit(Gun);});
    hot(192,369,126,132,[this]{edit(Rear);});
    hot(424,369,126,132,[this]{edit(Front);});
    hot(128,253,108,97,[this]{edit(ModuleSlot);});
    art(ui,"flat",139,151,187,72);
    art(ui,"chip"+to_string(b.chip),83,146,44);
    text(ui,b.chip?chipNames[b.chip]:"战术芯片",162,146,22,b.chip?tints[b.chip]:mint,.5,true);
    hot(139,151,188,78,[this]{chips();});
    art(ui,"selected",538,151,221,73);
    art(ui,"relay",478,147,56);
    text(ui,"车队接力",565,146,23,gold,.5,true);
    hot(538,151,226,77,[this]{swapping=-1;relay();});
    art(ui,"flat",173,641,248,92);
    art(ui,"bolt",94,636,43);
    text(ui,"核心  Lv."+to_string(career.core+1),195,619,23,white,.5,true);
    text(ui,career.core==10?"已满级":"升级  "+to_string(career.price())+" 金币",195,653,19,gold);
    hot(173,641,244,96,[this]{
        if(career.core==10){toast("核心已满级");return;}
        if(!career.upgrade()){toast("金币不足，参加对战可获得金币");return;}
        save();garage();toast("核心升级成功，三套战车同步强化");
    });
    art(ui,"flat",415,641,213,92);
    art(ui,"wrench",359,636,48);
    text(ui,"工坊",451,635,28);
    hot(415,641,213,96,[this]{workshop(career.rig().gunId());});
    art(ui,"flat",635,641,207,92);
    art(ui,"cup",584,635,47);
    text(ui,"联赛",668,635,28);
    hot(635,641,207,96,[this]{cup();});
    button(ui,"快速对战",855,641,207);
    hot(855,641,207,94,[this]{scout({Sprint,career.sprintSeed});});
    art(ui,"go",1105,641,267,92);
    text(ui,"巡回赛  "+two(stage+1),1084,635,29,navy,.5,true);
    art(ui,"double",1198,636,36);
    hot(1105,641,267,96,[this]{map();});
}

void Game::edit(Slot s) {
    clear();
    auto b=career.equipped();
    button(ui,"返回车库",164,73,220);
    hot(164,73,226,88,[this]{garage();});
    text(ui,string("更换")+slots[s],463,66,38,white,.5,true)->enableShadow(Color4B(15,36,66,225),Size(3,-4),0);
    preview(b);
    bool dense=choices(s)>6;
    art(ui,"board",960,dense?359:347,554,dense?679:609);
    text(ui,"可用零件",722,dense?68:91,30,white,0,true);
    text(ui,"功率  "+to_string(b.load())+" / "+to_string(b.capacity()),1198,dense?68:91,23,gold,1);
    for(int j=0;j<choices(s);++j) {
        float row=dense?71:91;
        float y=(dense?136:166)+j*row;
        int id=partId(s,j);
        Build candidate=b;
        candidate.set(s,j);
        candidate=career.rated(candidate);
        bool chosen=b.pick(s)==j;
        bool locked=id>=0 && !career.available(id);
        bool over=candidate.load()>candidate.capacity();
        art(ui,chosen?"selected":"tile",960,y,494,row);
        icon(ui,id,769,y-4,dense?49:60);
        text(ui,titleOf(id),836,y-18,dense?22:25,white,0,true);
        string detail=locked?"巡回赛第 "+to_string(unlockAt(id))+" 站后解锁":
            over?"功率不足，先卸辅助装置":id<0?"卸下辅助装置":hints[id];
        if(!locked && !over && !chosen) {
            int armor=candidate.health()-b.health(), attack=candidate.damage()-b.damage();
            if(s==Gun)detail+="   ·   单次伤害 "+signedNumber(attack);
            else if(s==Hull || s==Rear || s==Front) {
                detail+="   耐久 "+signedNumber(armor);
                if(s==Hull)detail+="   伤害 "+signedNumber(attack);
                else detail+=StringUtils::format("   速度 %+.1f",candidate.speed()-b.speed());
            }
        }
        text(ui,detail,836,y+10,18,locked||over?coral:muted,0);
        text(ui,chosen?"已装":locked?"锁定":watts(id)?to_string(watts(id))+" W":"装配",
             1181,y-20,21,chosen?mint:gold,1,true);
        hot(960,y,494,row-1,[this,s,j,locked,over]{
            if(locked){toast("也可通过补给箱或工坊合成解锁");return;}
            if(over){toast("超过功率上限，请先更换底盘或卸下辅助装置");return;}
            if(career.equip(s,j)){save();garage();}
        },locked||over?-2:id);
    }
    if(s==Gun) {
        art(ui,"stats",102,640,99,71);
        text(ui,"挂点",102,637,23,white);
        for(int i=0;i<3;i++){
            float x=236+i*161;
            art(ui,b.mount==i?"go":"flat",x,641,152,76);
            text(ui,mounts[i],x,636,23,b.mount==i?navy:white);
            hot(x,641,155,85,[this,i]{career.rig().mount=i;save();edit(Gun);});
        }
    } else {
        art(ui,"stats",350,638,600,79);
        text(ui,"点选零件，或将零件拖到战车上安装",350,633,23,white);
        if(s==Hull)text(ui,"底盘决定功率、轴距和基础耐久",960,580,22,mint);
    }
}

void Game::workshop(int id) {
    clear();
    art(ui,"locker",640,356,1198,640);
    text(ui,"零件工坊",94,98,36,white,0,true);
    art(ui,"coin",480,96,39);
    text(ui,to_string(career.coins),513,97,24,gold,0,true);
    text(ui,"零件粉末  "+to_string(career.scrap),779,97,24,mint);
    button(ui,"返回车库",1087,102,210);
    hot(1087,102,220,88,[this]{garage();});
    for(int i=0;i<partCount;i++) {
        float x=137+(i%6)*113,y=205+(i/6)*113;
        art(ui,i==id?"pick":"part",x,y,111,113);
        icon(ui,i,x,y-21,46);
        text(ui,titles[i],x,y+11,19,white,.5,true);
        text(ui,career.available(i)?"Lv."+to_string(career.ranks[i]+1)+"   ×"+to_string(career.copies[i]):"未解锁",
             x,y+34,17,career.available(i)?mint:muted);
        hot(x,y,111,111,[this,i]{workshop(i);});
    }
    art(ui,"flat",345,100,142,70);
    art(ui,"crate",310,95,47);
    text(ui,"×"+to_string(career.crates),365,95,21,gold);
    hot(345,100,147,76,[this]{supply();});
    text(ui,"每回收 1 张蓝图获得 1 份粉末，2 份可合成任意蓝图",416,618,21,muted);
    art(ui,"board",984,391,423,487);
    icon(ui,id,984,225,91);
    text(ui,titleOf(id)+"   Lv."+to_string(career.ranks[id]+1),984,307,28,white,.5,true);
    int n=career.ranks[id]+1;
    string benefit=id<3 || id==19?"耐久 +8":id<6 || id==17 || id==18?"单轮耐久 +3":(id<11 || id==mortarId || id==20 || id==22)?"伤害 +"+to_string(id==9 || id==22?1:id==7?4:id==20?6:2):
        id==21?"反弹速度 +1.25":id==23?"起跳速度 +0.5":
        id==11?"护盾 +6":id==12?"推力 +5":id==15?"牵引力 +4":id==16?"回正力矩 +9":"修复 +3";
    text(ui,n>maxRank?"强化已满级":"融合强化    "+benefit,984,353,22,mint);
    text(ui,"蓝图  "+to_string(career.copies[id])+" / "+to_string(n),984,399,22,muted);
    button(ui,n>maxRank?"已满级":"融合  "+to_string(n*30)+" 金币",984,475,355,true);
    hot(984,475,360,86,[this,id]{
        if(career.ranks[id]>=maxRank){toast("该零件已满级");return;}
        if(!career.fuse(id)){toast("蓝图或金币不足");return;}
        save();workshop(id);toast("强化成功，同类零件已同步升级");
    });
    for(int i=0;i<2;i++){
        float x=893+i*183;
        art(ui,"flat",x,564,175,76);
        text(ui,i?"合成蓝图":"回收 1 张",x,559,22);
        hot(x,564,174,78,[this,id,i]{
            if(!(i?career.forge(id):career.recycle(id))){
                toast(i?"需要 2 份粉末，满级零件不可合成":"没有可回收的多余蓝图");return;
            }
            save();workshop(id);
        });
    }
}
void Game::supply(bool reveal) {
    clear();
    art(ui,"locker",640,357,1008,562);
    text(ui,reveal?"获得零件蓝图":"空投补给",640,149,39,gold,.5,true);
    if(reveal && career.crates) {
        auto items=career.open();
        save();
        for(int i=0;i<3;i++) {
            int id=items[i];
            auto card=group(ui,391+i*249,720-315);
            art(card,"pick",0,720,214,222);
            icon(card,id,0,688,98);
            text(card,titleOf(id)+"  ×1",0,768,24,white,.5,true);
            card->setScale(.01f);
            card->runAction(Sequence::create(DelayTime::create(i*.09f),EaseBackOut::create(ScaleTo::create(.28f,1)),nullptr));
        }
        bool justUnlocked=career.opened==3 && career.relayWins==0;
        text(ui,justUnlocked?"累计开箱 3 次，已解锁静电脉冲芯片":"已存入工坊，可用于融合或回收",640,463,23,mint);
    } else {
        art(ui,"crate",640,288,216);
        text(ui,"库存 "+to_string(career.crates)+" 箱     ·     快速对战胜场 "+to_string(career.meter)+" / 2",640,419,25,mint);
        text(ui,"巡回赛首胜、快速对战每两胜或联赛晋级可获得补给",640,465,23,muted);
    }
    button(ui,"返回车库",394,551,211);
    hot(394,551,216,92,[this]{garage();});
    button(ui,"去工坊",631,551,207);
    hot(631,551,213,92,[this]{workshop(career.rig().gunId());});
    button(ui,career.crates?"开箱 ×"+to_string(career.crates):"快速对战",881,551,242,true);
    hot(881,551,246,92,[this]{if(career.crates)supply(true);else scout({Sprint,career.sprintSeed});});
}
void Game::help() {
    modal();
    text(overlay,"车手指南",640,159,38,gold,.5,true);
    const char* lines[]={"点选装配台的零件，可拖到车上或直接点选安装。","大小轮混装会改变倾角，武器支持调节挂点高度。","武器和辅助装置共用底盘功率，装置自动触发。","越车碰墙后倒车。20 秒后墙变红，先触墙出局。","开箱收集蓝图，在工坊融合、回收或合成零件。","三车可各装一枚芯片，接力赛胜车保留耐久。"};
    for(int i=0;i<6;i++)text(overlay,lines[i],640,226+i*43,24);
    button(overlay,"明白了",640,543,250,true);
    hot(640,543,257,95,[this]{dismiss();});
}

void Game::chips() {
    theme=3;
    clear();
    auto b=career.equipped();
    button(ui,"返回车库",164,73,220);
    hot(164,73,224,88,[this]{garage();});
    art(ui,"stats",475,73,358,82);
    text(ui,"车库 "+to_string(career.active+1)+"    /    战术芯片",475,69,26,white,.5,true);
    preview(b);
    art(ui,"board",952,360,586,658);
    text(ui,"独立插槽",704,88,30,white,0,true);
    text(ui,"不占用底盘功率",1200,87,21,mint,1);
    for(int j=1;j<ChipCount;j++) {
        float y=185+(j-1)*127;
        bool on=b.chip==j, ready=career.unlocked(j);
        art(ui,on?"selected":"tile",952,y,535,125);
        auto piece=art(ui,"chip"+to_string(j),748,y-4,75);
        if(!ready)piece->setOpacity(135);
        text(ui,chipNames[j],806,y-28,26,tints[j],0,true);
        text(ui,on?"已装配":ready?"装配":"锁定",1180,y-28,21,on?mint:ready?gold:muted,1,true);
        text(ui,chipHelp[j],806,y+9,18,white,0);
        if(!ready)text(ui,chipLocks[j],806,y+36,18,gold,0);
        hot(952,y,536,124,[this,j]{
            if(!career.install(j)){toast(chipLocks[j]);return;}
            save();garage();toast(string("已装配  ")+chipNames[j]);
        });
    }
    text(ui,"每辆车可独立选择一枚芯片",952,644,21,muted);
    if(b.chip) {
        button(ui,"卸下芯片",350,637,264);
        hot(350,637,270,90,[this]{career.install(Empty);save();chips();});
    } else {
        art(ui,"stats",350,637,546,76);
        text(ui,"选一枚芯片，战斗中满足条件就会触发",350,633,22,white);
    }
}
