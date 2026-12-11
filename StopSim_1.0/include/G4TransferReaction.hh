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
//
//      ---------------- G4TransferReaction header ----------------
//                 by Christian Stahl, Sep/Oct 2010
// -------------------------------------------------------------------------------
// Short description: a simple process for inelastic coulomb scattering, that is
// a Coulomb excitation reaction without handling the reaction in Geant4.
// Cross section are computed with external programm CLX and read in, the reaction 
// kinematics is calculated relativistically.
// -----------------------------------------------------------------------

#ifndef G4TransferReaction_hh
#define G4TransferReaction_hh

// GEANT4 Headers
#include "globals.hh"
#include "G4Threading.hh"   // setting echoes: master thread only (workers replay the commands)
#include "G4ios.hh"
#include "Randomize.hh" 
#include "G4VDiscreteProcess.hh"
#include "G4Track.hh"
#include "G4Step.hh"
#include "G4ParticleTypes.hh"
#include "G4VParticleChange.hh"
#include "G4ParticleDefinition.hh"
#include "G4DynamicParticle.hh"
#include "G4ThreeVector.hh"
#include "G4LorentzVector.hh"
#include "G4DataInterpolation.hh"
#include "G4NucleiProperties.hh"
#include "G4SystemOfUnits.hh"
#include "G4NistManager.hh"
#include "G4ParticleTable.hh"
#include "G4IonTable.hh"
#include "G4String.hh"

#include <mutex>
#include <vector>
#include <iostream>
#include <fstream>
#include <cstdlib>
#include <stdio.h>
#include <iomanip>
#include <math.h>
#include <cmath>
#include <sstream>
#include <cstdlib>
#include <typeinfo>
#include <stdexcept>

#include "StopSimTransferMessenger.hh"
#include "StopSimHisto.hh"

struct isotope;
struct xsecentryTransfer;
struct xsecdataTransfers;

class G4TransferReaction : public G4VDiscreteProcess
{
public:

  // Constructor
  G4TransferReaction(const G4String& processName ="Transfer");

  // Destructor
  ~G4TransferReaction();

  G4bool IsApplicable(const G4ParticleDefinition& particle) override;
  
  void AddMaterial(G4Material* newMat);
  // Adds density of the isotope for the transfer reaction in material "newMat" to vector TargetIsoDens. Needed for the calculation of inverse mean free paths from cross sections.

  G4double GetMeanFreePath(const G4Track& aTrack, G4double previousStepSize,
                           G4ForceCondition* condition) override;
  // It returns the MeanFreePath of the process for the current track :
  // (energy, material)
  // The previousStepSize and G4ForceCondition* are not used.
  // This function overloads a virtual function of the base class.        
  // It is invoked by the ProcessManager of the Particle.
 
  G4VParticleChange* PostStepDoIt(const G4Track& aTrack, const G4Step& aStep) override; 
  // It computes the final state of the process (at end of step),
  // returned as a ParticleChange object.       
  // This function overloads a virtual function of the base class.
  // It is invoked by the ProcessManager of the Particle.

  G4LorentzVector GetEnegryMomentumConservation(){return EnMomConservation;}

  G4int GetNumberOfNeutronsInTarget(){return nOfNeutrons;}

  void ReadXSecTable();

  void SetVerboseLevel(G4int ver){VerboseLevel=ver;}

  void SetgsE(G4double en){gsE=en; if(G4Threading::IsMasterThread()) G4cout << "** Transfer Reaction: Ground state energy set to " << gsE/MeV << "MeV" << G4endl;}
  
  void SetExE(G4double en){ExE=en; if(G4Threading::IsMasterThread()) G4cout << "** Transfer Reaction: Excitation energy set to " << ExE/MeV << "MeV" << G4endl;}

  void SetXSecFile(G4String file){XSecFile=file; if(G4Threading::IsMasterThread()) G4cout << "** Transfer Reaction: XSec in file " << XSecFile << G4endl;};

  void SetTargetZ(G4int z){targetZ=z; if(G4Threading::IsMasterThread()) G4cout << "** Transfer Reaction: Target nucleus Z=" << targetZ << G4endl;};

  void SetTargetA(G4int a){targetA=a; if(G4Threading::IsMasterThread()) G4cout << "** Transfer Reaction: Target nucleus A=" << targetA << G4endl;};

  void SetRecoilZ(G4int z){recoilZ=z; if(G4Threading::IsMasterThread()) G4cout << "** Transfer Reaction: Target-like recoil Z=" << recoilZ << G4endl;};

  void SetRecoilA(G4int a){recoilA=a; if(G4Threading::IsMasterThread()) G4cout << "** Transfer Reaction: Target-like recoil A=" << recoilA << G4endl;};

  void SetBeamZ(G4int z){beamZ=z; if(G4Threading::IsMasterThread()) G4cout << "** Transfer Reaction: Beam ion Z=" << beamZ << G4endl;};

