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
// Description: Utility class to hold and manipulate histograms/nTuples
//
//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

// #include "globals.hh"
#include "G4ThreeVector.hh"
#include "G4Track.hh"
#include "G4Step.hh"
#include "G4VProcess.hh"
#include "G4SystemOfUnits.hh"

#include "TDirectory.h"
#include "TROOT.h"
#include "TTree.h"
#include "TFile.h"
#include "TH2F.h"
#include "TH3F.h"

#include <vector>
#include <sstream>
#include <iostream>
#include <fstream>
#include <cstdlib>
#include <algorithm>    // std::max

#include "StopSimStepMax.hh"
#include "StopSimPhysicsList.hh"
#include "StopSimSteppingAction.hh"
#include "StopSimHistoMessenger.hh"
#include "StopSimElStopModel.hh"
#include "StopSimNucStopModel.hh"


//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

struct interactionPoint{
    G4float t;
    G4float vel[3];
    G4float beta;
    G4int layer;
};

class StopSimHisto
{

public:
  static StopSimHisto* getInstance();
  static void dispose();

  ~StopSimHisto();

private:
  StopSimHisto();


public:
  void book();
  // Book root file and tree and histogramms

  void save(G4double BeamE, G4ParticleDefinition* primary, StopSimPhysicsList *PhysList);
  // Save histogramms to file
      
  void LayerInfo(G4Material* mat, G4float thick);
  // receive information on the target layers
  
  void BeamLikeDone(const G4Step* fStep);
  // notify that the simulation of a primary particle is finished
  
  void TargetLikeDone(const G4Step* fStep);
  // notify that the simulation of a secondary particle is finished
  
  void NewBeamLike(const G4Step* fStep);
  void NewBeamLikeFromTransfer(const G4Step* fStep);
  
  void NewTargetLike(const G4Step* fStep);
  
  void BeamLikeInteraction(const G4Step* fStep);
  
  void TargetLikeInteraction(const G4Step* fStep);
  
  void ExcitationReaction(const G4Step* fStep, G4bool coulex, G4bool transfer, G4int layer);
  
  void OmitTrack(const G4Step* fStep);
  
  void WriteTrack();
  
  void WriteInfos(G4double BeamE, G4ParticleDefinition* primary, StopSimPhysicsList *PhysList);
  
  void CreateStopHistos(G4ParticleDefinition* primary, G4Material* material, G4double BeamE, G4int LayerIndex, StopSimPhysicsList *PhysList);
  
  void WriteHistos();  
  
  void InterpolateTrack();
  
  void XSecHistoTransfer(int nEbins, double *E_vals, int nTbins, double *T_vals, int pZ, int pA, int tZ, int tA, std::vector<std::vector<G4double> > XsecTable);
  void XSecHisto(int nEbins, double *E_vals, int nTbins, double *T_vals, int pZ, int pA, int tZ, int tA, std::vector<std::vector<G4double> > XsecTable);
  void XSecHistoClx(int nEbins, double *E_vals, int nTbins, double *T_vals, int pZ, int pA, int tZ, int tA, std::vector<std::vector<G4double> > XsecTableClx);
  void XSecHistoDweiko(int nEbins, double *E_vals, int nTbins, double *T_vals, int pZ, int pA, int tZ, int tA, std::vector<std::vector<G4double> > XsecTableDweiko);
  
  G4int GetLayer(const G4Step* fStep);
  
  G4int GetPreviousLayer(const G4Step* fStep);

  //void fillTree(G4float*, G4float*, G4float*, G4float*, G4float*, G4float*);
  void fillTree(G4ThreeVector* dir, G4float* b, G4float* t, G4float* SE, G4float* ST, G4float* SP, G4ThreeVector* ver, G4int* l);
  // Fill ROOT-Tree with data

  void setFileName(const G4String&);
  
  void SetTargetCenterOffset(G4float offset){CenterOffset=offset;};
  
  void SetStepper(StopSimSteppingAction* s){stepper = s;};
  
  
  // Setter for macro options
    void setTimeRes(G4float t){tRes=t; StopSimStepMax::tRes=t;};
    void setForceTargetLike(G4bool force){ForceTargetLike=force;};
    void setForceBeamLike(G4bool force){ForceBeamLike=force;};
    void setMaxTTheta(G4float t){haveMaxTTheta=true; MaxTTheta=t;};
    void setMinTTheta(G4float t){haveMinTTheta=true; MinTTheta=t;};
    void setMaxBTheta(G4float t){haveMaxBTheta=true; MaxBTheta=t;};
    void setMinBTheta(G4float t){haveMinBTheta=true; MinBTheta=t;};
    void setKillIn2(G4bool kill){KillInLayer2 = kill;};
    void setKillIn3(G4bool kill){KillInLayer3 = kill;};
    void setForceExc(G4bool forceit){ForceExcitation=forceit;};
    void setTrackBeamlike(G4bool trackit){TrackBeamLike=trackit;};
    
    void PrintInfo();

  // Getter
   G4bool getTrackBeamlike(){return TrackBeamLike;};
   G4double GetTimeRes() const {return tRes;};
   const std::vector<G4float>& GetLayerArealDensities() const {return LayerThickVec;};
   const std::vector<G4Material*>& GetLayerMaterials() const {return LayerMatVec;};
  
  inline G4bool WasExcitedByCoulex(){return ExcitedByCoulex;};
  inline G4bool WasExcitedByTransfer(){return ExcitedByTransfer;};

private:

 
  static StopSimHisto* fHisto;
  StopSimSteppingAction* stepper;
  StopSimHistoMessenger* messenger;
  
  //Variable for macro options
  G4bool ForceTargetLike, ForceBeamLike, KillInLayer2, KillInLayer3, ForceExcitation, haveMaxTTheta, haveMinTTheta, haveMaxBTheta, haveMinBTheta, TrackBeamLike;
  G4float MaxTTheta, MinTTheta, MaxBTheta, MinBTheta;

  TFile* hfileROOT; 

  TTree* TraceTree; 
  TTree* InfoTree;
  TDirectory *XSecDir, *dEdxDir;

  G4String histName;
  G4int verbose;
  G4int ExcitationLayer, MaxTrackLength;
  G4float MaxBeta;
  std::vector<G4float> velX, velY, velZ, velBeta, LayerVec;
  G4float vertex[3];
  G4float BeamLikeExitPoint[3];
  G4float TargetLikeExitPoint[3];
  G4float ExitTtheta, ExitTphi, ExitTbeta, ExitTkinE;
  G4float ExitBtheta, ExitBphi, ExitBbeta, ExitBkinE;
  G4bool TargetLikeEscaped, BeamLikeEscaped;
  G4bool TargetLikeStopped, BeamLikeStopped;
  G4bool WriteThisTrack;
  
  G4float time;
  G4float beta;
  G4float SecE;
  G4float SecTheta;
  G4float SecPhi;
  G4float tRes;
  G4float CenterOffset;	//displacement of the center of the target along the z axis in downstream direction
  G4int layer;
  
  G4bool BeamLikeWasInTarget, TrackOmitted;
  G4bool ExcitedByCoulex, ExcitedByTransfer;
  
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
  std::vector<interactionPoint> IPlist;
  interactionPoint aPoint;
};


#endif
