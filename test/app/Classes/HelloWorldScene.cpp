//
//  HelloWorldScene.cpp
//  Adjust SDK
//
//  Created by Srdjan Tubin (@2beens) on 4th June 2018.
//  Copyright © 2018-Present Adjust GmbH. All rights reserved.
//

#include <platform/CCApplication.h>
#include <cmath>
#include "HelloWorldScene.h"
#include "AppDelegate.h"

#if (CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID)
#include "platform/android/jni/JniHelper.h"
#endif

USING_NS_CC;

#define COCOS2D_DEBUG 1

Scene *TestApp::createScene() {
    return TestApp::create();
}

static std::string serverIp = "192.168.86.241";
static std::string controlUrl = "ws://" + serverIp + ":1987";
static TestLib2dx *testLibrary;

#if (CC_TARGET_PLATFORM == CC_PLATFORM_IOS)
static std::string urlOverwrite = "http://" + serverIp + ":8080";
static std::string platformName = "iOS";
#elif (CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID)
static std::string urlOverwrite = "https://" + serverIp + ":8443";
static std::string platformName = "Android";
#endif

static AdjustCommandExecutor *commandExecutorInstance = new AdjustCommandExecutor(urlOverwrite);

// Adjust brand colors: navy #1B2951, navy light #2A3A5C
static const Color4B navy = Color4B(0x1B, 0x29, 0x51, 0xFF);
static const Color4B navyLight = Color4B(0x2A, 0x3A, 0x5C, 0xFF);

#if (CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID)
static const std::string fontRegular = "sans-serif";
static const std::string fontBold = "sans-serif-medium";
static const std::string fontMono = "monospace";
#else
static const std::string fontRegular = "HelveticaNeue";
static const std::string fontBold = "HelveticaNeue-Bold";
static const std::string fontMono = "Courier";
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

// the border is made of triangles which do not overlap, so a see-through color stays even
static void drawRoundedBorder(DrawNode *node, const Rect &rect, float radius, float width, const Color4F &color) {
    std::vector<Vec2> outer = roundedRectPoints(rect, radius);
    Rect innerRect = Rect(rect.origin.x + width, rect.origin.y + width, rect.size.width - 2 * width, rect.size.height - 2 * width);
    std::vector<Vec2> inner = roundedRectPoints(innerRect, radius - width);
    for (size_t i = 0; i < outer.size(); i++) {
        size_t next = (i + 1) % outer.size();
        node->drawTriangle(outer[i], outer[next], inner[next], color);
        node->drawTriangle(outer[i], inner[next], inner[i], color);
    }
}

static Label *makeLabel(const std::string &text, const std::string &font, float size, const Color4B &color) {
    auto label = Label::createWithSystemFont(text, font, size);
    label->setTextColor(color);
    return label;
}

void TestApp::initTestLibrary() {
    auto func = [](std::string className, std::string methodName, std::string jsonParameters) {
        CCLOG("[AdjustTest]: Executing command: %s.%s", className.c_str(), methodName.c_str());
        Command *command = new Command(className, methodName, jsonParameters);
        commandExecutorInstance->executeCommand(command);
    };

    testLibrary = new TestLib2dx(urlOverwrite, controlUrl, func);
}

bool TestApp::init() {
    if (!Scene::init()) {
        return false;
    }

    // the phone must not lock while a test session runs
    Device::setKeepScreenOn(true);

    // create and initialize test library wrapper
    TestApp::initTestLibrary();

    // iOS knows the safe area only once the window is shown, so the screen is built on the next frame
    this->scheduleOnce([this](float) { this->layout(); }, 0, "layout");
    this->scheduleOnce([this](float) { this->startTestSession(); }, 1.0f, "startTestSession");
    return true;
}

