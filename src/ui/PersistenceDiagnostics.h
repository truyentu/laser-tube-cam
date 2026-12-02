#pragma once
class QMainWindow;
namespace ltc {
// Opt-in, debug-output-scoped binary restart test, separate from desktop input.
bool preparePersistenceDiagnostic(QMainWindow &);
}
