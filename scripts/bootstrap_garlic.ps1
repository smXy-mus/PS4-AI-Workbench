$ErrorActionPreference = "Stop"

$Root = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)
$Dest = Join-Path $Root "vendor/garlic-llm"
$Upstream = "https://github.com/leonardo-alegria/garlic-llm.git"
$Pin = "6b7dee70698a2dd21d0e9509316a23bff6e1557c"

if (-not (Get-Command git -ErrorAction SilentlyContinue)) {
    throw "git is required"
}

if (Test-Path $Dest) {
    if (-not (Test-Path (Join-Path $Dest ".git"))) {
        throw "Refusing to overwrite $Dest because it is not a Git checkout."
    }
    git -C $Dest fetch --depth 1 origin $Pin
    if ($LASTEXITCODE -ne 0) { throw "Could not fetch pinned Garlic revision" }
} else {
    New-Item -ItemType Directory -Force -Path (Split-Path -Parent $Dest) | Out-Null
    git clone --no-checkout --filter=blob:none $Upstream $Dest
    if ($LASTEXITCODE -ne 0) { throw "Could not clone Garlic source" }
    git -C $Dest fetch --depth 1 origin $Pin
    if ($LASTEXITCODE -ne 0) { throw "Could not fetch pinned Garlic revision" }
}

git -C $Dest checkout --detach $Pin
if ($LASTEXITCODE -ne 0) { throw "Could not check out pinned Garlic revision" }

$Actual = (git -C $Dest rev-parse HEAD).Trim()
if ($Actual -ne $Pin) {
    throw "Pinned source mismatch: expected $Pin, got $Actual"
}

Write-Host "Garlic source pinned at $Actual"
Write-Host "Source location: $Dest"
Write-Host "No model weights or PKG files were downloaded."
& (Join-Path $Root "scripts/apply_garlic_workbench.ps1")
Write-Host "Review docs/UPSTREAM_PORT.md before changing upstream files."
