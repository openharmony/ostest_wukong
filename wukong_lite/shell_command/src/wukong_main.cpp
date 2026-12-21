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

#include "wukong_define.h"
#include "wukong_logger.h"
#include "wukong_shell_command.h"
#include "wukong_util.h"

#include <iostream>
#include <string>
#include <vector>

using namespace OHOS::WuKong;

int main(int argc, char *argv[])
{
    WuKongLogger::GetInstance().SetLevel(LOG_LEVEL_INFO);
    std::vector<char *> filteredArgv;
    filteredArgv.push_back(argv[0]);
    for (int index = 1; index < argc; index++) {
        if (std::string(argv[index]) == "--debug") {
            WuKongLogger::GetInstance().SetLevel(LOG_LEVEL_DEBUG);
            continue;
        }
        filteredArgv.push_back(argv[index]);
    }
    if (!WuKongLogger::GetInstance().Start()) {
        return -1;
    }
    SingleInstanceGuard guard;
    WuKongShellCommand cmd(static_cast<int>(filteredArgv.size()), filteredArgv.data());
    int exitCode = 0;
    if (!guard.TryAcquire()) {
        ERROR_LOG_STR("error: wukong has running, allow one program run.");
        exitCode = -1;
    } else {
        std::cout << cmd.ExecCommand();
        guard.Release();
        exitCode = WuKongShellCommand::GetExitCode();
    }
    WuKongLogger::GetInstance().Stop();
    std::cout << "exit main" << std::endl;
    return exitCode;
}
