#include "GameUI.h"
#include "audio/include/AudioEngine.h"

bool Game::init() {
    if(!Scene::init())return false;
    auto d=UserDefault::getInstance();
    sound=d->getBoolForKey("sfx",true);
    if(!career.restore(d->getStringForKey("careerV2",""))) {
        auto get=[&](const char* key,int hi){return bounded(d->getIntegerForKey(key,0),hi);};
        career.rig()={get("hull",2),get("tires",2),get("weapon",2),0};
        career.core=get("level",10);
        career.cleared=get("cleared",stages);
        career.coins=get("coins",99999999);
        career.wins=get("wins",99999999);
        save();
    }
    stage=std::min(stages-1,career.cleared);
    auto listener=EventListenerTouchOneByOne::create();
    listener->setSwallowTouches(true);
    listener->onTouchBegan=[this](Touch* t,Event*) {
        if(pointer!=-1)return false;
        down=ui->convertToNodeSpace(t->getLocation());
        for(int i=int(controls.size())-1;i>=0;--i) {
            if(!controls[i].rect.containsPoint(down))continue;
            pressed=i; pointer=t->getID();
            return true;
        }
        return false;
    };
    listener->onTouchMoved=[this](Touch* t,Event*) {
        if(t->getID()!=pointer || pressed<0 || controls[pressed].dragId<0)return;
        auto p=ui->convertToNodeSpace(t->getLocation());
        if(!ghost && p.distance(down)>14) {
            ghost=icon(ui,controls[pressed].dragId,0,0,106);
            ghost->setOpacity(219);
        }
        if(ghost)ghost->setPosition(p);
    };
    listener->onTouchCancelled=[this](Touch* t,Event*) {
        if(t->getID()!=pointer)return;
        if(ghost)ghost->removeFromParent();
        ghost=nullptr; pressed=pointer=-1;
    };
    listener->onTouchEnded=[this](Touch* t,Event*) {
        if(t->getID()!=pointer || pressed<0)return;
        auto item=controls[pressed];
        auto p=ui->convertToNodeSpace(t->getLocation());
        bool trigger=ghost?Rect(42,240,620,370).containsPoint(p):item.rect.containsPoint(p);
        if(ghost)ghost->removeFromParent();
        ghost=nullptr; pressed=pointer=-1;
        if(trigger){tone("lock.wav",.48f);item.action();}
    };
    _eventDispatcher->addEventListenerWithSceneGraphPriority(listener,this);
    for(auto file:{"lock.wav","clank.wav","zap.wav"})AudioEngine::preload(file);
    garage();
    scheduleUpdate();
    return true;
}

void Game::save() {
    auto d=UserDefault::getInstance();
    d->setStringForKey("careerV2",career.encode());
    d->setBoolForKey("sfx",sound);
    d->flush();
}
void Game::tone(const char* file,float volume) {
    if(sound)AudioEngine::play2d(file,false,volume);
}
void Game::hot(float x,float y,float w,float h,std::function<void()> fn,int dragId) {
    controls.push_back({Rect(x-w/2,720-y-h/2,w,h),std::move(fn),dragId});
}
void Game::controlsOff() {
    pressed=pointer=-1;
    if(ghost)ghost->removeFromParent();
    ghost=nullptr;
    controls.clear();
}
void Game::toast(const string& msg) {
    if(notice)notice->removeFromParent();
    notice=group(ui,640,370);
    art(notice,"stats",0,720,610,84);
    text(notice,msg,0,715,24,gold,.5,true);
    notice->runAction(Sequence::create(DelayTime::create(1.35f),Hide::create(),nullptr));
}
void Game::clear() {
    controlsOff();
    underlying.clear();
    tracers.clear();
    shells.clear();
    duel.reset();
    removeAllChildren();
    notice=overlay=nullptr;
    paused=settled=fast=false;
    auto size=Director::getInstance()->getWinSize();
    ui=group(this,(size.width-1280)/2,(size.height-720)/2);
    background();
}
void Game::background() {
    auto size=Director::getInstance()->getWinSize();
    if(theme==3 || theme==4) {
        auto backdrop=art(ui,theme==3?"hangar":"stadium",640,360,size.width);
        auto dims=backdrop->getContentSize();
        backdrop->setScale(std::max(size.width/dims.width,size.height/dims.height));
        return;
    }
    art(ui,theme?"arena"+to_string(theme):"sky",640,360,std::max({1920.f,size.width,size.height*16/9}));
    auto air=art(ui,"blimp",81,203,137);
    air->runAction(RepeatForever::create(Sequence::create(
        EaseSineInOut::create(MoveBy::create(8,{39,13})),
        EaseSineInOut::create(MoveBy::create(8,{-39,-13})),nullptr)));
}
Game::Vehicle Game::vehicle(Node* p,Build b,int side,float x,float y,float scale) {
    Vehicle v{};
    v.shadow=art(p,"shadow",x,y+63*scale,245*scale,22*scale);
    v.shadow->setOpacity(112);
    v.body=group(p,x,720-y);
    v.body->setScale(side?-scale:scale,scale);
    art(v.body,bodyName(b,side),0,720,256);
    if(b.chip)art(v.body,"chip"+to_string(b.chip),-3,716,37);
    float reach=b.reach()*64, row=720-64*b.height();
    slab(v.body,reach-68,row-13,68,26,navy);
    slab(v.body,reach-66,row-8,67,11,muted);
    v.tool=art(v.body,"tool"+to_string(b.weapon),reach,row,96);
    if(!b.weapon)v.tool->runAction(RepeatForever::create(RotateBy::create(.82f,360)));
    if(b.weapon==laser) {
        v.lens=art(v.body,"spark",reach+29,row,29);
        v.lens->setColor(Color3B(255,117,183));
        v.lens->setOpacity(185);
    }
    if(b.gadget) {
        bool pad=b.gadget==bumper;
        v.device=art(v.body,"mod"+to_string(b.gadget),pad?reach+13:-b.width()*64+7,
                     pad?746:b.gadget==hopper?737:685,pad?62:53);
        v.aura=art(v.body,b.gadget==1?"shield":b.gadget==2?"flame":b.gadget==gyro?"shock":"spark",
                   pad?reach+34:b.gadget==2?-b.width()*64-56:6,pad?747:b.gadget==2?685:709,b.gadget==1?310:94);
        v.aura->setVisible(false);
    }
    for(int j=0;j<2;++j)
        v.wheels[j]=art(p,"tire"+to_string(j?b.front:b.tires),x+(side?-1:1)*(j?1:-1)*(b.width()-.48f)*64*scale,
                        y+34*scale,b.radius(j)*136*scale);
    return v;
}
void Game::modal() {
    underlying.swap(controls);
    overlay=group(ui);
    slab(overlay,-1000,-800,3280,2320,navy,181);
    art(overlay,"dialog",640,360,770,534);
}
void Game::dismiss() {
    overlay->removeFromParent();
    overlay=nullptr;
    controlsOff();
    controls.swap(underlying);
    paused=false;
}
