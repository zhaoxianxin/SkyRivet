#include "audio/include/AudioEngine.h"
#include "AppDelegate.h"
#include "Game.h"
using namespace cocos2d;
void AppDelegate::initGLContextAttrs() {
    GLContextAttrs attrs{8,8,8,8,24,8,0};
    GLView::setGLContextAttrs(attrs);
}
bool AppDelegate::applicationDidFinishLaunching() {
    auto d = Director::getInstance();
    auto view=d->getOpenGLView();
    auto frame=view->getFrameSize();
    view->setDesignResolutionSize(1280,720,frame.width*9>=frame.height*16 ? ResolutionPolicy::FIXED_HEIGHT : ResolutionPolicy::FIXED_WIDTH);
    d->setDisplayStats(false);
    d->setAnimationInterval(1.0/60);
    d->runWithScene(Game::create());
    return true;
}
void AppDelegate::applicationDidEnterBackground() { AudioEngine::pauseAll(); Director::getInstance()->stopAnimation(); }
void AppDelegate::applicationWillEnterForeground() { Director::getInstance()->startAnimation(); AudioEngine::resumeAll(); }
