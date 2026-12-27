下载、安装与发布
================

在 `v1.14.0 正式版 <https://github.com/wuxianggujun/FeatherDoc/releases/tag/v1.14.0>`_
选择所需的 ZIP。以下内容适用于 Windows x64 Release 配置。

* ``msvc-install.zip`` 提供 Core 静态库、头文件、CLI 和 CMake 配置。解压后，
  将包含 ``bin``、``include`` 和 ``lib`` 的目录传给 ``CMAKE_PREFIX_PATH``。
* ``visual-validation-gallery.zip`` 收录精选 Word 页面，便于对照布局。
* ``release-evidence.zip`` 提供脱敏报告和部分截图。v1.14.0 的构建与测试独立完成，
  报告保留这些步骤的 ``skipped`` 状态。Word 验收覆盖 48 组、157 个场景、503 页。

从 1.13.x 升级须按 ABI 1.14 重新编译。Linux、macOS 或需要 :doc:`实验性 PDF <api/pdf_workflow>`
时请 :doc:`从源码构建 <getting_started>`。v1.14.0 没有验证 macOS ARM64 和 Linux PDFium。

下面在当前仓库根目录使用 PowerShell 验证已发布的安装包。目标目录需为空。

.. code-block:: powershell

   gh release download v1.14.0 --pattern '*-msvc-install.zip' --dir build/sdk
   Expand-Archive build/sdk/FeatherDoc-v1.14.0-msvc-install.zip build/sdk/unpacked
   cmake -S samples/quickstart -B build/sdk/test -A x64 -DCMAKE_PREFIX_PATH="$PWD/build/sdk/unpacked/core-install"
   cmake --build build/sdk/test --config Release
   ctest --test-dir build/sdk/test -C Release --output-on-failure

维护者发布流程
--------------

下面的流程适用于引入托管发布流程以后的版本。v1.14.0 已发布，无需重打标签。
先同步版本号和更新日志，待 PR 和各平台 CI 通过后合入 ``master``。
使用带 Word、MSVC、PowerShell 7、Python 3.10+ 和已登录 GitHub CLI 的干净 Windows 工作区。

1. 在合并后的提交运行下方预检命令。按 `Word 复核指南 <https://github.com/wuxianggujun/FeatherDoc/blob/master/VISUAL_VALIDATION_QUICKSTART.zh-CN.md>`_
   逐项查看实际截图、记录结论，再运行同步命令。
2. 核对公开说明及样例内容。执行最后一条命令会上传脱敏证据和说明到新草稿，校验后推送标签。
   去掉 ``--push-tag`` 只准备草稿。版本取自 ``CMakeLists.txt``。

.. code-block:: powershell

   git switch master
   git pull --ff-only origin master
   pwsh -NoProfile -File scripts/run_release_candidate_checks.ps1

   # 先完成截图复核并记录各项结果，再继续。
   pwsh -NoProfile -File scripts/sync_visual_review_verdict.ps1 `
     -GateSummaryJson output/word-visual-release-gate/report/gate_summary.json `
     -ReleaseCandidateSummaryJson output/release-candidate-checks/report/summary.json `
     -RefreshReleaseBundle
   python scripts/hosted_release.py prepare --notes output/release-candidate-checks/report/release_body.zh-CN.md --push-tag

``Release Publish`` 检查标签、版本和 ``master`` 上的提交，在 GitHub 托管的 Windows 上
运行构建、CTest 和安装消费测试，打包 SDK 与图库。发布作业单独核对草稿、Word 证据、
复核状态和三个 ZIP 的 SHA-256。缺少证据、跳过验收或提交不符都会阻止公开发布。

使用 ``gh workflow run release-refresh.yml --ref dev`` 只生成构建预览。
发布中断时先检查草稿和失败日志。保留已核验的资产，在 Actions 中重跑失败作业。
已发布版本保持不变。若同名文件摘要不同，先人工核对草稿，不要强推标签。
