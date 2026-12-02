# Settings/Layers V1 contract self-review

2026-11-10. Review inline, không dùng agents. [Contract](../../spec-tubekit-settings-layers-v1.md), [structured contract](../../contracts/tubekit-settings-layers-v1.json), [verification](VERIFICATION.json), [input pins](INPUT-PINS.json).

User đã chọn8layers; exact new UI/functions chưa được duyệt. Current task là hoàn thiện working contract trước HTML, không implementation. Giữ project-local spec location theo workflow hiện có.

| Check | Kết quả của tự review nội dung |
| --- | --- |
| Identity/ownership |8stable IDs, two protected fallback roles, view swatch/draft tách project data; same local contourID ở hai parts không cùng identity |
| Import ambiguity | Đã ghi precedence: structural mixed-segment/target-ID guards trước; OFF→allL1; ON→explicit mapping rồi recognized default; unknown source key cần acknowledgment |
| Revision/atomicity | Chọn một aggregate Craft revision; metadata không stale; suggestions có conservative stale; mỗi part chỉ bump1lần trong catalogue transaction; giữ locked rows/order |
| Fallback/capability | Không dùng legacy numeric defaults. Unset khác0ms; Engrave no-pierce; incomplete valid suggestions vẫn Save được nhưng preview unavailable |
| Existing code gap | Toolpath power còn W/% ambiguity; adapter phải xác minh W trước preview fresh. Field tồn tại không chứng minh override được consume |
| Approval/source boundary | Cardinality là user choice; target rules còn PROPOSED. Source/native gaps và technical G0/normal/arc giữ riêng; B0710→8palette là deliberate delta |
| Scope |4function contracts/24planned acceptance scenarios; chưa tạo HTML/screenshots/registry IDs/product code; future I/O và topology-transfer vẫn là gates rõ |
| Placeholder scan | Không có TBD/TODO hoặc rule chốt để trống. OPEN chỉ là native evidence/technical dependencies đã nêu cụ thể |

Các check trên là spec self-review, không phải24behavior tests đã chạy. Machine-readable verification kiểm local links, IDs, hash inventory/source pins và selected baseline manifests; không chứng minh product behavior. Source dossier `VERIFICATION.json` ngày22:11 là historical report có pins của checkpoint lúc đó; việc update mutable plan/CURRENT/status ở lượt này không sửa report cũ. Báo cáo contract mới ghim bytes hiện hành riêng.

Không có TubeKit inventory/capture/input hoặc image inspection mới trong lượt contract. Không chạy build/tests sản phẩm. Git không có trên PATH trong kiểm tra phiên này; không commit. Không install hoặc đổi global/provider/security/credentials.

Next: user xem working contract, rồi Task3 mutable HTML + visual QA; exact review/approval theo Inspire registry workflow sau đó. Không tạo approval decision cho toàn contract chỉ từ lựa chọn8layers.
