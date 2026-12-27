param(
    [string]$BuildDir = "build-msvc-nmake",
    [string]$InstallDir = "build-msvc-install",
    [string]$ConsumerSourceDir = "test/install_find_package",
    [string]$ConsumerBuildDir = "build-msvc-install-consumer",
    [string]$PdfConsumerSourceDir = "test/install_find_package_pdf",
    [string]$ToolchainFile = "",
    [string]$Generator = "",
    [string]$Config = "Release",
    [string]$PdfInstallDir = "",
    [string]$PdfiumDir = ""
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

function Resolve-RepoPath {
    param(
        [Parameter(Mandatory = $true)]
        [string]$Path
    )

    if ([System.IO.Path]::IsPathRooted($Path)) {
        return $Path
    }

    return Join-Path $repoRoot $Path
}

function Invoke-Checked {
    param(
        [Parameter(Mandatory = $true)]
        [string[]]$Arguments
    )

    & $Arguments[0] $Arguments[1..($Arguments.Length - 1)]
    if ($LASTEXITCODE -ne 0) {
        throw "Command failed with exit code ${LASTEXITCODE}: $($Arguments -join ' ')"
    }
}

$repoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path

$resolvedBuildDir = (Resolve-RepoPath $BuildDir)
$resolvedInstallDir = (Resolve-RepoPath $InstallDir)
$resolvedConsumerSourceDir = (Resolve-RepoPath $ConsumerSourceDir)
$resolvedConsumerBuildDir = (Resolve-RepoPath $ConsumerBuildDir)
$resolvedPdfConsumerSourceDir = (Resolve-RepoPath $PdfConsumerSourceDir)
$resolvedToolchainFile = ""
if ($ToolchainFile) {
    $resolvedToolchainFile = Resolve-RepoPath $ToolchainFile
    if (-not (Test-Path -LiteralPath $resolvedToolchainFile -PathType Leaf)) {
        throw "CMake toolchain file does not exist: $resolvedToolchainFile"
    }
}

function Convert-ToNativeProcessArgument {
    param(
        [Parameter(Mandatory = $true)]
        [AllowEmptyString()]
        [string]$Value
    )

    if ($Value.Length -gt 0 -and $Value -notmatch '[\s"]') {
        return $Value
    }

    $builder = [System.Text.StringBuilder]::new()
    [void]$builder.Append('"')
    $backslashCount = 0
    foreach ($character in $Value.ToCharArray()) {
        if ($character -eq [char]0x5C) {
            ++$backslashCount
            continue
        }

        if ($character -eq '"') {
            [void]$builder.Append([char]0x5C, 2 * $backslashCount + 1)
            [void]$builder.Append('"')
            $backslashCount = 0
            continue
        }

        if ($backslashCount -gt 0) {
            [void]$builder.Append([char]0x5C, $backslashCount)
            $backslashCount = 0
        }
        [void]$builder.Append($character)
    }

    if ($backslashCount -gt 0) {
        [void]$builder.Append([char]0x5C, 2 * $backslashCount)
    }
    [void]$builder.Append('"')
    return $builder.ToString()
}

function Write-CapturedProcessStream {
    param([AllowEmptyString()][string]$Text)

    foreach ($line in ($Text -split "`r?`n")) {
        if ($line.Length -gt 0) {
            Write-Host $line
        }
    }
}

function Invoke-ExpectedFailure {
    param(
        [Parameter(Mandatory = $true)]
        [string[]]$Arguments,

        [Parameter(Mandatory = $true)]
        [string]$UnexpectedSuccessMessage
    )

    # Keep the expected non-zero command outside PowerShell's native error
    # pipeline. Windows PowerShell 5.1 otherwise turns redirected native stderr
    # into a terminating NativeCommandError under ErrorActionPreference=Stop.
    $startInfo = [System.Diagnostics.ProcessStartInfo]::new()
    $startInfo.FileName = $Arguments[0]
    $startInfo.Arguments = ($Arguments[1..($Arguments.Length - 1)] |
        ForEach-Object { Convert-ToNativeProcessArgument -Value $_ }) -join " "
    $startInfo.UseShellExecute = $false
    $startInfo.CreateNoWindow = $true
    $startInfo.RedirectStandardOutput = $true
    $startInfo.RedirectStandardError = $true

    $process = [System.Diagnostics.Process]::new()
    $process.StartInfo = $startInfo
    try {
        [void]$process.Start()
        $standardOutputTask = $process.StandardOutput.ReadToEndAsync()
        $standardErrorTask = $process.StandardError.ReadToEndAsync()
        $process.WaitForExit()

        $standardOutput = $standardOutputTask.Result
        $standardError = $standardErrorTask.Result
        $exitCode = $process.ExitCode
    } finally {
        $process.Dispose()
    }

    Write-CapturedProcessStream -Text $standardOutput
    Write-CapturedProcessStream -Text $standardError

    if ($exitCode -eq 0) {
        throw $UnexpectedSuccessMessage
    }
    $diagnostic = ($standardOutput + " " + $standardError) -replace '\s+', ' '
    if ($diagnostic -cnotmatch '\bPdf requires the separately installed FeatherDocPdf component\b') {
        throw "Probe failed for an unexpected reason (exit $exitCode). See the CMake output above."
    }
}
$missingPdfConsumerSourceDir =
    (Resolve-RepoPath "test/install_find_package_missing_pdf")
$missingPdfConsumerBuildDir = "$resolvedConsumerBuildDir-missing-pdf"

if (-not (Test-Path -LiteralPath $resolvedBuildDir)) {
    throw "Build directory does not exist: $resolvedBuildDir"
}

$producerCache = Join-Path $resolvedBuildDir "CMakeCache.txt"
if (Test-Path -LiteralPath $producerCache) {
    $buildTypeEntry = Select-String `
        -LiteralPath $producerCache `
        -Pattern '^CMAKE_BUILD_TYPE:STRING=(.*)$' |
        Select-Object -First 1
    if ($buildTypeEntry -and $buildTypeEntry.Matches[0].Groups[1].Value) {
        $producerBuildType = $buildTypeEntry.Matches[0].Groups[1].Value
        if (-not $producerBuildType.Equals(
                $Config,
                [System.StringComparison]::OrdinalIgnoreCase)) {
            throw "Requested install config '$Config' does not match the " +
                "single-config producer '$producerBuildType': $resolvedBuildDir"
        }
    }

    if (-not $resolvedToolchainFile) {
        $toolchainEntry = Select-String `
            -LiteralPath $producerCache `
            -Pattern '^CMAKE_TOOLCHAIN_FILE:(?:FILEPATH|UNINITIALIZED)=(.*)$' |
            Select-Object -First 1
        if ($toolchainEntry) {
            $producerToolchainFile =
                $toolchainEntry.Matches[0].Groups[1].Value.Trim()
            if ($producerToolchainFile -and
                (Test-Path -LiteralPath $producerToolchainFile -PathType Leaf)) {
                $resolvedToolchainFile =
                    [System.IO.Path]::GetFullPath($producerToolchainFile)
            }
        }
    }
}

Invoke-Checked @(
    "cmake",
    "--install",
    $resolvedBuildDir,
    "--prefix",
    $resolvedInstallDir,
    "--config",
    $Config
)
Invoke-Checked @(
    "cmake",
    "-DBUILD_DIR=$resolvedBuildDir",
    "-DINSTALL_PREFIX=$resolvedInstallDir",
    "-P", (Join-Path $repoRoot "test/cmake/CheckCoreInstall.cmake")
)

$configureArguments = @(
    "cmake",
    "-S",
    $resolvedConsumerSourceDir,
    "-DFeatherDoc_DIR=$resolvedInstallDir/lib/cmake/FeatherDoc",
    "-B",
    $resolvedConsumerBuildDir,
    "-DCMAKE_PREFIX_PATH=$resolvedInstallDir",
    "-DCMAKE_BUILD_TYPE=$Config"
)

if ($Generator) {
    $configureArguments += @("-G", $Generator)
}

# Intentionally do not pass the PDF dependency toolchain here. A consumer that
# requests only Core must configure and link without FreeType/PNG/HarfBuzz.
Invoke-Checked $configureArguments

$buildArguments = @(
    "cmake",
    "--build",
    $resolvedConsumerBuildDir,
    "--config",
    $Config
)

Invoke-Checked $buildArguments

$candidateExecutablePaths = @(
    (Join-Path $resolvedConsumerBuildDir "featherdoc_install_smoke.exe"),
    (Join-Path (Join-Path $resolvedConsumerBuildDir $Config) "featherdoc_install_smoke.exe")
)
$consumerExecutable = $candidateExecutablePaths |
    Where-Object { Test-Path -LiteralPath $_ } |
    Select-Object -First 1

if (-not $consumerExecutable) {
    throw "Consumer executable was not produced under $resolvedConsumerBuildDir"
}

$unicodeOutputName =
    "FeatherDoc-" +
    [char]0x4E2D + [char]0x6587 + "-" +
    [char]0x65E5 + [char]0x672C + [char]0x8A9E + "-" +
    [char]::ConvertFromUtf32(0x1F642) +
    ".docx"
$outputDocx = Join-Path $resolvedConsumerBuildDir $unicodeOutputName
$installBinDir = Join-Path $resolvedInstallDir "bin"

$originalPath = $env:PATH
try {
    if (Test-Path -LiteralPath $installBinDir) {
        $env:PATH = "$installBinDir;$env:PATH"
    }

    Invoke-Checked @(
        $consumerExecutable,
        $outputDocx
    )
} finally {
    $env:PATH = $originalPath
}

if (-not (Test-Path -LiteralPath $outputDocx)) {
    throw "Expected smoke document was not created: $outputDocx"
}

$installedConfig = Join-Path $resolvedInstallDir `
    "lib/cmake/FeatherDoc/FeatherDocConfig.cmake"
if (-not (Test-Path -LiteralPath $installedConfig)) {
    throw "Installed package config was not found: $installedConfig"
}

function Get-ReaderFixture {
    # ASCII only. Character offsets are byte offsets in the cross-reference table.
    $content = 'BT /F1 14 Tf 72 720 Td (Installed FeatherDoc::Pdf component smoke) Tj ET'
    $objects = @(
        '<< /Type /Catalog /Pages 2 0 R >>',
        '<< /Type /Pages /Count 1 /Kids [3 0 R] >>',
        ('<< /Type /Page /Parent 2 0 R /MediaBox [0 0 612 792] ' +
         '/Resources << /Font << /F1 4 0 R >> >> /Contents 5 0 R >>'),
        '<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica >>',
        "<< /Length $($content.Length) >>`nstream`n$content`nendstream"
    )
    $pdf = "%PDF-1.4`n"
    $size = 1 + $objects.Count
    $xref = "xref`n0 $size`n0000000000 65535 f `n"
    foreach ($i in 1..$objects.Count) {
        $xref += $pdf.Length.ToString('D10', [cultureinfo]::InvariantCulture) + " 00000 n `n"
        $pdf += "$i 0 obj`n$($objects[$i - 1])`nendobj`n"
    }
    return "${pdf}${xref}trailer`n<< /Size $size /Root 1 0 R >>`nstartxref`n$($pdf.Length)`n%%EOF`n"
}

