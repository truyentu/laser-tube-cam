# Spec 08: Machine Kinematics & Post-Processor

---

## 1. Machine Kinematics

### 1.1 Mục tiêu

Chuyển toolpath points (surface coordinates) → machine axis values (X, A, Y, Z).

```
CLPoint trên tube surface
    │
    ├── XA  (round tube): X = axial, A = angle
    ├── XYA (rect tube):  X = axial, A = angle, Y = head height
    └── XYZA (any):       + Z = standoff control
```

### 1.2 XA Transform (2-Axis — Round Tube)

```cpp
MachinePoint toXA(const CLPoint& cl, const TubeProfile& tube) {
    MachinePoint mp;
    mp.X = cl.x;                                    // axial position (mm)
    mp.A = cl.a;                                    // rotation (degrees)
    // Y = 0 (fixed head height = tube radius + standoff)
    // Z = constant standoff
    mp.F = cl.feedrate;
    mp.P = cl.power;
    return mp;
}
```

Standoff (khoảng cách nozzle-surface) = constant = machine.defaultStandoff.
Head height cố định = tube.outerRadius + standoff.

### 1.3 XYA Transform (3-Axis — Rectangular Tube)

Ống vuông: head height thay đổi theo face đang cắt.

```cpp
MachinePoint toXYA(const CLPoint& cl, const TubeProfile& tube,
                   const MachineConfig& machine) {
    MachinePoint mp;
    mp.X = cl.x;
    mp.A = cl.a;    // rotation angle
    
    // Y = khoảng cách từ tube center đến surface tại angle A
    // Round: Y = R (constant)
    // Rect: Y thay đổi theo face
    mp.Y = computeHeadHeight(cl.a, tube, machine.defaultStandoff);
    
    mp.F = cl.feedrate;
    mp.P = cl.power;
    return mp;
}

double computeHeadHeight(double angleDeg, const TubeProfile& tube, double standoff) {
    // Xác định face/corner tại angle
    // Face: Y = half_width hoặc half_height (tùy face) + standoff
    // Corner: Y = cornerRadius center distance + standoff (varies with angle)
    
    double angleRad = angleDeg * M_PI / 180.0;
    int segment = classifyAngle(angleDeg, tube);  // face 0-3 or corner 0-3
    
    if (isFlat(segment)) {
        // Flat face: constant Y cho toàn face
        return faceDistance(segment, tube) + standoff;
    } else {
        // Corner arc: Y varies smoothly
        double localAngle = angleInCorner(angleDeg, segment, tube);
        double r = tube.cornerRadius;
        Vec2 center = cornerCenter(segment, tube);
        return center.length() + r * cos(localAngle) + standoff;  // simplified
    }
}
```

### 1.4 XYZA Transform (4-Axis)

Thêm Z axis cho standoff control (ví dụ: adjust theo surface curvature hoặc material thickness):

```cpp
MachinePoint toXYZA(const CLPoint& cl, const TubeProfile& tube,
                    const MachineConfig& machine) {
    MachinePoint mp = toXYA(cl, tube, machine);
    mp.Z = cl.z;  // standoff có thể thay đổi (default = machine.defaultStandoff)
    return mp;
}
```

---

## 2. Feedrate Scaling

### 2.1 Vấn đề

Rotation axis (A) có velocity limit khác linear axes. Khi contour yêu cầu rotation nhanh (ví dụ: feature nhỏ ở xa trục → A thay đổi nhiều trên khoảng X nhỏ), cần giảm feedrate.

### 2.2 Surface Speed vs Axis Speed

```
Surface feedrate F_surface = mm/min (tốc độ cắt thực trên bề mặt ống)

Tại mỗi segment:
  ΔX = thay đổi axial position (mm)
  ΔA = thay đổi rotation (degrees)
  ΔS = arc length trên surface (mm) = sqrt(ΔX² + (ΔA × π/180 × R)²)

Axis velocities required:
  V_X = F_surface × ΔX / ΔS      (mm/min)
  V_A = F_surface × ΔA / ΔS      (deg/min)

Nếu V_A > machine.aAxis.maxVelocity:
  → Scale down: F_actual = F_surface × (machine.aAxis.maxVelocity / V_A)
```

### 2.3 Algorithm

