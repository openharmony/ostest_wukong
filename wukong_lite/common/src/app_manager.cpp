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

#include "app_manager.h"

#include <string>

#ifdef HAS_ABILITY_LITE
#include "ability_manager.h"
#include "want.h"
#endif
#include "wukong_define.h"

namespace OHOS {
namespace WuKong {
namespace {
const std::string STRING_START_ABILITY_OK = "start ability successfully.";
const std::string STRING_START_ABILITY_NG = "error: failed to start ability.";
}

AppManager& AppManager::GetInstance()
{
    static AppManager instance;
    return instance;
}

ErrCode AppManager::StartAbilityByBundleInfo(std::string abilityName, std::string bundleName)
{
    DEBUG_LOG_STR("START");
    if (abilityName.empty() || bundleName.empty()) {
        ERROR_LOG_STR("abilityName or bundleName is empty");
        return OHOS::ERR_INVALID_VALUE;
    }

#ifdef HAS_ABILITY_LITE
    Want want = {};
    ElementName element = {};
    char bundleNameBuf[256] = {0};
    char abilityNameBuf[256] = {0};
    size_t len1 = bundleName.copy(bundleNameBuf, sizeof(bundleNameBuf) - 1);
    bundleNameBuf[len1] = '\0';
    size_t len2 = abilityName.copy(abilityNameBuf, sizeof(abilityNameBuf) - 1);
    abilityNameBuf[len2] = '\0';
    element.bundleName = bundleNameBuf;
    element.abilityName = abilityNameBuf;
    SetWantElement(&want, element);

    int result = StartAbility(&want);
    if (result == 0) {
        DEBUG_LOG_STR("%s", STRING_START_ABILITY_OK.c_str());
    } else {
        ERROR_LOG_STR("%s", STRING_START_ABILITY_NG.c_str());
    }
    DEBUG_LOG_STR("result %d", result);
    ClearWant(&want);
    return (result == 0) ? OHOS::ERR_OK : OHOS::ERR_INVALID_VALUE;
#else
    ERROR_LOG_STR("ability_lite unavailable, cannot start ability");
    return OHOS::ERR_INVALID_VALUE;
#endif
}

}  // namespace WuKong
}  // namespace OHOS
