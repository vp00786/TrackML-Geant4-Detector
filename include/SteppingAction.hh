#ifndef STEPPING_ACTION_HH
#define STEPPING_ACTION_HH

#include "G4UserSteppingAction.hh"

class RunAction;
class G4Step;

class SteppingAction : public G4UserSteppingAction
{
public:
    explicit SteppingAction(RunAction* runAction);

    void UserSteppingAction(const G4Step* step) override;

private:
    RunAction* runAction;
};

#endif
