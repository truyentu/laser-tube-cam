# Research: Kerf Compensation for Laser Tube Cutting CAM
Date: 2026-06-05
Topics: Offset direction logic, 2D unwrapped offset, corner handling

---

## H1. Offset Direction Logic: Inside (Hole) vs Outside (External Cut)

### Fundamental Concept

Kerf is the width of material vaporized by the laser beam. The beam center travels along the programmed path, removing material equally on both sides. Without compensation, a part cut to a 100mm design line will measure 100mm - kerf (undersized for outer contour, oversized for hole).

**Goal:** offset the toolpath by kerf/2 so the cut *edge* lands exactly on the design line.

```
Actual cut edge = programmed path ± kerf/2

For outer contour: offset OUTWARD by kerf/2  → part stays at design dimension
For inner contour: offset INWARD  by kerf/2  → hole stays at design dimension
```

### Direction Rules (Summary Table)

| Contour type  | Winding (std CAD) | Offset direction | Result                        |
|---------------|-------------------|------------------|-------------------------------|
| Outer boundary | CCW (positive)   | Outward (+d)     | Part is correct size          |
| Hole / cutout  | CW  (negative)   | Inward  (-d)     | Hole is correct size          |

Source confirmation: LightBurn documentation states explicitly:
> "Shapes that lie within other shapes on the same layer will have the offset direction inverted, to ensure that holes become the correct size."

And from Instructables/MakerCase:
> "For outside edges, the offset direction is to the outside, so the offset path is larger than the original.
>  For inside paths, the offset direction is to the inside, so the offset path is smaller than the original."

### Detecting Hole vs Outer Contour

Two reliable methods:

**Method 1: Signed area / winding**
```python
def signed_area(polygon):
    """Positive = CCW (outer), Negative = CW (hole) — standard math convention."""
    n = len(polygon)
    area = 0.0
    for i in range(n):
        j = (i + 1) % n
        area += polygon[i].x * polygon[j].y
        area -= polygon[j].x * polygon[i].y
    return area / 2.0

def is_hole(polygon):
    return signed_area(polygon) < 0.0
```

**Method 2: Point-in-polygon nesting**
A contour is a hole if it lies inside another contour. Use ray-casting or winding-number test to find the parent.

**Method 3: Clipper2 convention (recommended)**
Clipper2 normalizes output so that outer contours are CCW and holes are CW (Cartesian coordinates). If you use Clipper2 for the actual offset, this is handled automatically.

### G41/G42 Controller Compensation vs CAM-Based Compensation

#### Controller-Based (G41/G42)
```
G41 = cutter compensation LEFT  (tool is to the left of programmed path direction)
G42 = cutter compensation RIGHT (tool is to the right of programmed path direction)
G40 = cancel compensation
```

The controller intercepts the programmed path at runtime and offsets the tool position by the registered radius. The G-code contains the *nominal* part geometry; the machine adjusts in real time.

**Direction mapping for milling (2D, XY plane, viewed from above):**
- CCW outer contour + G41 → tool offsets left = outward → correct outer dimension
- CW hole          + G42 → tool offsets right = inward → correct hole dimension
- CCW outer contour + G42 → tool offsets right = inward → WRONG (undercut part)

**Activation rules for G41/G42:**
1. Must activate during a linear (G01) move, never during G00
2. Approach must provide at least one tool-radius of clearance before the part
3. Cancel (G40) before rapids, tool changes, or end of program
4. Lead-in and lead-out must be straight lines (not arcs)

**Pros of controller comp:**
- Same G-code works for different tool diameters (change offset register only)
- Adjusts for tool wear without reprogram
- Standard in industrial CNC

**Cons of controller comp:**
- Requires controller to support G41/G42 (not all laser controllers do)
- Lead-in/out geometry constraints
- Corner radius limitations: if tool radius > smallest part radius, controller alarms

#### CAM-Based Compensation (Pre-computed Offset)

The CAM system computes the offset contour geometrically before writing G-code. The output G-code already contains compensated coordinates. No G41/G42 in the output.

**Pros of CAM-based:**
- Works on any controller (even simple ones without comp support)
- No lead-in/out constraints from controller
- Full geometric control: can apply arc inserts at corners before output
- Simpler controller code (custom laser controller recommendation)
- Self-intersection can be detected and removed at CAM stage

