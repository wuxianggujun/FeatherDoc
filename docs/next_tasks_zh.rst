后续任务清单（中文）
====================

状态日期：2026-12-27

本页是当前长任务的可执行 backlog。Word/DOCX 收尾后项目进入维护模式，
本页后续只记录 bug、安全、兼容性、构建、测试和文档维护项。它承接
:doc:`current_direction_zh` 的三条主线，但比路线说明更具体：每个任务都要能落到
脚本、源码、文档、测试或发布治理材料上。
长期逐轮执行台账见 :doc:`long_task_board_zh`，本页负责保留完整 backlog。

任务清单维护 marker：``next_tasks_zh``。


执行原则
--------

1. 只在 ``dev`` 分支推进开发；不创建 ``codex/*`` 开发分支。
2. 每个任务先做最小可验证闭环，再扩展覆盖面。
3. 代码、脚本、文档和测试要一起推进；不能只补说明不补契约。
4. 发布治理相关改动必须能进入 reviewer-facing bundle，至少覆盖
   ``START_HERE.md``、``ARTIFACT_GUIDE.md`` 或 ``REVIEWER_CHECKLIST.md``。
5. Windows / PowerShell / 中文输出默认按 UTF-8 处理，避免重新引入乱码。
6. 重型 Word、PDF、CMake 或完整 CTest 验证只在明确的里程碑、集成或发布边界执行；
   必须使用隔离构建目录、单并发，并在结束后回收本轮资源。


P0：当前发布与 CI 守护
----------------------

这些任务优先级最高，目标是保证 ``dev`` 可持续推进。

1. 跟踪当前 ``dev`` 最新提交的 GitHub Actions：

   * Docs Pages 必须保持绿色。
   * Linux CMake CI、macOS CMake CI、Windows MSVC CI 若失败，先抓日志定位。
   * Windows MSVC CI 仍是最高风险入口，因为它同时覆盖 MSVC、PowerShell、UTF-8 和发布资产预览。
   * `v1.13.4 <https://github.com/wuxianggujun/FeatherDoc/releases/tag/v1.13.4>`_
     已于 2026-08-27（UTC）发布，提交为 ``adf23fae6b458c81ef81aebd7fd8910d4211e1cb``。
   * ``v1.14.0`` 升级到 ABI 1.14，下游需要重新编译。发布前核对 Linux SONAME、
     安装包版本、Word 截图和 MSVC 外部工程。macOS 常规检查使用 Intel，手动触发
     时可选择 ``macos-latest`` 复核 ARM64。最新 CI 状态以 ``gh run list --branch dev`` 为准。
   * Issues 已开启，Bug 和功能建议均可从
     `反馈入口 <https://github.com/wuxianggujun/FeatherDoc/issues/new/choose>`_ 提交。
     遇到文本丢失时，分别核对打开后、编辑后以及保存重开后的文本和部件 XML。
   * 安装验收先用干净前缀执行 ``test/cmake/CheckCoreInstall.cmake``，确认 Word 包没有 PDF
     文件。只有显式验证转换能力时才单独构建 ``pdf/``、安装 ``FeatherDocPdf`` 组件。
   * 模板回归要核对汇总与单份渲染报告中的 ``request.bindings``，确认书签和文本仍是结构化字段。
   * 2026-12-25 检查时，``security-sanitizers-fuzz.yml`` 的 GitHub 状态为
     ``disabled_inactivity``。发布前复核工作流是否已恢复，核对待发布提交的检查结果。
   * 已修复 Windows MSVC 中 ``release_candidate_visual_verdict`` 和
     ``release_candidate_visual_verdict_reports`` 的 release material safety
     失败：入口材料现在保留完整 project-template governance contract，
     dashboard action group 也固定输出 ``blocker=`` / ``entries=`` marker。
   * ``ec098480b4b9259afdc0b5964c74ccff5b11751d`` 暴露出的 Linux、macOS 与
     Windows Build step 长时间无定位输出问题已通过 step timeout、verbose 日志与
     后续 CI 守护闭环收口；后续 CI 若再次卡住，仍先抓对应失败或停滞 step。
   * 下一步继续守护最新 ``dev`` CI；若后续 CI 失败，仍先回到本项抓日志定位。

2. 保持分支策略：

   * 本地只用 ``dev`` 做开发。
   * 定期确认本地和远端不存在 ``codex/*`` 分支。
   * 固定用 ``git branch --list "codex/*"`` 和
     ``git branch -r --list "origin/codex/*"`` 复查临时开发分支。
   * 不做 ``git reset --hard``、强推或整分支回滚。

3. 保持轻量验证基线：

   * ``git status --short --branch``
   * ``git diff --check``
   * 与当前改动直接相关的 PowerShell 契约测试
   * 必要时检查 ``gh run list --branch dev`` 的最新 CI 状态


P0：Word/DOCX 安全与兼容性
-------------------------

本项只处理 Word/DOCX 核心，不扩展 PDF 主线。``v1.13.3`` 已完成发布，当前状态为
``DONE``；后续只处理可复现的输入边界、失败原子性与句柄生命周期维护问题：

1. POSIX 保存事务已补临时文件 ``0600``、目标 mode/``umask`` 继承、文件
   ``fsync`` 和替换后父目录 ``fsync``；同步失败分成替换前
   ``output_file_sync_failed`` 与替换后
   ``output_directory_sync_failed_after_replace``。
2. 保存失败路径已消除 ZIP entry 资源泄漏；PKWARE 字节算法已改为显式 32 位
   无符号运算，避免 sanitizer 报有符号溢出。
3. 已增加 Clang ASan/UBSan 和 libFuzzer 基础设施，覆盖 DOCX
   ``open -> save_as -> strict reopen`` 与 CLI JSON value skip；默认构建不启用。
4. ``1.13.x`` 已增加冻结的 ``v1.13.2`` source consumer 编译测试；shared ABI
   明确按 ``major.minor`` 管理，跨 minor 升级要求下游重编译。
5. 本地 Word-only 构建 ``518/518``、CTest ``83/83`` 已通过；WSL/ext4 sanitizer
   ``document_core`` 已通过 61 个 case / 1039 个断言、source compatibility test、
   DOCX 100 次短 fuzz 和 JSON 1000 次短 fuzz。install + ``find_package`` consumer
   已用中文、日文和 emoji 路径完成保存与重开，shared library SONAME 已验证为
   ``libFeatherDoc.so.1.13``。Windows MSVC、Linux GCC/Clang、macOS 和原生 Ubuntu
   sanitizer/fuzz CI 均已通过，Windows Unicode 回归与 Darwin 目录同步已收口。
6. 已发布的 ``v1.13.4`` 修复覆盖 ZIP entry 的非法 UTF-8、重复/大小写歧义、路径穿越，
   lazy reopen / 图片提取 / 保存源复制的全包复验和 reader close 错误，Custom XML
   语义限制，深层 XML 迭代遍历，图片 parser/字号数值边界，恶意 ``gridSpan`` 与
   63 列上限，编号/review/tracked-change ID 耗尽及相关失败原子性，``Document`` move
   和 ``move_section()`` 的句柄失效。
7. 保存管线以及已迁移的 singleton、分节、样式等关键 mutation 已具备隔离事务和
   fail-Nth 故障注入回归；``save_as()`` 还遍历当前观测到的全部标准 ``new`` 分配点，
   验证失败时原目标不变、无临时文件残留且同一对象可重试。尚未逐项迁移的任意 DOM mutation
   仍缺少统一的 generation-aware transaction；这部分继续作为独立架构任务推进，
   不能据此宣称整个 API 已具备通用 OOM 原子性。
8. 表格属性 mutation 已完成当前公开 setter/clear 批次；结构 mutation 已逐项完成
   cell/row 插入删除、merge/unmerge、列插入删除和 ``TableRow::append_cell()``。
   ``gridSpan`` / ``vMerge`` 没有独立公开 setter，由已完成的 merge/unmerge API 管理。
   ``Table::append_row()`` 已完成最后一轮收尾；表级 insert/clone/remove 和
   document/template append 入口已完成定向审查，未发现需要扩大范围的明确缺陷。
   本专项随后进入 ``DONE``，后续只做回归维护。
9. 每个小 API 改动只在 Windows/MSVC 构建受影响的 target，并只运行对应精确
   doctest case；不运行本地 WSL、完整 CTest、sanitizer/fuzz 或全矩阵 CI。
   PugiXML/global fail-Nth 用例保留在 allocation-failure 专用配置中，由 GitHub
   Actions 的专用矩阵验证。
10. 临时构建目录统一放在仓库 ``.codex-temp`` 下，构建使用 ``--parallel 1``；每轮
    定向验证结束后确认 ``cmake`` / ``ninja`` / ``cl`` / ``link`` / ``ctest`` 已退出，
    再删除该轮不再复用的临时构建目录。只有维护者明确宣布大功能、模块里程碑、跨模块
    集成或发布 gate 时，才执行完整 Windows 验证和 GitHub Actions 矩阵。
11. ``Table::append_row()`` 收尾后冻结新的功能扩张；PDF 保持实验性 opt-in，
    仅接受必要维护，不新增 PDF visual baseline 或大样例。
12. ``TableCell::set_fill_color()`` 本地定向验证（2026-08-13）：Windows/MSVC Release
    成功构建 ``xml_handle_retirement_tests`` 单 target；精确 case
    ``table cell fill updates preserve handles and unrelated XML content`` 通过 ``1/1``、
    ``48/48``。两项相关文档契约测试通过；未运行 WSL 或全量测试，临时构建目录和本轮
    构建进程已回收。
13. ``TableCell::set_width_twips()`` 本地定向验证（2026-08-13）：Windows/MSVC Release
    成功构建 ``xml_handle_retirement_tests`` 单 target；精确 case
    ``table cell width updates preserve handles and unrelated XML content`` 通过 ``1/1``、
    ``44/44``。首次增量编译暴露 checked helper 未经当前依赖头声明，已改用本文件既有
    属性写入加值验证并重新编译通过；未运行 WSL 或全量测试，临时构建目录和进程已回收。
14. ``TableRow::append_cell()`` 本地定向验证（2026-08-21）：Windows/MSVC Release/NMake
    并发 1 成功构建 ``table_structure_unit_tests``，精确 ``table append cell*`` 两个 case
    通过 ``2/2``、``331/331``；``xml_handle_retirement_tests`` target 同时完成 CI-only
    fixture 类型检查。未运行本地 WSL、完整 CTest、sanitizer/fuzz 或 allocation-failure
    suite；Clang fixture 由推送后的 security workflow 验证。
15. ``Table::append_row()`` 最终集成验证（2026-08-26）：隔离 WSL Release/Ninja
    Word-only 构建通过 ``1259/1259``；精确 ``table append row*`` 通过 ``4/4``、
    ``215/215``，``table_structure_unit`` 与 ``xml_handle_retirement`` 通过 ``2/2``。
    首轮完整 CTest 唯一失败是 DrvFS 不支持在构建目录创建 FIFO；夹具改到原生临时目录后，
    ``body_image_unit`` 聚焦重试 ``1/1``，最终完整 CTest ``143/143``。本地未运行
    sanitizer、fuzz 或 allocation-failure suite；当前改动仍需下一次 Windows/MSVC
    本地或托管验证。


P1：模板契约与项目模板工作流
----------------------------

目标：让真实业务模板可以被接入、校验、生成、回归和发布。

1. 扩大真实业务模板语料样本：

   * 增加合同、制度文件、发票、报告、通知、标书等典型 ``.docx`` / ``.dotx`` 样本。
   * 保持样本进入 project-template smoke manifest，而不是散落在本地输出目录。
   * 继续校准 schema patch、style rename / merge、content-control 修复建议的置信度。
   * 仓库真实 ``samples/project_template_smoke.manifest.json`` 的业务语料覆盖已由
     ``check_project_template_smoke_manifest_test.ps1`` 直接锁定：必须保留 invoice、
     contract、policy、report、notice、tender 6 类 document type，并全部保持为
     registered corpus 入口；contract 已通过
     ``contract-template`` 注册为轻量 schema-baseline / render-data 语料，notice 已通过
     ``part-template-validation-smoke`` 注册为轻量通知模板语料，policy 已通过
     ``resolved-schema-baseline-smoke`` 注册为轻量 schema-baseline 语料，report 已通过
     ``project-report-schema-baseline-smoke`` 注册为轻量 schema-baseline / visual-smoke
     语料，tender 已通过 ``tender-template`` 注册为轻量 schema-baseline /
     render-data / visual-smoke 语料。后续如果再新增 planned corpus，仍必须暴露
     ``registration_blocker``、``next_action`` 与 ``smoke_contract``，并由 manifest
     check JSON / text 报告和 manifest description 同步汇总为
     ``planned_business_template_registration_actions``，避免语料扩展停留在不可执行说明。
   * ``build_project_template_delivery_readiness_report.ps1`` 的 manifest-only warning
     现在会把 ``planned_business_template_registration_actions`` 同步写入 JSON；当前
     仓库真实 manifest 该列表为空，后续若再新增 planned corpus，则必须包含每个
     planned corpus 的 ``id``、``registration_blocker`` 和 ``next_action``，方便
     reviewer 直接按阻断原因继续注册真实业务模板。

2. 强化 project-template workflow dashboard：

   * 继续把 onboarding governance 与 delivery readiness 的
     ``release_ready``、blocker、warning、``next_action`` 串到 dashboard。
   * 在 reviewer-facing bundle 中保持 dashboard status、release_ready、计数、
     证据路径和下一步命令可见。
   * dashboard 现在会从 delivery readiness 汇总
     ``planned_business_template_registration_actions``，并在 JSON / Markdown 中展示
     planned corpus 的来源、``id``、``registration_blocker`` 与 ``next_action``，
     让工作流总览不只显示阻断组，也能直接看到待注册业务模板动作。
   * dashboard 已补 ``next_action_summary_by_source``，按来源 report 分组展示
     ``next_action_summary``，Markdown 中同步展示每个 source 的
     ``action_group_count`` 与源 JSON，避免多项 schema approval 或多模板阻断
     只显示第一条 action。
   * ready dashboard 的 action group 已由 release candidate visual verdict 回归锁定：
     即使没有 blocker / entries，``ARTIFACT_GUIDE.md``、``REVIEWER_CHECKLIST.md``
     和 ``START_HERE.md`` 也必须保留 ``blocker=(none)`` 与 ``entries=(none)``
     marker，方便 reviewer 和 material-safety 使用同一字段解释。
   * blocked dashboard 的多 action group 已由 release note bundle fixture 回归锁定：
     ``ARTIFACT_GUIDE.md``、``REVIEWER_CHECKLIST.md`` 和 ``START_HERE.md`` 必须同时
     展示 onboarding governance 与 delivery readiness 两组 action，避免只显示第一组
     ``next_action_summary``。
   * release note bundle 的三份入口材料现在也会输出
     ``next_action_summary_by_source``，按 source 显示 ``action_group_count`` 与
     ``source_json``，让 reviewer 不必只依赖 flat action group 文本判断来源。
   * ``release_handoff.md`` 与 ``final_review.md`` 也应保持同一组 dashboard
     action group / action source 证据，避免发布交接和最终审查只显示 dashboard
     counts 而丢失来源分组。

3. 多项目 schema approval 维护体验：

   * 让 schema approval history 更适合多项目、多模板、多轮审批。
   * 增强 pending / rejected / approved 状态的人工复核入口。
   * 保持 ``project_template_approval_matrix`` 可按 ``project_id`` /
     ``template_name`` 展示最新状态、历史阻断和 reviewer action。
   * ``project_template_approval_matrix`` 已增加 ``reviewer_action_summary``、
     ``reviewer_action_reason`` 和 ``reviewer_actions``，并用 pending /
     rejected fixture 覆盖人工复核入口。
   * ``reviewer_action_*`` 字段已从 approval history 接入 delivery readiness、
     release blocker rollup 和 release governance handoff。
   * 同一组 reviewer action 字段已纳入 release note bundle 入口材料，
     ``REVIEWER_CHECKLIST.md`` 会输出 reviewer action、原因和候选动作，
     release note bundle 回归会同时验证 material safety 审计。

4. schema migration 人工复核入口：

   * 为 schema patch / migration 输出更明确的修复建议。
   * 区分自动可修复、需人工确认、必须阻断发布三类动作。
   * 对 content-control / Custom XML repair plan，保留
     ``repair_action_class_summary`` 和 ``repair_action_classes``，并让每类动作都能追溯到
     ``source_report_display``、``source_json_display`` 和 ``command_template``。
   * 保持 ``source_schema``、``source_report_display``、``source_json_display`` 和
     ``open_command`` 一路透传到发布材料。


P1：Release governance 与发布材料一致性
----------------------------------------

目标：让发布面板从机器证据到人工 checklist 都能直接定位阻断来源。

1. 继续补齐 release blocker rollup 周边的人工作业分流：

   * blocker / warning / action item 必须带 source 和 command。
   * content-control ``repair_action_classes`` 必须保持从 governance report 到
     release blocker rollup、handoff、bundle、reviewer checklist 的同名透传。
   * final review、handoff、bundle 和 reviewer checklist 应显示同一组治理明细。
   * project-template workflow dashboard 的 ``next_action_summary`` 与
     ``next_action_summary_by_source`` 必须同时进入 ``final_review.md``、
     ``release_handoff.md``、``ARTIFACT_GUIDE.md``、``REVIEWER_CHECKLIST.md`` 和
     ``START_HERE.md``，并保留 ``blocker=(none)`` / ``entries=(none)`` 这类空值
     marker。
   * 避免只保留汇总计数，丢失具体阻断项。
   * schema approval history 的 ``reviewer_action_summary``、
     ``reviewer_action_reason`` 和 ``reviewer_actions`` 已进入 rollup 与 handoff；
     后续 bundle/checklist 改动必须继续保留。

2. 加强发布资产 contract：

   * ``release_assets_manifest.json`` 继续保留 project-template governance contracts。
   * ``requires_reviewer_action``、``reviewer_action_summary``、
     ``reviewer_action_reason`` 和 ``reviewer_actions`` 已纳入
     ``release_assets_manifest.json`` 的 delivery readiness / onboarding governance
     contract，并进入 manifest signoff 必备字段。
   * GitHub Release refresh / publish 前必须能从 manifest 复核 release readiness。
   * 资产上传、release notes 同步和正式发布保持分步可控。

3. 维护 release material safety：

   * 新增发布材料字段时同步补 ``assert_release_material_safety`` 覆盖。
   * 如果字段只出现在 detached notes 而没有进入入口材料，应视为不完整。
   * 重点保护 ``START_HERE.md``、``ARTIFACT_GUIDE.md``、``REVIEWER_CHECKLIST.md``。
   * ``repair_action_classes`` 已纳入 release material safety 静态/样例断言，
     后续入口材料重构时必须继续保留同名字段和三类 action marker。
   * content-control ``action=sync_or_fill_bound_content_control`` 已纳入
     JSON、entrypoint 和 release asset manifest 合同。
   * release note bundle 四份入口文档已通过统一 helper 断言
     ``action=sync_or_fill_bound_content_control`` 和
     ``action=review_duplicate_content_control_binding``，防止 reviewer-facing
     文档丢失可分流处理的 action id。
   * release note bundle fixture 已补 ``repair_action_classes``，统一 helper
     现在要求四份入口文档保留 content-control blocker 的
     ``release_blocking`` / ``auto_repair_candidate`` /
     ``manual_confirmation_required`` 以及 duplicate-binding action item 的
     ``manual_confirmation_required``。
   * ``REVIEWER_CHECKLIST.md`` 已补 content-control blocker 与
     duplicate-binding action item 的精确 source / command guidance 断言，
     包括 source report、source JSON、action、open command 和
     command template。
   * schema approval ``reviewer_action_*`` 已进入 ``release_handoff.md``、
     ``ARTIFACT_GUIDE.md``、``REVIEWER_CHECKLIST.md`` 和 ``START_HERE.md``，
     并由 release note bundle fixture 断言入口材料与 material safety 审计。
   * release asset manifest 已开始承接 schema approval reviewer action 字段，
     ``publish_github_release.ps1`` 也已补上传后 manifest 刷新回归，确保
     ``upload.remote_assets`` 只记录 manifest assets 中的正式 ZIP，并保留远端
     URL、大小和下载计数。
   * packaged ``release_assets_manifest.json`` 与 manifest signoff 必备字段现在还会
     保留项目模板业务维度：``business_document_type_summary`` 与
     ``corpus_role_summary`` 必须从 delivery readiness / onboarding governance
     contract 继续进入入口材料、handoff / final review traces 和 release note bundle
     回归，避免发布面板只剩 readiness 状态而丢失真实业务语料覆盖信息。
   * release asset manifest 的 material safety 负例已补到
     ``reviewer_action_reason`` 和 ``reviewer_actions``，避免只用
     ``reviewer_action_summary`` 代表整组 reviewer action 字段。
   * package release assets 的三份入口材料已补 ``reviewer_action_*`` 值级断言，
     要求 readiness / onboarding 的 no-action 语义与对应 contract 出现在同一条
     reviewer-facing 材料里。
   * release note bundle 现在会逐行断言 ``START_HERE.md``、
     ``ARTIFACT_GUIDE.md`` 和 ``REVIEWER_CHECKLIST.md`` 的 manifest signoff
     同时包含 ``status``、``release_ready``、``reviewer_action_*``、
     ``source_report_display`` 和 ``source_json_display`` 等完整必备字段；
     三个入口生成脚本也由文档契约测试锁定同一字段集合。
   * ``release_body.zh-CN.md`` 和 ``release_summary.zh-CN.md`` 的
     project-template governance contract 摘要已从 blocker/action item 证据聚合
     ``requires_reviewer_action``、``reviewer_action_summary``、
     ``reviewer_action_reason``、``reviewer_actions``、
     ``business_document_type_summary`` 和 ``corpus_role_summary``，避免 release notes
     只展示 readiness 状态而丢失人工复核动作或业务语料覆盖信息。
   * ``sync_github_release_notes.ps1`` 的 fake gh 回归现在显式在 audited release
     body 中放入 project-template business dimension markers，并在同步后的 GitHub
     Release body 中断言 ``business_document_type_summary`` 与
     ``corpus_role_summary`` 未丢失，避免发布页刷新只保留 release notes 文本而漏掉
     业务语料覆盖信息。
   * release blocker rollup 现在会把 ``source_reports`` 继续写入 release
     candidate summary / steps，并在 rollup Markdown、governance handoff Markdown
     和 ``final_review.md`` 中展示 project-template
     ``business_document_type_summary`` 与 ``corpus_role_summary``；对应
     ``rollup_auto_discover`` 与 ``handoff`` 回归已锁住 JSON、Markdown 和 final review
     三层输出。
   * release note bundle / reviewer checklist / packaged
     ``release_assets_manifest.json`` 已继续保留同一组 project-template business
     dimensions；完整 package、allow-incomplete package 和 warning-only readiness
     package 回归都会锁定 ``business_document_type_summary`` 与
     ``corpus_role_summary`` 的值级输出。
   * release material safety 负例已补充：packaged manifest 若缺失
     ``project_template_delivery_readiness_contract.business_document_type_summary``，
     或 ``project_template_onboarding_governance_contract.corpus_role_summary`` 为空，
     审计必须失败，避免只校验字段名而漏掉空数组或空值。
   * 文档契约测试已锁定 ``write_release_body_zh_summary.ps1`` 的 reviewer action
     与业务维度聚合 helper，以及 release note bundle 对上述字段值的断言，避免后续
     重构只保留 release notes 文本而丢失源级聚合路径。
   * reviewer action 聚合路径还会被源级契约约束为同时扫描 blocker、action item
     和 warning，并按 ``report_id`` / ``source_schema`` 关联证据，避免只从某个
     偶然存在的 blocker 取值。
   * release note bundle 回归已补 warning-only 变体：当 delivery readiness 的
     reviewer action 只存在于 warning 时，``release_body.zh-CN.md`` 和
     ``release_summary.zh-CN.md`` 仍必须输出 ``requires_reviewer_action``、
     ``reviewer_action_summary``、``reviewer_action_reason`` 和
     ``reviewer_actions``。
   * content-control blocker 与 duplicate-binding action item 的 release note
     bundle 回归已改为同一 Markdown list block 断言：``source_report_display``、
     ``source_json_display``、``repair_action_classes``、``repair_strategy``、
     ``repair_hint`` 和 ``command_template`` 必须和对应 action 出现在同一治理项内。
   * project-template workflow dashboard 的 ``next_action_summary_by_source`` 已继续
     进入 release candidate summary，并在 ``ARTIFACT_GUIDE.md``、
     ``REVIEWER_CHECKLIST.md`` 和 ``START_HERE.md`` 输出每个 source 的
     ``action_group_count`` 与 ``source_json``。
   * GitHub Release refresh / publish workflow artifact 输出已补契约检查，
     锁定 ``RELEASE_OUTPUT_ROOT``、``publish_github_release.ps1`` 调用、
     ``release-refresh-output`` / ``release-publish-output`` 以及
     ``${{ env.RELEASE_OUTPUT_ROOT }}/**`` 上传路径，避免 artifact path 和实际输出根
     漂移。
   * GitHub Release refresh / publish workflow 现在会在调用发布脚本前只清理
     workspace 内的 ``RELEASE_OUTPUT_ROOT``，避免 self-hosted runner 旧
     ``output/release-assets`` 残留混入本轮 release artifact；递归清理前的边界判断
     已改为 ``GetRelativePath`` containment contract，避免简单字符串前缀误判相邻
     workspace 路径。
   * ``publish_github_release.ps1`` 的离线 fake gh 回归现在显式覆盖 GitHub Release
     同时返回 ``release_assets_manifest.json`` 的场景，要求 ``upload.remote_assets``
     仍只记录 manifest 中列出的三份正式 ZIP。
   * ``package_release_assets.ps1 -UploadReleaseTag`` 的直接上传路径也由 fake gh
     safety fixture 覆盖：远端同时存在 manifest 和 unrelated asset 时，生成的
     ``release_assets_manifest.json`` 只记录三份正式 ZIP 的 URL、大小和下载计数。
   * ``upload.remote_assets`` 规则已补进 ``assert_release_material_safety.ps1``
     的 manifest 静态 contract：上传成功时只允许三份正式 ZIP，且必须带 URL、
     大小和下载计数；manifest 自身或 unrelated asset 混入远端资产清单时必须
     触发失败。
   * ``upload.remote_assets`` 的 URL contract 继续收紧：三份正式 ZIP 的 URL
     必须是不含 userinfo、query 或 fragment 的规范 URL，并通过 URL path 指向
     ``/releases/download/<tag>/<asset>.zip``；完整 path 必须精确等于同名资产文件的
     release download 路径，release download 路径必须包含请求发布 tag。material safety 负例已覆盖
     wrong-file URL、wrong-tag URL、userinfo 泄漏、query / fragment 参数污染、
     文件名只在 query 中出现、nested release download path、非 zip 文件名，以及
     tag 出现在非 release download 路径中的场景。
   * ``upload.release_url`` 也已纳入 path 级 release tag contract：必须是有效
     HTTP(S) absolute URL，不能带 userinfo、query 或 fragment，并且 URL path 必须指向
     ``/releases/tag/<tag>``；wrong-tag、query-only tag、userinfo 泄漏、
     query / fragment 参数污染、非 release tag path 和非 HTTP URL 均会触发
     material safety 失败。
   * ``upload.remote_assets`` 的每个远端资产 URL 还必须与
     ``upload.release_url`` 使用同一 scheme 和 host，避免发布页证据与 ZIP 下载证据来自
     不同传输上下文或不同远端。material safety 负例已覆盖跨 scheme 和跨 host 资产 URL。
   * 同一组远端资产 URL 还必须与 ``upload.release_url`` 共享 ``/releases/...``
     前的 release path prefix，避免同 host 下其他仓库或路径的资产混入本轮发布证据。
     material safety 负例已覆盖跨 release path prefix 的资产 URL。
   * ``upload.remote_assets`` 的 ``size_bytes`` / ``download_count`` 现已改为严格整数
     校验，避免 PowerShell 把小数四舍五入后误判为合法值；对应负例已补入
     ``assert_release_material_safety_manifest_cases.ps1``。
   * package release assets safety 的 staged path 断言现在同时接受
     ``<windows-absolute-path>`` 占位和 repo-relative public display，避免 CMake
     build dir 位于仓库内时把安全公开路径误判为失败。
   * release candidate visual verdict 现在会断言 ready project-template workflow
     dashboard action group 的 ``source``、``action``、``blocker=(none)`` 和
     ``entries=(none)`` 同行进入三份入口材料，避免 P1 dashboard 和 release
     governance 对空 blocker / empty entries 的解释不一致。
   * release note bundle 的 blocked dashboard fixture 已扩展为两组
     ``next_action_summary``，并断言三份入口材料与 reviewer checklist action item
     同时展示两组 source / action / blocker / entries，避免 release governance
     回归到只展示第一条人工处理动作。
   * release blocker rollup / release governance handoff Markdown 对
     ``reviewer_actions`` 的透传已由最新提交补齐；``6a438404`` 对应 Linux、macOS、
     Windows MSVC、Docs Pages 与 security sanitizer/fuzz workflow 均已通过。后续继续
     守护 release material safety 与 release asset manifest 的发布字段 contract；
     若新 CI 失败，则先修 CI。


5. 本轮收口 strict integer contract：release material safety 的 core、json、manifest
   contract 已统一改用严格整数解析 helper，测试样例同步补齐小数、字符串整数、
   布尔值和空值负例，避免 PowerShell ``[int]`` 软转换误放行。
   ``test/assert_release_material_safety_test.ps1`` 已通过；负例夹具输出的 forbidden
   诊断为预期结果，不再保留“下一步先跑”的过期状态。

P2：样式与编号治理
------------------

目标：让下游可以稳定控制文档骨架，而不是生成后手工修标题和列表。

1. 完善 merge restore 冲突处理：

   * 补齐同名样式、缺失 source style、节点序号漂移、部分恢复失败的审计路径。
   * 保持 dry-run、plan-only、正式 restore 三种模式输出一致的 review handoff。
   * 让 release governance 能直接展示 restore issue 的最小风险动作。

2. 基于真实语料校准样式建议置信度：

   * 对 style merge / rename suggestion 增加更多真实文档验证。
   * 继续收敛 ``recommended``、``strict``、``review``、``exploratory`` profile。
   * 对低置信度建议输出人工复核原因，而不是直接进入自动修复。
   * ``write_style_merge_suggestion_review.ps1`` 已开始把低于
     ``recommended_min_confidence`` 的建议派生为 ``manual_review_reasons``，并固定输出
     ``manual_review_required``、``manual_review_reason_count`` 和
     ``manual_review_before_apply``，让 reviewer 可以直接看到 source / target style、
     confidence、阈值和 reason code。
   * ``build_document_skeleton_governance_report.ps1`` 已接收 ``-StyleMergeReviewJson``，
     并把 ``style_merge_manual_review_reason_count`` 与 ``manual_review_reasons``
     透传到 summary、Markdown 和 ``review_style_merge_suggestions`` action item；
     ``build_document_skeleton_governance_rollup_report.ps1`` 会继续聚合
     ``total_style_merge_manual_review_reason_count``。

3. 面向 heading / list / theme 的稳定重构入口：

   * 把标题层级、列表体系、主题字体和语言继承纳入更明确的 mutation API。
   * 继续保护 builtin/default style、basedOn、next、link 依赖。
   * 保持 numbering catalog 与 style numbering 的双向衔接。

4. 强化 document skeleton governance：

   * exemplar catalog 冲突审计已落地：同一 ``document_key`` 出现多个不同
     ``exemplar_catalog_path`` 时，报告会输出 ``exemplar_conflict_count`` /
     ``exemplar_conflicts``，并生成 release blocker、review action 与可复跑的
     ``diff-numbering-catalog`` 命令。
   * numbering catalog patch 衔接已落地为结构化人工审阅计划：顶层
     ``catalog_patch_plan_count`` / ``catalog_patch_plans`` 与冲突上的
     ``catalog_patch_plan_id`` / ``catalog_patch_plan`` 固定关联
     ``featherdoc.numbering_catalog_governance_patch_plan.v1``。计划保持
     ``status=awaiting_authoritative_catalog``、``safe_to_apply=false``、
     ``automatic_patch_available=false``、``patch_apply_supported=false``、
     ``manual_review_required=true`` 与
     ``requires_authoritative_catalog_selection=true``，不会把来源冲突误当作可自动 apply。
   * 计划只声明 ``upsert_levels`` / ``upsert_overrides`` / ``remove_overrides`` 为
     ``supported_patch_operations``；``definition_topology_changes`` /
     ``instance_topology_changes`` 会进入 ``unsupported_automatic_changes``。候选源、
     ``reviewer_inputs``、``patch_counts``、``diff_commands`` / ``review_command``、
     ``patch_command_template``、``lint_command_template``、
     ``verification_command_template`` 与有序 ``required_steps`` 均保留在计划中。
   * 候选源会保留 ``candidate_catalog_count`` / ``candidate_catalog_paths`` /
     ``candidate_catalog_displays``；下一步仍由 reviewer 从
     ``candidate_catalog_paths`` 中选择 authoritative catalog，
     人工编写 reviewed patch，再依次 apply、lint 和执行带 ``--fail-on-diff`` 的验证；
     ``catalog_patch_plan_id`` / ``catalog_patch_plan`` 会由 rollup 与 handoff 原样透传。
   * 多文档 rollup 中保留 per-document source 与 action。
   * numbering catalog governance 已开始输出 per-document ``real_corpus_alignment``
     明细；``missing_baseline`` / ``missing_exemplar`` 会进入 release-blocking
     action item，并带上 ``source_schema``、``source_report_display``、
     ``source_json_display`` 和可复跑 ``open_command``。


P2：表格与版式交付能力
----------------------

目标：让正式文档中的表格和页面布局可被稳定交付。

1. table layout delivery governance：

   * 继续保留 ``ready_document_percent``、``unresolved_item_count``、
     ``table_position_review_count``、``fixed_layout_table_count``、
     ``autofit_layout_table_count``、``unspecified_layout_table_count`` 等
     release-facing 指标。
   * rollup / governance summary 已要求 ``preset_summary``、``status_summary``、
     ``blocker_id_summary`` 和 ``action_item_summary`` 输出真实分组 key，
     避免 release 面板只看到空分组计数。
   * 对 ``tblLook``、表格样式和固定布局差异输出更直接的修复建议。

2. floating table 与 PDF-sensitive 布局：

   * 继续区分 metadata-only 支持与真实 Word-compatible 布局支持。
   * 对 leftFromText、rightFromText、topFromText、tblOverlap 等字段保留 reviewer focus。
   * 不把 PDF 视觉 baseline 大量搬回主线；先做受控小样本验证。

3. section / page setup / page number fields：

   * 保持 Word visual review task 可打开、可复核、可同步 verdict。
   * 涉及页面方向、页边距、页码字段和 header/footer 的变更必须有轻量 gate。


P2：Word 视觉验证与 DOCX smoke
------------------------------

目标：在不强制每次跑重型 Word gate 的前提下，保留可复现的视觉质量证据。

1. 继续维护 ``check_docx_functional_smoke_readiness.ps1``：

   * 只读确认样本 DOCX 包完整性。
   * 覆盖段落、表格、图片、section、header/footer、content-control、字段和模板渲染证据。
   * 复用 Word visual smoke PNG 非空证据。

2. Word release gate 前置检查：

   * 继续用 ``check_word_visual_release_gate_preflight.ps1`` 保护静态脚本、
     helper、CMake 注册和文档入口。
   * 只有在资源稳定、工作区干净、源码已推送时再跑完整 Word visual gate。

3. review task 维护：

   * stale task audit 保持可运行。
   * latest task pointer 与 generated release materials 保持一致。
   * curated visual regression bundle 必须能从发布材料直接打开。


P3：PDF 保守维护
----------------

目标：保持 PDF import/export 当前能力可验证，不把 PDF 扩成当前主线。

1. PDF CJK 与 copy/search：

   * 保留 CJK manifest、copy/search 和 missing text 计数。
   * 不引入大批旧分支 PDF 样例或 baseline。

2. PDF visual gate：

   * 优先维护 preflight、bounded CTest 和小样本 visual evidence。
   * 完整 PDF visual gate 继续后置，只在 release readiness 需要时运行。

3. PDF build options：

   * 继续明确 ``FEATHERDOC_BUILD_PDF`` 与 ``FEATHERDOC_BUILD_PDF_IMPORT`` 状态。
   * 缺依赖时给出可操作修复命令，而不是让 reviewer 猜 CMake 选项。


P3：文档、测试与索引治理
------------------------

目标：让新增能力不会脱离文档和脚本索引。

1. 文档入口：

   * ``docs/current_direction_zh.rst`` 负责产品主线。
   * ``docs/next_tasks_zh.rst`` 负责可执行 backlog。
   * ``docs/long_task_board_zh.rst`` 负责长任务逐轮推进台账。
   * ``docs/documentation_maintenance_zh.rst`` 负责维护边界。
   * ``docs/script_task_index_zh.rst`` 负责脚本入口。

2. 契约测试：

   * 新增脚本时同步更新 script task index 和对应契约测试。
   * 新增发布材料字段时同步更新 release note bundle 测试。
   * 新增路线任务时同步更新当前任务文档或维护文档契约。

3. 变更节奏：

   * 小步提交，小步推送。
   * CI 失败先修失败，不继续堆叠大改动。
   * 每次阶段收口后更新本页任务状态。


暂不优先事项
------------

以下事项不是当前长任务优先方向：

1. 整分支合并旧 ``codex/*`` 参考分支。
2. 大规模引入 PDF visual baseline 或历史样例。
3. 为了覆盖 WordprocessingML 表面而新增低频 API。
4. 未接入 governance / smoke / checklist 的孤立 CLI。
5. 未经证据支撑的性能优化。


维护模式下的下一步
------------------

最小下一步按下面顺序执行：

1. 开始下一轮前复查 ``git status --short --branch`` 和构建进程；只清理仓库
   ``.codex-temp`` 下已经停止使用的临时构建产物，不删除正式 build/cache，也不结束
   非当前任务启动的外部进程。
2. 新 bug 先补最小复现和精确回归，再按受影响 target 做单并发验证。
3. 常规维护不运行 WSL、完整 CTest、PDF visual gate 或 sanitizer/fuzz；只有明确的
   发布、跨平台集成或 CI 复现需求才升级验证范围。
4. 保持文档、脚本索引和契约测试同步；中文内容和源码继续使用 UTF-8，并由 MSVC
   ``/utf-8`` 配置验证编译。
5. 审查完整 diff 后再决定提交和推送；不为追求“继续推进”而引入新的大功能。

历史 backlog 标识 ``P1-SCHEMA-01`` 继续保留为 ``GUARDED`` 维护项；只有真实业务需求、
明确范围和验证证据齐备时才重新立项，不因本轮 Word 收口而自动恢复功能开发。
