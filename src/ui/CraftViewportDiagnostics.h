#pragma once
#include <QJsonObject>
class QMainWindow;
namespace ltc {
bool prepareCraftViewportDiagnostic(QMainWindow&);
QJsonObject craftViewportDiagnosticRecord(QMainWindow&);
}