**Cons of CAM-based:**
- G-code is tied to specific kerf value; changing kerf requires re-post
- Cannot compensate for tool wear at machine time

**For a custom laser tube cutting controller: use CAM-based.**
Pre-compute the offset contour in the unwrapped 2D space, output clean G-code, no G41/G42 needed.

---

## H2. Offset in Unwrapped 2D Space — Exact for Cylinder

### Why 2D Offset is Exact on a Cylinder

A cylinder is a *developable surface* — it can be unrolled into a flat plane without distortion. The mapping:

```
(u, v) → (R·cos(u/R), R·sin(u/R), v)
```

is an *isometric mapping*: it preserves distances and angles exactly. Therefore:

- A path on the cylinder has the same arc length as its image in the unwrapped plane.
- The normal direction to a curve in (u,v) maps to the normal direction on the cylinder.
- **Offsetting by distance d in (u,v) = offsetting by distance d on the 3D cylinder surface.**

This means the complete offset algorithm can operate in 2D (u,v) space, then wrap the result to 3D at the end. No approximation for cylindrical tubes.

### Unwrapping Convention

For a cylinder of radius R and length L:
```
u = arc length along circumference, range [0, 2πR)
v = axial position, range [0, L]

3D ← 2D:
  x = R · cos(u / R)
  y = R · sin(u / R)
  z = v

2D ← 3D:
  u = R · atan2(y, x)   (with proper quadrant / mod handling)
  v = z
```

### Offset a 2D Contour by Distance d

**Definition:** The parallel curve (offset curve) at distance d from a polygon P is the locus of points at perpendicular distance d from P's boundary, on the designated side.

For a polygonal contour (piecewise linear), the offset consists of:
- Each segment shifted perpendicular to itself by d
- Corners joined by arc insert (convex) or intersection trim (concave)

**Sign convention for offset distance:**
```
d > 0 → offset in the outward normal direction  (expand polygon)
d < 0 → offset in the inward normal direction   (shrink polygon)
```

For kerf compensation:
```
outer contour: d = +kerf/2   (expand)
hole contour:  d = -kerf/2   (shrink, i.e., make hole smaller)
```

If the contour is stored CCW (outer) or CW (hole), an *unsigned* kerf/2 can be applied with sign determined automatically by the winding direction — this is what Clipper2's ClipperOffset does.

### Segment Normal Computation

For a directed segment from point A to point B:
```python
def segment_outward_normal(A, B, is_ccw_polygon):
    dx = B.x - A.x
    dy = B.y - A.y
    length = sqrt(dx*dx + dy*dy)
    # Left normal (for CCW polygon, left normal = outward)
    nx = -dy / length
    ny =  dx / length
    if not is_ccw_polygon:  # CW polygon (hole): flip
        nx, ny = -nx, -ny
    return nx, ny
```

For a CCW polygon:
- Left normal = outward normal
- Offset segment: shift each endpoint by (nx * d, ny * d)

---

## H3. Offset at Corner (Sharp Corner Handling)

### The Corner Problem

When offsetting a polygon, adjacent offset segments do not generally connect cleanly at corners:

```
Convex corner (outside turn, angle < 180°):
  Offset segments diverge → GAP must be filled

Concave corner (inside turn, angle > 180°):
  Offset segments converge and intersect → OVERLAP must be trimmed
```

**Corner angle classification:**
```python
def corner_type(P_prev, P_curr, P_next, d):
    """
    Cross product of (P_prev→P_curr) × (P_curr→P_next)
    For CCW polygon with d > 0 (outward offset):
      cross > 0 → left turn  → concave corner (trim needed)
      cross < 0 → right turn → convex corner  (fill needed)
    """
    v1x = P_curr.x - P_prev.x;  v1y = P_curr.y - P_prev.y
    v2x = P_next.x - P_curr.x;  v2y = P_next.y - P_curr.y
    cross = v1x * v2y - v1y * v2x
    return "concave" if cross > 0 else "convex"
```

### Strategy 1: Arc Insert (Fillet) — Preferred for Laser

At convex corners, insert a circular arc of radius d centered at the original vertex. This is the smoothest option and eliminates velocity discontinuity.