void TestApp::layout() {
    auto visibleSize = Director::getInstance()->getVisibleSize();
    Vec2 origin = Director::getInstance()->getVisibleOrigin();
    Rect safeArea = safeAreaRect();
    float centerX = origin.x + visibleSize.width / 2;

    auto background = LayerGradient::create(navy, navyLight);
    background->setContentSize(visibleSize);
    background->setPosition(origin);
    this->addChild(background);

    auto shapes = DrawNode::create();
    this->addChild(shapes);

    // app bar, also under the status bar and the camera cutout
    float appBarBottom = safeArea.getMaxY() - 56;
    shapes->drawSolidRect(Vec2(origin.x, appBarBottom), Vec2(origin.x + visibleSize.width, origin.y + visibleSize.height), Color4F(navy));
    auto appBarTitle = makeLabel("Adjust Test App", fontBold, 20, Color4B::WHITE);
    appBarTitle->setPosition(Vec2(centerX, appBarBottom + 28));
    this->addChild(appBarTitle);

    auto title = makeLabel("Test Session", fontBold, 28, Color4B::WHITE);
    auto description = makeLabel("The test session starts by itself\nwhen this app is launched", fontRegular, 16, Color4B(0xFF, 0xFF, 0xFF, 0xCC));
    description->setAlignment(TextHAlignment::CENTER);

    std::vector<std::pair<std::string, std::string>> rows = {
        {"Platform:", platformName},
        {"Test URL:", urlOverwrite},
        {"Control URL:", controlUrl}
    };
    float rowHeight = 18;
    float infoBoxHeight = 16 + 17 + rows.size() * (6 + rowHeight) + 16;

    // the whole block is centered in the space below the app bar
    float blockHeight = 80 + 32 + title->getContentSize().height + 8 + description->getContentSize().height + 48 + infoBoxHeight;
    float top = (appBarBottom + safeArea.getMinY()) / 2 + blockHeight / 2;

    // icon: a flask on a light square
    Rect iconBox = Rect(centerX - 40, top - 80, 80, 80);
    drawRoundedRect(shapes, iconBox, 16, Color4F(1, 1, 1, 0.1f));
    shapes->drawSolidRect(Vec2(centerX - 5, iconBox.getMaxY() - 38), Vec2(centerX + 5, iconBox.getMaxY() - 20), Color4F::WHITE);
    drawRoundedRect(shapes, Rect(centerX - 17, iconBox.getMaxY() - 60, 34, 22), 6, Color4F::WHITE);
    top = iconBox.getMinY() - 32;

    title->setAnchorPoint(Vec2(0.5f, 1));
    title->setPosition(Vec2(centerX, top));
    this->addChild(title);
    top -= title->getContentSize().height + 8;

    description->setAnchorPoint(Vec2(0.5f, 1));
    description->setPosition(Vec2(centerX, top));
    this->addChild(description);
    top -= description->getContentSize().height + 48;

    Rect infoBox = Rect(origin.x + 24, top - infoBoxHeight, visibleSize.width - 48, infoBoxHeight);
    drawRoundedRect(shapes, infoBox, 12, Color4F(1, 1, 1, 0.1f));
    drawRoundedBorder(shapes, infoBox, 12, 1, Color4F(1, 1, 1, 0.2f));
    float left = infoBox.getMinX() + 16;
    top = infoBox.getMaxY() - 16;

    auto infoTitle = makeLabel("Connection Info", fontBold, 14, Color4B(0xFF, 0xFF, 0xFF, 0xE6));
    infoTitle->setAnchorPoint(Vec2(0, 1));
    infoTitle->setPosition(Vec2(left, top));
    this->addChild(infoTitle);
    top -= 17;

    for (const auto &row : rows) {
        top -= 6;
        auto name = makeLabel(row.first, fontRegular, 12, Color4B(0xFF, 0xFF, 0xFF, 0x99));
        name->setAnchorPoint(Vec2(0, 1));
        name->setPosition(Vec2(left, top));
        this->addChild(name);
        auto value = makeLabel(row.second, fontMono, 12, Color4B(0xFF, 0xFF, 0xFF, 0xCC));
        value->setAnchorPoint(Vec2(0, 1));
        value->setPosition(Vec2(left + 84, top));
        this->addChild(value);
        top -= rowHeight;
    }
}

void TestApp::startTestSession() {
    CCLOG("[AdjustTest]: Start test session called!");
    Adjust2dx::getSdkVersion(std::function<void(std::string)>([](std::string sdkVersion) {
        testLibrary->startTestSession(sdkVersion);
    }));
}
