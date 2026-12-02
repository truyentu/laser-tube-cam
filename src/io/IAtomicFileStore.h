#pragma once
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>

namespace ltc::io {
enum class FileStoreErrorCode { OpenFailed, LimitExceeded, ReadFailed, WriteFailed, CommitFailed };
struct FileStoreError : std::runtime_error {
  FileStoreErrorCode code;
  FileStoreError(FileStoreErrorCode code,const char *message):std::runtime_error(message),code(code) {}
};
class IAtomicWrite {
public:
  virtual ~IAtomicWrite() = default;
  virtual std::size_t write(std::string_view) = 0;
  virtual bool commit() = 0;
  virtual void cancel() noexcept = 0;
};
class IAtomicFileStore {
public:
  virtual ~IAtomicFileStore() = default;
  virtual std::unique_ptr<IAtomicWrite> begin(const std::filesystem::path &) = 0;
  virtual std::string read(const std::filesystem::path &,std::size_t maxBytes) = 0;
};
// Returns only after a complete write and commit. Failure cancels the temporary
// write and must never make an old target disappear or alter its bytes.
void writeAtomically(IAtomicFileStore &,const std::filesystem::path &,std::string_view);
}
