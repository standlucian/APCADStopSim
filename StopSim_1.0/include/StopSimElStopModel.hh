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
// $Id: StopSimElStopping.hh,v 0.1 2015-11-25 Christian Stahl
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
// First implementation: 25. 11. 2015
//
// Class description:
//    provides electronic stopping powers for ions, either from external files
//    or from standard Geant4-class G4IonParametrisedLossModel for ions heavier than He
//
// =========================================================================== 


#ifndef STOPSIMELSTOPMODEL_HH
#define STOPSIMELSTOPMODEL_HH 1

#include "StopSimG4Compat.hh"
#include "G4IonParametrisedLossModel.hh"
#include "G4LossTableManager.hh"
#include "G4ParticleTable.hh"
#include "G4SystemOfUnits.hh"
#include "G4GenericIon.hh"
#include "G4IonTable.hh"

#include "StopSimScaleElDEDXMessenger.hh"
#include "StopSimReport.hh"

#include <algorithm>
#include <iostream>
#include <fstream>
#include <cstdlib>
#include <stdio.h>
#include <iomanip>
#include <math.h>
#include <cmath>
#include <sstream>
#include <cstdlib>

class StopSimElStopModel : public G4IonParametrisedLossModel {

 public:
    // table vs Geant4 built-in dE/dx at each table's lowest energy (the hand-over point)
    G4String HandOverReport();
    // Geant4's built-in electronic dE/dx (ignores external tables and scaling)
    G4double BuiltinDEDX(const G4Material* m, const G4ParticleDefinition* p, G4double E)
      { return G4IonParametrisedLossModel::ComputeDEDXPerVolume(m, p, E, DBL_MAX); }

    StopSimElStopModel(const G4ParticleDefinition* particle = 0,
			      const G4String& name = "StopSimElStopModel");

    virtual ~StopSimElStopModel(){};

				  
    virtual G4double ComputeDEDXPerVolume(
				  const G4Material*, 		// Target material
				  const G4ParticleDefinition*, 	// Projectile
				  G4double kineticEnergy,  	// Kinetic energy of projectile
				  G4double cutEnergy) override; 		// Energy cut for secondary prod.
    
    // Energy loss along a step: the process passes its own (Geant4) value in
    // eloss; with an external table for this ion/material it is replaced.
    // Geant4 11 changed the signature of this hook; both versions call
    // TableAlongStep.
#if G4VERSION_NUMBER >= 1100
    void CorrectionsAlongStep(const G4Material* material,
                              const G4ParticleDefinition* particle,
                              const G4double kineticEnergy,
                              const G4double cutEnergy,
                              const G4double& length,
                              G4double& eloss) override;
#else
    void CorrectionsAlongStep(
                             const G4MaterialCutsCouple* couple,
			     const G4DynamicParticle* dynamicParticle,
			     G4double& eloss,
			     G4double&,
                             G4double length) override;
#endif
   
    // Function, which computes the continuous energy loss (due to electronic
    // stopping) for a given pre-step energy and step length by using
    // range vs energy (and energy vs range) tables  
    G4double ComputeLossForStep(
                                 const G4MaterialCutsCouple*, // Mat-cuts couple
				 const G4ParticleDefinition*, // Projectile
				 G4double,  // Kinetic energy of projectile
				 G4double); // Length of current step
    
   // Function printing a dE/dx table for a given ion-material combination
   // and a specified energy grid 
   void PrintDEDXTable(
                      const G4ParticleDefinition*,  // Projectile (ion) 
                      const G4Material*, // Absorber material
                      G4double,          // Minimum energy per nucleon
                      G4double,          // Maximum energy per nucleon
                      G4int,             // Number of bins
                      G4bool);           // Logarithmic scaling of energy
    
    // Function for setting energy loss limit for stopping power integration
    void SetEnergyLossLimit(G4double ionEnergyLossLimit); 
   
    //Read stopping power table for one ion-material couple
    void ReadTable(G4String TableFile);

    // Add a point to the curve for scaling the stopping power
    void AddScalePoint(G4ThreeVector Value);

    //Prepare Scaling by checking the ScalePtVec and recalculating the stopping power tables
    void PrepareScaling();

    //retrieve (velocity-dependent) Scaling Factor
    G4double GetScaleFactor(G4double b);

    //toggle apply scaling
    void Scaling(G4bool b){DoScale=b; G4cout <<"Switching electronic dE/dx scaling " << b << G4endl;};
    

    
 private: 
    // external-table part of CorrectionsAlongStep; false = no table (or below
    // its lowest energy): the caller uses Geant4's built-in model
    G4bool TableAlongStep(const G4MaterialCutsCouple* couple, const G4Material* material,
                          const G4ParticleDefinition* particle, G4double kineticEnergy,
                          G4double length, G4double& eloss);

    //get index of the externally read stopping power table for this material and particle
    G4int GetLossTableIndex(const G4Material* material, const G4ParticleDefinition* particle);  
    
    //retrieve stopping power value from external table 'index' at given kinetic energy
    G4double GetDEDXfromTable(G4int index, G4double kineticEnergy);
    
    //compute range tables for external stopping powers
    void ComputeExternalRangeTables();
    
    //the messenger
    StopSimScaleElDEDXMessenger* sMessenger;
    
    //list of points for scaling the stopping power
    std::vector<std::vector<G4double> > ScalePtVec;
    
    //flags
    G4bool ScaleFktComputed;
    G4bool RangeTablesComputed;
    G4bool DoScale;
    
    //stopping power tables
    std::vector<G4int> TableZ;
    std::vector<G4int> TableA;
    std::vector<G4String> TableMaterial;
    std::vector<G4double> TableEmin;   // lowest table energy; below it Geant4's built-in stopping is used
    std::vector<StopSimFreeVector> ExternalLossTable;
    std::vector<StopSimFreeVector> ExternalEnergyRangeTable;
    std::vector<StopSimFreeVector> ExternalRangeEnergyTable;
    
    //values for the last material for wich a stopping power was retrieved
    G4int LastIndex, LastZ, LastA;
    const G4Material* LastMaterial;   
    
    G4double thisEnergyLossLimit;
    G4EmCorrections* thisCorrections;
   
};

#endif