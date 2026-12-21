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

#ifndef TEST_WUKONG_RANDOM_TEST_H_LITE
#define TEST_WUKONG_RANDOM_TEST_H_LITE

#include <atomic>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <string>
#include <thread>

#include "input_factory.h"
#include "mem_monitor.h"
#include "test_flow.h"

namespace OHOS {
namespace WuKong {
class RandomTestFlow : public TestFlow {
public:
    RandomTestFlow(WuKongShellCommand &shellcommand);
    virtual ~RandomTestFlow();

    /**
     * @brief to confirm the input of event percent is valid or not
     * and distribute the event count randomly according to possibility.
     * @return Return ERR_OK on success, others on failure.
     */
    virtual ErrCode EnvInit() override;

    /**
     * @brief run the test according to shellCommand, output seed value, exec
     * count and interval value.
     * @return Return ERR_OK on success, others on failure.
     */
    virtual ErrCode RunStep() override;

private:
    virtual const struct option* GetOptionArguments(std::string &shortOpts) override;
    ErrCode HandleUnknownOption(const char optopt) override;
    ErrCode HandleNormalOption(const int option) override;
    ErrCode CheckArgumentOptionOfc();
    ErrCode CheckArgumentOptionOfT();
    /**
     * @brief check if the '-c' and 'T' is exist at the same time
     * @param option command letter.
     * @return Return ERR_OK on success, others on failure.
     */
    ErrCode CheckArgument(const int option);

    /**
     * @brief init event list percent.
     * @return return ERR_OK on success, others on failure.
     */
    ErrCode InitEventPercent();
    /**
     * @brief shuffle the elements in event list
     */
    void RandomShuffle();

    /**
     * @brief registered timer to monitor test time
     */
    void RegisterTimer();

    /**
     * @brief the callback function of the timer
     */
    void TestTimeout();

    /**
     * @brief set number of input type
     * @param option the param of test
     */
    ErrCode SetInputPercent(const int option);

    /**
     * @brief set black white sheet
     * @param option the param of test
     */
    ErrCode SetBlackWhiteSheet(const int option);

    /**
     * @brief set running param
     * @param option the param of test
     */
    ErrCode SetRunningParam(const int option);

    /**
     * @brief set set running indicator
     * @param option the param of test
     */
    ErrCode SetRunningIndicator(const int option);

    ErrCode InputScene(std::shared_ptr<InputAction> inputaction);
    void LaunchFirstApp();
    bool ParseIntOption(const char *optarg, int &out, const char *name);

    int countArgs_ = 10;

    // the interval time of test
    int intervalArgs_ = 1500;

    // the seed value of test
    int seedArgs_ = -1;

    // the total count of test
    int totalCount_ = 10;

    // the total time of test
    float totalTime_ = 10.0;

    std::thread timeoutThread_;
    std::mutex timerMtx_;
    std::condition_variable timerCv_;
    std::atomic<bool> timerRunning_{false};

    std::vector<int> inputPercent_;
    std::vector<int> eventList_;

    // small system memory threshold monitor, lifecycle bound to RandomTestFlow.
    std::shared_ptr<MemMonitor> memMonitor_ = nullptr;

    bool seedEnabled_ = false;
    std::atomic<bool> timeEnabled_{false};
    bool countEnabled_ = false;
    bool appStarted_ = false;
};
}  // namespace WuKong
}  // namespace OHOS
#endif
