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

#include "StopSimTargetMessenger.hh"
#include "StopSimDetectorConstruction.hh"
#include "G4UIdirectory.hh"
#include "G4UIcmdWithAString.hh"
#include "G4UIcmdWithAnInteger.hh"
#include "G4UIcmdWithADoubleAndUnit.hh"
#include "G4UIcmdWithABool.hh"
#include "globals.hh"

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

StopSimTargetMessenger::StopSimTargetMessenger(StopSimDetectorConstruction* myDet)
:myDetector(myDet)
{ 
  StopSimDir = new G4UIdirectory("/StopSim/");
  StopSimDir->SetGuidance("UI commands specific to this simulation Code.");
  
  targetDir = new G4UIdirectory("/StopSim/target/");
  targetDir->SetGuidance("target control.");
  
  TargSizeCmd = new G4UIcmdWithADoubleAndUnit("/StopSim/target/setTargetSize",this);
  TargSizeCmd->SetGuidance("Set the Target Radius.");
  TargSizeCmd->SetUnitCategory("Length");
  TargSizeCmd->SetParameterName("choice",false);
  TargSizeCmd->AvailableForStates(G4State_PreInit);

  TargLayerCmd = new G4UIcmdWithAnInteger("/StopSim/target/setLayerNumber", this);
  TargLayerCmd->SetGuidance("Select Number of target layers (1-5)");
  TargLayerCmd->SetRange("choice>=1 && choice<=5");
  TargLayerCmd->SetParameterName("choice",false);
  TargLayerCmd->AvailableForStates(G4State_PreInit);
  
  TargMat1Cmd = new G4UIcmdWithAString("/StopSim/target/setMat1",this);
  TargMat1Cmd->SetGuidance("Select Material of the Target layer 1.");
  TargMat1Cmd->SetParameterName("choice",false);
  TargMat1Cmd->AvailableForStates(G4State_PreInit,G4State_Idle);
  
  TargMat2Cmd = new G4UIcmdWithAString("/StopSim/target/setMat2",this);
  TargMat2Cmd->SetGuidance("Select Material of the Target layer 2.");
  TargMat2Cmd->SetParameterName("choice",false);
  TargMat2Cmd->AvailableForStates(G4State_PreInit,G4State_Idle);
  
  TargMat3Cmd = new G4UIcmdWithAString("/StopSim/target/setMat3",this);
  TargMat3Cmd->SetGuidance("Select Material of the Target layer 3.");
  TargMat3Cmd->SetParameterName("choice",false);
  TargMat3Cmd->AvailableForStates(G4State_PreInit,G4State_Idle);
  
  TargMat4Cmd = new G4UIcmdWithAString("/StopSim/target/setMat4",this);
  TargMat4Cmd->SetGuidance("Select Material of the Target layer 4.");
  TargMat4Cmd->SetParameterName("choice",false);
  TargMat4Cmd->AvailableForStates(G4State_PreInit,G4State_Idle);
  
  TargMat5Cmd = new G4UIcmdWithAString("/StopSim/target/setMat5",this);
  TargMat5Cmd->SetGuidance("Select Material of the Target layer 5.");
  TargMat5Cmd->SetParameterName("choice",false);
  TargMat5Cmd->AvailableForStates(G4State_PreInit,G4State_Idle);
  
  TargThick1Cmd = new G4UIcmdWithADoubleAndUnit("/StopSim/target/setThickness1",this);
  TargThick1Cmd->SetGuidance("Set the Thickness of Target layer 1 in a length unit.");
  TargThick1Cmd->SetUnitCategory("Length");
  TargThick1Cmd->SetParameterName("choice",false);
  TargThick1Cmd->AvailableForStates(G4State_PreInit);
  
  TargThick2Cmd = new G4UIcmdWithADoubleAndUnit("/StopSim/target/setThickness2",this);
  TargThick2Cmd->SetGuidance("Set the Thickness of Target layer 2 in a length unit.");
  TargThick2Cmd->SetUnitCategory("Length");
  TargThick2Cmd->SetParameterName("choice",false);
  TargThick2Cmd->AvailableForStates(G4State_PreInit);
  
  TargThick3Cmd = new G4UIcmdWithADoubleAndUnit("/StopSim/target/setThickness3",this);
  TargThick3Cmd->SetGuidance("Set the Thickness of Target layer 3 in a length unit.");
  TargThick3Cmd->SetUnitCategory("Length");
  TargThick3Cmd->SetParameterName("choice",false);
  TargThick3Cmd->AvailableForStates(G4State_PreInit);
  
  TargThick4Cmd = new G4UIcmdWithADoubleAndUnit("/StopSim/target/setThickness4",this);
  TargThick4Cmd->SetGuidance("Set the Thickness of Target layer 4 in a length unit.");
  TargThick4Cmd->SetUnitCategory("Length");
  TargThick4Cmd->SetParameterName("choice",false);
  TargThick4Cmd->AvailableForStates(G4State_PreInit);
  
  TargThick5Cmd = new G4UIcmdWithADoubleAndUnit("/StopSim/target/setThickness5",this);
  TargThick5Cmd->SetGuidance("Set the Thickness of Target layer 5 in a length unit.");
  TargThick5Cmd->SetUnitCategory("Length");
  TargThick5Cmd->SetParameterName("choice",false);
  TargThick5Cmd->AvailableForStates(G4State_PreInit);
  
  TargRotYCmd = new G4UIcmdWithADoubleAndUnit("/StopSim/target/setTargetRotY",this);
  TargRotYCmd->SetGuidance("Set the Rotation of the target around the Y axis.");
  TargRotYCmd->SetUnitCategory("Angle");
  TargRotYCmd->SetParameterName("choice",false);
  TargRotYCmd->AvailableForStates(G4State_PreInit);
  
  CenterTargetCmd = new G4UIcmdWithABool("/StopSim/target/CenterAtOrigin",this);
  CenterTargetCmd->SetGuidance("Center the target at the origin, i.e. target center is at z=0");
  CenterTargetCmd->SetParameterName("CenterAtOrigin",false);
  CenterTargetCmd->AvailableForStates(G4State_PreInit);

}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

