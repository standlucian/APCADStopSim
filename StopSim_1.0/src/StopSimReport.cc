#include "StopSimReport.hh"

#include "G4Material.hh"
#include "G4ParticleDefinition.hh"
#include "G4SystemOfUnits.hh"
#include "G4PhysicalConstants.hh"
#include "G4Threading.hh"

#include <cmath>

#include <algorithm>
#include <cstdio>
#include <set>
#include <sstream>

namespace {
G4String Fmt(const char* f, double a, double b = 0)
{
  char buf[64];
  std::snprintf(buf, sizeof buf, f, a, b);
  return buf;
}
G4String Basename(const G4String& p)
{
  std::size_t i = p.find_last_of('/');
  return i == std::string::npos ? p : G4String(p.substr(i + 1));
}
G4int IonZ(const G4ParticleDefinition* p) { return G4int(p->GetPDGCharge() / eplus + 0.5); }
}

StopSimReport* StopSimReport::Instance()
{
  static StopSimReport instance;
  return &instance;
}

void StopSimReport::RegisterTable(Kind kind, G4int Z, G4int A, const G4String& material,
                                  const G4String& file, G4double eMin, G4double eMax,
                                  std::size_t nPoints)
{
  if (!G4Threading::IsMasterThread()) return;   // workers read the same files again
  fTables.push_back({kind, Z, A, material, file, eMin, eMax, nPoints});
}

G4int StopSimReport::FindTable(Kind kind, G4int Z, G4int A, const G4String& material) const
{
  // the models use the first matching table, so do the same
  for (std::size_t i = 0; i < fTables.size(); i++) {
    const Table& t = fTables[i];
    if (t.kind == kind && t.Z == Z && t.A == A && t.material == material) return G4int(i);
  }
  return -1;
}

void StopSimReport::AppendStartup(const G4String& s)
{
  if (G4Threading::IsMasterThread()) fLastStartup += s;
}

void StopSimReport::SetSection(const G4String& name, const G4String& text)
{
  if (G4Threading::IsMasterThread()) fSections[name] = text;
}

StopSimReport::ThreadCounts& StopSimReport::Local()
{
  static G4ThreadLocal ThreadCounts* local = nullptr;
  if (!local) {
    std::lock_guard<std::mutex> lock(fThreadsMutex);
    fThreads.emplace_back(new ThreadCounts);
    local = fThreads.back().get();
  }
  return *local;
}

void StopSimReport::ResetCounters()
{
  std::lock_guard<std::mutex> lock(fThreadsMutex);
  for (auto& t : fThreads) { t->usage.clear(); t->lastKey = Key(); t->lastUsage = nullptr; }
  fUsage.clear();
  fExtraEvents = 0;
}

void StopSimReport::MergeThreads()
{
  std::lock_guard<std::mutex> lock(fThreadsMutex);
  fUsage.clear();
  for (const auto& t : fThreads) {
    for (const auto& kv : t->usage) {
      auto ins = fUsage.emplace(kv.first, kv.second);
      if (ins.second) continue;
      Usage& a = ins.first->second;
      const Usage& b = kv.second;
      a.steps += b.steps; a.below += b.below; a.above += b.above;
      a.time += b.time; a.timeBelow += b.timeBelow; a.timeAbove += b.timeAbove;
      a.eMin = std::min(a.eMin, b.eMin);
      a.eMax = std::max(a.eMax, b.eMax);
    }
  }
}

void StopSimReport::CountStep(Kind kind, const G4ParticleDefinition* ion, const G4Material* mat,
                              G4int tableIndex, G4double kinE, G4double stepLength)
{
  ThreadCounts& tc = Local();
  Key key{int(kind), ion, mat};
  Usage* u = tc.lastUsage;
  if (!u || key != tc.lastKey) {
    auto it = tc.usage.find(key);
    if (it == tc.usage.end()) {
      it = tc.usage.emplace(key, Usage()).first;
      it->second.eMin = it->second.eMax = kinE;
      // tableIndex is the model's own index; map it to ours by (Z, A, material)
      it->second.table = tableIndex < 0 ? -1
                         : FindTable(kind, IonZ(ion), ion->GetBaryonNumber(), mat->GetName());
    }
    u = &it->second;
    tc.lastKey = key;
    tc.lastUsage = u;
  }
  u->steps++;
  u->eMin = std::min(u->eMin, kinE);
  u->eMax = std::max(u->eMax, kinE);
  G4double dt = 0;
  if (stepLength > 0) {
    const G4double m = ion->GetPDGMass();
    const G4double beta = std::sqrt(kinE * (kinE + 2 * m)) / (kinE + m);
    if (beta > 0) dt = stepLength / (beta * c_light);
    u->time += dt;
  }
  if (u->table >= 0) {
    if (kinE < fTables[u->table].eMin) { u->below++; u->timeBelow += dt; }
    else if (kinE > fTables[u->table].eMax) { u->above++; u->timeAbove += dt; }
  }
}

G4String StopSimReport::SourceText(Kind kind, G4int table) const
{
  if (table >= 0) return "table " + Basename(fTables[table].file);
  return kind == kElectronic ? "Geant4 built-in (G4IonParametrisedLossModel)"
                             : "Geant4 built-in (ICRU49)";
}

