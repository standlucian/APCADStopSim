// StopSimTraceRecorder: records the trace of the tracked ion (beam-like or
// target-like) during one event, applies the selections (excitation, exit
// angles, kill in layer 2/3, ...) and hands a finished trace to StopSimHisto.
//
// One per thread, owned by that thread's stepping action; the settings are
// read from StopSimHisto (constant during a run).

#ifndef StopSimTraceRecorder_h
#define StopSimTraceRecorder_h 1

#include "globals.hh"
#include "G4Step.hh"
#include "StopSimHisto.hh"

#include <vector>

class StopSimSteppingAction;

struct interactionPoint{
    G4float t;
    G4float vel[3];
    G4float beta;
    G4int layer;
};

class StopSimTraceRecorder
{
public:
  explicit StopSimTraceRecorder(StopSimSteppingAction* stepper);

  void NewBeamLike(const G4Step* fStep);
  void NewBeamLikeFromTransfer(const G4Step* fStep);
  void NewTargetLike(const G4Step* fStep);

  void BeamLikeInteraction(const G4Step* fStep);
  void TargetLikeInteraction(const G4Step* fStep);

  G4bool WasExcitedByCoulex() const {return ExcitedByCoulex;};
  G4bool WasExcitedByTransfer() const {return ExcitedByTransfer;};

private:
  void ExcitationReaction(const G4Step* fStep, G4bool coulex, G4bool transfer, G4int layer);
  void BeamLikeDone(const G4Step* fStep);
  void TargetLikeDone(const G4Step* fStep);
  void OmitTrack(const G4Step* fStep);
  void WriteTrack();
  void InterpolateTrack();
  G4int GetLayer(const G4Step* fStep);
  G4int GetPreviousLayer(const G4Step* fStep);

  StopSimSteppingAction* stepper;
  StopSimHisto* histo;
  const StopSimHisto::Settings& S;

  StopSimTrace fTrace;   // being recorded

  G4int ExcitationLayer = 0;
  G4bool WriteThisTrack = false;
  G4bool BeamLikeWasInTarget = false, TrackOmitted = false;
  G4bool ExcitedByCoulex = false, ExcitedByTransfer = false;
  std::vector<interactionPoint> IPlist;
  interactionPoint aPoint{};
};

#endif
