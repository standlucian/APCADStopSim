#ifndef StopSimScaleNucDEDXMessenger_h
#define StopSimScaleNucDEDXMessenger_h 1

#include "globals.hh"
#include "G4UImessenger.hh"
#include "G4UIdirectory.hh"
#include "G4UIcmdWith3Vector.hh"
#include "G4UIcmdWithABool.hh"
#include "G4UIcmdWithAString.hh"


class StopSimNucStopModel;
class G4UIcmdWith3Vector;
class G4UIcmdWithABool;
class G4UIcmdWithAString;

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

class StopSimScaleNucDEDXMessenger: public G4UImessenger
{
  public:
    StopSimScaleNucDEDXMessenger(StopSimNucStopModel*);
   ~StopSimScaleNucDEDXMessenger();
    void SetNewValue(G4UIcommand*, G4String) override;
    
  private:
    G4UIdirectory*          ScaleDir;
    StopSimNucStopModel* theLossModel;
    G4UIcmdWith3Vector* AddPtCmd;
    G4UIcmdWithABool* ScaleCmd;
    G4UIcmdWithAString* ReadLossCmd;
};

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

#endif

