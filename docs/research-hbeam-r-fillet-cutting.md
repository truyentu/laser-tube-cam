# Research: Cắt Laser Thép Hình H-Beam / I-Beam Qua Vùng Góc Lượn Chân Cánh (`R` Fillet)

> Ngày khảo sát: 2026-12-03 · Phạm vi: So sánh thực tế công nghiệp (Bochu `TubesT-H` / `TubePro` / `FSCUT9200`, Raytools `TubeKit`, Voortman `V845`, Weihong `FA30A`) với kiến trúc CAM 4 trục hiện hành (`ADR-001`).

## 1. Bản chất hình học & vật lý tại vùng `R` (Root Fillet) trên H-Beam / I-Beam

Khác với ống tròn hay ống hộp vuông/chữ nhật (một vỏ khép kín có bề dày thành đồng nhất, mỏ cắt xoay liên tục qua góc bo ngoài `R`), thép hình **H-beam / I-beam / T-steel** là tiết diện hở phân nhánh chữ T:
- **2 cánh (Flanges):** bề dày $t_f$, chiều rộng $W$.
- **1 bụng (Web):** bề dày $t_w$ (thường mỏng hơn $t_f$).
- **4 góc lượn trong chân cánh (`R` / Root Fillet):** vùng chuyển tiếp cong tại giao điểm giữa bụng và mặt trong của cánh (tạo nên kích thước chuẩn $k$-dimension trong tiêu chuẩn thép cán nóng).
- Tại vùng tâm cánh $z \in \left[-\frac{t_w}{2} - R,\; +\frac{t_w}{2} + R\right]$, chiều dày kim loại theo phương vuông góc mặt ngoài cánh tăng đột biến từ $t_f$ lên tới $t_f + R$ (thường gấp $2\times\text{–}3\times$, ví dụ H120×120×8 có $t_f = 8\text{ mm}, R \approx 8\text{–}10\text{ mm} \Rightarrow t_f + R \approx 16\text{–}18\text{ mm}$).

## 2. Cơ chế hình học thật sự của đầu cắt thẳng đứng 4 trục (`XYZA`) tại vùng `R`

> **Đính chính quan trọng sau khi trích dày frame `0.4s`:** Với đầu cắt thẳng đứng 4 trục (như trong **Video 2 `g1iM1TdL6NE`** — mâm cặp xoay + đầu thẳng đứng cố định), mỏ cắt **CÓ THỂ** đi tiếp từ bụng phẳng leo vào cung lượn `R` mà **không cần nghiêng 5 trục**!

1. **Khi mâm cặp xoay `A = 90°` đưa bản bụng `Web` nằm ngang (`|___|`), tia laser chiếu thẳng đứng theo phương `Z` (song song mặt trong của 2 cánh):**
   - Bản cánh rộng $W = 120\text{ mm}$ chỉ nằm ở $|y| \in [H/2 - t_f,\; H/2]$.
   - Toàn bộ **vùng góc lượn `R` nằm ở $|y| \in [H/2 - t_f - R,\; H/2 - t_f]$** — phía dưới tia thẳng đứng theo phương `Z` ở vùng này **chỉ là chiều dày bụng cộng hai cung lượn `R`** ($t(y) = t_w + 2\bigl(R - \sqrt{R^2 - \Delta y^2}\bigr)$), hoàn toàn **không đi qua bề rộng cánh $120\text{ mm}$**!
   - Ví dụ với $t_w = 6\text{ mm}, R = 10\text{ mm}$: đi sâu `50%` vào cung `R` bề dày theo phương thẳng đứng mới là `8.7 mm`; đi sâu `75%` vào cung `R` (cách vách trong cánh `2.5 mm` — đúng khoảng an toàn để đầu bép côn `Ø5 mm` không chạm vách cánh) bề dày mới là `12.8 mm`.
   - Do đó, **ngay trên máy 4 trục đầu thẳng đứng**, đường cắt bụng không dừng cụt ở điểm tiếp tuyến phẳng $y = \pm(H/2 - t_f - R)$ mà **tiếp tục leo theo cung `R` (nâng dần trục `Z` bám cao độ mặt cong `R` / định cao)** tới sát ngưỡng chống va chạm vách trong cánh!
