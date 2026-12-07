<#
.SYNOPSIS
    Syncs MartySama 5.9 DX9Ex x64 (docs + metin2_server + metin2_client_x64 + metin2_svfiles + metin2_pack + client_scripts)
    into a clean staging repo (.github-martysama-sync), excluding build artifacts/binaries/logs, and pushes to GitHub.
.EXAMPLE
    powershell -ExecutionPolicy Bypass -File .\scripts\push_martysama_to_github.ps1 -DryRun
    powershell -ExecutionPolicy Bypass -File .\scripts\push_martysama_to_github.ps1 -Tag "v0.1.0"
#>
param(
    [string]$RemoteUrl = "https://github.com/ocnaitsabes/metin2-strajerii.git",
    [string]$Tag = "",
    [string]$CommitMessage = "",
    [switch]$DryRun,
    [switch]$SkipPush
)

$ErrorActionPreference = "Stop"

$rootDir = "C:\Users\djseb\Desktop\ServerMT2"
$martyRoot = Join-Path $rootDir "#MartySama 5.9 DX9Ex"
$srcRoot = Join-Path $martyRoot "SRC_extracted"
$clientLive = Join-Path $martyRoot "Client_MartySama_x64"
$stageDir = Join-Path $rootDir ".github-martysama-sync"

Write-Host "Preparing MartySama 5.9 DX9Ex repository snapshot..." -ForegroundColor Cyan

# Initialize or reuse staging git repo
if (-not (Test-Path (Join-Path $stageDir ".git"))) {
    New-Item -ItemType Directory -Path $stageDir -Force | Out-Null
    git -C $stageDir init -b main | Out-Null
    git -C $stageDir remote add origin $RemoteUrl
} else {
    git -C $stageDir remote set-url origin $RemoteUrl
}

# Clean previous working files (preserve .git)
Get-ChildItem -Path $stageDir -Force | Where-Object { $_.Name -notin @(".git", "archives") } | Remove-Item -Recurse -Force

# Helper for clean robocopy (robocopy returns 0..7 on success)
function Copy-CleanTree {
    param(
        [string]$Source,
        [string]$Destination,
        [string[]]$ExcludeDirs = @(),
        [string[]]$ExcludeFiles = @()
    )
    New-Item -ItemType Directory -Path $Destination -Force | Out-Null
    $argsList = @($Source, $Destination, "/MIR", "/NFL", "/NDL", "/NJH", "/NJS", "/NC", "/NS", "/NP")
    if ($ExcludeDirs.Count -gt 0) {
        $argsList += "/XD"
        $argsList += $ExcludeDirs
    }
    if ($ExcludeFiles.Count -gt 0) {
        $argsList += "/XF"
        $argsList += $ExcludeFiles
    }
    & robocopy @argsList | Out-Null
    if ($LASTEXITCODE -ge 8) {
        throw "robocopy failed ($LASTEXITCODE) for $Source -> $Destination"
    }
}

# 1. Copy docs
$docsOut = Join-Path $stageDir "docs"
New-Item -ItemType Directory -Path $docsOut -Force | Out-Null
foreach ($doc in @("AGENTS.md", "MEMORY.md", "ROADMAP.md", "CHANGELOG.md", "BENCHMARKS.md", "COMPARATIE_M2DEV_MARTYSAMA.md", "Installlog_MARTYSAMA.md")) {
    $srcDoc = Join-Path $rootDir $doc
    if (Test-Path $srcDoc) {
        Copy-Item $srcDoc (Join-Path $docsOut $doc) -Force
    }
}

# 2. Copy script
$scriptsOut = Join-Path $stageDir "scripts"
New-Item -ItemType Directory -Path $scriptsOut -Force | Out-Null
Copy-Item (Join-Path $rootDir "scripts\push_martysama_to_github.ps1") (Join-Path $scriptsOut "push_martysama_to_github.ps1") -Force

# 3. Copy metin2_server (exclude compiled objects/binaries)
Copy-CleanTree `
    -Source (Join-Path $srcRoot "metin2_server") `
    -Destination (Join-Path $stageDir "metin2_server") `
    -ExcludeDirs @(".git", ".vs", "OBJDIR", "OBJDIR_GAME", "OBJDIR_DB", "bin") `
    -ExcludeFiles @("*.o", "*.a", "*.d", "*.core", "*.exe", "*.pdb", "game_r*", "db_r*")

# 4. Copy metin2_client_x64 (exclude diagnostic copy, VS build outputs and binaries)
Copy-CleanTree `
    -Source (Join-Path $srcRoot "metin2_client_x64") `
    -Destination (Join-Path $stageDir "metin2_client_x64") `
    -ExcludeDirs @(".git", ".vs", "bin", "Debug", "Release", "Distribute", "x64", "ipch", "cryptopp\Win32", "Client_memory_profile") `
    -ExcludeFiles @("*.pch", "*.obj", "*.pdb", "*.idb", "*.ipch", "*.tlog", "*.lastbuildstate", "*.exe", "*.ilk", "*.exp", "*.lib", "*.bak*", "*.log")

# 5. Copy metin2_svfiles (exclude compiled binaries, logs, cores)
Copy-CleanTree `
    -Source (Join-Path $srcRoot "metin2_svfiles") `
    -Destination (Join-Path $stageDir "metin2_svfiles") `
    -ExcludeDirs @(".git", "bin", "log", "logs", "bin_bak*") `
    -ExcludeFiles @("*.core", "*.log", "*.pid", "syserr*", "syslog*")