function Build-PdfConsumer {
    param([string]$BuildPath, [bool]$Import, [bool]$Legacy)
    $options = @(
        'cmake', '-S', $resolvedPdfConsumerSourceDir, '-B', $BuildPath,
        "-DCMAKE_PREFIX_PATH=$resolvedInstallDir",
        "-DFeatherDoc_DIR=$resolvedInstallDir/lib/cmake/FeatherDoc",
        "-DFeatherDocPdf_DIR=$pdfConfigDir",
        "-DTEST_IMPORT:BOOL=$Import",
        "-DTEST_LEGACY_COMPONENT:BOOL=$Legacy",
        "-DCMAKE_BUILD_TYPE=$Config"
    )
    if ($Generator) { $options += @('-G', $Generator) }
    if ($resolvedToolchainFile) { $options += "-DCMAKE_TOOLCHAIN_FILE=$resolvedToolchainFile" }
    if ($Import -and $PdfiumDir) { $options += "-DPDFium_DIR=$(Resolve-RepoPath $PdfiumDir)" }
    Invoke-Checked $options
    Invoke-Checked @('cmake', '--build', $BuildPath, '--config', $Config)
}

if ($PdfInstallDir) {
    $pdfPrefix = Resolve-RepoPath $PdfInstallDir
    $pdfConfigDir = Join-Path $pdfPrefix 'lib/cmake/FeatherDocPdf'
    $writer = Test-Path -LiteralPath (Join-Path $pdfConfigDir 'FeatherDocPdfTargets.cmake') -PathType Leaf
    $reader = Test-Path -LiteralPath (Join-Path $pdfConfigDir 'FeatherDocPdfImportTargets.cmake') -PathType Leaf
    if ((-not $writer -and -not $reader) -or
        -not (Test-Path -LiteralPath (Join-Path $pdfConfigDir 'FeatherDocPdfConfig.cmake') -PathType Leaf)) {
        throw "Missing FeatherDocPdf installation under $pdfPrefix"
    }
    $unicodePdfName = [IO.Path]::ChangeExtension($unicodeOutputName, '.pdf')
    try {
        $env:PATH = "$(Join-Path $pdfPrefix 'bin');$installBinDir;$originalPath"
        foreach ($legacy in @($false, $true)) {
            $api = if ($legacy) { 'legacy' } else { 'direct' }
            $fixture = $null
            foreach ($import in @($false, $true)) {
                if (($import -and -not $reader) -or (-not $import -and -not $writer)) { continue }
                $direction = if ($import) { 'import' } else { 'pdf' }
                $work = "$resolvedConsumerBuildDir-$direction-$api"
                Build-PdfConsumer -BuildPath $work -Import $import -Legacy $legacy
                $exe = "featherdoc_install_$($direction)_smoke.exe"
                $program = @((Join-Path (Join-Path $work $Config) $exe), (Join-Path $work $exe)) |
                    Where-Object { Test-Path -LiteralPath $_ -PathType Leaf } | Select-Object -First 1
                if (-not $program) { throw "Missing $exe under $work" }
                if (-not $import) {
                    $fixture = Join-Path $work $unicodePdfName
                    Invoke-Checked @($program, $fixture)
                    $bytes = [IO.File]::ReadAllBytes($fixture)
                    if ($bytes.Length -lt 5 -or [Text.Encoding]::ASCII.GetString($bytes, 0, 5) -ne '%PDF-') {
                        throw "Invalid PDF output: $fixture"
                    }
                } else {
                    if (-not $writer) {
                        $fixture = Join-Path $work $unicodePdfName
                        [IO.File]::WriteAllText($fixture, (Get-ReaderFixture), [Text.Encoding]::ASCII)
                    }
                    Invoke-Checked @($program, $fixture, (Join-Path $work $unicodeOutputName))
                }
                Write-Host "Verified $direction using the $api package request."
            }
        }
    } finally {
        $env:PATH = $originalPath
    }
} else {
    $missingPdfConfigureArguments = @(
        "cmake",
        "-S",
        $missingPdfConsumerSourceDir,
        "-B",
        $missingPdfConsumerBuildDir,
        "-DCMAKE_PREFIX_PATH=$resolvedInstallDir",
        "-DFeatherDoc_DIR=$resolvedInstallDir/lib/cmake/FeatherDoc",
        "-DCMAKE_DISABLE_FIND_PACKAGE_FeatherDocPdf=TRUE",
        "-DCMAKE_BUILD_TYPE=$Config"
    )
    if ($Generator) {
        $missingPdfConfigureArguments += @("-G", $Generator)
    }
    Invoke-ExpectedFailure `
        -Arguments $missingPdfConfigureArguments `
        -UnexpectedSuccessMessage `
            "Core-only package unexpectedly satisfied the Pdf component."

    Write-Host "Unavailable Pdf component was rejected as expected."
}

Write-Host "Install + find_package smoke test passed."
Write-Host "Install prefix: $resolvedInstallDir"
Write-Host "Consumer document: $outputDocx"
