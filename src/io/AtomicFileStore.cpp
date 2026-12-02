#include "IAtomicFileStore.h"
namespace ltc::io {
void writeAtomically(IAtomicFileStore &store,const std::filesystem::path &path,std::string_view bytes) {
  auto write=store.begin(path);
  if (!write) throw FileStoreError(FileStoreErrorCode::OpenFailed,"Cannot start atomic project write");
  try {
    if (write->write(bytes)!=bytes.size())
      throw FileStoreError(FileStoreErrorCode::WriteFailed,"Project file was not written completely");
    if (!write->commit()) throw FileStoreError(FileStoreErrorCode::CommitFailed,"Cannot commit project file");
  } catch (...) {
    write->cancel();
    throw;
  }
}
}
