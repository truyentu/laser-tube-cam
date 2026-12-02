#pragma once

#include <core/cam_part.h>
#include <core/project_layers.h>
#include <core/result_workflow.h>
#include <cstddef>
#include <string>
#include <vector>

namespace ltc {

struct NestOrientedState {
    std::size_t partIdx = 0;
    double rotationDeg = 0.0;
    bool flipZ = false;
};

struct SegsTransitionEntry {
    bool valid = false;
    double stepMm = 0.0;      // Axial offset increment from prev.offsetMm to next.offsetMm (body slot)
    double tailStepMm = 0.0;  // Axial offset increment when next part is placed in tail slot
    bool identicalCoEdge = false;
    bool islandCoEdge = false;
    int coEdgeRank = 0;       // 2 = identical, 1 = island, 0 = gapped
};

struct SegsInfoMatrix {
    std::vector<NestOrientedState> states;
    std::vector<std::vector<std::size_t>> statesByPart;
    std::vector<SegsTransitionEntry> transitions;

    const SegsTransitionEntry &at(std::size_t u, std::size_t v) const {
        return transitions[u * states.size() + v];
    }
};

struct HighsNestSectionPart {
    NestPartInput input;
    std::vector<std::string> contourIds;
    CamPart sourcePart;
    bool hasProfile = false;
    bool qualifiesForTail = false;
};

struct HighsNestBarSolution {
    std::size_t stockRowIdx = 0;
    int repeats = 1;
    double usedSpanMm = 0.0;
    std::vector<ResultPlacement> placements;
    std::vector<int> counts;
};

SegsInfoMatrix buildSegsInfoMatrix(
    const NestRequest &request,
    const std::vector<HighsNestSectionPart> &parts);

// Warm-started bounded Column Generation + HiGHS MILP 1D Multi-Stock Cutting-Stock solver (r65-M5).
// Deterministic (threads = 1, random_seed = 0, time_limit = 0.50s).
// Mathematically guaranteed never to produce a worse solution than `ffdWarmStart`.
std::vector<HighsNestBarSolution> solveSectionNestWithHighs(
    const NestRequest &request,
    const std::vector<HighsNestSectionPart> &parts,
    const std::vector<int> &demands,
    const std::vector<NestStockRow> &stockRows,
    const std::vector<HighsNestBarSolution> &ffdWarmStart);

} // namespace ltc
