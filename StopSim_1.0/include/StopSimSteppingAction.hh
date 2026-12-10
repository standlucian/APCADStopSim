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

#ifndef StopSimSteppingAction_h
#define StopSimSteppingAction_h 1

#include "G4UserSteppingAction.hh"
#include "G4ThreeVector.hh"
#include <vector>
#include <math.h>

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

class StopSimSteppingMessenger;
class StopSimStepMax;

class TH2F;
class StopSimHisto;

class StopSimSteppingAction : public G4UserSteppingAction
{
  public:
    StopSimSteppingAction();
    static StopSimSteppingAction* getInstance();
    
    void setVerbose(G4int v);

    virtual ~StopSimSteppingAction();

    virtual void UserSteppingAction(const G4Step*) override;
    G4int Verbose, HitCount[16];
        
    G4int SecondaryNumber;
    
    void ExcitedIon(G4int layer){HitCount[std::min(3,layer)]++;};
    void MultExc(G4int layer){HitCount[3+std::min(3,layer)]++;};
    void EscapedSecondary(){HitCount[7]++;};
    void StoppedSecondary(G4int layer){HitCount[7+std::min(3,layer)]++;};
    void EscapedPrimary(){HitCount[11]++;};
    void StoppedPrimary(G4int layer){HitCount[11+std::min(3,layer)]++;};
    void CountedIon(){HitCount[15]++;};
    
    int GetNcounted(){return HitCount[15];};
    int GetNexcited(){return HitCount[1];};
    
    
private:
  StopSimSteppingMessenger* messenger;
  StopSimHisto*  histo;
  static StopSimSteppingAction* fStepper;

    
};

#endif
