// StopSimDiagnostics: end-of-run summary of what was simulated.
//
// Collects, without drawing random numbers (so it never changes a result):
//  - every sampled transfer reaction: beam energy and CM angle, plus the angular
//    distribution the sampler was asked to follow at that energy (to check the
//    sampled angles against the table);
//  - every written trace: length (= stopping time), whether the traced ion
//    stopped or left the target, the layer it ended in, the reaction layer and
//    depth, initial velocity and angle.
//
// At the end of the run it produces
//  - a text section for the log and the StopSimReport in the output file,
//  - histograms in the "Diagnostics" folder of the output file,
//  - a plot file <output>_diagnostics.pdf (/StopSim/run/diagnosticsPlots false
//    turns it off).
#ifndef StopSimDiagnostics_h
#define StopSimDiagnostics_h 1

#include "globals.hh"
#include <mutex>
#include <vector>

class TFile;

class StopSimDiagnostics
{
public:
  static StopSimDiagnostics* Instance();

  struct Layer { G4String material; G4double thickness_um; };

  // run setup
  void BeginRun(G4double timeStep_ps, const G4String& tracedIon, G4bool tracedIsBeamLike,
                const std::vector<Layer>& layers);
  // transfer table: energies (MeV), angle grid (deg), what is used above the
  // last angle (0 = zero, 1 = last value, -1 = table reaches 180 deg)
  void SetTransferTable(const std::vector<G4double>& energies_MeV,
                        const std::vector<G4double>& angles_deg, G4int aboveMax,
                        G4bool angleIsRecoil = false);

  // hooks
  // xsec: the table interpolated to this energy, one value per angle of the grid
  void TransferSampled(G4double beamE_MeV, G4double thetaCM_deg, const std::vector<G4double>& xsec);
  struct Trace {
    G4int nPoints;          // trace length in time steps
    G4bool stopped;         // traced ion stopped in the target
    G4bool escaped;         // traced ion left the target
    G4int endLayer;         // layer of the last trace point (0 = outside)
    G4int reactionLayer;    // layer of the reaction, -1 = no reaction
    G4bool transfer;        // trace comes from a transfer reaction
    G4double vertexZ_um;    // reaction (or entry) point, target centre frame
    G4double beta0;         // first trace point
    G4double angle0_deg;    // first trace point, angle to the beam axis
    G4double reacE_MeV = 0.;      // transfer: the reaction (LastReaction() of the
    G4double reacTheta_deg = 0.;  //   thread that simulated the event)
  };
  void TraceWritten(const Trace& t);
  // last transfer reaction sampled by the calling thread
  static void LastReaction(G4double& beamE_MeV, G4double& thetaCM_deg);

  // end of run: keep the reactions of events 0..nEvents-1 (a run stopped at
  // the reaction target drops the later events, simulated by other threads
  // meanwhile), in event order, so the result does not depend on the threads
  void FinishRun(long nEvents);
  G4String Summary() const;
  void Write(TFile* file, const G4String& rootFileName) const;

  void SetPlotFile(G4bool on) { fPlots = on; }
  static const G4int kMaxTracePoints = 5000;   // StopSimHisto::InterpolateTrack limit

private:
  StopSimDiagnostics() = default;
  // expected and observed counts per angle interval of the table
  G4int AngleInterval(G4double theta) const;
  void AngleChi2(G4double& chi2, G4int& ndf) const;

  G4bool fPlots = true;
  G4double fTimeStep = 0.;
  G4String fIon;
  G4bool fBeamLike = false;
  std::vector<Layer> fLayers;

  // transfer
  std::vector<G4double> fTableE, fTableAng;
  G4int fAboveMax = -1;
  G4bool fAngleRecoil = false;   // table (and theta below) = recoil CM angle
  struct Sample {
    long event;
    G4double E, theta;
    std::vector<G4double> p;   // probability of each angle interval (empty: no check)
  };
  std::vector<Sample> fSamples;            // every sampled reaction, as the threads add them
  // from fSamples by FinishRun:
  std::vector<float> fReacE, fReacTheta;   // sampled reactions, event order
  std::vector<G4double> fExpected;          // per angle interval, summed probabilities
  std::vector<long> fObserved;              // per angle interval
  // (the last sampled reaction of each thread is kept thread-locally in the .cc)
  std::mutex fMutex;   // hooks

  // traces
  std::vector<Trace> fTraces;
  std::vector<float> fTraceE, fTraceTheta;  // reaction of each transfer trace
};

#endif
