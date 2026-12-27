param(
    [string]$RepoRoot,
    [string]$WorkingDir
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

if (-not $RepoRoot) {
    $RepoRoot = [System.IO.Path]::GetFullPath((Join-Path $PSScriptRoot ".."))
}
if (-not $WorkingDir) {
    $WorkingDir = Join-Path $RepoRoot "build\record_word_visual_review_result_test"
}

function Assert-Equal {
    param($Actual, $Expected, [string]$Message)
    if ($Actual -ne $Expected) {
        throw "$Message Expected='$Expected' Actual='$Actual'."
    }
}

function Assert-True {
    param([bool]$Condition, [string]$Message)
    if (-not $Condition) {
        throw $Message
    }
}

function Write-TestPng {
    param([string]$Path)

    Add-Type -AssemblyName System.Drawing
    New-Item -ItemType Directory -Path ([System.IO.Path]::GetDirectoryName($Path)) -Force | Out-Null
    $bitmap = [System.Drawing.Bitmap]::new(16, 16)
    try {
        $graphics = [System.Drawing.Graphics]::FromImage($bitmap)
        try {
            $graphics.Clear([System.Drawing.Color]::White)
            $graphics.FillRectangle([System.Drawing.Brushes]::Black, 2, 2, 8, 8)
        } finally {
            $graphics.Dispose()
        }
        $bitmap.Save($Path, [System.Drawing.Imaging.ImageFormat]::Png)
    } finally {
        $bitmap.Dispose()
    }
}

function Write-SparseTestPng {
    param([string]$Path)

    Add-Type -AssemblyName System.Drawing
    New-Item -ItemType Directory -Path ([System.IO.Path]::GetDirectoryName($Path)) -Force | Out-Null
    $bitmap = [System.Drawing.Bitmap]::new(1024, 1024)
    try {
        $graphics = [System.Drawing.Graphics]::FromImage($bitmap)
        try {
            $graphics.Clear([System.Drawing.Color]::White)
            $graphics.FillRectangle([System.Drawing.Brushes]::Black, 7, 7, 2, 2)
        } finally {
            $graphics.Dispose()
        }
        $bitmap.Save($Path, [System.Drawing.Imaging.ImageFormat]::Png)
    } finally {
        $bitmap.Dispose()
    }
}

function Write-BlankTestPng {
    param([string]$Path)

    Add-Type -AssemblyName System.Drawing
    New-Item -ItemType Directory -Path ([System.IO.Path]::GetDirectoryName($Path)) -Force | Out-Null
    $bitmap = [System.Drawing.Bitmap]::new(128, 128)
    try {
        $graphics = [System.Drawing.Graphics]::FromImage($bitmap)
        try {
            $graphics.Clear([System.Drawing.Color]::White)
        } finally {
            $graphics.Dispose()
        }
        $bitmap.Save($Path, [System.Drawing.Imaging.ImageFormat]::Png)
    } finally {
        $bitmap.Dispose()
    }
}

$resolvedRepoRoot = (Resolve-Path $RepoRoot).Path
$resolvedWorkingDir = [System.IO.Path]::GetFullPath($WorkingDir)
New-Item -ItemType Directory -Path $resolvedWorkingDir -Force | Out-Null

$evidenceDir = Join-Path $resolvedWorkingDir "evidence"
$pageDir = Join-Path $evidenceDir "pages"
$reportDir = Join-Path $resolvedWorkingDir "report"
$contactSheet = Join-Path $evidenceDir "contact_sheet.png"
$pageImage = Join-Path $pageDir "page-01.png"
$sparsePageImage = Join-Path $pageDir "page-02.png"
$reviewResult = Join-Path $reportDir "review_result.json"
New-Item -ItemType Directory -Path $reportDir -Force | Out-Null
Write-TestPng -Path $contactSheet
Write-TestPng -Path $pageImage
Write-SparseTestPng -Path $sparsePageImage

([ordered]@{
        document_path = Join-Path $resolvedWorkingDir "input.docx"
        pdf_path = Join-Path $resolvedWorkingDir "input.pdf"
        evidence_dir = $evidenceDir
        report_dir = $reportDir
        repair_dir = Join-Path $resolvedWorkingDir "repair"
        generated_at = "2026-05-27T00:00:00"
        status = "pending_review"
        verdict = "pending_manual_review"
        page_count = 2
        evidence = [ordered]@{
            summary_json = Join-Path $reportDir "summary.json"
            checklist = Join-Path $reportDir "review_checklist.md"
            contact_sheet = $contactSheet
            page_images = @($pageImage, $sparsePageImage)
        }
        findings = @()
        notes = @("fixture")
    } | ConvertTo-Json -Depth 12) | Set-Content -LiteralPath $reviewResult -Encoding UTF8

$scriptPath = Join-Path $resolvedRepoRoot "scripts\record_word_visual_review_result.ps1"
$shell = if ($PSVersionTable.PSEdition -eq 'Core') { 'pwsh' } else { 'powershell' }
$output = @(& $shell -NoProfile -ExecutionPolicy Bypass -File $scriptPath `
        -ReviewResultJson $reviewResult `
        -Verdict pass `
        -Reviewer "test-reviewer" `
        -ReviewNote "Reviewed fixture evidence." `
        -RequireNonEmptyEvidence 2>&1)
if ($LASTEXITCODE -ne 0) {
    throw "record_word_visual_review_result.ps1 failed: $($output -join [System.Environment]::NewLine)"
}

$summary = ($output -join [System.Environment]::NewLine) | ConvertFrom-Json
Assert-Equal -Actual ([string]$summary.schema) -Expected "featherdoc.word_visual_review_result_record.v1" `
    -Message "Recorder should expose a stable schema."
Assert-Equal -Actual ([int]$summary.updated_review_count) -Expected 1 `
    -Message "Recorder should update one review result."

$review = Get-Content -Raw -Encoding UTF8 -LiteralPath $reviewResult | ConvertFrom-Json
Assert-Equal -Actual ([string]$review.status) -Expected "reviewed" `
    -Message "Review status should become reviewed."
Assert-Equal -Actual ([string]$review.verdict) -Expected "pass" `
    -Message "Review verdict should be recorded."
Assert-Equal -Actual ([string]$review.review_method) -Expected "test-reviewer" `
    -Message "Review method should preserve the reviewer label."
Assert-True -Condition ([bool]$review.visual_evidence_check.contact_sheet.non_empty_visual) `
    -Message "Recorder should sample a non-empty contact sheet."
Assert-True -Condition ([bool]$review.visual_evidence_check.page_images[0].non_empty_visual) `
    -Message "Recorder should sample a non-empty page image."
Assert-True -Condition ([bool]$review.visual_evidence_check.page_images[1].non_empty_visual) `
    -Message "Recorder should detect sparse content between sampling-grid coordinates."

$finalReview = Get-Content -Raw -Encoding UTF8 -LiteralPath (Join-Path $reportDir "final_review.md")
Assert-True -Condition ($finalReview -match "Current status: reviewed") `
    -Message "Final review should be refreshed with reviewed status."
Assert-True -Condition ($finalReview -match "Verdict: pass") `
    -Message "Final review should be refreshed with pass verdict."

$blankPageImage = Join-Path $pageDir "blank-page.png"
Write-BlankTestPng -Path $blankPageImage
$review.evidence.page_images = @($blankPageImage)
$review.page_count = 1
($review | ConvertTo-Json -Depth 32) | Set-Content -LiteralPath $reviewResult -Encoding UTF8

$previousErrorActionPreference = $ErrorActionPreference
$blankEvidenceOutput = @()
$blankEvidenceExitCode = 0
try {
    $ErrorActionPreference = "Continue"
    $blankEvidenceOutput = @(& $shell -NoProfile -ExecutionPolicy Bypass -File $scriptPath `
            -ReviewResultJson $reviewResult `
            -Verdict pass `
            -Reviewer "test-reviewer" `
            -RequireNonEmptyEvidence 2>&1)
    $blankEvidenceExitCode = $LASTEXITCODE
} finally {
    $ErrorActionPreference = $previousErrorActionPreference
}
Assert-True -Condition ($blankEvidenceExitCode -ne 0) `
    -Message "Recorder should reject a visually blank page image."
Assert-True -Condition (($blankEvidenceOutput -join [System.Environment]::NewLine) -match `
        "At least one page image has no sampled non-white pixels") `
    -Message "Recorder should explain that blank page evidence was rejected."

$preparedTaskDir = Join-Path $resolvedWorkingDir "prepared-task"
$preparedEvidenceDir = Join-Path $preparedTaskDir "evidence\aggregate-evidence"
$preparedSelectedPagesDir = Join-Path $preparedEvidenceDir "selected-pages"
$preparedReportDir = Join-Path $preparedTaskDir "report"
$preparedContactSheet = Join-Path $preparedEvidenceDir "before_after_contact_sheet.png"
$preparedPageImage = Join-Path $preparedSelectedPagesDir "selected-page-01.png"
$preparedReviewResult = Join-Path $preparedReportDir "review_result.json"
New-Item -ItemType Directory -Path $preparedReportDir -Force | Out-Null
Write-TestPng -Path $preparedContactSheet
Write-TestPng -Path $preparedPageImage

([ordered]@{
        task_id = "prepared-task"
        mode = "review-only"
        generated_at = "2026-08-27T00:00:00"
        source_kind = "visual-regression-bundle"
        source_path = $preparedTaskDir
        document_path = ""
        evidence_dir = Join-Path $preparedTaskDir "evidence"
        report_dir = $preparedReportDir
        repair_dir = Join-Path $preparedTaskDir "repair"
        status = "pending_review"
        verdict = "undecided"
        findings = @()
        notes = @("prepared task fixture without embedded evidence")
    } | ConvertTo-Json -Depth 12) | Set-Content -LiteralPath $preparedReviewResult -Encoding UTF8

([ordered]@{
        task_id = "prepared-task"
        visual_regression_bundle = [ordered]@{
            copied_aggregate_contact_sheet = $preparedContactSheet
            copied_aggregate_evidence_dir = $preparedEvidenceDir
        }
    } | ConvertTo-Json -Depth 12) | Set-Content `
    -LiteralPath (Join-Path $preparedTaskDir "task_manifest.json") -Encoding UTF8

$preparedOutput = @(& $shell -NoProfile -ExecutionPolicy Bypass -File $scriptPath `
        -ReviewResultJson $preparedReviewResult `
        -Verdict pass `
        -Reviewer "test-reviewer" `
        -RequireNonEmptyEvidence 2>&1)
if ($LASTEXITCODE -ne 0) {
    throw "Prepared-task recorder fallback failed: $($preparedOutput -join [System.Environment]::NewLine)"
}

$preparedReview = Get-Content -Raw -Encoding UTF8 -LiteralPath $preparedReviewResult | ConvertFrom-Json
Assert-Equal -Actual ([string]$preparedReview.evidence.contact_sheet) `
    -Expected $preparedContactSheet `
    -Message "Recorder should recover the contact sheet from task_manifest.json."
Assert-Equal -Actual ([int]@($preparedReview.evidence.page_images).Count) `
    -Expected 1 `
    -Message "Recorder should recover prepared task page images without duplicating the contact sheet."
Assert-True -Condition ([bool]$preparedReview.visual_evidence_check.page_images[0].non_empty_visual) `
    -Message "Recorder should validate page images recovered from the prepared task manifest."

Write-Host "Word visual review result recorder regression passed."
