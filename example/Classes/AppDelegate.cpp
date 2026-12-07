#include "AppDelegate.h"
#include "HelloWorldScene.h"
#include "Adjust/Adjust2dx.h"

// #define USE_AUDIO_ENGINE 1
// #define USE_SIMPLE_AUDIO_ENGINE 1

#if USE_AUDIO_ENGINE && USE_SIMPLE_AUDIO_ENGINE
#error "Don't use AudioEngine and SimpleAudioEngine at the same time. Please just select one in your game!"
#endif

#if USE_AUDIO_ENGINE
#include "audio/include/AudioEngine.h"
using namespace cocos2d::experimental;
#elif USE_SIMPLE_AUDIO_ENGINE
#include "audio/include/SimpleAudioEngine.h"
using namespace CocosDenshion;
#endif

USING_NS_CC;

// portrait layout 400 units wide, so one unit is about one point or dp
static const float designWidth = 400;

AppDelegate::AppDelegate() {
}

AppDelegate::~AppDelegate() {
#if USE_AUDIO_ENGINE
    AudioEngine::end();
#elif USE_SIMPLE_AUDIO_ENGINE
    SimpleAudioEngine::end();
#endif
}

// if you want a different context, modify the value of glContextAttrs
// it will affect all platforms
void AppDelegate::initGLContextAttrs() {
    // set OpenGL context attributes: red,green,blue,alpha,depth,stencil
    GLContextAttrs glContextAttrs = {8, 8, 8, 8, 24, 8};

    GLView::setGLContextAttrs(glContextAttrs);
}

// if you want to use the package manager to install more packages,  
// don't modify or remove this function
static int register_all_packages() {
    return 0; //flag for packages manager
}

bool AppDelegate::applicationDidFinishLaunching() {
    // initialize director
    auto director = Director::getInstance();
    auto glview = director->getOpenGLView();
    if (!glview) {
#if (CC_TARGET_PLATFORM == CC_PLATFORM_WIN32) || (CC_TARGET_PLATFORM == CC_PLATFORM_MAC) || (CC_TARGET_PLATFORM == CC_PLATFORM_LINUX)
        glview = GLViewImpl::createWithRect("examples", cocos2d::Rect(0, 0, designWidth, designWidth * 2));
#else
        glview = GLViewImpl::create("examples");
#endif
        director->setOpenGLView(glview);
    }

    // Set FPS. The default value is 1.0/60 if you don't call this
    director->setAnimationInterval(1.0f / 60);

    // Draw text and shapes at the full screen resolution
    auto frameSize = glview->getFrameSize();
    glview->setDesignResolutionSize(designWidth, frameSize.height * designWidth / frameSize.width, ResolutionPolicy::FIXED_WIDTH);
    director->setContentScaleFactor(frameSize.width / designWidth);

    register_all_packages();

    // create a scene. it's an autorelease object
    auto scene = HelloWorld::createScene();

    // run
    director->runWithScene(scene);

    initAdjust();

    return true;
}

void AppDelegate::initAdjust() {
    auto adjustConfig = AdjustConfig2dx("2fm9gkqubvpc", AdjustEnvironmentSandbox2dx);
    adjustConfig.setLogLevel(AdjustLogLevel2dxVerbose);
    adjustConfig.setAttributionCallback([](AdjustAttribution2dx attribution) {
        CCLOG("[AdjustExample]: Attribution changed: %s", attribution.getJsonResponse().c_str());
    });
    adjustConfig.setSessionSuccessCallback([](AdjustSessionSuccess2dx sessionSuccess) {
        CCLOG("[AdjustExample]: Session tracking succeeded: %s", sessionSuccess.getMessage().c_str());
    });
    adjustConfig.setSessionFailureCallback([](AdjustSessionFailure2dx sessionFailure) {
        CCLOG("[AdjustExample]: Session tracking failed: %s", sessionFailure.getMessage().c_str());
    });
    adjustConfig.setEventSuccessCallback([](AdjustEventSuccess2dx eventSuccess) {
        CCLOG("[AdjustExample]: Event tracking succeeded: %s", eventSuccess.getEventToken().c_str());
    });
    adjustConfig.setEventFailureCallback([](AdjustEventFailure2dx eventFailure) {
        CCLOG("[AdjustExample]: Event tracking failed: %s", eventFailure.getEventToken().c_str());
    });
    adjustConfig.setDeferredDeeplinkCallback([](std::string deeplink) {
        CCLOG("[AdjustExample]: Deferred deep link: %s", deeplink.c_str());
        return true;
    });
    adjustConfig.setRemoteTriggerCallback([](AdjustRemoteTrigger2dx remoteTrigger) {
        CCLOG("[AdjustExample]: Remote trigger: %s %s", remoteTrigger.getLabel().c_str(), remoteTrigger.getPayload().c_str());
    });

    Adjust2dx::addGlobalCallbackParameter("dummy_foo", "dummy_bar");
    Adjust2dx::addGlobalCallbackParameter("dummy_foo_foo", "dummy_bar");
    Adjust2dx::addGlobalPartnerParameter("dummy_foo", "dummy_bar");
    Adjust2dx::addGlobalPartnerParameter("dummy_foo_foo", "dummy_bar");
    Adjust2dx::removeGlobalCallbackParameter("dummy_foo");
    Adjust2dx::removeGlobalPartnerParameter("dummy_foo");

    Adjust2dx::initSdk(adjustConfig);
}

// This function will be called when the app is inactive. Note, when receiving a phone call it is invoked.
void AppDelegate::applicationDidEnterBackground() {
    Director::getInstance()->stopAnimation();

#if USE_AUDIO_ENGINE
    AudioEngine::pauseAll();
#elif USE_SIMPLE_AUDIO_ENGINE
    SimpleAudioEngine::getInstance()->pauseBackgroundMusic();
    SimpleAudioEngine::getInstance()->pauseAllEffects();
#endif
}

// this function will be called when the app is active again
void AppDelegate::applicationWillEnterForeground() {
    Director::getInstance()->startAnimation();

#if USE_AUDIO_ENGINE
    AudioEngine::resumeAll();
#elif USE_SIMPLE_AUDIO_ENGINE
    SimpleAudioEngine::getInstance()->resumeBackgroundMusic();
    SimpleAudioEngine::getInstance()->resumeAllEffects();
#endif
}
