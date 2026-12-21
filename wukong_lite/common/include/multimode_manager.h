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

#ifndef TEST_WUKONG_MULTIMODE_MANAGER_H_LITE
#define TEST_WUKONG_MULTIMODE_MANAGER_H_LITE

#include <string>

#include "wukong_define.h"

namespace OHOS {
namespace WuKong {

const int DEFAULT_DRAG_TOTAL_TIME_MS = 1000;
static const int ONE_HALF = 2;
const int SWIPE_PAUSE_TIME = 20;

class MultimodeManager {
public:
    static MultimodeManager& GetInstance();
    ErrCode TouchSimulate(int x, int y, int totalTimeMs = SWIPE_PAUSE_TIME * ONE_HALF);
    ErrCode SwipeSimulate(int srcX, int srcY, int dstX, int dstY, int totalTimeMs);
    ErrCode KeyInput(int keyCode, const std::string &eventType = "key");
private:
    MultimodeManager();
    ~MultimodeManager();
    MultimodeManager(const MultimodeManager&) = delete;
    MultimodeManager& operator=(const MultimodeManager&) = delete;
};
}  // namespace WuKong
}  // namespace OHOS
#endif
