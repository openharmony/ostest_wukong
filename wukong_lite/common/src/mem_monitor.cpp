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

#include "mem_monitor.h"

#include <fstream>

namespace OHOS {
namespace WuKong {

MemMonitor::MemMonitor(size_t thresholdBytes) : thresholdBytes_(thresholdBytes) {}

size_t MemMonitor::GetAvailableMem()
{
    std::ifstream memFile("/proc/meminfo");
    if (!memFile.is_open()) {
        ERROR_LOG_STR("open /proc/meminfo failed");
        return 0;
    }
    std::string key;
    size_t valueKb = 0;
    std::string unit;
    while (memFile >> key >> valueKb >> unit) {
        if (key == "MemAvailable:") {
            return valueKb * 1024UL;
        }
    }
    ERROR_LOG_STR("MemAvailable not found in /proc/meminfo");
    return 0;
}

bool MemMonitor::CheckThreshold()
{
    size_t available = GetAvailableMem();
    if (available == 0) {
        ERROR_LOG_STR("available memory unknown, stop test");
        return false;
    }
    DEBUG_LOG_STR("available mem: (%zu) bytes, threshold: (%zu) bytes", available, thresholdBytes_);
    return available >= thresholdBytes_;
}
}  // namespace WuKong
}  // namespace OHOS
