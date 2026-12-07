//
//  AdjustRemoteTrigger2dx.h
//  Adjust SDK
//
//  Created by Uglješa Erceg (@uerceg) on 4th December 2026.
//  Copyright © 2026-Present Adjust GmbH. All rights reserved.
//

#ifndef ADJUST_ADJUSTREMOTETRIGGER2DX_H_
#define ADJUST_ADJUSTREMOTETRIGGER2DX_H_

#include <iostream>

class AdjustRemoteTrigger2dx {
private:
    std::string label;
    std::string payload;
public:
    AdjustRemoteTrigger2dx() {}
    AdjustRemoteTrigger2dx(std::string label, std::string payload) {
        this->label = label;
        this->payload = payload;
    }

    std::string getLabel() {
        return this->label;
    }
    // JSON string
    std::string getPayload() {
        return this->payload;
    }
};

#endif /* ADJUST_ADJUSTREMOTETRIGGER2DX_H_ */
