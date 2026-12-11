#include "StopSimRunControl.hh"

#include "G4RunManager.hh"
#ifdef G4MULTITHREADED
#include "G4MTRunManager.hh"
#endif
#include "G4Threading.hh"
#include "G4SystemOfUnits.hh"
#include "G4UIcmdWithADoubleAndUnit.hh"
#include "G4UIcmdWithAnInteger.hh"
#include "G4UIcmdWithABool.hh"
#include "StopSimDiagnostics.hh"
#include "G4UIdirectory.hh"
#include "G4ios.hh"

#include <algorithm>
#include <cmath>
#include <csignal>
#include <cstdio>

namespace {
G4String Duration(double s)
{
  if (!std::isfinite(s) || s < 0) return "?";
  char buf[32];
  long t = long(s + 0.5);
  if (t >= 3600) std::snprintf(buf, sizeof buf, "%ld:%02ld:%02ld", t / 3600, (t / 60) % 60, t % 60);
  else std::snprintf(buf, sizeof buf, "%ld:%02ld", t / 60, t % 60);
  return buf;
}
// lock-free, so safe in a signal handler; read by the worker threads
std::atomic<bool> gStopRequested{false};
extern "C" void StopSimSignalHandler(int sig)
{
  gStopRequested = true;
  std::signal(sig, SIG_DFL);   // a second signal terminates
}
// warn if no reaction was seen after this many events
const long kNoReactionWarnEvents = 100000;
}

StopSimRunControl* StopSimRunControl::Instance()
{
  static StopSimRunControl instance;
  return &instance;
}

StopSimRunControl::StopSimRunControl()
{
  new StopSimRunControlMessenger(this);  // lives as long as the program
}

void StopSimRunControl::InstallSignalHandlers()
{
  std::signal(SIGINT, StopSimSignalHandler);
  std::signal(SIGTERM, StopSimSignalHandler);
}

G4RunManager* StopSimRunControl::MasterRunManager()
{
#ifdef G4MULTITHREADED
  if (G4Threading::IsMultithreadedApplication()) return G4MTRunManager::GetMasterRunManager();
#endif
  return G4RunManager::GetRunManager();
}

G4double StopSimRunControl::Elapsed() const
{
  return std::chrono::duration<double>(std::chrono::steady_clock::now() - fStart).count();
}

void StopSimRunControl::BeginRun(long eventsRequested)
{
  fRequested = eventsRequested;
  fEvents = fReactions = fRecorded = 0;
  { std::lock_guard<std::mutex> lock(fReactionMutex); fReactionEvents.clear(); fTrimmed = 0; }
  fStoppedOnTarget = fWarnedNoReactions = fStoppedByUser = false;
  fStart = fLastPrint = std::chrono::steady_clock::now();
  G4int threads = 1;
#ifdef G4MULTITHREADED
  if (G4Threading::IsMultithreadedApplication())
    threads = G4MTRunManager::GetMasterRunManager()->GetNumberOfThreads();
#endif
  G4cout << "\n[StopSim] Run started on " << threads << (threads == 1 ? " thread" : " threads")
         << ": up to " << fRequested << " beam ions";
  if (fTarget > 0) G4cout << ", stopping after " << fTarget << " recorded reactions";
  G4cout << G4endl;
}

void StopSimRunControl::ReactionHappened(long eventID)
{
  ++fReactions;
  std::lock_guard<std::mutex> lock(fReactionMutex);
  fReactionEvents.push_back(eventID);
}

void StopSimRunControl::TrimToEvent(long lastEvent, long recorded)
{
  std::lock_guard<std::mutex> lock(fReactionMutex);
  fTrimmed = std::max(0L, fEvents - (lastEvent + 1));
  fEvents = lastEvent + 1;
  fReactions = std::count_if(fReactionEvents.begin(), fReactionEvents.end(),
                             [lastEvent](long id) { return id <= lastEvent; });
  fRecorded = recorded;
}

void StopSimRunControl::ReactionRecorded()
{
  const long n = ++fRecorded;
  if (fTarget > 0 && n >= fTarget && !fStoppedOnTarget.exchange(true)) {
    // soft abort: the current event(s) are completed, then the run ends normally
    MasterRunManager()->AbortRun(true);
  }
}

void StopSimRunControl::EndEvent()
{
  const long nEvents = ++fEvents;
  if (gStopRequested && !fStoppedByUser.exchange(true)) {
    G4cout << "[StopSim] Stop requested: ending the run after " << nEvents
           << " beam ions; the output is written as usual. (Signal again to kill.)" << G4endl;
    MasterRunManager()->AbortRun(true);
  }
  if (fTarget > 0 && fReactions == 0 && nEvents >= kNoReactionWarnEvents && !fWarnedNoReactions.exchange(true)) {
    G4cout << "[StopSim] WARNING: no reaction in the first " << nEvents
           << " beam ions. Check the cross-section table (energy range), the reaction"
              " settings and the enhancement factor. The run continues up to "
           << fRequested << " beam ions." << G4endl;
  }
  if (fInterval <= 0) return;
  // never wait: if another thread is printing, it covers this interval
  std::unique_lock<std::mutex> lock(fPrintMutex, std::try_to_lock);
  if (!lock.owns_lock()) return;
  auto now = std::chrono::steady_clock::now();
  if (std::chrono::duration<double>(now - fLastPrint).count() >= fInterval) {
    fLastPrint = now;
    PrintProgress(false);
  }
}

