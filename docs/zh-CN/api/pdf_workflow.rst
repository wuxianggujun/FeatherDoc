PDF 工作流
==========

PDF 支持仍是实验性、显式开启的能力。本页是 ``export-pdf`` 和
``import-pdf`` CLI 工作流、JSON 诊断、支持范围和发布验证引用的中文公开契约。

构建选项
--------

.. list-table::
   :header-rows: 1
   :widths: 24 32 46

   * - 工作流
     - CMake 选项
     - 用途
   * - PDF 导出
     - ``-DFEATHERDOC_BUILD_PDF=ON``
     - 启用 ``featherdoc_cli export-pdf`` 使用的进程内 PDF writer。
   * - PDF 导入
     - ``-DFEATHERDOC_BUILD_PDF_IMPORT=ON``
     - 启用 ``featherdoc_cli import-pdf`` 使用的 PDFium 文本导入器。

两个开关彼此独立，默认均为 ``OFF``。仅导入时只启用
``-DFEATHERDOC_BUILD_PDF_IMPORT=ON`` 并提供 PDFium。下面的根工程示例
为 CLI 同时启用两个方向，需要提前准备两套依赖。

即使显式启用导出，PDFio 也默认使用本地源码。只有需要由 CMake 下载时才传入
``-DFEATHERDOC_FETCH_PDFIO=ON`` 并省略本地源码路径。

.. code-block:: sh

   cmake -S . -B build-pdf -DFEATHERDOC_BUILD_PDF=ON -DFEATHERDOC_BUILD_PDF_IMPORT=ON -DBUILD_CLI=ON -DFEATHERDOC_PDFIO_SOURCE_DIR="$PWD/tmp/pdfio-src" -DFEATHERDOC_FETCH_PDFIO=OFF
   cmake --build build-pdf --config Release --target featherdoc_cli --parallel 1

模块与发布边界
--------------

默认的 Word 工程不加载 ``pdf/`` 子工程，不下载 PDF 依赖，不注册 PDF 命令。
普通 ``cmake --install`` 不安装 PDF 库、头文件、工作流文档或带 PDF 的 CLI。
即使构建时开启了转换功能，安装扩展也要单独指定 ``--component FeatherDocPdf``。

只需要 C++ 库时，先按 :doc:`../getting_started` 将核心库安装到 ``build/install``。
在仓库根目录执行以下命令即可单独构建写入器。示例使用已有的 PDFio v1.6.3 源码，
并假定 CMake 能找到 FreeType、ZLIB、PNG 和启用时的 HarfBuzz。

.. code-block:: sh

   cmake -S pdf -B build/writer -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$PWD/build/install" -DFEATHERDOC_BUILD_PDF=ON -DFEATHERDOC_FETCH_PDFIO=OFF -DFEATHERDOC_PDFIO_SOURCE_DIR="$PWD/tmp/pdfio-src"
   cmake --build build/writer --config Release --target FeatherDocPdf --parallel 1
   cmake --install build/writer --config Release --component FeatherDocPdf --prefix build/pdf-install

只需导入时，使用全新的构建目录，将 ``PDFium_DIR`` 指向 ``PDFiumConfig.cmake`` 所在目录。

.. code-block:: sh

   cmake -S pdf -B build/reader -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$PWD/build/install" -DFEATHERDOC_BUILD_PDF_IMPORT=ON -DFEATHERDOC_PDFIUM_PROVIDER=package -DPDFium_DIR="$PWD/tmp/pdfium"
   cmake --build build/reader --config Release --target FeatherDocPdfImport --parallel 1
   cmake --install build/reader --config Release --component FeatherDocPdf --prefix build/reader-install

同时使用两项能力时，在同一个 ``pdf/`` 构建目录开启两个开关，构建两个目标后安装一次。
消费方通过 ``CMAKE_PREFIX_PATH`` 同时指定核心和扩展的安装前缀，例如
``-DCMAKE_PREFIX_PATH="$PWD/build/install;$PWD/build/pdf-install"``。消费静态扩展时还需提供相应的链接依赖，例如导入所需的 PDFium。
使用共享扩展时须准备好运行库，消费方不再查找扩展的私有开发包。
集成 CLI 仅在所有启用的模块都能安装时才进入扩展安装包。

