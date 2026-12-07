#include <platform/CCApplication.h>
#include <cmath>
#include "HelloWorldScene.h"
#include "AppDelegate.h"

#if (CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID)
#include "platform/android/jni/JniHelper.h"
#endif
#include "Adjust/Adjust2dx.h"
#include "Adjust/AdjustEvent2dx.h"

USING_NS_CC;

// Adjust brand colors: navy #1B2951, navy light #2A3A5C
static const Color4B navy = Color4B(0x1B, 0x29, 0x51, 0xFF);
static const Color4B navyLight = Color4B(0x2A, 0x3A, 0x5C, 0xFF);

#if (CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID)
static const std::string fontRegular = "sans-serif";
static const std::string fontBold = "sans-serif-medium";
#else
static const std::string fontRegular = "HelveticaNeue";
static const std::string fontBold = "HelveticaNeue-Bold";
#endif

#if (CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID)
static jobject callObjectMethod(JNIEnv *env, jobject object, const char *className, const char *name, const char *signature) {
    jclass cls = env->FindClass(className);
    jmethodID method = cls != nullptr ? env->GetMethodID(cls, name, signature) : nullptr;
    jobject result = method != nullptr ? env->CallObjectMethod(object, method) : nullptr;
    if (env->ExceptionCheck()) {
        env->ExceptionClear();
        result = nullptr;
    }
    if (cls != nullptr) {
        env->DeleteLocalRef(cls);
    }
    return result;
}
#endif

// Android draws the app under the status bar, the camera cutout and the navigation bar, and this engine
// reports no safe area there, so on Android the insets are read from the window
static Rect safeAreaRect() {
    Rect safeArea = Director::getInstance()->getSafeAreaRect();
#if (CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID)
    JniMethodInfo getContext;
    if (!JniHelper::getStaticMethodInfo(getContext, "org/cocos2dx/lib/Cocos2dxActivity", "getContext", "()Landroid/content/Context;")) {
        return safeArea;
    }
    JNIEnv *env = getContext.env;
    jobject activity = env->CallStaticObjectMethod(getContext.classID, getContext.methodID);
    jobject window = activity != nullptr ? callObjectMethod(env, activity, "android/app/Activity", "getWindow", "()Landroid/view/Window;") : nullptr;
    jobject decorView = window != nullptr ? callObjectMethod(env, window, "android/view/Window", "getDecorView", "()Landroid/view/View;") : nullptr;
    jobject insets = decorView != nullptr ? callObjectMethod(env, decorView, "android/view/View", "getRootWindowInsets", "()Landroid/view/WindowInsets;") : nullptr;
    if (insets != nullptr) {
        jclass insetsClass = env->FindClass("android/view/WindowInsets");
        int top = env->CallIntMethod(insets, env->GetMethodID(insetsClass, "getStableInsetTop", "()I"));
        int bottom = env->CallIntMethod(insets, env->GetMethodID(insetsClass, "getStableInsetBottom", "()I"));
        env->DeleteLocalRef(insetsClass);
        float scale = Director::getInstance()->getVisibleSize().width / Director::getInstance()->getOpenGLView()->getFrameSize().width;
        safeArea.origin.y += bottom * scale;
        safeArea.size.height -= (top + bottom) * scale;
    }
    for (jobject object : {activity, window, decorView, insets}) {
        if (object != nullptr) {
            env->DeleteLocalRef(object);
        }
    }
    env->DeleteLocalRef(getContext.classID);
#endif
    return safeArea;
}

static std::vector<Vec2> roundedRectPoints(const Rect &rect, float radius) {
    const int segments = 10;
    radius = std::min(radius, std::min(rect.size.width, rect.size.height) / 2);
    const Vec2 centers[] = {
        Vec2(rect.getMaxX() - radius, rect.getMaxY() - radius),
        Vec2(rect.getMinX() + radius, rect.getMaxY() - radius),
        Vec2(rect.getMinX() + radius, rect.getMinY() + radius),
        Vec2(rect.getMaxX() - radius, rect.getMinY() + radius)
    };
    std::vector<Vec2> points;
    for (int corner = 0; corner < 4; corner++) {
        for (int i = 0; i <= segments; i++) {
            float angle = (float)M_PI_2 * (corner + (float)i / segments);
            points.push_back(centers[corner] + Vec2(cosf(angle), sinf(angle)) * radius);
        }
    }
    return points;
}

static void drawRoundedRect(DrawNode *node, const Rect &rect, float radius, const Color4F &color) {
    std::vector<Vec2> points = roundedRectPoints(rect, radius);
    node->drawSolidPoly(points.data(), (unsigned int)points.size(), color);
}

