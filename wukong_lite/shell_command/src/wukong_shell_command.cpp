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

#include "wukong_shell_command.h"

#include "report.h"
#include "test_flow_factory.h"

namespace OHOS {
namespace WuKong {
int WuKongShellCommand::exitCode_ = 0;
namespace {
const std::string WUKONG_TOOL_VERSION = "version: 6.1.0.0\n";
const std::string WUKONG_HELP_MSG =
    "usage: wukong <command> [<arguments>]\n"
    "These are common wukong command list:\n"
    "   help                       wukong help information\n"
    "   -v/--version               wukong version\n"
    "   exec                       run random test\n";
}  // namespace

WuKongShellCommand::WuKongShellCommand(int argc, char *argv[])
    : argc_(argc), argv_(argv)
{
    if (argc_ > 1) {
        cmd_ = argv_[1];
    }
}

ErrCode WuKongShellCommand::CreateCommandMap()
{
    commandMap_ = {
        {"--version", [this] () { return WuKongShellCommand::GetWuKongVersion(); }},
        {"-v", [this] () { return WuKongShellCommand::GetWuKongVersion(); }},
        {"help", [this] () { return WuKongShellCommand::RunAsHelpCommand(); }},
        {"exec", [this] () { return WuKongShellCommand::RunTestCommand(); }},
    };
    return OHOS::ERR_OK;
}

ErrCode WuKongShellCommand::GetWuKongVersion()
{
    resultReceiver_ = WUKONG_TOOL_VERSION;
    return OHOS::ERR_OK;
}

ErrCode WuKongShellCommand::RunTestCommand()
{
    DEBUG_LOG_STR("START");
    std::shared_ptr<TestFlow> testFlow = TestFlowFactory::GetTestFlow(*this, cmd_);
    if (testFlow == nullptr) {
        ERROR_LOG_STR("GetTestFlow TestFlow is null command (%s)", cmd_.c_str());
        exitCode_ = -1;
        return OHOS::ERR_INVALID_VALUE;
    }

    ErrCode res = testFlow->CheckVaildityCmd();
    if (res != OHOS::ERR_OK) {
        DEBUG_LOG_STR("Command arguments is invalid and exit");
        exitCode_ = -1;
        return res;
    }

    res = testFlow->Run();
    if (res != OHOS::ERR_OK) {
        DEBUG_LOG_STR("Test flow run failed");
    }

    Report::GetInstance().Finish();

    exitCode_ = (res == OHOS::ERR_OK) ? 0 : -1;
    DEBUG_LOG_STR("END");
    return res;
}

ErrCode WuKongShellCommand::RunAsHelpCommand()
{
    DEBUG_LOG_STR("START");
    resultReceiver_.append(WUKONG_HELP_MSG);
    DEBUG_LOG_STR("END");
    return OHOS::ERR_OK;
}

char **WuKongShellCommand::GetArgv()
{
    return argv_;
}

int WuKongShellCommand::GetArgc()
{
    return argc_;
}

void WuKongShellCommand::ResultReceiverAppend(const std::string &receiver)
{
    resultReceiver_.append(receiver);
}

std::string WuKongShellCommand::ExecCommand()
{
    CreateCommandMap();

    auto it = commandMap_.find(cmd_);
    if (it != commandMap_.end()) {
        it->second();
    } else {
        resultReceiver_.append(WUKONG_HELP_MSG);
    }
    return resultReceiver_;
}

}  // namespace WuKong
}  // namespace OHOS
