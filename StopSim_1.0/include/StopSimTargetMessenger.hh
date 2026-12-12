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

#ifndef StopSimTargetMessenger_h
#define StopSimTargetMessenger_h 1

#include "globals.hh"
#include "G4UImessenger.hh"

class StopSimDetectorConstruction;
class G4UIdirectory;
class G4UIcmdWithAString;
class G4UIcmdWithADoubleAndUnit;
class G4UIcmdWithAnInteger;
class G4UIcmdWithABool;

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

class StopSimTargetMessenger: public G4UImessenger
{
  public:
    StopSimTargetMessenger(StopSimDetectorConstruction*);
   ~StopSimTargetMessenger();
    
    void SetNewValue(G4UIcommand*, G4String) override;
    
  private:
    void SetMaterial(G4UIcommand*, const G4String& name, G4int layerNo);

    StopSimDetectorConstruction* myDetector;
    G4UIdirectory*             StopSimDir;
    G4UIdirectory*             targetDir;
    G4UIcmdWithADoubleAndUnit* TargSizeCmd;
    G4UIcmdWithADoubleAndUnit* TargThick1Cmd;
    G4UIcmdWithADoubleAndUnit* TargThick2Cmd;
    G4UIcmdWithADoubleAndUnit* TargThick3Cmd;
    G4UIcmdWithADoubleAndUnit* TargThick4Cmd;
    G4UIcmdWithADoubleAndUnit* TargThick5Cmd;
    G4UIcmdWithADoubleAndUnit* TargRotYCmd;
    G4UIcmdWithAString* TargMat1Cmd;
    G4UIcmdWithAString* TargMat2Cmd;
    G4UIcmdWithAString* TargMat3Cmd;
    G4UIcmdWithAString* TargMat4Cmd;
    G4UIcmdWithAString* TargMat5Cmd;
    G4UIcmdWithAnInteger* TargLayerCmd;
    G4UIcmdWithABool* CenterTargetCmd;
};

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

#endif

