// StopSimReport: records which stopping-power source is used for every ion and
// material -- an external table (/StopSim/Scale{El,Nuc}DEDX/ReadTable) or a
// Geant4 built-in model -- both as configured at the start of a run and as
// actually used, step by step, during tracking. The end-of-run report is printed
// and stored in the output file (TObjString "StopSimReport").
//
// Counting never draws random numbers, so it does not change any result.
//
// Multithreading: tables, startup text and sections are kept by the master
// thread only (calls from worker threads are ignored: every worker repeats the
// master's setup). Step counts are kept per thread, without locking, and
// summed by MergeThreads() at the end of the run.

#ifndef StopSimReport_h
#define StopSimReport_h 1

#include "globals.hh"
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <tuple>
#include <vector>

class G4Material;
class G4ParticleDefinition;

class StopSimReport
{
public:
  enum Kind { kElectronic = 0, kNuclear = 1 };

  static StopSimReport* Instance();

  // called by the stopping models when they read a table file
  void RegisterTable(Kind kind, G4int Z, G4int A, const G4String& material,
                     const G4String& file, G4double eMin, G4double eMax, std::size_t nPoints);

  // called once per tracking step by the stopping models
  // tableIndex < 0: no external table, Geant4 built-in model used
  // stepLength > 0 also accumulates the flight time (from the pre-step velocity)
  void CountStep(Kind kind, const G4ParticleDefinition* ion, const G4Material* mat,
                 G4int tableIndex, G4double kinE, G4double stepLength = 0);

  // index of the registered table for (kind, Z, A, material name), or -1
  G4int FindTable(Kind kind, G4int Z, G4int A, const G4String& material) const;

  // what will be used for these ions in these materials; also flags tables that
  // match none of them (e.g. a misspelt material name)
  G4String StartupReport(const std::vector<const G4ParticleDefinition*>& ions,
                         const std::vector<const G4Material*>& materials) const;

  // sum the step counts of all threads; call at the end of the run, before
  // EndOfRunReport (once all worker threads have finished their events)
  void MergeThreads();

  // what was actually used during the run (as of the last MergeThreads)
  G4String EndOfRunReport() const;

  // extra startup text (e.g. the models' hand-over table), printed and stored
  void AppendStartup(const G4String& s);

  // further named sections (e.g. the cross-section table); stored in name order
  void SetSection(const G4String& name, const G4String& text);

  // startup + end-of-run text, as stored in the output file
  G4String FullReport() const
  {
    G4String s = fLastStartup;
    for (const auto& kv : fSections) s += kv.second;
    return s + EndOfRunReport();
  }

  // clears the counts of all threads (call when no worker is tracking)
  void ResetCounters();
  // the step counts include this many events after the last one written (a
  // run stopped at the reaction target on several threads)
  void SetExtraEvents(long n) { fExtraEvents = n; }

private:
  StopSimReport() = default;

  struct Table {
    Kind kind; G4int Z, A; G4String material, file; G4double eMin, eMax; std::size_t nPoints;
  };
  struct Usage {
    G4int table = -1;
    long steps = 0, below = 0, above = 0;
    G4double time = 0, timeBelow = 0, timeAbove = 0;
    G4double eMin = 0, eMax = 0;
  };
  using Key = std::tuple<int, const G4ParticleDefinition*, const G4Material*>;

  static G4String KindName(Kind k) { return k == kElectronic ? "electronic" : "nuclear"; }
  G4String SourceText(Kind kind, G4int table) const;

  std::vector<Table> fTables;
  // one per thread that counted steps; owned here so that they outlive the
  // worker threads and can be merged by the master
  struct ThreadCounts {
    std::map<Key, Usage> usage;
    Key lastKey{};
    Usage* lastUsage = nullptr;
  };
  ThreadCounts& Local();
  std::mutex fThreadsMutex;
  std::vector<std::unique_ptr<ThreadCounts>> fThreads;
  std::map<Key, Usage> fUsage;   // merged
  long fExtraEvents = 0;
  mutable G4String fLastStartup;
  std::map<std::string, G4String> fSections;
};

#endif
