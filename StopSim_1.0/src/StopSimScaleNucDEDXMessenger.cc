#include "StopSimScaleNucDEDXMessenger.hh"
#include "StopSimNucStopModel.hh"

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

StopSimScaleNucDEDXMessenger::StopSimScaleNucDEDXMessenger(StopSimNucStopModel* aLossModel)
:theLossModel(aLossModel)
{   
  ScaleDir = new G4UIdirectory("/StopSim/ScaleNucDEDX/");
  ScaleDir->SetGuidance("scale the ion nuclear stopping power.");
  
  AddPtCmd = new G4UIcmdWith3Vector("/StopSim/ScaleNucDEDX/AddPoint", this);
  AddPtCmd->SetGuidance("Add Point for nuclear De/Dx rescaling - linear interpolation between the points will be applied");
  AddPtCmd->SetParameterName("beta","factor"," ",true);
  AddPtCmd->SetRange("beta>=0 && factor >= 0");
  AddPtCmd->AvailableForStates(G4State_Idle);
  
  ScaleCmd = new G4UIcmdWithABool("/StopSim/ScaleNucDEDX/Scale", this);
  ScaleCmd->SetGuidance("Switch Scaling of nuclear Stopping power On/Off");
  ScaleCmd->SetParameterName("switchScaling", false);
  ScaleCmd->AvailableForStates(G4State_Idle);
  
  ReadLossCmd = new G4UIcmdWithAString("/StopSim/ScaleNucDEDX/ReadTable", this);
  ReadLossCmd->SetGuidance("Read Table with energy loss data for one Ion/Material couple");
  ReadLossCmd->SetParameterName("switchScaling", false);
  ReadLossCmd->AvailableForStates(G4State_Idle);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

StopSimScaleNucDEDXMessenger::~StopSimScaleNucDEDXMessenger()
{
  delete AddPtCmd;
  delete ScaleCmd;
  delete ScaleDir;
  delete ReadLossCmd;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void StopSimScaleNucDEDXMessenger::SetNewValue(G4UIcommand* command,G4String newValue)
{ 
   if( command == AddPtCmd )
    { theLossModel->AddScalePoint(AddPtCmd->GetNew3VectorValue(newValue));}
   else if( command == ScaleCmd )
    { theLossModel->Scaling(ScaleCmd->GetNewBoolValue(newValue));}
   else if( command == ReadLossCmd )
    { theLossModel->ReadTable(newValue);}
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......
