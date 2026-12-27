Download, install and publish
=============================

Choose an asset from `v1.14.0 <https://github.com/wuxianggujun/FeatherDoc/releases/tag/v1.14.0>`_.
The SDK targets Windows x64 Release builds.

* ``msvc-install.zip`` contains the static Core library, headers, CLI and CMake
  configuration. Point ``CMAKE_PREFIX_PATH`` at the extracted folder with ``bin``, ``include`` and ``lib``.
* ``visual-validation-gallery.zip`` contains selected Word renderings for comparison.
* ``release-evidence.zip`` contains public reports and selected screenshots. The v1.14.0
  build and tests ran separately and remain marked ``skipped`` in that report.
  Word review covered 48 groups, 157 scenarios and 503 pages.

Rebuild 1.13.x applications for ABI 1.14. For Linux, macOS or :doc:`experimental PDF <api/pdf_workflow>`,
:doc:`build from source <getting_started>`. macOS ARM64 and Linux PDFium were outside the v1.14.0 test matrix.

Run this PowerShell check from the current repository with an empty destination folder.

.. code-block:: powershell

   gh release download v1.14.0 --pattern '*-msvc-install.zip' --dir build/sdk
   Expand-Archive build/sdk/FeatherDoc-v1.14.0-msvc-install.zip build/sdk/unpacked
   cmake -S samples/quickstart -B build/sdk/test -A x64 -DCMAKE_PREFIX_PATH="$PWD/build/sdk/unpacked/core-install"
   cmake --build build/sdk/test --config Release
   ctest --test-dir build/sdk/test -C Release --output-on-failure

Maintainer workflow
-------------------

Use this workflow for versions after the hosted release change. The existing v1.14.0 tag is final.
Align the version and changelog, wait for cross-platform checks and merge into ``master``.
Start from a clean Windows checkout with Word, MSVC, PowerShell 7, Python 3.10+ and authenticated GitHub CLI.

1. Run preflight on the merged commit. Follow the `Word review guide <https://github.com/wuxianggujun/FeatherDoc/blob/master/VISUAL_VALIDATION_QUICKSTART.md>`_
   to inspect the actual screenshots and record each verdict before running the sync command.
2. Review the public notes and sample data. The last command stages sanitized evidence and notes in a new draft,
   verifies it and pushes the tag derived from ``CMakeLists.txt``. Omit ``--push-tag`` to stage only.

.. code-block:: powershell

   git switch master
   git pull --ff-only origin master
   pwsh -NoProfile -File scripts/run_release_candidate_checks.ps1

   # Review screenshots and record the results before continuing.
   pwsh -NoProfile -File scripts/sync_visual_review_verdict.ps1 `
     -GateSummaryJson output/word-visual-release-gate/report/gate_summary.json `
     -ReleaseCandidateSummaryJson output/release-candidate-checks/report/summary.json `
     -RefreshReleaseBundle
   python scripts/hosted_release.py prepare --notes output/release-candidate-checks/report/release_body.zh-CN.md --push-tag

``Release Publish`` checks the tag, version and commit on ``master``. GitHub-hosted Windows
builds Core, runs CTest and an installed consumer, and packages the SDK and gallery.
The publish job checks the draft, independent Word approval and SHA-256 of all three ZIPs.
Missing, skipped or mismatched evidence stops publication.

Use ``gh workflow run release-refresh.yml --ref dev`` for a read-only build preview.
If publication stops, inspect the draft and logs, then rerun the failed job in Actions.
Published releases stay unchanged. Investigate mismatched assets in the draft before retrying.
Never move the tag.
