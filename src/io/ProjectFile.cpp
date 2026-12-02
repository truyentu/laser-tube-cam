#include "ProjectFile.h"
namespace ltc::io {
ProjectSaveReceipt saveProjectFile(IAtomicFileStore &store,const std::filesystem::path &path,
                                  DocumentState &state,const LtcpProject &snapshot,const LtcpLimits &limits) {
  if (snapshot.project!=state.project()) throw DocumentStateError("Save snapshot is not the current authoring document");
  const auto token=state.token();
  const auto bytes=encodeProject(snapshot,limits);
  writeAtomically(store,path,bytes);
  return {token,bytes.size(),state.commitSave(token)};
}
LtcpProject readProjectFile(IAtomicFileStore &store,const std::filesystem::path &path,const LtcpLimits &limits) {
  const auto bytes=store.read(path,limits.maxEncodedBytes);
  return decodeProject(bytes,limits);
}
}
