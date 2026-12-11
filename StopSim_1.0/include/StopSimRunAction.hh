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

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

#ifndef StopSimRunAction_h
#define StopSimRunAction_h 1

#include "G4UserRunAction.hh"
#include "globals.hh"
#include "StopSimDetectorConstruction.hh"

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

class G4Run;
class StopSimPhysicsList;
class StopSimElStopModel;
class StopSimNucStopModel;
class StopSimDetectorConstruction;
class G4GeneralParticleSource;

// Run bookkeeping: booking, start-up and end-of-run reports, output file.
// Exists once, on the master thread (or the only thread, sequential).
class StopSimRunAction : public G4UserRunAction
{
  public:
    // gun: the beam's particle source (ion, energy); deleted here if ownsGun
    StopSimRunAction(StopSimPhysicsList* pList, G4GeneralParticleSource* gun, StopSimDetectorConstruction* det, G4bool ownsGun);
   ~StopSimRunAction();

  public:
    void BeginOfRunAction(const G4Run*) override;
    void EndOfRunAction(const G4Run*) override;
  private:
    StopSimPhysicsList *PhysList;
    G4GeneralParticleSource* gun;
    G4bool ownsGun;
    StopSimDetectorConstruction* detector;
    StopSimElStopModel* ElStopModel;
    StopSimNucStopModel* NucStopModel;
    
};

#endif

