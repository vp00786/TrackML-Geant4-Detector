#include "DetectorConstruction.hh"
#include "ActionInitialization.hh"
#include "G4RunManager.hh"
#include "G4UImanager.hh"
#include "G4VisExecutive.hh"
#include "G4UIExecutive.hh"
#include "G4PhysListFactory.hh"

#include <iostream>

int main(int argc, char** argv)
{
    auto runManager = new G4RunManager();

// Initialize physics list FIRST
G4PhysListFactory factory;
auto physics = factory.GetReferencePhysList("FTFP_BERT");

if (!physics) {
    std::cerr << "ERROR: Could not load FTFP_BERT physics list."
              << std::endl;
    delete runManager;
    return 1;
}

runManager->SetUserInitialization(physics);

// Register detector and actions AFTER physics
runManager->SetUserInitialization(new DetectorConstruction());
runManager->SetUserInitialization(new ActionInitialization());
    auto uiManager = G4UImanager::GetUIpointer();

    // INTERACTIVE MODE: No command-line macro supplied
    if (argc == 1) {

        std::cout << "\nStarting Geant4 in INTERACTIVE mode...\n";

        auto visManager = new G4VisExecutive();
        visManager->Initialize();

        auto ui = new G4UIExecutive(argc, argv);

        uiManager->ApplyCommand("/control/execute macros/vis.mac");

        ui->SessionStart();

        delete ui;
        delete visManager;
    }

    // BATCH MODE: Execute supplied macro without visualization
    else {

        std::cout << "\nStarting Geant4 in BATCH mode...\n";
        std::cout << "Visualization is disabled.\n";

        G4String macro = argv[1];

        G4String command = "/control/execute ";
        uiManager->ApplyCommand(command + macro);
    }

    delete runManager;

    std::cout << "\nGeant4 execution completed.\n";

    return 0;
}