.. code-block:: cmake

   find_package(FeatherDocPdf CONFIG REQUIRED COMPONENTS Pdf)
   target_link_libraries(my_app PRIVATE FeatherDoc::Pdf)

读入时改用组件 ``PdfImport`` 和目标 ``FeatherDoc::PdfImport``。扩展依赖构建它时所用的
同版本核心。原来的 ``find_package(FeatherDoc CONFIG REQUIRED COMPONENTS Core Pdf)``
仍可转到独立包。只请求 ``Core`` 或 ``Word`` 时不查找扩展。
如需使用备用源码，将 ``FEATHERDOC_PDF_THIRD_PARTY_DIR`` 指向 PDFium 源码的 ``third_party`` 目录。
写入器使用备用源码、读入器使用源码或预编译文件路径时，对应库仅在构建目录可用。
每次切换配置都应使用干净的安装前缀，CMake 不会自动删除旧文件。

Windows 下可运行 ``scripts/run_install_find_package_smoke.ps1 -PdfInstallDir build/reader-install -PdfiumDir tmp/pdfium``
验证单独安装的导入器。脚本用单页 PDF 测试读取。双向安装时，它直接读取本轮写出的 PDF，
保存并重开 DOCX 核对文字。两种情况都会测试独立包和兼容入口。

导入器将 UTF-16 代理对合并为一个字符，支持基本多文种平面以外的扩展汉字。
孤立的代理码元会替换成 U+FFFD。
导入器从 PDFium 当前页的文字对象读取 Unicode ``ActualText``。即使 PDF 内部对象顺序
与实际页序不同，空白页也会保留。一个标记下的多个字形共用一段文字，
不同标记下的相同文字和同页未标记的正文都会保留。

PDF 导出
--------

``export-pdf`` 通过进程内 PDF writer 把 ``.docx`` 文档写成 PDF：

.. code-block:: sh

   featherdoc_cli export-pdf input.docx --output output.pdf --json
   featherdoc_cli export-pdf input.docx --output output.pdf --render-headers-and-footers --summary-json output.summary.json --json
   featherdoc_cli export-pdf input.docx --output output.pdf --render-headers-and-footers --expand-header-footer-page-placeholders --summary-json output.summary.json --json

常用选项：

* ``--output <pdf>`` 选择输出 PDF 路径。
* ``--render-headers-and-footers`` 渲染分节页眉和页脚。
* ``--expand-header-footer-page-placeholders`` 在导出时展开 ``{{page}}`` 和
  ``{{total_pages}}`` 占位符。
* ``--render-inline-images`` 启用受支持的行内图片渲染。
* ``--font-file <path>`` 和 ``--cjk-font-file <path>`` 提供显式字体。
* ``--font-map <family>=<path>`` 把文档字体族映射到字体文件。
* ``--no-font-subset`` 关闭 Unicode 字体子集。
* ``--no-system-font-fallbacks`` 关闭系统字体回退查找。
* ``--summary-json <path>`` 写出机器可读导出摘要。
* ``--json`` 输出机器可读命令结果。

CJK 字体来源必须显式可追溯。当前发行包不重新分发 CJK TTF / OTF / TTC 字体文件；
调用方通过 ``--cjk-font-file``、``--font-map``、``FEATHERDOC_PDF_CJK_FONT``、
测试专用 ``FEATHERDOC_TEST_CJK_FONT`` 或已安装的系统字体候选提供字体。未来若随包
分发 CJK 字体，必须选择 Noto Sans CJK、Source Han Sans 或 Source Han Serif 等
OFL 1.1 字体，并在 release manifest 中记录 source URL、精确版本、字体文件名、
LICENSE / NOTICE、Reserved Font Name 义务和打包审计证据。

