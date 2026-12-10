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

#ifndef StopSimCoulexMessenger_h
#define StopSimCoulexMessenger_h 1

#include "G4UImessenger.hh"
#include "globals.hh"



//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

class G4UIdirectory;
class G4UIcmdWithADoubleAndUnit;
class G4UIcmdWithADouble;
class G4UIcmdWithAString;
class G4UIcmdWithABool;
class G4InelasticCoulombScattering;
class G4UIcmdWithAnInteger;

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

class StopSimCoulexMessenger: public G4UImessenger
{
  public:

   StopSimCoulexMessenger(G4InelasticCoulombScattering* );
  ~StopSimCoulexMessenger();
  
  

   void SetNewValue(G4UIcommand* ,G4String ) override;

  private:

   G4InelasticCoulombScattering*                  coulex;
   
   G4UIdirectory*          coulexDir;
   G4UIcmdWithADoubleAndUnit* EBinCmd;
   G4UIcmdWithADouble* TargetExcitationCmd;
   G4UIcmdWithADoubleAndUnit* MaxECmd;
   G4UIcmdWithADoubleAndUnit* gsECmd;
   G4UIcmdWithADoubleAndUnit* ExECmd;  
   G4UIcmdWithADouble* J0Cmd;
   G4UIcmdWithADouble* J1Cmd;
   G4UIcmdWithAString* p0Cmd;
   G4UIcmdWithAString* p1Cmd;
   G4UIcmdWithAnInteger* LambdaCmd;   
   G4UIcmdWithADouble* M12Cmd;
   G4UIcmdWithADouble* M22Cmd;
   G4UIcmdWithADouble* EnhanceCmd;
   G4UIcmdWithADouble* maxThetaCOMCmd;
   G4UIcmdWithADouble* angleBinningCmd;
   G4UIcmdWithADouble* maxEnergyClxCmd;
   G4UIcmdWithADouble* minEnergyDweikoCmd;
   G4UIcmdWithABool* SafeCoulexClxCmd;
   G4UIcmdWithABool* SafeCoulexDweikoCmd;
   G4UIcmdWithAnInteger* VerboseCmd;
   
};

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

#endif
