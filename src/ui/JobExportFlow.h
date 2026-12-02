#pragma once
#include <core/document_state.h>
#include <core/result_workflow.h>
#include <io/JobFile.h>
#include <QString>
#include <QStringList>
#include <memory>
namespace ltc {
struct PreparedJobExport {
  io::CamJobDocument document;
  DocumentToken token;
  LayerToken context;
};
struct JobExportReceipt {
  QString path;
  std::size_t bytes = 0;
};
} // namespace ltc