成功 JSON 包含 ``command``、``ok``、``output``、``bytes_written`` 和实际选项：

.. code-block:: json

   {
     "command": "export-pdf",
     "ok": true,
     "output": "output.pdf",
     "bytes_written": 12345,
     "options": {
       "render_headers_and_footers": true,
       "render_inline_images": false,
       "expand_header_footer_page_placeholders": true,
       "subset_unicode_fonts": true,
       "use_system_font_fallbacks": true
     }
   }

失败 JSON
~~~~~~~~~

带 ``--json`` 时，失败输出保持 ``ok`` 为 ``false``，并报告 ``command``、
``stage`` 和 ``message``。文档或 writer 失败还可能携带 ``detail``、``entry`` 和
``xml_offset``：

.. code-block:: json

   {
     "command": "export-pdf",
     "ok": false,
     "stage": "export",
     "message": "failed to write PDF output",
     "detail": "Unable to create PDF file: output.pdf"
   }

未启用 PDF writer 时，``export-pdf`` 不会注册，也不会出现在 CLI 帮助中。
配置构建时启用 ``FEATHERDOC_BUILD_PDF`` 才会加入该命令。

当前导出失败阶段包括 ``"stage": "parse"``、``"stage": "open"``、
``"stage": "export"`` 和 ``"stage": "summary"``。

导出支持范围包括段落文本、基础表格、基础 run 样式、部分 CJK 字体回退流程、分节页面设置、
可选页眉页脚、可选行内图片，以及 PDF 视觉验证流程使用的回归样本。它不是生产级 Word
兼容排版引擎，复杂分页、完整 Word 字段求值、任意绘图重建和视觉级精确还原仍在稳定契约外。

开发构建和发布闸门证据仍记录在 ``BUILDING_PDF.md`` 和
``docs/pdf_release_readiness_checklist_zh.rst``。

PDF 导入
--------

``import-pdf`` 面向可提取文本和字符几何信息的 text-first PDF。它不是通用的
PDF-to-Word converter，也不承诺 arbitrary visual fidelity。

.. code-block:: sh

   featherdoc_cli import-pdf input.pdf --output imported.docx --json
   featherdoc_cli import-pdf input.pdf --output imported.docx --import-table-candidates-as-tables --json
   featherdoc_cli import-pdf input.pdf --output imported.docx --import-table-candidates-as-tables --min-table-continuation-confidence 90 --json

``--import-table-candidates-as-tables`` 显式启用表格候选提升。
``--min-table-continuation-confidence`` 调整跨页表格延续阈值。不要在正式页面写占位形式；
示例应使用具体数字阈值。

PDF 导入 JSON 诊断
------------------

本节说明 ``featherdoc_cli import-pdf --json`` 输出的 PDF import JSON diagnostics。

成功 JSON 包含通用 mutation 字段 ``command``、``ok``、``in_place``、
``sections``、``headers`` 和 ``footers``，随后是 PDF import 字段
``input``、``output`` 和导入计数：

.. code-block:: json

   {
     "command": "import-pdf",
     "ok": true,
     "in_place": false,
     "sections": 1,
     "headers": 0,
     "footers": 0,
     "input": "input.pdf",
     "output": "imported.docx",
     "paragraphs_imported": 2,
     "tables_imported": 1,
     "table_continuation_diagnostics_count": 2,
     "table_continuation_diagnostics": [
       {
         "page_index": 0,
         "block_index": 1,
         "source_row_offset": 0,
         "continuation_confidence": 0,
         "minimum_continuation_confidence": 0,
         "has_previous_table": false,
         "is_first_block_on_page": false,
         "is_near_page_top": true,
         "source_rows_consistent": true,
         "column_count_matches": false,
         "column_anchors_match": false,
         "previous_has_repeating_header": false,
         "source_has_repeating_header": false,
         "header_matches_previous": true,
         "header_match_kind": "not_required",
         "skipped_repeating_header": false,
         "disposition": "created_new_table",
         "blocker": "no_previous_table"
       },
       {
         "page_index": 1,
         "block_index": 0,
         "source_row_offset": 0,
         "continuation_confidence": 85,
         "minimum_continuation_confidence": 0,
         "has_previous_table": true,
         "is_first_block_on_page": true,
         "is_near_page_top": true,
         "source_rows_consistent": true,
         "column_count_matches": true,
         "column_anchors_match": true,
         "previous_has_repeating_header": false,
         "source_has_repeating_header": false,
         "header_matches_previous": true,
         "header_match_kind": "not_required",
         "skipped_repeating_header": false,
         "disposition": "merged_with_previous_table",
         "blocker": "none"
       }
     ],
     "import_table_candidates_as_tables": true
   }

