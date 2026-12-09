#ifndef RUN_ACTION_HH
#define RUN_ACTION_HH

#include "G4UserRunAction.hh"
#include "globals.hh"

class TFile;
class TTree;
class G4Run;

class RunAction : public G4UserRunAction
{
public:
    RunAction();
    ~RunAction() override;

    void BeginOfRunAction(const G4Run*) override;
    void EndOfRunAction(const G4Run*) override;

    void ResetEvent(G4int id);

void SetPrimaryMomentum(
    G4double x,
    G4double y,
    G4double z
);

    void AddEnergyDeposit(G4double energy);
    void AddHit(G4int volumeID);
    void FillTree();

private:
    TFile* rootFile;
    TTree* tree;

    G4int eventID;
    G4double px, py, pz;
    G4double totalEdep;
    G4int numberOfHits;
};

#endif
