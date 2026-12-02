# View R51 fixture boundary

R51 did not add a new TubeKit geometry fixture. The fresh TubeKit capture uses
the user-owned native scene (`Circle D100_MNest2`, existing result rows and
native placement context), while the Qt approved target uses the MM-R02-P2
schematic scene and the product uses an OCCT/controller fixture. The source
geometry file, camera state and native placement bytes are not available as a
reproducible project fixture in this revision.

Therefore R51 records full scene/raster comparison as `CONTEXT_MISMATCH` and
does not alter units, camera transforms, geometry or image tolerances to force a
match. Regional control/workflow checks remain valid and are reported separately
from scene parity.
