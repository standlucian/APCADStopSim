#ifndef StopSimScaleElDEDXMessenger_h
#define StopSimScaleElDEDXMessenger_h 1

#include "globals.hh"
#include "G4UImessenger.hh"
#include "G4UIdirectory.hh"
#include "G4UIcmdWith3Vector.hh"
#include "G4UIcmdWithABool.hh"
#include "G4UIcmdWithAString.hh"

class StopSimElStopModel;
class G4UIcmdWith3Vector;
class G4UIcmdWithABool;
class G4UIcmdWithAString;

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

class StopSimScaleElDEDXMessenger: public G4UImessenger
{
  public:
    StopSimScaleElDEDXMessenger(StopSimElStopModel*);
   ~StopSimScaleElDEDXMessenger();
    void SetNewValue(G4UIcommand*, G4String) override;
    
  private:
    G4UIdirectory*          ScaleDir;
    StopSimElStopModel* theStopModel;
    
    G4UIcmdWith3Vector* AddPtCmd;
    G4UIcmdWithABool* ScaleCmd;
    G4UIcmdWithAString* ReadLossCmd;
};

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

#endif