static Label *makeLabel(const std::string &text, const std::string &font, float size, const Color4B &color,
                        float width = 0, TextHAlignment alignment = TextHAlignment::LEFT) {
    auto label = Label::createWithSystemFont(text, font, size, Size(width, 0), alignment);
    label->setTextColor(color);
    return label;
}

// the SDK answers on its own thread on Android, the screen can only be changed on the cocos thread
static void onCocosThread(const std::function<void()> &work) {
    Director::getInstance()->getScheduler()->performFunctionInCocosThread(work);
}

Scene *HelloWorld::createScene() {
    return HelloWorld::create();
}

bool HelloWorld::init() {
    if (!Scene::init()) {
        return false;
    }

    // iOS knows the safe area only once the window is shown, so the screen is built on the next frame
    this->scheduleOnce([this](float) { this->layout(); }, 0, "layout");
    return true;
}

void HelloWorld::layout() {
    auto visibleSize = Director::getInstance()->getVisibleSize();
    Vec2 origin = Director::getInstance()->getVisibleOrigin();
    Rect safeArea = safeAreaRect();
    float centerX = visibleSize.width / 2;

    auto background = LayerGradient::create(navy, navyLight);
    background->setContentSize(visibleSize);
    background->setPosition(origin);
    this->addChild(background);

    // app bar, also under the status bar and the camera cutout
    float appBarBottom = safeArea.getMaxY() - 56;
    auto appBar = DrawNode::create();
    appBar->drawSolidRect(Vec2(origin.x, appBarBottom), Vec2(origin.x + visibleSize.width, origin.y + visibleSize.height), Color4F(navy));
    this->addChild(appBar, 1);
    auto appBarTitle = makeLabel("Adjust Example", fontBold, 20, Color4B::WHITE);
    appBarTitle->setPosition(Vec2(origin.x + centerX, appBarBottom + 28));
    this->addChild(appBarTitle, 1);

    auto scrollView = ui::ScrollView::create();
    scrollView->setDirection(ui::ScrollView::Direction::VERTICAL);
    scrollView->setScrollBarEnabled(false);
    scrollView->setContentSize(Size(visibleSize.width, appBarBottom - origin.y));
    scrollView->setPosition(origin);
    this->addChild(scrollView);

    // content is laid out downwards from 0 and moved up into place at the end
    float top = -20;

    // icon: a bar chart on a light square
    auto icon = DrawNode::create();
    Rect iconBox = Rect(centerX - 40, top - 80, 80, 80);
    drawRoundedRect(icon, iconBox, 16, Color4F(1, 1, 1, 0.1f));
    icon->drawSolidRect(Vec2(iconBox.getMinX() + 24, iconBox.getMinY() + 22), Vec2(iconBox.getMinX() + 32, iconBox.getMinY() + 38), Color4F::WHITE);
    icon->drawSolidRect(Vec2(iconBox.getMinX() + 36, iconBox.getMinY() + 22), Vec2(iconBox.getMinX() + 44, iconBox.getMinY() + 50), Color4F::WHITE);
    icon->drawSolidRect(Vec2(iconBox.getMinX() + 48, iconBox.getMinY() + 22), Vec2(iconBox.getMinX() + 56, iconBox.getMinY() + 58), Color4F::WHITE);
    scrollView->addChild(icon);
    top -= 80 + 16;

    auto title = makeLabel("Adjust SDK Demo", fontBold, 28, Color4B::WHITE);
    title->setAnchorPoint(Vec2(0.5f, 1));
    title->setPosition(Vec2(centerX, top));
    scrollView->addChild(title);
    top -= title->getContentSize().height + 8;

    auto description = makeLabel("Explore the full functionality of the Adjust SDK\nwith this example application", fontRegular, 16,
                                 Color4B(0xFF, 0xFF, 0xFF, 0xCC), visibleSize.width - 40, TextHAlignment::CENTER);
    description->setAnchorPoint(Vec2(0.5f, 1));
    description->setPosition(Vec2(centerX, top));
    scrollView->addChild(description);
    top -= description->getContentSize().height;

    auto addSection = [&](const std::string &text) {
        top -= 32;
        auto header = makeLabel(text, fontBold, 20, Color4B::WHITE);
        header->setAnchorPoint(Vec2(0, 1));
        header->setPosition(Vec2(20, top));
        scrollView->addChild(header);
        top -= header->getContentSize().height;
    };

    addSection("Event Tracking");
    addButton(scrollView, "Track Simple Event", top, [this]() { trackSimpleEvent(); });
    addButton(scrollView, "Track Revenue Event", top, [this]() { trackRevenueEvent(); });
    addButton(scrollView, "Track Callback Event", top, [this]() { trackCallbackEvent(); });
    addButton(scrollView, "Track Partner Event", top, [this]() { trackPartnerEvent(); });

    addSection("Device Information");
#if (CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID)
    addButton(scrollView, "Get Google AdId", top, [this]() { getDeviceId(); });
#else
    addButton(scrollView, "Get IDFA", top, [this]() { getDeviceId(); });
#endif
    addButton(scrollView, "Get Adjust Identifier", top, [this]() { getAdjustIdentifier(); });
    addButton(scrollView, "Get Attribution", top, [this]() { getAttribution(); });

    addSection("SDK Control");
    addButton(scrollView, "Toggle SDK", top, [this]() { toggleSdk(); }, &toggleSdkLabel);
    addButton(scrollView, "Is Enabled?", top, [this]() { checkIfSdkEnabled(); });
    addButton(scrollView, "Enable Offline Mode", top, [this]() { toggleOfflineMode(); }, &offlineModeLabel);

    // room below the last button, also over the home indicator
    top -= 20 + (safeArea.getMinY() - origin.y);

    float contentHeight = std::max(-top, scrollView->getContentSize().height);
    scrollView->setInnerContainerSize(Size(visibleSize.width, contentHeight));
    for (auto child : scrollView->getInnerContainer()->getChildren()) {
        child->setPositionY(child->getPositionY() + contentHeight);
    }
    scrollView->jumpToTop();

    Adjust2dx::isEnabled([this](bool isEnabled) {
        onCocosThread([this, isEnabled]() {
            toggleSdkLabel->setString(isEnabled ? "Disable SDK" : "Enable SDK");
        });
    });
}

