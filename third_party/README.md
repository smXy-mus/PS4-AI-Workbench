# Vendored Garlic build dependencies

These sources are copied into the pinned Garlic checkout by `scripts/bootstrap_garlic.sh`.
They are kept in this repository because the pinned upstream Garlic commit
(`6b7dee70698a2dd21d0e9509316a23bff6e1557c`) references them from
`chat/report.c` but does not contain a `third_party/` directory.

## sdefl

- Upstream: https://github.com/vurtun/lib
- Pinned commit: `5a3f3aba052e63ffae8eb0214c6bb8ffffedea3c`
- File: `sdefl.h`
- Upstream blob: `5d5bcd0d37943bc76d27903b68fbd6df5323c1dd`
- License: dual MIT / public domain; the complete notice is retained in the source header.

## QR Code Generator

- Upstream: https://github.com/nayuki/QR-Code-generator
- Pinned release: `v1.8.0`
- Files: `c/qrcodegen.h`, `c/qrcodegen.c`
- Header blob: `6bbc15762a8af18c792a344632e2e538974df1a0`
- Source blob: `861704426a9ed38723b7089de8579c6f332ab600`
- License: MIT; copyright and permission notice are retained in the source files.

Do not update these dependencies independently of the upstream pins without
checking API compatibility with `chat/report.c` and preserving the notices.
