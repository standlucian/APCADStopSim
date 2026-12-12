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
#include "StopSimDetectorConstruction.hh"
#include "StopSimTargetMessenger.hh"
#include "G4UImanager.hh"
#include "G4Tubs.hh"
#include "G4Box.hh"
#include "G4LogicalVolume.hh"
#include "G4PVPlacement.hh"
#include "G4Region.hh"
#include "G4RegionStore.hh"
#include "G4RotationMatrix.hh"
#include "G4AssemblyVolume.hh"

#include "StopSimMaterial.hh"

#include "G4VisAttributes.hh"
#include "G4Colour.hh"

#include "G4ios.hh"
#include <sstream>

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......
 
StopSimDetectorConstruction::StopSimDetectorConstruction()
:solidWorld(0),  logicWorld(0),  physiWorld(0), 
 solidTarget1(0), logicTarget1(0), physiTarget1(0), 
 solidTarget2(0), logicTarget2(0), physiTarget2(0), 
 solidTarget3(0), logicTarget3(0), physiTarget3(0), 
 solidTarget4(0), logicTarget4(0), physiTarget4(0), 
 solidTarget5(0), logicTarget5(0), physiTarget5(0), 
 TargetMater1(0), TargetMater2(0), TargetMater3(0), TargetMater4(0), TargetMater5(0),
 fWorldLength(0.), CenterTarget(true)
{
  targetMessenger = new StopSimTargetMessenger(this);
  DefineMaterials();
  fTargetSize = 1. * cm;
  fTargetLength1  = 0.1 * mm;
  fTargetLength2  = 0.1 * mm;
  fTargetLength3  = 0.1 * mm;
  fTargetLength4  = 0.1 * mm;
  fTargetLength5  = 0.1 * mm;
  fTargetRotY = 0*deg;
  layer=1;  //number of target layers

//--------- Sizes of the principal geometrical components (solids)  ---------
  fWorldLength = 10*micrometer + fTargetLength1 + fTargetLength2 + fTargetLength3+ fTargetLength4;
//  fWorldLength = 2.*fTargetSize;
  fWorldSize = 3.*fTargetSize;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......
 
StopSimDetectorConstruction::~StopSimDetectorConstruction()
{
  delete targetMessenger;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......
 
void StopSimDetectorConstruction::DefineMaterials()
{
//--------- Material definition ---------

  materialsManager = new StopSimMaterial();
  // Lead
  materialsManager->AddMaterial("Lead","Pb",11.35*g/cm3,"");
  //Germanium
  materialsManager->AddMaterial("Germanium","Ge",5.323*g/cm3,""); 
  //CsI
  materialsManager->AddMaterial("CsI","Cs-I",4.51*g/cm3,"");
  //Copper
  materialsManager->AddMaterial("Copper","Cu",8.96*g/cm3,"");
  //Tantalum
  materialsManager->AddMaterial("Tantalum","Ta",16.654*g/cm3,"");
  //Gadolinium
  materialsManager->AddMaterial("Gadolinium","Gd",7.9004*g/cm3,"");
  //Gold
  materialsManager->AddMaterial("Gold","Au",19.32*g/cm3,"");
  //Carbon
  materialsManager->AddMaterial("Carbon","C",2.0*g/cm3,"");
  //Titanium
  materialsManager->AddMaterial("Titanium", "Ti", 4.54*g/cm3, "");
  // monoisotopic elements (Al and Au are above / in StopSimMaterial). All
  // single elements have the Geant4 NIST densities (G4NistMaterialBuilder). APCAD's form lists all the
  // built-in materials with the same densities: keep the two lists in step
  materialsManager->AddMaterial("Beryllium", "Be", 1.848*g/cm3, "");
  materialsManager->AddMaterial("Scandium", "Sc", 2.989*g/cm3, "");
  materialsManager->AddMaterial("Manganese", "Mn", 7.44*g/cm3, "");
  materialsManager->AddMaterial("Cobalt", "Co", 8.9*g/cm3, "");
  materialsManager->AddMaterial("Arsenic", "As", 5.73*g/cm3, "");
  materialsManager->AddMaterial("Yttrium", "Y", 4.469*g/cm3, "");
  materialsManager->AddMaterial("Niobium", "Nb", 8.57*g/cm3, "");
  materialsManager->AddMaterial("Rhodium", "Rh", 12.41*g/cm3, "");
  materialsManager->AddMaterial("Praseodymium", "Pr", 6.71*g/cm3, "");
  materialsManager->AddMaterial("Terbium", "Tb", 8.229*g/cm3, "");
  materialsManager->AddMaterial("Holmium", "Ho", 8.795*g/cm3, "");
  materialsManager->AddMaterial("Thulium", "Tm", 9.321*g/cm3, "");
  materialsManager->AddMaterial("Bismuth", "Bi", 9.747*g/cm3, "");
  // further single-element targets: every element that is solid at room
  // temperature and long-lived, up to U. Geant4 NIST densities
  materialsManager->AddMaterial("Lithium", "Li", 0.534*g/cm3, "");
  materialsManager->AddMaterial("Boron", "B", 2.37*g/cm3, "");
  materialsManager->AddMaterial("Sodium", "Na", 0.971*g/cm3, "");
  materialsManager->AddMaterial("Magnesium", "Mg", 1.74*g/cm3, "");
  materialsManager->AddMaterial("Phosphorus", "P", 2.2*g/cm3, "");
  materialsManager->AddMaterial("Sulfur", "S", 2.0*g/cm3, "");
  materialsManager->AddMaterial("Potassium", "K", 0.862*g/cm3, "");
  materialsManager->AddMaterial("Calcium", "Ca", 1.55*g/cm3, "");
  materialsManager->AddMaterial("Vanadium", "V", 6.11*g/cm3, "");
  materialsManager->AddMaterial("Chromium", "Cr", 7.18*g/cm3, "");
  materialsManager->AddMaterial("Iron", "Fe", 7.874*g/cm3, "");
  materialsManager->AddMaterial("Nickel", "Ni", 8.902*g/cm3, "");
  materialsManager->AddMaterial("Zinc", "Zn", 7.133*g/cm3, "");
  materialsManager->AddMaterial("Gallium", "Ga", 5.904*g/cm3, "");
  materialsManager->AddMaterial("Selenium", "Se", 4.5*g/cm3, "");
  materialsManager->AddMaterial("Rubidium", "Rb", 1.532*g/cm3, "");
  materialsManager->AddMaterial("Strontium", "Sr", 2.54*g/cm3, "");
  materialsManager->AddMaterial("Zirconium", "Zr", 6.506*g/cm3, "");
  materialsManager->AddMaterial("Molybdenum", "Mo", 10.22*g/cm3, "");
  materialsManager->AddMaterial("Ruthenium", "Ru", 12.41*g/cm3, "");
  materialsManager->AddMaterial("Palladium", "Pd", 12.02*g/cm3, "");
  materialsManager->AddMaterial("Silver", "Ag", 10.5*g/cm3, "");
  materialsManager->AddMaterial("Cadmium", "Cd", 8.65*g/cm3, "");
  materialsManager->AddMaterial("Indium", "In", 7.31*g/cm3, "");
  materialsManager->AddMaterial("Tin", "Sn", 7.31*g/cm3, "");
  materialsManager->AddMaterial("Antimony", "Sb", 6.691*g/cm3, "");
  materialsManager->AddMaterial("Tellurium", "Te", 6.24*g/cm3, "");
  materialsManager->AddMaterial("Iodine", "I", 4.93*g/cm3, "");
  materialsManager->AddMaterial("Caesium", "Cs", 1.873*g/cm3, "");
  materialsManager->AddMaterial("Barium", "Ba", 3.5*g/cm3, "");
  materialsManager->AddMaterial("Lanthanum", "La", 6.154*g/cm3, "");
  materialsManager->AddMaterial("Cerium", "Ce", 6.657*g/cm3, "");
  materialsManager->AddMaterial("Neodymium", "Nd", 6.9*g/cm3, "");
  materialsManager->AddMaterial("Samarium", "Sm", 7.46*g/cm3, "");
  materialsManager->AddMaterial("Europium", "Eu", 5.243*g/cm3, "");
  materialsManager->AddMaterial("Dysprosium", "Dy", 8.55*g/cm3, "");
  materialsManager->AddMaterial("Erbium", "Er", 9.066*g/cm3, "");
  materialsManager->AddMaterial("Ytterbium", "Yb", 6.73*g/cm3, "");
  materialsManager->AddMaterial("Lutetium", "Lu", 9.84*g/cm3, "");
  materialsManager->AddMaterial("Hafnium", "Hf", 13.31*g/cm3, "");
  materialsManager->AddMaterial("Tungsten", "W", 19.3*g/cm3, "");
  materialsManager->AddMaterial("Rhenium", "Re", 21.02*g/cm3, "");
  materialsManager->AddMaterial("Osmium", "Os", 22.57*g/cm3, "");
  materialsManager->AddMaterial("Iridium", "Ir", 22.42*g/cm3, "");
  materialsManager->AddMaterial("Platinum", "Pt", 21.45*g/cm3, "");
  materialsManager->AddMaterial("Thallium", "Tl", 11.72*g/cm3, "");
  materialsManager->AddMaterial("Thorium", "Th", 11.72*g/cm3, "");
  materialsManager->AddMaterial("Uranium", "U", 18.95*g/cm3, "");
  
  // G4cout << G4endl << "The materials defined are : " << G4endl << G4endl;
  // G4cout << *(G4Material::GetMaterialTable()) << G4endl;
    
  DefaultMater = materialsManager->GetMaterial("Vacuum");
  TargetMater1  = materialsManager->GetMaterial("Lead");
  TargetMater2  = materialsManager->GetMaterial("Lead");
  TargetMater3  = materialsManager->GetMaterial("Lead");
  TargetMater4  = materialsManager->GetMaterial("Lead");
  TargetMater5  = materialsManager->GetMaterial("Lead");
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......
 
G4VPhysicalVolume* StopSimDetectorConstruction::Construct()
{
//--------- Definitions of Solids, Logical Volumes, Physical Volumes ---------
  //--------- Sizes of the principal geometrical components (solids)  ---------

  //Get instance of the Histogramm Class
  StopSimHisto* histo = StopSimHisto::getInstance();
  
  //set thicknesses of unused targets to zero
  if(layer<5){
        fTargetLength5=0.;
        if(layer<4){
              fTargetLength4=0.;
              if(layer<3){
                      fTargetLength3=0.;
                      if(layer<2){
                              fTargetLength2=0.;
                      }              
              }
        }
  }

  //define the target rotation matrix
  G4RotationMatrix *RotMatrix_Target = new G4RotationMatrix();
  RotMatrix_Target->rotateY(fTargetRotY);

/*
  G4cout << "print entries in rotation matrix:" << G4endl;

  G4cout << RotMatrix_Target->xx() << "," << RotMatrix_Target->xy() << "," << RotMatrix_Target->xz()<< G4endl;
  G4cout << RotMatrix_Target->yx() << "," << RotMatrix_Target->yy() << "," << RotMatrix_Target->yz()<< G4endl;
  G4cout << RotMatrix_Target->zx() << "," << RotMatrix_Target->zy() << "," << RotMatrix_Target->zz()<< G4endl;*/


  //calculate the full target thickness
  fTargetFullLength = fTargetLength1;
  if (layer > 1) fTargetFullLength += fTargetLength2;
  if (layer > 2) fTargetFullLength += fTargetLength3;
  if (layer > 3) fTargetFullLength += fTargetLength4;
  if (layer > 4) fTargetFullLength += fTargetLength5;
  
  //shift the target upstream (+z - direction) such that the point on the target with the minimum z is at z=0 
  //otherwise, broad beam might be emitted within the target
  G4double targetOffset=fTargetSize/2.*std::abs(std::sin(fTargetRotY));
  
  //tell the Histogramm class about the offset
  //it will be substracted from the reaction vertices
  //--> output data looks like center of the target was at the origin
  histo->SetTargetCenterOffset(targetOffset);
  // centre: the middle of the target along the beam axis (x=0), which crosses
  // the layers over fTargetFullLength/cos(rotation), not fTargetFullLength
  if(CenterTarget) histo->SetTargetCenterOffset(targetOffset+0.5*fTargetFullLength/std::cos(fTargetRotY));
  else histo->SetTargetCenterOffset(targetOffset);
  
  
   
   
  //------------------------------ 
  // World
  //------------------------------ 

  //define the size of the world volume
  //half length in z-direction (beam direction): 
  //origin is at the center of the world volume, target center will be at the origin 
  //target expands to the +z - direction
  fWorldLength = 1.5*(std::abs(fTargetSize/2.*std::sin(fTargetRotY)) + std::abs(fTargetFullLength*std::cos(fTargetRotY)))+targetOffset;
  //half size in x (transversal to the beam, in the rotation plane)
  fWorldSize = 1.5*(std::abs(fTargetSize/2.*std::cos(fTargetRotY)) + std::abs(fTargetFullLength*std::sin(fTargetRotY)));
  //half size in y: the rotation is around Y, so the target keeps its full height
  //(using the x half size here made the target stick out of the world above ~48 deg)
  G4double worldSizeY = 1.5*fTargetSize/2.;
  
  G4cout << G4endl << "** World size: " << fWorldLength/micrometer << "µm in beam direction, " << fWorldSize/micrometer << "µm (x) and " << worldSizeY/micrometer << "µm (y) transversal to it" << G4endl;
  solidWorld= new G4Box("world",fWorldSize,worldSizeY,fWorldLength);
  logicWorld= new G4LogicalVolume( solidWorld, DefaultMater, "World", 0, 0, 0);
  //  Must place the World Physical volume unrotated at (0,0,0).
  physiWorld = new G4PVPlacement(0,               // no rotation
                                 G4ThreeVector(), // at (0,0,0)
                                 logicWorld,      // its logical volume
				 "World",         // its name
                                 0,               // its mother  volume
                                 false,           // no boolean operations
                                 0);              // no field specific to volume
				 
  //------------------------------ 
  // Target
  //------------------------------

  //define target center position prior to rotation
  G4ThreeVector positionTarget1 = G4ThreeVector(0,0,(fTargetLength1/2.));
  G4ThreeVector positionTarget2 = G4ThreeVector(0,0,(fTargetLength1 + fTargetLength2/2.));
  G4ThreeVector positionTarget3 = G4ThreeVector(0,0,(fTargetLength1 + fTargetLength2 + fTargetLength3/2.));
  G4ThreeVector positionTarget4 = G4ThreeVector(0,0,(fTargetLength1 + fTargetLength2 + fTargetLength3 + fTargetLength4/2.));
  G4ThreeVector positionTarget5 = G4ThreeVector(0,0,(fTargetLength1 + fTargetLength2 + fTargetLength3 + fTargetLength4 + fTargetLength5/2.));
  
  //define a vector for the downstream offset
  G4ThreeVector OffsetVec = G4ThreeVector(0,0,targetOffset);
  
  //shift targets downstream
  positionTarget1.rotateY(-fTargetRotY);
  positionTarget1+=OffsetVec;
  positionTarget2.rotateY(-fTargetRotY);
  positionTarget2+=OffsetVec;
  positionTarget3.rotateY(-fTargetRotY);
  positionTarget3+=OffsetVec;
  positionTarget4.rotateY(-fTargetRotY);
  positionTarget4+=OffsetVec;
  positionTarget5.rotateY(-fTargetRotY);
  positionTarget5+=OffsetVec;
  
  //DEFINE TARGET LAYERS

  solidTarget1 = new G4Box("target1",fTargetSize/2.,fTargetSize/2.,fTargetLength1/2.);
  logicTarget1 = new G4LogicalVolume(solidTarget1,TargetMater1,"Target1",0,0,0);
  physiTarget1 = new G4PVPlacement(RotMatrix_Target,               // no rotation
				  positionTarget1,  // at (x,y,z)
				  logicTarget1,     // its logical volume				  
				  "Target1",        // its name
				  logicWorld,      // its mother  volume
				  false,           // no boolean operations
				  0);              // no particular field 

  G4cout << "****************************************" << G4endl;
  G4cout << "*********** Target properties **********" << G4endl;
  G4cout << "*** Box, side length " << fTargetSize/mm << "mm, "<<layer << " layers." << G4endl;
  G4cout << "*** Target rotation around Y axis: " << fTargetRotY/deg << " deg" << G4endl;
  G4cout << "******* Target Layer 1 properties ******" << G4endl;
  G4cout << "*** Material: " << TargetMater1->GetName() << G4endl;
  G4cout << "*** Density: " << TargetMater1->GetDensity()/(g/cm3) << "g/cm³"<<G4endl;
  G4cout << "*** Thickness: " << fTargetLength1/micrometer << "µm => " << (fTargetLength1*TargetMater1->GetDensity())/(mg/cm2) << "mg/cm²"  << G4endl;
  G4cout << "*** Center at (x,y,z): (" << positionTarget1.getX()/micrometer << "," << positionTarget1.getY()/micrometer << "," << positionTarget1.getZ()/micrometer << ") µm" << G4endl;
  histo->LayerInfo(TargetMater1, (fTargetLength1*TargetMater1->GetDensity()));
  
  if(layer > 1){
  solidTarget2 = new G4Box("target2",fTargetSize/2.,fTargetSize/2.,fTargetLength2/2.);
  logicTarget2 = new G4LogicalVolume(solidTarget2,TargetMater2,"Target2",0,0,0);
  physiTarget2 = new G4PVPlacement(RotMatrix_Target,               // no rotation
				  positionTarget2,  // at (x,y,z)
				  logicTarget2,     // its logical volume				  
				  "Target2",        // its name
				  logicWorld,      // its mother  volume
				  false,           // no boolean operations
				  0);              // no particular field 

  G4cout << "******* Target Layer 2 properties ******" << G4endl;
  G4cout << "*** Material: " << TargetMater2->GetName() << G4endl;
  G4cout << "*** Density: " << TargetMater2->GetDensity()/(g/cm3) << "g/cm³"<<G4endl;
  G4cout << "*** Thickness: " << fTargetLength2/micrometer << "µm => " << (fTargetLength2*TargetMater2->GetDensity())/(mg/cm2) << "mg/cm²"  << G4endl;
  G4cout << "*** Center at (x,y,z): (" << positionTarget2.getX()/micrometer << "," << positionTarget2.getY()/micrometer << "," << positionTarget2.getZ()/micrometer << ") µm" << G4endl;
  histo->LayerInfo(TargetMater2, (fTargetLength2*TargetMater2->GetDensity()));

  if(layer > 2){
  solidTarget3 = new G4Box("target3",fTargetSize/2.,fTargetSize/2.,fTargetLength3/2.);
  logicTarget3 = new G4LogicalVolume(solidTarget3,TargetMater3,"Target3",0,0,0);
  physiTarget3 = new G4PVPlacement(RotMatrix_Target,               // no rotation
				  positionTarget3,  // at (x,y,z)
				  logicTarget3,     // its logical volume				  
				  "Target3",        // its name
				  logicWorld,      // its mother  volume
				  false,           // no boolean operations
				  0);              // no particular field 
  G4cout << "******* Target Layer 3 properties ******" << G4endl;
  G4cout << "*** Material: " << TargetMater3->GetName() << G4endl;
  G4cout << "*** Density: " << TargetMater3->GetDensity()/(g/cm3) << "g/cm³"<<G4endl;
  G4cout << "*** Thickness: " << fTargetLength3/micrometer << "µm => " << (fTargetLength3*TargetMater3->GetDensity())/(mg/cm2) << "mg/cm²"  << G4endl;
  G4cout << "*** Center at (x,y,z): (" << positionTarget3.getX()/micrometer << "," << positionTarget3.getY()/micrometer << "," << positionTarget3.getZ()/micrometer << ") µm" << G4endl;
  histo->LayerInfo(TargetMater3, (fTargetLength3*TargetMater3->GetDensity()));
  
  if(layer > 3){
  solidTarget4 = new G4Box("target4",fTargetSize/2.,fTargetSize/2.,fTargetLength4/2.);
  logicTarget4 = new G4LogicalVolume(solidTarget4,TargetMater4,"Target4",0,0,0);
  physiTarget4 = new G4PVPlacement(RotMatrix_Target,               // no rotation
                                  positionTarget4,  // at (x,y,z)
                                  logicTarget4,     // its logical volume                                 
                                  "Target4",        // its name
                                  logicWorld,      // its mother  volume
                                  false,           // no boolean operations
                                  0);              // no particular field 
  G4cout << "******* Target Layer 4 properties ******" << G4endl;
  G4cout << "*** Material: " << TargetMater4->GetName() << G4endl;
  G4cout << "*** Density: " << TargetMater4->GetDensity()/(g/cm3) << "g/cm³"<<G4endl;
  G4cout << "*** Thickness: " << fTargetLength4/micrometer << "µm => " << (fTargetLength4*TargetMater4->GetDensity())/(mg/cm2) << "mg/cm²"  << G4endl;
  G4cout << "*** Center at (x,y,z): (" << positionTarget4.getX()/micrometer << "," << positionTarget4.getY()/micrometer << "," << positionTarget4.getZ()/micrometer << ") µm" << G4endl;
  histo->LayerInfo(TargetMater4, (fTargetLength4*TargetMater4->GetDensity()));
  
  if(layer > 4){
  solidTarget5 = new G4Box("target5",fTargetSize/2.,fTargetSize/2.,fTargetLength5/2.);
  logicTarget5 = new G4LogicalVolume(solidTarget5,TargetMater5,"Target5",0,0,0);
  physiTarget5 = new G4PVPlacement(RotMatrix_Target,               // no rotation
                                  positionTarget5,  // at (x,y,z)
                                  logicTarget5,     // its logical volume                                 
                                  "Target5",        // its name
                                  logicWorld,      // its mother  volume
                                  false,           // no boolean operations
                                  0);              // no particular field 
  G4cout << "******* Target Layer 5 properties ******" << G4endl;
  G4cout << "*** Material: " << TargetMater5->GetName() << G4endl;
  G4cout << "*** Density: " << TargetMater5->GetDensity()/(g/cm3) << "g/cm³"<<G4endl;
  G4cout << "*** Thickness: " << fTargetLength5/micrometer << "µm => " << (fTargetLength5*TargetMater5->GetDensity())/(mg/cm2) << "mg/cm²"  << G4endl;
  G4cout << "*** Center at (x,y,z): (" << positionTarget5.getX()/micrometer << "," << positionTarget5.getY()/micrometer << "," << positionTarget5.getZ()/micrometer << ") µm" << G4endl;
  histo->LayerInfo(TargetMater5, (fTargetLength5*TargetMater5->GetDensity()));
  
  }
  }
  }
  }
  G4cout << "****************************************\n" << G4endl;


  //--------- Visualization attributes -------------------------------
  //logicWorld->SetVisAttributes(G4VisAttributes::Invisible);
  G4VisAttributes* WorldVisAtt= new G4VisAttributes(G4Colour(0.0,0.0,1.0));
  logicWorld->SetVisAttributes(WorldVisAtt);
  G4VisAttributes* Target1VisAtt= new G4VisAttributes(G4Colour(1.0,1.0,1.0));
  logicTarget1 ->SetVisAttributes(Target1VisAtt);
  if(layer>1){
    G4VisAttributes* Target2VisAtt= new G4VisAttributes(G4Colour(0.0,1.0,1.0));
    logicTarget2 ->SetVisAttributes(Target2VisAtt);
    if(layer>2){
      G4VisAttributes* Target3VisAtt= new G4VisAttributes(G4Colour(1.0,0.0,0.0));
      logicTarget3 ->SetVisAttributes(Target3VisAtt);
        if(layer>3){
          G4VisAttributes* Target4VisAtt= new G4VisAttributes(G4Colour(1.0,0.0,1.0));
          logicTarget4 ->SetVisAttributes(Target4VisAtt);
          if(layer>4){
            G4VisAttributes* Target5VisAtt= new G4VisAttributes(G4Colour(0.0,1.0,0.0));
            logicTarget5 ->SetVisAttributes(Target5VisAtt);
          }
        }
    }
  }
  
  return physiWorld;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......
 
G4bool StopSimDetectorConstruction::setTargMat(G4String materialName, G4int no)
{
  // search the material by its name 
  G4Material* pttoMaterial = G4Material::GetMaterial(materialName, false);
  if (!pttoMaterial) return false;
  if (pttoMaterial)
     {
	      if(no==1){
		TargetMater1 = pttoMaterial;
      		G4cout << "----> The material of target layer "<<no<<" has been changed to " << materialName << G4endl;
	      if (logicTarget1){
		logicTarget1->SetMaterial(pttoMaterial); 
	      }
	}else if(no==2 && this->GetLayerNumber() >= 2){
		TargetMater2 = pttoMaterial;
      		G4cout << "----> The material of target layer "<<no<<" has been changed to " << materialName << G4endl;
	      if (logicTarget2){
		logicTarget2->SetMaterial(pttoMaterial); 
	      }
	}else if(no==3 && this->GetLayerNumber() >= 3){
		TargetMater3 = pttoMaterial;
      		G4cout << "----> The material of target layer "<<no<<" has been changed to " << materialName << G4endl;
	      if (logicTarget3){
		logicTarget3->SetMaterial(pttoMaterial);
	     }
        }else if(no==4 && this->GetLayerNumber() >= 4){
                TargetMater4 = pttoMaterial;
                G4cout << "----> The material of target layer "<<no<<" has been changed to " << materialName << G4endl;
              if (logicTarget4){
                logicTarget4->SetMaterial(pttoMaterial);
             }    
        }else if(no==5 && this->GetLayerNumber() >= 5){
                TargetMater5 = pttoMaterial;
                G4cout << "----> The material of target layer "<<no<<" has been changed to " << materialName << G4endl;
              if (logicTarget5){
                logicTarget5->SetMaterial(pttoMaterial);
             }      
	}else G4cout << "WRONG LAYER NUMBER CALLED FOR CHANGE OF TARGET MATERIAL! Called change of Layer "<<no<<", but Number of Layers is "<<this->GetLayerNumber()
			<<"\n. Simulation can be run anyways, call with wrong layer number is ignored.\n"<< G4endl;
     }
  return true;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo.....