2. **Khi mâm cặp xoay về `A = 0° / 180°` đưa bản cánh `Flange` nằm ngang:**
   - Cùng đầu cắt thẳng đứng đó chạy ngang mặt ngoài cánh, chuyển sang **Layer 2 (`Process Differentiation` — tốc độ chậm / công suất cao)** tại dải trung tâm đè lên bụng + 2 góc `R`, bắn xuyên thẳng qua chiều dày $t_f + R$ xuống **giao cắt trùng khít với đường cắt đã leo sẵn vào cung `R` từ phía bụng**.

## 3. Tại sao code hiện tại (`OcctPartBuilder.cpp`) lại bỏ trống hoàn toàn đoạn `R`?

Kiểm tra trực tiếp `src/geometry/occt/OcctPartBuilder.cpp` (`L1085–1139`) cho thấy nguyên nhân chính xác 100%:
- Ở dòng `1086`: `if (surf.GetType() != GeomAbs_Plane) continue;` — bộ trích xuất biên dạng hở chỉ nhận diện mặt phẳng (`GeomAbs_Plane`), **bỏ qua hoàn toàn 4 mặt trụ góc lượn `R` (`GeomAbs_Cylinder`)** của dầm H!
- Ở dòng `1127–1130`: `if (mold == CamFace::Web) { interval.first += cp.cornerRadiusMm; interval.second -= cp.cornerRadiusMm; }` — đường cắt `Web` bị cắt cụt mất `R` mm ở cả hai đầu, dừng tại $y = \pm(H/2 - t_f - R)$ thay vì nối tiếp qua mặt trụ góc `R` (`GeomAbs_Cylinder`) tiến sát mặt trong cánh $y = \pm(H/2 - t_f - c_{\text{clearance}})$ (dù `camOpenFaceInterval` trong `src/core/cam_surface.cpp:174` vốn đã khai báo dải `Web` trải tới tận $h - 2\cdot\text{wallMm}$!).

## 4. Phân tích thực chứng Frame-by-Frame từ 2 Video Công Nghiệp (Đã kiểm chứng lại bằng frame `0.4s`)

### Video 2: `https://www.youtube.com/shorts/g1iM1TdL6NE` (*TOPTEK — Máy cắt ống/thép hình 4 trục mâm cặp xoay + Đầu cắt THẲNG ĐỨNG cố định*, `16.62 s`)
- **Đính chính cơ cấu đầu cắt (`d_4.2s`, `d_5.1s`, `d_13.5s`, `d_14.0s`):**
  - Đây là **đầu cắt laser thẳng đứng cố định 4 trục 100% (`XYZA`, không hề có trục nghiêng 5 trục)**! Cảm giác nghiêng ở `4.7s`–`6.6s` hoàn toàn do người quay cầm nghiêng điện thoại `~15°` (trục mỏ cắt luôn song song tuyệt đối `0°` với khe vách tôn máy và tem cảnh báo vàng phía sau trong mọi frame).
