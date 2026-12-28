# Garlic upstream source import

## Pinned baseline

- Repository: https://github.com/leonardo-alegria/garlic-llm
- Version: 1.23
- Commit: `6b7dee70698a2dd21d0e9509316a23bff6e1557c`
- Licence: GPL-3.0
- Target build variant: 27B (`python build_chat.py --27b`)

The pinned source is fetched into `vendor/garlic-llm/` by the bootstrap scripts. It is intentionally not copied into this repository through the GitHub file API: the upstream tree contains many source, generated asset, and licence files, and a partial hand-copy would be unsafe and difficult to reproduce.

Run from the repository root:

- Linux/macOS/Codespaces: `bash scripts/bootstrap_garlic.sh`
- Windows PowerShell: `powershell -ExecutionPolicy Bypass -File scripts/bootstrap_garlic.ps1`

The scripts detach at the exact commit, verify the resulting SHA, and apply the Workbench overlay. The overlay copies `src/workspace/workspace_c.h` and `.c` into Garlic's `chat/` directory. Upstream `build_chat.py` compiles every `chat/*.c`, so this adds the C99 workspace module to the 27B build without replacing any inference code. The overlay is intentionally limited to new files at this stage. The scripts do not download model weights or prebuilt PKGs.

## Upstream build facts

The upstream README at the pinned revision documents:

- Python 3 with `numpy` and `Pillow`.
- OpenOrbis PS4 Toolchain under `toolchain/OpenOrbis/PS4Toolchain/`.
- Zig under `toolchain/zig/`; its bundled clang compiles C and GCN kernels.
- .NET runtime under `toolchain/dotnet/` for OpenOrbis package tooling.
- `GARLIC_TOOLCHAIN` can point at an external toolchain directory.
- `python build_chat.py --27b` creates the 27B application package under `build/chat/`.
- The 27B model weights are a separate 5.64 GiB data file, `bonsai-2.5-27b-t1.bin`, for a plain build; the full package build requires the model file under `models/`.
- The upstream build scripts are written for Windows.

Do not download or commit model weights, PKGs, or toolchain binaries into this repository.

## Source map

The upstream README identifies these main areas:

- `chat/`: PS4 application, inference engine, user interface, tokenizer, voice, Python runner.
- `chat/py/`: MicroPython and its console port.
- `shaders/`: GPU kernels.
- `pc/`: model conversion, reference implementations, and generated app data.
- `build_chat.py`: PKG build entry point.
- `chat/assets/openapi.json`: OpenAPI 3.1 API description.

## Integration strategy

1. Keep the upstream inference kernels, model loader, tokenizer, and memory management intact.
2. Add Workbench functionality as isolated modules under a clearly named upstream subtree (initial proposal: `chat/workbench/`) only after inspecting the pinned source and identifying its actual build inclusion rules.
3. Reuse Garlic's existing application lifecycle, rendering, controller, and network abstractions; do not invent parallel PS4 platform wrappers.
4. Keep model tool calls within the documented OpenAI-compatible API contract.
5. Do not run a second model process or load a second copy of the 27B weights.
6. Keep the current portable workspace core host-testable; adapt its filesystem boundary to the PS4 SDK only after the actual upstream toolchain is available.
7. Maintain a small patch series against the pinned commit. Every patch must apply cleanly to the pinned tree and be documented.
8. Build with `--27b`; do not silently build the 9B or dual-model package.

## First integration gate

Before changing upstream C files, inspect and record:

- `build_chat.py` source enumeration and compile commands.
- The app's main event loop and screen routing.
- The existing text input, text rendering, and scroll handling.
- The existing filesystem/path conventions and save-data locations.
- The HTTP server implementation and `chat/assets/openapi.json`.
- The 27B model startup and extra-memory path.
- The existing API tool-call parser and message-history handling.

Only after this inspection should the Workbench screen and file services be wired into the app. The first C99 workspace filesystem module is now available as an additive overlay; it is not yet called by the UI or tool dispatcher.

## Important limitation

The bootstrap scripts and this document establish a reproducible source baseline. They do **not** mean the upstream source has already been imported, patched, compiled, or run on the user's PS4. Firmware 14.05 remains unverified.
