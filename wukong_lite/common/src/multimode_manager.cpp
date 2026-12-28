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
#include <string>

#include "multimode_manager.h"
#include "report.h"
#include "statistics.h"
#include "wukong_define.h"
#include "wukong_util.h"

namespace OHOS {
namespace WuKong {

MultimodeManager& MultimodeManager::GetInstance()
{
    static MultimodeManager instance;
    return instance;
}

MultimodeManager::MultimodeManager()
{
}

MultimodeManager::~MultimodeManager()
{
}

ErrCode MultimodeManager::TouchSimulate(int x, int y, int totalTimeMs)
{
    DEBUG_LOG_STR("touch (%d, %d).", x, y);
    std::string pos = WuKongUtil::GetInstance().GetPositionStr(x, y);
    std::string cmd = "/bin/uinput -T -c " + pos;
    std::string output;
    int ret = WuKongUtil::GetInstance().ExecCmd(cmd, &output);
    if (!output.empty() && output.back() == '\n') {
        output.pop_back();
    }
    DEBUG_LOG_STR("uinput: %s", output.c_str());
    Report::GetInstance().RecordInput("touch", (ret == 0) ? STATS_RESULT_SUCCESS : STATS_RESULT_FAILED);
    return (ret == 0) ? OHOS::ERR_OK : OHOS::ERR_INVALID_VALUE;
}

ErrCode MultimodeManager::SwipeSimulate(int srcX, int srcY, int dstX, int dstY, int totalTimeMs)
{
    DEBUG_LOG_STR("swipe (%d,%d)->(%d,%d)", srcX, srcY, dstX, dstY);
    std::string srcPos = WuKongUtil::GetInstance().GetPositionStr(srcX, srcY);
    std::string dstPos = WuKongUtil::GetInstance().GetPositionStr(dstX, dstY);
    std::string cmd = "/bin/uinput -T -m " + srcPos + " " + dstPos;
    std::string output;
    int ret = WuKongUtil::GetInstance().ExecCmd(cmd, &output);
    if (!output.empty() && output.back() == '\n') {
        output.pop_back();
    }
    DEBUG_LOG_STR("uinput: %s", output.c_str());
    Report::GetInstance().RecordInput("swap", (ret == 0) ? STATS_RESULT_SUCCESS : STATS_RESULT_FAILED);
    return (ret == 0) ? OHOS::ERR_OK : OHOS::ERR_INVALID_VALUE;
}

ErrCode MultimodeManager::KeyInput(int keyCode, const std::string &eventType)
{
    DEBUG_LOG_STR("key %d", keyCode);
    std::string cmd = "/bin/uinput -K -d " + std::to_string(keyCode)
                      + " -u " + std::to_string(keyCode);
    std::string output;
    int ret = WuKongUtil::GetInstance().ExecCmd(cmd, &output);
    if (!output.empty() && output.back() == '\n') {
        output.pop_back();
    }
    DEBUG_LOG_STR("uinput: %s", output.c_str());
    Report::GetInstance().RecordInput(eventType, (ret == 0) ? STATS_RESULT_SUCCESS : STATS_RESULT_FAILED);
    return (ret == 0) ? OHOS::ERR_OK : OHOS::ERR_INVALID_VALUE;
}

}  // namespace WuKong
}  // namespace OHOS
