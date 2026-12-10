#include "StopSimScaleElDEDXMessenger.hh"
#include "StopSimElStopModel.hh"

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

StopSimScaleElDEDXMessenger::StopSimScaleElDEDXMessenger(StopSimElStopModel* aStopModel)
:theStopModel(aStopModel)
{ 
  ScaleDir = new G4UIdirectory("/StopSim/ScaleElDEDX/");
  ScaleDir->SetGuidance("scale the ion electronic stopping power.");
  
  AddPtCmd = new G4UIcmdWith3Vector("/StopSim/ScaleElDEDX/AddPoint", this);
  AddPtCmd->SetGuidance("Add Point for electronic De/Dx rescaling - linear interpolation between the points will be applied");
  AddPtCmd->SetParameterName("beta","factor"," ",true);
  AddPtCmd->SetRange("beta>=0 && factor >= 0");
  AddPtCmd->AvailableForStates(G4State_Idle);
  
  ScaleCmd = new G4UIcmdWithABool("/StopSim/ScaleElDEDX/Scale", this);
  ScaleCmd->SetGuidance("Switch Scaling of electronic Stopping power On/Off");
  ScaleCmd->SetParameterName("switchScaling", false);
  ScaleCmd->AvailableForStates(G4State_Idle);
  
  ReadLossCmd = new G4UIcmdWithAString("/StopSim/ScaleElDEDX/ReadTable", this);
  ReadLossCmd->SetGuidance("Read Table with energy loss data for one Ion/Material couple");
  ReadLossCmd->SetParameterName("switchScaling", false);
  ReadLossCmd->AvailableForStates(G4State_Idle);
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

StopSimScaleElDEDXMessenger::~StopSimScaleElDEDXMessenger()
{
  delete AddPtCmd;
  delete ScaleCmd;
  delete ScaleDir;
  delete ReadLossCmd;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void StopSimScaleElDEDXMessenger::SetNewValue(G4UIcommand* command,G4String newValue)
{ 
   if( command == AddPtCmd )
    { theStopModel->AddScalePoint(AddPtCmd->GetNew3VectorValue(newValue));}
   else if( command == ScaleCmd )
    { theStopModel->Scaling(ScaleCmd->GetNewBoolValue(newValue));}
   else if( command == ReadLossCmd )
    { theStopModel->ReadTable(newValue);}
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......