```
Arc properties:
  Center:  original corner vertex P_curr
  Radius:  |d| (= kerf/2)
  From:    end of offset segment i   (call it E_i)
  To:      start of offset segment i+1 (call it S_{i+1})
  Direction: sweeps around the outside of the corner
```

```python
def convex_corner_arc(P_curr, E_i, S_next, d):
    """
    Insert arc at convex corner.
    Returns list of arc points (discretized) or arc parameters.
    """
    # Arc center is the original vertex
    center = P_curr
    radius = abs(d)

    # Start angle and end angle
    angle_start = atan2(E_i.y - center.y, E_i.x - center.x)
    angle_end   = atan2(S_next.y - center.y, S_next.x - center.x)

    # Sweep direction: for outward offset of CCW polygon,
    # convex corner → sweep CW (angle decreases)
    # Adjust sweep direction based on offset sign and polygon winding

    return Arc(center, radius, angle_start, angle_end, cw=True)
```

**Discretization for G-code output:**
For output as line segments, approximate the arc with N segments where the chord deviation ≤ tolerance:
```python
N = max(3, ceil(abs(sweep_angle) / arccos(1 - tolerance / radius)))
```

Or output as a true G02/G03 arc command if controller supports it.

### Strategy 2: Miter (Extend to Intersection) — Sharp Spike

Extend both offset segments until they meet. Simple but produces a spike at sharp corners. The spike length grows as 1/sin(θ/2) where θ is the interior angle. Apply a miter limit: if spike distance > miter_limit * d, fall back to arc insert.

```python
def convex_corner_miter(E_i, direction_i, S_next, direction_next, miter_limit, d):
    """
    Find intersection of extended offset segments.
    E_i + t * direction_i == S_next + s * direction_next  (solve for t, s)
    """
    # 2x2 linear system
    dx = S_next.x - E_i.x
    dy = S_next.y - E_i.y
    denom = direction_i.x * direction_next.y - direction_i.y * direction_next.x
    if abs(denom) < 1e-9:
        return None  # parallel segments, no intersection
    t = (dx * direction_next.y - dy * direction_next.x) / denom

    miter_point = Point(E_i.x + t * direction_i.x, E_i.y + t * direction_i.y)

    # Check miter distance
    miter_dist = distance(P_curr, miter_point)
    if miter_dist > miter_limit * abs(d):
        return None  # Exceeded limit → fall back to arc

    return miter_point
```

### Strategy 3: Square / Truncate

Cap convex corners with a flat line perpendicular to the angle bisector. Less common for laser paths.

### Concave Corner Handling: Trim Intersection

At concave corners, offset segments overlap. Find their intersection and trim both segments to that point.

```python
def concave_corner_trim(seg_i_end, seg_i_direction,
                        seg_next_start, seg_next_direction):
    """
    Find intersection of the two offset segments (extended backward/forward).
    Return the intersection point; both segments are truncated there.
    Same math as miter intersection, different geometric meaning.
    """
    # ... same line-line intersection ...
    # Intersection IS the new corner point (no inserted geometry)
    return intersection_point
```

### Self-Intersection (Loop) Removal

For complex contours or large offset distances, the offset polygon may develop self-intersecting loops — regions that fold back on themselves. These must be removed or they produce invalid toolpaths (the laser would re-cut material).

**Detection:** A loop forms when two non-adjacent offset segments cross each other.

**Removal algorithm (winding-rule based):**
1. Find all self-intersections in the offset polygon.
2. Split the polygon at each intersection to form sub-polygons.
3. Retain only sub-polygons whose winding matches the intended direction (NonZero or EvenOdd rule).
4. Discard interior loops (they have opposite winding to the parent).

**Practical approach — use Clipper2:**
Clipper2's `ClipperOffset` class implements all of the above internally:
- Computes per-segment offsets
- Handles arc/miter/square join styles
- Runs a union clip operation after offsetting to remove self-intersections
- Normalizes output winding (CCW outer, CW holes)

