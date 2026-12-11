#include "StopSimDiagnostics.hh"

#include "G4Event.hh"
#include "G4EventManager.hh"

#include "TCanvas.h"
#include "TDirectory.h"
#include "TFile.h"
#include "TH1D.h"
#include "TLegend.h"
#include "TLine.h"
#include "TMath.h"
#include "TROOT.h"
#include "TStyle.h"

#include "G4Threading.hh"

#include <algorithm>
#include <cstdarg>
#include <cmath>
#include <cstdio>
#include <sstream>

namespace {
// last transfer reaction sampled by this thread: belongs to the trace this
// thread finishes next
G4ThreadLocal G4double gLastE = 0., gLastTheta = 0.;
}

StopSimDiagnostics* StopSimDiagnostics::Instance()
{
  static StopSimDiagnostics instance;
  return &instance;
}

void StopSimDiagnostics::BeginRun(G4double timeStep_ps, const G4String& tracedIon, G4bool tracedIsBeamLike,
                                  const std::vector<Layer>& layers)
{
  fTimeStep = timeStep_ps;
  fIon = tracedIon;
  fBeamLike = tracedIsBeamLike;
  fLayers = layers;
  fSamples.clear(); fReacE.clear(); fReacTheta.clear();
  fTraces.clear(); fTraceE.clear(); fTraceTheta.clear();
  std::fill(fExpected.begin(), fExpected.end(), 0.);
  std::fill(fObserved.begin(), fObserved.end(), 0);
}

void StopSimDiagnostics::SetTransferTable(const std::vector<G4double>& energies_MeV,
                                          const std::vector<G4double>& angles_deg, G4int aboveMax,
                                          G4bool angleIsRecoil)
{
  if (!G4Threading::IsMasterThread()) return;   // every worker reads the same table
  fAngleRecoil = angleIsRecoil;
  fTableE = energies_MeV;
  fTableAng = angles_deg;
  fAboveMax = (!fTableAng.empty() && fTableAng.back() < 180.) ? aboveMax : -1;
  const size_t n = fTableAng.size() + (fAboveMax == 1 ? 1 : 0);
  fExpected.assign(n, 0.);
  fObserved.assign(n, 0);
}

// The sampler (G4TransferReaction::PostStepDoIt) draws theta uniformly and
// accepts it with the table value of the first grid angle >= theta, i.e.
// grid angle j covers (angle[j-1], angle[j]] (angle[-1] = 0). With "last value"
// the last angle also covers (angle[last], 180].
G4int StopSimDiagnostics::AngleInterval(G4double theta) const
{
  const G4int n = G4int(fTableAng.size());
  for (G4int j = 0; j < n; j++)
    if (theta <= fTableAng[j]) return j;
  return fAboveMax == 1 ? n : n - 1;
}

void StopSimDiagnostics::TransferSampled(G4double beamE_MeV, G4double thetaCM_deg, const std::vector<G4double>& xsec)
{
  gLastE = beamE_MeV;
  gLastTheta = thetaCM_deg;
  const G4Event* ev = G4EventManager::GetEventManager()->GetConstCurrentEvent();
  Sample smp{ev ? long(ev->GetEventID()) : 0L, beamE_MeV, thetaCM_deg, {}};
  if (!fTableAng.empty() && xsec.size() == fTableAng.size()) {
    // probability of each interval for this reaction
    const size_t n = fTableAng.size();
    std::vector<G4double> w(fExpected.size(), 0.);
    G4double sum = 0., lo = 0.;
    for (size_t j = 0; j < n; j++) {
      w[j] = xsec[j] * std::max(0., fTableAng[j] - lo);
      lo = fTableAng[j];
      sum += w[j];
    }
    if (fAboveMax == 1) { w[n] = xsec[n - 1] * (180. - fTableAng[n - 1]); sum += w[n]; }
    if (sum > 0.) {
      for (G4double& x : w) x /= sum;
      smp.p = std::move(w);
    }
  }
  std::lock_guard<std::mutex> lock(fMutex);
  fSamples.push_back(std::move(smp));
}

