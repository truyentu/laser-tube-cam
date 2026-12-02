# nlohmann/json dependency pin

- Upstream: https://github.com/nlohmann/json
- Release: `v3.12.0`
- Retrieved asset: `https://github.com/nlohmann/json/releases/download/v3.12.0/json.hpp`
- Local include: `include/nlohmann/json.hpp`
- SHA-256: `AAF127C04CB31C406E5B04A63F1AE89369FCCDE6D8FA7CDDA1ED4F32DFC5DE63`
- Size: `953436` bytes
- License: `LICENSE.MIT`

This is the pinned single-header distribution selected by ADR-002. It is kept
under `third_party/` so builds do not depend on a network fetch or a global
package manager. RapidJSON remains a separate SDK component and is not used as a
substitute.

CMake checks this digest on configure. The LTCP source also checks the header's
version macros at compile time. The SHA-256 above pins the locally retrieved
official release asset; it is not a claim of an independently signed checksum.
