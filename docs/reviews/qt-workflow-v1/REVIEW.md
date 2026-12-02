# Qt R40 — Basic UI/workflow review

Plan22 đạt **SUPPORTED_SCOPE_CLOSED** cho luồng UI cơ bản có capability được công bố. Đây là bản Qt sửa trực tiếp trong project, được kiểm tra cạnh selected approved TubeKit; approval design vẫn do [registry](../../APPROVALS.md) quản lý.

- [Mở review tương tác: approved ↔ actual Qt](REVIEW.html).
- [Evidence/hash và 93 capture](EVIDENCE.json).
- [Chuỗi desktop thật trên binary cuối](FINAL-DESKTOP.md).
- [Coverage 60 functions, 17 SL states, A01–A24](COVERAGE-FINAL.md).
- [Inline code review](CODE-REVIEW.md) · [Findings/giới hạn](FINDINGS.md).

Binary: [laser-tube-cam-ui-r40.exe](../../../out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r40.exe), windows-cam Debug, Machine OFF, OCCT ON. SHA256:

```text
e90c55ea2f2c93a28a136dd2d911992dfc26cfee3e6b15c312bcba55ca599948
```

Các sửa đổi trong Plan22 giữ shell đã duyệt, bổ sung/correct các menu và dialog Create/Import/Layers/basic Craft, nối transaction theo current source, shared stock và result-owned identity. Manual Sort dùng click contour và Finish/Cancel ngay trong workspace; ordinal review có Play/Pause/speed/seek/Stop riêng. Export preview lấy accounting/order và Craft provenance của result. Dirty Open ghim snapshot đích trước Save để tránh mở nhầm bản vừa lưu.

Các lỗi QA cuối đã được sửa: Compensation dùng đúng layout B07, Sort menu đủ header/Close và nhận click chuột vào Manual, clean project hiện đúng trạng thái session. Test timer được sửa để quan sát event thực thay vì giả định số tick trong khoảng chờ; product timer không thay đổi vì sửa test này. Xem [finding có lịch sử RED và recapture](T12-FINDINGS.md).

| Milestone | Kết quả có bằng chứng |
|---|---|
| M1 — T01–T03 | Preflight, 10 baselines, 60 function IDs, 17 SL states và A01–A24 có mapping/owner; giữ nguyên approved bytes. |
| M2 — T04–T07 | Shell/Create/Import/Layers/basic Craft controls và bounded intent/transaction được kiểm. T05–T07 desktop receipts giữ hash riêng, bổ sung final normalized captures/tests. |
| M3 — T08–T11 | Chuỗi thật Create A/B → Assign/Craft → shared Nest → placement Move/Close → Manual Finish/Cancel → review → Export preview → snapshot → demand stale → blocked actions → dirty New/Open restore chạy liên tục trên final hash. |
| M4 — T12 | Full CTest 289/289, helper 51/51, 10 baseline integrity PASS; 93 normalized PNG/comparison đã inspect, 73 desktop PNG đã inspect; process QA đã đóng và kiểm tra thoát. |

Final6 logs là run cuối đã kiểm trong chặng này; không đổi binary sau khi pin hash. 40 matrix + 53 supplemental capture cùng client1366×768/DPR1; 87 regional comparisons VERIFIED và 6 unavailable destinations UI_DESTINATION_VERIFIED. Các destination này không chứng minh capability producer. Desktop GDI main outer1382×744 có native frame là evidence thao tác riêng, không gán thành client1366×768.

| Gate | Kết luận |
|---|---|
| Supported behavior/transactions | BOUNDED_VERIFIED; Cancel/no-op/context/revision/stale/identity có tests, chuỗi cuối có desktop receipts. |
| Regional controls/layout | VERIFIED trong scope triển khai; sáu destination capability được ghi riêng. |
| Font/icon tương đương | ACCEPTED_COSMETIC theo quyết định user; clipping/missing controls không được miễn trừ. |
| Baseline integrity | PASS, 10 selected baseline không đổi. |
| Full workspace giống toàn màn | CONTEXT_MISMATCH: schematic/real geometry và fixture/context chưa đồng nhất hoàn toàn. |
| Native screenshots | UNVERIFIED; GDI capture/input đã hoạt động, không kết luận native timeout đã sửa. |
| Production geometry, disk project/LTCP, full V1 | OPEN; xem từng capability/owner trong coverage. |

Process QA19684 đóng bằng Alt+F4 từ project sạch; delayed process inventory và native window inventory đều không còn R40. TubeKit19852 của user giữ nguyên. Snapshot chỉ nằm trong session và không còn sau khi process thoát; không có file project/export production được ghi ra disk.

Milestone tiếp theo đề xuất là khảo sát nguồn Reports rồi dựng HTML review/contract riêng. Reports chưa có selected approval; advanced authoring/Craft và các engine/format gates tiếp tục có scope riêng, không suy ra đã được duyệt từ Plan22.