void StopSimDiagnostics::FinishRun(long nEvents)
{
  // event order (stable: reactions of one event keep their order), then the
  // same sums whatever the number of threads
  std::stable_sort(fSamples.begin(), fSamples.end(),
                   [](const Sample& a, const Sample& b) { return a.event < b.event; });
  fReacE.clear(); fReacTheta.clear();
  std::fill(fExpected.begin(), fExpected.end(), 0.);
  std::fill(fObserved.begin(), fObserved.end(), 0);
  for (const Sample& smp : fSamples) {
    if (smp.event >= nEvents) break;
    fReacE.push_back(smp.E);
    fReacTheta.push_back(smp.theta);
    if (smp.p.size() != fExpected.size()) continue;
    for (size_t j = 0; j < smp.p.size(); j++) fExpected[j] += smp.p[j];
    fObserved[AngleInterval(smp.theta)]++;
  }
}

void StopSimDiagnostics::LastReaction(G4double& beamE_MeV, G4double& thetaCM_deg)
{
  beamE_MeV = gLastE;
  thetaCM_deg = gLastTheta;
}

void StopSimDiagnostics::TraceWritten(const Trace& t)
{
  std::lock_guard<std::mutex> lock(fMutex);
  fTraces.push_back(t);
  if (t.transfer) { fTraceE.push_back(t.reacE_MeV); fTraceTheta.push_back(t.reacTheta_deg); }
}

void StopSimDiagnostics::AngleChi2(G4double& chi2, G4int& ndf) const
{
  chi2 = 0.; ndf = -1;
  for (size_t j = 0; j < fExpected.size(); j++) {
    if (fExpected[j] <= 0.) continue;
    chi2 += std::pow(fObserved[j] - fExpected[j], 2) / fExpected[j];
    ndf++;
  }
}

namespace {
struct Stat {
  double n = 0, s = 0, s2 = 0, lo = 1e300, hi = -1e300;
  void add(double x) { n++; s += x; s2 += x * x; lo = std::min(lo, x); hi = std::max(hi, x); }
  double mean() const { return n ? s / n : 0; }
  double rms() const { return n ? std::sqrt(std::max(0., s2 / n - mean() * mean())) : 0; }
  double err() const { return n > 1 ? rms() / std::sqrt(n) : 0; }
};
G4String Fmt(const char* f, ...) __attribute__((format(printf, 1, 2)));
G4String Fmt(const char* f, ...)
{
  char buf[512];
  va_list ap; va_start(ap, f); std::vsnprintf(buf, sizeof buf, f, ap); va_end(ap);
  return buf;
}
G4String LayerName(const std::vector<StopSimDiagnostics::Layer>& L, int i)
{
  if (i == 0) return "outside the target";
  if (i < 1 || i > int(L.size())) return Fmt("layer %d", i);
  return Fmt("layer %d %-10s %8.3f um", i, L[i - 1].material.c_str(), L[i - 1].thickness_um);
}
}  // namespace

