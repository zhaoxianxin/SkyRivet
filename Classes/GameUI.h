#pragma once
#include "Game.h"
#include <algorithm>
#include <cmath>
using namespace cocos2d;
using namespace sky;
using std::string;
using std::to_string;

namespace {
const Color3B white(255,249,228), muted(181,210,230), gold(255,205,78),
              mint(101,252,224), coral(255,132,98), navy(20,33,58);
const char* const titles[]={"巡航艇","飞梭","重装堡垒","全地形轮","竞速轮","重型轮",
    "旋风锯","冲击锤","脉冲炮","双管速射","掀翻铲","偏转护盾","矢量喷口","维修舱","弧光榴炮","牵引磁环","平衡陀螺","攀岩轮","弹簧轮","双鳍艇","棱镜激光","反弹方块","螺旋钻","跃升气囊"};
const char* const hints[]={"均衡型 · 11 功率","轻量化 · 9 功率","高耐久 · 13 功率",
    "稳定抓地","小轮高速","大轮增重","持续切割","重击弹飞","远程单发","快速弹幕","贴地挑飞",
    "吸收首轮伤害","每 3 秒加速","每 3 秒修复","抛射爆破","每 2.8 秒拉近对手","持续抵抗翻转","高扭矩抓地","柔性弹跳","长轴距 · 12 功率","蓄能直射","接触弹开对手，冷却 2.1 秒","持续钻进","近身时起跳一次"};
const char* const slots[]={"底盘","后轮","前轮","武器","辅助"};
const char* const chipNames[]={"空插槽","连击电容","应急力场","静电脉冲","极限超频"};
const char* const chipHelp[]={"","每次连击的第 3 击伤害增加 50%","耐久降至 40% 时获得 24 点护盾，每局一次",
    "命中使对手停火 0.6 秒，冷却 3.2 秒","耐久降至一半后，装填速度提高 50%"};
const char* const chipLocks[]={"","","","接力胜 1 场或开 3 箱","接力胜 3 场或过第 6 站"};
const Color3B tints[]={muted,gold,mint,Color3B(211,173,255),coral};
const char* const mounts[]={"低位","中位","高位"};
const char* const leagues[]={"海风组","焰霞组","雷云组","极光组","星河组"};
string titleOf(int id) { return id<0?"空挂架":titles[id]; }
string iconOf(int id) {
    if(id<0)return "mod0";
    if(id==20)return "tool6";
    if(id==21)return "mod6";
    if(id==22)return "tool7";
    if(id==23)return "mod7";
    if(id==19)return "body30";
    if(id>=17)return "tire"+to_string(id-14);
    if(id>=15)return "mod"+to_string(id-11);
    if(id<3)return "body"+to_string(id)+"0";
    if(id<6)return "tire"+to_string(id-3);
    if(id==mortarId)return "tool5";
    if(id<11)return "tool"+to_string(id-6);
    return "mod"+to_string(id-10);
}
const char* const names[]={"试飞员","蓝闪","铁皮船长","破风者","独角鲸","锯齿号",
                     "追星者","风暴眼","大力神","脉冲星","赤道快线","苍穹之王"};
string two(int n) {return (n<10?"0":"")+to_string(n);}
string bodyName(Build b,int side) {return "body"+to_string(b.hull)+to_string(side);}
Vec2 pt(float x,float y) {return {x,720-y};}
Vec2 pos(b2Vec2 p) {return {64*p.x,185+64*p.y};}
Node* group(Node* parent,float x=0,float y=0) {
    auto n=Node::create();
    parent->addChild(n);
    n->setPosition(x,y);
    return n;
}
Sprite* art(Node* parent,const string& name,float x,float y,float w,float h=0) {
    auto s=Sprite::create(name+".png");
    parent->addChild(s);
    s->setPosition(pt(x,y));
    auto size=s->getContentSize();
    s->setScale(w/size.width,h?h/size.height:w/size.width);
    return s;
}
Label* text(Node* parent,const string& msg,float x,float y,float size,Color3B color=white,float anchor=.5f,bool heavy=false) {
#if CC_TARGET_PLATFORM == CC_PLATFORM_IOS
    const char* font=heavy?"PingFangSC-Semibold":"PingFangSC-Medium";
#else
    const char* font=heavy?"sans-serif-black":"sans-serif-medium";
#endif
    auto l=Label::createWithSystemFont(msg,font,size*2);
    parent->addChild(l);
    l->setScale(.5f);
    l->setAnchorPoint({anchor,.5f});
    l->setPosition(pt(x,y));
    l->setColor(color);
    return l;
}
LayerColor* slab(Node* p,float x,float y,float w,float h,Color3B col,uint8_t opacity=255) {
    auto r=LayerColor::create(Color4B(col,opacity),w,h);
    r->setPosition(pt(x,y+h));
    p->addChild(r);
    return r;
}
void button(Node* p,string label,float x,float y,float w,bool main=false) {
    art(p,main?"go":"flat",x,y,w,86);
    text(p,label,x,y-5,main?32:27,main?navy:white,.5f,true);
}
Sprite* icon(Node* p,int id,float x,float y,float size) {
    bool chassis=(id>=0 && id<3) || id==19;
    return art(p,iconOf(id),x,y+(chassis?.13f*size:0),size*(chassis?1.52f:((id>=6 && id<=10) || id==mortarId || id==20 || id==22)?1.22f:1.f));
}
std::string signedNumber(int i) { return (i>0?"+":"")+to_string(i); }
int bounded(int n,int hi) {return std::max(0,std::min(n,hi));}
}
