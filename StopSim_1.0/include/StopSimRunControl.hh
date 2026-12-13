// StopSimRunControl: event and reaction bookkeeping for a run.
//
//  /StopSim/run/stopAfterReactions N   end the run once N reactions have been
//                                      recorded (written as traces); /run/beamOn
//                                      then only caps the number of beam ions.
//                                      0 (default) = off.
//  /StopSim/run/maxTime T              end the run once T of wall-clock time has
//                                      passed (after the events in progress);
//                                      the output is written as usual. 0
//                                      (default) = off. /run/beamOn 2147483647
//                                      (the largest) means no beam-ion cap.
//  /StopSim/run/progressInterval T     print a progress line every T seconds of
//                                      wall-clock time (default 10 s, 0 = off).
//  /StopSim/run/diagnosticsPlots B     write <output>_diagnostics.pdf at the end
//                                      of the run (default true).
//  /StopSim/run/printBuiltinDEDX B     at the start of the run, print Geant4's
//                                      built-in el. and nucl. dE/dx for every
//                                      ion x material (default false).
//
// A "reaction" is an event in which the Coulex or transfer excitation happened.
// "Recorded" means its trace was written to the output (passed all selections:
// single excitation, exit-angle cuts, ...). The stop condition counts recorded
// reactions, since those set the statistical precision.
//
// Bookkeeping draws no random numbers; it never changes a result. Stopping
// on a count or on the time (not on what the events looked like) does not
// bias the traces.
//
// Multithreading: the hooks are called by the worker threads (counters are
// atomic); BeginRun/EndRun/Summary by the master. Stopping (target reached,
// signal) aborts the run through the master run manager, so that every worker
// stops after its current event.

#ifndef StopSimRunControl_h
#define StopSimRunControl_h 1

#include "G4UImessenger.hh"
#include "globals.hh"

#include <atomic>
#include <chrono>
#include <mutex>
#include <vector>

class G4UIdirectory;
class G4UIcmdWithAnInteger;
class G4UIcmdWithADoubleAndUnit;
class G4UIcmdWithABool;

class StopSimRunControl
{
public:
  static StopSimRunControl* Instance();

  void SetReactionTarget(long n) { fTarget = n; }
  long GetReactionTarget() const { return fTarget; }
  void SetProgressInterval(G4double seconds) { fInterval = seconds; }
  void SetMaxTime(G4double seconds) { fMaxTime = seconds; }
  G4double GetMaxTime() const { return fMaxTime; }

  // hooks
  void BeginRun(long eventsRequested);
  void EndEvent();
  void ReactionHappened(long eventID);
  void ReactionRecorded();
  void EndRun();
  // reaction target reached: the output keeps only events 0..lastEvent (all of
  // them were simulated: see StopSimHisto::FinishTraces), so the counts must
  // match. Call before EndRun.
  void TrimToEvent(long lastEvent, long recorded);

  long GetEvents() const { return fEvents; }
  long GetTrimmedEvents() const { return fTrimmed; }   // events simulated after the reaction target
  long GetReactions() const { return fReactions; }
  long GetRecorded() const { return fRecorded; }
  long GetEventsRequested() const { return fRequested; }
  G4bool StoppedOnTarget() const { return fStoppedOnTarget; }
  G4bool StoppedOnTime() const { return fStoppedOnTime; }
  G4bool NoEventCap() const;   // /run/beamOn 2147483647

  // Ctrl-C / SIGINT / SIGTERM: end the run after the current event and write
  // the output as usual. A second signal terminates immediately.
  static void InstallSignalHandlers();
  G4bool StoppedByUser() const { return fStoppedByUser; }

  // the run manager that controls the run: the master's in multithreaded mode
  static class G4RunManager* MasterRunManager();

  // short text for the end-of-run report / output file
  G4String Summary() const;
  void SetPrintBuiltin(G4bool on) { fPrintBuiltin = on; }
  G4bool GetPrintBuiltin() const { return fPrintBuiltin; }

private:
  StopSimRunControl();
  void PrintProgress(G4bool final);
  G4double Elapsed() const;

  long fTarget = 0;
  G4bool fPrintBuiltin = false;
  G4double fInterval = 10.;   // s
  G4double fMaxTime = 0.;     // s, 0 = no limit
  long fRequested = 0;
  std::atomic<long> fEvents{0}, fReactions{0}, fRecorded{0};
  std::atomic<bool> fStoppedOnTarget{false}, fWarnedNoReactions{false}, fStoppedByUser{false},
                    fStoppedOnTime{false};
  std::chrono::steady_clock::time_point fStart, fLastPrint;
  std::mutex fPrintMutex;   // fLastPrint, progress line
  std::mutex fReactionMutex;
  std::vector<long> fReactionEvents;   // event ID of every reaction (for TrimToEvent)
  long fTrimmed = 0;                   // events dropped by TrimToEvent
};

class StopSimRunControlMessenger : public G4UImessenger
{
public:
  explicit StopSimRunControlMessenger(StopSimRunControl* rc);
  ~StopSimRunControlMessenger() override;
  void SetNewValue(G4UIcommand* cmd, G4String value) override;

private:
  StopSimRunControl* fControl;
  G4UIdirectory* fDir;
  G4UIcmdWithAnInteger* fTargetCmd;
  G4UIcmdWithADoubleAndUnit* fIntervalCmd;
  G4UIcmdWithADoubleAndUnit* fMaxTimeCmd;
  G4UIcmdWithABool* fPlotsCmd;
  G4UIcmdWithABool* fBuiltinCmd;
};

#endif
