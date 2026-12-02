# Spec: Workflow UX — thao tác thực tế cho user

**Trạng thái:** Cập nhật theo ADR-003 (2026-07-31) — bỏ auto-first, theo thủ công như TubeKit
**Cơ sở:** Manual TubeKit (mục 1.2 workflow + 2.x thao tác chi tiết)
**Mục đích:** Thiết kế trải nghiệm thao tác cho user project mình, so sánh với TubeKit thực tế.

> **⚠️ ĐÍNH CHÍNH theo ADR-003:** Bản draft đầu đề xuất "auto-first" (import→auto ra G-code). Đã BỎ. Chốt:
> 1. **KHÔNG auto-pipeline** — thủ công từng bước như TubeKit (user bấm nút cho mỗi công nghệ).
> 2. **Output chính = `.ltcp`** (file trung gian), KHÔNG phải G-code — giống TubeKit xuất .epf.
> 3. **Option B:** CAM tạm giữ Kinematics+PostProcess để PREVIEW/TEST G-code nội bộ (vì chưa có Machine software), nhưng output chính thức là `.ltcp`.
>
> Các mục 2, 5 dưới đây (viết theo auto-first cũ) giữ lại để tham chiếu lịch sử; hướng chốt là **mục 7 (mới)** ở cuối.

---

## 1. Workflow thao tác THỰC TẾ của TubeKit (từ manual)

Trích chính xác các thao tác user phải làm (manual mục 1.2.1 → 1.2.6):

### Bước 1 — Thêm part (1.2.1)
- Click nút "+" trên sidebar part → dropdown → `<从文件添加>` (từ file)
- Chọn file STEP/stp → kiểm tham số + preview → click `<打开>` (mở)
- Thép hình (角钢/槽钢/工字钢) phải tick `<片钢/型钢>` khi import
→ **Thao tác: 3-4 click + chọn file.**

### Bước 2 — Sửa part (1.2.2)
- Xoay tiết diện (旋转截面), sửa vector đường viền, chia đường cong, vẽ đường bao
→ **Tùy chọn** — chỉ khi cần. Nhiều part bỏ qua bước này.

### Bước 3 — Đặt công nghệ (1.2.3)
- Với đồ họa: thêm 引线(lead), 补偿(compensate), 微连(microjoint)
- Đặc biệt: 焊缝补偿(weld), 相贯孔(intersect hole)
- Ví dụ manual: "ống tròn thêm lead, ống vuông thêm weld compensation"
→ **Thao tác: chọn contour → bấm nút ribbon tương ứng → set param → apply. TỪNG loại công nghệ 1 lần bấm.**

### Bước 4 — Nesting (1.2.4)
- Click part thumbnail → **đặt số lượng** cho mỗi part
- Click nút nest → set tham số auto nesting → bắt đầu
- Kết quả hiện panel dưới: số part / số lần gia công / tỉ lệ tận dụng
→ **Thao tác: set quantity từng part + 1 lần bấm nest.**

### Bước 5 — Sort (1.2.5)
- Click nút sort → chọn auto (theo Y / theo mặt) hoặc manual
→ **1 lần bấm (auto) hoặc click từng hình (manual).**

### Bước 6 — Export (1.2.6)
- Click nút export góc phải → chọn folder → lưu .epf
- Hoặc "导出加工任务包" gộp tất cả vào 1 .epf
→ **2-3 click.**

**Tổng kết TubeKit:** workflow **tuyến tính, thủ công**. User chủ động bấm từng bước theo thứ tự. Không tự động — mỗi công nghệ (lead/comp/micro) phải user bấm áp. Ribbon = ánh xạ 1:1 các bước này.

---

## 2. Workflow project mình — lợi thế auto-pipeline

Project mình có **PipelineRunner chạy tự động 8 stage** (khác TubeKit bấm tay). Đề xuất workflow **"auto-first, refine-on-demand"**:

```
① INPUT     Import STEP / Vẽ part (Phase E) / Import DXF
                   │ (chọn nguồn → TubeDocument)
                   ▼
② AUTO      PipelineRunner chạy TỰ ĐỘNG 8 stage với defaults
            → hiện ngay: 3D preview + G-code + nesting result
                   ▼
③ REFINE    (tùy chọn) tinh chỉnh — rebuildFrom(dirty stage):
            đổi start/lead/compensate/microjoint/sort per-feature
                   ▼
④ SIMULATE  mô phỏng cắt (AnimationController) — verify
                   ▼
⑤ EXPORT    G-code (.ngc) / .ltcp
```

---

## 3. So sánh trực tiếp

| Bước | TubeKit (thủ công) | Project mình (auto-first) |
|------|-------------------|---------------------------|
| Thêm part | 3-4 click + file | Giống (import) hoặc vẽ (Phase E) |
| Sửa part | thao tác tay | Giống — tùy chọn |
| **Đặt công nghệ** | **bấm TỪNG nút** (lead/comp/micro riêng) | **tự động áp defaults** → user chỉ sửa nếu cần |
| **Thấy G-code** | sau khi bấm đủ các bước | **NGAY sau import** |
| Nesting | bước bắt buộc | tùy chọn (1 part cũng ra G-code) |
| Sort | 1 bấm | tự động (ordering stage) |
| Export | 2-3 click | 1-2 click |

**Điểm mạnh mình:** nhanh — import là ra kết quả. **Điểm mạnh TubeKit:** kiểm soát chi tiết từng bước, defaults không quan trọng.