# 6. Copy metin2_pack
Copy-CleanTree `
    -Source (Join-Path $srcRoot "metin2_pack") `
    -Destination (Join-Path $stageDir "metin2_pack") `
    -ExcludeDirs @(".git", "__pycache__") `
    -ExcludeFiles @("*.pyc", "*.exe")

# 7. Copy live x64 client Python scripts & configs
$clientScriptsOut = Join-Path $stageDir "client_scripts"
New-Item -ItemType Directory -Path $clientScriptsOut -Force | Out-Null
Get-ChildItem -Path (Join-Path $clientLive "*") -File -Include *.py,metin2.cfg,locale.cfg,atlasinfo.txt | ForEach-Object {
    Copy-Item $_.FullName (Join-Path $clientScriptsOut $_.Name) -Force
}
Copy-CleanTree `
    -Source (Join-Path $clientLive "uiscript") `
    -Destination (Join-Path $clientScriptsOut "uiscript") `
    -ExcludeDirs @("__pycache__") `
    -ExcludeFiles @("*.pyc")

# 8. Publish the archived x32 client-specific files (shared assets remain used by x64)
$x32Archive = Join-Path $martyRoot "MartySama_x32-client-20261208.zip"
if (Test-Path $x32Archive) {
    $archiveOut = Join-Path $stageDir "archives"
    New-Item -ItemType Directory -Path $archiveOut -Force | Out-Null
    Copy-Item $x32Archive (Join-Path $archiveOut "MartySama_x32-client-20261208.zip") -Force
    @'
# MartySama x32 archive

MartySama_x32-client-20261208.zip contains the x32 executable and client-specific root/config/locale/UI files.
Shared pack, data, bgm, icon, mark, and screenshot assets are not duplicated because the active x64 client uses those directories through junctions.
The original distribution archive remains outside GitHub because it exceeds GitHub's per-file limit.
'@ | Set-Content -Path (Join-Path $archiveOut "README.md") -Encoding UTF8
}

# 9. Write clean .gitignore at repo root
@"
# Build artifacts
*.o
*.obj
*.pch
*.pdb
*.idb
*.ipch
*.tlog
*.ilk
*.exp
*.lib
*.exe
*.dll
*.core
*.log
*.pid
__pycache__/
*.pyc
.vs/
bin/
OBJDIR*/
"@ | Set-Content -Path (Join-Path $stageDir ".gitignore") -Encoding UTF8

# Safety check: ensure no file exceeds 95 MB (GitHub hard limit is 100 MB)
$oversized = Get-ChildItem -Path $stageDir -Recurse -File | Where-Object { $_.FullName -notlike "*\.git\*" -and $_.Length -gt 95MB }
if ($oversized) {
    Write-Host "ERROR: Oversized files (>95 MB) detected:" -ForegroundColor Red
    $oversized | Select-Object @{N='MB';E={[math]::Round($_.Length/1MB,1)}}, FullName | Format-Table -AutoSize
    exit 1
}

$totalMB = [math]::Round(((Get-ChildItem -Path $stageDir -Recurse -File | Where-Object { $_.FullName -notlike "*\.git\*" } | Measure-Object -Property Length -Sum).Sum / 1MB), 2)
Write-Host "Total repository working tree size: $totalMB MB" -ForegroundColor Cyan

# Stage all changes
git -C $stageDir add -A
if (Test-Path $x32Archive) {
    git -C $stageDir add -f -- "archives/MartySama_x32-client-20261208.zip"
}

$statusLines = git -C $stageDir status --short
$fileCount = ($statusLines | Measure-Object).Count
Write-Host "Staged files/changes: $fileCount" -ForegroundColor Yellow

if ($DryRun) {
    Write-Host "=== DRY RUN SUMMARY ===" -ForegroundColor Green
    Write-Host "Remote: $RemoteUrl"
    Get-ChildItem -Path $stageDir -Directory | Where-Object { $_.Name -ne ".git" } | Select-Object Name | Format-Table -AutoSize
    Write-Host "No commit or push performed (DryRun)." -ForegroundColor Green
    exit 0
}

if (-not $CommitMessage) {
    $CommitMessage = "Sync MartySama 5.9 DX9Ex x64 (server + client + svfiles + live client scripts + docs)"
}

if ($statusLines) {
    git -C $stageDir -c user.name="ServerMT2" -c user.email="dev@local.invalid" commit -m $CommitMessage
} else {
    Write-Host "Nothing new to commit." -ForegroundColor Yellow
}

if ($Tag) {
    $existing = git -C $stageDir tag -l $Tag
    if (-not $existing) {
        git -C $stageDir -c user.name="ServerMT2" -c user.email="dev@local.invalid" tag -a $Tag -m "Release $Tag"
    }
}

if ($SkipPush) {
    Write-Host "Staging and commit complete (SkipPush)." -ForegroundColor Green
    exit 0
}

Write-Host "Pushing main + tags to $RemoteUrl ..." -ForegroundColor Cyan
git -C $stageDir push -u origin main --tags
Write-Host "Push completed successfully!" -ForegroundColor Green
