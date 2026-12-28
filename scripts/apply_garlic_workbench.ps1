$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)
$Upstream = Join-Path $Root "vendor/garlic-llm"
$Chat = Join-Path $Upstream "chat"

if (-not (Test-Path (Join-Path $Upstream "build_chat.py")) -or -not (Test-Path $Chat)) {
    throw "Pinned Garlic source is missing. Run scripts/bootstrap_garlic.ps1 first."
}

function Copy-Overlay($Source, $Destination) {
    if ((Test-Path $Destination) -and ((Get-FileHash $Source).Hash -ne (Get-FileHash $Destination).Hash)) {
        throw "Refusing to overwrite a different upstream file: $Destination"
    }
    Copy-Item -Force $Source $Destination
}

Copy-Overlay (Join-Path $Root "src/workspace/workspace_c.h") (Join-Path $Chat "workspace_c.h")
Copy-Overlay (Join-Path $Root "src/workspace/workspace_c.c") (Join-Path $Chat "workspace_c.c")
Copy-Overlay (Join-Path $Root "src/ui/workbench_app.h") (Join-Path $Chat "workbench_app.h")
Copy-Overlay (Join-Path $Root "src/ui/workbench_app.c") (Join-Path $Chat "workbench_app.c")

python (Join-Path $Root "scripts/patch_garlic_main.py")
if ($LASTEXITCODE -ne 0) { throw "Could not patch Garlic main loop" }

$BaseRevision = (git -C $Upstream rev-parse HEAD).Trim()
$WorkbenchRevision = (git -C $Root rev-parse HEAD).Trim()
@(
    "PS4 AI Workbench overlay: workspace filesystem + native explorer UI"
    "Workbench source revision: $WorkbenchRevision"
    "Garlic base revision: $BaseRevision"
) | Set-Content -Encoding UTF8 (Join-Path $Chat "WORKBENCH_OVERLAY.txt")

Write-Host "Workbench filesystem and explorer UI copied into Garlic chat/."
Write-Host "Open with OPTIONS + TRIANGLE; close with TRIANGLE."
Write-Host "Up/Down browse, X opens, Circle goes back, Square creates an empty file."
Write-Host "Build with: cd vendor/garlic-llm; python build_chat.py --27b"
Write-Host "AI tool dispatch, text editing, diff approval, and rollback are not implemented yet."
