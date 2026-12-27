# FeatherDoc

[![Windows MSVC CI](https://github.com/wuxianggujun/FeatherDoc/actions/workflows/windows-msvc.yml/badge.svg?branch=dev)](https://github.com/wuxianggujun/FeatherDoc/actions/workflows/windows-msvc.yml)
[![Linux CMake CI](https://github.com/wuxianggujun/FeatherDoc/actions/workflows/linux-cmake.yml/badge.svg?branch=dev)](https://github.com/wuxianggujun/FeatherDoc/actions/workflows/linux-cmake.yml)
[![macOS CMake CI](https://github.com/wuxianggujun/FeatherDoc/actions/workflows/macos-cmake.yml/badge.svg?branch=dev)](https://github.com/wuxianggujun/FeatherDoc/actions/workflows/macos-cmake.yml)

[Simplified Chinese](README.zh-CN.md) | English

[Download v1.14.0](https://github.com/wuxianggujun/FeatherDoc/releases/tag/v1.14.0) · [Quick start](#quick-start) · [API](https://wuxianggujun.github.io/FeatherDoc/en/api/) · [Release guide](docs/en/releases.rst)

FeatherDoc is a C++20 library for creating, reading, editing, inspecting, and
rewriting Microsoft Word `.docx` files.

You can process DOCX files without installing Microsoft Word. PDF import and
export are experimental and disabled by default.
The default build and installation require no PDF dependencies. For conversion,
see the [separate FeatherDocPdf project](docs/en/api/pdf_workflow.rst).

### From a Word template to a client quote

Keep the layout in Word. The [C++ example](samples/quickstart/quotation.cpp)
fills 11 bookmarks in the [editable template](samples/quickstart/quotation-template.docx),
saves a copy and reopens it to verify the client name. Click either Word rendering to zoom in.

| Template | Filled by FeatherDoc |
| --- | --- |
| [![Quotation template with named bookmarks](docs/assets/showcase/quotation-template.png)](docs/assets/showcase/quotation-template.png) | [![Completed bilingual quotation for CNY 12,800](docs/assets/showcase/quotation.png)](docs/assets/showcase/quotation.png) |

The quotation example is on the current branch. The v1.14.0 source archive
contains the original hello and Qt examples. The Windows x64 ZIP includes the
Core static library, CLI, headers and CMake package. Rebuild 1.13.x clients for ABI 1.14.

## Quick start

Use a C++20 compiler and CMake 3.21 or newer. Run these commands
from the repository root in PowerShell or Bash. The example creates a document
from scratch and reopens it to verify the line break and tab.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF -DBUILD_CLI=OFF
cmake --build build --config Release --target FeatherDoc --parallel 1
cmake --install build --config Release --prefix build/install
cmake -S samples/quickstart -B build/quickstart -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$PWD/build/install"
cmake --build build/quickstart --config Release
ctest --test-dir build/quickstart -C Release --output-on-failure
```

Open `build/quickstart/hello.docx` after `create_and_reopen` passes and
`build/quickstart/quotation.docx` after `fill_quotation` passes. Reruns replace
the sample outputs. The [standalone project](samples/quickstart) calls
`find_package(FeatherDoc CONFIG REQUIRED COMPONENTS Core)` and links
`FeatherDoc::Core`. For a report with Chinese text and a table, see the
[Qt 6 example](samples/quickstart/qt_report.cpp) and its
[build instructions](docs/en/getting_started.rst).

## Feedback

[Search existing issues](https://github.com/wuxianggujun/FeatherDoc/issues) or
[report a bug or request a feature](https://github.com/wuxianggujun/FeatherDoc/issues/new/choose)
in English or Chinese. Include the version, OS, compiler, a minimal example and
the expected result. Remove sensitive data from any sample documents.

## Documentation

- English documentation: <https://wuxianggujun.github.io/FeatherDoc/en/>
- Simplified Chinese documentation: <https://wuxianggujun.github.io/FeatherDoc/zh-CN/>
- English API reference: <https://wuxianggujun.github.io/FeatherDoc/en/api/>
- Simplified Chinese API reference: <https://wuxianggujun.github.io/FeatherDoc/zh-CN/api/>
- English getting started: <https://wuxianggujun.github.io/FeatherDoc/en/getting_started.html>
- Simplified Chinese getting started: <https://wuxianggujun.github.io/FeatherDoc/zh-CN/getting_started.html>
- Word document workflows: <https://wuxianggujun.github.io/FeatherDoc/en/word_document_workflow.html>
- [Optional PDF workflows](https://wuxianggujun.github.io/FeatherDoc/en/api/pdf_workflow.html)
- Source docs: [`docs/index.rst`](docs/index.rst)
- Documentation maintenance: [`docs/documentation_maintenance_zh.rst`](docs/documentation_maintenance_zh.rst)
- Script task index: [`docs/script_task_index_zh.rst`](docs/script_task_index_zh.rst)

## What You Can Build

- Create and edit `.docx` packages.
- Edit paragraphs, runs, tables, rows, cells, styles, numbering, sections,
  headers, and footers.
- Fill bookmarks and content controls by tag or alias.
- Replace template slots with text, paragraphs, tables, rows, and images.
- Inspect fields, hyperlinks, comments, footnotes, endnotes, revisions, images,
  styles, numbering, and semantic document differences.
- Use `featherdoc_cli` for scriptable inspection and one-shot rewrites.

## Check business templates (optional)

On Windows with PowerShell 7, MSVC and NMake, this command builds the CLI and sample targets
in a separate directory, checks the contract, tender and Chinese invoice
templates, and writes `output/project-template-smoke/summary.md`. It skips the
Word visual checks. To select a specific Visual Studio installation, run the
command from its Developer PowerShell or set `VSINSTALLDIR` to its root directory.

```powershell
pwsh -NoProfile -File ./scripts/run_project_template_smoke.ps1 -SkipVisualSmoke
```

## Branch Policy

- `dev` is the active development branch.
- `master` is kept as the stable/release branch.
- Codex/local automation work should continue directly on the current `dev`
  branch by default. Do not create `codex/*` or other task branches unless the
  maintainer explicitly requests a new branch.
- Release tags should be created only after version, changelog, CI, and release
  checks are aligned.
- [Release Publish](.github/workflows/release-publish.yml) builds on a GitHub-hosted Windows runner after a version tag is pushed. [Prepare the reviewed Word evidence](docs/en/releases.rst) before tagging.

## Support / GPT Access

- GPT access and promotion link: <https://shop.input.im/?code=fbe6f3d5>
- Sponsor QR codes are kept below.

## Sponsor

If this project helps your work, you can support ongoing maintenance via the
following support QR codes.

<p align="center">
  <img src="sponsor/zhifubao.jpg" alt="Alipay QR Code" width="220" />
  <img src="sponsor/weixin.png" alt="WeChat Appreciation QR Code" width="220" />
</p>
<p align="center">
  <sub>Left: Alipay. Right: WeChat Appreciation.</sub>
</p>

## License

This fork should be described as source-available rather than open source for
its fork-specific modifications. See [`LICENSE`](LICENSE),
[`LICENSE.upstream-mit`](LICENSE.upstream-mit), and [`NOTICE`](NOTICE).
