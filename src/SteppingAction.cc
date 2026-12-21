#include "SteppingAction.hh"
#include "RunAction.hh"

#include "G4Step.hh"
#include "G4Track.hh"
#include "G4StepPoint.hh"
#include "G4VPhysicalVolume.hh"
#include "G4LogicalVolume.hh"
#include "G4ParticleDefinition.hh"
#include "G4ThreeVector.hh"
#include "G4StepStatus.hh"

SteppingAction::SteppingAction(RunAction* action)
    : runAction(action)
{
}

void SteppingAction::UserSteppingAction(const G4Step* step)
{
    auto prePoint = step->GetPreStepPoint();
    auto postPoint = step->GetPostStepPoint();

    auto volume = prePoint->GetPhysicalVolume();

    if (!volume)
        return;

    auto logicalVolume = volume->GetLogicalVolume();

    // Only record active silicon detector blocks.
    if (logicalVolume->GetName().find("Active_") != 0)
        return;

    G4double energyDeposit = step->GetTotalEnergyDeposit();

    // Record every step with positive energy deposition.
    if (energyDeposit > 0) {

        auto track = step->GetTrack();

        G4int block = volume->GetCopyNo();
        G4int layer = runAction->GetLayerID(block);

        auto position = postPoint->GetPosition();

        runAction->RecordHit(
            track->GetDefinition()->GetPDGEncoding(),
            track->GetTrackID(),
            block,
            block,  // Physical component ID (copy number)
            layer,
            position.x(),
            position.y(),
            position.z(),
            energyDeposit
        );
    }

    // Record primary particle momentum when it exits an active silicon block.
    if (postPoint->GetStepStatus() == fGeomBoundary) {

        auto track = step->GetTrack();

        // Track ID 1 is the primary particle in this single-particle setup.
        if (track->GetTrackID() == 1) {

            auto momentum = postPoint->GetMomentum();

            runAction->SetMomentumAfterSilicon(
                momentum.x(),
                momentum.y(),
                momentum.z()
            );
        }
    }
}
