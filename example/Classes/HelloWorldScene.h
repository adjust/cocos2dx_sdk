#ifndef __HELLOWORLD_SCENE_H__
#define __HELLOWORLD_SCENE_H__

#include "cocos2d.h"
#include "ui/CocosGUI.h"

class HelloWorld : public cocos2d::Scene {
private:
    cocos2d::Label *toggleSdkLabel = nullptr;
    cocos2d::Label *offlineModeLabel = nullptr;
    bool isOffline = false;

    void addButton(cocos2d::ui::ScrollView *scrollView, const std::string &title, float &top,
                   const std::function<void()> &action, cocos2d::Label **label = nullptr);
    void layout();
    void showDialog(const std::string &title, const std::string &message);

    void trackSimpleEvent();
    void trackRevenueEvent();
    void trackCallbackEvent();
    void trackPartnerEvent();
    void getDeviceId();
    void getAdjustIdentifier();
    void getAttribution();
    void toggleSdk();
    void checkIfSdkEnabled();
    void toggleOfflineMode();

public:
    static cocos2d::Scene *createScene();

    virtual bool init();

    CREATE_FUNC(HelloWorld);
};

#endif // __HELLOWORLD_SCENE_H__
