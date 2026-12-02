#include <geometry/api/GeometryFactory.h>
#include <geometry/api/ITubeAnalyzer.h>
#include <geometry/api/ISurfaceMapper.h>
#include <geometry/api/ICurveOperations.h>
#include <geometry/api/IStepReader.h>
#include <geometry/api/IDxfReader.h>
#include <geometry/api/IPartBuilder.h>
#include "OcctTubeAnalyzer.h"
#include "OcctSurfaceMapper.h"
#include "OcctCurveOperations.h"
#include "OcctStepReader.h"
#include "OcctPartBuilder.h"
#include "DxfReader.h"

namespace ltc {

std::unique_ptr<ITubeAnalyzer> GeometryFactory::createTubeAnalyzer() {
    return std::make_unique<OcctTubeAnalyzer>();
}

std::unique_ptr<ISurfaceMapper> GeometryFactory::createSurfaceMapper() {
    return std::make_unique<OcctSurfaceMapper>();
}

std::unique_ptr<ICurveOperations> GeometryFactory::createCurveOperations() {
    return std::make_unique<OcctCurveOperations>();
}

std::unique_ptr<IStepReader> GeometryFactory::createStepReader() {
    return std::make_unique<OcctStepReader>();
}

std::unique_ptr<IDxfReader> GeometryFactory::createDxfReader() {
    return std::make_unique<DxfReader>();
}

std::unique_ptr<IPartBuilder> GeometryFactory::createPartBuilder() {
    return std::make_unique<OcctPartBuilder>();
}

} // namespace ltc
