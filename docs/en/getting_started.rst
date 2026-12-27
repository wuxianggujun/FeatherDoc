Getting Started
===============

Create ``hello.docx`` from a standalone CMake project and reopen it to check
the text. You need a C++20 compiler and CMake 3.21 or newer.
On Windows, install the Visual Studio Desktop development with C++ workload.
The first example runs without Microsoft Word, Qt or an input document.

The source archive includes ``samples/quickstart`` starting with ``v1.14.0``.
When upgrading from 1.13.x, rebuild applications against the 1.14 library.

Windows x64 users can skip the library build with the :doc:`prebuilt Core package <releases>`.
The quotation example below was added after the v1.14.0 source archive.

Fill a quotation template
-------------------------

.. figure:: ../assets/showcase/quotation.png
   :alt: A bilingual quotation after filling eleven Word bookmarks
   :class: quote-preview

   Word renders the saved DOCX. The sample itself runs without Office.

The commands below also build ``quotation``. The ``fill_quotation`` test reads
the template copied by CMake and writes ``build/quickstart/quotation.docx``.
Change the values in ``quotation.cpp`` and rebuild to try your own client data.
Keep the bookmark names in the template. The amounts are example inputs, including the total.

.. literalinclude:: ../../samples/quickstart/quotation.cpp
   :language: cpp
   :start-at: const auto result
   :end-before: if (auto error = doc.save_as
   :dedent: 4

See :doc:`api/template_part` for missing bookmark handling and :doc:`api/table`
for changing the table structure.

Install And Build
-----------------

Run these commands from the repository root in PowerShell or Bash. They build
the static library and install the headers, library and CMake package locally.

.. code-block:: sh

   cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF -DBUILD_CLI=OFF
   cmake --build build --config Release --target FeatherDoc --parallel 1
   cmake --install build --config Release --prefix build/install

Visual Studio selects the configuration with ``--config Release``, so you can
omit ``-DCMAKE_BUILD_TYPE=Release`` with that generator. Single-configuration
generators such as Ninja or Makefiles use ``CMAKE_BUILD_TYPE`` at configure time.
Top-level builds enable ``BUILD_CLI`` by default. To install the command-line
tool too, configure with ``-DBUILD_CLI=ON`` and build the ``featherdoc_cli``
target before installation.

Use the installed package in an application
--------------------------------------------

The project in ``samples/quickstart`` finds the installed package using
``find_package``. The ``FeatherDoc::Core`` target supplies the include paths and
C++20 requirement. ``Word`` is an equivalent component name for ``Core``.

.. literalinclude:: ../../samples/quickstart/CMakeLists.txt
   :language: cmake
   :end-before: option(FEATHERDOC_QUICKSTART_QT

Continue from the repository root. Every run writes ``build/quickstart/hello.docx``.
Close the file before running the test again.

.. code-block:: sh

   cmake -S samples/quickstart -B build/quickstart -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$PWD/build/install"
   cmake --build build/quickstart --config Release
   ctest --test-dir build/quickstart -C Release --output-on-failure

A passing ``create_and_reopen`` confirms that the project linked, the DOCX
reopened and its first paragraph retained the line break and tab. If CMake
cannot locate ``FeatherDocConfig.cmake``, check ``build/install/lib/cmake/FeatherDoc``,
use the same toolchain and architecture, and point ``CMAKE_PREFIX_PATH`` at the
actual installation prefix.

Minimal C++ Usage
-----------------

Construct a ``featherdoc::Document`` with the output path. Call ``create_empty()``
to prepare an editable first paragraph. ``create_empty()``,
``save()``, ``open()`` and ``save_as()`` return a ``std::error_code`` whose
nonzero value indicates failure. ``set_text()`` returns ``true`` on success.
The listing below comes from the source file compiled by the example.

.. literalinclude:: ../../samples/quickstart/main.cpp
   :language: cpp

Inspect the result from the command line
----------------------------------------

This optional check uses the same ``hello.docx``. If you started with the
library-only commands above, enable the CLI in the existing build directory.

.. code-block:: sh

   cmake -S . -B build -DBUILD_CLI=ON
   cmake --build build --config Release --target featherdoc_cli --parallel 1
   cmake --install build --config Release --prefix build/install
   ./build/install/bin/featherdoc_cli inspect-paragraphs build/quickstart/hello.docx --paragraph 0 --json

The command reads the first paragraph without modifying the file. The JSON
property ``paragraph.text`` should be ``"Hello, FeatherDoc!\nStatus\tReady"``.
If it differs, include this value, the FeatherDoc version and your build
commands in a `bug report <https://github.com/wuxianggujun/FeatherDoc/issues/new?template=bug_report.md>`_.
Remove private data before sharing any documents.

Generate a report with Qt 6
---------------------------

The optional example in ``samples/quickstart/qt_report.cpp`` uses Qt Core.
Choose a Qt kit matching your FeatherDoc compiler and architecture. The
PowerShell commands below expect ``QTDIR`` to point to the kit containing
``bin`` and ``lib/cmake/Qt6``. If necessary, set it for this session with
``$env:QTDIR = 'C:/Qt/6.10.0/msvc2022_64'`` using your local path.

.. code-block:: powershell

   $qt = $env:QTDIR
   $env:PATH = "$qt/bin;$env:PATH"
   cmake -S samples/quickstart -B build/qt-report -DFEATHERDOC_QUICKSTART_QT=ON "-DCMAKE_PREFIX_PATH=$PWD/build/install;$qt"
   cmake --build build/qt-report --config Release
   ctest --test-dir build/qt-report -C Release --output-on-failure

``qt_report_roundtrip`` writes ``build/qt-report/采购报表.docx`` and checks
that the two spaces in the customer's name survive. Use ``QString::toStdString()``
for UTF-8 text and ``QFile::filesystemFileName()`` for the native filesystem path.
Row and cell indexes start at zero.

.. literalinclude:: ../../samples/quickstart/qt_report.cpp
   :language: cpp

Optional PDF components
-----------------------

``FEATHERDOC_BUILD_PDF`` and ``FEATHERDOC_BUILD_PDF_IMPORT`` default to off.
The commands above install only the Word library. Requesting ``Core`` or
``Word`` loads no PDF packages, even when the add-on is installed. The separate
``pdf/`` project builds against the installed core. Installing the add-on requires
``--component FeatherDocPdf`` even after an explicit PDF build. For either
direction, follow :doc:`api/pdf_workflow`.

Where To Go Next
----------------

* Use :doc:`api/document` for open/save, sections, headers, footers,
  inspection, and document-wide editing.
* Use :doc:`word_document_workflow` when you want a task-oriented path for
  generating, filling, reviewing, or batch-editing Word documents.
* Use :doc:`api/paragraph_run` for paragraphs and runs.
* Use :doc:`api/table` for tables, rows, and cells.
* Use :doc:`api/template_part` for bookmarks, content controls, template slots,
  and schema validation.
* Use :doc:`api/pdf_workflow` for experimental PDF import and export workflows.