void HelloWorld::addButton(ui::ScrollView *scrollView, const std::string &title, float &top,
                           const std::function<void()> &action, Label **label) {
    float width = scrollView->getContentSize().width - 40;
    top -= 12;

    // a widget, so the scroll view still scrolls when a drag starts on a button
    auto button = ui::Layout::create();
    button->setContentSize(Size(width, 56));
    button->setAnchorPoint(Vec2(0, 1));
    button->setPosition(Vec2(20, top));
    button->setTouchEnabled(true);

    auto shape = DrawNode::create();
    drawRoundedRect(shape, Rect(0, 0, width, 56), 28, Color4F::WHITE);
    button->addChild(shape);

    auto text = makeLabel(title, fontBold, 16, navy);
    text->setPosition(Vec2(width / 2, 28));
    button->addChild(text);
    if (label != nullptr) {
        *label = text;
    }

    button->addTouchEventListener([button, action](Ref *, ui::Widget::TouchEventType type) {
        switch (type) {
            case ui::Widget::TouchEventType::BEGAN:
                button->setScale(0.98f);
                break;
            case ui::Widget::TouchEventType::ENDED:
                button->setScale(1);
                action();
                break;
            case ui::Widget::TouchEventType::CANCELED:
                button->setScale(1);
                break;
            default:
                break;
        }
    });
    scrollView->addChild(button);
    top -= 56;
}

void HelloWorld::showDialog(const std::string &title, const std::string &message) {
    CCLOG("[AdjustExample]: %s - %s", title.c_str(), message.c_str());

    auto visibleSize = Director::getInstance()->getVisibleSize();
    Vec2 origin = Director::getInstance()->getVisibleOrigin();
    auto overlay = LayerColor::create(Color4B(0, 0, 0, 0x99), visibleSize.width, visibleSize.height);
    overlay->setPosition(origin);
    this->addChild(overlay, 10);

    float width = visibleSize.width - 64;
    auto titleLabel = makeLabel(title, fontBold, 18, navy, width - 48);
    auto messageLabel = makeLabel(message, fontRegular, 15, Color4B(0x1B, 0x29, 0x51, 0xCC), width - 48);
    auto okLabel = makeLabel("OK", fontBold, 16, navy);
    float height = 24 + titleLabel->getContentSize().height + 12 + messageLabel->getContentSize().height + 24
                   + okLabel->getContentSize().height + 20;

    Rect card = Rect((visibleSize.width - width) / 2, (visibleSize.height - height) / 2, width, height);
    auto shape = DrawNode::create();
    drawRoundedRect(shape, card, 16, Color4F::WHITE);
    overlay->addChild(shape);

    float top = card.getMaxY() - 24;
    titleLabel->setAnchorPoint(Vec2(0, 1));
    titleLabel->setPosition(Vec2(card.getMinX() + 24, top));
    overlay->addChild(titleLabel);
    top -= titleLabel->getContentSize().height + 12;
    messageLabel->setAnchorPoint(Vec2(0, 1));
    messageLabel->setPosition(Vec2(card.getMinX() + 24, top));
    overlay->addChild(messageLabel);
    okLabel->setAnchorPoint(Vec2(1, 0));
    okLabel->setPosition(Vec2(card.getMaxX() - 24, card.getMinY() + 20));
    overlay->addChild(okLabel);

    // any tap closes the dialog, and nothing below it gets the tap
    auto listener = EventListenerTouchOneByOne::create();
    listener->setSwallowTouches(true);
    listener->onTouchBegan = [](Touch *, Event *) { return true; };
    listener->onTouchEnded = [overlay](Touch *, Event *) { overlay->removeFromParent(); };
    overlay->getEventDispatcher()->addEventListenerWithSceneGraphPriority(listener, overlay);
}

