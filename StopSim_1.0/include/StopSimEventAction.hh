// StopSimEventAction: per-event bookkeeping (progress output, reaction target).
#ifndef StopSimEventAction_h
#define StopSimEventAction_h 1

#include "G4UserEventAction.hh"
#include "StopSimRunControl.hh"

class StopSimEventAction : public G4UserEventAction
{
public:
  void EndOfEventAction(const G4Event*) override { StopSimRunControl::Instance()->EndEvent(); }
};

#endif
