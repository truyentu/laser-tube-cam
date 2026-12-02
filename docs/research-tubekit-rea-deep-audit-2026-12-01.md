# Báo cáo Khảo sát Chuyên sâu `TubeKit 2.0.0.53437` bằng REA (`6.10.1` + Ghidra `12.2`) & Đối chiếu Phản biện Báo cáo Codex

- **Ngày khảo sát:** `2026-12-01`
- **Đối tượng khảo sát:** `C:\RayToolSoftWare\TubeKit` (`TubeKit.exe` `2.0.0.53437`)
- **Đối chiếu với báo cáo trước:** `C:\Users\admin\Documents\REA-reports\TubeKit-2026-11-30` (`TRIAGE.md`, `metadata-followup/FOLLOWUP.md`, `boundary-followup/BOUNDARY-FOLLOWUP.md`, `auxiliary-final/AUXILIARY-FINAL.md`)
- **Công cụ sử dụng:** `rea-agents@6.10.1` (MCP server `rea` + `max_metadata_representation_bytes: 268435456`) + **Ghidra `12.2`** (`C:\Tools\ghidra_12.2_PUBLIC`, Temurin JDK `25.0.5.1+2`)
- **Chế độ kiểm chứng:** `100% Read-Only` tĩnh; không khởi chạy/tắt/can thiệp tiến trình `TubeKit.exe`, không sửa/xóa bất kỳ tệp người dùng nào, không unpack/decrypt bộ bảo vệ thương mại `.NET Reactor`, không có lượt build/test Qt mới.

---

## 1. Đối chiếu Phản biện Báo cáo Codex (`TubeKit-2026-11-30`)

### 1.1. Những điểm báo cáo Codex đã làm ĐÚNG (đã kiểm chứng độc lập)

