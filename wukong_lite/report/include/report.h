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

#ifndef WUKONG_LITE_REPORT_H
#define WUKONG_LITE_REPORT_H

#include <cstdint>
#include <fstream>
#include <string>
#include <thread>
#include <mutex>
#include <atomic>
#include <set>

#include "statistics.h"

namespace OHOS {
namespace WuKong {

class Report {
public:
    static Report &GetInstance();

    void Start(const std::string &testDir, uint32_t seed);

    void RecordInput(const std::string &eventType, uint32_t result);

    void Finish();

    void StopCrashListener();

private:
    Report();
    ~Report();
    Report(const Report &) = delete;
    Report &operator=(const Report &) = delete;

    void WriteCsvReport();
    void WriteCsvRow(std::ofstream &ofs, const EventStatsRecord &r, uint32_t totalCount);
    void ExportHilog();
    void ScanHilogIncremental();
    void StartCrashListener();
    void ListenCrashDir();
    void ProcessCrashEvent(const char *filename);
    void CopyFile(const std::string &srcPath, const std::string &destPath,
                  const std::string &baseName, const char *dname);
    void ExportLeakLogs();

    std::string reportDir_;
    std::string crashDir_;
    std::string hilogDir_;
    std::string hilogDestDir_;
    std::string leakDestDir_;
    uint32_t seed_;
    std::atomic<bool> started_;
    std::atomic<bool> finished_;

    Statistics stats_;

    std::atomic<bool> crashListenerRunning_;
    std::thread crashThread_;
    std::mutex mtx_;
    std::set<std::string> copiedHilogFiles_;

    static constexpr const char *HILOG_DIR = "/storage/data/log/hilog";
    static constexpr const char *CRASH_DIR = "/storage/data/log/faultlog/temp";
    static constexpr const char *MEM_LEAK_DIR = "/storage/data/log/reliability/resource_leak/memory_leak";
    static constexpr const char *THREAD_LEAK_DIR = "/storage/data/log/reliability/resource_leak/thread_leak";
    static constexpr const char *FD_LEAK_DIR = "/storage/data/log/reliability/resource_leak/fd_leak";
};

}  // namespace WuKong
}  // namespace OHOS

#endif