- **Màn hình phần mềm CAM Bochu `TubePro` quay trực tiếp ở `3.0s → 3.8s` (`d_3.0s.png`, `d_3.4s.png`, `d_3.8s.png`):**
  1. **Thứ tự đánh số đường cắt hiển thị ngay trên màn hình CAM (`d_3.0s.png`, `d_3.8s.png`):**
     - Chi tiết 1 (ngoài cùng đầu tự do): **`#1`** cắt sửa mép đầu tự do → **`#2, #3, #4, #5, #7, #8`** cắt toàn bộ lỗ tròn trên cánh dưới, lỗ lớn trên bụng, rãnh slot trên cánh trên → **`#6` / đường chia giữa P1–P2** cắt đứt rời P1.
     - Chi tiết 2 tiếp theo: cắt toàn bộ lỗ **`#9 .. #16`** trước → cuối cùng **`#17`** (`d_3.8s.png`) mới cắt đứt rời P2!
  2. **Đường chạy dao qua góc `R` và phân tầng màu Layer ngay trên màn hình CAM (`d_3.0s.png`, `d_3.4s.png`, `d_3.8s.png`):**
     - Trên **2 mặt ngoài cánh (`Flanges`)**: hai bên cánh mỏng vẽ màu **Xanh lá (Layer 1 — cắt mỏng nhanh)**; **đúng đoạn tâm đè lên bụng + góc `R` đổi sang màu Xanh ngọc / Xanh dương (`Process Differentiation` Layer 2 — cắt dày chậm/công suất cao)**!
     - Trên **lòng bụng (`Web`, `d_3.8s.png`)**: đường toolpath màu xanh **KHÔNG bị đứt trống ở góc `R`** như ảnh lỗi của chúng ta mà **kéo tiếp leo dọc theo cung cong góc `R` ở cả hai đầu bụng** tiến sát vách trong cánh!
- **Diễn biến cắt thực tế trên kim loại (`4.2s → 16.0s`):**
  1. **`4.2s → 5.1s` (`d_4.2s`, `f03_4.7s`, `d_5.1s`):** Cắt mép đầu tự do — nhìn rõ ở `d_4.2s` rãnh cắt trên bụng đã leo vòng theo cung `R` từ trước; khi đầu thẳng đứng chạy ngang cánh trên đi vào đoạn tâm (`5.1s`), chùm tia lửa phóng thẳng xuyên qua toàn bộ chiều dày $t_f + R$ xuống khe bụng.
  2. **`5.6s → 12.6s` (`d_5.6s`..`f07_12.6s`):** Cắt toàn bộ lỗ cánh dưới, xoay `90°` cắt lỗ bụng, xoay cắt 4 lỗ cánh trên trong khi đầu phía mâm cặp vẫn nguyên khối 100%.
  3. **`13.0s → 14.6s` (`d_13.0s`, `d_13.5s`, `d_14.0s`, `f08_14.6s`):** Cắt đứt đầu liền mâm cặp cuối cùng — ở `13.0s` thấy rõ **bụng `Web` (kèm 2 đầu leo vào cung `R`) và cánh dưới đã được cắt trước**, chỉ còn cánh trên giữ chi tiết; từ `13.0s → 14.6s` đầu thẳng đứng cắt ngang cánh trên (bùng tia lửa trắng rực ở `13.5s` khi xuyên qua đoạn tâm dày Layer 2 trên đỉnh `R` + bụng) rồi sản phẩm mới đứt rời.
  4. **`16.0s` (`f09_16.0s`):** Mặt cắt chữ `T` thành phẩm phẳng lì, thấy rõ dải vân cắt dày ở tâm cánh xuyên suốt $t_f + R$ khớp liền khối với rãnh cắt bụng + góc `R`.

### Video 1: `https://www.youtube.com/shorts/LnQbgKAT20k` (*SteelForge Global — Máy cổng trục MAISEN + Đầu BOCHU*, `11.72 s`)
- **Nửa đầu (`1.9s → 6.1s`, `f02`–`f05`, `d_5.5s`):** Đầu cắt `BOCHU` giữ **thẳng đứng hoàn toàn (`0°`)** thò xuống rãnh giữa 2 cánh cắt ngang bản bụng `Web` từ sát chân `R` cánh sau tới sát chân `R` cánh trước (dừng ở ngưỡng an toàn chụp sứ không chạm vách cánh).
- **Chuyển cảnh `6.5s → 11.3s` (`d_6.5s`, `d_7.0s`, `f06`–`f09`):** Ở giây `6.5s` (`d_6.5s.png`), cổ đầu `BOCHU` có nghiêng góc ~`30°` nhưng mục đích riêng của cảnh sau là **cắt vát mép hàn chữ V (`V-bevel`)** dọc cánh trên (sau khi bụng dưới đã cắt đứt trước), chứ ở nguyên công cắt thẳng bản bụng (`1.9s`–`6.1s`) vẫn hoàn toàn dùng **đầu thẳng đứng `0°`**.

