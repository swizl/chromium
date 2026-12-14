// Copyright 2015 The Crashpad Authors
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include "util/misc/capture_context.h"

#include "build/build_config.h"

#if defined(__MINGW32__)
#include <windows.h>
#endif

namespace crashpad {

// MINGW_FIX: mingw 无 MASM 汇编器（ml.exe/ml64.exe），无法汇编
// capture_context_win.asm。改用 RtlCaptureContext()（ntdll 官方 API）。
// 与汇编版相比仅捕获整数寄存器（不含浮点/向量状态），对崩溃报告的
// 栈回溯已足够。
void CaptureContext(NativeCPUContext* cpu_context) {
#if defined(__MINGW32__)
  RtlCaptureContext(cpu_context);
#endif  // defined(__MINGW32__)
}

}  // namespace crashpad
