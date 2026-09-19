#pragma once

#include "cut_feature.h"
#include "math_types.h"
#include "types.h"

namespace ltc {

// Normal đơn vị trong mặt phẳng unwrap (u,v), trỏ về phía VẬT LIỆU PHẾ.
//
// Quy ước hình học, kiểm chứng bằng tay trên hình vuông đơn vị:
//   Đường đi (0,0)→(0,1)→(1,1)→(1,0)→(0,0) cho signedArea() = +1,
//   tức CW theo types.h:6 ("signed area > 0 in Y-up 2D unwrapped space").
//   Trên cạnh (0,1)→(1,1): tangent = (1,0), nên {-t.y, t.x} = (0,+1) —
//   trỏ RA KHỎI lòng hình vuông.
//   => Với CW, {-t.y, t.x} là normal HƯỚNG RA NGOÀI.
//
// Do đó:
//   CutSide::Inner (phế nằm trong contour, ví dụ lỗ) → ngược {-t.y, t.x}
//   CutSide::Outer (phế nằm ngoài contour)           → thuận {-t.y, t.x}
// và cả hai đảo dấu khi dir == CCW.
//
// dir là THAM SỐ, không phải giả định hardcode: ToolpathStage hiện force CW
// (ToolpathStage.cpp:59-61), nhưng nếu điều đó đổi thì hàm này vẫn đúng.
// ContourDirection::Unknown được xử lý như CW.
//
// tangent phải là vector đơn vị. side không được là CutSide::Auto —
// gọi resolveCutSide() trước.
Vec2 wasteNormal(const Vec2& tangent, ContourDirection dir, CutSide side);

// Giải CutSide::Auto thành Inner hoặc Outer cụ thể. Không bao giờ trả Auto.
//
// Thứ tự ưu tiên:
//   1. userSetting != Auto  → tôn trọng lựa chọn của user
//   2. end cut / cope / miter → Outer (phế là remnant; part giữ đúng kích thước)
//   3. còn lại (lỗ, slot, cutout) → Inner (phế là slug bên trong contour)
//
// Engrave/Mark cũng đi qua đây nhưng CompensationStage bỏ qua chúng trước khi
// bù kerf (CompensationStage.cpp:44-47), nên giá trị trả về không được dùng.
CutSide resolveCutSide(const CutFeature& feature, CutSide userSetting);

} // namespace ltc
