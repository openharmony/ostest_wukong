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
#include "swap_input.h"
#include "multimode_manager.h"
#include "wukong_define.h"
#include "wukong_util.h"

namespace OHOS {
namespace WuKong {
SwapInput::SwapInput() : InputAction()
{
}

SwapInput::~SwapInput()
{
}

ErrCode SwapInput::RandomInput()
{
    int32_t screenWidth = -1;
    int32_t screenHeight = -1;
    ErrCode result = WuKongUtil::GetInstance().GetScreenSize(screenWidth, screenHeight);
    if (result != OHOS::ERR_OK) {
        return result;
    }
    DEBUG_LOG_STR("SwapInput::RandomInput(), start single finger swipe.");
    result = SingleFingerSwipe(screenWidth, screenHeight);
    return result;
}

ErrCode SwapInput::SingleFingerSwipe(int screenWidth, int screenHeight)
{
    int xSrcPosition = WuKongUtil::GetInstance().RangeGenerate(screenWidth / 10, screenWidth * 9 / 10);
    int ySrcPosition = WuKongUtil::GetInstance().RangeGenerate(screenHeight / 10, screenHeight * 9 / 10);
    int xDstPosition = WuKongUtil::GetInstance().RangeGenerate(screenWidth / 10, screenWidth * 9 / 10);
    int yDstPosition = WuKongUtil::GetInstance().RangeGenerate(screenHeight / 10, screenHeight * 9 / 10);
    DEBUG_LOG_STR("Swap: (%d,%d)->(%d,%d)", xSrcPosition, ySrcPosition, xDstPosition, yDstPosition);
    return MultimodeManager::GetInstance().SwipeSimulate(
        xSrcPosition, ySrcPosition, xDstPosition, yDstPosition, DEFAULT_DRAG_TOTAL_TIME_MS);
}
}  // namespace WuKong
}  // namespace OHOS
