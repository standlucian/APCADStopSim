//
// ********************************************************************
// * License and Disclaimer                                           *
// *                                                                  *
// * The  Geant4 software  is  copyright of the Copyright Holders  of *
// * the Geant4 Collaboration.  It is provided  under  the terms  and *
// * conditions of the Geant4 Software License,  included in the file *
// * LICENSE and available at  http://cern.ch/geant4/license .  These *
// * include a list of copyright holders.                             *
// *                                                                  *
// * Neither the authors of this software system, nor their employing *
// * institutes,nor the agencies providing financial support for this *
// * work  make  any representation or  warranty, express or implied, *
// * regarding  this  software system or assume any liability for its *
// * use.  Please see the license in the file  LICENSE  and URL above *
// * for the full disclaimer and the limitation of liability.         *
// *                                                                  *
// * This  code  implementation is the result of  the  scientific and *
// * technical work of the GEANT4 collaboration.                      *
// * By using,  copying,  modifying or  distributing the software (or *
// * any work based  on the software)  you  agree  to acknowledge its *
// * use  in  resulting  scientific  publications,  and indicate your *
// * acceptance of all terms of the Geant4 Software license.          *
// ********************************************************************
//

#ifndef StopSimHisto_h
#define StopSimHisto_h 1

//---------------------------------------------------------------------------
//
// ClassName:   StopSimHisto
//
// Description: output of the simulation (one per program, master thread):
//   - the data-acquisition settings (/StopSim/histo/..., /StopSim/stepping/...),
//     read by every thread's StopSimTraceRecorder;
//   - the target layers;
//   - the ROOT file: traces, info tree, histograms.
//
// The traces are recorded per thread (StopSimTraceRecorder) and handed over
// with AddTrace when finished. At the end of the run FinishTraces sorts them
// by event ID and fills the trace tree, so the output does not depend on the
// number of threads (each event has its own random seeds in multithreaded
// mode). The traces are kept in memory until then.
//
//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

#include "G4ThreeVector.hh"
#include "G4SystemOfUnits.hh"
#include "G4Material.hh"
#include "G4ParticleDefinition.hh"

#include "TTree.h"
#include "TFile.h"
#include "TH1F.h"
#include "TH2F.h"
#include "TH3F.h"

#include <mutex>
#include <vector>

#include "StopSimDiagnostics.hh"

class StopSimPhysicsList;
class StopSimHistoMessenger;
class StopSimSteppingMessenger;

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

// one finished trace, as written to the trace tree
struct StopSimTrace {
  G4int eventID = 0;
  std::vector<G4float> velX, velY, velZ, velBeta, layer;
  G4float vertex[3] = {0, 0, 0};
  G4float exitT[3] = {0, 0, 0}, exitB[3] = {0, 0, 0};   // exit points
  G4float ExitTtheta = 0, ExitTphi = 0, ExitTbeta = 0, ExitTkinE = 0;
  G4float ExitBtheta = 0, ExitBphi = 0, ExitBbeta = 0, ExitBkinE = 0;
  G4bool TargetLikeStopped = false, TargetLikeEscaped = false;
  G4bool BeamLikeStopped = false, BeamLikeEscaped = false;
  G4bool reaction = false;              // a recorded reaction (Coulex or transfer)
  StopSimDiagnostics::Trace diag;
};

class StopSimHisto
{
public:
  static StopSimHisto* getInstance();
  static void dispose();

  ~StopSimHisto();

  // data-acquisition settings (macro commands); constant during a run
  struct Settings {
    G4bool ForceTargetLike = false, ForceBeamLike = true;
    G4bool KillInLayer2 = false, KillInLayer3 = false;
    G4bool ForceExcitation = false, TrackBeamLike = true;
    G4bool haveMaxTTheta = false, haveMinTTheta = false, haveMaxBTheta = false, haveMinBTheta = false;
    G4float MaxTTheta = 0, MinTTheta = 0, MaxBTheta = 0, MinBTheta = 0;
    G4float tRes = 0;
    G4float CenterOffset = 0;   // displacement of the target centre along z (downstream)
    G4int steppingVerbose = 0;
  };
  const Settings& GetSettings() const { return S; }

private:
  StopSimHisto();

public:
  void book();
  // Book root file and tree and histogramms

  // a finished trace (any thread)
  void AddTrace(StopSimTrace&& trace);

  // end of run, before the summaries: sort the traces by event and fill the
  // trace tree and the diagnostics. If the reaction target was reached, the
  // events after the one with the target-th recorded reaction are dropped
  // (other threads may have simulated them meanwhile).
  void FinishTraces();

