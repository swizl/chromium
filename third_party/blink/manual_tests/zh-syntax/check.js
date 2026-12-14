// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// 中文语法手工测试页共用的自检工具。
// 每个页面调用 检查(名称, 实际, 期望) 记录断言，最后调用 输出检查结果()：
// - body[data-result] = "PASS" / "FAIL"
// - body[data-out]    = 断言明细 JSON（便于 headless 脚本读取）
// - #自检结果         = 可视化结果列表

(function () {
  const 记录 = [];

  function 检查(名称, 实际, 期望) {
    const 通过 = String(实际) === String(期望);
    记录.push({
      名称: 名称,
      实际: String(实际),
      期望: String(期望),
      通过: 通过
    });
    return 通过;
  }

  function 输出检查结果() {
    const 失败列表 = 记录.filter(function (项) { return !项.通过; });
    document.body.dataset.result = 失败列表.length === 0 ? 'PASS' : 'FAIL';
    document.body.dataset.out = JSON.stringify({
      总数: 记录.length,
      通过: 记录.length - 失败列表.length,
      失败: 失败列表.length,
      明细: 记录
    });

    const 面板 = document.getElementById('自检结果');
    if (!面板) {
      return;
    }
    面板.textContent = '';

    const 概要 = document.createElement('p');
    概要.className = 失败列表.length === 0 ? '通过' : '失败';
    概要.textContent = 失败列表.length === 0
      ? '自检通过：' + 记录.length + ' / ' + 记录.length
      : '自检失败：' + 失败列表.length + ' / ' + 记录.length;
    面板.appendChild(概要);

    const 列表 = document.createElement('ul');
    记录.forEach(function (项) {
      const 项目 = document.createElement('li');
      项目.className = 项.通过 ? '通过' : '失败';
      项目.textContent = 项.名称 + '：' + 项.实际 +
        (项.通过 ? '' : '（期望 ' + 项.期望 + '）');
      列表.appendChild(项目);
    });
    面板.appendChild(列表);
  }

  window.检查 = 检查;
  window.输出检查结果 = 输出检查结果;
})();
