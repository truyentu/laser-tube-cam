# Technical authority — read-only excerpts

Original contract: `docs/reviews/qt-g4-job/G4-DRAFT.md`

SHA256: `331a30d05ac25bf85b6438a188f43111432b4d598395e177fada8ba2c1a6a911`. Original bytes unchanged.

## G4 contract §8

## 8. Qt UI/workflow và nghiệm thu

Baseline là exact B06/B07/B03/Settings packages trong registry, không phải R43
screenshots hay HTML mới chưa duyệt. R43 là implementation starting point.
Giữ shell, groups, panels, scope selector, filename, staged preview, Cancel/Close.
Delta đề xuất: preview hợp lệ có action **Export .ltcp…** mở destination chooser,
receipt success/error; notice ghi machine-neutral, không nói “No file written”
sau success. Done chỉ đóng review. Không thêm Prepare toolbar hay workflow tự động.
Map exact controls/states trong `UI-DELTA.md` trước sửa `src/ui/`.

Nếu selected approved target chỉ có summary/no-write và không bao hàm action ghi
file mới này, cần review delta UI đó trước binding. Không dùng engineering G4
approval để tự thay approved UI bytes. Route File/ribbon/context tới cùng export
flow; legacy G-code không còn là primary CAM Export.

Đóng G4 cần tất cả: contract/required matrix được duyệt; meaningful geometry/
Craft/normal/arc tests; actual consumer offset-once; strict codec + atomic failure;
Qt Apply/Current/Checked/All/Cancel/stale/errors trên exact binary cuối; actual
và exact approved images cùng fixture/context; baseline integrity; inventory và
cleanup. Context mismatch ghi riêng, không PASS toàn màn. Fonts/equivalent icons
ACCEPTED_COSMETIC; thiếu control/clipping/sai state/workflow phải sửa.


## Technical decision

Original: `docs/decisions/2026-11-14-qt-g4-job.md`; SHA256 `79badcbbe7781bc442bdd6bd5c1e47cafa50f49c88f301c018365d2fd6aa7742`.

> This is technical design approval, not producer/test/visual/implementation acceptance. Section 8 requires exact approved-baseline UI delta mapping and review before any new Export write control is bound.

This excerpt is context, not a new approval. Existing technical scope remains approved; the nine-state/five-function UI delta still requires review.
