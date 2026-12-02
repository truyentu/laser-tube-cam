#include "QtAtomicFileStore.h"
#include <QFile>
#include <QSaveFile>
#include <algorithm>
#include <limits>

namespace ltc::io {
namespace {
QString filename(const std::filesystem::path &path) {
#ifdef _WIN32
  return QString::fromStdWString(path.native());
#else
  const auto &bytes=path.native();
  return QString::fromUtf8(bytes.data(),static_cast<qsizetype>(bytes.size()));
#endif
}
class QtWrite final : public IAtomicWrite {
public:
  explicit QtWrite(const std::filesystem::path &path):file_(filename(path)) {
    // Never fall back to truncating the old target when a temporary file is
    // unavailable. Successful commit provides whole-file atomic replacement.
    file_.setDirectWriteFallback(false);
    if (!file_.open(QIODevice::WriteOnly))
      throw FileStoreError(FileStoreErrorCode::OpenFailed,"Cannot open atomic project destination");
  }
  std::size_t write(std::string_view bytes) override {
    if (finished_ || bytes.size()>static_cast<std::size_t>((std::numeric_limits<qint64>::max)()))
      throw FileStoreError(FileStoreErrorCode::WriteFailed,"Invalid atomic write state or size");
    const auto count=file_.write(bytes.data(),static_cast<qint64>(bytes.size()));
    if (count<0) throw FileStoreError(FileStoreErrorCode::WriteFailed,"Cannot write temporary project file");
    return static_cast<std::size_t>(count);
  }
  bool commit() override {
    if (finished_) return false;
    const auto success=file_.commit();
    if (success) finished_=true;
    return success;
  }
  void cancel() noexcept override {
    if (!finished_) {file_.cancelWriting();finished_=true;}
  }
private:
  QSaveFile file_;
  bool finished_=false;
};
}
std::unique_ptr<IAtomicWrite> QtAtomicFileStore::begin(const std::filesystem::path &path) {
  return std::make_unique<QtWrite>(path);
}
std::string QtAtomicFileStore::read(const std::filesystem::path &path,std::size_t maxBytes) {
  QFile file(filename(path));
  if (!file.open(QIODevice::ReadOnly)) throw FileStoreError(FileStoreErrorCode::OpenFailed,"Cannot open project file");
  const auto initial=file.size();
  if (initial<0) throw FileStoreError(FileStoreErrorCode::ReadFailed,"Cannot determine project file size");
  if (static_cast<std::uint64_t>(initial)>maxBytes)
    throw FileStoreError(FileStoreErrorCode::LimitExceeded,"Project file exceeds encoded byte limit");
  std::string bytes;
  bytes.reserve(static_cast<std::size_t>(initial));
  while (!file.atEnd()) {
    // A file can grow after size(). Read in bounded chunks and recheck the cap.
    const auto chunk=file.read(64*1024);
    if (file.error()!=QFileDevice::NoError || (chunk.isEmpty() && !file.atEnd()))
      throw FileStoreError(FileStoreErrorCode::ReadFailed,"Cannot read complete project file");
    const auto count=static_cast<std::size_t>(chunk.size());
    if (count>maxBytes-std::min(bytes.size(),maxBytes))
      throw FileStoreError(FileStoreErrorCode::LimitExceeded,"Project file exceeds encoded byte limit");
    bytes.append(chunk.constData(),count);
  }
  return bytes;
}
}
