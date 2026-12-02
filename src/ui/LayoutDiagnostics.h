#pragma once

class QMainWindow;

namespace ltc {
// Opt-in local report, enabled by the LTC_LAYOUT_REPORT environment variable.
void scheduleLayoutReport(QMainWindow& window);
}
