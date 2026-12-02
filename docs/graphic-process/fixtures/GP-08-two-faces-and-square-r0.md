# GP-08 — fixtures two faces và sharp rectangles

2026-11-19. Diagnostic geometry inputs, **không phải Flycut implementation**.
[Definition](../../../debug_output/gp08-branches-20261119/create-fixtures.tcl) /
[runner](../../../debug_output/gp08-branches-20261119/run-fixtures.cmd) /
[DRAW log](../../../debug_output/gp08-branches-20261119/fixture-log.txt).
Existing installed DRAW console, hai checkshape valid/hai STEP Write Done.
Log có inherited Tk `invalid command name tcl_findLibrary`; giữ nguyên warning,
không coi toàn console không có lỗi. Console đã exit; không mở GUI mới.

Cả hai dùng mm: hollow tube outerX/Y[-40,40],Z[0,200]; innerX/Y[-38,38],
Z[-1,201].80×80/R0/t2/L200, source extensionZ. Source axes không tự bằng UI axes.

| Fixture | STEP/SHA256 | Geometry và native qualification |
|---|---|---|
|Two faces|[STEP](../../../debug_output/tubekit-b02/fixtures/gp08-arc-two-faces-r0-20261119.step), `d5702a1960179183333eba2d3aaa683c9cf4fa4d3e689c6525366e764a6e590a`|16 Ø12:8 trên+Y (X±20/Z40,80,120,160),8 trên+X (Y±20/sameZ). CylindersR6/H6 qua wall, start37. Volume≈121181mm³. Native Auto preview Width200×80 không phù hợp; explicitZ nhận80×80/R0/t2/L200. Select all hole chọn16. Lượt đầuOFF/crash giữ lịch sử; cặp mớiOFF/ON đều2groups,2verifiedUndos. Fixture chưa phân biệt tác dụng Surface.|
|Sharp rectangles|[STEP](../../../debug_output/tubekit-b02/fixtures/gp08-square-array-r0-20261119.step), `f194fc388d1bd7ac35ce2c9f9d3bfef5112098f5514a7e508ac3ea81c6437aa3`|8 holes12×20mm,2×4/pitch40 trên+Y. CenterX±20/Z40,80,120,160; cutterbox(x−6,37,z−10),12×6×20. Volume120960mm³. Native explicitZ nhận80×80/R0/t2/L200; chọn8holes/ends excluded. Square1mm/X/Y đềuonegroup; start/sub-label order khác, Cancel/2Undos verified.|

Không có chamfered counterexample trong hai file. Manual không hỗ trợ chamfered
rectangles là MANUAL fact; chưa có live rejection ở đây.
[Latest native report](../native-evidence/GP-08-surface-square-20261119.md); [historical branches](../native-evidence/GP-08-branches-20261119.md).