```cpp
void scaleFeedrates(ToolpathSet& paths, const MachineConfig& machine,
                    const TubeProfile& tube) {
    for (auto& path : paths.paths) {
        for (int i = 1; i < path.points.size(); i++) {
            auto& prev = path.points[i-1];
            auto& curr = path.points[i];
            
            if (curr.pointType == CLPoint::Rapid) continue;
            
            double dx = curr.x - prev.x;
            double da = curr.a - prev.a;
            
            // Handle wrap-around
            if (da > 180) da -= 360;
            if (da < -180) da += 360;
            
            double ds = sqrt(dx*dx + pow(da * M_PI/180 * tube.outerRadius, 2));
            if (ds < 1e-6) continue;
            
            double requiredVx = curr.feedrate * fabs(dx) / ds;
            double requiredVa = curr.feedrate * fabs(da) / ds;
            
            double scaleX = (requiredVx > machine.xAxis.maxVelocity) ?
                machine.xAxis.maxVelocity / requiredVx : 1.0;
            double scaleA = (requiredVa > machine.aAxis.maxVelocity) ?
                machine.aAxis.maxVelocity / requiredVa : 1.0;
            
            double scale = std::min(scaleX, scaleA);
            if (scale < 1.0) {
                curr.feedrate *= scale;
            }
        }
    }
}
```

### 2.4 Corner Slowdown

Tại sharp corners (góc ngoặt lớn), acceleration limit yêu cầu giảm tốc:

```
Tại mỗi corner:
  angle_change = góc giữa segment trước và sau
  
  Nếu angle_change > threshold (30°):
    Giảm feedrate tại corner point
    F_corner = F_nominal × cos(angle_change / 2)
    
  Minimum feedrate = 10% F_nominal (tránh dừng hẳn)
```

---

## 3. Singularity Handling (0°/360° Wrap-Around)

### 3.1 Vấn đề

Khi contour đi qua A = 0° (hoặc 360°), rotation axis phải wrap:
- Naive: A goes 359° → 0° = move 359° backward (WRONG)
- Correct: A goes 359° → 360° (or equivalently continuous unwrap)

### 3.2 Solution: Continuous Angle

```cpp
void unwrapAngles(Toolpath& path) {
    // Ensure A values are continuous (no 360° jumps)
    for (int i = 1; i < path.points.size(); i++) {
        double diff = path.points[i].a - path.points[i-1].a;
        if (diff > 180)  path.points[i].a -= 360;
        if (diff < -180) path.points[i].a += 360;
    }
    // After unwrap: A can be > 360 or < 0 — that's OK for machine
    // Most controllers handle continuous A (no hard limit on rotations)
}
```

### 3.3 Machine Rotation Limit

Nếu machine có rotation limit (ví dụ: cable wrap, max ±720°):
```
Sau khi continuous unwrap:
  Nếu A_max - A_min > 720° → impossible without retract & rewind
  → Insert rewind move: retract, rapid rotate back, approach
```

MVP: assume continuous rotation (no limit). Nếu controller có limit → post-processor handle.

---

## 4. Chuck Avoidance Zone

```cpp
struct ChuckZone {
    double gripLength;      // mm — features không được ở đây
    double safeMargin;      // mm — thêm margin (thường 2-5mm)
};

void validateChuckZone(const ToolpathSet& paths, const MachineConfig& machine) {
    double minX = machine.chuckGripLength + safeMargin;
    for (auto& path : paths.paths) {
        for (auto& pt : path.points) {
            if (pt.x < minX && pt.pointType != CLPoint::Rapid) {
                warnings.push_back("Feature trong chuck zone at X=" + 
                    std::to_string(pt.x));
            }
        }
    }
}
```

---

## 5. Post-Processor Interface

### 5.1 IPostProcessor

```cpp
// postprocessor/api/IPostProcessor.h
// MachinePoint, MachineToolpathSet defined in core/ (see spec-01 §8)

struct PostProcessorConfig {
    std::string     name;
    std::string     fileExtension;      // ".nc", ".gcode", ".ngc"
    int             decimals;           // coordinate precision (3-4)
    bool            absoluteMode;       // G90 vs G91
    bool            metricMode;         // G21 (mm) vs G20 (inch)
    std::string     lineEnding;         // "\n" or "\r\n"
};

class IPostProcessor {
public:
    virtual ~IPostProcessor() = default;
    
    virtual PostProcessorConfig config() const = 0;
    
    // Generate complete G-code program
    // Returns Result: success = G-code string, error = description of failure
    virtual Result<std::string, std::string> generate(
        const MachineToolpathSet& paths,
        const MachineConfig& machine,
        const TubeProfile& tube) = 0;
    
    // Individual sections (for testing/debugging)
    virtual std::string header(const TubeProfile& tube) = 0;
    virtual std::string rapidMove(const MachinePoint& target) = 0;
    virtual std::string linearMove(const MachinePoint& target) = 0;
    virtual std::string pierceSequence(const MachinePoint& pos) = 0;
    virtual std::string laserOn(double power, double freq = 0) = 0;
    virtual std::string laserOff() = 0;
    virtual std::string footer() = 0;
};
```

