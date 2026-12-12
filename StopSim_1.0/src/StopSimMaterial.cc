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

#include "StopSimMaterial.hh"
#include "StopSimMaterialData.hh"
#include <sstream>
#include <cmath>
#include <cstdlib>

StopSimMaterial::StopSimMaterial ()
{
  Material.clear();
  Element.clear();
  Isotope.clear();
  // some default materials defined here

    // vacuum
    G4double  density    = CLHEP::universe_mean_density;    //from PhysicalConstants.h
    G4double pressure    = 3.e-18*pascal;
    G4double temperature = 2.73*kelvin;
    AddMaterial("Vacuum", "H", density,"gas",temperature,pressure);
    // air
    density   = 1.290*mg/cm3;
    AddMaterial("Air", "N0.78-O0.22", density, "gas");

    // aluminium
    density=2.699*g/cm3 ;   // Geant4 NIST
    AddMaterial ("Aluminium", "Al", density,"");
    
     //silicon
    density=2.33*g/cm3 ;    // Geant4 NIST
    AddMaterial ("Silicon", "Si", density,"");

   //Gold enriched with 3He
   //example for material definition from isotopes, by relative abundance
   G4Isotope* He3iso = new G4Isotope("He3", 2, 3, 3.016*g/mole);
   G4Element* elHe3  = new G4Element("Helium3", "He3", 1);
   elHe3->AddIsotope(He3iso, 100.*perCent);

   G4NistManager* nist = G4NistManager::Instance();   
   G4Element* elAu = nist->FindOrBuildElement("Au", true);

   density=19.395*g/cm3;

   G4Material* EnrGold = new G4Material("HeGold", density, 2);
   EnrGold->AddElement (elHe3 , 0.3853*perCent);
   EnrGold->AddElement (elAu , 99.6147*perCent);
   
   Material.push_back(EnrGold);

  // create commands for interactive definition of the geometry 
  materialMessenger = new StopSimMaterialMessenger(this);
  
}
////////////////////////////////////////////////////////////////////////////////
//
StopSimMaterial::~StopSimMaterial ()
{
  delete materialMessenger;
}
////////////////////////////////////////////////////////////////////////////////
//
G4bool StopSimMaterial::CheckFormula (const G4String& formula, G4String& why) const
{
  // Mirrors the parsing in AddMaterial, so that a bad formula is refused
  // before a half-built G4Material ends up in the material table.
  std::vector<std::string> tokens;
  std::string f = formula;
  size_t start = 0;
  while (start <= f.size()) {
    size_t end = f.find('-', start);
    if (end == std::string::npos) end = f.size();
    if (end > start) tokens.push_back(f.substr(start, end-start));
    start = end + 1;
  }
  if (tokens.empty()) { why = "empty formula"; return false; }

  G4int nCounts = 0, nFractions = 0;
  G4double fractionSum = 0.;
  for (size_t t = 0; t < tokens.size(); t++) {
    const std::string& s = tokens[t];
    size_t ll = s.find("("), lr = s.find(")");
    std::string element;
    if (ll == lr) {
      size_t id = s.find_first_of("0123456789");
      element = s.substr(0, id);
      if (id != std::string::npos) {
        std::string amount = s.substr(id);
        if (atoi(amount.c_str()) >= 1) nCounts++;
        else {
          G4double frac = atof(amount.c_str());
          if (!(frac > 0.)) { why = "bad amount in '" + s + "'"; return false; }
          nFractions++;
          fractionSum += frac;
        }
      } else nCounts++;
      if (element.length() == 1) element.insert(0, " ");
      G4bool found = false;
      for (G4int i = 0; i < 109; i++) if (element == ELU[i]) { found = true; break; }
      if (!found) { why = "unknown element in '" + s + "' (symbols are case sensitive, e.g. Cu)"; return false; }
    } else {
      element = s.substr(0, ll);
      if (element.length() == 1) element.insert(0, " ");
      G4bool found = false;
      for (G4int i = 0; i < 110 && !found; i++)
        if (element == ELU[i] || element == ELL[i] || element == EUU[i]) found = true;
      if (!found) { why = "unknown element in '" + s + "'"; return false; }
      nCounts++;
    }
  }
  if (nCounts > 0 && nFractions > 0) {
    why = "mixes atom counts and mass fractions";
    return false;
  }
  if (nFractions > 0 && std::fabs(fractionSum - 1.) > 0.001) {
    std::ostringstream os;
    os << "mass fractions add up to " << fractionSum << ", not 1";
    why = os.str();
    return false;
  }
  return true;
}
////////////////////////////////////////////////////////////////////////////////
//
G4bool StopSimMaterial::AddMaterial (G4String name, G4String formula, G4double density,
			      G4String state, G4double tem, G4double pres)
{
  size_t i;
  for (i = 0; i<Material.size(); i++) {
    if (Material[i]->GetName() == name) {
      G4cerr <<" AddMaterial : material " <<name
             <<" already exists; the new definition is ignored." <<G4endl;
      return true;
    }
  }
  if (!(density > 0.)) {
    G4cerr <<" AddMaterial : material " <<name <<": density must be > 0." <<G4endl;
    return false;
  }
  G4String why;
  if (!CheckFormula(formula, why)) {
    G4cerr <<" AddMaterial : material " <<name <<", formula '" <<formula
           <<"': " <<why <<"." <<G4endl;
    return false;
  }
  if (state != "" && state != "solid" && state != "gas") {
    G4cerr <<" AddMaterial : material " <<name <<": state must be 'solid' or 'gas', not '"
           <<state <<"'." <<G4endl;
    return false;
  }
  
  char *tokenPtr1 = NULL;
  char *sname     = NULL;
  G4String s, s1("0123456789");
  G4String element;
  G4int ncomponents, natoms;
  G4double fatoms = 0.;
  size_t ls, id=0, ll, lr;
  ncomponents = 0;

  sname       = new char[strlen(formula)+1];
  strcpy(sname,formula);
  tokenPtr1 = strtok(sname,"-");

  while (tokenPtr1 != NULL) {
    ncomponents++;
    tokenPtr1 = strtok( NULL, "-");
  }
  delete[] sname;

  
  G4Material* aMaterial = 0;
 
  if (state == "") {
    aMaterial = new G4Material(name, density, ncomponents);
  } else if (state == "solid" && tem > 0.) {
    aMaterial = new G4Material(name, density, ncomponents, 
					   kStateSolid, tem );
  } else if (state == "gas" && pres > 0.) {
    aMaterial = new G4Material(name, density, ncomponents, 
					   kStateGas, tem, pres );
  }
  if (aMaterial == 0) {
    G4cerr <<" AddMaterial : Name " <<name <<": a "<<state<<" needs a positive "
           <<(state == "gas" ? "pressure" : "temperature") <<"." <<G4endl;
    G4cerr <<"--> Command failed." <<G4endl;
    return false;
  }

  sname=new char[strlen(formula)+1];
  strcpy(sname,formula);
  tokenPtr1 = strtok(sname,"-");

  while (tokenPtr1 != NULL) {
    s       = G4String(tokenPtr1);
    ls      = s.length();
    ll      = s.find("(");
    lr      = s.find(")");
    if (ll == lr) {
      id = s.find_first_of(s1);
      element = s.substr(0,id);
  
     
     if (element.length() == 1) element.insert(0," ");

      if (id == std::string::npos) {
        natoms = 1;
      } else {
        natoms = atoi((s.substr(id,ls-id)).c_str());
      }
      if (natoms < 1) fatoms = atof((s.substr(id,ls-id)).c_str());
    } else {
      element = s.substr(0,ll);
      if (element.length() == 1) element.insert(0," ");
      for (i = 0; i<110; i++) {
        if (element == ELU[i]) break;
      }
      if (i == 110) {
        for (i = 0; i<110; i++) {
          if (element == ELL[i]) break;
        }
        if (i == 110) {
          for (i = 0; i<110; i++) {
            if (element == EUU[i]) break;
          }
        }
      }
      if (i == 110) {
        G4cerr <<"AddMaterial : Invalid element in material formula."
               <<element <<G4endl;
        G4cerr <<"--> Command rejected." <<G4endl;
        return false;   // cannot happen: CheckFormula refused it above
      }

      element     = ELU[i];
      if (lr == std::string::npos ) {
        natoms = 1;
      } else {
        natoms = atoi((s.substr(lr+1,ls-lr)).c_str());
      }  
      if (natoms < 1)  fatoms = atof((s.substr(id,ls-id)).c_str());
      if (fatoms == 0.) natoms = 1;
    }
    if ( G4Element::GetElement(element,false) == NULL) {
      G4NistManager* nist = G4NistManager::Instance();
      nist->SetVerbose(4);

      if(element.substr(0,1)==" ") element=element.substr(1,2);
      
      G4Element* aElement = nist->FindOrBuildElement(element, true);
      if (natoms>0) { 
	  aMaterial->AddElement(aElement, natoms);
      } else {
	  aMaterial->AddElement(aElement, fatoms);
      }
      Element.push_back(aElement);
      } else {
	if (natoms>0) { 
	  aMaterial->AddElement( G4Element::GetElement(element,false) , natoms);
	} else {
	  aMaterial->AddElement( G4Element::GetElement(element,false) , fatoms);
	} 
      }
    tokenPtr1 = strtok( NULL, "-");
  }

  delete[] sname;
  
  Material.push_back(aMaterial);
  return true;
  //G4cout <<" Material:" <<name <<" with formula: " <<formula <<" added! "
  //       <<G4endl;
}
////////////////////////////////////////////////////////////////////////////////
//
G4int StopSimMaterial::GetMaterialIndex (G4String name)
{
  size_t i ;
  for (i = 0; i < Material.size(); i++) {
    if (Material[i]->GetName() == name) break;
  }
  G4int k = G4int(i);
  if (i == Material.size()) k = -1;
  return k;
}
////////////////////////////////////////////////////////////////////////////////
//
void StopSimMaterial::ListMaterial ()
{
  G4cout <<" There are" <<std::setw(3) <<Material.size()
         <<" materials defined."  <<G4endl;
  for (size_t i = 0; i< Material.size(); i++) 
    G4cout <<"     Material Index " <<std::setw(3) <<i+1 <<" "
           <<std::setw(14) <<Material[i]->GetName()
           <<"  density: " <<std::setw(6) <<std::setprecision(3)
           <<G4BestUnit(Material[i]->GetDensity(),"Volumic Mass") <<G4endl;
  G4cout <<G4endl;
  
}
////////////////////////////////////////////////////////////////////////////////
