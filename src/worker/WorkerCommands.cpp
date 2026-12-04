#include <worker/WorkerCommands.h>

#include <core/cam_job_assembly.h>
#include <core/cam_project.h>
#include <core/cam_surface.h>
#include <core/document_state.h>
#include <core/import_options.h>
#include <core/project_layers.h>
#include <core/result_workflow.h>
#include <core/tolerances.h>
#include <core/tube_document.h>
#include <geometry/api/GeometryFactory.h>
#include <import/StepImportStage.h>
#include <io/CamJobCodec.h>
#include <io/IAtomicFileStore.h>
#include <io/JobFile.h>
#include <io/LtcpFormat.h>
#include <pipeline/CamGeneration.h>
#include <pipeline/SourceGeometry.h>
#include <recognition/RecognitionStage.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace ltc::worker {
namespace {

using json = nlohmann::json;

std::filesystem::path utf8ToPath(const std::string &utf8) {
    return std::filesystem::path(
        std::u8string(reinterpret_cast<const char8_t *>(utf8.data()), utf8.size()));
}

std::string pathToUtf8(const std::filesystem::path &path) {
    const auto u8 = path.u8string();
    return std::string(reinterpret_cast<const char *>(u8.data()), u8.size());
}

std::atomic<std::uint64_t> gTempWriteCounter{0};

class StdAtomicWrite final : public io::IAtomicWrite {
  public:
    explicit StdAtomicWrite(const std::filesystem::path &target) : target_(target) {
        if (target_.has_parent_path()) {
            std::error_code ec;
            std::filesystem::create_directories(target_.parent_path(), ec);
        }
        const auto seq = ++gTempWriteCounter;
        tmp_ = target_;
        tmp_ += ".tmp." + std::to_string(seq);
        stream_.open(tmp_, std::ios::binary | std::ios::trunc);
        if (!stream_.is_open()) {
            throw io::FileStoreError(io::FileStoreErrorCode::OpenFailed,
                                     "Cannot open temporary atomic file for writing");
        }
    }

    ~StdAtomicWrite() override {
        cancel();
    }

    std::size_t write(std::string_view bytes) override {
        if (finished_) {
            throw io::FileStoreError(io::FileStoreErrorCode::WriteFailed,
                                     "Write attempted after atomic stream finished");
        }
        stream_.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
        if (!stream_.good()) {
            throw io::FileStoreError(io::FileStoreErrorCode::WriteFailed,
                                     "Failed writing bytes to temporary atomic file");
        }
        return bytes.size();
    }

    bool commit() override {
        if (finished_) return false;
        stream_.flush();
        if (!stream_.good()) return false;
        stream_.close();
#ifdef _WIN32
        const BOOL moved = MoveFileExW(
            tmp_.c_str(), target_.c_str(),
            MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
        if (!moved) {
            std::error_code ec;
            std::filesystem::remove(tmp_, ec);
            finished_ = true;
            return false;
        }
#else
        std::error_code ec;
        std::filesystem::rename(tmp_, target_, ec);
        if (ec) {
            std::filesystem::remove(tmp_, ec);
            finished_ = true;
            return false;
        }
#endif
        finished_ = true;
        return true;
    }

    void cancel() noexcept override {
        if (finished_) return;
        finished_ = true;
        try {
            if (stream_.is_open()) stream_.close();
            std::error_code ec;
            std::filesystem::remove(tmp_, ec);
        } catch (...) {
        }
    }

  private:
    std::filesystem::path target_;
    std::filesystem::path tmp_;
    std::ofstream stream_;
    bool finished_ = false;
};

class StdAtomicFileStore final : public io::IAtomicFileStore {
  public:
    std::unique_ptr<io::IAtomicWrite> begin(const std::filesystem::path &path) override {
        return std::make_unique<StdAtomicWrite>(path);
    }

