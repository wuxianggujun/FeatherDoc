param(
    [string]$RepoRoot
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

function Assert-ContainsText {
    param(
        [string]$Text,
        [string]$ExpectedText,
        [string]$Message
    )

    if ($Text -notmatch [regex]::Escape($ExpectedText)) {
        throw $Message
    }
}

function Get-ManifestSampleBlock {
    param(
        [string]$ManifestText,
        [string]$SampleId
    )

    $samples = @(($ManifestText | ConvertFrom-Json).samples | Where-Object { $_.id -ceq $SampleId })
    if ($samples.Count -ne 1) {
        throw "PDF regression manifest must define exactly one '$SampleId' sample."
    }
    return $samples[0]
}

if ([string]::IsNullOrWhiteSpace($RepoRoot)) {
    throw "RepoRoot is required."
}

$resolvedRepoRoot = (Resolve-Path $RepoRoot).Path
$samplePath = Join-Path $resolvedRepoRoot "samples\pdf_regression_sample.cpp"
$manifestPath = Join-Path $resolvedRepoRoot "test\pdf_regression_manifest.json"
$manifestTestPath = Join-Path $resolvedRepoRoot "test\pdf_regression_manifest_test.cpp"
$cmakePath = Join-Path $resolvedRepoRoot "test\CMakeLists.txt"
$cmakeModuleDir = Join-Path $resolvedRepoRoot "test\cmake"
$cmakeTextParts = @(Get-Content -Raw -Encoding UTF8 -LiteralPath $cmakePath)
if (Test-Path -LiteralPath $cmakeModuleDir) {
    $cmakeTextParts += Get-ChildItem -LiteralPath $cmakeModuleDir -Filter "*.cmake" |
        Sort-Object Name |
        ForEach-Object { Get-Content -Raw -Encoding UTF8 -LiteralPath $_.FullName }
}
$sampleTextParts = @(
    Get-Content -Raw -Encoding UTF8 -LiteralPath $samplePath
)
$sampleTextParts += Get-ChildItem -LiteralPath (Split-Path -Parent $samplePath) -Filter "pdf_regression_sample_*.inc" |
    Sort-Object Name |
    ForEach-Object { Get-Content -Raw -Encoding UTF8 -LiteralPath $_.FullName }
$sampleText = $sampleTextParts -join "`n"
$manifestText = Get-Content -Raw -Encoding UTF8 -LiteralPath $manifestPath
$manifestTestText = Get-Content -Raw -LiteralPath $manifestTestPath
$cmakeText = $cmakeTextParts -join "`n"

$sampleId = "document-cjk-table-wrap-page-flow-text"
$sampleKind = "document_cjk_table_wrap_page_flow_text"
$builder = "build_document_cjk_table_wrap_page_flow_text_sample"
$outputFile = "featherdoc-pdf-regression-document-cjk-table-wrap-page-flow-text.pdf"
$manifestSampleBlock = Get-ManifestSampleBlock `
    -ManifestText $manifestText `
    -SampleId $sampleId

Assert-ContainsText -Text $sampleText -ExpectedText $builder `
    -Message "PDF regression sample generator should keep builder '$builder'."
Assert-ContainsText -Text $sampleText -ExpectedText "config.scenario ==" `
    -Message "PDF regression sample runner should compare config.scenario."
Assert-ContainsText -Text $sampleText -ExpectedText ('"{0}"' -f $sampleKind) `
    -Message "PDF regression sample runner should dispatch scenario '$sampleKind'."
Assert-ContainsText -Text $sampleText -ExpectedText "Document CJK table wrap page flow sample" `
    -Message "PDF CJK table wrap page-flow sample should keep the title."
Assert-ContainsText -Text $sampleText -ExpectedText "Document CJK Font Embed Lite" `
    -Message "PDF CJK table wrap page-flow sample should reuse the CJK font embed family."
Assert-ContainsText -Text $sampleText -ExpectedText "ensure_section_header_paragraphs" `
    -Message "PDF CJK table wrap page-flow sample should keep header coverage."
Assert-ContainsText -Text $sampleText -ExpectedText "ensure_section_footer_paragraphs" `
    -Message "PDF CJK table wrap page-flow sample should keep footer coverage."
Assert-ContainsText -Text $sampleText -ExpectedText "render_headers_and_footers = true" `
    -Message "PDF CJK table wrap page-flow sample should render headers and footers."
Assert-ContainsText -Text $sampleText -ExpectedText "expand_header_footer_page_placeholders = true" `
    -Message "PDF CJK table wrap page-flow sample should expand page placeholders."
Assert-ContainsText -Text $sampleText -ExpectedText "append_table(5U, 3U)" `
    -Message "PDF CJK table wrap page-flow sample should keep its table shape."
Assert-ContainsText -Text $sampleText -ExpectedText "set_column_width_twips" `
    -Message "PDF CJK table wrap page-flow sample should keep explicit column widths."
Assert-ContainsText -Text $sampleText -ExpectedText "merge_right(2U)" `
    -Message "PDF CJK table wrap page-flow sample should keep merged board coverage."
Assert-ContainsText -Text $sampleText -ExpectedText "merge_down(1U)" `
    -Message "PDF CJK table wrap page-flow sample should keep vertical merge coverage."
Assert-ContainsText -Text $sampleText -ExpectedText "set_repeats_header" `
    -Message "PDF CJK table wrap page-flow sample should keep repeated header coverage."
Assert-ContainsText -Text $sampleText -ExpectedText "set_cant_split" `
    -Message "PDF CJK table wrap page-flow sample should keep cant-split tail coverage."

# Only the first-page header and footer render in this one-page fixture.
foreach ($header in @("Flow first header TF-101 page {{page}}", "Flow even header TF-202 page {{page}}", "Flow header TF-303 page {{page}}")) {
    Assert-ContainsText -Text $sampleText -ExpectedText $header `
        -Message "PDF CJK table wrap page-flow sample should keep header '$header'."
}
$stableKeys = @("TF-101", "FE-TF-921", "TF-A-05", "TF-B-03", "FE-TF-999", "ABC 123")
foreach ($stableKey in $stableKeys) {
    Assert-ContainsText -Text $sampleText -ExpectedText $stableKey `
        -Message "PDF CJK table wrap page-flow sample should keep stable key '$stableKey'."
}

if ($manifestSampleBlock.kind -cne $sampleKind -or $manifestSampleBlock.output_file -cne $outputFile) {
    throw "PDF regression manifest should keep kind '$sampleKind' and output file '$outputFile'."
}
if ($manifestSampleBlock.expected_pages -ne 1) {
    throw "PDF CJK table wrap page-flow should stay a one-page lightweight sample."
}
foreach ($flag in @('expect_cjk', 'expect_unicode', 'expect_styled_text')) {
    if ($true -ne $manifestSampleBlock.$flag -or $manifestSampleBlock.$flag -isnot [bool]) {
        throw "PDF CJK table wrap page-flow manifest should require '$flag'."
    }
}
$renderedKeys = $stableKeys + @("Flow first header TF-101 page 1", "TF-A-01", "Flow first footer 1 / 1")
foreach ($field in @('expected_text', 'text_layer_expected_text')) {
    $expected = $manifestSampleBlock.$field
    foreach ($key in $renderedKeys) {
        if ($expected -cnotcontains $key) {
            throw "PDF CJK table wrap page-flow '$field' should include '$key'."
        }
    }
    if ($expected -match 'TF-202|TF-303') {
        throw "PDF CJK table wrap page-flow '$field' must only expect the first-page header."
    }
}

Assert-ContainsText -Text $manifestTestText -ExpectedText $sampleId `
    -Message "PDF regression manifest parser test should assert sample '$sampleId'."
Assert-ContainsText -Text $manifestTestText -ExpectedText "REQUIRE_EQ(samples.size(), 90U)" `
    -Message "PDF regression manifest parser test should expect the updated sample count."
Assert-ContainsText -Text $cmakeText -ExpectedText ('sample_kind STREQUAL "{0}"' -f $sampleKind) `
    -Message "CMake PDF regression registration should mark '$sampleKind' as a CJK test."
Assert-ContainsText -Text $cmakeText -ExpectedText "pdf_cjk_table_wrap_page_flow_contract" `
    -Message "CMake should register the PDF CJK table wrap page-flow static contract."
Assert-ContainsText -Text $cmakeText -ExpectedText "pdf_cjk_table_wrap_page_flow_contract_test.ps1" `
    -Message "CMake should point at the PDF CJK table wrap page-flow static contract script."

Write-Host "PDF CJK table wrap page flow contract passed."
