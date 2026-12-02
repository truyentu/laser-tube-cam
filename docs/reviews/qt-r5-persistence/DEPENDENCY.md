# R5 dependency receipt — nlohmann/json 3.12.0

**Status:** `PINNED_OFFLINE`  
**Date:** 2026-11-13 (Asia/Bangkok)

- Upstream release: `v3.12.0`
- Source asset: `https://github.com/nlohmann/json/releases/download/v3.12.0/json.hpp`
- Local file: `third_party/nlohmann/include/nlohmann/json.hpp`
- SHA-256: `AAF127C04CB31C406E5B04A63F1AE89369FCCDE6D8FA7CDDA1ED4F32DFC5DE63`
- Bytes: `953436`
- License: `third_party/nlohmann/LICENSE.MIT`
- License SHA-256: `46A65CFFD1EA955132D95A8DD921640714A8D6B537D2E4E482D31145AE95B603`
- CMake target: `nlohmann_json::nlohmann_json`

The single-header release is vendored so future builds do not need a network
fetch for this dependency. CMake verifies the pinned SHA-256 during configure;
the LTCP writer verifies version macros during compilation. This checksum pins
the retrieved official release asset; it is not an independently signed checksum.

Final Debug `core_tests` build, including actual compilation against the header,
completed with exit 0. Full core tests **192/192 PASS**, including **12 LTCP
bootstrap tests**; selected UI baseline integrity **11/11 PASS**. Logs:

- `debug_output/r5-dependency-final-build.log`
- `debug_output/r5-dependency-final-core-tests.log`
- `debug_output/r5-t04-bootstrap-tests.log`

This resolves the dependency gate only. See [T04-BOOTSTRAP.md](T04-BOOTSTRAP.md)
for remaining model/codec work; disk Save/Open and G4 production output are OPEN.
