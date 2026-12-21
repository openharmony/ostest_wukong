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

#include "wukong_logger.h"

#include <chrono>
#include <cstdarg>
#include <cstring>
#include <ctime>
#include <fstream>

#ifdef HAS_HILOG_LITE
#include "log.h"
#endif
#include <iostream>

#include "wukong_define.h"
#include "wukong_util.h"

namespace OHOS {
namespace WuKong {
namespace {
const int LOG_CONTENT_LENGTH = 256;
const int LOG_PRINTER_TIMEOUT = 500;
}  // namespace

WuKongLogger::WuKongLogger() : logPrinter_()
{ /* init buf */
}

WuKongLogger::~WuKongLogger()
{
    if (outputLevel_ <= LOG_LEVEL_DEBUG) {
        std::cout << "Logger::~Logger" << std::endl;
    }

    Stop();
    std::cout << "WuKongLogger::~WuKongLogger" << std::endl;
}

WuKongLogger& WuKongLogger::GetInstance()
{
    static WuKongLogger instance;
    return instance;
}

bool WuKongLogger::Start()
{
    if (outputLevel_ <= LOG_LEVEL_DEBUG) {
        std::cout << "Logger::Start" << std::endl;
    }

    printerRunning_ = true;
    logFileName_ = WuKongUtil::GetInstance().GetCurrentTestDir() + "wukong.log";

    if (logPrinter_.IsRunning()) {
        DEBUG_LOG_STR("Logger already started");
        return true;
    }

    logPrinter_.Start();
    return true;
}

void WuKongLogger::Stop()
{
    if (outputLevel_ <= LOG_LEVEL_DEBUG) {
        std::cout << "Logger::Stop" << std::endl;
    }
    printerRunning_ = false;
    cvWaitPrint_.notify_all();
    logPrinter_.NotifyExitSync();
}

void WuKongLogger::Print(LOG_LEVEL level, const char *format, ...)
{
    if (!printerRunning_) {
        return;
    }
    char writeBuf[LOG_CONTENT_LENGTH] = {0};
    {
        if (level < outputLevel_) {
            return;
        }
        va_list args;
        va_start(args, format);
        int ret = __builtin_vsnprintf(writeBuf, LOG_CONTENT_LENGTH, format, args);
        if (ret < 0) {
            va_end(args);
            return;
        }
        va_end(args);
    }

    LogInfo logInfo;
    if (outputLevel_ <= LOG_LEVEL_DEBUG) {
        time_t currentTime = time(0);
        struct tm tmResult = {0};
        localtime_r(&currentTime, &tmResult);
        char timeBuf[64] = {0};
        strftime(timeBuf, sizeof(timeBuf), "%a %b %d %H:%M:%S %Y", &tmResult);
        logInfo.logStr_.append(timeBuf);
        logInfo.logStr_.append(" : ");
    }
    logInfo.logStr_.append(writeBuf, strlen(writeBuf));
    logInfo.level_ = level;
    if (outputLevel_ <= LOG_LEVEL_DEBUG) {
        std::cout << logInfo.logStr_ << std::endl;
    }

    {
        std::lock_guard<std::mutex> lock(mtxQueue_);
        if (bufferQueue_.size() < LOG_MAX_NUM) {
            bufferQueue_.push(logInfo);
        }
    }

    cvWaitPrint_.notify_all();
}

void WuKongLogger::OutputLog(LogInfo &logInfo)
{
    if (logInfo.level_ < outputLevel_) {
        return;
    }
    if ((outputType_ & STD_OUTPUT) && (outputLevel_ > LOG_LEVEL_DEBUG)) {
        std::cout << logInfo.logStr_ << std::endl;
    }
#ifdef HAS_HILOG_LITE
    if (outputType_ & HILOG_OUTPUT) {
        HILOG_INFO(LOG_CORE, "%{public}s", logInfo.logStr_.c_str());
    }
#endif
}

void WuKongLogger::PrinterThread::Start()
{
    if (thread_.joinable()) {
        thread_.join();
    }
    running_ = true;
    thread_ = std::thread(&PrinterThread::Run, this);
}

void WuKongLogger::PrinterThread::NotifyExitSync()
{
    if (thread_.joinable()) {
        thread_.join();
    }
}

bool WuKongLogger::PrinterThread::Run()
{
    WuKongLogger& self = WuKongLogger::GetInstance();
    if (!self.printerRunning_) {
        running_ = false;
        return false;
    }
    self.cvWaitPrint_.notify_all();
    std::unique_lock<std::mutex> lk(self.mtxThreadWait_);
    std::queue<LogInfo> tmpBuffer;
    std::ofstream printer(self.logFileName_);
    if (!printer.is_open()) {
        std::cout << "ERR: Logger printer file cannot open" << std::endl;
        running_ = false;
        return false;
    }
    printer << "WuKongLogger::PrinterThread::Run start" << std::endl;
    const auto timeout = std::chrono::milliseconds(LOG_PRINTER_TIMEOUT);
    while (true) {
        if (self.printerRunning_) {
            self.cvWaitPrint_.wait_for(lk, timeout,
                [&self]() { return !self.printerRunning_ || !self.bufferQueue_.empty(); });
        }
        {
            std::lock_guard<std::mutex> qlock(self.mtxQueue_);
            if (self.bufferQueue_.empty() && !self.printerRunning_) {
                break;
            }
            while (!self.bufferQueue_.empty()) {
                if (tmpBuffer.size() > LOG_MAX_NUM) {
                    break;
                }
                tmpBuffer.push(self.bufferQueue_.front());
                self.bufferQueue_.pop();
            }
        }
        while (!tmpBuffer.empty()) {
            auto logInfo = tmpBuffer.front();
            tmpBuffer.pop();
            if (self.outputType_ & FILE_OUTPUT) {
                printer << logInfo.logStr_ << std::endl;
            }
            self.OutputLog(logInfo);
        }
    }
    printer << "WuKongLogger::PrinterThread::Run end" << std::endl;
    printer.close();
    running_ = false;
    return false;
}

}  // namespace WuKong
}  // namespace OHOS
