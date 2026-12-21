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

#include "statistics.h"

namespace OHOS {
namespace WuKong {

Statistics::Statistics() : totalCount_(0) {}

Statistics::~Statistics() {}

void Statistics::RecordEvent(const std::string &eventType, uint32_t result)
{
    auto &record = records_[eventType];
    record.eventType = eventType;
    record.totalTimes++;
    if (result == STATS_RESULT_SUCCESS) {
        record.successTimes++;
    } else {
        record.failedTimes++;
    }
    totalCount_++;
}

void Statistics::GetReport(std::vector<EventStatsRecord> &records) const
{
    records.clear();
    for (const auto &pair : records_) {
        records.push_back(pair.second);
    }
}

uint32_t Statistics::GetTotalCount() const
{
    return totalCount_;
}

void Statistics::Clear()
{
    records_.clear();
    totalCount_ = 0;
}

}  // namespace WuKong
}  // namespace OHOS
