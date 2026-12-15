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

#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#include <cmath>

using namespace tinyxml2;

namespace {

double getDouble(XMLElement* element, const char* attribute)
{
    double value;
    if (element->QueryDoubleAttribute(attribute, &value) != XML_SUCCESS) {
        throw std::runtime_error(
            std::string("Missing or invalid XML attribute: ") + attribute
        );
    }
    return value;
}

int getInt(XMLElement* element, const char* attribute)
{
    int value;
    if (element->QueryIntAttribute(attribute, &value) != XML_SUCCESS) {
        throw std::runtime_error(
            std::string("Missing or invalid XML attribute: ") + attribute
        );
    }
    return value;
}

std::string getString(XMLElement* element, const char* attribute)
{
    const char* value = element->Attribute(attribute);

    if (!value) {
        throw std::runtime_error(
            std::string("Missing XML attribute: ") + attribute
        );
    }

    return value;
}

struct DetectorVolume {
    int volumeID;
    int layerID;
    int geometryID;
    double zMin;
    double zMax;
    double innerRadius;
    double outerRadius;
};

}

// ------------------------------------------------------------
// Detector construction
// ------------------------------------------------------------

G4VPhysicalVolume* DetectorConstruction::Construct()
{
    G4cout << "\n========================================" << G4endl;
    G4cout << " TRACKML DETECTOR CONSTRUCTION" << G4endl;
    G4cout << " Loading configuration from XML" << G4endl;
    G4cout << "========================================\n" << G4endl;

    // --------------------------------------------------------
    // 1. Read XML configuration
    // --------------------------------------------------------

    XMLDocument xml;

    XMLError result = xml.LoadFile("config/detector.xml");

    if (result != XML_SUCCESS) {
        throw std::runtime_error(
            "Cannot load config/detector.xml. Run the executable "
            "from the project root directory."
        );
    }

    XMLElement* detector = xml.FirstChildElement("Detector");

    if (!detector) {
        throw std::runtime_error("Missing <Detector> XML element.");
    }

    XMLElement* worldElement = detector->FirstChildElement("World");
    XMLElement* materialsElement = detector->FirstChildElement("Materials");
    XMLElement* volumesElement = detector->FirstChildElement("Volumes");

    if (!worldElement || !materialsElement || !volumesElement) {
        throw std::runtime_error(
            "XML must contain World, Materials and Volumes elements."
        );
    }

    double worldX = getDouble(worldElement, "xHalf");
    double worldY = getDouble(worldElement, "yHalf");
    double worldZ = getDouble(worldElement, "zHalf");

    if (worldX <= 0 || worldY <= 0 || worldZ <= 0) {
        throw std::runtime_error("Invalid world dimensions.");
    }

    // --------------------------------------------------------
    // 2. Read material configuration
    // --------------------------------------------------------

    double carbonThickness = 0.0;
    double fr4Thickness = 0.0;
    double fr4Density = 0.0;

    for (XMLElement* material = materialsElement->FirstChildElement("Material");
         material;
         material = material->NextSiblingElement("Material")) {

        std::string name = getString(material, "name");

        if (name == "Carbon") {
            carbonThickness =
                getDouble(material, "thickness") * mm;
        }
        else if (name == "FR4") {
            fr4Thickness =
                getDouble(material, "thickness") * mm;

            fr4Density =
                getDouble(material, "density") * g / cm3;
        }
    }

    if (carbonThickness <= 0 || fr4Thickness <= 0 || fr4Density <= 0) {
        throw std::runtime_error("Invalid material configuration in XML.");
    }

    // --------------------------------------------------------
    // 3. Read and validate detector volumes
    // --------------------------------------------------------

    std::vector<DetectorVolume> volumes;

    for (XMLElement* volume = volumesElement->FirstChildElement("Volume");
         volume;
         volume = volume->NextSiblingElement("Volume")) {

        DetectorVolume v;

        v.volumeID = getInt(volume, "volumeID");
        v.layerID = getInt(volume, "layerID");
        v.geometryID = getInt(volume, "geometryID");

        std::string geometry = getString(volume, "geometry");

        v.zMin = getDouble(volume, "zMin") * mm;
        v.zMax = getDouble(volume, "zMax") * mm;

        v.innerRadius = getDouble(volume, "innerRadius") * mm;
        v.outerRadius = getDouble(volume, "outerRadius") * mm;

        if (geometry == "barrel" && v.geometryID != 0) {
            throw std::runtime_error("Barrel geometryID must be 0.");
        }

        if (geometry == "endcap" && v.geometryID != 1) {
            throw std::runtime_error("Endcap geometryID must be 1.");
        }

        if (geometry != "barrel" && geometry != "endcap") {
            throw std::runtime_error("Unknown detector geometry: " + geometry);
        }

        if (v.zMax <= v.zMin) {
            throw std::runtime_error("Invalid Z dimensions in detector XML.");
        }

        if (v.innerRadius <= 0 || v.outerRadius <= v.innerRadius) {
            throw std::runtime_error("Invalid radial dimensions in detector XML.");
        }

        if (v.geometryID == 0 && v.innerRadius <= carbonThickness) {
            throw std::runtime_error(
                "Barrel inner radius is too small for the Carbon layer."
            );
        }

        if (v.outerRadius + fr4Thickness >= std::min(worldX, worldY)) {
            throw std::runtime_error("Detector exceeds world radial dimensions.");
        }

        if (v.zMin - carbonThickness <= -worldZ ||
            v.zMax + fr4Thickness >= worldZ) {
            throw std::runtime_error("Detector exceeds world Z dimensions.");
        }

        volumes.push_back(v);
    }

    if (volumes.size() != 48) {
        throw std::runtime_error(
            "Expected 48 detector records, found " +
            std::to_string(volumes.size())
        );
    }

    G4cout << "XML loaded successfully." << G4endl;
    G4cout << "Validated detector records: "
           << volumes.size() << G4endl;

    // --------------------------------------------------------
    // 4. Create materials
    // --------------------------------------------------------

    auto nist = G4NistManager::Instance();

    G4Material* air =
        nist->FindOrBuildMaterial("G4_AIR");

    G4Material* silicon =
        nist->FindOrBuildMaterial("G4_Si");

    G4Material* carbon =
        nist->FindOrBuildMaterial("G4_C");

    G4Material* silica =
        nist->FindOrBuildMaterial("G4_SILICON_DIOXIDE");

    G4Material* polyethylene =
        nist->FindOrBuildMaterial("G4_POLYETHYLENE");

    G4Material* fr4 = G4Material::GetMaterial("FR4", false);

    if (!fr4) {
        fr4 = new G4Material("FR4", fr4Density, 2);
        fr4->AddMaterial(silica, 0.60);
        fr4->AddMaterial(polyethylene, 0.40);
    }

    // --------------------------------------------------------
    // 5. Create world
    // --------------------------------------------------------

    auto worldSolid = new G4Box(
        "WorldSolid",
        worldX * mm,
        worldY * mm,
        worldZ * mm
    );

    auto worldLogical = new G4LogicalVolume(
        worldSolid,
        air,
        "WorldLogical"
    );

    auto worldPhysical = new G4PVPlacement(
        nullptr,
        G4ThreeVector(),
        worldLogical,
        "World",
        nullptr,
        false,
        0,
        true
    );

    // --------------------------------------------------------
    // 6. Visualisation attributes
    // --------------------------------------------------------

    auto siliconVis = new G4VisAttributes(
        G4Colour(0.1, 0.3, 1.0)
    );

    auto carbonVis = new G4VisAttributes(
        G4Colour(0.5, 0.5, 0.5)
    );

    auto fr4Vis = new G4VisAttributes(
        G4Colour(0.1, 0.8, 0.2)
    );

    siliconVis->SetVisibility(true);
    carbonVis->SetVisibility(true);
    fr4Vis->SetVisibility(true);

    // --------------------------------------------------------
    // 7. Construct detector geometry
    // --------------------------------------------------------

    int siliconCount = 0;
    int carbonCount = 0;
    int fr4Count = 0;

    for (const auto& v : volumes) {

        double halfZ = (v.zMax - v.zMin) / 2.0;
        double zCenter = (v.zMax + v.zMin) / 2.0;

        auto siliconSolid = new G4Tubs(
            "SiliconSolid",
            v.innerRadius,
            v.outerRadius,
            halfZ,
            0.0,
            360.0 * deg
        );

        auto siliconLogical = new G4LogicalVolume(
            siliconSolid,
            silicon,
            "SiliconLogical"
        );

        siliconLogical->SetVisAttributes(siliconVis);

        new G4PVPlacement(
            nullptr,
            G4ThreeVector(0, 0, zCenter),
            siliconLogical,
            "Silicon",
            worldLogical,
            false,
            siliconCount,
            true
        );

        siliconCount++;

        // ----------------------------------------------------
        // Barrel: Carbon and FR4 layers are radial
        // ----------------------------------------------------

        if (v.geometryID == 0) {

            // Carbon layer inside Silicon
            auto carbonSolid = new G4Tubs(
                "CarbonSolid",
                v.innerRadius - carbonThickness,
                v.innerRadius,
                halfZ,
                0.0,
                360.0 * deg
            );

            auto carbonLogical = new G4LogicalVolume(
                carbonSolid,
                carbon,
                "CarbonLogical"
            );

            carbonLogical->SetVisAttributes(carbonVis);

            new G4PVPlacement(
                nullptr,
                G4ThreeVector(0, 0, zCenter),
                carbonLogical,
                "Carbon",
                worldLogical,
                false,
                carbonCount,
                true
            );

            carbonCount++;

            // FR4 layer outside Silicon
            auto fr4Solid = new G4Tubs(
                "FR4Solid",
                v.outerRadius,
                v.outerRadius + fr4Thickness,
                halfZ,
                0.0,
                360.0 * deg
            );

            auto fr4Logical = new G4LogicalVolume(
                fr4Solid,
                fr4,
                "FR4Logical"
            );

            fr4Logical->SetVisAttributes(fr4Vis);

            new G4PVPlacement(
                nullptr,
                G4ThreeVector(0, 0, zCenter),
                fr4Logical,
                "FR4",
                worldLogical,
                false,
                fr4Count,
                true
            );

            fr4Count++;
        }

        // ----------------------------------------------------
        // Endcap: Carbon and FR4 layers are axial
        // ----------------------------------------------------

        else if (v.geometryID == 1) {

            // Carbon layer before Silicon along Z
            auto carbonSolid = new G4Tubs(
                "CarbonSolid",
                v.innerRadius,
                v.outerRadius,
                carbonThickness / 2.0,
                0.0,
                360.0 * deg
            );

            auto carbonLogical = new G4LogicalVolume(
                carbonSolid,
                carbon,
                "CarbonLogical"
            );

            carbonLogical->SetVisAttributes(carbonVis);

            new G4PVPlacement(
                nullptr,
                G4ThreeVector(
                    0,
                    0,
                    v.zMin - carbonThickness / 2.0
                ),
                carbonLogical,
                "Carbon",
                worldLogical,
                false,
                carbonCount,
                true
            );

            carbonCount++;

            // FR4 layer after Silicon along Z
            auto fr4Solid = new G4Tubs(
                "FR4Solid",
                v.innerRadius,
                v.outerRadius,
                fr4Thickness / 2.0,
                0.0,
                360.0 * deg
            );

            auto fr4Logical = new G4LogicalVolume(
                fr4Solid,
                fr4,
                "FR4Logical"
            );

            fr4Logical->SetVisAttributes(fr4Vis);

            new G4PVPlacement(
                nullptr,
                G4ThreeVector(
                    0,
                    0,
                    v.zMax + fr4Thickness / 2.0
                ),
                fr4Logical,
                "FR4",
                worldLogical,
                false,
                fr4Count,
                true
            );

            fr4Count++;
        }
    }

    // --------------------------------------------------------
    // 8. Construction summary
    // --------------------------------------------------------

    G4cout << "\n========================================" << G4endl;
    G4cout << " DETECTOR GEOMETRY CONSTRUCTED" << G4endl;
    G4cout << "========================================" << G4endl;

    G4cout << "XML records: " << volumes.size() << G4endl;
    G4cout << "Silicon volumes: " << siliconCount << G4endl;
    G4cout << "Carbon volumes:  " << carbonCount << G4endl;
    G4cout << "FR4 volumes:     " << fr4Count << G4endl;

    G4cout << "Total volumes:   "
           << siliconCount + carbonCount + fr4Count
           << G4endl;

    G4cout << "========================================\n" << G4endl;

    return worldPhysical;
}