### 5.2 Custom Post-Processor (MVP)

Cho controller tự phát triển (STM32H743 / LinuxCNC compatible):

```cpp
// postprocessor/custom/CustomPostProcessor.h

class CustomPostProcessor : public IPostProcessor {
public:
    PostProcessorConfig config() const override {
        return {
            .name = "Custom Tube Laser",
            .fileExtension = ".nc",
            .decimals = 3,
            .absoluteMode = true,
            .metricMode = true,
            .lineEnding = "\n"
        };
    }
    
    std::string generate(const ToolpathSet& paths, 
                         const MachineConfig& machine,
                         const TubeProfile& tube) override;
};
```

### 5.3 G-code Output Format (Custom)

```gcode
; --- Header ---
%
O1000 (TUBE-CUT-JOB)
G21 (metric)
G90 (absolute)
G94 (feed per minute)

; --- Tube info ---
; TUBE: ROUND R=30.000 L=1000.000 WALL=2.000

; --- Feature 1: CircularHole ---
; FEATURE: 1 CircularHole Pierce=(100.000, 45.000)
G0 X100.000 A45.000         ; rapid to pierce point
M10                          ; gas ON
G4 P200                      ; dwell 200ms (pre-pierce)
M3 S1000                     ; laser ON, power 1000W
G4 P50                       ; pierce dwell 50ms
; lead-in arc
G1 X100.500 A44.800 F2000   ; lead-in
G1 X101.000 A44.500 F2000
; cut contour
G1 X101.200 A44.200 F3000   ; cutting
G1 X101.500 A43.800 F3000
...
; lead-out (overcut)
G1 X100.500 A44.800 F2000   ; overcut overlap
M5                           ; laser OFF
M11                          ; gas OFF
G0 Z10.000                   ; retract

; --- End ---
M30
%
```

### 5.4 M-codes (Custom Controller)

| M-code | Function |
|--------|----------|
| M3 Sxxxx | Laser ON, power = xxxx W |
| M5 | Laser OFF |
| M10 | Assist gas ON |
| M11 | Assist gas OFF |
| M30 | Program end |
| G4 Pxxx | Dwell xxx milliseconds |

### 5.5 Post-Processor Registry

```cpp
class PostProcessorRegistry {
    std::map<std::string, std::function<std::unique_ptr<IPostProcessor>()>> registry_;
public:
    void registerPost(const std::string& name, auto factory);
    std::unique_ptr<IPostProcessor> create(const std::string& name);
    std::vector<std::string> availableNames() const;
};

// Registration at startup:
// registry.registerPost("custom", []{ return std::make_unique<CustomPostProcessor>(); });
// registry.registerPost("linuxcnc", []{ return std::make_unique<LinuxCncPost>(); });  // future
```

---

## 6. Kinematics Stage

```cpp
class KinematicsStage {
public:
    struct Input {
        ToolpathSet&        orderedPaths;   // from ordering stage (surface coords)
        TubeProfile         profile;
        MachineConfig       machine;
        ISurfaceMapper&     mapper;
    };
    
    struct Output {
        bool                    success;
        std::string             errorMessage;
        MachineToolpathSet      machinePaths;   // machine axis coords
        std::vector<std::string> warnings;      // velocity limits hit, chuck zone, etc.
    };
    
    Output execute(const Input& input);
    
private:
    MachineToolpath convertPath(const Toolpath& path);
    void unwrapAngles(MachineToolpath& path);
    void scaleFeedrates(MachineToolpath& path);
    void validateLimits(const MachineToolpathSet& paths);
};
```

---

## 7. Post-Process Stage

```cpp
class PostProcessStage {
public:
    struct Input {
        MachineToolpathSet& machinePaths;
        TubeProfile         profile;
        MachineConfig       machine;
        std::string         postName;       // "custom", "linuxcnc", etc.
    };
    
    struct Output {
        bool                success;
        std::string         errorMessage;
        std::string         gcode;          // complete program text
        std::string         filename;       // suggested filename
        int                 lineCount;
        double              estimatedTime;  // seconds
    };
    
    Output execute(const Input& input, PostProcessorRegistry& registry);
};
```
