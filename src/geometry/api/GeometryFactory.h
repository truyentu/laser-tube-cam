#pragma once

#include <memory>

namespace ltc {

class ITubeAnalyzer;
class ISurfaceMapper;
class ICurveOperations;
class IStepReader;
class IDxfReader;
class IPartBuilder;

class GeometryFactory {
public:
    static std::unique_ptr<ITubeAnalyzer>    createTubeAnalyzer();
    static std::unique_ptr<ISurfaceMapper>   createSurfaceMapper();
    static std::unique_ptr<ICurveOperations> createCurveOperations();
    static std::unique_ptr<IStepReader>      createStepReader();
    static std::unique_ptr<IDxfReader>       createDxfReader();
    static std::unique_ptr<IPartBuilder>     createPartBuilder();
};

} // namespace ltc
