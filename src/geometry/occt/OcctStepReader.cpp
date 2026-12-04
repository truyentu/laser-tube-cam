#include "OcctStepReader.h"
#include "OcctTubeAnalyzer.h"

#ifdef LTC_HAS_OCCT
#include <STEPControl_Reader.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Compound.hxx>
#include <TopoDS_Solid.hxx>
#include <BRep_Builder.hxx>
#include <BRep_Tool.hxx>
#include <BRepAdaptor_Surface.hxx>
#include <BRepBndLib.hxx>
#include <Bnd_Box.hxx>
#include <GeomAbs_SurfaceType.hxx>
#include <core/tolerances.h>
#include <algorithm>
#endif

namespace ltc {

StepImportResult OcctStepReader::import(const std::filesystem::path& path) {
    StepImportResult result;

#ifdef LTC_HAS_OCCT
    const auto u8 = path.u8string();
    const std::string utf8Path(reinterpret_cast<const char*>(u8.data()), u8.size());
    if (!std::filesystem::exists(path)) {
        result.success = false;
        result.errorMessage = "File not found: " + utf8Path;
        return result;
    }

    STEPControl_Reader reader;
    auto status = reader.ReadFile(utf8Path.c_str());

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

    // Order candidate tube solids by descending bounding-box volume so a small
    // cut island solid never precedes the main tube body.
    if (result.tubeIndices.size() > 1) {
        const auto bboxVolume = [&](int idx) -> double {
            Bnd_Box box;
            box.SetGap(0.0);
            BRepBndLib::AddOptimal(solids_[idx], box, false, false);
            if (box.IsVoid()) return 0.0;
            double x0, y0, z0, x1, y1, z1;
            box.Get(x0, y0, z0, x1, y1, z1);
            return std::max(0.0, x1 - x0) * std::max(0.0, y1 - y0) * std::max(0.0, z1 - z0);
        };
        std::stable_sort(result.tubeIndices.begin(), result.tubeIndices.end(),
                         [&](int a, int b) { return bboxVolume(a) > bboxVolume(b); });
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

void OcctStepReader::transferToAnalyzerWithIslands(ITubeAnalyzer& analyzer, int solidIndex) {
#ifdef LTC_HAS_OCCT
    if (solidIndex < 0 || solidIndex >= static_cast<int>(solids_.size())) return;
    auto* occtAnalyzer = dynamic_cast<OcctTubeAnalyzer*>(&analyzer);
    if (!occtAnalyzer) return;
    if (solids_.size() <= 1) {
        occtAnalyzer->setShape(solids_[solidIndex]);
        return;
    }

    Bnd_Box mainBox;
    mainBox.SetGap(0.0);
    BRepBndLib::AddOptimal(solids_[solidIndex], mainBox, false, false);
    if (mainBox.IsVoid()) {
        occtAnalyzer->setShape(solids_[solidIndex]);
        return;
    }
    double mx0, my0, mz0, mx1, my1, mz1;
    mainBox.Get(mx0, my0, mz0, mx1, my1, mz1);

    TopoDS_Compound compound;
    BRep_Builder builder;
    builder.MakeCompound(compound);
    builder.Add(compound, solids_[solidIndex]);
    int islandCount = 0;

    for (std::size_t k = 0; k < solids_.size(); ++k) {
        if (static_cast<int>(k) == solidIndex) continue;
        Bnd_Box subBox;
        subBox.SetGap(0.0);
        BRepBndLib::AddOptimal(solids_[k], subBox, false, false);
        if (subBox.IsVoid()) continue;
        double sx0, sy0, sz0, sx1, sy1, sz1;
        subBox.Get(sx0, sy0, sz0, sx1, sy1, sz1);
        const double pad = tol::gapClose;
        if (sx0 >= mx0 - pad && sx1 <= mx1 + pad &&
            sy0 >= my0 - pad && sy1 <= my1 + pad &&
            sz0 >= mz0 - pad && sz1 <= mz1 + pad) {
            builder.Add(compound, solids_[k]);
            ++islandCount;
        }
    }

    occtAnalyzer->setShape(islandCount > 0 ? TopoDS_Shape(compound) : solids_[solidIndex]);
#else
    transferToAnalyzer(analyzer, solidIndex);
#endif
}

} // namespace ltc