    std::string read(const std::filesystem::path &path, std::size_t maxBytes) override {
        std::ifstream ifs(path, std::ios::binary | std::ios::ate);
        if (!ifs.is_open()) {
            throw io::FileStoreError(io::FileStoreErrorCode::OpenFailed,
                                     "Cannot open file for reading");
        }
        const auto pos = ifs.tellg();
        if (pos < 0) {
            throw io::FileStoreError(io::FileStoreErrorCode::ReadFailed,
                                     "Cannot determine file size");
        }
        const auto size = static_cast<std::size_t>(pos);
        if (size > maxBytes) {
            throw io::FileStoreError(io::FileStoreErrorCode::LimitExceeded,
                                     "File exceeds maximum allowed size");
        }
        ifs.seekg(0, std::ios::beg);
        std::string out(size, '\0');
        if (size > 0 && !ifs.read(out.data(), static_cast<std::streamsize>(size))) {
            throw io::FileStoreError(io::FileStoreErrorCode::ReadFailed,
                                     "Failed reading complete file");
        }
        return out;
    }
};

std::vector<std::uint8_t> readAllBytes(const std::filesystem::path &path) {
    std::ifstream ifs(path, std::ios::binary | std::ios::ate);
    if (!ifs.is_open()) {
        throw std::runtime_error("Cannot open STEP file: " + pathToUtf8(path));
    }
    const auto sz = ifs.tellg();
    if (sz <= 0) {
        throw std::runtime_error("STEP file is empty: " + pathToUtf8(path));
    }
    ifs.seekg(0, std::ios::beg);
    std::vector<std::uint8_t> buf(static_cast<std::size_t>(sz));
    if (!ifs.read(reinterpret_cast<char *>(buf.data()), sz)) {
        throw std::runtime_error("Failed reading STEP file: " + pathToUtf8(path));
    }
    return buf;
}

ImportOptions::ExtensionDirection parseAxisHint(const std::string &axisStr) {
    if (axisStr == "X" || axisStr == "x") return ImportOptions::ExtensionDirection::X;
    if (axisStr == "Y" || axisStr == "y") return ImportOptions::ExtensionDirection::Y;
    if (axisStr == "Z" || axisStr == "z") return ImportOptions::ExtensionDirection::Z;
    return ImportOptions::ExtensionDirection::Auto;
}

std::pair<std::vector<Vec3>, bool> extractEndBoundaryAndPlanarity(
    const LibraryPart &source, const CutFeature &f) {
    if (source.geometry.isDrawn() || source.profile.isOpenProfile() || !f.isEndCut() ||
        f.boundary3D.points.size() < 3) {
        return {{}, f.isClosed};
    }
    double minAx = std::numeric_limits<double>::infinity();
    double maxAx = -std::numeric_limits<double>::infinity();
    for (const auto &pt : f.boundary3D.points) {
        minAx = std::min(minAx, pt.x);
        maxAx = std::max(maxAx, pt.x);
    }
    if (!(maxAx - minAx > 1e-3)) return {{}, f.isClosed};
    const auto &pts = f.boundary3D.points;
    const std::size_t n = pts.size();
    const std::size_t maxSamples = 96;
    std::vector<Vec3> sampled;
    sampled.reserve(std::min(n, maxSamples) + 1);
    if (n <= maxSamples) {
        sampled = pts;
    } else {
        for (std::size_t k = 0; k < maxSamples; ++k) {
            sampled.push_back(pts[(k * n) / maxSamples]);
        }
    }
    if (f.isClosed && !sampled.empty() && (sampled.back() - sampled.front()).length() > 1e-4) {
        sampled.push_back(sampled.front());
    }
    for (auto &p : sampled) {
        p.x = std::round(p.x * 1e6) * 1e-6;
        p.y = std::round(p.y * 1e6) * 1e-6;
        p.z = std::round(p.z * 1e6) * 1e-6;
    }
    double mx = 0.0, my = 0.0, mz = 0.0;
    for (const auto &p : sampled) { mx += p.x; my += p.y; mz += p.z; }
    const double invN = 1.0 / static_cast<double>(sampled.size());
    mx *= invN; my *= invN; mz *= invN;
    double syy = 0.0, szz = 0.0, syz = 0.0, sxy = 0.0, sxz = 0.0;
    for (const auto &p : sampled) {
        const double dy = p.y - my, dz = p.z - mz, dx = p.x - mx;
        syy += dy * dy; szz += dz * dz; syz += dy * dz;
        sxy += dx * dy; sxz += dx * dz;
    }
    const double det = syy * szz - syz * syz;
    double ky = 0.0, kz = 0.0;
    if (std::abs(det) > 1e-9) {
        ky = (sxy * szz - sxz * syz) / det;
        kz = (sxz * syy - sxy * syz) / det;
    }
    double maxRes = 0.0;
    for (const auto &p : sampled) {
        const double pred = mx + ky * (p.y - my) + kz * (p.z - mz);
        maxRes = std::max(maxRes, std::abs(p.x - pred));
    }
    const bool isPlanar = f.isClosed && (maxRes <= 0.05);
    return {std::move(sampled), isPlanar};
}

struct ImportedPartBundle {
    LibraryPart source;
    LayerPart layerPart;
    CamPart camPart;
    double axialShiftX0Mm = 0.0;
    std::string sourceSha256;
    double initialBendRollDeg = 0.0;
    double axialOriginOffsetMm = 0.0;
    bool preserveRoll = true;
};

ImportedPartBundle importStepPart(
    const std::filesystem::path &stepPath,
    const std::string &partId,
    const std::string &partName,
    int demand,
    const ImportOptions &options,
    const std::string &expectedSha256,
    double initialBendRollDeg,
    double axialOriginOffsetMm) {
    const auto rawBytes = readAllBytes(stepPath);
    const std::string actualSha = io::sha256Hex(rawBytes);

    auto reader = GeometryFactory::createStepReader();
    auto analyzer = GeometryFactory::createTubeAnalyzer();
    StepImportStage importStage;
    const auto imported = importStage.execute(stepPath, *reader, *analyzer, options);
    if (!imported.success) {
        throw std::runtime_error(imported.errorMessage.empty()
                                     ? "STEP import failed"
                                     : imported.errorMessage);
    }
    if (stockSectionKey(imported.profile).empty()) {
        throw std::runtime_error("Tube wall thickness/section could not be verified from STEP geometry");
    }

    RecognitionStage recognition;
    RecognitionOutput recognized;
    std::optional<CamProfile> openProfile;
    if (imported.profile.isOpenProfile()) {
        auto open = analyzer->openProfileGeometry(imported.profile);
        if (open.isErr()) throw std::runtime_error(open.error());
        recognized.success = true;
        recognized.features = open.value().features;
        openProfile = open.value().profile;
    } else {
        recognized = recognition.execute(*analyzer, imported.profile, options);
    }
    if (!recognized.success) {
        throw std::runtime_error(recognized.errorMessage.empty()
                                     ? "Feature recognition failed"
                                     : recognized.errorMessage);
    }

    ImportedPartBundle bundle;
    bundle.axialShiftX0Mm = imported.axialShiftX0Mm;
    bundle.sourceSha256 = expectedSha256.empty() ? actualSha : expectedSha256;
    bundle.initialBendRollDeg = initialBendRollDeg;
    bundle.axialOriginOffsetMm = axialOriginOffsetMm;
    bundle.preserveRoll = options.preserveRoll;

    LibraryPart &src = bundle.source;
    src.id = partId;
    src.name = partName.empty() ? pathToUtf8(stepPath.stem()) : partName;
    src.demand = std::max(1, demand);
    src.profile = imported.profile;
    src.geometry.source = ImportSource::STEP;
    src.geometry.originalFile = pathToUtf8(stepPath);
    src.geometry.shapeHandle = imported.shapeHandle;
    src.geometry.camProfile = openProfile;
    src.acceptedAsset = SourceAsset{"asset-" + partId, "model/step", pathToUtf8(stepPath.filename()),
                                    rawBytes, options};
    src.features = std::move(recognized.features);
    src.seamAngle = recognized.seamAngle;

    LayerPart &lp = bundle.layerPart;
    lp.id = src.id;
    lp.epoch = 1;
    lp.craftRevision = 0;
    qualifySourceCurves(src, lp, actualSha);
    lp.sectionKey = stockSectionKey(src.profile, false);

    // Order contour bindings: Marks -> Holes -> Start Cutoff -> End Cutoff
    std::vector<const CutFeature *> ordered;
    ordered.reserve(src.features.features.size());
    for (const auto &f : src.features.features) ordered.push_back(&f);
    std::stable_sort(ordered.begin(), ordered.end(), [&](const CutFeature *a, const CutFeature *b) {
        const auto rank = [&](const CutFeature *f) -> int {
            if (f->type == FeatureType::Engrave || f->type == FeatureType::Mark) return 0;
            if (!f->isEndCut()) return 1;
            return f->axialPosition <= src.profile.length * 0.5 ? 2 : 3;
        };
        const int ra = rank(a), rb = rank(b);
        if (ra != rb) return ra < rb;
        return a->axialPosition < b->axialPosition;
    });

    for (const CutFeature *fp : ordered) {
        const auto &f = *fp;
        const auto kind = f.isEndCut() ? ContourKind::Cutoff
            : (f.type == FeatureType::Engrave || f.type == FeatureType::Mark)
                  ? ContourKind::Mark
                  : ContourKind::Hole;
        const auto cutoffEnd = f.isEndCut()
            ? (f.axialPosition <= src.profile.length * 0.5 ? CutoffEnd::Start : CutoffEnd::End)
            : CutoffEnd::Unknown;
        auto [endBoundary3D, planar] = extractEndBoundaryAndPlanarity(src, f);
        const std::string assignedLayer = (kind == ContourKind::Mark) ? layerId(8) : layerId(1);
        lp.contours.push_back({std::to_string(f.id), kind, assignedLayer, f.isClosed,
                               endBoundary3D.empty() ? f.isClosed : planar, cutoffEnd, false, {},
                               std::move(endBoundary3D)});
    }

    CamPart &cp = bundle.camPart;
    cp.id = src.id;
    cp.name = src.name;
    cp.demand = src.demand;
    cp.profile = src.geometry.camProfile.value_or(camProfileFor(src.profile, src.seamAngle));
    cp.topologyEpoch = lp.epoch;
    cp.geometryRevision = src.geometryRevision;
    cp.craftRevision = lp.craftRevision;
    cp.craft = src.craft;
    cp.sectionKey = lp.sectionKey;
    cp.source.kind = CamSourceKind::Step;
    cp.source.assetId = src.acceptedAsset->id;
    cp.source.importOptions = options;
    for (const auto &b : lp.contours) {
        const auto fit = std::find_if(
            src.features.features.begin(), src.features.features.end(),
            [&](const auto &f) { return std::to_string(f.id) == b.localId; });
        const bool enabled = (fit != src.features.features.end()) && fit->enabled;
        cp.contours.push_back({{lp.id, lp.epoch, b.localId}, b.kind, b.layerId, enabled,
                               b.closed, b.planar, b.cutoffEnd, b.openCut, b.groupTag,
                               b.endBoundary3D});
    }
    return bundle;
}

void applyCraftOverrides(ImportedPartBundle &bundle, const json &request) {
    const double leadIn = request.value("leadInLength", 0.0);
    const double leadOut = request.value("leadOutLength", 0.0);
    const double kerfMm = request.value("kerfWidthMm", 0.0);
    const bool hasMicro = request.contains("microjoint") && request.at("microjoint").is_object();
    if (leadIn <= 1e-6 && leadOut <= 1e-6 && kerfMm <= 1e-6 && !hasMicro) return;

    bool anyApplied = false;
    bundle.camPart.craft.epoch = bundle.camPart.topologyEpoch;
    for (const auto &c : bundle.camPart.contours) {
        if (!c.enabled || c.kind == ContourKind::Mark) continue;
        ContourCraftIntent intent;
        if (leadIn > 1e-6 || leadOut > 1e-6) {
            LeadIntent li;
            li.in.type = leadIn > 1e-6 ? LeadType::Straight : LeadType::None;
            li.in.length = std::max(0.0, leadIn);
            li.in.angle = 90.0;
            li.out.type = leadOut > 1e-6 ? LeadType::Straight : LeadType::None;
            li.out.length = std::max(0.0, leadOut);
            li.out.angle = 90.0;
            intent.lead = li;
            anyApplied = true;
        }
        if (kerfMm > 1e-6) {
            CompensationIntent comp;
            comp.distance = kerfMm * 0.5;
            comp.side = CompensationSide::Automatic;
            intent.compensation = comp;
            anyApplied = true;
        }
        if (hasMicro && c.closed) {
            const auto &mj = request.at("microjoint");
            const double width = mj.contains("widthMm") ? mj.value("widthMm", 1.0) : mj.value("width", 1.0);
            const double count = mj.value("count", 1.0);
            if (width > 0.05 && count >= 1.0) {
                MicrojointIntent mi;
                mi.method = JointMethod::Count;
                mi.count = std::max(1.0, count);
                mi.width = width;
                mi.batchEnabled = true;
                intent.microjoint = mi;
                anyApplied = true;
            }
        }
        if (hasAnyCraftIntent(intent)) {
            bundle.camPart.craft.contours[c.ref.localId] = std::move(intent);
        }
    }
    if (anyApplied) {
        bundle.layerPart.craftRevision += 1;
        bundle.camPart.craftRevision = bundle.layerPart.craftRevision;
        bundle.source.craft = bundle.camPart.craft;
    }
}

void applyLayerOverrides(LayerProject &layerProject, const json &request) {
    if (!request.contains("layers") || !request.at("layers").is_array()) return;
    for (const auto &item : request.at("layers")) {
        if (!item.is_object() || !item.contains("id")) continue;
        const std::string id = item.at("id").get<std::string>();
        auto it = std::find_if(layerProject.layers.begin(), layerProject.layers.end(),
                               [&](const ProjectLayer &l) { return l.id == id; });
        if (it == layerProject.layers.end()) continue;
        if (item.contains("feedMmMin") && item.at("feedMmMin").is_number())
            it->suggested.feedMmMin = item.at("feedMmMin").get<double>();
        if (item.contains("powerW") && item.at("powerW").is_number())
            it->suggested.powerW = item.at("powerW").get<double>();
        if (item.contains("pierceMs") && item.at("pierceMs").is_number())
            it->suggested.pierceMs = item.at("pierceMs").get<double>();
    }
}

std::vector<CamLayer> toCamLayers(const LayerProject &lp) {
    std::vector<CamLayer> out;
    out.reserve(lp.layers.size());
    for (const auto &l : lp.layers) {
        out.push_back({l.id, l.name, l.intent, l.color, l.suggested});
    }
    return out;
}

std::vector<CamOrderEntry> buildQualifiedOrder(
    const LayerResult &result, const std::map<std::string, CamInputStamp> &stamps) {
    std::map<std::string, CamOrderEntry> keys;
    for (const auto &p : result.placementItems) {
        const auto sit = stamps.find(p.partId);
        if (sit == stamps.end()) throw std::runtime_error("Missing input stamp for part: " + p.partId);
        for (const auto &cid : p.contourIds) {
            CamOrderEntry entry{p.id, {p.partId, sit->second.topologyEpoch, cid}};
            keys[p.id + "/" + cid] = entry;
            if (!keys.contains(cid)) keys[cid] = entry;
        }
    }
    std::vector<CamOrderEntry> out;
    out.reserve(result.order.size());
    for (const auto &key : result.order) {
        const auto it = keys.find(key);
        if (it == keys.end()) throw std::runtime_error("Missing order identity: " + key);
        out.push_back(it->second);
    }
    return out;
}

CamProject assembleProjectForJob(
    const LayerProject &lp,
    const std::vector<ImportedPartBundle> &bundles,
    const std::vector<CamLayer> &camLayers) {
    CamProject project;
    project.id = "worker-project-1";
    project.name = bundles.empty() ? "Laser Job" : bundles.front().source.name;
    project.layerRevision = 0;
    project.layers = camLayers;

    std::map<std::string, const ImportedPartBundle *> byId;
    for (const auto &b : bundles) {
        project.parts.push_back(b.camPart);
        byId[b.camPart.id] = &b;
    }

    for (const auto &r : lp.results) {
        CamResult cr;
        cr.id = r.id;
        cr.engineSignature = "laser-cam-worker-v1";
        cr.layerRevision = project.layerRevision;
        cr.sectionPartId = r.sectionPartId;
        cr.sectionKey = byId.contains(r.sectionPartId) ? byId.at(r.sectionPartId)->layerPart.sectionKey : "";
        cr.locked = r.locked;
        cr.stock = r.stock;
        cr.placementItems = r.placementItems;
        cr.mergeGroups = r.mergeGroups;
        cr.staleReasons.assign(r.stale.begin(), r.stale.end());

        std::set<std::string> uniqueParts(r.partIds.begin(), r.partIds.end());
        std::map<std::string, CamInputStamp> stamps;
        for (const auto &pid : uniqueParts) {
            const auto *b = byId.at(pid);
            CamInputStamp st{pid, b->layerPart.epoch, b->source.geometryRevision,
                             b->layerPart.craftRevision, b->source.demand, {}};
            for (const auto &c : b->layerPart.contours) st.contourIds.push_back(c.localId);
            cr.partIds.push_back(pid);
            cr.inputStamps.push_back(st);
            stamps[pid] = std::move(st);
        }
        cr.order = buildQualifiedOrder(r, stamps);
        project.results.push_back(std::move(cr));
    }
    return project;
}

std::vector<CamSourcePaths> compileAllSourcePaths(
    const std::vector<ImportedPartBundle> &bundles,
    const std::vector<CamLayer> &camLayers,
    std::uint64_t layerRevision) {
    std::vector<CamSourcePaths> out;
    out.reserve(bundles.size());
    std::uint64_t opId = 1;
    for (const auto &b : bundles) {
        auto snap = sourceCurveSnapshot(b.source, b.layerPart);
        if (snap.isErr()) {
            throw std::runtime_error(snap.error().path + ": " + snap.error().message);
        }
        CamGenerationRequest req;
        req.token = {1, 1};
        req.operationId = opId++;
        req.part = b.camPart;
        req.layers = camLayers;
        req.layerRevision = layerRevision;
        req.curves = snap.takeValue();
        auto gen = generateCam(req);
        if (gen.isErr()) {
            throw std::runtime_error(gen.error().path + ": " + gen.error().message);
        }
        if (!gen.value().cache || !gen.value().cache->crafted) {
            throw std::runtime_error("CAM generation produced empty crafted paths for " + b.camPart.id);
        }
        out.push_back(*gen.value().cache->crafted);
    }
    return out;
}

std::string profileKindName(CamProfileKind kind) {
    switch (kind) {
        case CamProfileKind::Circle: return "circle";
        case CamProfileKind::Square: return "square";
        case CamProfileKind::Rectangle: return "rectangle";
        default: return "other";
    }
}

json handleGenerateSingle(const json &request) {
    if (!request.contains("stepPath") || !request.contains("outputLtcpPath")) {
        throw std::runtime_error("generate-single requires stepPath and outputLtcpPath");
    }
    const auto stepPath = utf8ToPath(request.at("stepPath").get<std::string>());
    const auto outLtcpPath = utf8ToPath(request.at("outputLtcpPath").get<std::string>());

    ImportOptions opts;
    opts.extensionDirection = parseAxisHint(request.value("axisHint", std::string("Z")));
    opts.preserveRoll = request.value("preserveRoll", true);
    opts.onlyOuterWall = request.value("onlyOuterWall", false);

    const std::string expectedSha = request.value("sourceStraightStepSha256", std::string{});
    const double initialBendRollDeg = request.value("initialBendRollDeg", 0.0);
    const double axialOriginOffsetMm = request.value("axialOriginOffsetMm", 0.0);
    const std::string partName = request.value("partName", std::string{});

    auto bundle = importStepPart(stepPath, "part-1", partName, 1, opts,
                                 expectedSha, initialBendRollDeg, axialOriginOffsetMm);
    applyCraftOverrides(bundle, request);

    LayerProject lp;
    applyLayerOverrides(lp, request);
    lp.parts.push_back(bundle.layerPart);

    const double partLen = axialEnvelopeMaxMm(bundle.camPart.profile);
    const double requestedStock = request.value("stockLengthMm", 0.0);
    const double stockLen = std::max(partLen + 100.0, requestedStock);
    std::string wfError;
    if (!createManualStock(lp, bundle.layerPart.id, "Single Stock", stockLen, 0.0, 0.0, &wfError, 1)) {
        throw std::runtime_error("createManualStock failed: " + wfError);
    }
    std::vector<std::string> contourIds;
    contourIds.reserve(bundle.layerPart.contours.size());
    for (const auto &c : bundle.layerPart.contours) contourIds.push_back(c.localId);

    std::map<std::string, CamProfile> profiles{{bundle.camPart.id, bundle.camPart.profile}};
    std::map<std::string, CamPart> sources{{bundle.camPart.id, bundle.camPart}};
    const std::string resultId = lp.results.front().id;
    if (!placeManualResult(lp, resultId, bundle.layerPart.id, partLen, contourIds,
                           &wfError, profiles, sources)) {
        throw std::runtime_error("placeManualResult failed: " + wfError);
    }

    const auto camLayers = toCamLayers(lp);
    std::vector<ImportedPartBundle> bundles;
    bundles.push_back(std::move(bundle));
    const auto camProject = assembleProjectForJob(lp, bundles, camLayers);
    const auto sourcePaths = compileAllSourcePaths(bundles, camLayers, camProject.layerRevision);

    auto assembled = assembleCamJob(camProject, JobPreviewScope::All, resultId, {}, sourcePaths, false);
    if (assembled.isErr()) {
        throw std::runtime_error(assembled.error().path + ": " + assembled.error().message);
    }

    io::CamJobDocument doc;
    doc.job = assembled.takeValue();
    json datumExt = {
        {"schemaVersion", "1.0"},
        {"axisHint", request.value("axisHint", std::string("Z"))},
        {"preserveRoll", bundles[0].preserveRoll},
        {"axialShiftX0Mm", bundles[0].axialShiftX0Mm},
        {"axialOriginOffsetMm", bundles[0].axialOriginOffsetMm},
        {"initialBendRollDeg", bundles[0].initialBendRollDeg},
        {"sourceStraightStepSha256", bundles[0].sourceSha256}
    };
    doc.extensions["mach3wpfDatumSync"] = datumExt.dump();
    io::validateCamJob(doc.job);

    StdAtomicFileStore store;
    const auto receipt = io::exportCamJobFile(store, outLtcpPath, doc);

    int cutCount = 0, engraveCount = 0;
    for (const auto &cp : doc.job.paths.front().paths) {
        if (cp.intent == LayerIntent::Engrave) ++engraveCount;
        else ++cutCount;
    }

    const auto &prof = bundles[0].camPart.profile;
    return json{
        {"ok", true},
        {"command", "generate-single"},
        {"outputLtcpPath", pathToUtf8(outLtcpPath)},
        {"axialShiftX0Mm", bundles[0].axialShiftX0Mm},
        {"sourceStepSha256", bundles[0].sourceSha256},
        {"contourCount", cutCount + engraveCount},
        {"cutContourCount", cutCount},
        {"engraveContourCount", engraveCount},
        {"ltcpBytes", receipt.bytes},
        {"profile", {
            {"kind", profileKindName(prof.kind)},
            {"diameterMm", prof.diameterMm},
            {"widthMm", prof.widthMm},
            {"heightMm", prof.heightMm},
            {"lengthMm", prof.lengthMm},
            {"wallMm", prof.wallMm}
        }}
    };
}

json handleNestHighs(const json &request) {
    if (!request.contains("outputLtcpPath") || !request.contains("parts") || !request.at("parts").is_array()) {
        throw std::runtime_error("nest-highs requires outputLtcpPath and non-empty parts[]");
    }
    const auto &partsJson = request.at("parts");
    if (partsJson.empty()) {
        throw std::runtime_error("nest-highs parts[] must not be empty");
    }
    const auto outLtcpPath = utf8ToPath(request.at("outputLtcpPath").get<std::string>());
    const double stockLengthMm = request.value("stockLengthMm", 6000.0);
    const double gapMm = request.contains("gapMm")
        ? request.value("gapMm", 5.0)
        : request.value("partGapMm", 5.0);
    const double reservedTailMm = request.value("reservedTailMm", 150.0);
    const int maxBarRepeats = request.value("maxBarRepeats", 999);
    const bool allowIdenticalCoEdge = request.value("allowIdenticalCoEdge", true);
    const bool allowIslandCoEdge = request.value("allowIslandCoEdge", false);
    const bool freeCircleRotation = request.value("freeCircleRotation", true);
    const bool prioritizeUtilization = request.value("prioritizeUtilization", true);

    LayerProject lp;
    applyLayerOverrides(lp, request);

    std::vector<ImportedPartBundle> bundles;
    bundles.reserve(partsJson.size());
    NestRequest nestReq;
    nestReq.scope = NestScope::All;
    nestReq.stockLengthMm = stockLengthMm;
    nestReq.gapMm = gapMm;
    nestReq.reservedTailMm = reservedTailMm;
    nestReq.identicalCommonLine = allowIdenticalCoEdge;
    nestReq.islandCommonLine = allowIslandCoEdge;
    nestReq.freeCircleRotation = freeCircleRotation;
    nestReq.prioritizeUtilization = prioritizeUtilization;

    std::string expectedSectionKey;
    json perPartSync = json::object();
    for (std::size_t i = 0; i < partsJson.size(); ++i) {
        const auto &pj = partsJson[i];
        const std::string pid = pj.value("partId", "part-" + std::to_string(i + 1));
        const std::string pname = pj.value("name", pid);
        const auto spath = utf8ToPath(pj.at("stepPath").get<std::string>());
        const int demand = std::max(1, pj.value("demand", 1));

        ImportOptions opts;
        opts.extensionDirection = parseAxisHint(pj.value("axisHint", std::string("Z")));
        opts.preserveRoll = pj.value("preserveRoll", true);
        opts.onlyOuterWall = pj.value("onlyOuterWall", false);

        auto bundle = importStepPart(
            spath, pid, pname, demand, opts,
            pj.value("sourceStraightStepSha256", std::string{}),
            pj.value("initialBendRollDeg", 0.0),
            pj.value("axialOriginOffsetMm", 0.0));
        applyCraftOverrides(bundle, pj.contains("leadInLength") || pj.contains("kerfWidthMm") || pj.contains("microjoint") ? pj : request);

        if (expectedSectionKey.empty()) expectedSectionKey = bundle.layerPart.sectionKey;
        else if (bundle.layerPart.sectionKey != expectedSectionKey) {
            throw std::runtime_error("Mixed tube sections cannot be nested on one stock bar: '" +
                                     bundle.layerPart.sectionKey + "' vs '" + expectedSectionKey + "'");
        }

        const double envLen = axialEnvelopeMaxMm(bundle.camPart.profile);
        NestPartInput npi;
        npi.id = bundle.camPart.id;
        npi.name = bundle.camPart.name;
        npi.lengthMm = envLen;
        npi.demand = demand;
        npi.checked = true;
        npi.stockLengthMm = stockLengthMm;
        npi.stockAvailable = std::max(1, maxBarRepeats);
        nestReq.parts.push_back(std::move(npi));
        nestReq.profilesByPart[bundle.camPart.id] = bundle.camPart.profile;
        nestReq.sourcePartsByPart[bundle.camPart.id] = bundle.camPart;

        perPartSync[bundle.camPart.id] = {
            {"preserveRoll", bundle.preserveRoll},
            {"axialShiftX0Mm", bundle.axialShiftX0Mm},
            {"initialBendRollDeg", bundle.initialBendRollDeg},
            {"sourceStraightStepSha256", bundle.sourceSha256}
        };

        lp.parts.push_back(bundle.layerPart);
        bundles.push_back(std::move(bundle));
    }

    std::string nestError;
    if (!buildAutoNest(lp, nestReq, &nestError)) {
        throw std::runtime_error("HiGHS buildAutoNest failed: " + nestError);
    }
    if (lp.results.empty()) {
        throw std::runtime_error("HiGHS buildAutoNest returned 0 stock bars");
    }

    const auto camLayers = toCamLayers(lp);
    const auto camProject = assembleProjectForJob(lp, bundles, camLayers);
    const auto sourcePaths = compileAllSourcePaths(bundles, camLayers, camProject.layerRevision);

    auto assembled = assembleCamJob(camProject, JobPreviewScope::All, lp.results.front().id, {}, sourcePaths, false);
    if (assembled.isErr()) {
        throw std::runtime_error(assembled.error().path + ": " + assembled.error().message);
    }

    io::CamJobDocument doc;
    doc.job = assembled.takeValue();
    json datumExt = {
        {"schemaVersion", "1.0"},
        {"mode", "nest-highs"},
        {"stockLengthMm", stockLengthMm},
        {"gapMm", gapMm},
        {"reservedTailMm", reservedTailMm},
        {"parts", perPartSync}
    };
    doc.extensions["mach3wpfDatumSync"] = datumExt.dump();
    io::validateCamJob(doc.job);

    StdAtomicFileStore store;
    const auto receipt = io::exportCamJobFile(store, outLtcpPath, doc);

    int totalBars = 0;
    int totalPlacements = 0;
    double totalStockMm = 0.0;
    double totalUsedMm = 0.0;
    json barSummaries = json::array();
    for (const auto &r : doc.job.results) {
        const ResultStock stock = r.stock.value_or(ResultStock{});
        const int reps = std::max(1, stock.repeats);
        totalBars += reps;
        totalPlacements += static_cast<int>(r.placementItems.size()) * reps;
        const double barStock = stock.lengthMm;
        const double barUsed = stock.usedSpanMm;
        const double barScrap = std::max(0.0, barStock - barUsed);
        const double barUtil = barStock > 1e-6 ? (100.0 * barUsed / barStock) : 0.0;
        totalStockMm += barStock * reps;
        totalUsedMm += barUsed * reps;
        int coEdges = 0;
        for (const auto &p : r.placementItems) {
            if (p.coEdgeWithPrev || p.islandCoEdgeWithPrev) ++coEdges;
        }
        barSummaries.push_back({
            {"resultId", r.id},
            {"repeats", reps},
            {"stockLengthMm", barStock},
            {"usedSpanMm", barUsed},
            {"scrapMm", barScrap},
            {"utilizationPct", barUtil},
            {"placementCount", static_cast<int>(r.placementItems.size())},
            {"coEdgeCount", coEdges}
        });
    }
    const double totalScrapMm = std::max(0.0, totalStockMm - totalUsedMm);
    const double utilPct = totalStockMm > 1e-6 ? (100.0 * totalUsedMm / totalStockMm) : 0.0;

    return json{
        {"ok", true},
        {"command", "nest-highs"},
        {"outputLtcpPath", pathToUtf8(outLtcpPath)},
        {"sectionKey", expectedSectionKey},
        {"totalBars", totalBars},
        {"totalPlacements", totalPlacements},
        {"stockLengthMm", stockLengthMm},
        {"usedSpanTotalMm", totalUsedMm},
        {"scrapTotalMm", totalScrapMm},
        {"utilizationPct", utilPct},
        {"ltcpBytes", receipt.bytes},
        {"barSummaries", std::move(barSummaries)}
    };
}

} // namespace

nlohmann::json executeSelfCheck() {
    bool hasOcct = false;
#ifdef LTC_HAS_OCCT
    hasOcct = true;
    auto reader = GeometryFactory::createStepReader();
    auto analyzer = GeometryFactory::createTubeAnalyzer();
    if (!reader || !analyzer) {
        return json{
            {"ok", false},
            {"version", kWorkerVersion},
            {"protocol", kWorkerProtocol},
            {"hasOcct", false},
            {"hasHighs", true},
            {"hasQt", false},
            {"error", "OCCT geometry factory failed to initialize"}
        };
    }
#endif
    return json{
        {"ok", hasOcct},
        {"version", kWorkerVersion},
        {"protocol", kWorkerProtocol},
        {"hasOcct", hasOcct},
        {"hasHighs", true},
        {"hasQt", false}
    };
}

nlohmann::json executeRequest(const nlohmann::json &request) {
    try {
        if (!request.is_object()) {
            return json{{"ok", false}, {"error", "Request root must be a JSON object"}};
        }
        const std::string cmd = request.value("command", std::string{});
        if (cmd == "self-check") return executeSelfCheck();
        if (cmd == "generate-single") return handleGenerateSingle(request);
        if (cmd == "nest-highs") return handleNestHighs(request);
        return json{{"ok", false}, {"error", "Unknown worker command: " + cmd}};
    } catch (const std::exception &ex) {
        return json{{"ok", false}, {"error", std::string(ex.what())}};
    } catch (...) {
        return json{{"ok", false}, {"error", "Unknown native exception in laser-cam-worker"}};
    }
}

int runCli(int argc, char *argv[]) {
    std::string requestPath;
    std::string responsePath;
    bool flagVersion = false;
    bool flagSelfCheck = false;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--version") {
            flagVersion = true;
        } else if (arg == "--self-check") {
            flagSelfCheck = true;
        } else if (arg == "--request" && i + 1 < argc) {
            requestPath = argv[++i];
        } else if (arg == "--response" && i + 1 < argc) {
            responsePath = argv[++i];
        }
    }

    if (flagVersion) {
        const json ver = {{"version", kWorkerVersion}, {"protocol", kWorkerProtocol}};
        std::cout << ver.dump() << "\n";
        return 0;
    }

    if (flagSelfCheck) {
        const json chk = executeSelfCheck();
        std::cout << chk.dump(2) << "\n";
        return chk.value("ok", false) ? 0 : 1;
    }

    if (requestPath.empty() || responsePath.empty()) {
        std::cerr << "Usage: laser-cam-worker (--version | --self-check | --request <in.json> --response <out.json>)\n";
        return 2;
    }

    json response;
    try {
        StdAtomicFileStore store;
        const std::string rawReq = store.read(utf8ToPath(requestPath), 64u * 1024u * 1024u);
        const json req = json::parse(rawReq);
        response = executeRequest(req);
    } catch (const std::exception &ex) {
        response = json{{"ok", false}, {"error", std::string(ex.what())}};
    }

    try {
        StdAtomicFileStore store;
        io::writeAtomically(store, utf8ToPath(responsePath), response.dump(2));
    } catch (const std::exception &ex) {
        std::cerr << "Failed to write response JSON: " << ex.what() << "\n";
        return 3;
    }

    return response.value("ok", false) ? 0 : 1;
}

} // namespace ltc::worker
