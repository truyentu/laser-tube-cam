#include "JobFile.h"

namespace ltc::io {
JobWriteReceipt exportCamJobFile(IAtomicFileStore &store, const std::filesystem::path &path,
                                const CamJobDocument &document, const LtcpLimits &limits) {
    const auto bytes = encodeCamJob(document, limits);
    writeAtomically(store, path, bytes);
    return {bytes.size()};
}
CamJobDocument readCamJobFile(IAtomicFileStore &store, const std::filesystem::path &path,
                             const LtcpLimits &limits) {
    const auto bytes = store.read(path, limits.maxEncodedBytes);
    return decodeCamJob(bytes, limits);
}
}