---

## 4. Rủi ro của auto-first (cần xử lý)

1. **Defaults phải tốt.** Nếu auto-craft (lead/comp/micro mặc định) kém → user sửa lại hết → mất lợi thế. Cần bộ default hợp lý theo profile/material.
2. **Override per-feature.** TubeKit cho chọn từng contour đặt công nghệ riêng. Auto-pipeline mình cần UI override per-feature (đã có `featureOverrides` trong TubeDocument) — nếu thiếu thì kém linh hoạt hơn TubeKit.
3. **Ribbon vẫn cần** — vai trò khác: TubeKit dùng để "làm", mình dùng để "SỬA cái đã auto" ở bước ③ REFINE. Ribbon clone TubeKit là đúng, chỉ khác ngữ nghĩa.
4. **Auto rebuild không gây rối** — mỗi lần user đổi param, `rebuildFrom(stage)` chỉ chạy lại phần dirty (đã có dirty-tracking). Cần feedback rõ "đang rebuild".

---

## 5. Đề xuất chốt

**Workflow = "auto-first, refine-on-demand":**
- Import/vẽ → auto ra G-code ngay (tận dụng PipelineRunner)
- Ribbon TubeKit-style để tinh chỉnh khi cần (giữ kiểm soát)
- Nesting/Sort tùy chọn, không bắt buộc
- Per-feature override qua right-click contour → panel param (như TubeKit)

**Khác biệt cốt lõi với TubeKit:** TubeKit "manual step-by-step", mình "auto + refine". Đây là lợi thế tận dụng auto-pipeline sẵn có, nhưng phải đầu tư **defaults tốt + override per-feature** để không kém linh hoạt.

---

## 6. Việc cần làm khi triển khai UI (checklist) — BẢN CŨ (auto-first, đã bỏ)
> Giữ để tham chiếu lịch sử. Hướng chốt xem mục 7.
- [ ] ~~Import/vẽ → trigger auto pipeline → hiện preview+G-code ngay~~
- [ ] ~~Bộ defaults craft hợp lý~~ (vẫn cần defaults, nhưng không auto-áp)
- [ ] Right-click contour → override per-feature (dùng featureOverrides) — GIỮ
- [ ] ~~Ribbon nút craft = sửa cái đã auto~~ → ribbon để LÀM (thủ công)
- [ ] ~~Feedback "đang rebuild" khi đổi param~~
- [ ] Nesting/Sort là bước tùy chọn — GIỮ
- [ ] ~~Export G-code / .ltcp~~ → Export .ltcp chính, G-code preview

---

## 7. HƯỚNG CHỐT (theo ADR-003) — thủ công như TubeKit

### 7.1 Workflow thủ công (bám manual TubeKit)
```
① INPUT     Import STEP / Vẽ part (Phase E) / Import DXF
                   │  (chọn nguồn → TubeDocument, hiện 3D)
                   ▼
② CRAFT     User bấm TỪNG nút ribbon (KHÔNG auto):
            - chọn contour → Start point → set → apply
            - chọn contour → Lead → set → apply
            - Compensate / Microjoint / Reverse ... (mỗi cái 1 thao tác)
            (giống TubeKit mục 2.3 — thủ công, per-feature)
                   ▼
③ NESTING   (tùy chọn) set quantity → bấm nest → xem tỉ lệ tận dụng
                   ▼
④ SORT      bấm sort (auto theo Y/mặt) / manual click
                   ▼
⑤ SIMULATE  (tùy chọn) mô phỏng cắt — verify
                   ▼
⑥ EXPORT    Export .ltcp (CHÍNH)  |  Export G-code (preview/test nội bộ)
```

### 7.2 Nguyên tắc chốt
- **KHÔNG auto-pipeline.** User chủ động bấm từng bước như TubeKit. Bỏ `autoGenerateEnabled_`.
- **Ribbon = để LÀM** (áp công nghệ), KHÔNG phải "sửa cái đã auto".
- **Output chính = `.ltcp`** (file trung gian, đúng mô hình TubeKit→TubeHMI).
- **G-code = preview/test nội bộ** (Option B) — vì chưa có Machine software; khi có thì chuyển hẳn sang đó.
- **Per-feature** vẫn qua right-click contour → panel param (như TubeKit).

### 7.3 Vì sao bỏ auto (nhận định)
- TubeKit không auto-pipeline → clone TubeKit thì theo thủ công cho nhất quán trải nghiệm.
- Thủ công cho user **kiểm soát chính xác** từng công nghệ per-feature — điểm mạnh của TubeKit.
- Auto-pipeline (đã có trong code qua `PipelineRunner.rebuildFrom`) VẪN dùng nội bộ để rebuild khi user đổi param — nhưng KHÔNG tự chạy hết sau import. Tức: cơ chế rebuild dirty-stage giữ lại, chỉ bỏ "tự động chạy toàn bộ + tự sinh G-code".

### 7.4 Checklist UI (bản chốt)
- [ ] Import/vẽ → hiện 3D, KHÔNG tự chạy craft
- [ ] Ribbon: mỗi nút craft = chọn contour + áp công nghệ thủ công
- [ ] Right-click contour → override per-feature (featureOverrides)
- [ ] Nesting/Sort = nút bấm tùy chọn
- [ ] Simulate = nút tùy chọn
- [ ] Export .ltcp (chính) + Export G-code (preview)
- [ ] Defaults craft có sẵn nhưng user chủ động áp (không tự áp)
