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

#include "appswitch_input.h"

#include "app_manager.h"
#include "report.h"
#include "statistics.h"
#include "wukong_define.h"

namespace OHOS {
namespace WuKong {
AppswitchInput::AppswitchInput() : InputAction()
{
}

AppswitchInput::~AppswitchInput()
{
}

ErrCode AppswitchInput::RandomInput()
{
    std::vector<std::string> bundleList(0);
    std::vector<std::string> abilityList(0);
    WuKongUtil::GetInstance().GetBundleList(bundleList, abilityList);
    if (bundleList.size() == 0 || abilityList.size() == 0) {
        ERROR_LOG_STR("bundleList (%zu) or abilityList (%zu) is 0", bundleList.size(), abilityList.size());
        return OHOS::ERR_INVALID_VALUE;
    }
    uint32_t index = GetAbilityIndex(bundleList);
    if (index == INVALIDVALUE) {
        ERROR_LOG_STR("not found bundle");
        return OHOS::ERR_INVALID_VALUE;
    }
    if (index >= abilityList.size()) {
        ERROR_LOG_STR("ability index out of range: %u/%zu", index, abilityList.size());
        return OHOS::ERR_INVALID_VALUE;
    }
    ErrCode result = AppManager::GetInstance().StartAbilityByBundleInfo(abilityList[index], bundleList[index]);
    bool ok = (result == OHOS::ERR_OK);
    Report::GetInstance().RecordInput("appswitch", ok ? STATS_RESULT_SUCCESS : STATS_RESULT_FAILED);
    // print the result of start event
    PrintResultOfStartAbility(result, index);
    DEBUG_LOG_STR("bundle index: %u", index);
    return result;
}

ErrCode AppswitchInput::PrintResultOfStartAbility(const ErrCode result, uint32_t index)
{
    std::vector<std::string> bundleList;
    std::vector<std::string> abilityList;
    WuKongUtil::GetInstance().GetBundleList(bundleList, abilityList);
    if (index >= bundleList.size()) {
        WARN_LOG_STR("bundle index out of range, skip print");
        return OHOS::ERR_OK;
    }
    if (result == OHOS::ERR_OK) {
        DEBUG_LOG_STR("Bundle Name: (%s) startup successful", bundleList[index].c_str());
    } else {
        WARN_LOG_STR("Bundle Name: (%s) startup failed", bundleList[index].c_str());
    }
    return OHOS::ERR_OK;
}

uint32_t AppswitchInput::GetAbilityIndex(std::vector<std::string>& bundlelist)
{
    uint32_t index = INVALIDVALUE;
    std::vector<std::string> allowlist;
    std::vector<std::string> validlist;
    WuKongUtil::GetInstance().GetAllowList(allowlist);
    WuKongUtil::GetInstance().GetValidBundleList(validlist);
    if (bundlelist.size() > 0) {
        if (allowlist.size() > 0) {
            index = WuKongUtil::GetInstance().FindElement(bundlelist, allowlist.at(WkRandom(allowlist.size())));
        } else if (validlist.size() > 0) {
            index = WuKongUtil::GetInstance().FindElement(bundlelist, validlist.at(WkRandom(validlist.size())));
        } else {
            index = WkRandom(bundlelist.size());
        }
    }
    return index;
}
}  // namespace WuKong
}  // namespace OHOS
