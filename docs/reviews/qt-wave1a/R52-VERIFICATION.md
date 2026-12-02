# Wave 1A — kiểm chứng r52 / Plan 32

Ngày 2026-11-24. Phạm vi C++20/Qt/OCCT: năm tiết diện ống kín, mút cắt chéo 4 trục, STEP Manual và G3/G4. Bằng chứng máy đọc được: [R52-EVIDENCE.json](R52-EVIDENCE.json). Gate đã xác nhận **M1–M6 DONE / `wave_complete:true`**; [state](../../plans/qt-cam/WAVE1A-STATE.json), [verify receipt](../../../debug_output/wave1a-m6-verify.log), [complete receipt](../../../debug_output/wave1a-m6-complete.log).

Binary đã QA: `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r52.exe`, SHA256 **`2B6B64A4F61CF371A8D36540400D35D89C28BC8E14851825C112CA82A5485ED5`**, 8.679.936 bytes. Debug, `BUILD_MACHINE_MODE=OFF`, client 1366×768, DPR1. `r51` và `pc-r01` giữ nguyên SHA256 đã pin; không sửa approved packages.

| Cổng kiểm chứng | Kết quả | Log dưới `debug_output/` |
| --- | --- | --- |
| All-target windows-cam + r52 | exit 0; diagnostic sửa timing được build lại | `wave1a-m6-cam-build.log`, `wave1a-m6-diagnostic-build-02.log` |
| All-target windows-core, OCCT/UI OFF | exit 0 | `wave1a-m6-core-build.log` |
| Full windows-cam CTest | **760/760 PASS** | `wave1a-m6-cam-ctest.log` |
| Full windows-core CTest | **435/435 PASS** | `wave1a-m6-core-ctest-green.log` |
| Python tools | **110/110 PASS**, `PYTHONUTF8=1` | `wave1a-m6-python-utf8.log` |
| Approved baseline integrity | **15/15 PASS** | `wave1a-m6-baselines.log` |

CTest gồm individual entries và aggregate executables; các số trên không phải số test case độc lập để cộng gộp. Gate `verify/complete` chạy lại full build/tests/baselines; JSON stdout được giữ trong `wave1a-m6-verify.log` và `wave1a-m6-complete.log` khi thực thi.

M6 `verify` đã trả `VERIFIED_PASS`: 6/6 steps exit0, không advisory/block; full CAM 760/760 trong 1.072,25s, core435/435 trong35,51s, Python110/110. Final `complete` chạy lại đúng các cổng, không bỏ kiểm tra để giảm thời gian.

## Kết quả implementation

- Core dùng cùng frame +X dọc ống, width theo Z, height theo Y. Circle, sharp/rounded Square/Rectangle, Ellipse và Stadium có perimeter/surface/curvature, winding và placement đúng hợp đồng. Stadium bắt buộc W>H, R=H/2; mút giao nhau bị từ chối.
- OCCT tạo hollow solids và lỗ xuyên; trim bằng hai mặt phẳng mút, minX=0. Authored L và bốn end angles giữ riêng với axial placement envelope. STEP nhận đúng hollow profiles/thickness; không nhầm fillet R5 thành Circle; Manual candidates ổn định, trục sai fail closed, solid/L/U/H bị từ chối.
- Raw/Craft paths giữ end-loop identity, scrap-side compensation/lead và microjoint gaps. G3 reconstruct giữ recipe và source assets. M5 có ba lượt disk Save/Open semantic equality và strict G4 consumer.
- Wizard tạo thật năm profiles, Back/Cancel nguyên tử và Undo về pristine empty clean. Viewer dùng actual hollow/miter solids cho part và placed Result. `isProfileSteel` vẫn disabled.
- Desktop chain cuối: Square80 R5 + Z45/30, Ellipse40×20 + Z45/30, Stadium80×40 + Z45/30, rounded Rectangle90×50 R5/t2 STEP có lỗ; Craft Inward, Manual stock/placement và Auto Nest, G3 Save/Open giữ semantic; G4 đọc lại **4 results / 5.398 points / `normalXMax=0`**.

Không có head tilt 5-axis. Các trường legacy chứa chữ Bevel là slope của end-cut plane, không phải hướng mỏ. Đường gia công đã evaluate có normal vuông góc +X. Phạm vi này không nghiệm thu máy thật.

## Visual và desktop QA

Đã mở **19 ảnh actual của binary cuối**, bảy nhóm state dưới `debug_output/wave1a-r52/`; mỗi path/hash nằm trong JSON. App-owned capture dùng QWidget grab + actual OCCT framebuffer; desktop capture dùng helper r52. Hai loại evidence được ghi riêng.