G4String StopSimDiagnostics::Summary() const
{
  std::ostringstream os;
  os << "\n================ StopSim: end-of-run summary ================\n";
  os << Fmt("  traced ion             %s (%s), time step %g ps\n", fIon.c_str(),
            fBeamLike ? "beam-like" : "target-like", fTimeStep);
  std::vector<G4String> warn;

  const size_t N = fTraces.size();
  os << Fmt("  traces written         %zu\n", N);
  if (N == 0) {
    os << "  no traces written: nothing to summarise.\n";
  } else {
    Stat all, stopped, escaped, beta0, ang0, vz;
    long nTrunc = 0;
    const int nL = int(fLayers.size());
    std::vector<long> endLayer(nL + 2, 0), reacLayer(nL + 2, 0);
    long nReac = 0;
    for (const Trace& t : fTraces) {
      const double T = t.nPoints * fTimeStep;
      all.add(T);
      if (t.stopped) stopped.add(T);
      if (t.escaped) escaped.add(T);
      if (t.nPoints >= kMaxTracePoints) nTrunc++;
      beta0.add(t.beta0);
      ang0.add(t.angle0_deg);
      vz.add(t.vertexZ_um);
      endLayer[std::min(std::max(t.endLayer, 0), nL + 1)]++;
      if (t.reactionLayer >= 0) { reacLayer[std::min(t.reactionLayer, nL + 1)]++; nReac++; }
    }
    os << Fmt("  mean stopping time     %.4f +- %.4f ps   (mean trace length, rms %.3f ps)\n",
              all.mean(), all.err(), all.rms());
    auto meanOf = [](const Stat& st) { return st.n ? Fmt("mean %.4f ps", st.mean()) : G4String("-"); };
    os << Fmt("    stopped in target    %8.0f (%6.2f%%)   %s\n", stopped.n, 100. * stopped.n / N, meanOf(stopped).c_str());
    os << Fmt("    left the target      %8.0f (%6.2f%%)   %s%s\n", escaped.n, 100. * escaped.n / N,
              meanOf(escaped).c_str(), escaped.n ? " (trace ends at the exit)" : "");
    os << "  where the traces end\n";
    for (int i = 1; i <= nL + 1; i++) {
      const int k = (i == nL + 1) ? 0 : i;  // layers first, outside last
      if (k == 0 && endLayer[0] == 0) continue;
      os << Fmt("    %-36s %8ld (%6.2f%%)\n", LayerName(fLayers, k).c_str(), endLayer[k], 100. * endLayer[k] / N);
    }
    if (nReac) {
      os << "  where the reactions happened\n";
      for (int i = 1; i <= nL; i++)
        os << Fmt("    %-36s %8ld (%6.2f%%)\n", LayerName(fLayers, i).c_str(), reacLayer[i], 100. * reacLayer[i] / nReac);
    }
    os << Fmt("  vertex depth z         mean %.3f um, rms %.3f um, range %.3f to %.3f um (target centre = 0)\n",
              vz.mean(), vz.rms(), vz.lo, vz.hi);
    os << Fmt("  initial velocity beta  mean %.5f, range %.5f - %.5f\n", beta0.mean(), beta0.lo, beta0.hi);
    os << Fmt("  initial angle to beam  mean %.2f deg, rms %.2f deg\n", ang0.mean(), ang0.rms());

    if (nTrunc)
      warn.push_back(Fmt("%ld traces hit the %d-point limit and were cut: increase the time step "
                         "(/StopSim/histo/setTimeRes).", nTrunc, kMaxTracePoints));
    if (escaped.n > 0.05 * N)
      warn.push_back(Fmt("%.1f%% of the traced ions leave the target. Their traces end at the exit, "
                         "so they shorten the mean trace length.", 100. * escaped.n / N));
  }

  // transfer reactions: energies and angles
  if (!fReacE.empty()) {
    Stat e, th, eT, thT;
    for (size_t i = 0; i < fReacE.size(); i++) { e.add(fReacE[i]); th.add(fReacTheta[i]); }
    for (size_t i = 0; i < fTraceE.size(); i++) { eT.add(fTraceE[i]); thT.add(fTraceTheta[i]); }
    os << Fmt("  transfer reactions     (theta_cm = %s CM angle, as in the table)\n", fAngleRecoil ? "recoil" : "ejectile");
    os << Fmt("    all sampled          %8zu   beam E %.3f - %.3f MeV (mean %.3f), theta_cm mean %.1f deg\n",
              fReacE.size(), e.lo, e.hi, e.mean(), th.mean());
    if (eT.n)
      os << Fmt("    behind the traces    %8.0f   beam E %.3f - %.3f MeV (mean %.3f), theta_cm mean %.1f deg\n",
                eT.n, eT.lo, eT.hi, eT.mean(), thT.mean());
    if (!fTableE.empty())
      os << Fmt("    table                beam E %.3f - %.3f MeV (%zu energies), angles %.1f - %.1f deg%s\n",
                fTableE.front(), fTableE.back(), fTableE.size(), fTableAng.front(), fTableAng.back(),
                fAboveMax == 0 ? ", 0 above" : fAboveMax == 1 ? ", last value above" : "");
    G4double chi2; G4int ndf;
    AngleChi2(chi2, ndf);
    if (ndf > 0) {
      const double p = TMath::Prob(chi2, ndf);
      os << Fmt("    sampled theta_cm vs table: chi2/ndf = %.1f/%d (p = %.3g)\n", chi2, ndf, p);
      if (p < 1e-3)
        warn.push_back("the sampled CM angles do not follow the cross-section table (p < 0.001). "
                       "This is a bug in the angle sampling: please report it.");
    }
    os << "    note: each table value is used as the probability of its angle bin (no sin(theta)\n"
          "          weighting); a dsigma/dOmega table must be multiplied by sin(theta) first.\n";
  }

  for (const G4String& w : warn) os << "  WARNING: " << w << "\n";
  os << "=============================================================\n";
  return os.str();
}

namespace {
TH1D* Hist(const char* name, const char* title, int n, double lo, double hi)
{
  if (!(hi > lo)) { lo -= 0.5; hi = lo + 1.; }
  auto h = new TH1D(name, title, n, lo, hi);
  return h;
}
double Pad(double lo, double hi) { return 0.05 * std::max(hi - lo, 1e-9); }
}  // namespace

