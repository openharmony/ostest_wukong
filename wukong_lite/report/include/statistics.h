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

#ifndef WUKONG_LITE_STATISTICS_H
#define WUKONG_LITE_STATISTICS_H

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace OHOS {
namespace WuKong {

enum StatsEventResult {
    STATS_RESULT_SUCCESS = 0,
    STATS_RESULT_FAILED = 1,
};

struct EventStatsRecord {
    std::string eventType;
    uint32_t totalTimes = 0;
    uint32_t successTimes = 0;
    uint32_t failedTimes = 0;
};

class Statistics {
public:
    Statistics();
    ~Statistics();

    void RecordEvent(const std::string &eventType, uint32_t result);

    void GetReport(std::vector<EventStatsRecord> &records) const;

    uint32_t GetTotalCount() const;

    void Clear();

private:
    std::map<std::string, EventStatsRecord> records_;
    uint32_t totalCount_;
};

}  // namespace WuKong
}  // namespace OHOS

#endif
