#pragma once
#include "IAtomicFileStore.h"
namespace ltc::io {
class QtAtomicFileStore final : public IAtomicFileStore {
public:
  std::unique_ptr<IAtomicWrite> begin(const std::filesystem::path &) override;
  std::string read(const std::filesystem::path &,std::size_t maxBytes) override;
};
}