void HelloWorld::trackSimpleEvent() {
    Adjust2dx::trackEvent(AdjustEvent2dx("g3mfiw"));
}

void HelloWorld::trackRevenueEvent() {
    auto adjustEvent = AdjustEvent2dx("a4fd35");
    adjustEvent.setRevenue(10.0, "EUR");
    adjustEvent.setTransactionId("DummyTransactionId");
    Adjust2dx::trackEvent(adjustEvent);
}

void HelloWorld::trackCallbackEvent() {
    auto adjustEvent = AdjustEvent2dx("34vgg9");
    adjustEvent.addCallbackParameter("DUMMY_KEY_1", "DUMMY_VALUE_1");
    adjustEvent.addCallbackParameter("DUMMY_KEY_2", "DUMMY_VALUE_2");
    Adjust2dx::trackEvent(adjustEvent);
}

void HelloWorld::trackPartnerEvent() {
    auto adjustEvent = AdjustEvent2dx("w788qs");
    adjustEvent.addPartnerParameter("DUMMY_KEY_1", "DUMMY_VALUE_1");
    adjustEvent.addPartnerParameter("DUMMY_KEY_2", "DUMMY_VALUE_2");
    Adjust2dx::trackEvent(adjustEvent);
}

void HelloWorld::getDeviceId() {
#if (CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID)
    Adjust2dx::getGoogleAdId([this](std::string googleAdId) {
        onCocosThread([this, googleAdId]() {
            showDialog("Google Advertising ID", "Received Google Advertising Id:\n" + googleAdId);
        });
    });
#else
    Adjust2dx::getIdfa([this](std::string idfa) {
        onCocosThread([this, idfa]() {
            showDialog("IDFA", "Received IDFA:\n" + idfa);
        });
    });
#endif
}

void HelloWorld::getAdjustIdentifier() {
    Adjust2dx::getAdid([this](std::string adid) {
        onCocosThread([this, adid]() {
            showDialog("Adjust Identifier", "Received Adjust identifier:\n" + adid);
        });
    });
}

void HelloWorld::getAttribution() {
    Adjust2dx::getAttribution([this](AdjustAttribution2dx attribution) {
        std::string message = "Tracker token: " + attribution.getTrackerToken()
            + "\nTracker name: " + attribution.getTrackerName()
            + "\nCampaign: " + attribution.getCampaign()
            + "\nNetwork: " + attribution.getNetwork()
            + "\nCreative: " + attribution.getCreative()
            + "\nAdgroup: " + attribution.getAdgroup()
            + "\nClick label: " + attribution.getClickLabel()
            + "\nCost type: " + attribution.getCostType()
            + "\nCost currency: " + attribution.getCostCurrency();
        onCocosThread([this, message]() {
            showDialog("Attribution", message);
        });
    });
}

void HelloWorld::toggleSdk() {
    Adjust2dx::isEnabled([this](bool isEnabled) {
        onCocosThread([this, isEnabled]() {
            if (isEnabled) {
                Adjust2dx::disable();
                toggleSdkLabel->setString("Enable SDK");
                showDialog("SDK State", "Adjust SDK has been disabled");
            } else {
                Adjust2dx::enable();
                toggleSdkLabel->setString("Disable SDK");
                showDialog("SDK State", "Adjust SDK has been enabled");
            }
        });
    });
}

void HelloWorld::checkIfSdkEnabled() {
    Adjust2dx::isEnabled([this](bool isEnabled) {
        onCocosThread([this, isEnabled]() {
            showDialog("SDK Enabled?", std::string("Adjust is enabled = ") + (isEnabled ? "true" : "false"));
        });
    });
}

void HelloWorld::toggleOfflineMode() {
    if (isOffline) {
        Adjust2dx::switchBackToOnlineMode();
    } else {
        Adjust2dx::switchToOfflineMode();
    }
    isOffline = !isOffline;
    offlineModeLabel->setString(isOffline ? "Disable Offline Mode" : "Enable Offline Mode");
}
