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

#include "StopSimHistoMessenger.hh"

#include <sstream>

#include "StopSimHisto.hh"
#include "G4UIdirectory.hh"
#include "G4UIcommand.hh"
#include "G4UIparameter.hh"
#include "G4UIcmdWithAString.hh"
#include "G4UIcmdWithADoubleAndUnit.hh"
#include "G4UIcmdWithABool.hh"
#include "G4UIcmdWithAnInteger.hh"

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

StopSimHistoMessenger::StopSimHistoMessenger(StopSimHisto* manager)
:histo (manager)
{
  histoDir = new G4UIdirectory("/StopSim/histo/");
  histoDir->SetGuidance("histograms control");

  FileNameCmd = new G4UIcmdWithAString("/StopSim/histo/fileName",this);
  FileNameCmd->SetGuidance("set name for the histograms file");
  FileNameCmd->AvailableForStates(G4State_PreInit,G4State_Idle); 
  
  tResCmd = new G4UIcmdWithADoubleAndUnit("/StopSim/histo/setTRes",this);  
  tResCmd->SetGuidance("Set time resolution of the histogram.");
  tResCmd->SetParameterName("TRes",false);
  tResCmd->SetUnitCategory("Time");
  tResCmd->SetRange("TRes>0.0");
  tResCmd->AvailableForStates(G4State_PreInit,G4State_Idle);

  RecoilTCmd = new G4UIcmdWithABool("/StopSim/histo/ForceTargetLikeExit",this);
  RecoilTCmd->SetGuidance("Demand Target-like Recoil to leave the target or not");
  RecoilTCmd->SetParameterName("ForceTargetLike",false);
  RecoilTCmd->AvailableForStates(G4State_PreInit,G4State_Idle);

  RecoilBCmd = new G4UIcmdWithABool("/StopSim/histo/ForceBeamLikeExit",this);
  RecoilBCmd->SetGuidance("Demand Beam-like Recoil to leave the target or not");
  RecoilBCmd->SetParameterName("ForceBeamLike",false);
  RecoilBCmd->AvailableForStates(G4State_PreInit,G4State_Idle);

  MinTThetaCmd = new G4UIcmdWithADoubleAndUnit("/StopSim/histo/TLikeMinTheta",this);
  MinTThetaCmd->SetGuidance("Demand Targetlike Recoil have angle theta above this value");
  MinTThetaCmd->SetParameterName("TLikeMinTheta",false);
  MinTThetaCmd->SetUnitCategory("Angle");
  MinTThetaCmd->AvailableForStates(G4State_PreInit,G4State_Idle);

  MaxTThetaCmd = new G4UIcmdWithADoubleAndUnit("/StopSim/histo/TLikeMaxTheta",this);
  MaxTThetaCmd->SetGuidance("Demand Targetlike Recoil have angle theta below this value");
  MaxTThetaCmd->SetParameterName("TLikeMaxTheta",false);
  MaxTThetaCmd->SetUnitCategory("Angle");
  MaxTThetaCmd->AvailableForStates(G4State_PreInit,G4State_Idle);

  MinBThetaCmd = new G4UIcmdWithADoubleAndUnit("/StopSim/histo/BLikeMinTheta",this);
  MinBThetaCmd->SetGuidance("Demand beamlike Recoil have angle theta above this value");
  MinBThetaCmd->SetParameterName("BLikeMinTheta",false);
  MinBThetaCmd->SetUnitCategory("Angle");
  MinBThetaCmd->AvailableForStates(G4State_PreInit,G4State_Idle);

  MaxBThetaCmd = new G4UIcmdWithADoubleAndUnit("/StopSim/histo/BLikeMaxTheta",this);
  MaxBThetaCmd->SetGuidance("Demand beamlike Recoil have angle theta below this value");
  MaxBThetaCmd->SetParameterName("BLikeMaxTheta",false);
  MaxBThetaCmd->SetUnitCategory("Angle");
  MaxBThetaCmd->AvailableForStates(G4State_PreInit,G4State_Idle);

  Kill2Cmd = new G4UIcmdWithABool("/StopSim/histo/KillInLayer2",this);
  Kill2Cmd->SetGuidance("Kill Tracks if they reach target layer 2 without having done coulex yet");
  Kill2Cmd->SetParameterName("KillIn2",false);
  Kill2Cmd->AvailableForStates(G4State_PreInit,G4State_Idle);
  
  Kill3Cmd = new G4UIcmdWithABool("/StopSim/histo/KillInLayer3",this);
  Kill3Cmd->SetGuidance("Kill Tracks if they reach target layer 3 without having done coulex yet");
  Kill3Cmd->SetParameterName("KillIn3",false);
  Kill3Cmd->AvailableForStates(G4State_PreInit,G4State_Idle);
  
  ForceExcCmd = new G4UIcmdWithABool("/StopSim/histo/ForceExcitation",this);
  ForceExcCmd->SetGuidance("Write out only tracks of excited ions");
  ForceExcCmd->SetParameterName("ForceExc",false);
  ForceExcCmd->AvailableForStates(G4State_PreInit,G4State_Idle);
  
  TrackBLikeCmd = new G4UIcmdWithABool("/StopSim/histo/TrackBeamLike",this);
  TrackBLikeCmd->SetGuidance("track beam-like ions");
  TrackBLikeCmd->SetParameterName("TrackBeamLike",false);
  TrackBLikeCmd->AvailableForStates(G4State_PreInit,G4State_Idle);
  
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

StopSimHistoMessenger::~StopSimHistoMessenger()
{
  delete histoDir;
  delete FileNameCmd;
  delete tResCmd;
  delete RecoilTCmd;
  delete RecoilBCmd;
  delete Kill2Cmd;
  delete Kill3Cmd;
  delete ForceExcCmd;
  delete MaxTThetaCmd;
  delete MinTThetaCmd;
  delete MaxBThetaCmd;
  delete MinBThetaCmd;
  delete TrackBLikeCmd;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void StopSimHistoMessenger::SetNewValue(G4UIcommand* command,G4String newValues)
{
  if (command == FileNameCmd){
    histo->setFileName(newValues);
  }
  if (command == tResCmd)
    {
    histo->setTimeRes(tResCmd->GetNewDoubleValue(newValues));
    }

  if (command == RecoilTCmd)
    {
    histo->setForceTargetLike(RecoilTCmd->GetNewBoolValue(newValues));
    }

  if (command == RecoilBCmd)
    {
    histo->setForceBeamLike(RecoilBCmd->GetNewBoolValue(newValues));
    }
    
  if (command == Kill2Cmd)
    {
    histo->setKillIn2(Kill2Cmd->GetNewBoolValue(newValues));
    }

  if (command == Kill3Cmd)
    {
    histo->setKillIn3(Kill3Cmd->GetNewBoolValue(newValues));
    }
  if (command == ForceExcCmd)
    {
    histo->setForceExc(ForceExcCmd->GetNewBoolValue(newValues));
    }
  if (command == MaxTThetaCmd)
    {
    histo->setMaxTTheta(MaxTThetaCmd->GetNewDoubleValue(newValues));
    }
  if (command == MinTThetaCmd)
    {
    histo->setMinTTheta(MinTThetaCmd->GetNewDoubleValue(newValues));
    }
  if (command == MaxBThetaCmd)
    {
    histo->setMaxBTheta(MaxBThetaCmd->GetNewDoubleValue(newValues));
    }
  if (command == MinBThetaCmd)
    {
    histo->setMinBTheta(MinBThetaCmd->GetNewDoubleValue(newValues));
    }
  if (command == TrackBLikeCmd)
    {
    histo->setTrackBeamlike(TrackBLikeCmd->GetNewBoolValue(newValues));
    }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......
