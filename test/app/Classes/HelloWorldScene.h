//
//  HelloWorldScene.h
//  Adjust SDK
//
//  Created by Srdjan Tubin (@2beens) on 4th June 2018.
//  Copyright © 2018-Present Adjust GmbH. All rights reserved.
//

#ifndef __TESTAPP_SCENE_H__
#define __TESTAPP_SCENE_H__

#include "cocos2d.h"
#include "Adjust/test/TestLib2dx.h"
#include "AdjustCommandExecutor.h"

class TestApp : public cocos2d::Scene {
private:
    void initTestLibrary();
    void startTestSession();
    void layout();

public:
    static cocos2d::Scene *createScene();
    virtual bool init();

    CREATE_FUNC(TestApp);
};

#endif // __TESTAPP_SCENE_H__
