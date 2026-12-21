#include "RunAction.hh"

#include "G4Run.hh"
#include "G4SystemOfUnits.hh"
#include "G4Exception.hh"
#include "G4ios.hh"

#include "TFile.h"
#include "TTree.h"

#include <tinyxml2.h>

#include <stdexcept>
#include <string>

RunAction::RunAction()
    : rootFile(nullptr),
      tree(nullptr),
      hitTree(nullptr),
      eventID(0),
      px(0), py(0), pz(0),
      afterPx(0), afterPy(0), afterPz(0),
      totalEdep(0),
      numberOfHits(0),
      hitEventID(0),
      particleID(0),
      trackID(0),
      blockID(0),
      volumeID(0),
      layerID(0),
      hitX(0), hitY(0), hitZ(0),
      hitEnergy(0)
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
    // Read blockID-to-layerID mapping from XML.
    tinyxml2::XMLDocument xml;

    if (xml.LoadFile("config/detector.xml") != tinyxml2::XML_SUCCESS) {
        G4Exception(
            "RunAction::BeginOfRunAction",
            "XML001",
            FatalException,
            "Could not load detector.xml."
        );
    }

    auto* detector = xml.FirstChildElement("Detector");
    auto* volumes = detector
        ? detector->FirstChildElement("Volumes")
        : nullptr;

    if (!volumes) {
        G4Exception(
            "RunAction::BeginOfRunAction",
            "XML002",
            FatalException,
            "Missing Volumes element in detector.xml."
        );
    }

    blockLayerMap.clear();

    for (auto* element = volumes->FirstChildElement("Volume");
         element;
         element = element->NextSiblingElement("Volume")) {

        G4int block = -1;
        G4int layer = -1;

        if (element->QueryIntAttribute("blockID", &block) != tinyxml2::XML_SUCCESS ||
            element->QueryIntAttribute("layerID", &layer) != tinyxml2::XML_SUCCESS) {

            G4Exception(
                "RunAction::BeginOfRunAction",
                "XML003",
                FatalException,
                "Invalid blockID or layerID in detector.xml."
            );
        }

        blockLayerMap[block] = layer;
    }

    // Create ROOT file.
    rootFile = new TFile("muon_simulation.root", "RECREATE");

    if (!rootFile || rootFile->IsZombie()) {
        G4Exception(
            "RunAction::BeginOfRunAction",
            "ROOT001",
            FatalException,
            "Could not create ROOT output file."
        );
    }

    // EVENT TREE: one entry per event.
    tree = new TTree("MuonData", "Event-level detector simulation data");

    tree->Branch("eventID", &eventID, "eventID/I");

    tree->Branch("px_GeV", &px, "px_GeV/D");
    tree->Branch("py_GeV", &py, "py_GeV/D");
    tree->Branch("pz_GeV", &pz, "pz_GeV/D");

    tree->Branch("afterSilicon_px_GeV", &afterPx, "afterSilicon_px_GeV/D");
    tree->Branch("afterSilicon_py_GeV", &afterPy, "afterSilicon_py_GeV/D");
    tree->Branch("afterSilicon_pz_GeV", &afterPz, "afterSilicon_pz_GeV/D");

    tree->Branch("totalEdep_MeV", &totalEdep, "totalEdep_MeV/D");
    tree->Branch("numberOfHits", &numberOfHits, "numberOfHits/I");

    // HIT TREE: one entry per energy-depositing step.
    hitTree = new TTree("HitData", "Individual detector energy deposition steps");

    hitTree->Branch("eventID", &hitEventID, "eventID/I");
    hitTree->Branch("particleID", &particleID, "particleID/I");
    hitTree->Branch("trackID", &trackID, "trackID/I");

    hitTree->Branch("blockID", &blockID, "blockID/I");
    hitTree->Branch("volumeID", &volumeID, "volumeID/I");
    hitTree->Branch("layerID", &layerID, "layerID/I");

    hitTree->Branch("x_mm", &hitX, "x_mm/D");
    hitTree->Branch("y_mm", &hitY, "y_mm/D");
    hitTree->Branch("z_mm", &hitZ, "z_mm/D");

    hitTree->Branch("energyDeposit_MeV", &hitEnergy, "energyDeposit_MeV/D");

    G4cout << "\nROOT output file created: muon_simulation.root" << G4endl;
    G4cout << "XML block-to-layer mapping loaded: "
           << blockLayerMap.size() << " blocks" << G4endl;
}

void RunAction::ResetEvent(G4int id)
{
    eventID = id;

    px = 0;
    py = 0;
    pz = 0;

    afterPx = 0;
    afterPy = 0;
    afterPz = 0;

    totalEdep = 0;
    numberOfHits = 0;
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

void RunAction::SetMomentumAfterSilicon(
    G4double x,
    G4double y,
    G4double z
)
{
    afterPx = x / GeV;
    afterPy = y / GeV;
    afterPz = z / GeV;
}

void RunAction::AddEnergyDeposit(G4double energy)
{
    totalEdep += energy / MeV;
}

void RunAction::AddHit(G4int)
{
    // Count every recorded hit, including repeated hits in one volume.
    ++numberOfHits;
}

G4int RunAction::GetLayerID(G4int block) const
{
    auto it = blockLayerMap.find(block);

    if (it == blockLayerMap.end())
        return -1;

    return it->second;
}

void RunAction::RecordHit(
    G4int pid,
    G4int tid,
    G4int block,
    G4int volume,
    G4int layer,
    G4double x,
    G4double y,
    G4double z,
    G4double energy
)
{
    if (!hitTree)
        return;

    hitEventID = eventID;

    particleID = pid;
    trackID = tid;

    blockID = block;
    volumeID = volume;
    layerID = layer;

    hitX = x / mm;
    hitY = y / mm;
    hitZ = z / mm;

    hitEnergy = energy / MeV;

    hitTree->Fill();

    AddEnergyDeposit(energy);
    AddHit(volume);
}

void RunAction::FillTree()
{
    if (tree)
        tree->Fill();
}

void RunAction::EndOfRunAction(const G4Run*)
{
    if (rootFile) {
        rootFile->cd();

        tree->Write();
        hitTree->Write();

        rootFile->Close();

        delete rootFile;

        rootFile = nullptr;
        tree = nullptr;
        hitTree = nullptr;

        G4cout << "\nROOT output file saved successfully." << G4endl;
    }
}
