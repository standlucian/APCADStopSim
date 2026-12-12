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
#ifndef StopSimMaterial_HH
#define StopSimMaterial_HH 1

#include "G4Material.hh"
#include "G4SystemOfUnits.hh"
#include "globals.hh"
#include "G4UnitsTable.hh"
#include "G4ios.hh"
#include "G4NistManager.hh"

#include <vector>
#include <iomanip> 

#include "StopSimMaterialMessenger.hh"
 

class StopSimMaterial
{
public:

  StopSimMaterial ();
  ~StopSimMaterial ();

public:

  // false if the material could not be made (bad formula, state, ...);
  // a name that already exists is only a warning (the old definition is kept)
  G4bool AddMaterial (G4String, G4String, G4double, G4String, 
		     G4double tem = CLHEP::STP_Temperature, 
		     G4double pres = CLHEP::STP_Pressure);
  // checks a formula like "H2-O" or "N0.78-O0.22" before anything is built
  G4bool CheckFormula (const G4String& formula, G4String& why) const;
  G4Material* GetMaterial (G4int i)  {return Material[i];};
  G4Material* GetMaterial (G4String name)
    {return G4Material::GetMaterial(name);} ;
  G4int GetMaterialIndex (G4String);
  G4int GetNbOfMaterial () {return Material.size();};
 
  void  ListMaterial();

private:

  StopSimMaterialMessenger         *materialMessenger;

  std::vector<G4Material*>   Material;
  std::vector<G4Element*>    Element;
  std::vector<G4Isotope*>    Isotope;

private:
  static const G4String        ELU[110];
  static const G4String        ELL[110];
  static const G4String        EUU[110];
  static const G4double        A[110];
       
};
////////////////////////////////////////////////////////////////////////////////
#endif