命令行设置 ``--min-table-continuation-confidence`` 时会额外输出
``min_table_continuation_confidence``。
``table_continuation_diagnostics`` 按表格候选发现顺序排列，用于解释候选表格为什么新建表格、
为什么与上一页表格合并，或者为什么被阻止跨页合并。

设置阈值的运行会在 summary 层输出该阈值字段，并与 diagnostics 同时出现：

.. code-block:: json

   {
     "table_continuation_diagnostics_count": 2,
     "import_table_candidates_as_tables": true,
     "min_table_continuation_confidence": 90
   }

稳定字段包括：

* ``page_index``、``block_index``、``source_row_offset``。
* ``continuation_confidence``、``minimum_continuation_confidence``。
* ``has_previous_table``、``is_first_block_on_page``、``is_near_page_top``、
  ``source_rows_consistent``、``column_count_matches``、``column_anchors_match``。
* ``previous_has_repeating_header``、``source_has_repeating_header``、
  ``header_matches_previous``、``header_match_kind``、``skipped_repeating_header``。
* ``disposition``：``none``、``created_new_table`` 或
  ``merged_with_previous_table``。
* ``blocker``：拒绝跨页合并的第一个原因，成功合并时为 ``none``。

诊断对象字段按 CLI JSON 输出顺序展示，用户可见示例应与 CLI 实现保持一致：
``page_index``、``block_index``、``source_row_offset``、
``continuation_confidence``、``minimum_continuation_confidence``、
``has_previous_table``、``is_first_block_on_page``、``is_near_page_top``、
``source_rows_consistent``、``column_count_matches``、
``column_anchors_match``、``previous_has_repeating_header``、
``source_has_repeating_header``、``header_matches_previous``、
``header_match_kind``、``skipped_repeating_header``、``disposition`` 和
``blocker``。

``header_match_kind`` 可以是 ``none``、``not_required``、``exact``、
``normalized_text``、``plural_variant``、``canonical_text`` 或 ``token_set``。
``blocker`` 可以是 ``none``、``no_previous_table``、
``not_first_block_on_page``、``not_near_page_top``、
``inconsistent_source_rows``、``column_count_mismatch``、
``column_anchors_mismatch``、``repeated_header_mismatch`` 或
``continuation_confidence_below_threshold``。

重复表头续页候选合并时，诊断会显式记录规则决策：
``source_row_offset = 1`` 表示跳过候选表第一行重复表头，
``skipped_repeating_header = true``，``continuation_confidence = 95``，
``header_match_kind = exact``，``blocker = none``。该 confidence 是确定性的启发式分数，
不是概率。

.. code-block:: json

   {
     "source_row_offset": 1,
     "continuation_confidence": 95,
     "header_match_kind": "exact",
     "skipped_repeating_header": true,
     "disposition": "merged_with_previous_table",
     "blocker": "none"
   }

向已打开的 ``Document`` 导入时，只有成功后才替换内容，并保留原路径。
失败时原有编辑和段落句柄仍可使用。新建且尚未打开的目标可能保留已导入的部分内容，
保存前请先检查 ``result.success``。返回的计数记录导入进度。

