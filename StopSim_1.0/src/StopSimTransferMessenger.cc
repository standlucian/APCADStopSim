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

#include "StopSimTransferMessenger.hh"

#include "G4TransferReaction.hh"

#include <sstream>

#include "G4UIdirectory.hh"
#include "G4UIcommand.hh"
#include "G4UIparameter.hh"
#include "G4UIcmdWithADoubleAndUnit.hh"
#include "G4UIcmdWithADouble.hh"
#include "G4UIcmdWithAnInteger.hh"
#include "G4UIcmdWithAString.hh"

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

StopSimTransferMessenger::StopSimTransferMessenger(G4TransferReaction* trs)
:Transfer (trs)
{
  TransferDir = new G4UIdirectory("/Transfer/");
  TransferDir->SetGuidance("Transfer Cross section calculation control");
  
  gsECmd = new G4UIcmdWithADoubleAndUnit("/StopSim/Transfer/setGsEn",this);  
  gsECmd->SetGuidance("Set Energy of the Projectile ground state");
  gsECmd->SetParameterName("gsE",false);
  gsECmd->SetUnitCategory("Energy");
  gsECmd->SetRange("gsE>=0.0");
  gsECmd->AvailableForStates(G4State_Idle);
  
  ExECmd = new G4UIcmdWithADoubleAndUnit("/StopSim/Transfer/setExEn",this);  
  ExECmd->SetGuidance("Set Energy of the Projectile excited state");
  ExECmd->SetParameterName("ExE",false);
  ExECmd->SetUnitCategory("Energy");
  ExECmd->SetRange("ExE>0.0");
  ExECmd->AvailableForStates(G4State_Idle);

  TargetZCmd = new G4UIcmdWithAnInteger("/StopSim/Transfer/targetZ", this);
  TargetZCmd->SetGuidance("Set Target nucl. Z");
  TargetZCmd->SetParameterName("tZ",false);
  TargetZCmd->SetRange("tZ>0");
  TargetZCmd->AvailableForStates(G4State_Idle);

  TargetACmd = new G4UIcmdWithAnInteger("/StopSim/Transfer/targetA", this);
  TargetACmd->SetGuidance("Set Target nucl. A");
  TargetACmd->SetParameterName("tA",false);
  TargetACmd->SetRange("tA>0");
  TargetACmd->AvailableForStates(G4State_Idle);

  RecoilZCmd = new G4UIcmdWithAnInteger("/StopSim/Transfer/recoilZ", this);
  RecoilZCmd->SetGuidance("Set Recoil nucl. Z");
  RecoilZCmd->SetParameterName("rZ",false);
  RecoilZCmd->SetRange("rZ>0");
  RecoilZCmd->AvailableForStates(G4State_Idle);

  RecoilACmd = new G4UIcmdWithAnInteger("/StopSim/Transfer/recoilA", this);
  RecoilACmd->SetGuidance("Set Recoil nucl. A");
  RecoilACmd->SetParameterName("rA",false);
  RecoilACmd->SetRange("rA>0");
  RecoilACmd->AvailableForStates(G4State_Idle);

  BeamZCmd = new G4UIcmdWithAnInteger("/StopSim/Transfer/beamZ", this);
  BeamZCmd->SetGuidance("Set Beam nucl. Z");
  BeamZCmd->SetParameterName("bZ",false);
  BeamZCmd->SetRange("bZ>0");
  BeamZCmd->AvailableForStates(G4State_Idle);

  BeamACmd = new G4UIcmdWithAnInteger("/StopSim/Transfer/beamA", this);
  BeamACmd->SetGuidance("Set Beam nucl. A");
  BeamACmd->SetParameterName("bA",false);
  BeamACmd->SetRange("bA>0");
  BeamACmd->AvailableForStates(G4State_Idle);

  EnhanceCmd = new G4UIcmdWithADouble("/StopSim/Transfer/setEnhance",this);  
  EnhanceCmd->SetGuidance("Transfer cross section will be multiplied by this factor");
  EnhanceCmd->SetParameterName("Enhance",false);
  EnhanceCmd->SetRange("Enhance>0.0");
  EnhanceCmd->AvailableForStates(G4State_Idle);

  AboveMaxCmd = new G4UIcmdWithAString("/StopSim/Transfer/aboveMaxAngle",this);
  AboveMaxCmd->SetGuidance("Cross-section above the table's last angle (needed if it is below 180 deg):");
  AboveMaxCmd->SetGuidance("  zero : no reactions there (theta_cm sampled only up to the last angle)");
  AboveMaxCmd->SetGuidance("  last : the last angle's cross-section is used up to 180 deg");
  AboveMaxCmd->SetParameterName("mode",false);
  AboveMaxCmd->SetCandidates("zero last");
  AboveMaxCmd->AvailableForStates(G4State_PreInit, G4State_Idle);

  TableAngleCmd = new G4UIcmdWithAString("/StopSim/Transfer/tableAngle",this);
  TableAngleCmd->SetGuidance("Whose CM angle the cross-section table gives:");
  TableAngleCmd->SetGuidance("  ejectile : the beam-like ejectile's (default)");
  TableAngleCmd->SetGuidance("  recoil   : the target-like recoil's; theta_ejectile = 180 deg - theta_recoil");
  TableAngleCmd->SetParameterName("particle",false);
  TableAngleCmd->SetCandidates("ejectile recoil");
  TableAngleCmd->AvailableForStates(G4State_PreInit, G4State_Idle);

  VerboseCmd = new G4UIcmdWithAnInteger("/StopSim/Transfer/verbose", this);
  VerboseCmd->SetGuidance("Set Verbose level");
  VerboseCmd->SetParameterName("verb",false);
  VerboseCmd->AvailableForStates(G4State_Idle);
  
  XSecTableCmd = new G4UIcmdWithAString("/StopSim/Transfer/setTableFile",this);
  XSecTableCmd->SetGuidance("Set File with transfer cross sections");
  XSecTableCmd->AvailableForStates(G4State_Idle); 
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

StopSimTransferMessenger::~StopSimTransferMessenger()
{
  delete TransferDir;
  delete gsECmd;
  delete ExECmd;
  delete XSecTableCmd;
  delete TargetZCmd; 
  delete TargetACmd; 
  delete RecoilZCmd; 
  delete RecoilACmd; 
  delete BeamZCmd; 
  delete BeamACmd;
  delete EnhanceCmd;
  delete AboveMaxCmd;
  delete TableAngleCmd;
  delete VerboseCmd;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void StopSimTransferMessenger::SetNewValue(G4UIcommand* command,G4String newValues)
{
  if(Transfer){  //contructor called with NULL-pointer if trs is not activated, then don't perform the following stuff
    if (command == gsECmd)
    {
      Transfer->SetgsE(gsECmd->GetNewDoubleValue(newValues));
    }
    else if (command == ExECmd)
    {
      Transfer->SetExE(ExECmd->GetNewDoubleValue(newValues));
    }
    else if (command == XSecTableCmd)
    {
      Transfer->SetXSecFile(newValues);
    }
    else if (command == TargetZCmd)
    {
      Transfer->SetTargetZ(TargetZCmd->GetNewIntValue(newValues));
    }
    else if (command == TargetACmd)
    {
      Transfer->SetTargetA(TargetACmd->GetNewIntValue(newValues));
    }
    else if (command == RecoilZCmd)
    {
      Transfer->SetRecoilZ(RecoilZCmd->GetNewIntValue(newValues));
    }
    else if (command == RecoilACmd)
    {
      Transfer->SetRecoilA(RecoilACmd->GetNewIntValue(newValues));
    }
    else if (command == BeamZCmd)
    {
      Transfer->SetBeamZ(BeamZCmd->GetNewIntValue(newValues));
    }
    else if (command == BeamACmd)
    {
      Transfer->SetBeamA(BeamACmd->GetNewIntValue(newValues));
    }
    else if (command == TableAngleCmd)
    {
      Transfer->SetTableAngle(newValues == "recoil" ? 1 : 0);
    }
    else if (command == AboveMaxCmd)
    {
      Transfer->SetAboveMaxAngle(newValues == "zero" ? 0 : 1);
    }
    else if (command == EnhanceCmd)
    {
      Transfer->SetEnhance(EnhanceCmd->GetNewDoubleValue(newValues));
    }
    else if (command == VerboseCmd)
    {
      Transfer->SetVerboseLevel(VerboseCmd->GetNewIntValue(newValues));
    }
  }
    
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......
