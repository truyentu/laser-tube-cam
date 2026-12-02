# Kiểm chứng kiến trúc controller laser công nghiệp

Ngày: 2026-11-08 (Asia/Bangkok). Phạm vi: đối chiếu tài liệu hãng với hướng Windows CAM/HMI → realtime controller → EtherCAT của `laser_asking`. Đây là kiểm chứng tài liệu, chưa phải kết quả chạy máy.

**Kết luận:** Hướng tách chức năng CAM/HMI khỏi motion/process realtime có tiền lệ công nghiệp rõ ràng. Hai PC là một cách triển khai; PC gắn motion card và IPC chạy realtime runtime cũng có sản phẩm thực tế. Chưa có bằng chứng đủ để xác nhận RayTools/EMPOWER dùng LinuxCNC hoặc IgH, hay cấu hình LinuxCNC + generic EtherCAT I/O của project đạt hiệu năng tương đương OEM.

## 1. Bằng chứng từ nhà sản xuất

| Hệ thống | Tài liệu xác nhận | Giới hạn kết luận |
|---|---|---|
| EMPOWER XC4000T2 | Manual §1.3–1.3.2, trang in 12–14: EDM3000 là PC motion-control realtime; IPC-E4000 là upper IPC tùy chọn; hệ có EtherCAT, PWM và giao diện điều cao điện dung. | Xác nhận phân lớp upper/controller. Manual không xác định OS, LinuxCNC hay IgH. [Manual hãng](https://www.empower.cn/uploads/upload/20250522/XC4000T%202.0%E7%AE%A1%E5%88%87%E8%B0%83%E8%AF%95%E6%89%8B%E5%86%8C.pdf). Bản trích local: `raytools/xc4000t_zh_ts.txt`. |
| BOCHU FSCUT4000E | Manual V1.3.0, revision 2025-03-19: BMC228B tích hợp EtherCAT master, lắp PCIe trên host Windows. BCL4568E có PWM và analog output chuyên dụng. Xem trang in 1, 5, 7, 9, 13–14. | Đây là kiến trúc PC + motion/master card; không cần suy ra hai PC riêng. Không áp phần cứng model này cho mọi FSCUT. [Installation manual](https://d.fscut.com/wordpress-fscut/2024/03/FSCUT4000E-Installation-Manual-V1.3.pdf). |
| BOCHU FSCUT5000B/BH | Trang hãng mô tả controller EtherCAT cắt ống hai chuck, TubePro phối hợp TubesT; liệt kê height controller BCS210E và BCL4516E. | Xác nhận ví dụ cắt ống và phân chia phần mềm/process hardware; không xác định master card của model này từ manual 4000E. [Product page](https://www.bochu.com/pro_en/2-chuck-regular-tube-cutting-controller-fscut5000b/). |
| Quick Laser dùng Beckhoff | Case study 2020-11-10: IPC C6640, TwinCAT CNC, servo AX5000, EtherCAT I/O; EL2502 cho PWM và EL2262 oversampling cho flying cuts. | Xác nhận triển khai công nghiệp dùng PC-based CNC/EtherCAT và output chuyên dụng. Không chứng minh LinuxCNC/lcec có sẵn khả năng tương đương. [Case study](https://www.beckhoff.com/lt-lt/company/applications-and-references/open-cnc-system-optimizes-high-end-laser-cutting.html). |

TwinCAT 3 có realtime extension cho Windows, TwinCAT/BSD và Beckhoff RT Linux, với cơ chế scheduling/core riêng. Vì vậy, câu cũ “Windows không thể làm realtime, bắt buộc thêm Linux PC” cần giới hạn thành “ứng dụng Windows thông thường không tự cung cấp realtime runtime”. [TwinCAT Real-Time](https://infosys.beckhoff.com/content/1033/te1010_tc3_realtime_monitor/6828869003.html).

## 2. Phân loại các kết luận

| Nhận định | Kết quả | Độ tin cậy / căn cứ |
|---|---|---|
| HMI và realtime motion/process có vai trò khác nhau | Được hỗ trợ bởi các hệ trên | Cao; đối chiếu nhiều hãng. Đây là tổng hợp kiến trúc, không phải yêu cầu mọi hãng dùng cùng topology. |
| Mọi controller laser công nghiệp đều có hai PC | Sai nếu khái quát | Cao; FSCUT4000E dùng host + PCIe card. |
| RayTools dùng LinuxCNC + IgH | Chưa xác minh | Tên file `Linux*`, macro G-code, DLL và IP trong bộ tham chiếu là dấu hiệu; chưa đủ nhận diện runtime, master stack hoặc protocol đang hoạt động. |
| LinuxCNC + IgH/lcec là lựa chọn của project | Hướng thiết kế hiện có | Không phải bằng chứng về nội bộ OEM hoặc kết quả commissioning. |
| Generic EtherCAT I/O đủ cho mọi tốc độ cắt | Chưa chứng minh | Cần đo timing toàn chuỗi và đối chiếu dung sai, laser source, drive, terminal cụ thể. |
| EtherCAT không thể fly-cut nếu không thêm FPGA card | Kết luận cũ quá tuyệt đối | EL2262/XFC là phản ví dụ công nghiệp; vẫn cần output hardware và tích hợp controller phù hợp. Chưa khảo sát cấu tạo FPGA bên trong terminal. |
| E-stop tuyệt đối không thể qua EtherCAT | Kết luận cũ quá tuyệt đối | FSoE/TwinSAFE có safety communication được chứng nhận; ordinary DI/DO không tự trở thành safety I/O. |

## 3. Laser timing, height control và safety

**Laser timing:** Không đồng nhất chu kỳ bus với độ phân giải mọi output. EL2262 dùng oversampling và Distributed Clocks để xác định thời điểm từng sample. [EL2262 process data](https://infosys.beckhoff.com/content/1033/el2262/1909468427.html). Khả năng này cần master/driver hỗ trợ; không tự có khi thay bằng terminal bất kỳ.

LinuxCNC M62/M63 xếp hàng thay đổi digital output tại đầu lệnh motion tiếp theo, và cần HAL nối output tương ứng. Đây là semantics đồng bộ motion, chưa phải bảo đảm latency/jitter từ chương trình tới ánh sáng laser. [LinuxCNC M-codes](https://www.linuxcnc.org/docs/stable/html/gcode/m-code.html). Các ngưỡng tốc độ 6000/10000/12000 mm/min và sai số trong ghi chú cũ chưa được xác nhận bằng đo trên cấu hình project. Ví dụ LinuxCNC laser cũ dùng Mesa 7i92TF nên không xác minh cấu hình generic EtherCAT I/O.

**Height control:** Phải chốt thiết bị đo điện dung, vòng điều khiển và quyền điều khiển Z theo mode. Việc hãng có height controller không xác nhận đề xuất QC300 standalone hoặc tần số vòng lặp của nó. Không được mặc định LinuxCNC và height controller cùng điều khiển một servo Z mà chưa thiết kế arbitration/mode switching.

**Safety:** Có thể thiết kế bằng safety relay/hardwired hoặc certified safety controller/I/O/protocol phù hợp. TwinSAFE mô tả FSoE dùng black-channel transport và các thành phần safety. [TwinSAFE/FSoE](https://www.beckhoff.com/en-en/products/automation/twinsafe/). Đây không phải chứng nhận cho máy của project. Thu hồi kết luận cũ “laser OFF <5 ms là đạt IEC 62061”: chưa có tính toán/đo toàn chuỗi hay đánh giá safety function. M-code hoặc ordinary EtherCAT I/O không đủ để khẳng định E-stop đạt yêu cầu.

## 4. Áp vào trạng thái project

```text
CAM hiện tại (Windows/Qt/OCCT)
    → .ltcp dự kiến, trước Kinematics (ADR-002/003)
Machine HMI tương lai
    ↔ realtime CNC/process controller
       (ứng viên của project: LinuxCNC + IgH/lcec)
    → EtherCAT servo + I/O; laser timing và height integration cần chốt
```

- Preset `windows-cam` đang `BUILD_MACHINE_MODE=OFF` (`../CMakePresets.json`).
- Code giữ lại `../src/ui/LinuxCncComm.cpp` dùng `QTcpSocket` với handshake kiểu linuxcncrsh; port mặc định 5007 trong `MachineStatus.h`. gRPC/SSH/FTP trong tài liệu tham chiếu chưa phải implementation của layer này.
- ADR-002/003 đặt ranh giới `.ltcp` trước Kinematics. Serialization và workflow thủ công chưa hoàn thành; CAM hiện vẫn sinh/preview/export G-code.
- Chưa xác lập trong lần kiểm tra này một backend realtime đã triển khai, bộ HAL/INI theo máy, đo latency laser/servo, height-loop commissioning hay safety validation.

Hướng kiến trúc có cơ sở công nghiệp. Khả năng chạy sản xuất của project vẫn cần xác minh theo cấu hình thực, nhất là backend realtime, đồng bộ laser, quyền điều khiển Z và safety.

## 5. Phạm vi thay thế ghi chú cũ

Follow-up cùng ngày: đã render và kiểm tra trực quan ba trang manual local về bus/pulse topology và sensor input; xem [EDM3000/EDS3000 và height following](research-xc4000t-height-control-2026-11-08.md). Vai trò điều cao thuộc subsystem realtime; vị trí CPU thực thi toàn bộ thuật toán chưa xác định. Giới hạn screenshot ở ghi chú nghiên cứu ban đầu bên dưới không áp dụng cho lần render local này.

Tài liệu này ưu tiên cho các khẳng định về OEM LinuxCNC/IgH, giới hạn fly-cut/EtherCAT, timing/speed và E-stop trong `research-xc4000t-hardware.md`, `research-tubeHMI-architecture.md`, `research-ethercat-laser-architecture-verification.md` và `hardware-architecture-bom.md`. Các file cũ được giữ làm lịch sử nghiên cứu. Giữ nguyên quyết định tách CAM/Machine và hướng LinuxCNC của project; không tự chốt lại BOM hoặc đổi kiến trúc.

Nguồn kiểm tra: tài liệu hãng trực tuyến và bản manual local; không dùng snippet làm bằng chứng nhận diện runtime OEM. NotebookLM/Tavily/Deep Research không khả dụng trong phiên. PDF web không cung cấp screenshot nên chỉ xác minh nội dung text; chưa kiểm tra trực quan sơ đồ wiring. Chỉ sửa Markdown, không chạy build/test phần mềm hay kết nối hardware cho nghiên cứu này.