显式传入 ``content_blocks`` 时，同一类型的索引不能重复或越界。列锚点可以留空，
也可以按列提供严格递增的有限坐标。单元格跨度须在表格内，且不能覆盖其他有文字的单元格。
空白页会中断跨页续表。

``inconsistent_source_rows`` 是内部一致性保护；
当前 parser 会按检测到的列锚点补齐候选表的每一行，因此正常导入不应把它当作稳定的用户可触发
blocker。

常见 continuation blockers：

* ``column_count_mismatch``：候选表格检测到的列数与上一张表不一致。
* ``repeated_header_mismatch``：重复表头语义不匹配。
* ``column_anchors_mismatch``：列锚点漂移超过容忍范围。
* ``continuation_confidence_below_threshold``：未达到
  ``--min-table-continuation-confidence``。
* ``not_first_block_on_page``：候选表格不是页面第一个内容块。
* ``not_near_page_top``：候选表格不在页面顶部附近。

代表性诊断片段：

下面的完整 blocker diagnostic object 按 CLI JSON 字段顺序展示常见拆表场景：

.. code-block:: json

   {
     "page_index": 1,
     "block_index": 0,
     "source_row_offset": 0,
     "continuation_confidence": 70,
     "minimum_continuation_confidence": 0,
     "has_previous_table": true,
     "is_first_block_on_page": true,
     "is_near_page_top": true,
     "source_rows_consistent": true,
     "column_count_matches": true,
     "column_anchors_match": true,
     "previous_has_repeating_header": true,
     "source_has_repeating_header": true,
     "header_matches_previous": false,
     "header_match_kind": "none",
     "skipped_repeating_header": false,
     "disposition": "created_new_table",
     "blocker": "repeated_header_mismatch"
   }

.. code-block:: json

   {
     "page_index": 1,
     "block_index": 0,
     "source_row_offset": 0,
     "continuation_confidence": 30,
     "minimum_continuation_confidence": 0,
     "has_previous_table": true,
     "is_first_block_on_page": true,
     "is_near_page_top": true,
     "source_rows_consistent": true,
     "column_count_matches": false,
     "column_anchors_match": false,
     "previous_has_repeating_header": true,
     "source_has_repeating_header": true,
     "header_matches_previous": false,
     "header_match_kind": "none",
     "skipped_repeating_header": false,
     "disposition": "created_new_table",
     "blocker": "column_count_mismatch"
   }

.. code-block:: json

   {
     "page_index": 1,
     "block_index": 0,
     "source_row_offset": 0,
     "continuation_confidence": 55,
     "minimum_continuation_confidence": 0,
     "has_previous_table": true,
     "is_first_block_on_page": true,
     "is_near_page_top": true,
     "source_rows_consistent": true,
     "column_count_matches": true,
     "column_anchors_match": false,
     "previous_has_repeating_header": true,
     "source_has_repeating_header": true,
     "header_matches_previous": true,
     "header_match_kind": "exact",
     "skipped_repeating_header": false,
     "disposition": "created_new_table",
     "blocker": "column_anchors_mismatch"
   }

.. code-block:: json

   {
     "page_index": 1,
     "block_index": 0,
     "source_row_offset": 0,
     "continuation_confidence": 85,
     "minimum_continuation_confidence": 90,
     "has_previous_table": true,
     "is_first_block_on_page": true,
     "is_near_page_top": true,
     "source_rows_consistent": true,
     "column_count_matches": true,
     "column_anchors_match": true,
     "previous_has_repeating_header": false,
     "source_has_repeating_header": false,
     "header_matches_previous": true,
     "header_match_kind": "not_required",
     "skipped_repeating_header": false,
     "disposition": "created_new_table",
     "blocker": "continuation_confidence_below_threshold"
   }

