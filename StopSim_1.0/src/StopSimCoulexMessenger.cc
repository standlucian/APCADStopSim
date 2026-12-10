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

#include "StopSimCoulexMessenger.hh"

#include "G4InelasticCoulombScattering.hh"

#include <sstream>

#include "G4UIdirectory.hh"
#include "G4UIcommand.hh"
#include "G4UIparameter.hh"
#include "G4UIcmdWithADoubleAndUnit.hh"
#include "G4UIcmdWithADouble.hh"
#include "G4UIcmdWithABool.hh"
#include "G4UIcmdWithAnInteger.hh"
#include "G4UIcmdWithAString.hh"

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

StopSimCoulexMessenger::StopSimCoulexMessenger(G4InelasticCoulombScattering* clx)
:coulex (clx)
{
  coulexDir = new G4UIdirectory("/coulex/");
  coulexDir->SetGuidance("Coulex Cross section calculation control");

  EBinCmd = new G4UIcmdWithADoubleAndUnit("/StopSim/coulex/setEBinWidth",this);  
  EBinCmd->SetGuidance("Set Energy Bin width for Coulex cross section tables");
  EBinCmd->SetParameterName("EBin",false);
  EBinCmd->SetUnitCategory("Energy");
  EBinCmd->SetRange("EBin>0.0");
  EBinCmd->AvailableForStates(G4State_Idle);
  
  TargetExcitationCmd = new G4UIcmdWithADouble("/StopSim/coulex/TargetExcitation",this);
  TargetExcitationCmd->SetGuidance("Decide between target or projectile excitation");
  TargetExcitationCmd->SetParameterName("TargetExcitation",false);

  MaxECmd = new G4UIcmdWithADoubleAndUnit("/StopSim/coulex/MaxE",this);  
  MaxECmd->SetGuidance("Maximum Energy of the Coulex cross section tables");
  MaxECmd->SetParameterName("MaxE",false);
  MaxECmd->SetRange("MaxE>0.0");
  MaxECmd->AvailableForStates(G4State_Idle);
  
  gsECmd = new G4UIcmdWithADoubleAndUnit("/StopSim/coulex/setGsEn",this);  
  gsECmd->SetGuidance("Set Energy of the Projectile ground state");
  gsECmd->SetParameterName("gsE",false);
  gsECmd->SetUnitCategory("Energy");
  gsECmd->SetRange("gsE>=0.0");
  gsECmd->AvailableForStates(G4State_Idle);
  
  ExECmd = new G4UIcmdWithADoubleAndUnit("/StopSim/coulex/setExEn",this);  
  ExECmd->SetGuidance("Set Energy of the Projectile excited state");
  ExECmd->SetParameterName("ExE",false);
  ExECmd->SetUnitCategory("Energy");
  ExECmd->SetRange("ExE>0.0");
  ExECmd->AvailableForStates(G4State_Idle);
  
  J0Cmd = new G4UIcmdWithADouble("/StopSim/coulex/setJ0",this);  
  J0Cmd->SetGuidance("Set Spin of the Projectile ground state");
  J0Cmd->SetParameterName("J0",false);
  J0Cmd->SetRange("J0>=0.0 && J0<=7");
  J0Cmd->AvailableForStates(G4State_Idle);

  J1Cmd = new G4UIcmdWithADouble("/StopSim/coulex/setJ1",this);  
  J1Cmd->SetGuidance("Set Spin of the Projectile excited state");
  J1Cmd->SetParameterName("J1",false);
  J1Cmd->SetRange("J1>=0.0");
  J1Cmd->AvailableForStates(G4State_Idle);
  
  p0Cmd = new G4UIcmdWithAString("/StopSim/coulex/setP0",this);
  p0Cmd->SetGuidance("Set Parity of the Projectile ground state (+/-)");
  p0Cmd->AvailableForStates(G4State_Idle); 
  
  p1Cmd = new G4UIcmdWithAString("/StopSim/coulex/setP1",this);
  p1Cmd->SetGuidance("Set Parity of the Projectile ground state (+/-)");
  p1Cmd->AvailableForStates(G4State_Idle); 
  
  LambdaCmd = new G4UIcmdWithAnInteger("/StopSim/coulex/setLambda", this);
  LambdaCmd->SetGuidance("Set multipolarity of the exciting transition");
  LambdaCmd->SetParameterName("lambda",false);
  LambdaCmd->AvailableForStates(G4State_Idle);
  
  M12Cmd = new G4UIcmdWithADouble("/StopSim/coulex/setM12",this);  
  M12Cmd->SetGuidance("Set reduced tranisition Matrix Element");
  M12Cmd->SetParameterName("J1",false);
  M12Cmd->SetRange("J1>=0.0");
  M12Cmd->AvailableForStates(G4State_Idle);
  
  M22Cmd = new G4UIcmdWithADouble("/StopSim/coulex/setM22",this);  
  M22Cmd->SetGuidance("Set reduced diagonal Matrix Element of the excited projectile state");
  M22Cmd->SetParameterName("J1",false);
  M22Cmd->SetRange("J1>=0.0");
  M22Cmd->AvailableForStates(G4State_Idle);

  EnhanceCmd = new G4UIcmdWithADouble("/StopSim/coulex/setEnhance",this);  
  EnhanceCmd->SetGuidance("Coulex cross section will be multiplied by this factor");
  EnhanceCmd->SetParameterName("Enhance",false);
  EnhanceCmd->SetRange("Enhance>0.0");
  EnhanceCmd->AvailableForStates(G4State_Idle);
  
  maxThetaCOMCmd = new G4UIcmdWithADouble("/StopSim/coulex/maxThetaCOM",this);  
  maxThetaCOMCmd->SetGuidance("Set max. scattering angle used by DWEIKO in deg and COM");
  maxThetaCOMCmd->SetParameterName("maxThetaCOM",false);
  maxThetaCOMCmd->SetRange("maxThetaCOM>0.0");
  maxThetaCOMCmd->AvailableForStates(G4State_Idle);  
  
  maxEnergyClxCmd = new G4UIcmdWithADouble("/StopSim/coulex/maxEnergyClx",this);  
  maxEnergyClxCmd->SetGuidance("Set max. energy of CLX");
  maxEnergyClxCmd->SetParameterName("maxEnergyClx",false);
  maxEnergyClxCmd->SetRange("maxEnergyClx>=0.0");
  maxEnergyClxCmd->AvailableForStates(G4State_Idle); 
  
  minEnergyDweikoCmd = new G4UIcmdWithADouble("/StopSim/coulex/minEnergyDweiko",this);  
  minEnergyDweikoCmd->SetGuidance("Set min. energy of DWEIKO");
  minEnergyDweikoCmd->SetParameterName("minEnergyDweiko",false);
  minEnergyDweikoCmd->SetRange("minEnergyDweiko>=0.0");
  minEnergyDweikoCmd->AvailableForStates(G4State_Idle);
  
  SafeCoulexClxCmd = new G4UIcmdWithABool("/StopSim/coulex/SafeCoulexClx",this);
  SafeCoulexClxCmd->SetGuidance("Use theta for safe coulex by CLX.");
  SafeCoulexClxCmd->SetParameterName("SafeCoulexClx",false);
  SafeCoulexClxCmd->AvailableForStates(G4State_PreInit,G4State_Idle);
  
  SafeCoulexDweikoCmd = new G4UIcmdWithABool("/StopSim/coulex/SafeCoulexDweiko",this);
  SafeCoulexDweikoCmd->SetGuidance("Use theta for safe coulex by DWEIKO.");
  SafeCoulexDweikoCmd->SetParameterName("SafeCoulexDweiko",false);
  SafeCoulexDweikoCmd->AvailableForStates(G4State_PreInit,G4State_Idle);
  
  angleBinningCmd = new G4UIcmdWithADouble("/StopSim/coulex/angleBinning",this);  
  angleBinningCmd->SetGuidance("Set angle binning for simulations");
  angleBinningCmd->SetParameterName("angleBinning",false);
  angleBinningCmd->SetRange("angleBinning>0.0");
  angleBinningCmd->AvailableForStates(G4State_Idle);

  VerboseCmd = new G4UIcmdWithAnInteger("/StopSim/coulex/verbose", this);
  VerboseCmd->SetGuidance("Set Verbose level");
  VerboseCmd->SetParameterName("verb",false);
  VerboseCmd->AvailableForStates(G4State_Idle);
 
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

StopSimCoulexMessenger::~StopSimCoulexMessenger()
{
  delete coulexDir;
  delete EBinCmd;
  delete TargetExcitationCmd;
  delete MaxECmd;
  delete gsECmd;
  delete ExECmd;
  delete J0Cmd;
  delete J1Cmd;
  delete p0Cmd;
  delete p1Cmd;
  delete LambdaCmd;
  delete M12Cmd;
  delete M22Cmd;
  delete EnhanceCmd;
  delete maxThetaCOMCmd;
  delete maxEnergyClxCmd;
  delete SafeCoulexClxCmd;
  delete SafeCoulexDweikoCmd;
  delete minEnergyDweikoCmd;
  delete angleBinningCmd;
  delete VerboseCmd;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void StopSimCoulexMessenger::SetNewValue(G4UIcommand* command,G4String newValues)
{
  if(coulex){  //contructor called with NULL-pointer if clx is not activated, then don't perform the following stuff
   if (command == EBinCmd)
    {
     G4cout << "Coulex XSec Energy Bin width = " << EBinCmd->GetNewDoubleValue(newValues)/MeV << "MeV" << G4endl;
     coulex->SetBinWidth(EBinCmd->GetNewDoubleValue(newValues));
    }
    else if (command == MaxECmd)
    {
      coulex->SetMaxE(MaxECmd->GetNewDoubleValue(newValues));
    }
    else if (command == TargetExcitationCmd)
    {
      coulex->SetTargetExcitation(TargetExcitationCmd->GetNewDoubleValue(newValues));
    }
    else if (command == gsECmd)
    {
      coulex->SetgsE(gsECmd->GetNewDoubleValue(newValues));
    }
    else if (command == ExECmd)
    {
      coulex->SetExE(ExECmd->GetNewDoubleValue(newValues));
    }
    else if (command == J0Cmd)
    {
      coulex->SetJ0(J0Cmd->GetNewDoubleValue(newValues));
    }
    else if (command == J1Cmd)
    {
      coulex->SetJ1(J1Cmd->GetNewDoubleValue(newValues));
    }
    else if (command == p0Cmd)
    {
      if(newValues=='+') coulex->Setp0(1);
      else if(newValues=='-') coulex->Setp0(-1);
      else{
	G4cout << "Invalid parity for Ground state! choose from '+' or '-'. Assuming positive parity now." << G4endl;
	coulex->Setp0(1);
      }
    }
    else if (command == p1Cmd)
    {
      if(newValues=='+') coulex->Setp1(1);
      else if(newValues=='-') coulex->Setp1(-1);
      else{
	G4cout << "Invalid parity for Excited state! choose from '+' or '-'. Assuming positive parity now." << G4endl;
	coulex->Setp1(1);
      }
    }
    else if (command == LambdaCmd)
    {
      coulex->SetLambda(VerboseCmd->GetNewIntValue(newValues));
    }
    else if (command == M12Cmd)
    {
      coulex->SetM12(M12Cmd->GetNewDoubleValue(newValues));
    }
    else if (command == M22Cmd)
    {
      coulex->SetM22(M22Cmd->GetNewDoubleValue(newValues));
    }
    else if (command == EnhanceCmd)
    {
      coulex->SetEnhance(EnhanceCmd->GetNewDoubleValue(newValues));
    }
    else if (command == maxThetaCOMCmd)
    {
      coulex->SetmaxThetaCOM(maxThetaCOMCmd->GetNewDoubleValue(newValues));
    }
    else if (command == angleBinningCmd)
    {
      coulex->SetangleBinning(angleBinningCmd->GetNewDoubleValue(newValues));
    }
    else if (command == VerboseCmd)
    {
      coulex->SetVerboseLevel(VerboseCmd->GetNewIntValue(newValues));
    }
    else if (command == maxEnergyClxCmd)
    {
      coulex->SetmaxEnergyClx(maxEnergyClxCmd->GetNewDoubleValue(newValues));
    }
    else if (command == minEnergyDweikoCmd)
    {
      coulex->SetminEnergyDweiko(minEnergyDweikoCmd->GetNewDoubleValue(newValues));
    }
    else if (command == SafeCoulexClxCmd)
    {
    coulex->SetSafeCoulexClx(SafeCoulexClxCmd->GetNewBoolValue(newValues));
    }
    else if (command == SafeCoulexDweikoCmd)
    {
    coulex->SetSafeCoulexDweiko(SafeCoulexDweikoCmd->GetNewBoolValue(newValues));
    }
  }
    
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......
