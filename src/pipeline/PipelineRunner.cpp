#include "PipelineRunner.h"
#include <core/tolerances.h>
#include <geometry/api/GeometryFactory.h>
#include <geometry/api/ISurfaceMapper.h>
#include <geometry/api/ITubeAnalyzer.h>
#include <geometry/api/ICurveOperations.h>
#include <geometry/api/IStepReader.h>
#include <geometry/api/IPartBuilder.h>
#include <recognition/RecognitionStage.h>
#include <wrapping/DxfWrapStage.h>
#include <unwrap/UnwrapStage.h>
#include <toolpath/ToolpathStage.h>
#include <compensation/CompensationStage.h>
#include <ordering/OrderingStage.h>
#include <machine/KinematicsStage.h>
#include <postprocessor/PostProcessorRegistry.h>

namespace ltc {

void PipelineRunner::rebuildFrom(TubeDocument& doc, PipelineStage stage) {
    auto analyzer = GeometryFactory::createTubeAnalyzer();
    auto mapper   = GeometryFactory::createSurfaceMapper();
    auto curveOps = GeometryFactory::createCurveOperations();

    mapper->setTubeProfile(doc.profile);
    mapper->setSeamAngle(doc.seamAngle);

    int start = static_cast<int>(stage);

    // Stage 0: Import — triggered by user action, not auto-rebuild
    if (start <= 0 && !doc.pipelineState.isValid(PipelineStage::Import)) {
        doc.pipelineState.stageValid[0] = true;
    }

    // Stage 1: Recognition / DXF Wrapping
    if (start <= 1 && !doc.pipelineState.isValid(PipelineStage::Recognition)) {
        if (doc.importedGeom.isSTEP()) {
            // Reload shape from file into analyzer
            auto stepReader = GeometryFactory::createStepReader();
            auto stepResult = stepReader->import(doc.importedGeom.originalFile);
            if (stepResult.success) {
                int tubeIdx = stepResult.tubeIndices.empty() ? 0 : stepResult.tubeIndices[0];
                stepReader->transferToAnalyzer(*analyzer, tubeIdx);
                analyzer->healTopology(tol::healing);
            }

            RecognitionStage recogStage;
            auto result = recogStage.execute(*analyzer, doc.profile);
            if (result.success) {
                doc.features = std::move(result.features);
                doc.seamAngle = result.seamAngle;
                mapper->setSeamAngle(doc.seamAngle);
            }
        } else if (doc.importedGeom.isDXF()) {
            DxfWrapStage wrapStage;
            auto result = wrapStage.execute(doc.importedGeom, doc.profile, *mapper);
            if (result.success) {
                doc.features = std::move(result.features);
            }
        } else if (doc.importedGeom.isDrawn() && doc.importedGeom.drawSpec) {
            // Vẽ part parametric → dựng shape → inject vào analyzer → Recognition (tái dùng)
            auto builder = GeometryFactory::createPartBuilder();
            auto buildResult = builder->buildInto(*doc.importedGeom.drawSpec, *analyzer);
            if (buildResult.isOk()) {
                analyzer->healTopology(tol::healing);
                RecognitionStage recogStage;
                auto result = recogStage.execute(*analyzer, doc.profile);
                if (result.success) {
                    doc.features = std::move(result.features);
                    doc.seamAngle = result.seamAngle;
                    mapper->setSeamAngle(doc.seamAngle);
                }
            }
        }
        doc.pipelineState.stageValid[1] = true;
    }

    // Stage 2: Unwrap (3D → 2D for all features)
    if (start <= 2 && !doc.pipelineState.isValid(PipelineStage::Unwrap)) {
        UnwrapStage unwrapStage;
        unwrapStage.execute(doc.features, *mapper, doc.profile);
        doc.pipelineState.stageValid[2] = true;
    }

    // Stage 3: Toolpath generation
    if (start <= 3 && !doc.pipelineState.isValid(PipelineStage::Toolpath)) {
        ToolpathStage toolpathStage;
        auto result = toolpathStage.execute(doc.features, doc.profile, doc.params, *mapper);
        if (result.success) {
            doc.toolpaths = std::move(result.toolpaths);
        }
        doc.pipelineState.stageValid[3] = true;
    }

    // Stage 4: Compensation (kerf + lead-in/out)
    if (start <= 4 && !doc.pipelineState.isValid(PipelineStage::Compensate)) {
        CompensationStage compStage;
        auto result = compStage.execute(doc.toolpaths, doc.features, doc.params,
                                         doc.profile, *curveOps);
        if (result.success) {
            doc.toolpaths = std::move(result.compensatedPaths);
        }
        doc.pipelineState.stageValid[4] = true;
    }

    // Stage 5: Ordering
    if (start <= 5 && !doc.pipelineState.isValid(PipelineStage::Ordering)) {
        OrderingStage orderStage;
        double perimeter = doc.profile.perimeter();
        auto result = orderStage.execute(doc.toolpaths, doc.features, doc.params,
                                          doc.machine, perimeter);
        if (result.success) {
            doc.toolpaths = std::move(result.orderedPaths);
        }
        doc.pipelineState.stageValid[5] = true;
    }

    // Stage 6: Kinematics
    if (start <= 6 && !doc.pipelineState.isValid(PipelineStage::Kinematics)) {
        KinematicsStage kinStage;
        auto result = kinStage.execute(doc.toolpaths, doc.profile, doc.machine, *mapper);
        if (result.success) {
            doc.machinePaths = std::move(result.machinePaths);
        }
        doc.pipelineState.stageValid[6] = true;
    }

    // Stage 7: Post-process
    if (start <= 7 && !doc.pipelineState.isValid(PipelineStage::PostProcess)) {
        auto post = PostProcessorRegistry::instance().create(doc.selectedPostName);
        if (post) {
            auto result = post->generate(doc.machinePaths, doc.machine, doc.profile);
            if (result.isOk()) {
                doc.gcode.content = result.takeValue();
                doc.gcode.postName = doc.selectedPostName;
                doc.gcode.lineCount = 0;
                for (char c : doc.gcode.content) {
                    if (c == '\n') doc.gcode.lineCount++;
                }
            }
        }
        doc.pipelineState.stageValid[7] = true;
    }
}

} // namespace ltc