.. code-block:: json

   {
     "page_index": 0,
     "block_index": 2,
     "source_row_offset": 0,
     "continuation_confidence": 35,
     "minimum_continuation_confidence": 0,
     "has_previous_table": true,
     "is_first_block_on_page": false,
     "is_near_page_top": false,
     "source_rows_consistent": true,
     "column_count_matches": true,
     "column_anchors_match": true,
     "previous_has_repeating_header": false,
     "source_has_repeating_header": false,
     "header_matches_previous": true,
     "header_match_kind": "not_required",
     "skipped_repeating_header": false,
     "disposition": "created_new_table",
     "blocker": "not_first_block_on_page"
   }

.. code-block:: json

   {
     "page_index": 1,
     "block_index": 0,
     "source_row_offset": 0,
     "continuation_confidence": 45,
     "minimum_continuation_confidence": 0,
     "has_previous_table": true,
     "is_first_block_on_page": true,
     "is_near_page_top": false,
     "source_rows_consistent": true,
     "column_count_matches": true,
     "column_anchors_match": true,
     "previous_has_repeating_header": false,
     "source_has_repeating_header": false,
     "header_matches_previous": true,
     "header_match_kind": "not_required",
     "skipped_repeating_header": false,
     "disposition": "created_new_table",
     "blocker": "not_near_page_top"
   }

失败 JSON 保持 ``ok`` 为 ``false``，并报告 ``import`` 阶段：

.. code-block:: json

   {
     "command": "import-pdf",
     "ok": false,
     "stage": "import",
     "failure_kind": "table_candidates_detected",
     "message": "PDF text import detected table-like structure candidates; enable table-candidate import to import them as DOCX tables",
     "input": "input.pdf",
     "output": "imported.docx"
   }

``failure_kind`` 可以是 ``parse_failed``、``document_create_failed``、
``document_population_failed``、``extract_text_disabled``、
``extract_geometry_disabled``、``table_candidates_detected`` 或
``no_text_paragraphs``。未启用 ``--import-table-candidates-as-tables`` 且检测到表格候选时，
会报告 ``table_candidates_detected``，并且不会写出目标 DOCX。没有可提取文本段落的扫描件
或 image-only PDF 会报告 ``no_text_paragraphs``，同样不会写出目标 DOCX。

命令行解析错误仍使用 ``stage`` 为 ``parse`` 的通用 JSON 形状。当前消息包括
``missing value after --min-table-continuation-confidence``、
``invalid value after --min-table-continuation-confidence`` 和
``duplicate --min-table-continuation-confidence option``。Parse errors do not write the target DOCX。

PDF 导入支持范围和限制
----------------------

PDF import supported scope and limits 刻意保持保守。导入器是 text-first：从
extractable PDF text 和 character geometry 重建保守 ``Document``，再按需提升表格候选。

可靠范围：

* Paragraph import from extractable PDF text。
* Conservative table-candidate detection，覆盖简单对齐网格、key-value tables 和
  selected borderless aligned tables。
* Table candidates are rejected by default。
* Opt-in table promotion through ``--import-table-candidates-as-tables``。
* Cross-page table continuation：下一页顶部附近出现兼容表格候选时延续。
* Repeated-header detection：支持 exact text、whitespace/case/punctuation 归一化、
  conservative plural variants、small abbreviation whitelist，以及 token-set word order normalization。
* Conservative subtotal / total summary-row handling。
* Diagnostics through ``table_continuation_diagnostics``。

保守边界：

* Column-count mismatches、incompatible column anchors、semantic repeated-header mismatches、
  intervening paragraphs 或 low continuation confidence 会保持表格分离。
* Ordinary two-column prose、numbered lists、short-label prose 和 free-form forms 应保持段落。
* scanned PDFs、OCR、image-only tables、arbitrary nested table semantics、
  complex vector reconstruction、rotated or floating content recovery、
  exact visual reconstruction、arbitrary local column drift 都不属于稳定契约。
* Unsupported cases must fail or remain paragraphs，而不是静默生成误导性的 Word 结构。

发布验证
--------

开发环境和本地验证请看 ``BUILDING_PDF.md``。PDF 发布准入证据仍由发布治理脚本和有界
CTest 检查维护。
