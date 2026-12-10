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
// $Id: StopSimNucStopping.hh,v 0.1 2015-11-25 Christian Stahl
//
// ===========================================================================
// GEANT4 class header file
//
// Class:                StopSimElStopping
//
// Base class:           G4IonParametrisedLossModel
// 
// Author:               Christian Stahl
//
// First implementation: 30. 11. 2015
//
// Class description:
//    provides nuclear stopping powers for ions, either from external files
//    or from standard Geant4-class G4ICRU49NuclearStoppingModel for ions heavier than He
//
// =========================================================================== 


// -------------------------------------------------------------------
//

#ifndef STOPSIMNUCSTOPMODEL_h
#define STOPSIMNUCSTOPMODEL_h 1

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

#include "G4ICRU49NuclearStoppingModel.hh"
#include "StopSimG4Compat.hh"
#include "G4Pow.hh"
#include "G4SystemOfUnits.hh"

#include <algorithm>

#include "StopSimScaleNucDEDXMessenger.hh"
#include "StopSimReport.hh"

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......


class StopSimNucStopModel : public G4ICRU49NuclearStoppingModel
{

public:
  // table vs Geant4 built-in dE/dx at each table's lowest energy (the hand-over point)
  // Geant4's built-in (ICRU49) nuclear dE/dx without fluctuations (ignores external tables)
   G4double BuiltinDEDX(const G4Material* m, const G4ParticleDefinition* p, G4double E)
     { G4ICRU49NuclearStoppingModel::SetFluctuationFlag(false);
       return G4ICRU49NuclearStoppingModel::ComputeDEDXPerVolume(m, p, E, DBL_MAX); }
   G4String HandOverReport();

  // record one tracking step in the run report (no effect on the result)
  void CountStep(const G4Material* mat, const G4ParticleDefinition* p, G4double kinE);


  StopSimNucStopModel(const G4String& nam = "StopSimNucStopping");

  virtual ~StopSimNucStopModel();

  // main method to compute dEdx
  virtual G4double ComputeMyDEDXPerVolume(const G4Material*,
                                        const G4ParticleDefinition*,
                                        G4double kineticEnergy,
                                        G4double cutEnergy = DBL_MAX);
                                 
   // Function printing a dE/dx table for a given ion-material combination
   // and a specified energy grid 
   void PrintDEDXTable(
                      const G4ParticleDefinition*,  // Projectile (ion) 
                      const G4Material*, // Absorber material
                      G4double,          // Minimum energy per nucleon
                      G4double,          // Maximum energy per nucleon
                      G4int,             // Number of bins
                      G4bool);           // Logarithmic scaling of energy
   
   // Switch stopping power fluctuations (straggling) on/off
   void SetFluctuationFlag(G4bool flag){thisLossFlucFlag=flag; G4ICRU49NuclearStoppingModel::SetFluctuationFlag(flag);};
   
   //Read stopping power table for one ion-material couple
   void ReadTable(G4String TableFile);
   
   // Add a point to the curve for scaling the stopping power
   void AddScalePoint(G4ThreeVector Value);
   
   //Prepare Scaling by checking the ScalePtVec and recalculating the stopping power tables
   void PrepareScaling();
   
   //retrieve (velocity-dependent) Scaling Factor
   G4double GetScaleFactor(G4double b);
   
   //toggle apply scaling
   void Scaling(G4bool b){DoScale=b; G4cout <<"Switching nuclear dE/dx scaling " << b << G4endl;};

private:
  
  // the scaling messenger
  StopSimScaleNucDEDXMessenger* sMessenger;
  
  //scaling
  std::vector<std::vector<G4double> > ScalePtVec;
  G4bool ScaleFktComputed;
  G4bool DoScale;
  
  //external tables
  G4int GetLossTableIndex(const G4Material* material, const G4ParticleDefinition* particle);    
  G4double GetDEDXfromTable(G4int index, G4double kineticEnergy);
  
  std::vector<G4int> TableZ;
  std::vector<G4int> TableA;
  std::vector<G4String> TableMaterial;
  std::vector<G4double> TableEmin;   // lowest table energy; below it Geant4's built-in stopping is used
//   std::vector<StopSimFreeVector> ExternalLossTable;
  std::vector<std::vector<G4double> > TableEn;
  std::vector<std::vector<G4double> > TableLoss;
  
  G4int LastIndex, LastZ, LastA;
  const G4Material* LastMaterial;
  
  G4Pow* thisG4pow;
  G4bool thisLossFlucFlag;
  
};

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......


// NUCFIX: G4NuclearStopping calls ComputeDEDXPerVolume(), which is 'final' in
// G4ICRU49NuclearStoppingModel (Geant4 10.x), so StopSimNucStopModel's external
// tables (ComputeMyDEDXPerVolume) were never used during tracking. This thin
// wrapper is what G4NuclearStopping calls; it delegates to the table lookup.
class StopSimNucStopWrapper : public G4VEmModel
{
public:
  explicit StopSimNucStopWrapper(StopSimNucStopModel* m)
    : G4VEmModel("StopSimNucStopWrapper"), model(m) {}
  virtual ~StopSimNucStopWrapper() {}

  virtual void Initialise(const G4ParticleDefinition* p, const G4DataVector& cuts) override
  { model->Initialise(p, cuts); }   // sets up ICRU49 data used as fallback

  virtual G4double ComputeDEDXPerVolume(const G4Material* mat,
                                        const G4ParticleDefinition* p,
                                        G4double kinE, G4double cut = DBL_MAX) override
  {
    // straggling on, as Geant4's built-in ICRU49 nuclear stopping has it by default
    model->CountStep(mat, p, kinE);
    model->SetFluctuationFlag(true);
    return model->ComputeMyDEDXPerVolume(mat, p, kinE, cut);
  }

  virtual void SampleSecondaries(std::vector<G4DynamicParticle*>*,
                                 const G4MaterialCutsCouple*,
                                 const G4DynamicParticle*, G4double, G4double) override {}
private:
  StopSimNucStopModel* model;
};

#endif