G4String StopSimReport::StartupReport(const std::vector<const G4ParticleDefinition*>& ions,
                                      const std::vector<const G4Material*>& materials) const
{
  std::ostringstream os;
  os << "\n================ StopSim: stopping-power sources for this run ================\n";
  if (fTables.empty()) os << "No external dE/dx tables loaded.\n";
  for (std::size_t i = 0; i < fTables.size(); i++) {
    const Table& t = fTables[i];
    os << "  loaded " << (t.kind == kElectronic ? "el. " : "nuc.") << " table: Z=" << t.Z
       << " A=" << t.A << " in '" << t.material << "', " << t.nPoints << " points, "
       << Fmt("%g - %g MeV", t.eMin / MeV, t.eMax / MeV) << "  (" << t.file << ")\n";
  }
  os << "\n  ion           material        electronic stopping                            nuclear stopping\n";
  std::set<int> used;
  std::set<const G4ParticleDefinition*> seenIon;
  for (const auto* ion : ions) {
    if (!ion || !seenIon.insert(ion).second) continue;
    std::set<const G4Material*> seenMat;
    for (const auto* m : materials) {
      if (!m || !seenMat.insert(m).second) continue;
      G4int e = FindTable(kElectronic, IonZ(ion), ion->GetBaryonNumber(), m->GetName());
      G4int n = FindTable(kNuclear, IonZ(ion), ion->GetBaryonNumber(), m->GetName());
      if (e >= 0) used.insert(e);
      if (n >= 0) used.insert(n);
      char line[512];
      std::snprintf(line, sizeof line, "  %-13s %-15s %-46s %s\n", ion->GetParticleName().c_str(),
                    m->GetName().c_str(), SourceText(kElectronic, e).c_str(),
                    SourceText(kNuclear, n).c_str());
      os << line;
    }
  }
  os << "\n  Below a table's lowest energy Geant4's built-in stopping is used (ions are\n"
        "  tracked down to ~1 keV); above its highest energy the last value is held.\n";
  for (std::size_t i = 0; i < fTables.size(); i++) {
    if (used.count(G4int(i))) continue;
    const Table& t = fTables[i];
    os << "  WARNING: " << KindName(t.kind) << " table for Z=" << t.Z << " A=" << t.A << " in '"
       << t.material << "' matches none of the ions/materials above (check the material name"
       << " and Z, A in " << Basename(t.file) << ")\n";
  }
  fLastStartup = os.str();
  return fLastStartup;
}

G4String StopSimReport::EndOfRunReport() const
{
  std::ostringstream os;
  os << "\n================ StopSim: stopping-power sources used during tracking ================\n";
  if (fUsage.empty()) {
    os << "  (no ion steps recorded)\n";
  } else {
    os << "  ion           material        kind        steps     energy seen [MeV]    "
          "source (table range)  |  below table: Geant4 built-in used; above: last value\n";
    std::vector<std::pair<std::string, const Usage*>> rows;
    for (const auto& kv : fUsage) {
      const auto* ion = std::get<1>(kv.first);
      const auto* mat = std::get<2>(kv.first);
      char head[160];
      std::snprintf(head, sizeof head, "  %-13s %-15s %-11s", ion->GetParticleName().c_str(),
                    mat->GetName().c_str(), KindName(Kind(std::get<0>(kv.first))).c_str());
      rows.emplace_back(head, &kv.second);
    }
    std::sort(rows.begin(), rows.end(),
              [](const auto& a, const auto& b) { return a.first < b.first; });
    std::vector<G4String> warnings;
    std::set<std::string> builtinNoted;
    for (const auto& r : rows) {
      const Usage& u = *r.second;
      const Kind kind = (r.first.find("electronic") != std::string::npos) ? kElectronic : kNuclear;
      std::string who = r.first.substr(2, 30);   // "ion  material"
      who.erase(who.find_last_not_of(' ') + 1);
      os << r.first << Fmt(" %-9.0f", double(u.steps))
         << Fmt(" %8.4g - %-8.4g ", u.eMin / MeV, u.eMax / MeV) << "  " << SourceText(kind, u.table);
      if (u.table >= 0) {
        const Table& t = fTables[u.table];
        os << Fmt(" (%g - %g MeV)", t.eMin / MeV, t.eMax / MeV);
        const double fs = double(u.below + u.above) / double(u.steps);
        if (u.below || u.above) {
          os << Fmt("  |  below %.1f%%", 100. * u.below / u.steps)
             << Fmt(", above %.1f%% of steps", 100. * u.above / u.steps);
          if (u.time > 0)
            os << Fmt("; below %.2f%%, above %.2f%% of time", 100 * u.timeBelow / u.time,
                      100 * u.timeAbove / u.time);
        }
        if (fs > 0.01) {
          G4String w = who + " " + KindName(kind) + ": " + Fmt("%.1f%% of steps", 100 * fs);
          if (u.time > 0)
            w += Fmt(" (%.2f%% of flight time)", 100 * (u.timeBelow + u.timeAbove) / u.time);
          w += " outside the table range";
          if (u.below) w += Fmt(" (below: Geant4 built-in used, down to %.3g keV)", u.eMin / keV);
          warnings.push_back(w);
        }
      } else if (builtinNoted.insert(who).second) {
        warnings.push_back(who + ": no external table, Geant4 built-in models used");
      }
      os << "\n";
    }
    if (fExtraEvents > 0)
      warnings.push_back("the step counts include " + std::to_string(fExtraEvents) +
                         " beam ions simulated by other threads after the reaction target was reached"
                         " (not written to the output)");
    if (!warnings.empty()) {
      os << "\n  Notes:\n";
      for (const auto& w : warnings) os << "   - " << w << "\n";
    }
  }
  os << "======================================================================================\n";
  return os.str();
}