| State / vùng | Approved target → Qt mapping | Kết luận có giới hạn |
| --- | --- | --- |
| Square end page | B02 `square-ends.png`, dialog target (427,210,511,349) → actual (428,210,510,348); sketch trái, length/thickness phải, Left/Right groups, X/Z radio và angles, Back/Next/Cancel → `StandardPartDialog` `profileLength/profileWall/profileEnd*/circleNext` | Controls/layout PASS; X disabled/Z selected, Z45/30 đúng. L200/empty backdrop khác fixture target L100/Circle: full state CONTEXT_MISMATCH |
| Square/Ellipse/Stadium created | B07 `part-context.png` shell → `MainWindow`, `PartsListWidget`, viewer, playback, Results/Log | Ribbon/groups, panels, columns, placement strip giữ hierarchy; actual miter body và hai cutoffs hiện đúng. Geometry khác schematic: full-state CONTEXT_MISMATCH |
| Stadium invalid | B02 Standard profile form → `profileDimension0/1/2`, `circleError` | W=H=80 bị từ chối, R40 locked, lỗi đọc được; không tạo part. Valid W80/H40 tạo/lưu thành công |
| STEP Manual | B02 `import-preview.png`, target/actual dialog (166,30,1034,708); navigation/file list trái, preview phải, extension/options dưới, filename/type/Open/Cancel → `ImportDialog` | Layout/control PASS. Delta trong Plan32: Manual enabled và `<`/`>`; profile steel disabled. Desktop `>` hiển thị inline invalid-axis error; `<` phục hồi preview; Open append/lưu đúng |
| Export form/preview/receipt | G4-EXPORT-R01-P3 `success.png`, centered 820×488; header, preview, receipt, Export/Done/Cancel → `ResultExportDialog` | Controls/layout PASS. All4 receipt dài có scrollbar; actual disk G4 + strict consumer PASS. Reopen qua Files, Build preview, native Save As, Cancel, Done đã thao tác desktop; Cancel giữ preview/no-write |

References B02/B07/G4 được mở cạnh actual, hash manifest/reference trong JSON. Shell có các delta được duyệt trước của Settings/Layers/View/Merge; Wave1A không thiết kế lại shell. Font/raster và equivalent icons là **ACCEPTED_COSMETIC** theo quyết định user 2026-11-12. Không dùng 15/15 integrity hay tests để tuyên bố full visual parity; không che/mask controls hoặc thay baseline. Remnant tiếp tục ngoài viewport như nhãn hiện hành; part miter/end boundaries vẫn thấy được.

Native Computer Use inventory hoạt động nhưng screenshots timeout (`FrameArrived/window capture`) sau retry và một reset; native capture **UNVERIFIED**. Existing helper pin exact r52/PID/foreground/hash/freshness và sampled hit tests đã capture/input được. Native `activate_window` giải quyết một foreground refusal. Không đổi UAC/security/provider. Sau Open, after-frame đầu tới trước async import hoàn tất; fresh inventory + settled capture/receipt xác nhận imported/saved, không replay Open.

Hai Manual desktop process có log OCCT `wglMakeCurrent ... handle is invalid` quanh vòng đời modal. Preview và main imported scene cuối vẫn render/capture được, process đóng bình thường; giữ log/hash trong JSON. Đây là cảnh báo runtime đã quan sát, không tuyên bố renderer không có warning hoặc native screenshot đã hoạt động.

## TDD, root cause và process lifecycle

M1–M5 có RED/GREEN/focused Gate evidence trong `debug_output/wave1a-m*-*`. M6 selector RED rồi **39/39 GREEN**; full Python RED do Windows cp1252, chạy UTF8 đạt 110/110. Full core ban đầu 434/435: codec fixture đổi miter nhưng giữ placement nominal L; sửa fixture span theo actual envelope, giữ production guard, focused GREEN rồi full435 PASS. Desktop driver ban đầu đọc G4 trước queued write; chờ callback bằng bounded event loop, rebuild/capture lại. Trace: [wave1a-debug-W1A-M6.md](../../../debug_output/wave1a-debug-W1A-M6.md). Không nới tolerance/stock guards để vượt test.

Review source nội bộ bằng read-only baseline ZIP comparison, không dùng git/delegation: kiểm normal/winding, authored-L/envelope, lead attachment/scrap side, STEP gate và G3/G4 capture/restore; [inventory hash79files](../../../debug_output/wave1a-r52-source-review.json). Đây là self-review của Codex, không phải reviewer độc lập. CTest Gate là verification riêng.

Inventory trước launch có TubeKit user PID13132, không r52. Bảy groups cuối chạy PIDs6856,14812,13476,9344,11276,9588,14592; năm capture-only tự thoát exit0, hai desktop instances đóng Done/Escape rồi Alt+F4 sau khi project đã lưu. Candidate trước gồm PID14424/368 và năm capture-only cũng đã thoát. Inventory cuối: **0 r52, 0 UI-test processes**; TubeKit PID13132 còn nguyên, không thao tác. [Inventory cuối](../../../debug_output/wave1a-r52-final-processes.json). Không forced kill hoặc xóa dữ liệu.

## Giới hạn còn lại

Wave1B L/U/H và profile steel vẫn khóa. Arbitrary CAD/STEP variants, advanced Nest/collision/common-line, picked tools và Part Correction producers giữ các cổng riêng hiện hành. Native OEM numeric parity, full same-fixture workspace parity và Machine/hardware acceptance không được suy ra từ Wave1A. Native Save As đã kiểm Cancel; disk G3/G4 write/read được chứng minh qua production adapter/Qt driver và tests, không gán là thao tác nhập filename desktop. Candidate hash D68B… được giữ nguyên evidence, không dùng làm binary cuối.
