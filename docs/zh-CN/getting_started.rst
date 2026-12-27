快速开始
========

用一个独立 CMake 项目创建 ``hello.docx``，再用 FeatherDoc 重新打开并核对文本。
请准备 C++20 编译器和 CMake 3.21 或更高版本。Windows 可用 Visual Studio
的“使用 C++ 的桌面开发”工作负载。示例无需 Word、Qt 或现成的 DOCX 模板。

从 ``v1.14.0`` 开始，源码包包含 ``samples/quickstart`` 示例。
从 1.13.x 升级时，请使用 1.14 的头文件和库重新编译应用。

Windows x64 用户可使用 :doc:`预编译 Core 安装包 <releases>` 跳过库的构建。
以下报价单示例在 v1.14.0 源码包发布后加入。

填写一份报价单
--------------

.. figure:: ../assets/showcase/quotation.png
   :alt: 填入 11 个 Word 书签后的中英双语报价单
   :class: quote-preview

   保存后用 Word 渲染的 DOCX。运行示例本身无需安装 Office。

下方命令还会编译 ``quotation``。``fill_quotation`` 测试读取 CMake 复制的模板，
生成 ``build/quickstart/quotation.docx``。修改 ``quotation.cpp`` 中的客户信息后重新构建，
即可预览自己的数据。编辑模板时保留书签名。示例的每项金额和合计均由调用方提供。

.. literalinclude:: ../../samples/quickstart/quotation.cpp
   :language: cpp
   :start-at: const auto result
   :end-before: if (auto error = doc.save_as
   :dedent: 4

书签缺失的处理方式见 :doc:`api/template_part`，增删行与合并单元格见 :doc:`api/table`。

安装与构建
----------

在仓库根目录使用 PowerShell 或 Bash 运行。以下命令构建静态库，把头文件、库和
CMake 包安装到仓库内的 ``build/install``，保留系统安装目录的原有内容。

.. code-block:: sh

   cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF -DBUILD_CLI=OFF
   cmake --build build --config Release --target FeatherDoc --parallel 1
   cmake --install build --config Release --prefix build/install

Visual Studio 通过 ``--config Release`` 选择配置，可以省略 ``-DCMAKE_BUILD_TYPE=Release``。
Ninja 和 Makefiles 等单配置生成器在配置时读取 ``CMAKE_BUILD_TYPE``。
顶层项目的 ``BUILD_CLI`` 默认开启。若要同时安装命令行工具，请配置
``-DBUILD_CLI=ON``，并在安装前构建 ``featherdoc_cli`` 目标。

在独立项目里使用安装包
----------------------

``samples/quickstart/CMakeLists.txt`` 用 ``find_package`` 查找已安装的库。
``FeatherDoc::Core`` 会传递 C++20 编译要求和头文件路径。``Word`` 与 ``Core`` 等价。

.. literalinclude:: ../../samples/quickstart/CMakeLists.txt
   :language: cmake
   :end-before: option(FEATHERDOC_QUICKSTART_QT

继续在仓库根目录运行。每次测试都会写入 ``build/quickstart/hello.docx``，
重新运行前请关闭占用该文件的程序。

.. code-block:: sh

   cmake -S samples/quickstart -B build/quickstart -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$PWD/build/install"
   cmake --build build/quickstart --config Release
   ctest --test-dir build/quickstart -C Release --output-on-failure

看到 ``create_and_reopen`` 通过，说明安装包可链接，生成的 DOCX 能重新打开，
且第一段的换行和制表符与写入时一致。若找不到 ``FeatherDocConfig.cmake``，
请检查 ``build/install/lib/cmake/FeatherDoc``，确认使用了相同的编译器与架构，
并将 ``CMAKE_PREFIX_PATH`` 指向实际安装前缀。

最小 C++ 用法
-------------

用输出路径构造 ``featherdoc::Document``，再调用 ``create_empty()`` 即可编辑第一段。
``create_empty()``、``save()``、
``open()`` 和 ``save_as()`` 的返回值是 ``std::error_code``，非零表示失败。
``set_text()`` 返回 ``bool``，成功时为 ``true``。示例直接取自实际编译的源码。

.. literalinclude:: ../../samples/quickstart/main.cpp
   :language: cpp

用命令行核对结果
----------------

这一步可选，直接读取上面生成的 ``hello.docx``。如果之前只安装了库，
在同一个构建目录开启 CLI 即可。

.. code-block:: sh

   cmake -S . -B build -DBUILD_CLI=ON
   cmake --build build --config Release --target featherdoc_cli --parallel 1
   cmake --install build --config Release --prefix build/install
   ./build/install/bin/featherdoc_cli inspect-paragraphs build/quickstart/hello.docx --paragraph 0 --json

该命令只读第一段。输出的 JSON 中，``paragraph.text`` 应为
``"Hello, FeatherDoc!\nStatus\tReady"``。若有差异，请在
`提交问题 <https://github.com/wuxianggujun/FeatherDoc/issues/new?template=bug_report.md>`_
时附上实际文本、FeatherDoc 版本和构建命令。分享文件前请先脱敏。

在 Qt 6 中生成中文报表
-----------------------

可选示例 ``samples/quickstart/qt_report.cpp`` 只需 Qt Core。选择与 FeatherDoc
编译器和架构匹配的 Qt 套件。以下 PowerShell 示例使用环境变量 ``QTDIR``，
它应指向含有 ``bin`` 和 ``lib/cmake/Qt6`` 的套件根目录。若尚未设置，
请按本机安装路径执行类似 ``$env:QTDIR = 'C:/Qt/6.10.0/msvc2022_64'`` 的命令。

.. code-block:: powershell

   $qt = $env:QTDIR
   $env:PATH = "$qt/bin;$env:PATH"
   cmake -S samples/quickstart -B build/qt-report -DFEATHERDOC_QUICKSTART_QT=ON "-DCMAKE_PREFIX_PATH=$PWD/build/install;$qt"
   cmake --build build/qt-report --config Release
   ctest --test-dir build/qt-report -C Release --output-on-failure

``qt_report_roundtrip`` 生成 ``build/qt-report/采购报表.docx`` 并核对客户名称中的连续空格。
使用 ``QString::toStdString()`` 传入 UTF-8 正文，使用 ``QFile::filesystemFileName()``
把文件路径直接交给 ``std::filesystem``。表格的行号与单元格索引从 0 开始。

.. literalinclude:: ../../samples/quickstart/qt_report.cpp
   :language: cpp

可选 PDF 组件
-------------

``FEATHERDOC_BUILD_PDF`` 和 ``FEATHERDOC_BUILD_PDF_IMPORT`` 默认关闭。
上面的命令只安装 Word 库。使用 ``Core`` 或 ``Word`` 无需 PDF 依赖，
也不会加载已安装的 PDF 扩展。单独的 ``pdf/`` 子工程使用已安装的核心库。
即使显式编译了扩展，也只有指定 ``--component FeatherDocPdf`` 才会安装它。
需要转换时，请按 :doc:`api/pdf_workflow` 选择导入或导出。

下一步阅读
----------

* :doc:`api/document`：了解 ``Document`` 如何打开、保存、检查和修改文档。
* :doc:`word_document_workflow`：按任务阅读 Word 文档生成、填充、审阅和批量编辑流程。
* :doc:`api/paragraph_run`：查看段落与 run API。
* :doc:`api/table`：查看表格、行和单元格 API。
* :doc:`api/template_part`：查看书签、内容控件、模板槽位和 schema 校验 API。
* :doc:`api/pdf_workflow`：查看实验性 PDF 导入导出工作流。
