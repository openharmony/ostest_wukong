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
#ifndef TEST_WUKONG_WUKONG_LOGGER_H_LITE
#define TEST_WUKONG_WUKONG_LOGGER_H_LITE

#include <atomic>
#include <condition_variable>
#include <mutex>
#include <queue>
#include <string>
#include <thread>

#include "wukong_define.h"

namespace OHOS {
namespace WuKong {
enum LOG_LEVEL {
    LOG_LEVEL_DEBUG = 0,
    LOG_LEVEL_INFO,
    LOG_LEVEL_WARN,
    LOG_LEVEL_ERROR,
};

enum WK_LOG_OUTPUT_TYPE {
    STD_OUTPUT = 0x0001,
    FILE_OUTPUT = 0x0002,
    HILOG_OUTPUT = 0x0004,
};

class WuKongLogger {
public:
    static WuKongLogger& GetInstance();

    void SetLevel(LOG_LEVEL level)
    {
        outputLevel_ = level;
    }
    bool Start();
    void Stop();
    void Print(LOG_LEVEL level, const char *format, ...);

private:
    WuKongLogger();
    ~WuKongLogger();
    WuKongLogger(const WuKongLogger&) = delete;
    WuKongLogger& operator=(const WuKongLogger&) = delete;

    class PrinterThread {
    public:
        void Start();
        bool IsRunning() const { return running_.load(); }
        void NotifyExitSync();
        bool Run();
    private:
        std::thread thread_;
        std::atomic<bool> running_{false};
    };

    class LogInfo {
    public:
        std::string logStr_;
        LOG_LEVEL level_;
    };

    void OutputLog(LogInfo &logInfo);

    std::atomic<LOG_LEVEL> outputLevel_{LOG_LEVEL_INFO};
#ifdef HAS_HILOG_LITE
    uint32_t outputType_ = STD_OUTPUT | FILE_OUTPUT | HILOG_OUTPUT;
#else
    uint32_t outputType_ = STD_OUTPUT | FILE_OUTPUT;
#endif
    std::string logFileName_ = "";
    std::mutex mtxQueue_;
    std::queue<LogInfo> bufferQueue_;
    std::atomic<bool> printerRunning_ = false;
    PrinterThread logPrinter_;
    std::mutex mtxThreadWait_;
    std::condition_variable cvWaitPrint_;
};
}  // namespace WuKong
}  // namespace OHOS

#endif
