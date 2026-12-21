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

#ifndef TEST_WUKONG_APP_MANAGER_H_LITE
#define TEST_WUKONG_APP_MANAGER_H_LITE

#include <string>

#include "wukong_define.h"

namespace OHOS {
namespace WuKong {
class AppManager {
public:
    static AppManager& GetInstance();
    ErrCode StartAbilityByBundleInfo(std::string abilityName, std::string bundleName);
private:
    AppManager() = default;
    ~AppManager() = default;
    AppManager(const AppManager&) = delete;
    AppManager& operator=(const AppManager&) = delete;
};
}  // namespace WuKong
}  // namespace OHOS
#endif