  // reactions sampled outside the table's energy range (cross-section clamped
  // to the edge value) and the energy range of the sampled reactions
  // (summed over all threads' instances)
  void ResetCounters();
  G4String TableSummary() const { return fTableSummary; }
  // reactions of events 0..nEvents-1 (a run stopped at the reaction target
  // drops the later events)
  G4String ReactionSummary(long nEvents) const;
  // table grid: ascending energies, angle grid
  void GetTableGrid(std::vector<G4double>& energies_MeV, std::vector<G4double>& angles_deg) const;
  // cross-section above the table's last angle (only matters if it is < 180 deg):
  // 0 = zero (theta_cm sampled only up to the last angle), 1 = last value up to 180 deg
  void SetAboveMaxAngle(G4int mode){ fAboveMax = mode; if(G4Threading::IsMasterThread()) G4cout << "** Transfer Reaction: cross-section above the table's last angle = " << (mode==0 ? "0" : "last value") << G4endl; }
  // which particle's CM angle the table gives: 0 = ejectile (beam-like, default),
  // 1 = recoil (target-like residual); theta_ejectile = 180 deg - theta_recoil
  void SetTableAngle(G4int mode){ fTableAngleRecoil = (mode==1); if(G4Threading::IsMasterThread()) G4cout << "** Transfer Reaction: table angle is the " << (fTableAngleRecoil ? "recoil (target-like)" : "ejectile (beam-like)") << " CM angle" << G4endl; }
  G4bool TableAngleIsRecoil() const { return fTableAngleRecoil; }
  // read the cross-section table now if it has not been read yet (otherwise it
  // is read at the first step); the master thread, which tracks nothing in
  // multithreaded mode, calls it at the start of the run
  void EnsureTableRead(){ if(xsecTable.empty()) ReadXSecTable(); }
  void SetBeamA(G4int a){beamA=a; if(G4Threading::IsMasterThread()) G4cout << "** Transfer Reaction: Beam ion A=" << beamA << G4endl;};
  G4int GetTargetZ() const {return targetZ;}
  G4int GetTargetA() const {return targetA;}
  G4int GetRecoilZ() const {return recoilZ;}
  G4int GetRecoilA() const {return recoilA;}
  G4int GetBeamZ() const {return beamZ;}
  G4int GetBeamA() const {return beamA;}
  
  void SetEnhance(G4double en){Enhance = en; if(G4Threading::IsMasterThread()) G4cout << "** Transfer Reaction: Enhancing XSec by a factor of " << Enhance << G4endl;};


  G4ParticleDefinition* GetEjectileDefinition(){return theEjectileDefinition;};
  G4ParticleDefinition* GetRecoilDefinition(){return theRecoilDefinition;};

private:

  //messenger
  StopSimTransferMessenger* messenger;

  // Hide assignment operator as private 
  G4TransferReaction& operator=(const G4TransferReaction &right);

  // Copy constructor
  G4TransferReaction(const G4TransferReaction&);
  
  //instance of the Nuclear properties class
  G4NucleiProperties NucProp;

  // Working parameters
  G4LorentzVector EnMomConservation;                  // Residual of Energy/Momentum Cons.
  G4int nOfNeutrons;                                  // #of neutrons in the target nucleus
  
  // Variables for the reaction (per instance: every thread has its own process)
  std::vector<G4Material*> KnownMaterials;  // Vector with registered Materials
  std::vector<G4double> TargetIsoDens;  // Vector with density of reaction partner isotopes in the different materials
  
  G4Material* prevMat;
  G4int id;   //id of the Material we're in
  
  G4int VerboseLevel;
  G4String XSecFile;
  G4int targetZ, targetA, recoilZ, recoilA, beamZ, beamA;
  G4bool WriteOutKinematics;
  G4double TwoPi;
  G4double deg2rad;
  G4double Emax;
  G4double Enhance;
  G4double gsE;
  G4double ExE;
  G4double BinWidth;
  G4int nEbins;
  std::vector<xsecentryTransfer> xsecTable;
  // strict reader; fills xsecTable (ascending energies, identical angle grids)
  void ParseXSecFile(const G4String& file);
  // xsecTable bracket for energy E: i0 <= i1; i0 == i1 means E is outside the
  // table range (clamped to that edge) or the table has a single energy
  void EnergyBracket(G4double E, G4int& i0, G4int& i1) const;
  G4String fTableSummary;
  G4int fAboveMax = -1;      // -1 = not set by the user
  G4bool fTableAngleRecoil = false;
  G4double fMaxAngle = 180;  // last angle of the table [deg]
  // sampled reactions (event, beam energy), shared by all threads' instances
  struct Sampled { long event; G4double E; };
  static std::vector<Sampled> sSampled;
  static std::mutex sCountersMutex;
  G4ParticleDefinition* theEjectileDefinition;
  G4ParticleDefinition* theRecoilDefinition;

};
#endif

