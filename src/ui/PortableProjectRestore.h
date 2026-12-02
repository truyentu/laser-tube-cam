#pragma once
#include <core/tube_document.h>
#include <io/LtcpFormat.h>
namespace ltc {
TubeDocument reconstructPortableProject(const io::LtcpProject &);
}