void StopSimDiagnostics::Write(TFile* file, const G4String& rootFileName) const
{
  TDirectory* const keep = gDirectory;
  TDirectory* dir = file->mkdir("Diagnostics", "end-of-run diagnostics (see StopSimReport)");
  dir->cd();
  std::vector<TH1D*> h;

  // traces
  const int nL = int(fLayers.size());
  double tMax = 0, bLo = 1e300, bHi = 0, zLo = 1e300, zHi = -1e300, aHi = 0;
  for (const Trace& t : fTraces) {
    tMax = std::max(tMax, t.nPoints * fTimeStep);
    bLo = std::min(bLo, t.beta0); bHi = std::max(bHi, t.beta0);
    zLo = std::min(zLo, t.vertexZ_um); zHi = std::max(zHi, t.vertexZ_um);
    aHi = std::max(aHi, t.angle0_deg);
  }
  aHi = std::min(180., std::ceil(aHi * 1.1 + 0.5));
  TH1D* hT = Hist("StopTime", "Trace length (stopping time);t [ps];traces", 200, 0, tMax * 1.02 + fTimeStep);
  TH1D* hTs = Hist("StopTime_stopped", "Trace length, ions stopped in the target;t [ps];traces", 200, 0, tMax * 1.02 + fTimeStep);
  TH1D* hTe = Hist("StopTime_escaped", "Trace length, ions leaving the target;t [ps];traces", 200, 0, tMax * 1.02 + fTimeStep);
  TH1D* hEnd = Hist("EndLayer", "Layer where the trace ends;;traces", nL + 1, -0.5, nL + 0.5);
  TH1D* hReac = Hist("ReactionLayer", "Layer of the reaction;;traces", nL + 1, -0.5, nL + 0.5);
  for (int i = 0; i <= nL; i++) {
    const G4String lab = i == 0 ? G4String("outside") : Fmt("%d %s", i, fLayers[i - 1].material.c_str());
    hEnd->GetXaxis()->SetBinLabel(i + 1, lab.c_str());
    hReac->GetXaxis()->SetBinLabel(i + 1, lab.c_str());
  }
  TH1D* hZ = Hist("VertexZ", "Reaction depth (target centre = 0);z [um];traces", 200, zLo - Pad(zLo, zHi), zHi + Pad(zLo, zHi));
  TH1D* hB = Hist("InitialBeta", "Initial velocity of the traced ion;#beta;traces", 200, bLo - Pad(bLo, bHi), bHi + Pad(bLo, bHi));
  TH1D* hA = Hist("InitialAngle", "Initial angle to the beam axis;#theta_{lab} [deg];traces", 180, 0, aHi);
  for (const Trace& t : fTraces) {
    const double T = t.nPoints * fTimeStep;
    hT->Fill(T);
    if (t.stopped) hTs->Fill(T);
    if (t.escaped) hTe->Fill(T);
    hEnd->Fill(std::min(std::max(t.endLayer, 0), nL));
    if (t.reactionLayer >= 0) hReac->Fill(std::min(t.reactionLayer, nL));
    hZ->Fill(t.vertexZ_um);
    hB->Fill(t.beta0);
    hA->Fill(t.angle0_deg);
  }
  h.insert(h.end(), {hT, hTs, hTe, hEnd, hReac, hZ, hB, hA});

  // transfer
  TH1D *hTh = nullptr, *hThExp = nullptr, *hE = nullptr, *hEt = nullptr;
  if (!fReacE.empty()) {
    double eLo = *std::min_element(fReacE.begin(), fReacE.end());
    double eHi = *std::max_element(fReacE.begin(), fReacE.end());
    if (!fTableE.empty()) { eLo = std::min(eLo, fTableE.front()); eHi = std::max(eHi, fTableE.back()); }
    hE = Hist("BeamE_atReaction", "Beam energy at the reaction (all sampled);E [MeV];reactions", 200, eLo - Pad(eLo, eHi), eHi + Pad(eLo, eHi));
    hEt = Hist("BeamE_atReaction_traced", "Beam energy at the reaction (written traces);E [MeV];reactions", 200, eLo - Pad(eLo, eHi), eHi + Pad(eLo, eHi));
    hTh = Hist("ThetaCM", fAngleRecoil ? "Sampled CM angle (recoil, table convention);#theta_{cm} [deg];reactions / deg" : "Sampled CM angle (ejectile);#theta_{cm} [deg];reactions / deg", 180, 0, 180);
    hThExp = Hist("ThetaCM_expected", "CM angle expected from the table;#theta_{cm} [deg];reactions / deg", 180, 0, 180);
    for (size_t i = 0; i < fReacE.size(); i++) { hE->Fill(fReacE[i]); hTh->Fill(fReacTheta[i]); }
    for (size_t i = 0; i < fTraceE.size(); i++) hEt->Fill(fTraceE[i]);
    // spread each interval's expected count evenly over the degrees it covers
    double lo = 0.;
    for (size_t j = 0; j < fExpected.size(); j++) {
      const double hi = j < fTableAng.size() ? fTableAng[j] : 180.;
      if (hi > lo && fExpected[j] > 0)
        for (int b = 1; b <= 180; b++) {
          const double ov = std::min(hi, double(b)) - std::max(lo, double(b - 1));
          if (ov > 0) hThExp->AddBinContent(b, fExpected[j] * ov / (hi - lo));
        }
      lo = std::max(lo, hi);
    }
    for (int b = 1; b <= 180; b++) hThExp->SetBinError(b, 0);
    h.insert(h.end(), {hE, hEt, hTh, hThExp});
  }
  // written by the caller's TFile::Write

  if (fPlots) {
    G4String pdf = rootFileName;
    if (pdf.size() > 5 && pdf.substr(pdf.size() - 5) == ".root") pdf = pdf.substr(0, pdf.size() - 5);
    pdf += "_diagnostics.pdf";
    const Bool_t batch = gROOT->IsBatch();
    gROOT->SetBatch(kTRUE);
    const Int_t oldStat = gStyle->GetOptStat();
    gStyle->SetOptStat(1110);
    Float_t paperX, paperY;
    gStyle->GetPaperSize(paperX, paperY);
    gStyle->SetPaperSize(29.7, 19.8);   // landscape, the canvas' 3:2 aspect
    TCanvas c("StopSimDiagnostics", "StopSim diagnostics", 1500, 1000);
    c.Divide(3, 2);
    c.cd(1); hT->SetLineColor(kBlack); hT->Draw("hist");
    hTs->SetLineColor(kBlue); hTs->Draw("hist same");
    hTe->SetLineColor(kRed); hTe->Draw("hist same");
    TLegend lt(0.12, 0.72, 0.42, 0.89);
    lt.AddEntry(hT, "all", "l"); lt.AddEntry(hTs, "stopped", "l"); lt.AddEntry(hTe, "left the target", "l");
    lt.Draw();
    c.cd(2); hEnd->SetFillColor(kAzure - 9); hEnd->Draw("hist");
    c.cd(3); hReac->SetFillColor(kOrange - 9); hReac->Draw("hist");
    c.cd(4); hZ->Draw("hist");
    c.cd(5); hB->Draw("hist");
    c.cd(6); hA->Draw("hist");
    c.Print((pdf + "(").c_str(), "pdf");
    c.Clear();
    std::vector<TLine*> lines;
    if (hTh) {
      c.Divide(2, 1);
      c.cd(1);
      hTh->SetLineColor(kBlack);
      hThExp->SetLineColor(kRed); hThExp->SetLineWidth(2);
      hTh->SetMaximum(1.15 * std::max(hTh->GetMaximum(), hThExp->GetMaximum()));
      hTh->Draw("e");
      hThExp->Draw("hist same");
      TLegend la(0.12, 0.78, 0.45, 0.89);
      la.AddEntry(hTh, "sampled", "lep"); la.AddEntry(hThExp, "expected from table", "l");
      la.Draw();
      c.cd(2);
      hE->SetLineColor(kBlack); hE->Draw("hist");
      hEt->SetLineColor(kBlue); hEt->Draw("hist same");
      c.Update();
      for (double E : fTableE) {
        auto l = new TLine(E, 0, E, hE->GetMaximum() * 1.05);
        l->SetLineColor(kRed); l->SetLineStyle(2); l->Draw();
        lines.push_back(l);
      }
      TLegend le(0.12, 0.76, 0.45, 0.89);
      le.AddEntry(hE, "all sampled", "l"); le.AddEntry(hEt, "behind written traces", "l");
      if (!lines.empty()) le.AddEntry(lines[0], "table energies", "l");
      le.Draw();
      c.Print((pdf + ")").c_str(), "pdf");
    } else {
      c.Print((pdf + "]").c_str(), "pdf");
    }
    for (auto l : lines) delete l;
    gStyle->SetOptStat(oldStat);
    gStyle->SetPaperSize(paperX, paperY);
    gROOT->SetBatch(batch);
    G4cout << "Diagnostics plots: " << pdf << G4endl;
  }
  keep->cd();
}
