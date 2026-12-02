#pragma once
#include "CamJobCodec.h"
#include "IAtomicFileStore.h"

namespace ltc::io {
struct JobWriteReceipt {
    std::size_t bytes = 0;
};
// Encodes the detached job before opening the destination; never acknowledges
// an editable document save. Receipt describes only the bytes committed here.
JobWriteReceipt exportCamJobFile(IAtomicFileStore &, const std::filesystem::path &,
                                const CamJobDocument &, const LtcpLimits & = {});
// Bounded read and strict validation return a detached, read-only job value.
CamJobDocument readCamJobFile(IAtomicFileStore &, const std::filesystem::path &,
                             const LtcpLimits & = {});
}
