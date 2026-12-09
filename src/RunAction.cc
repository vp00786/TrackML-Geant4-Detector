#include "RunAction.hh"

#include "G4Run.hh"
#include "G4SystemOfUnits.hh"
#include "G4Exception.hh"
#include "G4ios.hh"

#include "TFile.h"
#include "TTree.h"

#include <set>

namespace {
    std::set<G4int> hitVolumes;
}

RunAction::RunAction()
    : rootFile(nullptr),
      tree(nullptr),
      eventID(0),
      px(0),
      py(0),
      pz(0),
      totalEdep(0),
      numberOfHits(0)
{
}

RunAction::~RunAction()
{
    if (rootFile) {
        rootFile->Close();
        delete rootFile;
    }
}

void RunAction::BeginOfRunAction(const G4Run*)
{
    rootFile = new TFile("muon_simulation.root", "RECREATE");

    if (!rootFile || rootFile->IsZombie()) {
        G4Exception(
            "RunAction::BeginOfRunAction",
            "ROOT001",
            FatalException,
            "Could not create ROOT output file."
        );
    }

    tree = new TTree("MuonData", "Muon detector simulation data");

    tree->Branch("eventID", &eventID, "eventID/I");
    tree->Branch("px_GeV", &px, "px_GeV/D");
    tree->Branch("py_GeV", &py, "py_GeV/D");
    tree->Branch("pz_GeV", &pz, "pz_GeV/D");
    tree->Branch("totalEdep_MeV", &totalEdep, "totalEdep_MeV/D");
    tree->Branch("numberOfHits", &numberOfHits, "numberOfHits/I");

    G4cout << "\nROOT output file created: muon_simulation.root"
           << G4endl;
}

void RunAction::ResetEvent(G4int id)
{
    eventID = id;
    px = 0;
    py = 0;
    pz = 0;
    totalEdep = 0;
    numberOfHits = 0;

    hitVolumes.clear();
}

void RunAction::SetPrimaryMomentum(
    G4double x,
    G4double y,
    G4double z
)
{
    px = x / GeV;
    py = y / GeV;
    pz = z / GeV;
}

void RunAction::AddEnergyDeposit(G4double energy)
{
    totalEdep += energy / MeV;
}

void RunAction::AddHit(G4int volumeID)
{
    hitVolumes.insert(volumeID);
    numberOfHits = static_cast<G4int>(hitVolumes.size());
}

void RunAction::FillTree()
{
    if (tree) {
        tree->Fill();
    }
}

void RunAction::EndOfRunAction(const G4Run*)
{
    if (rootFile) {
        rootFile->cd();
        tree->Write();
        rootFile->Close();

        delete rootFile;
        rootFile = nullptr;
        tree = nullptr;

        G4cout << "\nROOT output file saved successfully."
               << G4endl;
    }
}
