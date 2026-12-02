#pragma once
#include "IAtomicFileStore.h"
#include "LtcpFormat.h"
#include <core/document_state.h>

namespace ltc::io {
struct ProjectSaveReceipt {
  DocumentToken encodedToken;
  std::size_t bytes = 0;
  bool acknowledged = false;
};
// The snapshot must be the exact current authoring project. The destination is
// committed before (and independently of) acknowledgment of its runtime token.
ProjectSaveReceipt saveProjectFile(IAtomicFileStore &,const std::filesystem::path &,
                                  DocumentState &,const LtcpProject &,const LtcpLimits & = {});
// Returns a fully validated portable DTO. Runtime geometry restoration belongs
// to the controller's temporary-candidate adapter, before live replacement.
LtcpProject readProjectFile(IAtomicFileStore &,const std::filesystem::path &,const LtcpLimits & = {});
}
