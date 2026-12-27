# FeatherDoc

[![Windows MSVC CI](https://github.com/wuxianggujun/FeatherDoc/actions/workflows/windows-msvc.yml/badge.svg?branch=dev)](https://github.com/wuxianggujun/FeatherDoc/actions/workflows/windows-msvc.yml)
[![Linux CMake CI](https://github.com/wuxianggujun/FeatherDoc/actions/workflows/linux-cmake.yml/badge.svg?branch=dev)](https://github.com/wuxianggujun/FeatherDoc/actions/workflows/linux-cmake.yml)
[![macOS CMake CI](https://github.com/wuxianggujun/FeatherDoc/actions/workflows/macos-cmake.yml/badge.svg?branch=dev)](https://github.com/wuxianggujun/FeatherDoc/actions/workflows/macos-cmake.yml)

[English](README.md) | 简体中文

[下载 v1.14.0](https://github.com/wuxianggujun/FeatherDoc/releases/tag/v1.14.0) · [快速开始](#快速开始) · [API 参考](https://wuxianggujun.github.io/FeatherDoc/zh-CN/api/) · [发布指南](docs/zh-CN/releases.rst)

FeatherDoc 是一个 C++20 `.docx` 文档库，用于创建、读取、编辑、检查和重写
Microsoft Word 文档。

处理 DOCX 无需安装 Microsoft Word。PDF 导入和导出仍是实验功能，默认关闭。
默认构建和安装只提供 Word 功能，无需 PDF 依赖。需要转换时，见
[独立的 FeatherDocPdf 子工程](BUILDING_PDF.md)。

### 把 Word 模板填成客户报价单

在 Word 里设计版式，用 [C++ 示例](samples/quickstart/quotation.cpp) 填写[可编辑模板](samples/quickstart/quotation-template.docx)中的 11 个书签。程序另存报价单，再重开核对中文客户名。点击下方 Word 实际渲染图可放大查看。

| 填充前的书签模板 | FeatherDoc 填充后 |
| --- | --- |
| [![含客户、日期和金额书签的报价单模板](docs/assets/showcase/quotation-template.png)](docs/assets/showcase/quotation-template.png) | [![已填写客户、明细和合计 12,800 元的中英双语报价单](docs/assets/showcase/quotation.png)](docs/assets/showcase/quotation.png) |

报价单示例在当前分支。v1.14.0 源码包提供基础示例和 Qt 示例。Windows x64 安装包包含 Core 静态库、CLI、头文件和 CMake 配置。从 1.13.x 升级时，请按 ABI 1.14 重新编译下游应用。

## 快速开始

准备支持 C++20 的编译器和 CMake 3.21 或更高版本。在仓库根目录使用
PowerShell 或 Bash 运行以下命令。示例会创建并重新打开一个新文件，检查换行和
制表符是否保留，无需准备模板。

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF -DBUILD_CLI=OFF
cmake --build build --config Release --target FeatherDoc --parallel 1
cmake --install build --config Release --prefix build/install
cmake -S samples/quickstart -B build/quickstart -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$PWD/build/install"
cmake --build build/quickstart --config Release
ctest --test-dir build/quickstart -C Release --output-on-failure
```

看到 `create_and_reopen` 通过后，打开 `build/quickstart/hello.docx`。
`fill_quotation` 通过后，打开 `build/quickstart/quotation.docx`。重复运行会覆盖这两个输出文件。
[独立项目](samples/quickstart) 通过
`find_package(FeatherDoc CONFIG REQUIRED COMPONENTS Core)` 引入安装包，
链接 `FeatherDoc::Core`。需要从 Qt 导出中文报表时，见
[Qt 6 示例](samples/quickstart/qt_report.cpp) 和[构建说明](docs/zh-CN/getting_started.rst)。

## 问题反馈与功能建议

可以用中文或英文[查看已有问题](https://github.com/wuxianggujun/FeatherDoc/issues)或
[提交 Bug 和功能建议](https://github.com/wuxianggujun/FeatherDoc/issues/new/choose)。
请附上版本、系统、编译器、最小复现代码和预期结果。涉及文档内容时，只上传脱敏样例。

## 文档入口

- 中文文档：<https://wuxianggujun.github.io/FeatherDoc/zh-CN/>
- 英文文档：<https://wuxianggujun.github.io/FeatherDoc/en/>
- 中文 API 参考：<https://wuxianggujun.github.io/FeatherDoc/zh-CN/api/>
- 英文 API 参考：<https://wuxianggujun.github.io/FeatherDoc/en/api/>
- 中文快速开始：<https://wuxianggujun.github.io/FeatherDoc/zh-CN/getting_started.html>
- 英文快速开始：<https://wuxianggujun.github.io/FeatherDoc/en/getting_started.html>
- Word 文档处理工作流：<https://wuxianggujun.github.io/FeatherDoc/zh-CN/word_document_workflow.html>
- [可选扩展的 PDF 工作流](https://wuxianggujun.github.io/FeatherDoc/zh-CN/api/pdf_workflow.html)
- 文档源码：[`docs/index.rst`](docs/index.rst)
- 文档维护：[`docs/documentation_maintenance_zh.rst`](docs/documentation_maintenance_zh.rst)
- 脚本任务索引：[`docs/script_task_index_zh.rst`](docs/script_task_index_zh.rst)

## 可以用来做什么

- 创建和编辑 `.docx` 文档包。
- 编辑段落、run、表格、行、单元格、样式、编号、节、页眉和页脚。
- 按书签、content control tag 或 alias 填充模板。
- 将模板槽位替换为文本、段落、表格、表格行和图片。
- 检查字段、超链接、批注、脚注、尾注、修订、图片、样式、编号和语义差异。
- 使用 `featherdoc_cli` 做脚本化检查和一次性改写。

## 验证业务模板（可选）

在装有 PowerShell 7、MSVC 和 NMake 的 Windows 上，以下命令在独立目录构建 CLI 和样例，
检查合同、标书、中文发票等模板并生成 `output/project-template-smoke/summary.md`。
这一步跳过 Word 视觉检查。要指定 Visual Studio 版本，可在对应的开发者 PowerShell
中运行，或把 `VSINSTALLDIR` 设为该版本的安装目录。

```powershell
pwsh -NoProfile -File ./scripts/run_project_template_smoke.ps1 -SkipVisualSmoke
```

## 分支策略

- `dev` 是当前主开发分支。
- `master` 保留为稳定/发布分支。
- Codex / 本地自动化默认直接在当前 `dev` 分支推进；除非维护者明确要求，
  不要主动创建 `codex/*` 或其它任务分支。
- 只有版本号、CHANGELOG、CI 和 release checks 对齐后，才创建正式 release tag。
- 先[提交 Word 验收材料](docs/zh-CN/releases.rst)，再推送版本标签。[Release Publish](.github/workflows/release-publish.yml) 在 GitHub 托管的 Windows 上构建、测试、打包并发布。

## GPT 推广链接

GPT 访问与推广链接：<https://shop.input.im/?code=fbe6f3d5>

## 赞助

如果这个项目对你的工作有帮助，可以通过下列收款码支持持续维护。

<p align="center">
  <img src="sponsor/zhifubao.jpg" alt="支付宝收款码" width="220" />
  <img src="sponsor/weixin.png" alt="微信赞赏码" width="220" />
</p>
<p align="center">
  <sub>左：支付宝；右：微信赞赏。</sub>
</p>

## 许可

这个 fork 的新增修改应描述为 source-available，而不是完整开源。详见
[`LICENSE`](LICENSE)、[`LICENSE.upstream-mit`](LICENSE.upstream-mit) 和
[`NOTICE`](NOTICE)。
