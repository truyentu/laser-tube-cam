#include "system_config.h"
#include <algorithm>
#include <cmath>

namespace ltc {

const std::vector<CuttingHeadPreset> &builtinCuttingHeadPresets() {
    static const std::vector<CuttingHeadPreset> kBuiltins = {
        {
            "builtin-bc-bm03e-1002",
            "BC.BM03E.1002",
            true,
            {
                {78.0, 78.0, 50.0},
                {60.0, 60.0, 13.0},
                {48.0, 48.0, 8.5},
                {34.0, 48.0, 9.9},
                {23.0, 34.0, 30.0},
                {29.8, 29.8, 11.0},
                {15.1, 18.0, 7.1},
                {7.0, 15.1, 4.5},
                {3.2, 7.0, 10.0},
            },
            {}
        },
        {
            "builtin-bd08k",
            "BD08K",
            true,
            {
                {70.0, 70.0, 50.0},
                {42.0, 42.0, 41.6},
                {38.0, 42.0, 3.5},
                {21.0, 26.29, 38.5},
                {25.0, 25.0, 12.0},
                {18.0, 18.0, 1.2},
                {15.6, 18.0, 4.6},
                {15.6, 15.6, 1.2},
                {7.0, 15.1, 3.3},
                {3.2, 7.0, 10.0},
            },
            {}
        },
        {
            "builtin-bm1100012",
            "BM1100012",
            true,
            {
                {60.0, 60.0, 30.0},
                {60.0, 60.0, 13.0},
                {48.0, 48.0, 8.0},
                {34.0, 48.0, 9.3},
                {23.0, 34.0, 24.0},
                {23.0, 23.0, 14.5},
                {16.0, 16.0, 7.5},
                {7.0, 16.0, 4.9},
                {3.2, 7.0, 10.0},
            },
            {}
        },
        {
            "builtin-bmh111036a",
            "BMH111036A",
            true,
            {
                {78.0, 78.0, 50.0},
                {60.0, 60.0, 13.0},
                {48.0, 48.0, 37.0},
                {23.0, 34.0, 24.0},
                {23.0, 23.0, 14.5},
                {16.0, 16.0, 7.9},
                {7.0, 15.0, 4.5},
                {3.2, 7.0, 10.0},
            },
            {}
        },
        {
            "builtin-bmh1100122",
            "BMH1100122",
            true,
            {
                {78.0, 78.0, 50.0},
                {60.0, 60.0, 12.4},
                {53.0, 53.0, 15.0},
                {37.0, 53.0, 8.0},
                {29.2, 33.0, 33.8},
                {22.6, 29.2, 7.0},
                {15.9, 22.6, 36.2},
                {7.0, 15.0, 5.9},
                {3.2, 7.0, 10.0},
            },
            {}
        },
        {
            "builtin-bmh1106123",
            "BMH1106123",
            true,
            {
                {78.0, 78.0, 50.0},
                {60.0, 60.0, 12.4},
                {53.0, 53.0, 15.0},
                {39.0, 39.0, 31.8},
                {22.59, 28.0, 36.5},
                {29.8, 29.8, 11.0},
                {7.0, 18.0, 11.5},
                {3.2, 7.0, 10.0},
            },
            {}
        },
        {
            "builtin-bs12kcat-20kcat-30kcat-40kcat-220",
            "BS12KCAT/20KCAT/30KCAT/40KCAT  220",
            true,
            {
                {104.0, 104.0, 50.0},
                {54.0, 54.0, 7.8},
                {48.0, 54.0, 13.5},
                {29.8, 48.0, 35.6},
                {29.8, 29.8, 10.0},
                {18.0, 18.0, 4.2},
                {17.09, 17.09, 6.15},
                {14.75, 14.75, 0.95},
                {13.32, 13.32, 2.5},
                {5.0, 13.32, 10.3},
            },
            {}
        },
        {
            "builtin-bs12kcat-20kcat-30kcat-40kcat-300",
            "BS12KCAT/20KCAT/30KCAT/40KCAT  300",
            true,
            {
                {121.32, 121.32, 50.0},
                {54.0, 54.0, 7.8},
                {48.0, 54.0, 93.6},
                {23.0, 48.0, 35.6},
                {29.8, 29.8, 11.0},
                {18.0, 18.0, 4.2},
                {17.1, 18.0, 6.1},
                {14.8, 17.1, 3.5},
                {5.0, 14.8, 10.3},
            },
            {}
        },
        {
            "builtin-bs12kcat-20kcat-30kcat-40kcatplus-overseas-220",
            "BS12KCAT/20KCAT/30KCAT/40KCATplus \xe6\xb5\xb7\xe5\xa4\x96   220",
            true,
            {
                {104.0, 104.0, 50.0},
                {48.0, 54.0, 12.8},
                {48.0, 48.0, 8.5},
                {23.0, 48.0, 34.6},
                {25.8, 29.8, 12.0},
                {18.0, 18.0, 4.2},
                {17.09, 17.09, 6.15},
                {14.75, 14.75, 3.45},
                {5.0, 14.75, 10.3},
            },
            {}
        },
        {
            "builtin-bs12kcat-20kcat-30kcat-40kcatplus-overseas-300",
            "BS12KCAT/20KCAT/30KCAT/40KCATplus \xe6\xb5\xb7\xe5\xa4\x96   300",
            true,
            {
                {105.1, 105.1, 50.0},
                {54.0, 54.0, 7.8},
                {48.0, 54.0, 5.0},
                {48.0, 48.0, 88.6},
                {23.0, 48.0, 34.6},
                {28.6, 28.6, 12.0},
                {18.0, 18.0, 4.2},
                {17.1, 17.1, 6.1},
                {14.8, 14.8, 3.5},
                {5.0, 14.8, 10.3},
            },
            {}
        },
        {
            "builtin-bd04k-120d40500a",
            "BD04K-120D40500A",
            true,
            {
                {93.6, 93.6, 8.0},
                {42.0, 42.0, 46.9},
                {21.0, 26.3, 38.5},
                {24.9, 24.9, 10.0},
                {21.0, 24.9, 2.0},
                {15.2, 18.0, 5.8},
                {15.2, 15.2, 1.5},
                {7.0, 15.2, 3.3},
                {3.2, 7.0, 10.0},
            },
            {}
        },
        {
            "builtin-bd04k-120d40800a",
            "BD04K-120D40800A",
            true,
            {
                {93.6, 93.6, 8.0},
                {42.0, 42.0, 8.5},
                {21.0, 28.1, 43.8},
                {21.0, 21.0, 1.5},
                {25.0, 25.0, 10.0},
                {21.0, 25.0, 2.0},
                {18.0, 18.0, 1.5},
                {15.2, 18.0, 4.3},
                {15.2, 15.2, 1.5},
                {7.0, 15.2, 3.3},
                {3.2, 7.0, 10.0},
            },
            {}
        },
        {
            "builtin-bd04k-ym-tra04-0218",
            "BD04K-YM .TRA04 .0218",
            true,
            {
                {70.0, 70.0, 10.0},
                {44.0, 44.0, 22.0},
                {40.0, 44.0, 3.5},
                {26.6, 28.4, 39.3},
                {26.6, 26.6, 4.3},
                {20.6, 26.6, 7.8},
                {16.0, 16.0, 10.5},
                {13.3, 16.0, 1.5},
                {10.2, 13.3, 10.5},
                {12.0, 12.0, 1.5},
                {7.0, 12.0, 3.1},
                {3.2, 7.0, 10.0},
            },
            {}
        },
        {
            "builtin-bd04k-ym-tra04-0227",
            "BD04K-YM .TRA04 .0227",
            true,
            {
                {70.0, 70.0, 10.0},
                {44.0, 44.0, 137.0},
                {40.0, 44.0, 3.5},
                {26.6, 26.6, 43.6},
                {20.6, 26.6, 7.8},
                {16.0, 16.0, 10.5},
                {13.0, 16.0, 1.4},
                {12.0, 13.0, 10.5},
                {12.0, 12.0, 1.5},
                {7.0, 10.8, 3.1},
                {3.2, 7.0, 10.0},
            },
            {}
        },
        {
            "builtin-bd08k-120d80400b",
            "BD08K-120D80400B",
            true,
            {
                {83.0, 83.0, 10.0},
                {42.0, 42.0, 41.69},
                {38.0, 42.0, 3.5},
                {21.0, 26.29, 38.5},
                {25.0, 25.0, 12.0},
                {18.0, 18.0, 1.2},
                {15.6, 18.0, 4.85},
                {15.1, 15.6, 1.2},
                {7.0, 15.1, 3.3},
                {3.2, 7.0, 10.0},
            },
            {}
        },
        {
            "builtin-bd08k-ym-tra04-0187",
            "BD08K-YM .TRA04 .0187",
            true,
            {
                {83.0, 83.0, 10.0},
                {42.0, 42.0, 59.9},
                {38.0, 42.0, 3.5},
                {21.0, 26.29, 38.5},
                {25.0, 25.0, 12.0},
                {18.0, 18.0, 1.5},
                {15.6, 18.0, 4.59},
                {15.1, 15.6, 1.2},
                {7.0, 15.1, 3.3},
                {3.2, 7.0, 10.0},
            },
            {}
        },
        {
            "builtin-bm06k-120bf0300a",
            "BM06K-120BF0300A",
            true,
            {
                {110.0, 110.0, 10.0},
                {52.0, 52.0, 17.0},
                {46.0, 52.0, 3.0},
                {46.0, 46.0, 20.9},
                {44.0, 46.0, 1.0},
                {44.0, 44.0, 5.0},
                {40.0, 44.0, 3.5},
                {22.86, 28.4, 38.5},
                {26.5, 26.5, 7.4},
                {23.43, 26.5, 4.1},
                {18.0, 18.0, 3.7},
                {15.6, 18.0, 7.1},
                {14.75, 14.75, 2.5},
                {5.0, 13.32, 10.3},
            },
            {}
        },
        {
            "builtin-bm06k-ym-tra04-0170",
            "BM06K-YM .TRA04 .0170",
            true,
            {
                {110.0, 110.0, 10.0},
                {52.0, 52.0, 64.3},
                {46.0, 52.0, 5.2},
                {46.0, 46.0, 47.7},
                {44.0, 46.0, 1.0},
                {44.0, 44.0, 5.0},
                {40.0, 44.0, 3.5},
                {23.0, 28.4, 38.5},
                {26.5, 26.5, 9.3},
                {23.43, 26.5, 3.2},
                {17.1, 18.0, 10.7},
                {13.4, 14.8, 2.5},
                {5.0, 13.4, 10.3},
            },
            {}
        },
        {
            "builtin-bm110-ym-tra04-0028",
            "BM110-YM .TRA04 .0028",
            true,
            {
                {73.0, 73.0, 12.4},
                {53.0, 53.0, 15.0},
                {38.0, 53.0, 8.0},
                {29.2, 33.0, 33.8},
                {22.6, 29.2, 7.0},
                {14.8, 22.6, 37.5},
                {15.0, 15.0, 1.5},
                {7.0, 15.0, 3.1},
                {3.2, 7.0, 10.0},
            },
            {}
        },
        {
            "builtin-bm110-ym-tra04-0154",
            "BM110-YM .TRA04 .0154",
            true,
            {
                {78.0, 78.0, 13.0},
                {56.0, 56.0, 8.5},
                {34.0, 48.0, 9.9},
                {23.0, 34.0, 24.0},
                {23.0, 23.0, 6.0},
                {26.5, 26.5, 8.3},
                {23.4, 26.5, 3.2},
                {17.8, 17.8, 2.7},
                {15.1, 17.8, 5.1},
                {7.0, 15.1, 3.3},
                {3.2, 7.0, 10.0},
            },
            {}
        },
        {
            "builtin-bm110-ym-tra04-0156",
            "BM110-YM .TRA04 .0156",
            true,
            {
                {73.0, 78.0, 12.4},
                {60.9, 60.9, 15.0},
                {39.0, 39.0, 28.8},
                {36.0, 39.0, 3.0},
                {23.0, 28.0, 36.5},
                {26.5, 26.5, 11.5},
                {17.8, 17.8, 2.6},
                {15.7, 17.8, 3.5},
                {15.1, 15.1, 1.6},
                {7.0, 15.1, 3.3},
                {3.2, 7.0, 10.0},
            },
            {}
        },
        {
            "builtin-bm111-ym-tra04-0035",
            "BM111-YM .TRA04 .0035",
            true,
            {
                {78.0, 78.0, 13.0},
                {34.0, 60.0, 17.8},
                {23.0, 34.0, 24.0},
                {23.0, 23.0, 12.4},
                {20.8, 23.0, 4.1},
                {16.0, 16.0, 9.1},
                {7.0, 15.1, 3.3},
                {3.2, 7.0, 10.0},
            },
            {}
        },
        {
            "builtin-bs03e-ym-tra04-0169",
            "BS03E-YM .TRA04 .0169",
            true,
            {
                {100.0, 100.0, 16.0},
                {48.0, 48.0, 4.8},
                {44.0, 48.0, 2.0},
                {44.0, 44.0, 5.0},
                {40.0, 44.0, 3.5},
                {23.0, 28.4, 38.5},
                {26.4, 26.4, 8.3},
                {23.4, 23.4, 3.2},
                {18.0, 18.0, 9.8},
                {16.5, 16.5, 3.5},
                {5.0, 14.8, 10.3},
            },
            {}
        },
        {
            "builtin-bs03e-ym-tra04-0177",
            "BS03E-YM .TRA04 .0177",
            true,
            {
                {100.0, 100.0, 16.0},
                {48.0, 48.0, 34.8},
                {46.0, 46.0, 100.5},
                {44.0, 44.0, 6.0},
                {36.7, 44.0, 3.5},
                {23.0, 28.4, 38.5},
                {26.4, 26.4, 8.3},
                {23.4, 23.4, 3.2},
                {18.0, 18.0, 9.8},
                {16.5, 16.5, 3.5},
                {5.0, 14.8, 10.3},
            },
            {}
        },
        {
            "builtin-bs20k-ym-tra04-0221",
            "BS20K-YM .TRA04 .0221",
            true,
            {
                {120.0, 120.0, 26.3},
                {54.0, 54.0, 7.8},
                {48.0, 54.0, 5.0},
                {48.0, 48.0, 8.5},
                {23.0, 48.0, 35.3},
                {26.5, 26.5, 11.5},
                {17.1, 18.1, 10.1},
                {14.8, 14.8, 3.5},
                {4.0, 14.8, 10.3},
            },
            {}
        },
        {
            "builtin-bt06k-ym-tra04-0190",
            "BT06K-YM .TRA04 .0190",
            true,
            {
                {85.0, 85.0, 14.3},
                {36.0, 36.0, 36.0},
                {23.0, 28.4, 38.5},
                {26.5, 26.5, 8.3},
                {23.4, 26.5, 3.2},
                {15.9, 18.0, 10.8},
                {14.8, 14.8, 2.5},
                {5.0, 14.8, 10.3},
            },
            {}
        },
        {
            "builtin-bt06k-ym-tra04-0194",
            "BT06K-YM .TRA04 .0194",
            true,
            {
                {88.5, 88.5, 14.3},
                {36.0, 36.0, 27.0},
                {23.0, 28.4, 38.5},
                {26.5, 26.5, 8.3},
                {23.4, 26.5, 3.2},
                {15.9, 18.0, 10.8},
                {15.9, 15.9, 2.5},
                {4.0, 14.8, 10.3},
            },
            {}
        },
        {
            "builtin-bt06k-ym-tra04-0225",
            "BT06K-YM .TRA04 .0225",
            true,
            {
                {66.0, 66.0, 14.3},
                {36.0, 36.0, 21.1},
                {26.6, 28.4, 39.9},
                {26.5, 26.5, 3.7},
                {20.6, 26.5, 7.8},
                {16.0, 16.0, 10.5},
                {10.8, 13.3, 11.9},
                {12.0, 12.0, 1.5},
                {7.0, 12.0, 3.1},
                {3.2, 7.0, 10.0},
            },
            {}
        },
        {
            "builtin-bt06k-ym-tra04-0226",
            "BT06K-YM .TRA04 .0226",
            true,
            {
                {66.0, 66.0, 14.3},
                {36.0, 36.0, 134.5},
                {26.5, 28.4, 39.9},
                {26.5, 26.5, 3.7},
                {20.6, 26.5, 7.8},
                {16.0, 17.2, 10.5},
                {12.0, 13.3, 11.9},
                {12.0, 12.0, 1.5},
                {7.0, 12.0, 3.1},
                {3.2, 7.0, 10.0},
            },
            {}
        },
        {
            "builtin-bt220-120570700a",
            "BT220-120570700A",
            true,
            {
                {74.0, 74.0, 10.0},
                {23.0, 42.0, 26.1},
                {23.0, 23.0, 12.5},
                {20.8, 23.0, 4.1},
                {16.0, 16.0, 9.0},
                {7.0, 16.0, 3.3},
                {3.2, 7.0, 10.0},
            },
            {}
        },
        {
            "builtin-bt220-120576000b",
            "BT220-120576000B",
            true,
            {
                {69.0, 69.0, 10.0},
                {37.0, 69.0, 8.0},
                {33.0, 33.0, 2.0},
                {29.2, 33.0, 31.8},
                {28.1, 29.2, 1.2},
                {22.6, 28.1, 5.8},
                {15.9, 22.6, 34.7},
                {14.8, 15.9, 1.5},
                {14.8, 14.8, 2.8},
                {7.0, 14.8, 3.1},
                {3.2, 7.0, 10.0},
            },
            {}
        },
        {
            "builtin-bt220-ym-tra04-0156",
            "BT220-YM .TRA04 .0156",
            true,
            {
                {68.8, 68.8, 10.0},
                {39.0, 39.0, 28.8},
                {36.0, 39.0, 3.0},
                {23.0, 28.0, 36.0},
                {26.5, 26.5, 8.8},
                {23.4, 26.5, 3.2},
                {18.0, 18.0, 2.0},
                {15.1, 18.0, 4.3},
                {15.1, 15.1, 1.4},
                {7.0, 15.1, 3.3},
                {3.2, 7.0, 10.0},
            },
            {}
        },
        {
            "builtin-bt220-ym-tra04-0219",
            "BT220-YM .TRA04 .0219",
            true,
            {
                {74.0, 74.0, 10.0},
                {46.0, 46.0, 6.7},
                {32.6, 46.0, 8.4},
                {10.4, 18.1, 12.9},
                {10.4, 10.4, 5.9},
                {14.9, 14.9, 1.5},
                {7.0, 14.9, 3.1},
                {3.2, 7.0, 10.0},
            },
            {}
        },
        {
            "builtin-bt220-ym-tra04-0232",
            "BT220-YM .TRA04 .0232",
            true,
            {
                {53.0, 53.0, 10.0},
                {10.0, 18.0, 110.2},
                {12.0, 10.0, 1.3},
                {12.0, 12.0, 1.5},
                {7.0, 12.0, 3.1},
                {3.2, 7.0, 10.0},
            },
            {}
        },
    };
    return kBuiltins;
}


std::vector<CuttingHeadPreset> effectiveCuttingHeadCatalog(const SystemConfig &cfg) {
    std::vector<CuttingHeadPreset> out = builtinCuttingHeadPresets();
    for (auto &preset : out) {
        const auto it = cfg.builtinAssociated3DFiles.find(preset.name);
        if (it != cfg.builtinAssociated3DFiles.end()) {
            preset.associated3DFile = it->second;
        }
    }
    for (auto custom : cfg.customHeadPresets) {
        custom.builtIn = false;
        out.push_back(std::move(custom));
    }
    return out;
}

std::optional<CuttingHeadPreset> findCuttingHeadPresetByName(const SystemConfig &cfg, const std::string &name) {
    const auto catalog = effectiveCuttingHeadCatalog(cfg);
    const auto it = std::find_if(catalog.begin(), catalog.end(),
                                 [&](const CuttingHeadPreset &p) { return p.name == name; });
    if (it != catalog.end()) return *it;
    return std::nullopt;
}

CuttingHeadPreset resolveActiveCuttingHeadPreset(const SystemConfig &cfg) {
    if (auto found = findCuttingHeadPresetByName(cfg, cfg.activeCuttingHeadName)) {
        return *found;
    }
    return builtinCuttingHeadPresets().front();
}

bool isBuiltinCuttingHeadName(const std::string &name) {
    const auto &builtins = builtinCuttingHeadPresets();
    return std::any_of(builtins.begin(), builtins.end(),
                       [&](const CuttingHeadPreset &p) { return p.name == name; });
}

bool validateCuttingHeadPreset(const CuttingHeadPreset &preset, std::string *error) {
    if (preset.name.empty()) {
        if (error) *error = "Cutting head preset name cannot be empty.";
        return false;
    }
    if (preset.tiers.empty()) {
        if (error) *error = "Cutting head preset must contain at least one tier.";
        return false;
    }
    for (std::size_t i = 0; i < preset.tiers.size(); ++i) {
        const auto &t = preset.tiers[i];
        if (!std::isfinite(t.bottomDiaMm) || !std::isfinite(t.topDiaMm) || !std::isfinite(t.heightMm) ||
            t.bottomDiaMm <= 0.0 || t.topDiaMm <= 0.0 || t.heightMm <= 0.0) {
            if (error) {
                *error = "Tier " + std::to_string(i + 1) +
                         " dimensions (Bottom dia., Top dia., Height) must be positive finite numbers.";
            }
            return false;
        }
    }
    return true;
}

double cuttingHeadTotalHeightMm(const CuttingHeadPreset &preset) {
    double sum = 0.0;
    for (const auto &t : preset.tiers) {
        if (std::isfinite(t.heightMm) && t.heightMm > 0.0) sum += t.heightMm;
    }
    return sum;
}

double cuttingHeadMaxDiameterMm(const CuttingHeadPreset &preset) {
    double best = 0.0;
    for (const auto &t : preset.tiers) {
        if (std::isfinite(t.bottomDiaMm)) best = std::max(best, t.bottomDiaMm);
        if (std::isfinite(t.topDiaMm)) best = std::max(best, t.topDiaMm);
    }
    return best;
}

double cuttingHeadRadiusAtHeightMm(const CuttingHeadPreset &preset, double uMmAboveTip) {
    if (preset.tiers.empty()) return 1.6;
    if (uMmAboveTip <= 0.0) {
        return std::max(0.5, 0.5 * preset.tiers.back().bottomDiaMm);
    }
    double cumH = 0.0;
    for (std::size_t rev = 0; rev < preset.tiers.size(); ++rev) {
        const auto &tier = preset.tiers[preset.tiers.size() - 1 - rev];
        const double h = std::max(1e-6, tier.heightMm);
        const double nextH = cumH + h;
        if (uMmAboveTip <= nextH + 1e-9) {
            const double alpha = std::clamp((uMmAboveTip - cumH) / h, 0.0, 1.0);
            double r = 0.5 * (tier.bottomDiaMm + alpha * (tier.topDiaMm - tier.bottomDiaMm));
            // Conservative step-transition envelope at exact tier junctions
            if (std::abs(uMmAboveTip - nextH) <= 1e-5 && rev + 1 < preset.tiers.size()) {
                const auto &upperTier = preset.tiers[preset.tiers.size() - 2 - rev];
                r = std::max(r, 0.5 * upperTier.bottomDiaMm);
            }
            return std::max(0.5, r);
        }
        cumH = nextH;
    }
    return std::max(0.5, 0.5 * preset.tiers.front().topDiaMm);
}

double mmToSystemUnit(double valMm, SystemUnitMode unit) {
    return (unit == SystemUnitMode::Imperial) ? (valMm / kMmPerInch) : valMm;
}

double systemUnitToMm(double valInUnit, SystemUnitMode unit) {
    return (unit == SystemUnitMode::Imperial) ? (valInUnit * kMmPerInch) : valInUnit;
}

const char *systemUnitSuffix(SystemUnitMode unit) {
    return (unit == SystemUnitMode::Imperial) ? "inch" : "mm";
}

std::vector<std::string> availablePriceUnits(const ReportQuotationConfig &cfg) {
    std::vector<std::string> units = {"CNY", "USD", "TWD", "HKD"};
    for (const auto &custom : cfg.customCurrencies) {
        if (!custom.empty() && std::find(units.begin(), units.end(), custom) == units.end()) {
            units.push_back(custom);
        }
    }
    if (!cfg.priceUnit.empty() && std::find(units.begin(), units.end(), cfg.priceUnit) == units.end()) {
        units.push_back(cfg.priceUnit);
    }
    return units;
}

std::string currencySymbolForUnit(const std::string &priceUnit) {
    if (priceUnit == "CNY") return "\xe5\x85\x83"; // 元
    if (priceUnit == "USD") return "$";
    if (priceUnit == "TWD") return "NT$";
    if (priceUnit == "HKD") return "HK$";
    return priceUnit.empty() ? "\xe5\x85\x83" : priceUnit;
}

ReportUserTemplate builtinSimpleReportTemplate() {
    ReportUserTemplate t;
    t.id = "builtin-simple";
    t.name = "Simple template";
    t.showPartInfo = true;
    t.showTubeInfo = true;
    t.showNestSummary = false;
    t.showNestList = true;
    return t;
}

ReportUserTemplate builtinDetailedReportTemplate() {
    ReportUserTemplate t;
    t.id = "builtin-detailed";
    t.name = "Detailed template";
    t.showPartInfo = true;
    t.showTubeInfo = true;
    t.showNestSummary = true;
    t.showNestList = true;
    return t;
}

} // namespace ltc