## 5. Đối chiếu trực tiếp với mã nguồn `laser_asking` & Giải pháp `r71` (Chuẩn 4 trục 100%)

| Hạng mục | Trạng thái hiện tại trong code | Giải pháp chuẩn 4 trục khớp Video 2 (`TubePro` / `TubeKit`) |
| --- | --- | --- |
| Đường cắt ở góc lượn `R` (`OcctPartBuilder.cpp:1086,1128`) | Bỏ qua mặt trụ `GeomAbs_Cylinder` của góc `R`, cắt cụt đường `Web` dừng ở $y = \pm(H/2 - t_f - R)$ gây hở trống đoạn `R` trên 3D viewport | Cho phép chuỗi biên dạng cắt đứt `CamFace::Web` nhận cả cạnh cắt trên mặt trụ góc lượn `R` (`GeomAbs_Cylinder`, chiếu theo phương thẳng đứng `n = (0,0,+1)` của `Web` và nâng cao độ bám mặt cong `R` tới giới hạn an toàn chống va chạm đầu cắt với vách trong cánh), xóa bỏ khoảng trống vô lý ở góc `R`! |
| Tách vùng dày chân `R` trên cánh sang Layer 2 (`Process Differentiation`) | Đã có trong `src/core/process_differentiation.cpp` (`L25–33`) nhưng chưa áp dụng mặc định cho H-beam | Tách đoạn tâm cánh đè lên bụng + 2 góc `R` sang **Layer 2** (y hệt đoạn màu xanh ngọc ở giữa đường cắt cánh trên màn hình CAM `d_3.0s.png` của Video 2) để bắn xuyên $t_f + R$ từ mặt ngoài cánh gặp đường cắt `R` từ phía bụng. |
| Thứ tự cắt tổng thể (`Cutoff` vs `Holes`) & nội bộ (`Web` vs `Flange`) | Đang chép thẳng ID thô `1..12` làm cắt đứt đầu mâm cặp trước khi cắt lỗ và không ưu tiên `Web` trước `Flange` | Khớp 100% thứ tự `#1..#17` trên màn hình CAM `d_3.0s.png` & thực tế `13.0s–14.6s`: **Đầu tự do → Toàn bộ Lỗ (`child-before-parent` + `x_max`) → Cắt đứt đầu liền mâm cặp cuối cùng**, trong đó mỗi mặt cắt đứt luôn đi **`Web` (kèm cung `R`) TRƯỚC → 2 `Flange` SAU**. |

## 6. Nguồn tham khảo chính
- Video thực chứng 1 (`LnQbgKAT20k` — MAISEN Gantry + Bochu 5-Axis Head) & Video thực chứng 2 (`g1iM1TdL6NE` — TOPTEK Rotary Chuck + 3D Bevel Head).
- Bochu `TubesT` / `TubesT-H` & `TubePro` / `FACut-H` documentation (`bochu.com`, `fscut.com`): *Optimize H-beam web toolpath*, `θ <= 45°` R-angle limit, *Fixed Height Cutting (定高切割)*, *Process Differentiation (工艺区分)* cho H-beam/I-beam/Channel/Angle.
- Raytools `TubeKit` (`empower.cn`, survey nội bộ trong `docs/`): phân vùng độ dày chân cánh $L_{\text{root}} = d + n\cdot R + 2x$ và chống va chạm đầu cắt (`Auto anti-collision`).
- Voortman (`voortman.net`), Kaltenbach (`kaltenbach.com`), Weihong `FA30A` (`weihong.com.cn`): xử lý $k$-line / root radius, RTCP 5 trục và điều biến công suất/tốc độ tại góc `R`.