  void save(G4double BeamE, G4ParticleDefinition* primary, StopSimPhysicsList *PhysList);
  // Save histogramms to file

  void LayerInfo(G4Material* mat, G4float thick);
  // receive information on the target layers

  void WriteInfos(G4double BeamE, G4ParticleDefinition* primary, StopSimPhysicsList *PhysList);

  void CreateStopHistos(G4ParticleDefinition* primary, G4Material* material, G4double BeamE, G4int LayerIndex, StopSimPhysicsList *PhysList);

  void WriteHistos();

  void XSecHistoTransfer(int nEbins, double *E_vals, int nTbins, double *T_vals, int pZ, int pA, int tZ, int tA, std::vector<std::vector<G4double> > XsecTable);
  void XSecHisto(int nEbins, double *E_vals, int nTbins, double *T_vals, int pZ, int pA, int tZ, int tA, std::vector<std::vector<G4double> > XsecTable);
  void XSecHistoClx(int nEbins, double *E_vals, int nTbins, double *T_vals, int pZ, int pA, int tZ, int tA, std::vector<std::vector<G4double> > XsecTableClx);
  void XSecHistoDweiko(int nEbins, double *E_vals, int nTbins, double *T_vals, int pZ, int pA, int tZ, int tA, std::vector<std::vector<G4double> > XsecTableDweiko);

  void setFileName(const G4String&);

  void SetTargetCenterOffset(G4float offset){S.CenterOffset=offset;};

  // Setter for macro options
    void setTimeRes(G4float t);
    void setForceTargetLike(G4bool force){S.ForceTargetLike=force;};
    void setForceBeamLike(G4bool force){S.ForceBeamLike=force;};
    void setMaxTTheta(G4float t){S.haveMaxTTheta=true; S.MaxTTheta=t;};
    void setMinTTheta(G4float t){S.haveMinTTheta=true; S.MinTTheta=t;};
    void setMaxBTheta(G4float t){S.haveMaxBTheta=true; S.MaxBTheta=t;};
    void setMinBTheta(G4float t){S.haveMinBTheta=true; S.MinBTheta=t;};
    void setKillIn2(G4bool kill){S.KillInLayer2 = kill;};
    void setKillIn3(G4bool kill){S.KillInLayer3 = kill;};
    void setForceExc(G4bool forceit){S.ForceExcitation=forceit;};
    void setTrackBeamlike(G4bool trackit){S.TrackBeamLike=trackit;};
    void setSteppingVerbose(G4int v){S.steppingVerbose=v;};

    void PrintInfo();

  // Getter
   G4bool getTrackBeamlike(){return S.TrackBeamLike;};
   G4double GetTimeRes() const {return S.tRes;};
   const std::vector<G4float>& GetLayerArealDensities() const {return LayerThickVec;};
   const std::vector<G4Material*>& GetLayerMaterials() const {return LayerMatVec;};

private:

  static StopSimHisto* fHisto;
  StopSimHistoMessenger* messenger;
  StopSimSteppingMessenger* steppingMessenger;

  Settings S;

  std::mutex fTracesMutex;
  std::vector<StopSimTrace> fTraces;   // finished, not yet written

  TFile* hfileROOT;

  TTree* TraceTree;
  TTree* InfoTree;
  TDirectory *XSecDir, *dEdxDir;

  G4String histName;
  G4int verbose;
  G4int MaxTrackLength;
  G4float MaxBeta;

  // trace tree branch buffers
  std::vector<G4float> velX, velY, velZ, velBeta, LayerVec;
  G4float vertex[3];
  G4float BeamLikeExitPoint[3];
  G4float TargetLikeExitPoint[3];
  G4float ExitTtheta, ExitTphi, ExitTbeta, ExitTkinE;
  G4float ExitBtheta, ExitBphi, ExitBbeta, ExitBkinE;
  G4bool TargetLikeEscaped, BeamLikeEscaped;
  G4bool TargetLikeStopped, BeamLikeStopped;

  G4int nLayers;
  G4float* LayerThick;
  char LayerMat0[100];
  char LayerMat1[100];
  char LayerMat2[100];
  char LayerMat3[100];
  char LayerMat4[100];
  char LayerMat5[100];

  TH2F *betahist, *BetaLayerHist, *TimeLayerHist;
  TH3F* BetaTimeLayerHist;
  TH1F **ElStopHistoArr, **NucStopHistoArr;
  std::vector<G4Material*> LayerMatVec;
  Long64_t nBeamIons = 0, nReactions = 0, nRecorded = 0;
  std::vector<G4float> LayerThickVec;
};


#endif
