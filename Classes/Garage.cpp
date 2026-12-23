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
    theme=0;
    clear();
    auto b=career.equipped();
    art(ui,"mark",84,65,83);
    auto logo=text(ui,"云轨擂台",134,54,42,white,0,true);
    logo->setSkewX(10);
    logo->enableShadow(Color4B(15,36,66,235),Size(4,-6),0);
    text(ui,"S K Y R I V E T",140,94,17,navy,0,true);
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
    hot(415,641,213,96,[this]{workshop(6+career.rig().weapon);});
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
    art(ui,"board",960,347,554,609);
    text(ui,"可用零件",722,91,30,white,0,true);
    text(ui,"功率  "+to_string(b.load())+" / "+to_string(b.capacity()),1198,91,23,gold,1);
    for(int j=0;j<choices(s);++j) {
        float y=166+j*91;
        int id=partId(s,j);
        Build candidate=b;
        candidate.set(s,j);
        bool chosen=b.pick(s)==j;
        bool locked=id>=0 && !career.available(id);
        bool over=candidate.load()>candidate.capacity();
        art(ui,chosen?"selected":"tile",960,y,494,91);
        icon(ui,id,769,y-4,60);
        text(ui,titleOf(id),836,y-20,25,white,0,true);
        string detail=locked?"巡回赛第 "+to_string(unlockAt(id))+" 站后解锁":
            over?"功率不足，先卸辅助装置":id<0?"卸下辅助装置":hints[id];
        text(ui,detail,836,y+11,19,locked||over?coral:muted,0);
        text(ui,chosen?"已装":locked?"锁定":watts(id)?to_string(watts(id))+" W":"装配",
             1181,y-20,21,chosen?mint:gold,1,true);
        hot(960,y,494,89,[this,s,j,locked,over]{
            if(locked){toast("也可通过补给箱或工坊合成解锁");return;}
            if(over){toast("超过功率上限，请先更换底盘或卸下辅助装置");return;}
            if(career.equip(s,j)){save();garage();}
        },locked||over?-2:id);
    }
    if(s==Gun) {
        text(ui,"挂点",101,638,23,white);
        for(int i=0;i<3;i++){
            float x=236+i*161;
            art(ui,b.mount==i?"go":"flat",x,641,152,76);
            text(ui,mounts[i],x,636,23,b.mount==i?navy:white);
            hot(x,641,155,85,[this,i]{career.rig().mount=i;save();edit(Gun);});
        }
    } else {
        art(ui,"stats",350,638,600,79);
        text(ui,"点选零件，或将零件拖到战车上安装",350,633,23,white);
        text(ui,s==ModuleSlot?"辅助装置在战斗中自动触发":"轮径差会改变车身倾角和攻击高度",960,580,22,mint);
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
        float x=148+(i%5)*135,y=222+(i/5)*150;
        art(ui,i==id?"pick":"part",x,y,130,148);
        icon(ui,i,x,y-26,61);
        text(ui,titles[i],x,y+17,20,white,.5,true);
        text(ui,career.available(i)?"Lv."+to_string(career.ranks[i]+1)+"   ×"+to_string(career.copies[i]):"未解锁",
             x,y+46,18,career.available(i)?mint:muted);
        hot(x,y,131,146,[this,i]{workshop(i);});
    }
    art(ui,"part",688,522,130,148);
    art(ui,"crate",688,503,83);
    text(ui,"补给 ×"+to_string(career.crates),688,560,20,gold);
    hot(688,522,130,148,[this]{supply();});
    text(ui,"每回收 1 张蓝图获得 1 份粉末，2 份可合成任意蓝图",416,618,21,muted);
    art(ui,"board",984,391,423,487);
    icon(ui,id,984,225,91);
    text(ui,titleOf(id)+"   Lv."+to_string(career.ranks[id]+1),984,307,28,white,.5,true);
    int n=career.ranks[id]+1;
    string benefit=id<3?"耐久 +8":id<6?"单轮耐久 +3":id<11?"伤害 +"+to_string(id==9?1:id==7?4:2):
        id==11?"护盾 +6":id==12?"推力 +5":"修复 +3";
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
        text(ui,"已存入工坊，可用于融合或回收",640,463,23,mint);
    } else {
        art(ui,"crate",640,288,216);
        text(ui,"库存 "+to_string(career.crates)+" 箱     ·     快速对战胜场 "+to_string(career.meter)+" / 2",640,419,25,mint);
        text(ui,"巡回赛首胜、快速对战每两胜或联赛晋级可获得补给",640,465,23,muted);
    }
    button(ui,"返回车库",394,551,211);
    hot(394,551,216,92,[this]{garage();});
    button(ui,"去工坊",631,551,207);
    hot(631,551,213,92,[this]{workshop(6+career.rig().weapon);});
    button(ui,career.crates?"开箱 ×"+to_string(career.crates):"快速对战",881,551,242,true);
    hot(881,551,246,92,[this]{if(career.crates)supply(true);else scout({Sprint,career.sprintSeed});});
}
void Game::help() {
    modal();
    text(overlay,"车手指南",640,159,38,gold,.5,true);
    const char* lines[]={"点选装配台的零件，可拖到车上或直接点选安装。","大小轮混装会改变倾角，武器支持调节挂点高度。","武器和辅助装置共用底盘功率，装置自动触发。","对战 12 秒后轨道收窄，伤害翻倍，20 秒比耐久。","开箱收集蓝图，在工坊融合、回收或合成零件。","三套车库自动保存，核心和零件等级共享。"};
    for(int i=0;i<6;i++)text(overlay,lines[i],640,226+i*43,24);
    button(overlay,"明白了",640,543,250,true);
    hot(640,543,257,95,[this]{dismiss();});
}
