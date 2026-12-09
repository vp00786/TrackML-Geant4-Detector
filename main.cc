#include "DetectorConstruction.hh"

#include "G4RunManager.hh"
#include "G4UImanager.hh"
#include "G4VisExecutive.hh"
#include "G4UIExecutive.hh"
#include "G4PhysListFactory.hh"

int main(int argc, char** argv)
{
    auto runManager = new G4RunManager();

    runManager->SetUserInitialization(new DetectorConstruction());

    G4PhysListFactory factory;
    auto physics = factory.GetReferencePhysList("FTFP_BERT");
    runManager->SetUserInitialization(physics);

    auto visManager = new G4VisExecutive();
    visManager->Initialize();

    auto uiManager = G4UImanager::GetUIpointer();

    if (argc == 1) {
        auto ui = new G4UIExecutive(argc, argv);
        uiManager->ApplyCommand("/control/execute macros/vis.mac");
        ui->SessionStart();
        delete ui;
    } else {
        G4String command = "/control/execute ";
        G4String macro = argv[1];
        uiManager->ApplyCommand(command + macro);
    }

    delete visManager;
    delete runManager;

    return 0;
}