void StopSimRunControl::PrintProgress(G4bool final)
{
  const double t = Elapsed();
  const long events = fEvents, reactions = fReactions, recorded = fRecorded;   // snapshot
  const double evRate = t > 0 ? events / t : 0;
  // remaining time: whichever limit is reached first
  double eta = evRate > 0 ? (fRequested - events) / evRate : NAN;
  if (fTarget > 0 && recorded > 0 && t > 0) eta = std::min(eta, (fTarget - recorded) / (recorded / t));

  char buf[400];
  std::snprintf(buf, sizeof buf,
                "[StopSim] %s  beam ions %ld/%ld (%.1f%%)  reactions %ld (%.3g%%)  recorded %ld",
                Duration(t).c_str(), events, fRequested,
                fRequested > 0 ? 100. * events / fRequested : 0., reactions,
                events > 0 ? 100. * reactions / events : 0., recorded);
  G4cout << buf;
  if (fTarget > 0) G4cout << "/" << fTarget;
  std::snprintf(buf, sizeof buf, "  %.0f ions/s", evRate);
  G4cout << buf;
  if (!final) G4cout << "  remaining ~" << Duration(eta);
  G4cout << G4endl;
}

void StopSimRunControl::EndRun()
{
  G4cout << "\n[StopSim] Run finished." << G4endl;
  PrintProgress(true);
  if (fStoppedByUser)
    G4cout << "[StopSim] Run stopped early on request." << G4endl;
  else if (fStoppedOnTarget)
    G4cout << "[StopSim] Stopped after reaching " << fTarget << " recorded reactions." << G4endl;
  else if (fTarget > 0)
    G4cout << "[StopSim] WARNING: only " << fRecorded << " of the requested " << fTarget
           << " reactions were recorded before the beam-ion limit (/run/beamOn " << fRequested
           << ") was reached. Raise /run/beamOn or the enhancement factor." << G4endl;
}

G4String StopSimRunControl::Summary() const
{
  char buf[400];
  const long events = fEvents, reactions = fReactions, recorded = fRecorded;   // snapshot
  std::snprintf(buf, sizeof buf,
                "\n================ StopSim: run summary ================\n"
                "  beam ions simulated   %ld (requested up to %ld)\n"
                "  reactions             %ld\n"
                "  recorded reactions    %ld%s\n"
                "  wall-clock time       %s\n"
                "======================================================\n",
                events, fRequested, reactions, recorded,
                fStoppedByUser ? "  (STOPPED EARLY BY USER)"
                : fTarget > 0 ? (fStoppedOnTarget ? "  (target reached)" : "  (TARGET NOT REACHED)") : "",
                Duration(Elapsed()).c_str());
  G4String s = buf;
  if (fTarget > 0) {
    std::snprintf(buf, sizeof buf, "  reaction target       %ld\n", fTarget);
    s.insert(s.find("  wall-clock"), buf);
  }
  return s;
}

// ---------------------------------------------------------------------------

StopSimRunControlMessenger::StopSimRunControlMessenger(StopSimRunControl* rc) : fControl(rc)
{
  fDir = new G4UIdirectory("/StopSim/run/");
  fDir->SetGuidance("Run length and progress output");

  fTargetCmd = new G4UIcmdWithAnInteger("/StopSim/run/stopAfterReactions", this);
  fTargetCmd->SetGuidance("End the run once this many reactions have been recorded.");
  fTargetCmd->SetGuidance("/run/beamOn N then only caps the number of beam ions. 0 = off.");
  fTargetCmd->SetParameterName("N", false);
  fTargetCmd->SetRange("N>=0");
  fTargetCmd->AvailableForStates(G4State_PreInit, G4State_Idle);

  fIntervalCmd = new G4UIcmdWithADoubleAndUnit("/StopSim/run/progressInterval", this);
  fIntervalCmd->SetGuidance("Print a progress line at this wall-clock interval. 0 = off.");
  fIntervalCmd->SetParameterName("T", false);
  fIntervalCmd->SetUnitCategory("Time");
  fIntervalCmd->SetDefaultUnit("s");
  fIntervalCmd->SetRange("T>=0");
  fIntervalCmd->AvailableForStates(G4State_PreInit, G4State_Idle);

  fPlotsCmd = new G4UIcmdWithABool("/StopSim/run/diagnosticsPlots", this);
  fPlotsCmd->SetGuidance("Write <output>_diagnostics.pdf with the end-of-run plots (default true).");
  fPlotsCmd->SetParameterName("on", true);
  fPlotsCmd->SetDefaultValue(true);
  fPlotsCmd->AvailableForStates(G4State_PreInit, G4State_Idle);

  fBuiltinCmd = new G4UIcmdWithABool("/StopSim/run/printBuiltinDEDX", this);
  fBuiltinCmd->SetGuidance("At the start of the run, print Geant4's built-in electronic and nuclear");
  fBuiltinCmd->SetGuidance("dE/dx (no external tables) for every ion and material of the run.");
  fBuiltinCmd->SetParameterName("on", true);
  fBuiltinCmd->SetDefaultValue(true);
  fBuiltinCmd->AvailableForStates(G4State_PreInit, G4State_Idle);
}

StopSimRunControlMessenger::~StopSimRunControlMessenger()
{
  delete fTargetCmd;
  delete fIntervalCmd;
  delete fPlotsCmd;
  delete fBuiltinCmd;
  delete fDir;
}

void StopSimRunControlMessenger::SetNewValue(G4UIcommand* cmd, G4String value)
{
  if (cmd == fTargetCmd) fControl->SetReactionTarget(fTargetCmd->GetNewIntValue(value));
  else if (cmd == fIntervalCmd) fControl->SetProgressInterval(fIntervalCmd->GetNewDoubleValue(value) / s);
  else if (cmd == fPlotsCmd) StopSimDiagnostics::Instance()->SetPlotFile(fPlotsCmd->GetNewBoolValue(value));
  else if (cmd == fBuiltinCmd) fControl->SetPrintBuiltin(fBuiltinCmd->GetNewBoolValue(value));
}
