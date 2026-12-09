#include "SteppingAction.hh"
#include "RunAction.hh"

#include "G4Step.hh"
#include "G4Track.hh"
#include "G4StepPoint.hh"
#include "G4VPhysicalVolume.hh"
#include "G4LogicalVolume.hh"
#include "G4Material.hh"

SteppingAction::SteppingAction(RunAction* action)
    : runAction(action)
{
}

void SteppingAction::UserSteppingAction(const G4Step* step)
{
    // Get energy deposited during this step
    G4double energyDeposit = step->GetTotalEnergyDeposit();

    // Ignore steps with no energy deposition
    if (energyDeposit <= 0)
        return;

    // Get the physical volume where the step occurred
    auto volume =
        step->GetPreStepPoint()->GetPhysicalVolume();

    if (!volume)
        return;

    // Only record energy deposited in silicon
    auto material =
        volume->GetLogicalVolume()->GetMaterial();

    if (material->GetName() != "G4_Si")
        return;

    // Record energy deposit
    runAction->AddEnergyDeposit(energyDeposit);

    // Record detector volume hit using its copy number
    runAction->AddHit(volume->GetCopyNo());
}
