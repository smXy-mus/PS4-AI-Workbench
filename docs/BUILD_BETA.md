# Building a PS4 beta test package

The first device-test package uses Garlic's separate test title so it does not replace the user's normal Garlic installation.

## Requirements

- The pinned Garlic checkout at `vendor/garlic-llm`.
- OpenOrbis PS4Toolchain under `$GARLIC_TOOLCHAIN/OpenOrbis/PS4Toolchain` (or the default `vendor/garlic-llm/toolchain/OpenOrbis/PS4Toolchain`).
- Zig at `$GARLIC_TOOLCHAIN/zig/zig`.
- Linux `create-gp4` and `PkgTool.Core` tools from the OpenOrbis toolchain.
- OpenSSL 1.1 compatibility library (`libssl1.1`) for the pinned OpenOrbis `PkgTool.Core` runtime on Ubuntu 24.04.

## Build

From the repository root:

```bash
bash scripts/build_beta_pkg.sh
```

The script verifies the pinned upstream revision, stages the Workbench overlay, builds Garlic's **27B test-title** package, checks that the expected PKG exists, and prints its SHA-256 digest. CI also runs the bridge-contract checks and portable host test suite before/alongside the target build.

Expected output:

```
vendor/garlic-llm/build/chat/IV0000-PSAI00029_00-PS4LOCALAICHAT29.pkg
```

The PKG contains no model weights. The GGUF Model Manager downloads the selected model separately into `/data/ai-workbench/models/` and verifies its SHA-256 before activation; this is separate from Garlic's legacy model index. The workflow does not install anything on the console.

## Important limits

A successful PKG build is only the first beta gate. It does not prove that the package launches on firmware 14.05, that the 27B model fits the available memory, or that keyboard/mouse and live agent workflows work on the console. Firmware 14.05 remains unverified; upstream's published compatibility list currently names releases through 14.02. Record the console model, firmware, model files, startup log, and test results before calling the build beta-ready.
