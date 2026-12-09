#include "EventAction.hh"
#include "RunAction.hh"

#include "G4Event.hh"
#include "G4PrimaryVertex.hh"
#include "G4PrimaryParticle.hh"

EventAction::EventAction(RunAction* action)
    : runAction(action)
{
}

void EventAction::BeginOfEventAction(const G4Event* event)
{
    runAction->ResetEvent(event->GetEventID());
}

void EventAction::EndOfEventAction(const G4Event* event)
{
    auto vertex = event->GetPrimaryVertex();

    if (vertex) {
        auto particle = vertex->GetPrimary();

        if (particle) {
            auto momentum = particle->GetMomentum();

            runAction->SetPrimaryMomentum(
                momentum.x(),
                momentum.y(),
                momentum.z()
            );
        }
    }

    runAction->FillTree();
}
