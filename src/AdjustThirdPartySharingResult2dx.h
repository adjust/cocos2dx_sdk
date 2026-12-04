//
//  AdjustThirdPartySharingResult2dx.h
//  Adjust SDK
//
//  Created by Uglješa Erceg (@uerceg) on 4th December 2026.
//  Copyright © 2026-Present Adjust GmbH. All rights reserved.
//

#ifndef ADJUST_ADJUSTTHIRDPARTYSHARINGRESULT2DX_H_
#define ADJUST_ADJUSTTHIRDPARTYSHARINGRESULT2DX_H_

#include <iostream>

class AdjustThirdPartySharingResult2dx {
private:
    std::string thirdPartySharingSettingsJson;
public:
    AdjustThirdPartySharingResult2dx() {}
    AdjustThirdPartySharingResult2dx(std::string thirdPartySharingSettingsJson) {
        this->thirdPartySharingSettingsJson = thirdPartySharingSettingsJson;
    }

    std::string getThirdPartySharingSettingsJson() {
        return this->thirdPartySharingSettingsJson;
    }
};

#endif /* ADJUST_ADJUSTTHIRDPARTYSHARINGRESULT2DX_H_ */
