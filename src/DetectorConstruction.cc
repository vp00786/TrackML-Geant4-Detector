#include "DetectorConstruction.hh"

#include "G4Box.hh"
#include "G4Tubs.hh"
#include "G4LogicalVolume.hh"
#include "G4PVPlacement.hh"
#include "G4NistManager.hh"
#include "G4SystemOfUnits.hh"
#include "G4VisAttributes.hh"
#include "G4Colour.hh"
#include "G4ThreeVector.hh"
#include "G4PhysicalConstants.hh"
#include "G4ios.hh"

#include <fstream>
#include <sstream>
#include <vector>
#include <string>

G4VPhysicalVolume* DetectorConstruction::Construct()
{
    auto nist = G4NistManager::Instance();

    auto air = nist->FindOrBuildMaterial("G4_AIR");
    auto silicon = nist->FindOrBuildMaterial("G4_Si");

    auto worldSolid = new G4Box(
        "World", 3000*mm, 3000*mm, 3500*mm
    );

    auto worldLV = new G4LogicalVolume(
        worldSolid, air, "WorldLV"
    );

    worldLV->SetVisAttributes(G4VisAttributes::GetInvisible());

    auto worldPV = new G4PVPlacement(
        nullptr, G4ThreeVector(),
        worldLV, "WorldPV",
        nullptr, false, 0, true
    );

    std::ifstream file("data/dimension.csv");

    if (!file.is_open()) {
        G4Exception(
            "DetectorConstruction::Construct",
            "CSV001",
            FatalException,
            "Cannot open data/dimension.csv"
        );
    }

    std::string line;
    std::getline(file, line); // Skip header

    G4int count = 0;

    while (std::getline(file, line)) {
        if (line.empty()) continue;

        std::stringstream ss(line);
        std::string cell;
        std::vector<G4double> v;

        while (std::getline(ss, cell, ',')) {
            try {
                v.push_back(std::stod(cell));
            } catch (...) {
                v.push_back(0.0);
            }
        }

        // CSV has 14 columns, not 15
        if (v.size() != 14) {
            G4cerr << "Invalid column count: " << v.size()
                   << " in row: " << line << G4endl;
            continue;
        }

        G4int volumeID = static_cast<G4int>(v[0]);
        G4int layerID  = static_cast<G4int>(v[1]);
        G4int geometry = static_cast<G4int>(v[2]);

        G4double zMin = v[7] * mm;
        G4double zMax = v[8] * mm;

        G4double innerRadius;
        G4double outerRadius;

        if (geometry == 0) {
            // Barrel
            innerRadius = v[12] * mm;
            outerRadius = v[13] * mm;
        }
        else if (geometry == 1) {
            // Endcap
            innerRadius = v[10] * mm;
            outerRadius = v[11] * mm;
        }
        else {
            G4cerr << "Unknown geometry: " << geometry << G4endl;
            continue;
        }

        G4double halfZ = (zMax - zMin) / 2.0;
        G4double zCenter = (zMax + zMin) / 2.0;

        if (halfZ <= 0 ||
            innerRadius < 0 ||
            outerRadius <= innerRadius) {
            G4cerr << "Invalid dimensions for volume "
                   << volumeID << ", layer " << layerID << G4endl;
            continue;
        }

        auto solid = new G4Tubs(
            "DetectorSolid_" + std::to_string(count),
            innerRadius,
            outerRadius,
            halfZ,
            0.0,
            twopi
        );

        auto logical = new G4LogicalVolume(
            solid, silicon,
            "DetectorLV_" + std::to_string(count)
        );

        G4Colour colour;

        if (volumeID >= 7 && volumeID <= 9)
            colour = G4Colour(0.1, 0.3, 1.0);
        else if (volumeID >= 12 && volumeID <= 14)
            colour = G4Colour(0.1, 0.8, 0.3);
        else
            colour = G4Colour(1.0, 0.5, 0.1);

        logical->SetVisAttributes(
            new G4VisAttributes(colour)
        );

        new G4PVPlacement(
            nullptr,
            G4ThreeVector(0, 0, zCenter),
            logical,
            "DetectorPV_" + std::to_string(count),
            worldLV,
            false,
            count,
            true
        );

        ++count;
    }

    G4cout << "\nSuccessfully constructed "
           << count << " detector volumes from CSV.\n"
           << G4endl;

    return worldPV;
}
