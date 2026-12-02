#pragma once
#include <QWidget>
namespace ltc {
class DocumentController;
// Capture-only vector fixture. This is deliberately separate from the actual
// OCCT viewer and must never be installed by ordinary application startup.
QWidget *createLayerReviewScene(DocumentController &, QWidget *parent);
}
