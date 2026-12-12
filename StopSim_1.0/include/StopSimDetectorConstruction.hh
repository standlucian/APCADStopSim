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
#ifndef StopSimDetectorConstruction_h
#define StopSimDetectorConstruction_h 1

#include "globals.hh"
#include "G4VUserDetectorConstruction.hh"
#include "StopSimHisto.hh"

class G4Tubs;
class G4Box;
class G4LogicalVolume;
class G4VPhysicalVolume;
class G4Material;
class G4Region;
class StopSimTargetMessenger;
class StopSimMaterial;

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

class StopSimDetectorConstruction : public G4VUserDetectorConstruction
{
  public:
  
     StopSimDetectorConstruction();
    ~StopSimDetectorConstruction();

  public:
  
     G4VPhysicalVolume* Construct() override;
     
     G4double GetTargetFullLength()  {return fTargetFullLength;};
     G4double GetWorldFullLength()   {return fWorldLength;}; 
     G4double GetTargetSize()  {return fTargetSize;};
     G4double GetWorldSize()   {return fWorldSize;}; 
     
     G4int GetLayerNumber()   {return layer;};
     G4Material* GetMaterial1() {return TargetMater1;};
     G4Material* GetMaterial2() {return TargetMater2;};
     G4Material* GetMaterial3() {return TargetMater3;};
     G4Material* GetMaterial4() {return TargetMater4;};
     G4Material* GetMaterial5() {return TargetMater5;};
     G4Material* GetMaterial(int i){if(i==1) return TargetMater1;
                                    else if(i==2) return TargetMater2;
                                    else if(i==3) return TargetMater3;
                                    else if(i==4) return TargetMater4;
                                    else if(i==5) return TargetMater5;
                                    else return NULL;};
     
     G4bool setTargMat(G4String, G4int);   // false: no material of that name

     void setTargetSize (G4double value) { fTargetSize = value; };
     void setTarg1Thick(G4double value){ fTargetLength1 = value; };
     void setTarg2Thick(G4double value){ fTargetLength2 = value; };
     void setTarg3Thick(G4double value){ fTargetLength3 = value; };
     void setTarg4Thick(G4double value){ fTargetLength4 = value; };
     void setTarg5Thick(G4double value){ fTargetLength5 = value; };
     void setTargetRotationY(G4double value){ fTargetRotY = value;};
     void setLayerNumber(G4int value){ layer = value;};
     
     void DefineMaterials();
     
     void setCenterTarget(G4bool center){ CenterTarget=center;};
     
     
  private: 

     G4Box*            solidWorld;    // pointer to the solid envelope 
     G4LogicalVolume*   logicWorld;    // pointer to the logical envelope
     G4VPhysicalVolume* physiWorld;    // pointer to the physical envelope

     G4Box*            solidTarget1;   // pointer to the solid Target
     G4LogicalVolume*   logicTarget1;   // pointer to the logical Target
     G4VPhysicalVolume* physiTarget1;   // pointer to the physical Target
               
     G4Box*            solidTarget2;   // pointer to the solid Target
     G4LogicalVolume*   logicTarget2;   // pointer to the logical Target
     G4VPhysicalVolume* physiTarget2;   // pointer to the physical Target
               
     G4Box*            solidTarget3;   // pointer to the solid Target
     G4LogicalVolume*   logicTarget3;   // pointer to the logical Target
     G4VPhysicalVolume* physiTarget3;   // pointer to the physical Target
     
     G4Box*            solidTarget4;   // pointer to the solid Target
     G4LogicalVolume*   logicTarget4;   // pointer to the logical Target
     G4VPhysicalVolume* physiTarget4;   // pointer to the physical Target
     
     G4Box*            solidTarget5;   // pointer to the solid Target
     G4LogicalVolume*   logicTarget5;   // pointer to the logical Target
     G4VPhysicalVolume* physiTarget5;   // pointer to the physical Target
     
     StopSimTargetMessenger* targetMessenger;  // pointer to the Target Messenger
     StopSimMaterial* materialsManager;         // material manager
      
     G4Material* DefaultMater;          // Default material
     G4Material* TargetMater1;           // Target material
     G4Material* TargetMater2;           // Target material
     G4Material* TargetMater3;           // Target material
     G4Material* TargetMater4;           // Target material
     G4Material* TargetMater5;           // Target material
 
     G4double fWorldLength;            // Full length the world volume
     G4double fTargetLength1;           // Full length of the target layer 1 (thickness)
     G4double fTargetLength2;           // Full length of the target layer 2 (thickness)
     G4double fTargetLength3;           // Full length of the target layer 3 (thickness)
     G4double fTargetLength4;           // Full length of the target layer 4 (thickness)
     G4double fTargetLength5;           // Full length of the target layer 5 (thickness)
     G4double fTargetFullLength;	// Full length of the complete target (including all layers) (thickness)
     G4double fWorldSize;            // half size of the world volume in x (y uses the target size)
     G4double fTargetSize;           // latral size of  the target (sides in x and y direction)
     G4double fTargetRotY;	       // rotation of the target around the y axis
     G4int layer;		       // number of target layers

     G4bool CenterTarget;
};

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

#endif
