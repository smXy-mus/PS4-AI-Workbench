$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)
$Upstream = Join-Path $Root "vendor/garlic-llm"
$Chat = Join-Path $Upstream "chat"

if (-not (Test-Path (Join-Path $Upstream "build_chat.py")) -or -not (Test-Path $Chat)) {
    throw "Pinned Garlic source is missing. Run scripts/bootstrap_garlic.ps1 first."
}

foreach ($Name in @("workspace_c.h", "workspace_c.c")) {
    $Source = Join-Path (Join-Path $Root "src/workspace") $Name
    $Destination = Join-Path $Chat $Name
    if ((Test-Path $Destination) -and ((Get-FileHash $Source).Hash -ne (Get-FileHash $Destination).Hash)) {
        throw "Refusing to overwrite a different upstream file: $Destination"
    }
    Copy-Item -Force $Source $Destination
}

$BaseRevision = (git -C $Upstream rev-parse HEAD).Trim()
$WorkbenchRevision = (git -C $Root rev-parse HEAD).Trim()
@(
    "PS4 AI Workbench overlay: C99 sandboxed workspace filesystem"
    "Workbench source revision: $WorkbenchRevision"
    "Garlic base revision: $BaseRevision"
) | Set-Content -Encoding UTF8 (Join-Path $Chat "WORKBENCH_OVERLAY.txt")

Write-Host "Workbench filesystem module copied into Garlic chat/."
Write-Host "build_chat.py includes chat/*.c automatically; build the 27B target with:"
Write-Host "  cd vendor/garlic-llm; python build_chat.py --27b"
Write-Host "This module is compiled into the app but is not yet connected to the UI or model tool dispatcher."
