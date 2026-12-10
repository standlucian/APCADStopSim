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

#include "StopSimSteppingMessenger.hh"

#include "StopSimSteppingAction.hh"

#include <sstream>

#include "G4UIdirectory.hh"
#include "G4UIcommand.hh"
#include "G4UIparameter.hh"
#include "G4UIcmdWithAnInteger.hh"

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

StopSimSteppingMessenger::StopSimSteppingMessenger(StopSimSteppingAction* stepAction)
:stepper (stepAction)
{
  stepperDir = new G4UIdirectory("/StopSim/stepping/");
  stepperDir->SetGuidance("SteppingAction control");

  VerboseCmd = new G4UIcmdWithAnInteger("/StopSim/stepping/verbose", this);
  VerboseCmd->SetGuidance("Set Verbosity for the Stepping action");
  VerboseCmd->SetParameterName("Verbose", false);
  VerboseCmd->SetRange("Verbose>=0");
  VerboseCmd->AvailableForStates(G4State_PreInit,G4State_Idle);

  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

StopSimSteppingMessenger::~StopSimSteppingMessenger()
{
  delete stepperDir;
  delete VerboseCmd;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void StopSimSteppingMessenger::SetNewValue(G4UIcommand* command,G4String newValues)
{
  if (command == VerboseCmd)
    {
    stepper->setVerbose(VerboseCmd->GetNewIntValue(newValues));
  }  
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......