```cpp
// Clipper2 C++ example
#include "clipper2/clipper.h"
using namespace Clipper2Lib;

Paths64 OffsetContour(const Path64& path, double delta,
                      JoinType join = JoinType::Round,
                      EndType end  = EndType::Polygon) {
    ClipperOffset co;
    co.AddPath(path, join, end);
    Paths64 result;
    co.Execute(delta, result);
    return result;
}

// For kerf compensation:
// outer contour (CCW): delta = +kerf/2
// hole contour  (CW) : delta = +kerf/2  ← Clipper2 handles direction via winding
//   (Clipper2 convention: positive delta expands CCW, shrinks CW holes — both correct)
```

**Clipper2 JoinType options:**
- `JoinType::Round`  → arc insert (recommended for laser)
- `JoinType::Miter` → miter extension
- `JoinType::Square` → truncate

---

## Complete CAM-Based Kerf Compensation Algorithm

### Full Pseudocode

```python
def apply_kerf_compensation(contours, kerf_width):
    """
    contours: list of 2D polygons in unwrapped (u,v) space
              each polygon: list of (u, v) points
              winding: CCW = outer boundary, CW = hole
    kerf_width: total kerf (beam width), in mm
    returns: list of offset contours in (u,v) space
    """
    d = kerf_width / 2.0
    result = []

    for contour in contours:
        area = signed_area(contour)

        if area > 0:  # CCW = outer boundary
            offset_d = +d   # expand outward
        else:          # CW = hole
            offset_d = -d   # contract inward (shrink hole)

        offset_contour = offset_polygon(contour, offset_d)
        result.append(offset_contour)

    return result


def offset_polygon(polygon, d, join_type='arc', miter_limit=2.0):
    """
    Offset a single closed polygon by distance d.
    d > 0: expand (move edges outward for CCW polygon)
    d < 0: contract
    join_type: 'arc', 'miter', or 'square'
    """
    n = len(polygon)

    # Step 1: Compute offset segments
    offset_segments = []
    for i in range(n):
        A = polygon[i]
        B = polygon[(i + 1) % n]
        nx, ny = left_normal(A, B)  # unit left normal
        # Shift segment outward by d
        A_off = Point(A.x + nx * d, A.y + ny * d)
        B_off = Point(B.x + nx * d, B.y + ny * d)
        offset_segments.append((A_off, B_off))

    # Step 2: Connect segments at corners
    result_points = []
    for i in range(n):
        seg_curr = offset_segments[i]
        seg_next = offset_segments[(i + 1) % n]
        P_corner = polygon[(i + 1) % n]

        # End of current segment
        E = seg_curr[1]
        # Start of next segment
        S = seg_next[0]

        cross = cross_product(
            direction(seg_curr[0], seg_curr[1]),
            direction(seg_next[0], seg_next[1])
        )

        # For CCW polygon with d > 0:
        # cross < 0 → convex corner (gap) → insert geometry
        # cross > 0 → concave corner (overlap) → trim

        is_convex = (cross * d < 0)  # accounts for sign of d

        result_points.append(E)

        if is_convex:
            if join_type == 'arc':
                arc_pts = make_arc(P_corner, E, S, abs(d))
                result_points.extend(arc_pts)
            elif join_type == 'miter':
                m = find_miter_point(E, direction(seg_curr),
                                     S, direction(seg_next),
                                     miter_limit, abs(d), P_corner)
                if m:
                    result_points.append(m)
                else:
                    # Miter exceeded limit, fall back to arc
                    arc_pts = make_arc(P_corner, E, S, abs(d))
                    result_points.extend(arc_pts)
            else:  # square
                result_points.append(bisector_cap(P_corner, E, S, abs(d)))
        else:
            # Concave: trim to intersection
            inter = line_intersection(seg_curr[0], seg_curr[1],
                                      seg_next[0], seg_next[1])
            if inter:
                # Replace E and S with intersection
                result_points[-1] = inter  # overwrite E
                # S will be skipped (next iteration starts from inter)
            # else: nearly parallel, keep E as-is

    # Step 3: Remove self-intersections (for large offsets)
    result_points = remove_self_intersections(result_points)

    return result_points


def make_arc(center, from_pt, to_pt, radius, max_chord_error=0.01):
    """Discretize arc at corner into line segments."""
    a1 = atan2(from_pt.y - center.y, from_pt.x - center.x)
    a2 = atan2(to_pt.y - center.y, to_pt.x - center.x)

    # Determine sweep direction (same as polygon winding)
    sweep = normalize_angle(a2 - a1)  # [-π, π]

    n_segs = max(2, ceil(abs(sweep) / acos(1 - max_chord_error / radius)))

    pts = []
    for k in range(1, n_segs):
        angle = a1 + sweep * k / n_segs
        pts.append(Point(center.x + radius * cos(angle),
                         center.y + radius * sin(angle)))
    pts.append(to_pt)
    return pts


def remove_self_intersections(points):
    """
    Remove self-intersecting loops from an offset polygon.
    Simple approach: use winding rule to keep only the main loop.

    Production approach: use Clipper2 union on the offset polygon:
      result = Clipper2.Union([offset_polygon], FillRule.NonZero)
    """
    # Simple O(n^2) loop detection for moderate polygon sizes:
    n = len(points)
    for i in range(n - 1):
        for j in range(i + 2, n - 1):
            if i == 0 and j == n - 1:
                continue
            inter = segment_intersection(points[i], points[i+1],
                                         points[j], points[j+1])
            if inter:
                # Remove the loop between i+1 and j (inclusive)
                # Keep the shorter sub-polygon (the main contour)
                loop_len = j - i
                main_len = n - loop_len
                if main_len >= loop_len:
                    # Remove the loop: splice points[i+1..j]
                    points = points[:i+1] + [inter] + points[j+1:]
                else:
                    # The "loop" is actually the main body; keep it
                    points = [inter] + points[i+1:j+1] + [inter]
                return remove_self_intersections(points)  # recurse
    return points
```