1. **Nhận diện đúng nền tảng công nghệ tổng thể:** Ứng dụng desktop CAD/CAM cắt ống viết trên `.NET Framework v4.0.30319` (`WinForms` + `DevExpress v20.1.3`), dựng hình 3D trên **AnyCAD Rapid SDK (`2026.6.12.1014`)** + **OpenCascade (`TK*.dll`)** và giải tối ưu tuyến tính/nguyên bằng **Google OR-Tools (`9.14.6206`)**.
2. **Ghi đúng chiều tham chiếu phụ thuộc `TubeKit.exe -> CladdHelper.dll -> emcam2.dll`** tại [TRIAGE.md](file:///C:/Users/admin/Documents/REA-reports/TubeKit-2026-11-30/TRIAGE.md#L97).
3. **Trích xuất chính xác `27` dòng `ImplMap` (P/Invoke)** của 4 assembly bị bảo vệ trong [pinvoke-bridges.csv](file:///C:/Users/admin/Documents/REA-reports/TubeKit-2026-11-30/pinvoke-bridges.csv) và xác nhận đúng `SinoSupport.dll` không tồn tại trên đĩa tại [SinoSupport-status.json](file:///C:/Users/admin/Documents/REA-reports/TubeKit-2026-11-30/boundary-followup/SinoSupport-status.json).
4. **Đếm đúng `13` dòng `ManifestResource`** trên 3 tệp mà Codex đã chọn quét (`TubeKit.exe`, `EmpowerTubeKitDataTool.dll`, `emcam2.dll`) trong [ManifestResource.md](file:///C:/Users/admin/Documents/REA-reports/TubeKit-2026-11-30/boundary-followup/ManifestResource.md#L5-L21), và xuất đúng chữ ký public API của các lớp thuật toán/dữ liệu trong [Algorithm-public-API.md](file:///C:/Users/admin/Documents/REA-reports/TubeKit-2026-11-30/boundary-followup/Algorithm-public-API.md) cùng [SaveData-models.md](file:///C:/Users/admin/Documents/REA-reports/TubeKit-2026-11-30/metadata-followup/SaveData-models.md).

---

### 1.2. Sáu Nhận định SAI & Khoảng trống Lớn của Báo cáo Codex

| # | Nhận định / Giới hạn trong Báo cáo Codex | Sự thật Kỹ thuật sau Kiểm chứng Chuyên sâu (REA + Ghidra 12.2) |
| :-: | :--- | :--- |
| **1** | Xếp **`emcam2.dll`** vào nhóm 3 module CAM/G-code/TSP lõi của TubeKit ([TRIAGE.md](file:///C:/Users/admin/Documents/REA-reports/TubeKit-2026-11-30/TRIAGE.md#L9), [BOUNDARY-FOLLOWUP.md](file:///C:/Users/admin/Documents/REA-reports/TubeKit-2026-11-30/boundary-followup/BOUNDARY-FOLLOWUP.md#L76-L85)). | **SAI VAI TRÒ KIẾN TRÚC.** Toàn bộ `emcam2.GCode`, `Tsp.TspPlan`, `SinoSupport`, `ReadWriteShapes` là **dead code kế thừa từ phần mềm cắt tấm phẳng 2D (`04_X2DVersion2`)**. `TubeKit` chỉ gọi duy nhất đường đọc & rời rạc hóa polyline DXF của `emcam2.Nesting` qua `CladdHelper.dll` cho tính năng phụ **Tube Cladding (`包覆零件` — bọc hình 2D lên chu vi ống)**. Toàn bộ CAM/G-code/Nesting cắt ống thật sự nằm trong `EmpowerTubeKitDataTool.dll`. |
| **2** | Cho rằng cả `295` tệp `.exe/.dll` đều là tệp nhị phân PE và **không xác định được runtime chạy `x86` hay `x64`** ([TRIAGE.md](file:///C:/Users/admin/Documents/REA-reports/TubeKit-2026-11-30/TRIAGE.md#L15-L55)). | **SAI KIỂM KÊ PE & SAI KẾT LUẬN KIẾN TRÚC.** (a) **3 tệp `.dll`** ([AnyCAD.Graphics.Asset.dll](file:///C:/RayToolSoftWare/TubeKit/AnyCAD.Graphics.Asset.dll), [AnyCAD.Graphics.Data.dll](file:///C:/RayToolSoftWare/TubeKit/AnyCAD.Graphics.Data.dll), [AnyCAD.Graphics.Font.dll](file:///C:/RayToolSoftWare/TubeKit/AnyCAD.Graphics.Font.dll)) không phải PE (`MZ`) mà là **kho nén ZIP (`50-4B-03-04`)** — chỉ có **`292` tệp PE thật**. (b) `TubeKit.exe` có `CorFlags = 0x1` (`ILONLY`, không bật `32BITPREFERRED`), **bắt buộc chạy `AMD64` (`x64`)** trên Windows 64-bit để nạp `227` native `PE32+`, được chứng minh 100% bởi `ProcessorArchitecture = 9 (AMD64)` trong cả `6` tệp `.dmp`. |
| **3** | Gọi **`SaveData.dll`** là *"pure data-transfer"* ([FOLLOWUP.md](file:///C:/Users/admin/Documents/REA-reports/TubeKit-2026-11-30/metadata-followup/FOLLOWUP.md#L175)) và không giải mã CIL của 4 assembly không obfuscate (`SaveData`, `CladdHelper`, `emD`, `EMIniFileParser`) cùng `TubeKit.exe::Main()`. | **ĐÁNH GIÁ THIẾU.** `SaveData.dll` (`1,446` MethodDefs, `3,244` call edges, `100%` CIL nguyên vẹn) chứa động cơ dựng hình học mặt cắt ống, kiểm tra hợp lệ rãnh khoét chữ V uốn ống (`<= 86°`), và mô hình 12 ràng buộc 2D Sketch. Giải mã CIL còn xác minh `emD.dll` chính là thư viện mã nguồn mở **`netDxf`** đổi tên (đang lệch version `1.0.0.9751` trên đĩa so với `1.0.0.11642` trong `AssemblyRef`), còn `EMIniFileParser.dll` là **`ini-parser` (MIT)** đổi tên. |
| **4** | Bị chặn ở trần bộ nhớ mặc định `64 MiB` của REA trên **`EmpowerTubeKitDataTool.dll`**, nên bỏ sót bảng hằng `Constant` (`0x0B`), định dạng thứ ba **`.sepf`**, cơ chế `EmFileZip` (`DotNetZip`) và `LogUdpServer`. | Mở trần `max_metadata_representation_bytes: 268435456` đã giải mã trọn vẹn `16,967` MethodDefs & `7,803` call edges của `EmpowerTubeKitDataTool.dll`. Bảng `Constant` (`0x0B`) không bị `.NET Reactor` mã hóa đã làm lộ **3 định dạng dự án** (`.epf`, `.eedf`, và **`.sepf`**) cùng **5 tên tệp XML chuẩn** bên trong container ZIP64 có mật khẩu (`DotNetZip.dll`). |
| **5** | Bỏ sót `Anycad2023.dll` khi kiểm kê `ManifestResource` (`13` thay vì `17`), không nhận diện được **`.NET Reactor (NecroBit)`**, nên đặt giả thuyết nhầm các blob entropy cao có thể nhúng `SinoSupport.dll` ([ManifestResource.md](file:///C:/Users/admin/Documents/REA-reports/TubeKit-2026-11-30/boundary-followup/ManifestResource.md#L27-L36)). | Xác định chính xác chữ ký **Eziriz `.NET Reactor` (`NecroBit`)** trên cả 4 assembly (`+1` dòng giả anti-parser ở `Module`/`Assembly`/`AssemblyRef`, tiêm `LoadLibrary`/`GetProcAddress`, hook `clrjit.dll` ngay tại `il_offset 0` của `Main()`, mỗi DLL có đúng 4 resource mã hóa gồm 1 key/header block `256` B -> tổng **`17` `ManifestResource`**). Các `AssemblyRef` thiếu (`NcFilePreviewControl`, `NcFileParser`, `ReadWriteShapes`) không nhúng trong resource mà là nhánh lazy-JIT của máy CNC (`HMIFormMain`) và nhánh `.mdm` 2D cũ. |
| **6** | Bỏ qua toàn bộ **`139` tệp phi-PE** (`System/*.xml`, `Paramter.ini`, `更新日志.txt`, `Gun.IGS`, `6` `.dmp`, `26` `.log`) và không dựng đồ thị PE Import của các native DLL ngoài AnyCAD ([FOLLOWUP.md](file:///C:/Users/admin/Documents/REA-reports/TubeKit-2026-11-30/metadata-followup/FOLLOWUP.md#L22)). | Bóc tách trọn vẹn chuỗi native `google-ortools-native.dll -> ortools.dll -> highs.dll` (**HiGHS** LP/MIP solver); tách bạch **`~165+` PE đóng gói thừa của AnyCAD SDK `ARS2026PRO`** (như `AnyCAD.Tube.Data.dll` viết cho hãng *LongXin* hay `AnyCAD.Nesting.Kernel.dll` hoàn toàn không nối vào `TubeKit`); decompile cầu SWIG `AnyCAD_Exchange_NETHost.dll` bằng Ghidra `12.2`; xác thực mô hình va chạm đầu cắt nón cụt giải tích, phương ngữ G-code **LinuxCNC RS274NGC O-word**, và phát hiện rủi ro **trộn lẫn đơn vị `rad` vs `°`** trong XML/INI. |

---

## 2. Kiểm kê Vật lý, Danh tính Nhà phát triển & Phân tầng `292` PE

### 2.1. Kiểm kê Vật lý Chính xác Thư mục `C:\RayToolSoftWare\TubeKit`
- **Tổng số mục trên đĩa (`ev_9d0a7ef5bedd96573308744d2467e1019927884d37a446161e7a446161e7a9c783689ce6c`):** `436` mục = **`5` thư mục con** (`Fonts`, `Images`, `Logs`, `MachineConfigParamters`, `System`) + **`431` tệp**.
- **Nhóm mang đuôi `.exe`/`.dll` (`295` tệp):**
  - **`292` tệp PE thực sự:** `65` managed CLI assemblies + `227` native `PE32+ (AMD64)` binaries.
  - **`3` tệp kho nén ZIP (`PK\x03\x04` / `50-4B-03-04`) mang đuôi `.dll`:**
    - [AnyCAD.Graphics.Asset.dll](file:///C:/RayToolSoftWare/TubeKit/AnyCAD.Graphics.Asset.dll) — `113,929` bytes
    - [AnyCAD.Graphics.Data.dll](file:///C:/RayToolSoftWare/TubeKit/AnyCAD.Graphics.Data.dll) — `3,282,131` bytes
    - [AnyCAD.Graphics.Font.dll](file:///C:/RayToolSoftWare/TubeKit/AnyCAD.Graphics.Font.dll) — `7,032,172` bytes
- **Nhóm phần mở rộng khác (`136` tệp):** `69 .shx` (`Fonts/`), `26 .log`, `13 .png` (`Images/`), `12 .xml` (`System/`), `6 .dmp`, `5 .ttf`, `1 .ini` ([Paramter.ini](file:///C:/RayToolSoftWare/TubeKit/MachineConfigParamters/Paramter.ini)), `1 .bat` ([SetDestop.bat](file:///C:/RayToolSoftWare/TubeKit/SetDestop.bat) — script gán icon `Images\TubeKit.ico` cho shortcut `%PUBLIC%\Desktop\TubeKit.lnk`), `1 .igs` ([Gun.IGS](file:///C:/RayToolSoftWare/TubeKit/Gun.IGS)), `1 .txt` ([更新日志.txt](file:///C:/RayToolSoftWare/TubeKit/%E6%9B%B4%E6%96%B0%E6%97%A5%E5%BF%97.txt)), `1 .ico`.
- **Danh tính nhà phát triển thật:** Chuỗi `CompanyName = "HP Inc."` trong `FileVersionInfo` chỉ là chuỗi OEM mặc định trên máy trạm HP nơi tạo project Visual Studio. Đối chiếu [AboutTranslation.xml](file:///C:/RayToolSoftWare/TubeKit/System/AboutTranslation.xml#L3-L19) (`RAYTOOLS Tube cutting CAM software-TubeKit` / `嘉强管材切割CAM软件-TubeKit`, hotline `400-6701510`) và [anycad.143135219749359616.log](file:///C:/RayToolSoftWare/TubeKit/anycad.143135219749359616.log#L6-L10) (`SDK: ARS2026PRO`, `User: bbao@empower.cn`) xác nhận tác giả là **Shanghai Empower / Jiaqiang Intelligent Technology (`上海嘉强` / Raytools AG)**.
- **Bảo mật nhị phân:** `TubeKit.exe` không ký Authenticode (`certificates: 0`), `RT_MANIFEST` chạy mức `asInvoker`, bật `DYNAMIC_BASE` và `NX_COMPAT`, tắt Control Flow Guard (`CFG`). Các mốc `TimeDateStamp` năm `2059–2101` trong COFF header là hash tất định do cờ Roslyn `/deterministic` sinh ra.

### 2.2. Pháp y 6 Crash Minidump `.dmp` & Phân tầng Ba Lớp của `292` PE

| Tệp Minidump | Thời điểm Crash (UTC) | Tổng Module | Module thuộc `TubeKit/` | Mã lỗi & Địa chỉ Lỗi Chính xác |
| :--- | :--- | :---: | :---: | :--- |
| [ACAD2026.6.12.1014_20261118143153.dmp](file:///C:/RayToolSoftWare/TubeKit/ACAD2026.6.12.1014_20261118143153.dmp) | `2026-11-18 07:32:04` | `261` | `89` | `0xc0000005` @ `ig9icd64.dll+0x9d189` |
| [ACAD2026.6.12.1014_20261119030242.dmp](file:///C:/RayToolSoftWare/TubeKit/ACAD2026.6.12.1014_20261119030242.dmp) | `2026-11-18 20:02:52` | `229` | `85` | `0xc0000005` @ `ig9icd64.dll+0x9d189` |
| [ACAD2026.6.12.1014_20261119030254.dmp](file:///C:/RayToolSoftWare/TubeKit/ACAD2026.6.12.1014_20261119030254.dmp) | `2026-11-18 20:02:55` | `229` | `85` | `0xc0000005` @ `ig9icd64.dll+0x41ceed` |
| [ACAD2026.6.12.1014_20261121095403.dmp](file:///C:/RayToolSoftWare/TubeKit/ACAD2026.6.12.1014_20261121095403.dmp) | `2026-11-21 02:54:09` | `227` | `85` | `0xe0434352` (CLR) @ `KERNELBASE.dll+0x25369` |
| [ACAD2026.6.12.1014_20261121095410.dmp](file:///C:/RayToolSoftWare/TubeKit/ACAD2026.6.12.1014_20261121095410.dmp) | `2026-11-21 02:54:11` | `227` | `85` | `0xc0000005` @ `ig9icd64.dll+0x41ceed` |
| [BUG2024.8.1.914-20250325161033.dmp](file:///C:/RayToolSoftWare/TubeKit/BUG2024.8.1.914-20250325161033.dmp) | `2025-03-25 08:10:34` | `216` | `83` | `0xc0000005` @ `ig9icd64.dll+0x97b818` (`D:\Work\TubeKitPatch\Cam\TubeKit\TubeKit.exe`) |

*(Lưu ý: `5/6` minidump sập tại driver OpenGL tích hợp Intel `ig9icd64.dll` [`Intel HD Graphics 620`, OpenGL `3.3.0`], cho thấy tầng render OpenGL của AnyCAD nhạy cảm với driver iGPU.)*

Từ hợp của 5 minidump `ACAD2026` kết hợp đồ thị phụ thuộc tĩnh toàn cục (`AssemblyRef`, `ImplMap`, và bảng PE Import trên cả `292` PE), toàn bộ nhị phân chia thành 3 lớp rõ rệt:

1. **Lớp A — Đã quan sát nạp trực tiếp khi khởi chạy / dựng hình 3D (`89` PE):**
   - `23` managed PE (`TubeKit.exe`, `EmpowerTubeKitDataTool`, `Anycad2023`, `SaveData`, `log4net`, `FileDlgExtenders`, `2` `WindowsAPICodePack`, `12` `DevExpress`, `3` `AnyCAD.*.NET4`), `2` cầu nối SWIG (`AnyCAD_Foundation_NETHost.dll`, `AnyCAD_Exchange_NETHost.dll`), `32` DLL OpenCascade `7.8` (`TK*.dll` / `TKDE*.dll`), và `32` DLL C++ nền của AnyCAD.
2. **Lớp B — Phụ thuộc tĩnh hợp lệ nạp lười (Lazy-Loaded) khi kích hoạt tính năng (`~28–35` PE):**
   - **Tối ưu xếp ống 1D LP/MIP:** `Google.OrTools.dll` + `Google.Protobuf.dll` + **8 DLL native** (`google-ortools-native.dll` -> `ortools.dll` [`1,447` imports] -> **`highs.dll`** [`31` imports — xác nhận **HiGHS** là LP/MIP backend được liên kết trực tiếp của OR-Tools], `libprotobuf.dll` [`319`] -> `utf8_validity.dll`, `abseil_dll.dll` [`191`], `re2.dll` [`5`], `zlib1.dll` [`13`]) + `MathNet.Numerics.dll`.
   - **Lưu/mở gói dự án & tiện ích:** `DotNetZip.dll` (`.epf`/`.eedf`/`.sepf`), `Newtonsoft.Json.dll`, `Ookii.Dialogs.WinForms.dll`.
   - **Tính năng bọc ống DXF (`Cladding`):** `CladdHelper.dll` -> `emcam2.dll` -> `emD.dll` + `EMIniFileParser.dll` (chứng minh đã từng chạy thật trên máy vì chính chuỗi này ghi dấu vết `[FilePath] BeforeFileName = ...\tubekit-b02\fixtures\ap05-triangle-20261124.dxf` vào [Paramter.ini](file:///C:/RayToolSoftWare/TubeKit/MachineConfigParamters/Paramter.ini#L225-L227)).
   - **Xuất phiếu báo cáo xếp phôi (`NestingReport` / [ReportSettingParameter.xml](file:///C:/RayToolSoftWare/TubeKit/System/ReportSettingParameter.xml)):** `~10–14` DLL `DevExpress` (`XtraReports`, `XtraCharts`, `RichEdit`, `Office`, `Images`, `Sparkline`, `Gauges`).
3. **Lớp C — Gói SDK AnyCAD `ARS2026PRO` đóng gói thừa thực sự không nối vào `TubeKit.exe` (`~165+` PE):**
   - Cụm `AnyCAD.Tube.View.dll` -> [AnyCAD.Tube.Data.dll](file:///C:/RayToolSoftWare/TubeKit/AnyCAD.Tube.Data.dll) (`558` exports, chứa `anycore::LongXinLaserExporter` viết cho hãng *LongXin*!) -> [AnyCAD.Nesting.Kernel.dll](file:///C:/RayToolSoftWare/TubeKit/AnyCAD.Nesting.Kernel.dll) (`102` exports, `anynest::Nest1DSolverImpl` / `MinkowskiSum`) <- `AnyCAD_Nesting_NETHost.dll`: **hoàn toàn không được TubeKit tham chiếu**.
   - Cụm CLI chuyển đổi `ifc2db.exe -> IfcGeom.dll -> IfcParse.dll`; DLL mồ côi `jemalloc.dll` (`0` importer); cùng `AnyCAD.Copilot.MCP.dll`, `AnyCAD.FiniteElement.*`, `SMESH*`/`Salome*`, `assimp.exe`, `Step2Html.exe`, `Tao.OpenGl.dll`.

---

## 3. Giải phẫu 8 Managed Assemblies, Bảo vệ `.NET Reactor` & Các Hệ thống Con

### 3.1. Bảng Tổng hợp 8 Managed Assemblies Ứng dụng & Phụ trợ (`100%` Decoded)

| Assembly | Version | SHA-256 (rút gọn) | Bảo vệ | Types / Methods / Call Edges | Đường dẫn PDB Gốc & Vai trò Thực tế |
| :--- | :--- | :--- | :--- | :---: | :--- |
| [TubeKit.exe](file:///C:/RayToolSoftWare/TubeKit/TubeKit.exe) | `2.0.0.53437` | `608f2b47...a0ba` | `.NET Reactor` (`NecroBit`) | `938` / `8,147` / `3,706` | `TubeKit.pdb` — Shell giao diện `WinForms.CamFormMain` (PC standalone) và `HMIFormMain` (nhánh máy CNC). |
| [EmpowerTubeKitDataTool.dll](file:///C:/RayToolSoftWare/TubeKit/EmpowerTubeKitDataTool.dll) | `2.0.0.53437` | `0bd1266e...00ea` | `.NET Reactor` (`NecroBit`) | `2,056` / `16,967` / `7,803` | `EmpowerTubeKitDataTool.pdb` — **Lõi CAD/CAM/Nesting/G-code thật sự**: phân tích 3D ống, bù rãnh cắt/bevel, kiểm tra va chạm đầu cắt giải tích, xếp ống 1D (`Swarm` + `Knapsack` + `OR-Tools`), hậu xử lý G-code LinuxCNC, `EmFileZip` & `LogUdpServer`. |
| [Anycad2023.dll](file:///C:/RayToolSoftWare/TubeKit/Anycad2023.dll) | `2.0.0.53437` | `a84538bd...5db` | `.NET Reactor` (`NecroBit`) | `753` / `5,819` / `5,289` | `Anycad2023.pdb` — Dựng hình 3D, picking, hiển thị đường chạy dao và mô phỏng đầu cắt trên `AnyCAD.{Foundation,Exchange,WinForms}.NET4`. |
| [SaveData.dll](file:///C:/RayToolSoftWare/TubeKit/SaveData.dll) | `2.0.0.53437` | `3c0f1595...5eaf` | **Không (`100%` CIL)** | `133` / `1,446` / `3,244` | `E:\Work\管切\SaveData\obj\Release\SaveData.pdb` — Schema lưu trữ XML + động cơ hình học mặt cắt ống, kiểm tra rãnh uốn V-notch (`左/右角度 <= 86°`), và 12 ràng buộc Sketch (`Horizontal`, `Vertical`, `Fixed`, `Parallel`, `Perpendicular`, `Tangent`, `Merge`, `Equality`, `EqualAngle`, `Coincide`, `Collinear`, `MidPoint`). |
| [CladdHelper.dll](file:///C:/RayToolSoftWare/TubeKit/CladdHelper.dll) | `1.0.0.31515` | `e1701fde...96ad` | **Không (`100%` CIL)** | `8` / `20` / `65` | `D:\Work\TubeKitPatch\Code2\Dxf\obj\Release\CladdHelper.pdb` — Cầu nối mỏng `AnalysisPartDxf.GetSortShapes` (`2` overloads: `139` B & `100` B CIL) gọi `emcam2.Nesting.ImportdxfFiles` -> `xPolylineToline(..., 0.005)` -> **lật gương `p.X = -p.X` (`neg`)** trả `List<List<Points2d>>` cho tính năng bọc ống (`Cladding`). |
| [emcam2.dll](file:///C:/RayToolSoftWare/TubeKit/emcam2.dll) | `1.0.0.12268` | `abeab5d8...14f9` | `.NET Reactor` (`NecroBit`) | `678` / `6,177` / `3,689` | `emcam2.pdb` — Thư viện CAM 2D tấm phẳng kế thừa (`X2DVersion2`); chỉ đường đọc DXF của `emcam2.Nesting` còn sống, toàn bộ `GCode`/`Tsp`/`SinoSupport`/`ReadWriteShapes` là dead code. |
| [emD.dll](file:///C:/RayToolSoftWare/TubeKit/emD.dll) | `1.0.0.9751` | `37ba5a4a...39e4` | **Không (`100%` CIL)** | `337` / `4,007` / `32,631` | `D:\SVN\01weld\netDxf-master\netDxf\obj\Debug\emD.pdb` (`2022-07-14`) — Bản build Debug đổi tên của thư viện mã nguồn mở **`netDxf`** (`emcam2` tham chiếu `1.0.0.11642`, vẫn nạp được vì `PublicKeyToken = null`). |
| [EMIniFileParser.dll](file:///C:/RayToolSoftWare/TubeKit/EMIniFileParser.dll) | `2.5.0.256` | `43228d2e...b56b3` | **Không (`100%` CIL)** | `21` / `214` / `677` | `E:\000_240ATGSource\04_X2DVersion2Trunk\HMI\IniFileParser\obj\Release\EMIniFileParser.pdb` (`2021-09-02`) — Bản build đổi tên của thư viện mã nguồn mở **`ini-parser` (MIT)** để đọc/ghi `Paramter.ini`. |

### 3.2. Cơ chế Bảo vệ Eziriz `.NET Reactor` (`NecroBit`) & 4 `ManifestResource` Bị Sót của `Anycad2023.dll`
1. **Dấu vân tay nhị phân đồng nhất trên cả 4 assembly bị bảo vệ** (`TubeKit.exe`, `EmpowerTubeKitDataTool.dll`, `Anycad2023.dll`, `emcam2.dll`):
   - **Chèn `+1` dòng giả (anti-parser)** vào bảng `Module` (`2` dòng thay vì `1`), `Assembly` (`2` dòng thay vì `1`) và `AssemblyRef`, cố ý trỏ ra ngoài biên `#GUID` và `#Blob`.
   - **Tiêm 2 dòng P/Invoke `"kernel32"`** (`LoadLibrary` + `GetProcAddress`) đi kèm các chuỗi `#US` đặc trưng (`"clrjit.dll"`, `"{11111-22222-50001-00000}"`, `"System.Security.Cryptography.AesCryptoServiceProvider"`, `"VirtualProtect"`, `" is tampered."`).
   - **Lý do `TubeKit.exe::Main()` (`0x060001ae`, `146` B CIL) không bị xóa CIL:** Ngay tại `il_offset 0`, lệnh đầu tiên của `Main()` là `call 0x06001fb6` (bootstrapper móc `compileMethod` của `clrjit.dll`), sau đó kiểm tra `Mutex` đơn phiên (kích hoạt cửa sổ cũ qua `FindWindow`/`ShowWindow`/`SetForegroundWindow`), gọi `SHChangeNotify`, rồi chạy `Application.Run(new WinForms.CamFormMain())` (`0x06000057`). `.NET Reactor` bắt buộc phải giữ CIL gốc cho `Main()` để CLR kịp chạy `0x06001fb6` trước khi JIT bất kỳ hàm NecroBit nào khác.
2. **Bốn `ManifestResource` của [Anycad2023.dll](file:///C:/RayToolSoftWare/TubeKit/Anycad2023.dll) bị thiếu trong `ManifestResource.md` của Codex** (nâng tổng toàn ứng dụng từ `13` lên **`17` `ManifestResource`** = `16` resource bảo vệ + `1` `TubeKit.exe.licenses`):
   - `0x28000001`: `bkdJ2ZGEyvigpooBPx.bCNdyHIOHI9HLtjxXI` — `565,766` B (`sha256: d17e169f4a056cd13b103665877fafeb739fd63b919d213e94adfec9c3033082`)
   - `0x28000002`: `ZUV8ZXhT3DlXBX7OaR.bG00moX0NQxXvCE4ko` — `256` B (`sha256: 148aeca2ff2bba283ab4167d14ab773e9b6c4d546a5a8f873251f87fd91b8b42`)
   - `0x28000003`: `AXsQbZqpgwlblN6sOm.JY7dE3nC4GAK2NO0fZ` — `1,928` B (`sha256: 11df949727c4189d10fc34a21d94506b4a789273ad01236b25b2c4ed9c3e7829`)
   - `0x28000004`: `vVIhqGAJkPFG6SogiJ.Bybj91UTqlcdZ9rfmb` — `8,410` B (`sha256: 7bc1281b7b5a4475e1d5865482f149764ad92a73dd8f703973dedb1984c38d40`)
3. **Lý do 3 `AssemblyRef` thiếu trên đĩa (`NcFilePreviewControl@1.0.0.0`, `NcFileParser@1.0.0.29023`, `ReadWriteShapes@1.0.0.12171`) không gây lỗi:** Không assembly nào đăng ký `AppDomain.add_AssemblyResolve` hay gọi `Assembly.Load(byte[])` (chứng minh chúng không nhúng trong resource); bản PC luôn rẽ vào `WinForms.CamFormMain` nên CLR không bao giờ JIT các phương thức thuộc `HMIFormMain` (môi trường máy CNC) hay nhánh đọc/ghi `.mdm` cũ của `emcam2`.

---

### 3.3. Bảng Hằng `Constant` (`0x0B`), Ba Định dạng `.epf` / `.eedf` / `.sepf` & `LogUdpServer`
- Trích xuất bảng `Constant` (`0x0B`, byte offset `1,316,250..1,316,520` trong `#Blob` UTF-16LE) của `EmpowerTubeKitDataTool.PublicManageHelper` làm lộ nguyên văn **3 đuôi tệp** và **5 tệp XML nội bộ**:
  - `0x040000d3` `ProcessWorkFileExtension = ".epf"`
  - `0x040000d4` `EditFileExtension = ".eedf"`
  - `0x040000d5` **`ProcessSoftSaveFileExtension = ".sepf"`** *(định dạng thứ ba chưa từng xuất hiện trong báo cáo Codex)*
  - `0x040000ce..0x040000d2`: `"dataInfo.xml"`, `"processPartInfo.xml"`, `"processNestInfo.xml"`, `"taskProcessDataInfo.xml"`, `"editPartDataInfo.xml"`.
- **Cấu trúc container trên đĩa** (đóng gói bởi `EmpowerTubeKitDataTool.EmFileZip` qua `DotNetZip.dll` / `Ionic.Zip.ZipFile`, `verNeed = 45` ZIP64, `method = 8` Deflate, `flags = 0x0001` PKZIP password):
  - **`.epf`:** `<15-18_hex_id>` (`TaskProcessData.OrlSolidPathName`) + `dataInfo.xml` + `taskProcessDataInfo.xml`.
  - **`.eedf`:** `<15-18_hex_id>` (`EditPart.OrlSolidPathName`, ví dụ `ca17e0116616f11816` dài `18` ký tự hex trong [ap04-profile-20261124.eedf](file:///c:/Users/admin/Documents/coding_project/general_asking/laser_asking/debug_output/tubekit-b06-live-r02/files/ap04-profile-20261124.eedf)) + `dataInfo.xml` + `editPartDataInfo.xml`.
  - **`.sepf`:** gói lưu mềm mở rộng đi kèm `processPartInfo.xml` và `processNestInfo.xml`.
- **Kênh mạng nội bộ `LogUdpServer`:** `EmpowerTubeKitDataTool.LanguageFolder.LogUdpServer` (`0x02000191`) bọc `System.Net.Sockets.UdpClient` (`Connect(string, int)`, `StartMonitor()`, `event Action<string> UdpServerReceived`) gắn vào `LogHelper.LogUdpServer` để truyền log / IPC qua UDP.

---

### 3.4. Cầu SWIG Native (Ghidra `12.2`) & Chuyển đổi Va chạm Đầu cắt Nón cụt Giải tích
- **Cầu nối SWIG C#/C++:** [AnyCAD.Exchange.NET4.dll](file:///C:/RayToolSoftWare/TubeKit/AnyCAD.Exchange.NET4.dll) khai báo `64` dòng `ImplMap`: **61/61 hàm** mang scope `AnyCAD_Exchange_NETHost` khớp tuyệt đối 1-1 với `61` hàm export của [AnyCAD_Exchange_NETHost.dll](file:///C:/RayToolSoftWare/TubeKit/AnyCAD_Exchange_NETHost.dll); `3` hàm helper chuỗi mặc định `"AnyCAD"` do SWIG sinh tự động và không có caller. Decompile `CSharp_AnyCADfFoundation_ShapeIO_Open__SWIG_0___` (`0x180001630`) bằng **Ghidra `12.2`** (`ev_894ea2b28f999dc8e950f65e7eeb7a515c1910851ba4dba51ce58f868cfd83fc`) xác nhận cơ chế cấp phát vùng nhớ 16-byte bọc `std::shared_ptr<anycore::TopoShape>` kèm đếm tham chiếu nguyên tử (`LOCK`) trả về `HandleRef` phía C#.
- **Tiến hóa thuật toán kiểm tra va chạm đầu cắt:**
  - Dump lịch sử `BUG2024.8.1.914-20250325161033.dmp` cho thấy bản năm 2025 từng nạp `AnyCAD.Simulate.NET4.dll` -> `AnyCAD.Simulate.FCL.Plugin.dll` (va chạm lưới tam giác FCL).
  - Sau khi tạm khóa va chạm mô phỏng ở bản `1.0.0.34851` ([更新日志.txt](file:///C:/RayToolSoftWare/TubeKit/%E6%9B%B4%E6%96%B0%E6%97%A5%E5%BF%97.txt#L159-L160)) và bổ sung cấu hình kích thước đầu cắt ở các bản `2.0.0.50997` / `2.0.0.52590` ([更新日志.txt](file:///C:/RayToolSoftWare/TubeKit/%E6%9B%B4%E6%96%B0%E6%97%A5%E5%BF%97.txt#L767-L831)), bản hiện tại mô hình hóa từng mỏ cắt Raytools (`BC.BM03E.1002`, `BMH111036A`, ...) thành **chồng các hình nón cụt / hình trụ giải tích (`BottomDiameter`, `TopDiameter`, `Height`)** trong [CuttingHeadConfigParameter.xml](file:///C:/RayToolSoftWare/TubeKit/System/CuttingHeadConfigParameter.xml#L1-L180), còn [Gun.IGS](file:///C:/RayToolSoftWare/TubeKit/Gun.IGS) được nạp lúc khởi động để dựng mô hình hiển thị 3D trên viewport.

---

### 3.5. Hệ Trục 5 Trục, Dung sai Số học, Phương ngữ LinuxCNC (`RS274NGC`) & Cảnh báo Trộn Đơn vị Góc
- **Hệ tọa độ 5 trục chuẩn** ([GcodeParameter.xml](file:///C:/RayToolSoftWare/TubeKit/System/GcodeParameter.xml#L3-L70), [UserParameter.xml](file:///C:/RayToolSoftWare/TubeKit/System/UserParameter.xml#L9-L20)):
  - Trục xuất G-code: **`X, Y, Z, U, A`** (`CodeDecimal = 5` chữ số thập phân; đơn vị mặc định `G21` / `<SizeUnitType>Mm</SizeUnitType>`).
  - **`Y`** là trục cấp phôi dọc thân ống; **`U`** là trục quay mâm cặp (`<LimitUMinAngle>-360</LimitUMinAngle>`, `<LimitUMaxAngle>360</LimitUMaxAngle>`); **`A`** là trục nghiêng cắt vát Bevel (`<AAxisTiltLimit>45</AAxisTiltLimit>`).
- **Bảng dung sai thực tế đã xác thực** ([CamPrecisionHelperParameter.xml](file:///C:/RayToolSoftWare/TubeKit/System/CamPrecisionHelperParameter.xml#L3-L42)):
  - `ChopFilterAcc = 1E-05`, `AnalysisSamePointAcc = 0.001`, `WeldSamePointAcc = 0.005`, `NestingLineAcc = 1E-07`, `NestingInsertSamePointAcc = 1E-06`, `GCodeFilterSamePoint = 0.001`, `GCodeFilterByLineAcc = 1E-06`, `GcodeUFitArcAcc = 0.0001`, `EllipseAcc = 0.0001`.
- **Cảnh báo trộn lẫn Radian (`rad`) và Độ (`°`):**
  - `<SimMinAngle>1.5707963267948966</SimMinAngle>` tại [CamPrecisionHelperParameter.xml](file:///C:/RayToolSoftWare/TubeKit/System/CamPrecisionHelperParameter.xml#L28) lưu theo **radian (`pi/2`)**, và `NestringAngle = -0.785398163397448` tại [Paramter.ini](file:///C:/RayToolSoftWare/TubeKit/MachineConfigParamters/Paramter.ini#L13) lưu theo **radian (`-pi/4`)**, trong khi `<AAxisTiltLimit>45</AAxisTiltLimit>` và `<CircleTubePointAngle>2</CircleTubePointAngle>` tại [UserParameter.xml](file:///C:/RayToolSoftWare/TubeKit/System/UserParameter.xml#L9-L19) lưu theo **độ (`°`)** mà không có hậu tố đơn vị trên tên thẻ.
- **Phương ngữ G-code đầu ra:** **LinuxCNC / RS274NGC mở rộng** cho bộ điều khiển Empower/Jiaqiang:
  - Khung chương trình: `G21` / `G90` / `G64 P0.065 Q0.00001` / `o<process_start> call` / `G92 X0 Y0 U0 Z0` / `M180 P0` ... `o<process_end> call` / `M02`.
  - Chương trình con **O-word**: `o<part_start>`, `o<combinpartstart>`, `o<layer_start>`, `o<profile_cutting>`, `o<avoidcontrol>`, `o<sidecenter>` / `o<twosidescenter>` / `o<threesidescenter>` (chu trình dò tâm ống), `o<slowstop_start>`, biến toàn cục có tên như `#<_NestingTowShapeAngleDis>`, mã `M311`, và điều khiển tia laser đồng bộ chuyển động **`M62/M63 P0` (fly-cut laser on/off), `M64/M65 P1` (fly-cut start/end), `M63/M62 P5` (fly micro-connection)**.

---

## 4. Ranh giới Khảo sát Tĩnh (`Residual Unknowns`) & Đề xuất Tiếp theo

1. **Thân hàm bên trong các phương thức bị ảo hóa `NecroBit` (`.NET Reactor`):** Bảng kiểu, chữ ký hàm, hằng số `Constant` (`0x0B`), cấu trúc `SaveData.dll` và luồng gọi ngoại biên (`MemberRef` / `ImplMap`) đã được giải mã `100%`; phần thân CIL chi tiết của các thuật toán bị ảo hóa trong `EmpowerTubeKitDataTool.dll`, `Anycad2023.dll` và `TubeKit.exe` chỉ nạp qua hook `clrjit.dll` lúc chạy và không được unpack theo nguyên tắc tuân thủ bảo vệ thương mại.
2. **Các hằng chuỗi nạp bằng `ldstr` (`#US` heap bị mã hóa):** Tên solver cụ thể truyền vào `Solver.CreateSolver(string)` (dù PE Import đã xác nhận liên kết trực tiếp `highs.dll`), địa chỉ/cổng mặc định của `LogUdpServer.Connect(string, int)` và mật khẩu truyền vào `ZipFile.set_Password` không nằm ở dạng văn bản tĩnh.
3. **Hướng khai thác an toàn & thực chất nhất cho `laser_asking`:** Kết hợp schema XML/DTO đã giải mã `100%` (`SaveData.dll` + `System/*.xml` + `CuttingHeadConfigParameter.xml` + `CamPrecisionHelperParameter.xml`) với đối chiếu hộp đen (`.xml` ↔ `.nc` LinuxCNC) trên các mẫu chuẩn trong `debug_output/` để chuẩn hóa post-processor 5 trục `(X, Y, Z, U, A)` và bộ kiểm tra va chạm nón cụt giải tích.
