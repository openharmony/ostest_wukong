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

#ifndef TEST_WUKONG_UTIL_H_LITE
#define TEST_WUKONG_UTIL_H_LITE

#include <string>
#include <vector>
#include <cstdlib>

#include "wukong_define.h"

#ifdef HAS_BUNDLE_FRAMEWORK_LITE
#include "bundle_info.h"
#endif

namespace OHOS {
namespace WuKong {

inline const char *GetTmpDir()
{
    const char *tmp = getenv("TMPDIR");
    return (tmp != nullptr) ? tmp : "/storage/data/local/tmp";
}

class WuKongUtil {
public:
    static WuKongUtil& GetInstance();
    /**
     * @brief Get the All App Info object
     * @return Return ERR_OK on success, others on failure.
     */
    ErrCode GetAllAppInfo();

    /**
     * @brief to find  the location of the key bundle in the bundle list.
     * @param bundleList the bundlelist of test
     * @param key the key subscript in the bundle list.
     * @return the location of the key bundle in the bundlelist.
     */
    uint32_t FindElement(std::vector<std::string> &bundleList, std::string key);

    /**
     * @brief Set the Allow List.
     * @param optarg command string
     * @return Return ERR_OK on success, others on failure.
     */
    ErrCode SetAllowList(const std::string &optarg);

    /**
     * @brief Set the Block List.
     * @param optarg command string.
     * @return Return ERR_OK on success, others on failure.
     */
    ErrCode SetBlockList(const std::string &optarg);

    /**
     * @brief Get the Allow List of the test.
     * @param bundleNameArgs the Allow list.
     */
    void GetAllowList(std::vector<std::string> &Allowlist);

    /**
     * @brief Get the Bundle List of the test.
     * @param bundlelist
     * @param abilitylist
     */
    void GetBundleList(std::vector<std::string> &bundlelist, std::vector<std::string> &abilitylist);

    /**
     * @brief Get the list of the bundle list except for blockList.
     * @param validbundlelist  the list except for blockList
     */
    void GetValidBundleList(std::vector<std::string> &validbundlelist);

    /**
     * @brief get the size of screen.
     * @param width the width of screen.
     * @param height the height of screen.
     * @return Return ERR_OK on success, others on failure.
     */
    ErrCode GetScreenSize(int32_t &width, int32_t &height);

    /**
     * @brief get current test wukong base dir.
     * @return dir string
     */
    std::string GetCurrentTestDir();

    int ExecCmd(const std::string &cmd, std::string *output = nullptr);
    unsigned int Generate(unsigned int upperBound);
    int RangeGenerate(int lowerBound, int upperBound);
    std::string GetPositionStr(int32_t x, int32_t y);

private:
    WuKongUtil();
    ~WuKongUtil();
    WuKongUtil(const WuKongUtil&) = delete;
    WuKongUtil& operator=(const WuKongUtil&) = delete;
    ErrCode GetAllAppInfoFromDisk();
    void ParseAbilityFromConfig(const std::string &configPath, const std::string &bundleName, bool &found);
    ErrCode CheckListConflict(const std::vector<std::string> &list, const std::vector<std::string> &other);
    void AddBundleEntry(const std::string &bundleName, const std::string &abilityName);
#ifdef HAS_BUNDLE_FRAMEWORK_LITE
    void AddAbilitiesFromBundle(const BundleInfo &info);
#endif
    void EnsureDirExists(const std::string &dirStr);
    int ReadPipeWithTimeout(int fd, std::string *output, int timeoutSec);
    std::vector<std::string> bundleList_;
    std::vector<std::string> abilityList_;
    std::vector<std::string> validBundleList_;
    std::vector<std::string> allowList_;
    std::vector<std::string> blockList_ = {"com.ohos.devicemanagerui", "com.ohos.screenlock",
                                           "com.ohos.permissionmanager"};
    int32_t screenWidth_ = -1;
    int32_t screenHeight_ = -1;

    std::string curDir_;
};

class SingleInstanceGuard {
public:
    SingleInstanceGuard() = default;
    ~SingleInstanceGuard();

    bool TryAcquire();
    void Release();

private:
    int lockFd_ = -1;
};
}  // namespace WuKong
}  // namespace OHOS
#endif
