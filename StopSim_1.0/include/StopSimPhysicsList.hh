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

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

#ifndef StopSimPhysicsList_h
#define StopSimPhysicsList_h 1

#include "G4VModularPhysicsList.hh"
#include "globals.hh"
#include <vector>

class G4VPhysicsConstructor;
class StopSimPhysicsListMessenger;
class G4ProductionCuts;
class StopSimElStopModel;
class StopSimNucStopModel;
class G4TransferReaction;
class G4InelasticCoulombScattering;

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

class StopSimPhysicsList: public G4VModularPhysicsList
{
public:
  StopSimPhysicsList();
  virtual ~StopSimPhysicsList();

  void ConstructParticle() override;

  void SetCuts() override;

  void SelectPhysicsList(const G4String& name);
  void ConstructProcess() override;
  
  bool IsTransfer(){return SelectedList==2;};
  bool IsCoulex(){return use_coulex;};
  G4ParticleDefinition* GetTransferEjectileDefinition();
  G4ParticleDefinition* GetTransferRecoilDefinition();
  
  inline StopSimElStopModel* GetElStopModel(){return ionElStopModel;};
  inline StopSimNucStopModel* GetNucStopModel(){return ionNucStopModel;};
  inline G4TransferReaction* GetTransferClass(){return trans;};
  inline G4InelasticCoulombScattering* GetCoulexClass(){return CoulIn;};

private:
  // hide assignment operator
  StopSimPhysicsList & operator=(const StopSimPhysicsList &right);
  StopSimPhysicsList(const StopSimPhysicsList&);

  StopSimPhysicsListMessenger* pMessenger;
  
  G4int SelectedList = 0;   // set by /StopSim/phys/SelectPhysics
  
  G4bool use_coulex = false, use_transfer = false;
  
  // created by ConstructProcess, which every thread runs for its own
  // processes: the getters return the calling thread's instances
  static G4ThreadLocal G4TransferReaction* trans;
  static G4ThreadLocal G4InelasticCoulombScattering* CoulIn;
  
  static G4ThreadLocal StopSimElStopModel* ionElStopModel;
  static G4ThreadLocal StopSimNucStopModel* ionNucStopModel;

};

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

#endif

