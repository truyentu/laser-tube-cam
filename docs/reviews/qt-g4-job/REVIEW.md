# G4 — Qt R44 implementation review

Updated: **2026-11-14, Asia/Bangkok**. **T11–T12 / M5 GREEN trong supported scope;
G4 engineering VERIFIED, implementation REVIEW_READY.** Chưa ghi nhận user
nghiệm thu implementation. [Mở ảnh đối chiếu](REVIEW.html),
[Visual QA](VISUAL-QA.md), [Desktop QA](DESKTOP.md),
[inline review](CODE-REVIEW.md), [hash/evidence](EVIDENCE.json).

## Kết quả trên project thật

- Craft Apply sinh validated paths rồi commit intent/cache một lần. Cancel,
  invalid, no-op, stale/late operation giữ transaction/revision semantics.
- Current / Checked / All Export dùng cùng staged flow. Preview không ghi file;
  Export .ltcp… mở native Save As, ghi atomic và trả receipt path/bytes thực.
  Done/Cancel chỉ đóng. Không implicit Apply/Nest/Sort/legacy Generate.
- Typed per-job validation kiểm nguồn, normal/analytic curve/layer/provenance,
  order/placements/repeats, bounds và resource limits trước write. Không bật
  output bằng caller boolean; legacy experimental/production guard vẫn giữ.
- File Export, ribbon Files và Results dùng binding đã duyệt. Context đổi phải
  reopen; busy khóa exits; destination/overwrite Cancel không ghi; active editable
  project và alias bị từ chối. Success/failure không acknowledge project Save.

Binary: `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r44.exe`, Debug,
Machine OFF / OCCT ON, SHA256
`6E1ED6D98838CB7290AC5FB34F19553BF8E3728EF3F4E667FC571CDA0DAF9869`.
R42/R43 được giữ nguyên. Hash `8EEC…E980` và bộ ảnh c01 là phiên bản trước lần
sửa explanatory copy Craft cuối; không dùng làm binary/visual authority hiện tại.

## Verification và phạm vi bằng chứng

| Kiểm tra | Kết quả / giới hạn |
| --- | --- |
| Build | All-target build exit0; lần build cuối đổi explanatory copy Craft, product/layer targets exit0 |
| Regression | 634/634 CTest trước lần copy-only cuối; 96/96 affected Craft/Export/Layer checks sau lần đó; resume Export 22/22 PASS. Các tập overlap, không cộng tổng |
| Helpers / baselines | 55/55 desktop pure tests; Node25 PASS/2 SKIP;12/12 selected approved packages verify PASS |
| Real-source engine trên hash cuối | Reconstruct portable sources + actual transformed DXF; Assign, Craft/no-op, manual/length-Nest, Sort;3 actual exports→strict read-back→consumer; All8 Results/7 sources/6220 points, repeats2, STEP, nonsquare Rectangle và analytic arcs |
| Desktop trên hash cuối | Current1 / Checked1 / All2 Results ghi/read-back thật; native destination Cancel, overwrite No→Cancel, unchanged output hash; Craft0→1, dirty, stale preview/export rejection; saved QA fixture và đóng app bình thường |
| Visual | Đã mở9 cặp native-size modal cạnh exact approved P3; controls/layout/state PASS trong scope. Receipt dài có scrollbar trong48px, desktop đã cuộn đọc byte count |

Logs, exact files/hashes và coverage REQUIRED rows nằm trong EVIDENCE.json.
Engine fixture gọi controller/producer thật bằng opt-in app-owned diagnostic;
không mô tả những calls đó là thao tác chuột desktop. Desktop fixture được tạo và
Save trước input, rồi người kiểm thực hiện guarded Pillow/GDI inputs.

## Những giới hạn vẫn giữ

- Full workspace/CAD fixture **CONTEXT_MISMATCH**;9 modal comparisons không cấp
  full-workspace parity. Font/equivalent icons **ACCEPTED_COSMETIC** theo user rule.
- Native CUA vẫn **UNVERIFIED** (`kernel assets`, os error3); Pillow/GDI hoạt động
  với exact R44. Không đổi security/provider/installed skills.
- Picked contour start/joint, physical layer/Craft viewport overlay, advanced
  authoring, unsupported recipes/CAD, geometric/collision Nest, Y/Face Sort,
  timed simulation, Reports output/pricing vẫn là gaps riêng.
- Machine-neutral cam-job1.0 đã verified trong required G4 matrix; không là
  EPF/EEDF compatibility, downstream Machine support, G-code hoặc hardware acceptance.
  Full R5/product acceptance còn OPEN theo capability ledger.

Không agents, worktree, commit, install, deletion/cleanup hoặc sửa approved bytes.
Final inventory: không còn Qt QA/build/test process; user TubeKit PID19852 giữ
nguyên. Bước tiếp theo trong track này là user review implementation qua REVIEW.html;
không tự mở milestone mới ngoài scope.
