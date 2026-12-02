# T10 — atomic output/read

Updated: **2026-11-14**. **T10 GREEN; M2–M4 GREEN; G4 OPEN.**

Đã triển khai `JobFile.h/.cpp` trực tiếp trong project theo Plan27 và technical
contract đã duyệt. Export validate/encode toàn bộ detached job trước khi mở
destination, gọi `writeAtomically`, rồi mới trả `JobWriteReceipt.bytes`. Read
truyền encoded-byte cap cho store và trả DTO qua strict `decodeCamJob`.
Không đổi atomic adapter, ProjectFile hoặc codec đã kiểm chứng ở T09.

## Verification thực tế

- Debug build `core_tests` và `atomic_store_tests` exit0, không compiler warning/error.
- **328/328 direct tests PASS:** core318 và atomic10. Bao gồm legacy project/codec
  compatibility và14 tests mới: JobFile11, JobFileDisk3.
- **21/21 CTest PASS:** JobFile11 + JobFileDisk3 + AtomicStore7. Đây là subset
  trùng direct suites, không cộng thêm vào328.
- Export success giữ clean/dirty và saved revision. Short write, null/open/write/
  commit exceptions và commit=false giữ destination cũ; chỉ cancel writer đã mở.
- Invalid/stale job, invalid extension và vượt encoded/path cap reject trước begin.
  Read bounded đúng cap, reject project kind, malformed JSON và unsupported normal
  law; không thay caller document.
- Hook thay detached DTO sau begin không thay bytes đã encode. Hook edit/New lúc
  commit không được acknowledgment revision mới: receipt thuộc đúng snapshot cũ.
- Disk QA dùng `QtAtomicFileStore`/`QSaveFile` thật: Unicode path, replace/read-back,
  bounded read và project-kind rejection. Store wrapper inject short write hoặc
  commit=false, rồi cancel QSaveFile temporary để chứng minh old on-disk bytes giữ
  nguyên. Đây là fault injection tại store seam, không phải lỗi OS hay power loss.
- Read-back qua actual reference consumer xác nhận x312, normal+Z và repeats2;
  không chỉ so sánh metadata/encoded bytes. Evidence directories mới được giữ
  dưới `debug_output/g4-t10-job-file-*`; không overwrite editable project fixture.
- **17/17 preserved pins** và **9/9 adapter/ProjectFile/codec input hashes** không
  đổi.4 source/test files đúng size caps;36 scanned function/test bodies ≤50 dòng,
  scoped whitespace PASS. CMake chỉ đăng ký source/test mới.

Exact source, test executable, input, log và disk file hashes:
[T10-EVIDENCE.json](T10-EVIDENCE.json). Pre-edit pins:
[T10-INPUTS.json](T10-INPUTS.json).

## TDD và inline review

Bootstrap compile RED vì chưa có `JobFile.h`. Stub runtime RED:11/11 JobFile và
3/3 JobFileDisk fail với `not implemented`; sau implementation tất cả GREEN.
Disk test build đầu thiếu include `LtcpFormat.h`; đã sửa test, build lại thành
công trước khi chạy runtime RED. Không ghi compile mistake này thành product bug.

Inline review kiểm encode hoàn tất trước begin, owned immutable bytes qua write,
receipt chỉ sau successful commit, error propagation/cancel và strict bounded
read. API không nhận mutable DocumentState hay current project path, không gọi
`commitSave`, không giữ controller/live document và không có Qt dependency trong
new IO API. Vì vậy file operation không tự clean document hoặc đổi project path.
Existing adapter đã đủ semantics; không thêm second atomic implementation.

## Boundary và bước tiếp theo

**M4 GREEN** kết hợp strict codec T09 với atomic output/read T10. M5 chưa khép:
**T02 UI-DELTA → T11 Qt Apply/Export binding → T12 final binary/desktop QA**.
T11 chịu trách nhiệm recheck UI token trước begin, current editable project path/
alias guard, destination chooser/Cancel và xử lý late receipt trong controller.
Không suy ra headless T10 đã chứng minh các UI guards này.

Production `RequiredCapabilityMissing`/QT-W11 review-only giữ nguyên. Current
product vẫn R43, SHA256
`C1E1F865BD8F7CBED82D6654AC689AA9B251D8A5A7C653A1D9EFE7CA0ACAD320`.
Không build/launch Qt product, input TubeKit, release production Export hoặc claim
desktop/visual/native/hardware acceptance. Không claim power-loss durability ngoài
QSaveFile. Không cần chạy lại geometry/persistence UI không bị thay đổi ở T10;
kết quả T09 của các target đó giữ nguyên là historical evidence.

Final inventory: user TubeKit PID19852 giữ nguyên; build/test processes đã thoát,
không agent-created GUI tồn đọng. Disk khoảng1.6GiB, reuse existing build tree.
Không agents/worktree/commit/delete/cleanup/install/approved/security/config edits.
