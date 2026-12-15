#include "TFile.h"
#include "TTree.h"
#include "TCanvas.h"
#include "TH1D.h"
#include "TH2D.h"
#include "TStyle.h"
#include "TMath.h"

void plot_root()
{
    TFile *file = TFile::Open("muon_simulation.root", "READ");

    if (!file || file->IsZombie()) {
        cout << "ERROR: Cannot open ROOT file!" << endl;
        return;
    }

    TTree *tree = (TTree*)file->Get("MuonData");

    if (!tree) {
        cout << "ERROR: MuonData tree not found!" << endl;
        return;
    }

    gStyle->SetOptStat(1111);

    system("mkdir -p plots");

    cout << "Total events: " << tree->GetEntries() << endl;

    // 1. Energy deposition distribution
    TCanvas *c1 = new TCanvas("c1", "Energy Deposition", 900, 600);

    tree->Draw(
        "totalEdep_MeV>>h1(100,0,10)",
        "",
        "hist"
    );

    TH1D *h1 = (TH1D*)gDirectory->Get("h1");
    h1->SetTitle("Energy Deposition Distribution;Energy (MeV);Events");
    c1->SaveAs("plots/energy_deposition.png");

    // 2. Number of detector hits
    TCanvas *c2 = new TCanvas("c2", "Detector Hits", 900, 600);

    tree->Draw(
        "numberOfHits>>h2(50,0,50)",
        "",
        "hist"
    );

    TH1D *h2 = (TH1D*)gDirectory->Get("h2");
    h2->SetTitle("Detector Hits per Event;Unique Detector Volumes Hit;Events");
    c2->SaveAs("plots/detector_hits.png");

    // 3. Momentum magnitude distribution
    TCanvas *c3 = new TCanvas("c3", "Muon Momentum", 900, 600);

    tree->Draw(
        "sqrt(px_GeV*px_GeV+py_GeV*py_GeV+pz_GeV*pz_GeV)>>h3(100,0,5)",
        "",
        "hist"
    );

    TH1D *h3 = (TH1D*)gDirectory->Get("h3");
    h3->SetTitle("Muon Momentum Distribution;Momentum (GeV/c);Events");
    c3->SaveAs("plots/momentum_distribution.png");

    // 4. Energy deposition vs Event ID
    TCanvas *c4 = new TCanvas("c4", "Energy vs Event", 900, 600);

    tree->Draw(
        "totalEdep_MeV:eventID",
        "",
        "COLZ"
    );

    TH2D *h4 = (TH2D*)gPad->GetPrimitive("htemp");

    if (h4)
        h4->SetTitle("Energy Deposition vs Event ID;Event ID;Energy (MeV)");

    c4->SaveAs("plots/energy_vs_event.png");

    cout << "\nAll plots generated successfully!" << endl;

    file->Close();
}
