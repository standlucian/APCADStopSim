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
// $Id: StopSimStepMax.cc,v 1.5 2006/06/29 16:58:45 gunter Exp $
// GEANT4 tag $Name: geant4-09-02 $
//
//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......
//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

#include "StopSimStepMax.hh"

G4double StopSimStepMax::tRes = 0.005*picosecond;

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

StopSimStepMax::StopSimStepMax(const G4String& processName)
 : G4VDiscreteProcess(processName),MaxChargedStep(DBL_MAX)
{
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

StopSimStepMax::~StopSimStepMax() {
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

G4bool StopSimStepMax::IsApplicable(const G4ParticleDefinition& particle)
{
  return (particle.GetPDGCharge() != 0.);   //for charged particles
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void StopSimStepMax::SetMaxStep(G4double step) {MaxChargedStep = step;}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

G4double StopSimStepMax::PostStepGetPhysicalInteractionLength( 
                                                 const G4Track& aTrack,
                                                       G4double,
                                                       G4ForceCondition* condition )
{

  // condition is set to "Not Forced"
  *condition = NotForced;
  
  //limit the step lenght only in the target material, not during transport through the "World" or layers made of 'vacuum'
  if((aTrack.GetVolume() != NULL) && ((aTrack.GetVolume()->GetName() == "World") || (aTrack.GetMaterial()->GetName() == "Vacuum"))){
      return DBL_MAX;
  }

  //no limitation for beta<0.01% (that velocity regime is not interesting for StopSim)
  if(aTrack.GetVelocity()/CLHEP::c_light<0.0001) return DBL_MAX;
  
  //velocity-dependant step limitation:
  // time resolution of the output * ion velocity for beta>1%
  // time resolution of the output * ion velocity * 0.7 for 0.5%<beta<1%
  // time resolution of the output * ion velocity * 0.2 for beta<0.5%
  // no limitation for beta<0.01% (that velocity regime is not interesting for StopSim)
  
  G4double RelGamma = 1/sqrt(1-(aTrack.GetVelocity()/CLHEP::c_light*aTrack.GetVelocity()/CLHEP::c_light));
  G4double ProposedStep = tRes*aTrack.GetVelocity()*RelGamma;
  if(aTrack.GetVelocity()/CLHEP::c_light<0.01){
    if(aTrack.GetVelocity()/CLHEP::c_light<0.005){
      ProposedStep *= 0.2;
    }else{
      ProposedStep *= 0.7;
    }
  }
  
  return ProposedStep;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

G4VParticleChange* StopSimStepMax::PostStepDoIt(const G4Track& aTrack, const G4Step&)
{
//G4cout << "--- StepLimit hat zugeschlagen.." << G4endl;
   // do nothing
   aParticleChange.Initialize(aTrack);
   return &aParticleChange;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......


