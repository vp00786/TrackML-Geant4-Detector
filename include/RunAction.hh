#ifndef RUN_ACTION_HH
#define RUN_ACTION_HH

#include "G4UserRunAction.hh"
#include "globals.hh"

#include <map>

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

    void SetPrimaryMomentum(G4double x, G4double y, G4double z);

    void SetMomentumAfterSilicon(G4double x, G4double y, G4double z);

    void AddEnergyDeposit(G4double energy);
    void AddHit(G4int volumeID);

    void RecordHit(
        G4int particleID,
        G4int trackID,
        G4int blockID,
        G4int volumeID,
        G4int layerID,
        G4double x,
        G4double y,
        G4double z,
        G4double energy
    );

    G4int GetLayerID(G4int blockID) const;

    void FillTree();

private:
    TFile* rootFile;
    TTree* tree;
    TTree* hitTree;

    G4int eventID;

    G4double px, py, pz;
    G4double afterPx, afterPy, afterPz;

    G4double totalEdep;
    G4int numberOfHits;

    // Maps XML blockID to its corresponding layerID.
    std::map<G4int, G4int> blockLayerMap;

    // Hit tree variables
    G4int hitEventID;
    G4int particleID;
    G4int trackID;
    G4int blockID;
    G4int volumeID;
    G4int layerID;

    G4double hitX, hitY, hitZ;
    G4double hitEnergy;
};

#endif
