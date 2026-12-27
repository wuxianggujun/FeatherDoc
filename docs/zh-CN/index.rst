FeatherDoc 中文文档
===================

Release v\ |version|

FeatherDoc 是一个 C++20 ``.docx`` 文档库，用于创建、读取、编辑、检查和
重写 Microsoft Word 文档。

第一次使用时，先运行 :doc:`快速开始 <getting_started>` 中的独立 CMake 项目。
它会写出并重开 DOCX，也提供可选的 Qt 6 中文报表示例。

.. image:: ../assets/showcase/quotation.png
   :class: quote-preview
   :alt: 用 Word 书签模板生成的双语报价单
   :target: getting_started.html

点击图片查看报价单示例，或 :doc:`安装 Windows x64 预编译包 <releases>`。
生成 DOCX 无需安装 Word，复现图中的渲染效果才需要 Word。

语言
----

* :doc:`../en/index`

快速入口
--------

* :doc:`getting_started`
* :doc:`word_document_workflow`
* :doc:`api/index`
* :doc:`api/pdf_workflow` （可选扩展，需单独安装）
* `提交问题或功能建议 <https://github.com/wuxianggujun/FeatherDoc/issues/new/choose>`_

.. toctree::
   :maxdepth: 2
   :caption: API 参考

   api/index

.. toctree::
   :maxdepth: 2
   :caption: 用户指南

   getting_started
   word_document_workflow
   releases