StopSimTargetMessenger::~StopSimTargetMessenger()
{
  delete TargLayerCmd;
  delete TargSizeCmd;
  delete TargMat1Cmd;
  delete TargMat2Cmd;
  delete TargMat3Cmd;
  delete TargMat4Cmd;
  delete TargMat5Cmd;
  delete TargThick1Cmd;
  delete TargThick2Cmd;
  delete TargThick3Cmd;
  delete TargThick4Cmd;
  delete TargThick5Cmd;
  delete TargRotYCmd;
  delete targetDir;
  delete CenterTargetCmd;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void StopSimTargetMessenger::SetMaterial(G4UIcommand* command, const G4String& name, G4int layerNo)
{
  // an unknown material must not leave the layer silently at its old material
  if (!myDetector->setTargMat(name, layerNo)) {
    G4ExceptionDescription ed;
    ed << "Material '" << name << "' for target layer " << layerNo << " is not defined. "
       << "Define it first with /geometry/material/add (/geometry/material/list shows the known ones).";
    command->CommandFailed(ed);
  }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void StopSimTargetMessenger::SetNewValue(G4UIcommand* command,G4String newValue)
{ 
  if( command == TargMat1Cmd )
    { SetMaterial(command, newValue, 1);}
  else if( command == TargMat2Cmd )
    { SetMaterial(command, newValue, 2);}
  else if( command == TargMat3Cmd )
    { SetMaterial(command, newValue, 3);}
  else if( command == TargMat4Cmd )
    { SetMaterial(command, newValue, 4);}
  else if( command == TargMat5Cmd )
    { SetMaterial(command, newValue, 5);}
  else if( command == TargLayerCmd )
    { myDetector->setLayerNumber(TargLayerCmd->GetNewIntValue(newValue));}
  else if ( command == TargThick1Cmd ) 
    { myDetector->setTarg1Thick(TargThick1Cmd->GetNewDoubleValue(newValue));}
 else if ( command == TargThick2Cmd ) 
    { myDetector->setTarg2Thick(TargThick2Cmd->GetNewDoubleValue(newValue));}
 else if ( command == TargThick3Cmd ) 
    { myDetector->setTarg3Thick(TargThick3Cmd->GetNewDoubleValue(newValue));}
 else if ( command == TargThick4Cmd ) 
    { myDetector->setTarg4Thick(TargThick4Cmd->GetNewDoubleValue(newValue));}
 else if ( command == TargThick5Cmd ) 
    { myDetector->setTarg5Thick(TargThick5Cmd->GetNewDoubleValue(newValue));}
  else if ( command == TargSizeCmd ) 
    { myDetector->setTargetSize(TargSizeCmd->GetNewDoubleValue(newValue));}
  else if ( command == TargRotYCmd ) 
    { myDetector->setTargetRotationY(TargRotYCmd->GetNewDoubleValue(newValue));}
  else if ( command == CenterTargetCmd )
    { myDetector->setCenterTarget(CenterTargetCmd->GetNewBoolValue(newValue));}
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......
