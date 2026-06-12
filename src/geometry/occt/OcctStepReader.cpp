#include "OcctStepReader.h"
#include "OcctTubeAnalyzer.h"

#ifdef LTC_HAS_OCCT
#include <STEPControl_Reader.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Solid.hxx>
#include <BRep_Tool.hxx>
#include <BRepAdaptor_Surface.hxx>
#include <GeomAbs_SurfaceType.hxx>
#endif

namespace ltc {

StepImportResult OcctStepReader::import(const std::filesystem::path& path) {
    StepImportResult result;

#ifdef LTC_HAS_OCCT
    if (!std::filesystem::exists(path)) {
        result.success = false;
        result.errorMessage = "File not found: " + path.string();
        return result;
    }

    STEPControl_Reader reader;
    auto status = reader.ReadFile(path.string().c_str());

    if (status != IFSelect_RetDone) {
        result.success = false;
        result.errorMessage = "Failed to parse STEP file";
        return result;
    }

    reader.TransferRoots();
    TopoDS_Shape shape = reader.OneShape();

    // Extract solids
    solids_.clear();
    TopExp_Explorer solidExp(shape, TopAbs_SOLID);
    for (; solidExp.More(); solidExp.Next()) {
        solids_.push_back(TopoDS::Solid(solidExp.Current()));
    }

    if (solids_.empty()) {
        // Try as single shape (might be a shell, not solid)
        if (!shape.IsNull()) {
            solids_.push_back(shape);
        }
    }

    result.numSolids = static_cast<int>(solids_.size());

    if (result.numSolids == 0) {
        result.success = false;
        result.errorMessage = "No solids found in STEP file";
        return result;
    }

    // Classify: find which solids are tubes (have cylindrical face)
    for (int i = 0; i < result.numSolids; i++) {
        bool hasCylinder = false;
        TopExp_Explorer faceExp(solids_[i], TopAbs_FACE);
        for (; faceExp.More(); faceExp.Next()) {
            BRepAdaptor_Surface surf(TopoDS::Face(faceExp.Current()));
            if (surf.GetType() == GeomAbs_Cylinder) {
                hasCylinder = true;
                break;
            }
        }
        if (hasCylinder) {
            result.tubeIndices.push_back(i);
        } else {
            result.otherIndices.push_back(i);
        }
    }

    result.success = true;
#else
    result.success = false;
    result.errorMessage = "STEP import requires OpenCASCADE (build with USE_OCCT=ON)";
#endif

    return result;
}

void OcctStepReader::transferToAnalyzer(ITubeAnalyzer& analyzer, int solidIndex) {
#ifdef LTC_HAS_OCCT
    if (solidIndex < 0 || solidIndex >= static_cast<int>(solids_.size())) return;

    auto* occtAnalyzer = dynamic_cast<OcctTubeAnalyzer*>(&analyzer);
    if (occtAnalyzer) {
        occtAnalyzer->setShape(solids_[solidIndex]);
    }
#else
    (void)analyzer;
    (void)solidIndex;
#endif
}

} // namespace ltc
