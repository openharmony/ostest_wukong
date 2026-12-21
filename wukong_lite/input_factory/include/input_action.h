/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef TEST_WUKONG_INPUT_ACTION_H_LITE
#define TEST_WUKONG_INPUT_ACTION_H_LITE

#include "wukong_define.h"

namespace OHOS {
namespace WuKong {
enum InputType {
    INPUTTYPE_TOUCHINPUT,      // input touch event
    INPUTTYPE_SWAPINPUT,       // input swap event
    INPUTTYPE_HARDKEYINPUT,    // input hardkey event
    INPUTTYPE_POWERINPUT,      // power suspend/wakeup event
    INPUTTYPE_APPSWITCHINPUT,  // input appswitch event
    INPUTTYPE_INVALIDINPUT     // input invaild event
};

/**
 * @brief Input base class, provide the "Random, Next, Report" function for input action.
 */
class InputAction {
public:
    InputAction()
    {
    }
    virtual ~InputAction()
    {
    }
    /**
     * @brief input a touch event in random test.
     * @return Return ERR_OK on success， others on failure.
     */
    virtual ErrCode RandomInput()
    {
        return OHOS::ERR_INVALID_VALUE;
    }

    /**
     * @return true channel available; false channel missing.
     */
    virtual bool IsChannelAvailable()
    {
        return true;
    }
};
}  // namespace WuKong
}  // namespace OHOS
#endif