### Integration Point for Tube Cutting

```python
def generate_compensated_toolpath(design_contours_3d, tube_radius, kerf):
    """
    Full pipeline: 3D design → compensated 2D toolpath → back to 3D
    """
    result_3d = []

    for contour_3d in design_contours_3d:
        # 1. Unwrap: 3D → 2D (u,v)
        contour_2d = unwrap_to_2d(contour_3d, tube_radius)

        # 2. Classify winding
        area = signed_area(contour_2d)
        is_outer = (area > 0)

        # 3. Apply kerf compensation in 2D (EXACT for cylinder)
        d = kerf / 2.0 if is_outer else -kerf / 2.0
        compensated_2d = offset_polygon(contour_2d, d, join_type='arc')

        # 4. Remove self-intersections
        # (handled inside offset_polygon or via Clipper2)

        # 5. Wrap back: 2D → 3D
        compensated_3d = wrap_to_3d(compensated_2d, tube_radius)
        result_3d.append(compensated_3d)

    return result_3d
```

### Rectangular Tube Note

For rectangular tubes, the developable mapping is exact per face (each flat face unwraps perfectly). At the bend corners (edges of the tube), the laser path transitions between faces. The offset is exact on each face independently. At the corner line itself, the transition is a geometric approximation — the offset contour must be clipped to each face's boundary and joined at the edge line. For typical laser kerf widths (0.1–0.5mm), this corner error is negligible unless the cut path runs exactly along a tube edge.

---

## Summary of Recommended Approach for Custom Controller

| Decision | Recommendation | Reason |
|----------|---------------|--------|
| Comp method | CAM-based (pre-offset) | No G41/G42 needed, simpler controller |
| Direction detection | signed_area() winding | Robust, O(n) |
| Offset space | 2D (u,v) unwrapped | Mathematically exact for cylinder |
| Corner join | Arc insert (Round) | Smooth path, no velocity spike |
| Self-intersection | Clipper2 union | Battle-tested, handles all cases |
| Library | Clipper2 (C++ or C#) | Free, open source, polygon offset built-in |

---

## References

- Clipper2 documentation: https://www.angusj.com/clipper2/Docs/Overview.htm
- LightBurn kerf offset: https://docs.lightburnsoftware.com/2.1/Guides/Test-KerfOffset
- MakerCase kerf correction: https://www.instructables.com/Kerf-Correction-for-Laser-Cutting-With-MakerCase
- G41/G42 reference: https://gcodetutor.com/gcode-tutorial/g41-g42-cutter-compensation.html
- Parallel curve (Wikipedia): https://en.wikipedia.org/wiki/Parallel_curve
- MachineMetrics cutter compensation: https://www.machinemetrics.com/blog/cutter-compensation
