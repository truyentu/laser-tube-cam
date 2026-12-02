# Biên bản Kiểm tra Trực quan Ribbon `EmpowerTubekit` (2026-11-24)

- **Cửa sổ thực tế:** `EmpowerTubekit` (`C:/RayToolSoftWare/TubeKit/TubeKit.exe`, build `2.0.0.53437`, Maximized `1382×744`, màn hình `1366×768`).
- **Ảnh chụp đối chứng (đã mở kiểm tra trực tiếp):**
  - `debug_output/full-survey-preflight-02-tubekit-main.png` (toàn màn hình workspace trống)
  - `debug_output/full-survey-preflight-03-weldseam-menu.png` (cụm nút `Special Process` trên Ribbon `Graphic process`)
  - `debug_output/full-survey-preflight-04-help-menu.png` (menu `Help` mở xuống chỉ có `Support`)
  - `debug_output/full-survey-preflight-05-clean-restored.png` (trạng thái trả lại sạch không modal/menu)

## 1. Các nút HIỂN THỊ THẬT trên giao diện `2.0.0.53437`

| Khu vực | Các nút / menu hiển thị thật trên màn hình | Lưu ý thao tác |
| --- | --- | --- |
| **Thanh tiêu đề trên cùng** | Icon đỏ góc trái `System` `(11,11)`, `Undo`, `Redo`, bánh răng `Set v` `(97,16)` (`User para config`, `Layer config`) | Không có mục `G code config` hiển thị trong menu `Set` |
| **Cột trái (Khi trống)** | 7 nút lớn: `Add from file`, `Add standard part`, `Add wrapping part`, `Draw part`, `Add railing part`, `Quick create part`, `Dismantling of stair railings`; thanh trên `+`, `-`, `Export`, `Add to nest`, `Create material`; thanh dưới `Select`, `Sort`, `Hide nested part` | Khi đã có part, dùng nút dấu cộng xanh `+` ở góc trên trái để mở lại 7 mục thêm part |
| **Ribbon `View`** | `Select v`, `Display v`, `View v`, `Measure` | Đã khảo sát đầy đủ (`LOCKED_DONE`) |
| **Ribbon `Part correction`** | Chỉ có **3 nút**: `Section correction v` (4 mục), `Curve tool v` (8 mục), `Toolpath anti-collision v` (2 mục) | Mục `Knife path optimization` trong cây AX **không hiển thị** trên Ribbon |
| **Ribbon `Graphic process`** | Cột 1: `2D editing`, `Clear v` (11 mục); Cột 2: `Intersect hole v` (`Common/Vertical/Horizontal`); Cột 3: `Weldseam compensation v` (`Compensate all section`, `Male and female splicing`); Cột 4: `Starting point v`, `Compensate`, `Inner contour v`; Cột 5 (icon): `Lead v`, `Outer/Inner cut`, `Overcut v`; Cột 6: `Reverse v`, `Microjoint v`, `Cutoff v`; Cột 7: `Flycut v`, `Move`, `Bridge` | `Intersect hole` và `Weldseam compensation` là **split button**: muốn mở menu con phải click vào **nửa dưới có mũi tên `v`** (`y ≈ 92–96`), click nửa trên sẽ kích hoạt lệnh mặc định |
| **Ribbon `Nest`** | Chỉ có **2 nút**: `Nest`, `Merge part v` (`Auto merge`, `Manual merge`) | `Manual continuous cut` trong AX **không hiển thị** |
| **Ribbon `Sort`** | Thu gọn thành nút `Sort v` `(1041,73)`; khi mở rộng có `Sort v`, `Simulate`, mũi tên tiến/lùi, thanh trượt | Đã xác minh cơ chế mở rộng ở `B05` |
| **Ribbon `process differentiation`** | `process differentiation v` → `Manage process labels` | Hộp thoại phân vùng công nghệ thép hình `704×640` |
| **Ribbon `File` & `Help`** | `File v` (`Export`, `Nesting report` / `Quotation config para`); `Help v` (`Support`) | Nút `NC` trong cây AX **không hiển thị** trên menu `File` |

## 2. Danh sách Nhãn Ẩn trong Cây AX (`HIDDEN_AX_EXCLUSIONS` — CẤM CLICK)

DevExpress Ribbon trả về trong cây Accessibility một số button không được render trên bản `2.0.0.53437` và có tọa độ ảo đè lên các nút thật bên cạnh (ví dụ `坡口识别` báo `(672,73)` đè ngay cạnh `Compensate` `(653,73)`). **Agent tuyệt đối không click dò tìm các nhãn ẩn sau:**

- `一键打样` (One-click proofing)
- `坡口识别` / `识别坡口` / `添加坡口` / `A轴法向量微调` / `取消坡口` (Bevel recognition — ẩn trên build 4-trục này)
- `Auto process`, `Cooling point`, `Line flycut`, `Cancel flycut`, `Optimize`, `校平`
- `Knife path optimization` / `Optimization of H steel end face cutting path`
- `Curve translate`, `Replace as point`, `Replace as cross hole`, `Set fixed height label`
- `Offset corner inward`, `Manual continuous cut`, `NC`, `G code config`
