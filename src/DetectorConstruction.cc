#include "DetectorConstruction.hh"

#include "G4Box.hh"
#include "G4Tubs.hh"
#include "G4LogicalVolume.hh"
#include "G4PVPlacement.hh"
#include "G4NistManager.hh"
#include "G4Material.hh"
#include "G4SystemOfUnits.hh"
#include "G4VisAttributes.hh"
#include "G4Colour.hh"
#include "G4ios.hh"

#include <tinyxml2.h>
#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

using namespace tinyxml2;

namespace {

std::string getString(const XMLElement* element, const char* attribute)
{
    const char* value = element->Attribute(attribute);

    if (!value || !*value) {
        throw std::runtime_error(
            std::string("Missing XML attribute: ") + attribute +
            " at line " + std::to_string(element->GetLineNum())
        );
    }

    return value;
}

double getDouble(const XMLElement* element, const char* attribute)
{
    const auto text = getString(element, attribute);
    std::size_t consumed = 0;
    double value;

    try {
        value = std::stod(text, &consumed);
    }
    catch (const std::exception&) {
        throw std::runtime_error(
            std::string("Invalid number: ") + attribute +
            " at line " + std::to_string(element->GetLineNum())
        );
    }

    if (consumed != text.size() || !std::isfinite(value)) {
        throw std::runtime_error(
            std::string("Invalid number: ") + attribute +
            " at line " + std::to_string(element->GetLineNum())
        );
    }

    return value;
}

int getInt(const XMLElement* element, const char* attribute)
{
    const auto text = getString(element, attribute);
    std::size_t consumed = 0;
    int value;

    try {
        value = std::stoi(text, &consumed);
    }
    catch (const std::exception&) {
        throw std::runtime_error(
            std::string("Invalid integer: ") + attribute +
            " at line " + std::to_string(element->GetLineNum())
        );
    }

    if (consumed != text.size()) {
        throw std::runtime_error(
            std::string("Invalid integer: ") + attribute +
            " at line " + std::to_string(element->GetLineNum())
        );
    }

    return value;
}

bool getFlag(const XMLElement* element, const char* attribute)
{
    const auto value = getString(element, attribute);

    if (value != "0" && value != "1") {
        throw std::runtime_error(
            std::string(attribute) + " must be 0 or 1 at line " +
            std::to_string(element->GetLineNum())
        );
    }

    return value == "1";
}

struct DetectorVolume {
    int blockID;
    int volumeID;
    int layerID;
    int geometryID;
    std::string material;
    bool active;
    bool enabled;
    bool visible;
    double zMin;
    double zMax;
    double innerRadius;
    double outerRadius;
};

struct MaterialConfig {
    std::string geant4;
    double density = 0.0;
};

bool overlaps(const DetectorVolume& a, const DetectorVolume& b)
{
    constexpr double tolerance = 1e-7;

    return std::min(a.outerRadius, b.outerRadius) -
               std::max(a.innerRadius, b.innerRadius) > tolerance &&
           std::min(a.zMax, b.zMax) -
               std::max(a.zMin, b.zMin) > tolerance;
}

}

