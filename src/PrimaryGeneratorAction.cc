#include "PrimaryGeneratorAction.hh"

#include "G4ParticleGun.hh"
#include "G4ParticleTable.hh"
#include "G4Event.hh"
#include "G4SystemOfUnits.hh"
#include "G4ThreeVector.hh"
#include "Randomize.hh"

#include <cmath>

PrimaryGeneratorAction::PrimaryGeneratorAction()
{
    particleGun = new G4ParticleGun(1);

    auto particle =
        G4ParticleTable::GetParticleTable()->FindParticle("mu+");

    particleGun->SetParticleDefinition(particle);

    particleGun->SetParticlePosition(G4ThreeVector(0, 0, 0));
}

PrimaryGeneratorAction::~PrimaryGeneratorAction()
{
    delete particleGun;
}

void PrimaryGeneratorAction::GeneratePrimaries(G4Event* event)
{
    // Random momentum between 1 and 2 GeV/c
    G4double momentum = (1.0 + G4UniformRand()) * GeV;

    // Random isotropic direction
    G4double cosTheta = 2.0 * G4UniformRand() - 1.0;
    G4double phi = CLHEP::twopi * G4UniformRand();
    G4double sinTheta = std::sqrt(1.0 - cosTheta * cosTheta);

    G4ThreeVector direction(
        sinTheta * std::cos(phi),
        sinTheta * std::sin(phi),
        cosTheta
    );

    particleGun->SetParticleMomentum(momentum);
    particleGun->SetParticleMomentumDirection(direction);

    particleGun->GeneratePrimaryVertex(event);
}
