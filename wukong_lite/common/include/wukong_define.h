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

#ifndef TEST_WUKONG_COMMON_H_LITE
#define TEST_WUKONG_COMMON_H_LITE

#include <string>
#include <vector>

#include "wukong_logger.h"

#include <sys/stat.h>
#include <random>

namespace OHOS {
using ErrCode = int;

constexpr ErrCode ERR_OK = 0;
constexpr ErrCode ERR_INVALID_VALUE = -2;
constexpr ErrCode ERR_NO_INIT = -3;

void SplitStr(const std::string &src, const std::string &sep,
              std::vector<std::string> &out);

namespace WuKong {
const uint32_t INVALIDVALUE = 0xFFFFFFFF;
const uint32_t LOG_MAX_NUM = 500;

const int ONE_MINUTE = 60000;
const int ONE_HUNDRED_PERCENT = 100;
const int SECONDS_PER_MINUTE = 60;
const int HILOG_SCAN_INTERVAL = 20;
const int EXECCMD_TIMEOUT_SECONDS = 5;
const int EXECCMD_POLL_INTERVAL = 1;
const mode_t LOCK_FILE_MODE = S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH;
const mode_t TMP_DIR_MODE = S_IRWXU | S_IRWXG | S_IRWXO;

inline unsigned int WkRandom(unsigned int upperBound)
{
    if (upperBound == 0) {
        return 0;
    }
    static std::mt19937 rng(std::random_device{}());
    return rng() % upperBound;
}

#define PARAM_COUNT_TIME_ERROR "has set '-T', can not set '-T' and '-c' at the same time"
#define PARAM_TIME_COUNT_ERROR "has set '-c', can not set '-c' and '-T' at the same time"

#define WUKONG_LOCK_FILE "/storage/data/local/tmp/wukong.lock"

// Log macros require __LINE__ and __func__ which only work as macros, not functions
#define DEBUG_LOG_STR(format, ...) \
    WuKongLogger::GetInstance().Print(LOG_LEVEL_DEBUG, "DBG : (%5d) %s : " format, __LINE__, __func__, ##__VA_ARGS__)
#define INFO_LOG_STR(format, ...) \
    WuKongLogger::GetInstance().Print(LOG_LEVEL_INFO, "INF : (%5d) %s : " format, __LINE__, __func__, ##__VA_ARGS__)
#define WARN_LOG_STR(format, ...) \
    WuKongLogger::GetInstance().Print(LOG_LEVEL_WARN, "WRN : (%5d) %s : " format, __LINE__, __func__, ##__VA_ARGS__)
#define ERROR_LOG_STR(format, ...) \
    WuKongLogger::GetInstance().Print(LOG_LEVEL_ERROR, "ERR : (%5d) %s : " format, __LINE__, __func__, ##__VA_ARGS__)
}  // namespace WuKong
}  // namespace OHOS
#endif