G4VPhysicalVolume* DetectorConstruction::Construct()
{
    G4cout << "\n=== TRACKML DETECTOR: XML CONFIGURATION ===" << G4endl;

    // 1. Read detector XML configuration.

    XMLDocument xml;

    if (xml.LoadFile("config/detector.xml") != XML_SUCCESS) {
        throw std::runtime_error("Cannot load config/detector.xml.");
    }

    auto* detector = xml.FirstChildElement("Detector");

    if (!detector)
        throw std::runtime_error("Missing <Detector> element.");

    const auto detectorType = getString(detector, "detectorType");

    if (detectorType == "GCAP-CMS") {
        throw std::runtime_error(
            "GCAP-CMS is not configured. Supply its geometry before selecting it."
        );
    }

    if (detectorType != "Tracker")
        throw std::runtime_error("Unknown detectorType: " + detectorType);

    // Read and validate 48-bit block mask.

    const auto blockMask = getString(detector, "blockMask");

    if (blockMask.size() != 48 ||
        blockMask.find_first_not_of("01") != std::string::npos) {

        throw std::runtime_error(
            "blockMask must contain exactly 48 binary digits."
        );
    }

    if (getString(detector, "units") != "mm")
        throw std::runtime_error("Only mm length units are supported.");

    auto* world = detector->FirstChildElement("World");
    auto* materialsElement = detector->FirstChildElement("Materials");
    auto* volumesElement = detector->FirstChildElement("Volumes");

    if (!world || !materialsElement || !volumesElement) {
        throw std::runtime_error(
            "XML must contain World, Materials and Volumes."
        );
    }

    const double worldX = getDouble(world, "xHalf");
    const double worldY = getDouble(world, "yHalf");
    const double worldZ = getDouble(world, "zHalf");

    if (worldX <= 0 || worldY <= 0 || worldZ <= 0)
        throw std::runtime_error("World half-lengths must be positive.");

    // 2. Map each detector assembly to its Silicon block ID.

    std::map<std::pair<int, int>, int> assemblyBitByKey;

    for (auto* element = volumesElement->FirstChildElement("Volume");
         element;
         element = element->NextSiblingElement("Volume")) {

        if (getString(element, "material") == "Silicon") {

            const int volumeID = getInt(element, "volumeID");
            const int layerID = getInt(element, "layerID");
            const int blockID = getInt(element, "blockID");

            if (blockID < 0 || blockID >= 48) {
                throw std::runtime_error(
                    "Silicon blockID must be between 0 and 47."
                );
            }

            const auto key = std::make_pair(volumeID, layerID);

            if (!assemblyBitByKey.emplace(key, blockID).second) {
                throw std::runtime_error(
                    "Duplicate Silicon assembly mapping."
                );
            }
        }
    }

    if (assemblyBitByKey.size() != 48) {
        throw std::runtime_error(
            "Expected exactly 48 Silicon detector assemblies."
        );
    }

    // 3. Read material definitions.

    std::map<std::string, MaterialConfig> materialConfigs;

    for (auto* element = materialsElement->FirstChildElement("Material");
         element;
         element = element->NextSiblingElement("Material")) {

        const auto name = getString(element, "name");

        MaterialConfig config;

        if (name == "FR4") {

            config.density = getDouble(element, "density");

            if (config.density <= 0)
                throw std::runtime_error("FR4 density must be positive.");

        } else {

            config.geant4 = getString(element, "geant4");
        }

        if (!materialConfigs.emplace(name, config).second)
            throw std::runtime_error("Duplicate material: " + name);
    }

    if (materialConfigs.empty())
        throw std::runtime_error("No material definitions.");

    // 4. Validate all XML volume rows.

    std::vector<DetectorVolume> volumes;
    std::set<int> blockIDs;

    for (auto* element = volumesElement->FirstChildElement("Volume");
         element;
         element = element->NextSiblingElement("Volume")) {

        DetectorVolume v;

        v.blockID = getInt(element, "blockID");
        v.volumeID = getInt(element, "volumeID");
        v.layerID = getInt(element, "layerID");
        v.geometryID = getInt(element, "geometryID");

        const auto geometry = getString(element, "geometry");

        v.material = getString(element, "material");

        const auto type = getString(element, "type");

        v.enabled = getFlag(element, "enabled");
        v.visible = getFlag(element, "visible");

        const auto assemblyKey =
            std::make_pair(v.volumeID, v.layerID);

        const auto assemblyIt =
            assemblyBitByKey.find(assemblyKey);

        if (assemblyIt == assemblyBitByKey.end()) {
            throw std::runtime_error(
                "No Silicon assembly found for block " +
                std::to_string(v.blockID)
            );
        }

        const int assemblyBit = assemblyIt->second;

        // Effective enable = XML enabled AND block mask.

        v.enabled = v.enabled &&
                    (blockMask[assemblyBit] == '1');

        v.zMin = getDouble(element, "zMin");
        v.zMax = getDouble(element, "zMax");

        v.innerRadius = getDouble(element, "innerRadius");
        v.outerRadius = getDouble(element, "outerRadius");

        const auto label =
            "Block " + std::to_string(v.blockID) + ": ";

        if (v.blockID < 0 || v.volumeID < 0 || v.layerID < 0)
            throw std::runtime_error(label + "IDs must be non-negative.");

        if (!blockIDs.insert(v.blockID).second)
            throw std::runtime_error(label + "duplicate blockID.");

        if (!((geometry == "barrel" && v.geometryID == 0) ||
              (geometry == "endcap" && v.geometryID == 1))) {

            throw std::runtime_error(
                label + "invalid geometry / geometryID."
            );
        }

        if (type != "active" && type != "passive")
            throw std::runtime_error(label + "type must be active or passive.");

        v.active = type == "active";

        if (!materialConfigs.count(v.material))
            throw std::runtime_error(label + "undefined material " + v.material);

        if (v.innerRadius < 0 || v.outerRadius <= v.innerRadius)
            throw std::runtime_error(label + "invalid radial dimensions.");

        if (v.zMax <= v.zMin)
            throw std::runtime_error(label + "zMax must be greater than zMin.");

        if (v.outerRadius >= std::min(worldX, worldY) ||
            v.zMin <= -worldZ || v.zMax >= worldZ) {

            throw std::runtime_error(
                label + "block exceeds world dimensions."
            );
        }

        volumes.push_back(v);
    }

    if (volumes.empty())
        throw std::runtime_error("No Volume rows in XML.");

    // 5. Check overlaps for enabled blocks only.

    for (std::size_t i = 0; i < volumes.size(); ++i) {

        if (!volumes[i].enabled)
            continue;

        for (std::size_t j = i + 1; j < volumes.size(); ++j) {

            if (volumes[j].enabled &&
                overlaps(volumes[i], volumes[j])) {

                throw std::runtime_error(
                    "Overlapping blockIDs: " +
                    std::to_string(volumes[i].blockID) +
                    " and " +
                    std::to_string(volumes[j].blockID)
                );
            }
        }
    }

    // 6. Resolve configured materials.

    auto* nist = G4NistManager::Instance();

    std::map<std::string, G4Material*> materials;

    for (const auto& entry : materialConfigs) {

        const auto& name = entry.first;
        const auto& config = entry.second;

        G4Material* material = nullptr;

        if (name == "FR4") {

            material = G4Material::GetMaterial("FR4", false);

            const double density = config.density * g / cm3;

            if (material &&
                std::abs(material->GetDensity() - density) >
                    1e-9 * g / cm3) {

                throw std::runtime_error(
                    "FR4 density changed; restart the simulation."
                );
            }

            if (!material) {

                auto* silica =
                    nist->FindOrBuildMaterial("G4_SILICON_DIOXIDE");

                auto* polyethylene =
                    nist->FindOrBuildMaterial("G4_POLYETHYLENE");

                material = new G4Material("FR4", density, 2);

                material->AddMaterial(silica, 0.60);
                material->AddMaterial(polyethylene, 0.40);
            }

        } else {

            material = nist->FindOrBuildMaterial(config.geant4);
        }

        if (!material)
            throw std::runtime_error("Unknown Geant4 material for " + name);

        materials.emplace(name, material);
    }

    G4cout << "XML validation: SUCCESS ("
           << volumes.size() << " blocks)" << G4endl;

    // 7. Construct world.

    auto* air = nist->FindOrBuildMaterial("G4_AIR");

    auto* worldSolid = new G4Box(
        "WorldSolid",
        worldX * mm,
        worldY * mm,
        worldZ * mm
    );

    auto* worldLogical = new G4LogicalVolume(
        worldSolid,
        air,
        "WorldLogical"
    );

    auto* worldPhysical = new G4PVPlacement(
        nullptr,
        G4ThreeVector(),
        worldLogical,
        "World",
        nullptr,
        false,
        0,
        true
    );

    // 8. Construct enabled detector volumes.

    int activeCount = 0;
    int passiveCount = 0;
    int disabledCount = 0;
    int hiddenCount = 0;

    for (const auto& v : volumes) {

        if (!v.enabled) {
            ++disabledCount;
            continue;
        }

        const auto name =
            std::string(v.active ? "Active_" : "Passive_") +
            v.material + "_" +
            std::to_string(v.blockID);

        const double halfZ =
            (v.zMax - v.zMin) * mm / 2.0;

        const double zCenter =
            (v.zMax + v.zMin) * mm / 2.0;

        auto* solid = new G4Tubs(
            name + "_Solid",
            v.innerRadius * mm,
            v.outerRadius * mm,
            halfZ,
            0.0,
            360.0 * deg
        );

        auto* logical = new G4LogicalVolume(
            solid,
            materials.at(v.material),
            name
        );

        // Material colours.

        G4Colour colour(0.1, 0.3, 1.0);

        if (v.material == "Carbon")
            colour = G4Colour(0.5, 0.5, 0.5);

        else if (v.material == "FR4")
            colour = G4Colour(0.1, 0.8, 0.2);

        auto* vis = new G4VisAttributes(colour);

        vis->SetVisibility(v.visible);

        logical->SetVisAttributes(vis);

        // Stable copy number.

        new G4PVPlacement(
            nullptr,
            G4ThreeVector(0, 0, zCenter),
            logical,
            name,
            worldLogical,
            false,
            v.blockID,
            true
        );

        if (v.active)
            ++activeCount;
        else
            ++passiveCount;

        if (!v.visible)
            ++hiddenCount;
    }

    // 9. Print detector construction summary.

    G4cout << "\n=== DETECTOR GEOMETRY CONSTRUCTED ===" << G4endl;

    G4cout << "Detector type: "
           << detectorType << G4endl;

    G4cout << "Block Mask: "
           << blockMask << G4endl;

    G4cout << "Validated XML blocks: "
           << volumes.size() << G4endl;

    G4cout << "Active blocks: "
           << activeCount << G4endl;

    G4cout << "Passive blocks: "
           << passiveCount << G4endl;

    G4cout << "Disabled blocks: "
           << disabledCount << G4endl;

    G4cout << "Hidden constructed blocks: "
           << hiddenCount << G4endl;

    G4cout << "Total constructed blocks: "
           << activeCount + passiveCount << G4endl;

    // IMPORTANT: Return the constructed world.

    return worldPhysical;
}
