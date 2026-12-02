# Wave 1B — kiểm chứng r53 / Plan 33

Ngày 2026-11-24. Phạm vi C++20/Qt/OCCT: open profile steel Angle L, Channel U, H-beam, STEP Profile / section steel, CF-02, G3/G4 và r53 desktop. Gate verify đã trả VERIFIED_PASS; complete đã trả DONE và wave_complete:true, không có SUPERVISOR advisory/block. Evidence chi tiết: [R53-EVIDENCE.json](R53-EVIDENCE.json).

Binary cuối: out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r53.exe, SHA256 **A2D258801A11B65002D4581677797A5CE904AD7AB84F15C707EED41B7E8E77EC**, 9.083.904 bytes, Debug, BUILD_MACHINE_MODE=OFF, client 1366×768, DPR1. Protected r51/pc-r01/r52 giữ nguyên hashes đã pin; StandardPartDialog cpp/h byte-identical.

| Cổng kiểm chứng | Kết quả | Evidence |
| --- | --- | --- |
| All-target windows-cam r53 | exit 0 | gate verify |
| All-target windows-core | exit 0 | [wave1b-m6-core-build.log](../../../debug_output/wave1b-m6-core-build.log) |
| Full windows-cam CTest | **779/779 PASS** | [wave1b-m6-cam-ctest.log](../../../debug_output/wave1b-m6-cam-ctest.log) |
| Full windows-core CTest | **444/444 PASS** | [wave1b-m6-core-ctest.log](../../../debug_output/wave1b-m6-core-ctest.log) |
| Python tools | **111/111 PASS**, PYTHONUTF8=1 | [wave1b-m6-python-final.log](../../../debug_output/wave1b-m6-python-final.log) |
| Approved baseline integrity | **15/15 PASS** | [wave1b-m6-baselines-final.log](../../../debug_output/wave1b-m6-baselines-final.log) |
| Gate verify | **VERIFIED_PASS**, 6/6 steps exit0 | [wave1b-m6-verify-final.log](../../../debug_output/wave1b-m6-verify-final.log) |
| Gate complete | **DONE**, wave_complete:true | [wave1b-m6-complete-final.log](../../../debug_output/wave1b-m6-complete-final.log) |

CTest counts are CTest entries, including aggregate executables.

## Kết quả implementation và behavior QA

- Core/geometry/CAM giữ strict 4-axis XYZA: normalLocal.x và evaluated normals đều bounded dưới 1e-9; không có 5-axis head tilt.
- Angle, Channel và H-beam dùng open/non-periodic cutoff chains (closed=false), không modulo-wrap sMm qua free tips; interior H-beam hole vẫn closed.
- StandardPartDialog B02 được giữ nguyên; authoring steel đi qua ProfileSteelDialog / Add profile steel...; Import mở khóa Profile / section steel và Manual < / >.
- CF-02 direct main action, caret menu (Apply / Manage / Assign), Recommendation/Custom staging, Layer 2 root zones và exact Undo đều được kiểm bằng production controls/adapters.
- G3 Save/Open lặp 3 cycles giữ project semantics/assets; G4 consumer đọc 3 results / 639 evaluated points / normalXMax=0.

## Visual fidelity và desktop evidence

Ma trận actual r53 có 19 state, 53 PNG (client/dialog/OCCT/import/export/menu). Mỗi ảnh được mở và kiểm tra. Capture app-owned dùng production Qt controls/adapters + OCCT, client 1366×768 DPR1; helper desktop capture dùng exact executable/PID/foreground/hash/five-point guards. Reference mapping: B07 shell, B02 Import, AP-01 section meaning, CF-02 labels/differentiation. Full fixture geometry khác reference nên ghi CONTEXT_MISMATCH; scoped controls/layout/workflow PASS. Font/raster/icon deltas là ACCEPTED_COSMETIC theo quyết định user 2026-11-12.

Native helper đã capture Import r53 tại [native-import-angle.png](../../../debug_output/wave1b-r53/desktop-review-import-angle/native-import-angle.png), mở ảnh, gửi Escape với after-frame đã kiểm tra và đóng app bằng Alt+F4. Inventory cuối: **0 agent r53/UI-test process**, TubeKit user PID13132 còn nguyên, không thao tác.

## TDD, integrity và giới hạn

M1→M5 đã DONE theo WAVE1B-STATE; M6 selector RED→GREEN, build/test/baseline/desktop checks hoàn tất. Evidence giữ riêng app-owned và native helper; gate complete DONE / wave_complete:true; không sửa approved packages, SUPERVISOR-INBOX.json, baseline ZIP hay lịch sử binary. Machine/hardware acceptance, arbitrary CAD và full native OEM parity vẫn là scope riêng.

