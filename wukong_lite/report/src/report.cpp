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

#include "report.h"

#include <dirent.h>
#include <cerrno>
#include <ctime>
#include <fstream>
#include <memory>
#include <poll.h>
#include <sys/inotify.h>
#include <sys/stat.h>
#include <unistd.h>

#include "wukong_define.h"

namespace OHOS {
namespace WuKong {

namespace {
constexpr int INOTIFY_BUF_ALIGN = 8;
constexpr int POLL_TIMEOUT_MS = 500;
constexpr int EVENT_BUF_LEN = 4096;
}

Report &Report::GetInstance()
{
    static Report instance;
    return instance;
}

Report::Report()
    : seed_(0), started_(false), finished_(false), crashListenerRunning_(false)
{
    hilogDir_ = HILOG_DIR;
}

Report::~Report()
{
    StopCrashListener();
}

void Report::Start(const std::string &testDir, uint32_t seed)
{
    if (started_) {
        return;
    }
    reportDir_ = testDir;
    seed_ = seed;
    finished_ = false;
    stats_.Clear();
    copiedHilogFiles_.clear();
    started_ = true;

    crashDir_ = reportDir_ + "exception/";
    hilogDestDir_ = reportDir_ + "hilog/";
    leakDestDir_ = reportDir_ + "leak/";
    if (mkdir(crashDir_.c_str(), S_IRWXU | S_IRWXG | S_IROTH) != 0 && errno != EEXIST) {
        WARN_LOG_STR("mkdir exception dir failed: %s", crashDir_.c_str());
    }
    if (mkdir(hilogDestDir_.c_str(), S_IRWXU | S_IRWXG | S_IROTH) != 0 && errno != EEXIST) {
        WARN_LOG_STR("mkdir hilog dir failed: %s", hilogDestDir_.c_str());
    }
    if (mkdir(leakDestDir_.c_str(), S_IRWXU | S_IRWXG | S_IROTH) != 0 && errno != EEXIST) {
        WARN_LOG_STR("mkdir leak dir failed: %s", leakDestDir_.c_str());
    }

    StartCrashListener();
    ScanHilogIncremental();
    INFO_LOG_STR("Report started, dir: %s", reportDir_.c_str());
}

void Report::RecordInput(const std::string &eventType, uint32_t result)
{
    if (!started_ || finished_) {
        return;
    }
    std::lock_guard<std::mutex> lock(mtx_);
    stats_.RecordEvent(eventType, result);
}

void Report::Finish()
{
    if (!started_ || finished_) {
        return;
    }
    finished_ = true;

    WriteCsvReport();
    ExportHilog();
    ExportLeakLogs();
    StopCrashListener();

    INFO_LOG_STR("Report finished, dir: %s", reportDir_.c_str());
    started_ = false;
}

void Report::WriteCsvRow(std::ofstream &ofs, const EventStatsRecord &r, uint32_t totalCount)
{
    double successRate = (r.totalTimes > 0)
        ? (static_cast<double>(r.successTimes) * 100.0 / r.totalTimes) : 0.0;
    double proportion = (totalCount > 0)
        ? (static_cast<double>(r.totalTimes) * 100.0 / totalCount) : 0.0;
    ofs << r.eventType << "," << r.totalTimes << "," << r.successTimes << ","
        << r.failedTimes << "," << successRate << "%," << proportion << "%" << std::endl;
}

void Report::WriteCsvReport()
{
    std::string csvPath = reportDir_ + "wukong_report.csv";
    std::ofstream ofs(csvPath);
    if (!ofs.is_open()) {
        ERROR_LOG_STR("cannot open report file: %s", csvPath.c_str());
        return;
    }
    ofs << "# WuKong Lite Test Report" << std::endl;
    ofs << "# Seed: " << seed_ << std::endl;
    time_t now = time(nullptr);
    struct tm tmResult = {0};
    localtime_r(&now, &tmResult);
    char timeBuf[64] = {0};
    size_t fmtRet = strftime(timeBuf, sizeof(timeBuf), "%Y-%m-%d %H:%M:%S", &tmResult);
    if (fmtRet == 0) {
        timeBuf[0] = '\0';
    }
    ofs << "# Time: " << timeBuf << std::endl << std::endl;
    ofs << "type,total,success,failed,successRate,proportion" << std::endl;

    std::vector<EventStatsRecord> records;
    uint32_t totalCount = 0;
    {
        std::lock_guard<std::mutex> lock(mtx_);
        stats_.GetReport(records);
        totalCount = stats_.GetTotalCount();
    }
    for (const auto &r : records) {
        WriteCsvRow(ofs, r, totalCount);
    }
    ofs << std::endl << "# Total events: " << totalCount << std::endl;
    ofs.close();
    INFO_LOG_STR("CSV report written to %s", csvPath.c_str());
}

void Report::ScanHilogIncremental()
{
    DIR *dir = opendir(hilogDir_.c_str());
    if (dir == nullptr) {
        return;
    }
    auto dirGuard = std::unique_ptr<DIR, decltype(&closedir)>(dir, closedir);

    std::lock_guard<std::mutex> lock(mtx_);
    struct dirent *entry = nullptr;
    while ((entry = readdir(dir)) != nullptr) {
        if (entry->d_name[0] == '.') {
            continue;
        }
        std::string filename(entry->d_name);
        if (copiedHilogFiles_.find(filename) != copiedHilogFiles_.end()) {
            continue;
        }
        std::string srcPath = hilogDir_ + "/" + filename;
        std::string destPath = hilogDestDir_ + filename;
        std::ifstream src(srcPath, std::ios::binary);
        if (!src.is_open()) {
            continue;
        }
        std::ofstream dst(destPath, std::ios::binary);
        if (!dst.is_open()) {
            src.close();
            continue;
        }
        dst << src.rdbuf();
        src.close();
        dst.close();
        copiedHilogFiles_.insert(filename);
        DEBUG_LOG_STR("hilog exported: %s", filename.c_str());
    }
}

void Report::ExportHilog()
{
    ScanHilogIncremental();
}

void Report::ExportLeakLogs()
{
    const char *leakDirs[] = {MEM_LEAK_DIR, THREAD_LEAK_DIR, FD_LEAK_DIR};
    for (size_t i = 0; i < sizeof(leakDirs) / sizeof(leakDirs[0]); i++) {
        DIR *dir = opendir(leakDirs[i]);
        if (dir == nullptr) {
            continue;
        }
        auto dirGuard = std::unique_ptr<DIR, decltype(&closedir)>(dir, closedir);
        std::string leakDirName(leakDirs[i]);
        std::string baseName = leakDirName.substr(leakDirName.find_last_of('/') + 1);
        std::string subDir = leakDestDir_ + baseName + "/";
        if (mkdir(subDir.c_str(), S_IRWXU | S_IRWXG | S_IROTH) != 0 && errno != EEXIST) {
            WARN_LOG_STR("mkdir leak subdir failed: %s", subDir.c_str());
        }
        struct dirent *entry = nullptr;
        while ((entry = readdir(dir)) != nullptr) {
            if (entry->d_name[0] == '.') {
                continue;
            }
            std::string srcPath = std::string(leakDirs[i]) + "/" + entry->d_name;
            std::string destPath = subDir + entry->d_name;
            CopyFile(srcPath, destPath, baseName, entry->d_name);
        }
    }
}

void Report::StartCrashListener()
{
    struct stat st;
    if (stat(CRASH_DIR, &st) != 0) {
        WARN_LOG_STR("crash dir not found: %s", CRASH_DIR);
        return;
    }
    crashListenerRunning_ = true;
    crashThread_ = std::thread(&Report::ListenCrashDir, this);
}

void Report::ProcessCrashEvent(const char *filename)
{
    std::string srcPath = std::string(CRASH_DIR) + "/" + filename;
    std::string destPath = crashDir_ + filename;
    std::ifstream src(srcPath, std::ios::binary);
    if (!src.is_open()) {
        return;
    }
    std::ofstream dst(destPath, std::ios::binary);
    if (dst.is_open()) {
        dst << src.rdbuf();
        bool ok = dst.good();
        dst.close();
        if (ok) {
            DEBUG_LOG_STR("crash file exported: %s", filename);
        } else {
            ERROR_LOG_STR("crash file copy incomplete: %s", filename);
        }
    }
    src.close();
    ScanHilogIncremental();
}

void Report::CopyFile(const std::string &srcPath, const std::string &destPath,
                      const std::string &baseName, const char *dname)
{
    std::ifstream src(srcPath, std::ios::binary);
    if (!src.is_open()) {
        return;
    }
    std::ofstream dst(destPath, std::ios::binary);
    if (!dst.is_open()) {
        src.close();
        return;
    }
    dst << src.rdbuf();
    bool ok = dst.good();
    dst.close();
    if (ok) {
        DEBUG_LOG_STR("leak log exported: %s/%s", baseName.c_str(), dname);
    }
    src.close();
}

void Report::ListenCrashDir()
{
    int fd = inotify_init1(IN_NONBLOCK);
    if (fd < 0) {
        ERROR_LOG_STR("inotify_init failed");
        return;
    }

    int wd = inotify_add_watch(fd, CRASH_DIR, IN_CLOSE_WRITE);
    if (wd < 0) {
        ERROR_LOG_STR("inotify_add_watch failed: %s", CRASH_DIR);
        close(fd);
        return;
    }

    alignas(INOTIFY_BUF_ALIGN) char buf[EVENT_BUF_LEN];
    struct pollfd pfd;
    pfd.fd = fd;
    pfd.events = POLLIN;

    int pollCount = 0;
    while (crashListenerRunning_) {
        int ret = poll(&pfd, 1, POLL_TIMEOUT_MS);
        pollCount++;
        if (ret <= 0) {
            if (pollCount % HILOG_SCAN_INTERVAL == 0) {
                ScanHilogIncremental();
            }
            continue;
        }
        ssize_t len = read(fd, buf, sizeof(buf));
        if (len <= 0) {
            continue;
        }
        ssize_t i = 0;
        while (i + static_cast<ssize_t>(sizeof(struct inotify_event)) <= len) {
            struct inotify_event *event = reinterpret_cast<struct inotify_event *>(&buf[i]);
            uint32_t eventLen = event->len;
            if (eventLen > 0 && eventLen < sizeof(buf) &&
                i + static_cast<ssize_t>(sizeof(struct inotify_event) + eventLen) <= len) {
                ProcessCrashEvent(event->name);
            }
            i += sizeof(struct inotify_event) + eventLen;
        }
    }

    inotify_rm_watch(fd, wd);
    close(fd);
}

void Report::StopCrashListener()
{
    if (!crashListenerRunning_) {
        return;
    }
    crashListenerRunning_ = false;
    if (crashThread_.joinable()) {
        crashThread_.join();
    }
}

}  // namespace WuKong
}  // namespace OHOS
