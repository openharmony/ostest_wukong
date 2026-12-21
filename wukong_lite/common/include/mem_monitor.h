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

#ifndef TEST_WUKONG_MEM_MONITOR_H_LITE
#define TEST_WUKONG_MEM_MONITOR_H_LITE

#include <cstddef>

#include "wukong_define.h"

namespace OHOS {
namespace WuKong {

const size_t DEFAULT_MEM_THRESHOLD = 5UL * 1024UL * 1024UL;

/**
 * @brief small system memory threshold monitor: detect available memory, exit when below reserved threshold).
 */
class MemMonitor {
public:
    explicit MemMonitor(size_t thresholdBytes = DEFAULT_MEM_THRESHOLD);
    ~MemMonitor() = default;

    /**
     * @brief 检查可用内存是否高于预留阈值。
     * @return true 可用充足；false 低于阈值（应降级/退出）。
     */
    bool CheckThreshold();

    /**
     * @brief 获取当前可用内存（字节）。
     * @return 可用内存字节数；读取失败返回 0。
     */
    size_t GetAvailableMem();

    /**
     * @brief 获取预留阈值。
     */
    size_t GetThreshold() const
    {
        return thresholdBytes_;
    }

private:
    size_t thresholdBytes_;
};
}  // namespace WuKong
}  // namespace OHOS
#endif
