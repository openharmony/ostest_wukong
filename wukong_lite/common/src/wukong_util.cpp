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

#include "wukong_util.h"

#include <cstdio>
#include <dirent.h>
#include <cerrno>
#include <fcntl.h>
#include <iostream>
#include <fstream>
#include <set>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <sys/select.h>
#include <string>
#include <algorithm>
#include <unistd.h>
#include <vector>
#include <ctime>

#include "cJSON.h"

#ifdef HAS_BUNDLE_FRAMEWORK_LITE
#include "bundle_manager.h"
#include "ability_info.h"
#include "bundle_info.h"
#endif

#ifdef HAS_ARKUI_UI_LITE
#include "screen.h"
#endif

#include "wukong_define.h"


namespace OHOS {
namespace WuKong {
using namespace std;

void SplitStr(const std::string &src, const std::string &sep,
              std::vector<std::string> &out)
{
    out.clear();
    if (sep.empty()) {
        out.push_back(src);
        return;
    }
    size_t start = 0;
    size_t pos = 0;
    while ((pos = src.find(sep, start)) != std::string::npos) {
        out.push_back(src.substr(start, pos - start));
        start = pos + sep.length();
    }
    out.push_back(src.substr(start));
}

WuKongUtil& WuKongUtil::GetInstance()
{
    static WuKongUtil instance;
    return instance;
}

void WuKongUtil::EnsureDirExists(const std::string &dirStr)
{
    DIR *dir = opendir(dirStr.c_str());
    if (dir != nullptr) {
        closedir(dir);
        return;
    }
    if (mkdir(dirStr.c_str(), S_IROTH | S_IRWXU | S_IRWXG) != 0) {
        dir = opendir(dirStr.c_str());
        if (dir == nullptr) {
            std::cerr << "failed to create dir: " << dirStr << std::endl;
            return;
        }
        closedir(dir);
    }
}

WuKongUtil::WuKongUtil()
{
    DEBUG_LOG_STR("START");
    const int timeBufsize = 32;
    char fileNameBuf[timeBufsize] = {0};
    time_t currentTime = time(0);
    uint32_t res = 0;
    std::string startRunTime;

    if (currentTime > 0) {
        tm timeResult = {0};
        localtime_r(&currentTime, &timeResult);
        res = strftime(fileNameBuf, timeBufsize, "%Y%m%d_%H%M%S", &timeResult);
    }
    if (res > 0) {
        startRunTime = std::string(fileNameBuf);
    } else {
        startRunTime = "unvalid_time";
    }
    curDir_ = std::string(GetTmpDir()) + "/wukong/" + startRunTime + "/";
    DEBUG_LOG_STR("common dir{%s}", curDir_.c_str());
    std::string dirStr = "/";
    std::vector<std::string> strs;
    SplitStr(curDir_, "/", strs);
    for (auto str : strs) {
        dirStr.append(str);
        dirStr.append("/");
        EnsureDirExists(dirStr);
    }
    DEBUG_LOG_STR("%s", startRunTime.c_str());
    DEBUG_LOG_STR("END");
}

/**
 * @brief: release util
 */
WuKongUtil::~WuKongUtil()
{
    DEBUG_LOG_STR("START");
}

ErrCode WuKongUtil::GetAllAppInfo()
{
    bundleList_.clear();
    abilityList_.clear();
    validBundleList_.clear();
#ifdef HAS_BUNDLE_FRAMEWORK_LITE
    BundleInfo *bundleInfos = nullptr;
    int32_t len = 0;
    uint8_t result = GetBundleInfos(1, &bundleInfos, &len);
    DEBUG_LOG_STR("GetBundleInfos: result (%u), count (%d)", result, len);
    if (result != 0 || bundleInfos == nullptr || len <= 0) {
        if (bundleInfos != nullptr) {
            free(bundleInfos);
        }
        WARN_LOG_STR("GetBundleInfos unavailable, fallback to scanning /storage/app/run/");
        return GetAllAppInfoFromDisk();
    }
    try {
        for (int32_t i = 0; i < len; i++) {
            if (bundleInfos[i].bundleName == nullptr) {
                continue;
            }
            AddAbilitiesFromBundle(bundleInfos[i]);
        }
    } catch (...) {
        ERROR_LOG_STR("GetAllAppInfo: exception during AddBundleEntry");
    }
    for (int32_t i = 0; i < len; i++) {
        ClearBundleInfo(&bundleInfos[i]);
    }
    free(bundleInfos);
    return OHOS::ERR_OK;
#else
    return GetAllAppInfoFromDisk();
#endif
}

ErrCode WuKongUtil::GetAllAppInfoFromDisk()
{
    const char *appRunDir = "/storage/app/run";
    DIR *dir = opendir(appRunDir);
    if (dir == nullptr) {
        WARN_LOG_STR("cannot open /storage/app/run/, continue without app list");
        return OHOS::ERR_OK;
    }
    struct dirent *entry = nullptr;
    while ((entry = readdir(dir)) != nullptr) {
        if (entry->d_name[0] == '.') {
            continue;
        }
        std::string bundleName(entry->d_name);
        std::string bundlePath = std::string(appRunDir) + "/" + bundleName;
        DIR *moduleDir = opendir(bundlePath.c_str());
        if (moduleDir == nullptr) {
            continue;
        }
        bool foundAbility = false;
        struct dirent *moduleEntry = nullptr;
        while ((moduleEntry = readdir(moduleDir)) != nullptr) {
            if (moduleEntry->d_name[0] == '.') {
                continue;
            }
            std::string configPath = bundlePath + "/" + moduleEntry->d_name + "/config.json";
            ParseAbilityFromConfig(configPath, bundleName, foundAbility);
        }
        closedir(moduleDir);
        if (!foundAbility) {
            WARN_LOG_STR("no config.json found for bundle: %s, skip", bundleName.c_str());
        }
    }
    closedir(dir);
    return OHOS::ERR_OK;
}

void WuKongUtil::AddBundleEntry(const std::string &bundleName, const std::string &abilityName)
{
    bundleList_.push_back(bundleName);
    abilityList_.push_back(abilityName);
    if (FindElement(blockList_, bundleName) == INVALIDVALUE) {
        validBundleList_.push_back(bundleName);
    }
}

#ifdef HAS_BUNDLE_FRAMEWORK_LITE
void WuKongUtil::AddAbilitiesFromBundle(const BundleInfo &info)
{
    std::string bundleName(info.bundleName);
    if (info.numOfAbility <= 0 || info.abilityInfos == nullptr) {
        AddBundleEntry(bundleName, "");
        return;
    }
    for (int32_t j = 0; j < info.numOfAbility; j++) {
        std::string abilityName = info.abilityInfos[j].name != nullptr
            ? std::string(info.abilityInfos[j].name) : "";
        AddBundleEntry(bundleName, abilityName);
    }
}
#endif

void WuKongUtil::ParseAbilityFromConfig(const std::string &configPath, const std::string &bundleName, bool &found)
{
    std::ifstream ifs(configPath);
    if (!ifs.is_open()) {
        return;
    }
    std::string content((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());
    ifs.close();
    cJSON *root = cJSON_Parse(content.c_str());
    if (root == nullptr) {
        return;
    }
    cJSON *moduleObj = cJSON_GetObjectItem(root, "module");
    if (moduleObj == nullptr) {
        cJSON_Delete(root);
        return;
    }
    cJSON *abilities = cJSON_GetObjectItem(moduleObj, "abilities");
    if (!cJSON_IsArray(abilities)) {
        cJSON_Delete(root);
        return;
    }
    cJSON *ability = nullptr;
    try {
        cJSON_ArrayForEach(ability, abilities) {
            cJSON *nameItem = cJSON_GetObjectItem(ability, "name");
            if (nameItem == nullptr || !cJSON_IsString(nameItem) || nameItem->valuestring == nullptr) {
                continue;
            }
            AddBundleEntry(bundleName, std::string(nameItem->valuestring));
            found = true;
        }
    } catch (...) {
        ERROR_LOG_STR("ParseAbilityFromConfig: exception during AddBundleEntry");
    }
    cJSON_Delete(root);
}

void WuKongUtil::GetBundleList(std::vector<std::string> &bundlelist, std::vector<std::string> &abilitylist)
{
    if (bundleList_.size() == 0) {
        GetAllAppInfo();
    }
    bundlelist = bundleList_;
    abilitylist = abilityList_;
}

uint32_t WuKongUtil::FindElement(std::vector<std::string> &bundleList, std::string key)
{
    auto it = find(bundleList.begin(), bundleList.end(), key);
    if (it != bundleList.end()) {
        return distance(bundleList.begin(), it);
    }
    return INVALIDVALUE;
}

ErrCode WuKongUtil::CheckListConflict(const std::vector<std::string> &list, const std::vector<std::string> &other)
{
    if (list.empty()) {
        return OHOS::ERR_OK;
    }
    std::set<std::string> setOther(other.begin(), other.end());
    for (const auto &item : list) {
        if (setOther.find(item) != setOther.end()) {
            ERROR_LOG_STR("invalid param:please check params of '-p' and '-b'");
            return OHOS::ERR_INVALID_VALUE;
        }
    }
    return OHOS::ERR_OK;
}

ErrCode WuKongUtil::SetAllowList(const std::string &optarg)
{
    SplitStr(optarg, ",", allowList_);
    GetAllAppInfo();
    ErrCode result = OHOS::ERR_OK;
    for (uint32_t i = 0; i < allowList_.size(); i++) {
        uint32_t index = FindElement(bundleList_, allowList_[i]);
        if (index == INVALIDVALUE) {
            ERROR_LOG_STR("bundle name '%s' is not be included in all bundles", allowList_[i].c_str());
            result = OHOS::ERR_INVALID_VALUE;
        }
    }
    if (result == OHOS::ERR_OK) {
        std::set<std::string> s(allowList_.begin(), allowList_.end());
        allowList_.assign(s.begin(), s.end());
        result = CheckListConflict(allowList_, blockList_);
    }
    return result;
}

ErrCode WuKongUtil::SetBlockList(const std::string &optarg)
{
    SplitStr(optarg, ",", blockList_);
    GetAllAppInfo();
    ErrCode result = OHOS::ERR_OK;
    for (uint32_t i = 0; i < blockList_.size(); i++) {
        uint32_t index = FindElement(bundleList_, blockList_[i]);
        if (index == INVALIDVALUE) {
            ERROR_LOG_STR("bundle name '%s' is not be included in all bundles", blockList_[i].c_str());
            result = OHOS::ERR_INVALID_VALUE;
        }
    }
    if (result == OHOS::ERR_OK) {
        std::set<std::string> s(blockList_.begin(), blockList_.end());
        blockList_.assign(s.begin(), s.end());
        result = CheckListConflict(blockList_, allowList_);
    }
    return result;
}

void WuKongUtil::GetAllowList(std::vector<std::string> &allowList)
{
    allowList = allowList_;
}

void WuKongUtil::GetValidBundleList(std::vector<std::string> &validbundlelist)
{
    validbundlelist = validBundleList_;
}

ErrCode WuKongUtil::GetScreenSize(int32_t &width, int32_t &height)
{
    const int32_t maxScreenSize = 10000;
    if (screenWidth_ == -1 || screenHeight_ == -1) {
#ifdef HAS_ARKUI_UI_LITE
        Screen &screen = Screen::GetInstance();
        screenWidth_ = screen.GetWidth();
        screenHeight_ = screen.GetHeight();
        DEBUG_LOG_STR("screen size from Screen API: %dx%d", screenWidth_, screenHeight_);
#endif
        if (screenWidth_ <= 0 || screenHeight_ <= 0) {
            std::ifstream fbFile("/sys/class/graphics/fb0/virtual_size");
            if (fbFile.is_open()) {
                char comma = ',';
                fbFile >> screenWidth_ >> comma >> screenHeight_;
                DEBUG_LOG_STR("screen size from sysfs: %dx%d", screenWidth_, screenHeight_);
            }
        }
        if (screenWidth_ <= 0 || screenHeight_ <= 0) {
            ERROR_LOG_STR("get screen size failed");
            return OHOS::ERR_NO_INIT;
        }
        if (screenWidth_ > maxScreenSize || screenHeight_ > maxScreenSize) {
            ERROR_LOG_STR("screen size too large, likely sysfs error: %dx%d", screenWidth_, screenHeight_);
            return OHOS::ERR_NO_INIT;
        }
    }
    width = screenWidth_;
    height = screenHeight_;
    return OHOS::ERR_OK;
}

std::string WuKongUtil::GetCurrentTestDir()
{
    return curDir_;
}

int WuKongUtil::ReadPipeWithTimeout(int fd, std::string *output, int timeoutSec)
{
    char buf[256];
    int waitSec = 0;
    int result = 0;
    bool done = false;
    while (!done) {
        fd_set fds;
        FD_ZERO(&fds);
        FD_SET(fd, &fds);
        struct timeval tv = {EXECCMD_POLL_INTERVAL, 0};
        int ret = select(fd + 1, &fds, nullptr, nullptr, &tv);
        if (ret > 0) {
            ssize_t n = read(fd, buf, sizeof(buf));
            if (n > 0 && output != nullptr) {
                output->append(buf, n);
            }
            if (n <= 0 && (n == 0 || errno != EINTR)) {
                done = true;
            }
        } else if (ret == 0) {
            waitSec += EXECCMD_POLL_INTERVAL;
            if (waitSec >= timeoutSec) {
                result = -1;
                done = true;
            }
        } else if (errno != EINTR) {
            done = true;
        }
    }
    return result;
}

int WuKongUtil::ExecCmd(const std::string &cmd, std::string *output)
{
    DEBUG_LOG_STR("Run %s", cmd.c_str());
    FILE *fp = popen(cmd.c_str(), "r");
    if (fp == nullptr) {
        ERROR_LOG_STR("popen failed, cmd: %s", cmd.c_str());
        return -1;
    }
    int fd = fileno(fp);
    if (output != nullptr) {
        output->clear();
    }
    int ret = ReadPipeWithTimeout(fd, output, EXECCMD_TIMEOUT_SECONDS);
    if (ret == -1) {
        ERROR_LOG_STR("ExecCmd timeout (%ds), cmd: %s", EXECCMD_TIMEOUT_SECONDS, cmd.c_str());
        fclose(fp);
        return -1;
    }
    int status = pclose(fp);
    if (status == -1) {
        ERROR_LOG_STR("pclose failed, cmd: %s", cmd.c_str());
        return -1;
    }
    return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}

unsigned int WuKongUtil::Generate(unsigned int upperBound)
{
    if (upperBound == 0) {
        return 0;
    }
    return WkRandom(upperBound);
}

int WuKongUtil::RangeGenerate(int lowerBound, int upperBound)
{
    unsigned int range = std::abs(static_cast<long>(lowerBound) - static_cast<long>(upperBound));
    auto randomIndex = Generate(range);
    return std::min(lowerBound, upperBound) + randomIndex;
}

std::string WuKongUtil::GetPositionStr(int32_t x, int32_t y)
{
    return std::to_string(x) + " " + std::to_string(y);
}

SingleInstanceGuard::~SingleInstanceGuard()
{
    Release();
}

bool SingleInstanceGuard::TryAcquire()
{
    lockFd_ = open(WUKONG_LOCK_FILE, O_CREAT | O_RDWR, LOCK_FILE_MODE);
    if (lockFd_ < 0) {
        ERROR_LOG_STR("cannot create lock file, abort to prevent multi-instance");
        return false;
    }
    if (flock(lockFd_, LOCK_EX | LOCK_NB) != 0) {
        if (errno == EWOULDBLOCK || errno == EAGAIN) {
            close(lockFd_);
            lockFd_ = -1;
            return false;
        }
        ERROR_LOG_STR("flock failed with unexpected errno: %d", errno);
        close(lockFd_);
        lockFd_ = -1;
        return false;
    }
    return true;
}

void SingleInstanceGuard::Release()
{
    if (lockFd_ >= 0) {
        flock(lockFd_, LOCK_UN);
        close(lockFd_);
        lockFd_ = -1;
    }
}

}  // namespace WuKong
}  // namespace OHOS
