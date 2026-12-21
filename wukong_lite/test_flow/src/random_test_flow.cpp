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

#include "random_test_flow.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cmath>
#include <ctime>
#include <getopt.h>
#include <sstream>
#include <string>
#include <unistd.h>

#include "report.h"
#include "wukong_define.h"
#include "wukong_util.h"

namespace OHOS {
namespace WuKong {
namespace {
const std::string RANDOM_TEST_HELP_MSG =
    "usage: wukong_lite exec [<arguments>]\n"
    "These are wukong_lite exec arguments list:\n"
    "   -h, --help                 random test help\n"
    "   -a, --appswitch            appswitch event percent\n"
    "   -b, --bundle               the bundle name of allowlist\n"
    "   -p, --prohibit             the bundle name of blocklist\n"
    "   -t, --touch                touch event percent\n"
    "   -c, --count                test count\n"
    "   -i, --interval             interval\n"
    "   -s, --seed                 random seed\n"
    "   -H, --hardkey              hardkey event percent\n"
    "   -k, --power                power suspend/wakeup event percent\n"
    "   -S, --swap                 swap event percent\n"
    "   -T, --time                 test time\n";

const std::string SHORT_OPTIONS = "a:b:c:hH:i:k:p:s:S:t:T:";
const struct option LONG_OPTIONS[] = {
    {"help", no_argument, nullptr, 'h'},
    {"seed", required_argument, nullptr, 's'},
    {"time", required_argument, nullptr, 'T'},
    {"count", required_argument, nullptr, 'c'},
    {"interval", required_argument, nullptr, 'i'},
    {"bundle", required_argument, nullptr, 'b'},
    {"appswitch", required_argument, nullptr, 'a'},
    {"touch", required_argument, nullptr, 't'},
    {"swap", required_argument, nullptr, 'S'},
    {"hardkey", required_argument, nullptr, 'H'},
    {"power", required_argument, nullptr, 'k'},
    {"prohibit", required_argument, nullptr, 'p'},
};

/**
 * WuKong default input action percent.
 */
const std::vector<int> DEFAULT_INPUT_PERCENT = {
    40,  // INPUTTYPE_TOUCHINPUT,      input touch event
    15,  // INPUTTYPE_SWAPINPUT,       input swap event
    15,  // INPUTTYPE_HARDKEYINPUT,    input hardkey event
    15,  // INPUTTYPE_POWERINPUT,      power suspend/wakeup event
    15,  // INPUTTYPE_APPSWITCHINPUT,  input appswitch event
};

const std::map<int, InputType> OPTION_INPUT_PERCENT = {
    {'a', INPUTTYPE_APPSWITCHINPUT},  // input appswitch event
    {'S', INPUTTYPE_SWAPINPUT},       // input swap event
    {'t', INPUTTYPE_TOUCHINPUT},      // input touch event
    {'H', INPUTTYPE_HARDKEYINPUT},    // input hardkey event
    {'k', INPUTTYPE_POWERINPUT},      // power suspend/wakeup event
};

// 需要带百分比参数的命令参数合集
const std::string NEED_PERCENT_OPTIONS = "aSHkt";
// 需要后面跟配置的命令参数合集
const std::string NEED_ARG_OPTIONS = "abcikpstHST";

// Timer poll interval in seconds for timeout checking loop
const int TIMER_POLL_INTERVAL_SECONDS = 10;
}  // namespace
using namespace std;

RandomTestFlow::RandomTestFlow(WuKongShellCommand &shellcommand)
    : TestFlow(shellcommand),
      inputPercent_(INPUTTYPE_INVALIDINPUT, 0)
{
    memMonitor_ = std::make_shared<MemMonitor>();
}

RandomTestFlow::~RandomTestFlow()
{
    timerRunning_ = false;
    timerCv_.notify_all();
    if (timeoutThread_.joinable()) {
        timeoutThread_.join();
    }
}

ErrCode RandomTestFlow::InitEventPercent()
{
    int sumPercent = 0;
    int sumLastDefaultPercent = ONE_HUNDRED_PERCENT;
    vector<int> lastDefaultPercent = DEFAULT_INPUT_PERCENT;
    for (int type = 0; type < INPUTTYPE_INVALIDINPUT; type++) {
        // add type to count input list for random algorithm.
        for (int index = 0; index < inputPercent_[type]; index++) {
            eventList_.push_back(type);
        }
        // check argument percent, and set last default percent.
        if (inputPercent_[type] > 0) {
            sumLastDefaultPercent -= lastDefaultPercent[type];
            lastDefaultPercent[type] = 0;
        }
        sumPercent += inputPercent_[type];
    }
    DEBUG_LOG_STR("sumPercent: %d", sumPercent);
    // check the sum percent more than 100%, and exit wukong.
    if (sumPercent > ONE_HUNDRED_PERCENT) {
        shellcommand_.ResultReceiverAppend("all event percentage more than 1, please reset params.\n");
        shellcommand_.ResultReceiverAppend(RANDOM_TEST_HELP_MSG);
        return OHOS::ERR_INVALID_VALUE;
    }

    // sum the last default percent for calculate last percent.
    int lastPercent = ONE_HUNDRED_PERCENT - sumPercent;
    int lastInputPercent = 0;
    for (int type = 0; type < INPUTTYPE_INVALIDINPUT; type++) {
        if (lastDefaultPercent[type] <= 0 || lastDefaultPercent[type] > ONE_HUNDRED_PERCENT ||
            sumLastDefaultPercent <= 0) {
            continue;
        }
        lastInputPercent = (int)(lastPercent * ((float)(lastDefaultPercent[type]) / sumLastDefaultPercent));
        // add type to count input list for random algorithm.
        for (int index = 0; index < lastInputPercent; index++) {
            eventList_.push_back(type);
        }
        sumPercent += lastInputPercent;
    }

    // if the sumPercent less than 100%, add INPUTTYPE_TOUCHINPUT to random algorithm.
    for (int index = 0; index < ONE_HUNDRED_PERCENT - sumPercent; index++) {
        eventList_.push_back(INPUTTYPE_TOUCHINPUT);
    }

    return OHOS::ERR_OK;
}

ErrCode RandomTestFlow::EnvInit()
{
    if (memMonitor_ != nullptr && !memMonitor_->CheckThreshold()) {
        ERROR_LOG_STR("insufficient memory, below reserved threshold (%zu) bytes", memMonitor_->GetThreshold());
        shellcommand_.ResultReceiverAppend("error: insufficient memory for wukong lite.\n");
        shellcommand_.ResultReceiverAppend(RANDOM_TEST_HELP_MSG);
        return OHOS::ERR_INVALID_VALUE;
    }

    // init event list percent.
    ErrCode result = InitEventPercent();
    if (result != OHOS::ERR_OK) {
        return result;
    }

    // seed already initialized in WkRandom via random_device
    if (!seedEnabled_) {
        seedArgs_ = (int)time(nullptr);
    }
    INFO_LOG_STR("RUN : %s", ("Seed: " + std::to_string(seedArgs_)).c_str());

    Report::GetInstance().Start(WuKongUtil::GetInstance().GetCurrentTestDir(), seedArgs_);

    // shuffle the event list.
    RandomShuffle();
    if (!timeEnabled_ && !countEnabled_) {
        timeEnabled_ = true;
        INFO_LOG_STR("RUN : %s", ("Time(default): " + std::to_string(totalTime_)).c_str());
    }

    // if time test flow, register timer.
    if (timeEnabled_) {
        RegisterTimer();
    }
    return result;
}

ErrCode RandomTestFlow::SetInputPercent(const int option)
{
    InputType inputType = INPUTTYPE_INVALIDINPUT;
    auto it = OPTION_INPUT_PERCENT.find(option);
    if (it == OPTION_INPUT_PERCENT.end()) {
        return OHOS::ERR_INVALID_VALUE;
    }

    inputType = it->second;

    float percent = 0.0;
    try {
        percent = std::stof(optarg);
    } catch (const std::exception &e) {
        // try the option argument string convert float.
        shellcommand_.ResultReceiverAppend("error: option '");
        shellcommand_.ResultReceiverAppend(std::string(1, static_cast<char>(option)));
        shellcommand_.ResultReceiverAppend("' requires a value.\n");
        shellcommand_.ResultReceiverAppend(RANDOM_TEST_HELP_MSG);
        return OHOS::ERR_INVALID_VALUE;
    }
    // check valid of the option argument
    if (!std::isfinite(percent) || percent > 1 || percent < 0) {
        shellcommand_.ResultReceiverAppend("the input percent more than 1 (100%).\n");
        shellcommand_.ResultReceiverAppend(RANDOM_TEST_HELP_MSG);
        return OHOS::ERR_INVALID_VALUE;
    }

    // convert float to int (0 ~ 100)
    inputPercent_[inputType] = (int)(percent * ONE_HUNDRED_PERCENT);
    return OHOS::ERR_OK;
}

ErrCode RandomTestFlow::SetBlackWhiteSheet(const int option)
{
    ErrCode result = OHOS::ERR_OK;
    if (option == 'b') {
        result = WuKongUtil::GetInstance().SetAllowList(optarg);
    } else if (option == 'p') {
        result = WuKongUtil::GetInstance().SetBlockList(optarg);
    }
    return result;
}

bool RandomTestFlow::ParseIntOption(const char *optarg, int &out, const char *name)
{
    if (optarg == nullptr || *optarg == '\0') {
        ERROR_LOG_STR("Setting %s must follow an integer", name);
        return false;
    }
    for (const char *p = optarg; *p != '\0'; p++) {
        if (!isdigit(static_cast<unsigned char>(*p))) {
            ERROR_LOG_STR("Setting %s must follow an integer", name);
            return false;
        }
    }
    try {
        out = std::stoi(optarg);
        return true;
    } catch (const std::exception &e) {
        ERROR_LOG_STR("Setting %s value out of range", name);
        return false;
    }
}

ErrCode RandomTestFlow::SetRunningParam(const int option)
{
    ErrCode result = OHOS::ERR_OK;
    if (option == 'c' || option == 'T') {
        result = CheckArgument(option);
    } else if (option == 'i') {
        if (!ParseIntOption(optarg, intervalArgs_, "-i")) {
            result = OHOS::ERR_INVALID_VALUE;
        } else {
            INFO_LOG_STR("RUN : %s", ("Interval: " + std::to_string(intervalArgs_)).c_str());
        }
    } else if (option == 's') {
        if (ParseIntOption(optarg, seedArgs_, "-s")) {
            seedEnabled_ = true;
        } else {
            result = OHOS::ERR_INVALID_VALUE;
        }
    }
    return result;
}

ErrCode RandomTestFlow::SetRunningIndicator(const int option)
{
    ErrCode result = OHOS::ERR_OK;
    if (option == 'h') {
        shellcommand_.ResultReceiverAppend(RANDOM_TEST_HELP_MSG);
        result = OHOS::ERR_NO_INIT;
    }
    return result;
}

ErrCode RandomTestFlow::InputScene(std::shared_ptr<InputAction> inputaction)
{
    return inputaction->RandomInput();
}

void RandomTestFlow::LaunchFirstApp()
{
    std::vector<std::string> bundleList;
    std::vector<std::string> abilityList;
    WuKongUtil::GetInstance().GetBundleList(bundleList, abilityList);
    if (bundleList.empty()) {
        WARN_LOG_STR("no apps found, skip appswitch");
        eventList_.erase(
            std::remove(eventList_.begin(), eventList_.end(), (int)INPUTTYPE_APPSWITCHINPUT),
            eventList_.end());
        appStarted_ = true;
        return;
    }
    auto inputaction = InputFactory::GetInputAction(INPUTTYPE_APPSWITCHINPUT);
    if (inputaction == nullptr) {
        ERROR_LOG_STR("inputaction is nullptr");
        appStarted_ = true;
        return;
    }
    ErrCode result = InputScene(inputaction);
    if (result != OHOS::ERR_OK) {
        WARN_LOG_STR("launch app failed, continue with input events");
    }
    appStarted_ = true;
    std::this_thread::sleep_for(std::chrono::milliseconds(intervalArgs_));
}

ErrCode RandomTestFlow::RunStep()
{
    ErrCode result = OHOS::ERR_OK;
    if (countEnabled_ == true) {
        totalCount_--;
        if (totalCount_ < 0) {
            isFinished_ = true;
            return OHOS::ERR_OK;
        }
    }

    if (!appStarted_) {
        LaunchFirstApp();
    }

    if (memMonitor_ != nullptr && !memMonitor_->CheckThreshold()) {
        ERROR_LOG_STR("insufficient memory during test, below threshold (%zu) bytes", memMonitor_->GetThreshold());
        shellcommand_.ResultReceiverAppend("error: insufficient memory during test, stop.\n");
        isFinished_ = true;
        return OHOS::ERR_INVALID_VALUE;
    }

    if (eventList_.empty()) {
        WARN_LOG_STR("event list empty, skip this round");
        std::this_thread::sleep_for(std::chrono::milliseconds(intervalArgs_));
        return OHOS::ERR_OK;
    }
    InputType eventTypeId = (InputType)(eventList_.at(WkRandom(eventList_.size())));
    auto inputaction = InputFactory::GetInputAction(eventTypeId);
    if (inputaction == nullptr) {
        ERROR_LOG_STR("inputaction is nullptr");
        return OHOS::ERR_INVALID_VALUE;
    }

    if (!inputaction->IsChannelAvailable()) {
        WARN_LOG_STR("event type (%d) channel unavailable, skip this round", static_cast<int>(eventTypeId));
        std::this_thread::sleep_for(std::chrono::milliseconds(intervalArgs_));
        return OHOS::ERR_OK;
    }

    result = InputScene(inputaction);
    std::this_thread::sleep_for(std::chrono::milliseconds(intervalArgs_));
    return result;
}

ErrCode RandomTestFlow::HandleNormalOption(const int option)
{
    ErrCode result = OHOS::ERR_OK;
    if (NEED_PERCENT_OPTIONS.find(option) != std::string::npos) {
        result = SetInputPercent(option);
    } else {
        result = SetBlackWhiteSheet(option);
        if (result != OHOS::ERR_OK) {
            return result;
        }
        result = SetRunningParam(option);
        if (result != OHOS::ERR_OK) {
            return result;
        }
        result = SetRunningIndicator(option);
    }
    return result;
}

ErrCode RandomTestFlow::CheckArgument(const int option)
{
    ErrCode result = OHOS::ERR_OK;
    switch (option) {
        case 'c': {
            result = CheckArgumentOptionOfc();
            break;
        }
        case 'T': {
            result = CheckArgumentOptionOfT();
            break;
        }
        default: {
            result = OHOS::ERR_INVALID_VALUE;
            break;
        }
    }
    return result;
}

const struct option *RandomTestFlow::GetOptionArguments(std::string &shortOpts)
{
    shortOpts = SHORT_OPTIONS;
    return LONG_OPTIONS;
}

ErrCode RandomTestFlow::HandleUnknownOption(const char optopt)
{
    ErrCode result = OHOS::ERR_OK;
    if (NEED_ARG_OPTIONS.find(optopt) != std::string::npos) {
        shellcommand_.ResultReceiverAppend("error: option '-");
        shellcommand_.ResultReceiverAppend(string(1, optopt));
        shellcommand_.ResultReceiverAppend("' requires a value.\n");
        result = OHOS::ERR_INVALID_VALUE;
    } else if (optopt == 'h') {
        result = OHOS::ERR_INVALID_VALUE;
    } else {
        // 'wukong_lite exec' with an unknown option: wukong_lite exec -x
        shellcommand_.ResultReceiverAppend(
            "'wukong_lite exec' with an unknown option, please reference help information:\n");
        result = OHOS::ERR_INVALID_VALUE;
    }

    shellcommand_.ResultReceiverAppend(RANDOM_TEST_HELP_MSG);
    return result;
}

void RandomTestFlow::RandomShuffle()
{
    if (eventList_.empty()) {
        return;
    }
    for (uint32_t i = eventList_.size() - 1; i > 0; --i) {
        std::swap(eventList_[i], eventList_[WkRandom(i + 1)]);
    }
}

void RandomTestFlow::RegisterTimer()
{
    timerRunning_ = true;
    timeoutThread_ = std::thread([this]() {
        const float maxTestTimeMinutes = 1440.0;
        if (totalTime_ <= 0 || totalTime_ > maxTestTimeMinutes) {
            ERROR_LOG_STR("invalid totalTime: %f", totalTime_);
            timerRunning_ = false;
            return;
        }
        struct timespec start = {};
        if (clock_gettime(CLOCK_BOOTTIME, &start) != 0) {
            ERROR_LOG_STR("clock_gettime failed for start time");
            timerRunning_ = false;
            return;
        }
        uint64_t targetMs = static_cast<uint64_t>(totalTime_ * ONE_MINUTE);
        while (timerRunning_.load()) {
            std::unique_lock<std::mutex> lk(timerMtx_);
            timerCv_.wait_for(lk, std::chrono::seconds(TIMER_POLL_INTERVAL_SECONDS),
                [this]() { return !timerRunning_.load(); });
            if (!timerRunning_.load()) {
                break;
            }
            struct timespec now = {};
            if (clock_gettime(CLOCK_BOOTTIME, &now) != 0) {
                ERROR_LOG_STR("clock_gettime failed for current time");
                continue;
            }
            /* Calculate elapsed milliseconds with proper nanosecond borrow.
             * Direct cast of (now.tv_nsec - start.tv_nsec) to uint64_t
             * produces a huge value when tv_nsec wraps, causing the timer
             * to fire prematurely. */
            long elapsedSec = now.tv_sec - start.tv_sec;
            long elapsedNsec = now.tv_nsec - start.tv_nsec;
            if (elapsedNsec < 0) {
                elapsedSec--;
                elapsedNsec += 1000000000L;
            }
            if (elapsedSec < 0) {
                continue; /* clock anomaly or spurious wakeup, skip */
            }
            uint64_t elapsedMs = static_cast<uint64_t>(elapsedSec) * 1000ULL
                + static_cast<uint64_t>(elapsedNsec) / 1000000ULL;
            if (elapsedMs >= targetMs) {
                TestTimeout();
                break;
            }
        }
    });
}

void RandomTestFlow::TestTimeout()
{
    timeEnabled_ = false;
    isFinished_ = true;
}

ErrCode RandomTestFlow::CheckArgumentOptionOfc()
{
    if (!timeEnabled_.load()) {
        std::stringstream ss(optarg);
        if (ss >> countArgs_) {
            countEnabled_ = true;
            INFO_LOG_STR("RUN : %s", ("Count: " + std::to_string(countArgs_)).c_str());
            totalCount_ = countArgs_;
            return OHOS::ERR_OK;
        } else {
            ERROR_LOG_STR("Setting -c must follow an interger");
            return OHOS::ERR_INVALID_VALUE;
        }
    } else {
        DEBUG_LOG_STR(PARAM_COUNT_TIME_ERROR);
        shellcommand_.ResultReceiverAppend(std::string(PARAM_COUNT_TIME_ERROR) + "\n");
        return OHOS::ERR_INVALID_VALUE;
    }
}

ErrCode RandomTestFlow::CheckArgumentOptionOfT()
{
    if (countEnabled_ == false) {
        std::stringstream ss(optarg);
        if (ss >> totalTime_) {
            if (totalTime_ <= 0) {
                ERROR_LOG_STR("Setting -T must be a positive value");
                return OHOS::ERR_INVALID_VALUE;
            }
            INFO_LOG_STR("RUN : %s", ("Time: " + std::to_string(totalTime_)).c_str());
            timeEnabled_ = true;
            return OHOS::ERR_OK;
        } else {
            ERROR_LOG_STR("Setting -T must follow a float");
            return OHOS::ERR_INVALID_VALUE;
        }
    } else {
        DEBUG_LOG_STR(PARAM_TIME_COUNT_ERROR);
        shellcommand_.ResultReceiverAppend(std::string(PARAM_TIME_COUNT_ERROR) + "\n");
        return OHOS::ERR_INVALID_VALUE;
    }
}
}  // namespace WuKong
}  // namespace OHOS
