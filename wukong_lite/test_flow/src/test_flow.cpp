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

#include "test_flow.h"

#include <cstring>

namespace OHOS {
namespace WuKong {
TestFlow::TestFlow(WuKongShellCommand &shellcommand)
    : shellcommand_(shellcommand),
      isFinished_(false)
{
}

ErrCode TestFlow::CheckVaildityCmd()
{
    OHOS::ErrCode result = OHOS::ERR_OK;

    // get command option and arguments from child class.
    std::string shortOpts = "";
    auto longOpts = GetOptionArguments(shortOpts);
    if (longOpts == nullptr) {
        return OHOS::ERR_INVALID_VALUE;
    }

    // get shell command argumnents from shellcommand.
    int argc_ = shellcommand_.GetArgc();
    char **argv_ = shellcommand_.GetArgv();
    int counter = 0;
    while (true) {
        int option = -1;
        counter++;
        option = getopt_long(argc_, argv_, shortOpts.c_str(), longOpts, nullptr);
        // process error
        if (optind < 0 || optind >= argc_) {
            return OHOS::ERR_INVALID_VALUE;
        }
        // process error
        if (option == -1) {
            if (counter == 1 && strcmp(argv_[optind], argv_[1]) == 0) {
                ERROR_LOG_STR(" you must specify an option at least.");
                result = OHOS::ERR_INVALID_VALUE;
            }
            break;
        }
        // process error
        if (option == '?') {
            result = HandleUnknownOption(optopt);
            break;
        }
        // process correct
        result = HandleNormalOption(option);
        if (result != OHOS::ERR_OK) {
            break;
        }
    }
    if (result == OHOS::ERR_OK) {
        result = EnvInit();
        if (result != OHOS::ERR_OK) {
            return result;
        }
        result = WuKongUtil::GetInstance().GetAllAppInfo();
    }
    return result;
}

ErrCode TestFlow::Run()
{
    DEBUG_LOG_STR("START");
    OHOS::ErrCode result = OHOS::ERR_OK;
    int count = 0;

    while (!isFinished_) {
        result = RunStep();
        if (!isFinished_) {
            DEBUG_LOG_STR("Step: (%d) Result: (%d)", ++count, result);
        }
    }

    INFO_LOG_STR("RUN : %s", "all test Finished");
    DEBUG_LOG_STR("END");
    return result;
}
}  // namespace WuKong
}  // namespace OHOS
