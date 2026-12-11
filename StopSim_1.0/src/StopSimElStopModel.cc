#include "G4IonTable.hh"
#include <cstdio>
#include <sstream>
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
// $Id: StopSimElStopping.cc,v 0.1 2015-11-25 Christian Stahl
//
// ===========================================================================
// GEANT4 class source file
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

#include "StopSimElStopModel.hh"

using std::istringstream;

// #########################################################################

StopSimElStopModel::StopSimElStopModel(
             const G4ParticleDefinition* particle, 
             const G4String& name)
  : G4IonParametrisedLossModel(particle, name),
    thisEnergyLossLimit(0.01)
{  
  thisCorrections = G4LossTableManager::Instance() -> EmCorrections();
  
  //invoke scaling messenger
  sMessenger = new StopSimScaleElDEDXMessenger(this);
  ScaleFktComputed = false;
  RangeTablesComputed = false;
  DoScale = false;

}

// #########################################################################

G4double StopSimElStopModel::ComputeDEDXPerVolume(
                                      const G4Material* material,
			              const G4ParticleDefinition* particle,
				      G4double kineticEnergy,
				      G4double cutEnergy) {
  
  
  G4double eloss=0;  
  
  //Check if a Loss Table for this Ion/Material combination was provided by the user
  G4int index = GetLossTableIndex(material, particle);
  
  if(index>=0 && kineticEnergy >= TableEmin[index]){  //external table available and in range
    eloss=GetDEDXfromTable(index, kineticEnergy)*material->GetDensity();    
  }else{	 //no external table, or below its lowest energy: use Geant4-class
    eloss = G4IonParametrisedLossModel::ComputeDEDXPerVolume(material, particle, kineticEnergy, cutEnergy);
  }
  
  //apply scaling
  if(DoScale){
    //beta=v/c=sqrt(1-m0²/m²) with m=m0+Ekin 
    G4double beta=sqrt(1-((((particle -> GetPDGMass())/MeV)*((particle -> GetPDGMass())/MeV))/(((kineticEnergy/MeV+(particle -> GetPDGMass())/MeV)*(kineticEnergy/MeV+(particle -> GetPDGMass())/MeV)))));
    
    eloss*=GetScaleFactor(beta);
  }
  
  return eloss;  
}

// #########################################################################

#if G4VERSION_NUMBER >= 1100
void StopSimElStopModel::CorrectionsAlongStep(const G4Material* material,
                                              const G4ParticleDefinition* particle,
                                              const G4double kineticEnergy,
                                              const G4double cutEnergy,
                                              const G4double& length,
                                              G4double& eloss) {
  if(TableAlongStep(CurrentCouple(), material, particle, kineticEnergy, length, eloss)) return;
  // Geant4's correction scales the loss by q2(mid-step)/chargeSquareRatio,
  // its member meant to hold the effective charge^2 at the start of the step.
  // Rebuilding its caches overwrites that member (dE/dx cache: for a new ion
  // or material, at the transition energy; range vectors, built the first time
  // an ion/material is used: up to the fully stripped charge). So the first
  // step of a track depended on which ion the thread had tracked before, and
  // the results on the thread count. Fill the caches first, then set the
  // start-of-step value; the correction then hits every cache, as on any
  // other step.
  G4IonParametrisedLossModel::ComputeLossForStep(CurrentCouple(), particle, kineticEnergy, length);   // range vectors
  G4IonParametrisedLossModel::ComputeDEDXPerVolume(material, particle, kineticEnergy, cutEnergy);   // dE/dx cache, this cut
  GetChargeSquareRatio(particle, material, kineticEnergy);
  G4IonParametrisedLossModel::CorrectionsAlongStep(material, particle, kineticEnergy, cutEnergy, length, eloss);
}
#else
void StopSimElStopModel::CorrectionsAlongStep(
                             const G4MaterialCutsCouple* couple,
			     const G4DynamicParticle* dynamicParticle,
			     G4double& eloss,
			     G4double& a,
                             G4double length) {
  if(!TableAlongStep(couple, couple->GetMaterial(), dynamicParticle->GetDefinition(),
                     dynamicParticle->GetKineticEnergy(), length, eloss))
    G4IonParametrisedLossModel::CorrectionsAlongStep(couple, dynamicParticle, eloss, a, length);
}
#endif

G4bool StopSimElStopModel::TableAlongStep(const G4MaterialCutsCouple* couple, const G4Material* material,
                                          const G4ParticleDefinition* particle, G4double kineticEnergy,
                                          G4double length, G4double& eloss) {

  //Check if a Loss Table for this Ion/Material combination was provided by the user
  G4int index = GetLossTableIndex(material, particle);
  StopSimReport::Instance()->CountStep(StopSimReport::kElectronic, particle, material, index, kineticEnergy, length);

  if(kineticEnergy == eloss) { return true; }

  if(index<0 || kineticEnergy < TableEmin[index]) return false;   //no external table, or below its lowest energy

  // The energy loss is calculated using the ComputeDEDXPerVolume function
  // and the step length (it is assumed that dE/dx does not change
  // considerably along the step)
  eloss = length * ComputeDEDXPerVolume(material, particle, kineticEnergy, 0);

  // If the energy loss exceeds a certain fraction of the kinetic energy
  // (the fraction is indicated by the parameter "thisEnergyLossLimit") then
  // the range tables are used to derive a more accurate value of the
  // energy loss
  if(eloss > thisEnergyLossLimit * kineticEnergy) {
    eloss = ComputeLossForStep(couple, particle, kineticEnergy, length);
  }

  // Set charge state according to a mean kinetic energy of the Pre- and Post-step energy value
  G4double energy = kineticEnergy - eloss * 0.5;
  if(energy < 0.0) energy = kineticEnergy * 0.5;

  G4double chargeSquareRatio = thisCorrections->EffectiveChargeSquareRatio(particle, material, energy);
  GetModelOfFluctuations()->SetParticleAndCharge(particle, chargeSquareRatio);
  return true;
}

// #########################################################################

void StopSimElStopModel::SetEnergyLossLimit(G4double ionEnergyLossLimit){
  thisEnergyLossLimit=ionEnergyLossLimit;
  G4IonParametrisedLossModel::SetEnergyLossLimit(ionEnergyLossLimit);
}

// #########################################################################

G4double StopSimElStopModel::ComputeLossForStep(
                     const G4MaterialCutsCouple* matCutsCouple,
                     const G4ParticleDefinition* particle,
                     G4double kineticEnergy,
                     G4double stepLength) {
                     
  G4double loss = 0.0;
  
  //Check if a Loss Table for this Ion/Material combination was provided by the user
  G4int index = GetLossTableIndex(matCutsCouple -> GetMaterial(), particle);
   
  if(index>=0) {  //external table available

      if(!RangeTablesComputed) ComputeExternalRangeTables();
      
     G4double lowerEnEdge = ExternalEnergyRangeTable[index].GetLowEdgeEnergy( 0 );
     G4double lowerRangeEdge = ExternalRangeEnergyTable[index].GetLowEdgeEnergy( 0 );

     // Computing range for pre-step kinetic energy:
     G4double range = ExternalEnergyRangeTable[index].Value(kineticEnergy);

     // Energy below vector boundary:
     if(kineticEnergy < lowerEnEdge) {
        range =  ExternalEnergyRangeTable[index].Value(lowerEnEdge);
        range *= std::sqrt(kineticEnergy / lowerEnEdge);
     }
     
     // Remaining range:
     G4double remRange = range - stepLength;

     // If range is smaller than step length, the loss is set to kinetic  
     // energy
     if(remRange < 0.0) loss = kineticEnergy;
     else if(remRange < lowerRangeEdge) {
 
        G4double ratio = remRange / lowerRangeEdge;
        loss = kineticEnergy - ratio * ratio * lowerEnEdge;
     }
     else {

        G4double energy = ExternalRangeEnergyTable[index].Value(range - stepLength);
        loss = kineticEnergy - energy;      
     }
    
  }else{	//external table not available, use Geant4 class
    loss = G4IonParametrisedLossModel::ComputeLossForStep(matCutsCouple, particle, kineticEnergy, stepLength);
  }
  
  return loss;
}

/// #########################################################################
/// #####################        external tables        #####################
/// #########################################################################

G4int StopSimElStopModel::GetLossTableIndex(const G4Material* material, const G4ParticleDefinition* particle) {

  if(TableZ.size() == 0) return -1; //there are NO user-provided tables
  
  G4int pZ=static_cast<G4int>(particle->GetPDGCharge());  //projectile Z
  G4int pA=particle->GetBaryonNumber();                   //projectile A
  
  ///was the same ion/material combination requested last time? then the index is known already.
  if(pZ==LastZ && pA==LastA && material==LastMaterial){
    return LastIndex;
  }
  
    
  G4int index=-1;
  ///Check if a Loss Table for this Ion/Material combination was provided by the user
  for(unsigned int z=0; z<TableZ.size(); z++){
      if(TableZ[z] == pZ){ //found matching Z
          for(unsigned int a=z; a<TableA.size(); a++){ 
              if(TableA[a] == pA && TableZ[a] == pZ){ //found matching Z and A
                  for(unsigned int m=a; m<TableMaterial.size(); m++){
                        if(TableMaterial[m] == material->GetName() && TableA[m] == pA && TableZ[m] == pZ){ //found matching Z,A and Material
                          index = m;
                          break;
                        }
                  }
              }
              if(index>=0) break;
          }
      }
      if(index>=0) break;
  }
  
  if(index>=0){
    LastZ=pZ;
    LastA=pA;
    LastMaterial=material;
    LastIndex=index;
  }

  return index;
}

// #########################################################################

   //Return stopping power from user-provided table
G4double StopSimElStopModel::GetDEDXfromTable(G4int index, G4double kineticEnergy){
  
  return ExternalLossTable[index].Value(kineticEnergy);
}

// #########################################################################

   //Read stopping power table for one ion-material couple
void StopSimElStopModel::ReadTable(G4String TableFile){
  // read energy loss table from file
  std::ifstream fi; 
  fi.open(TableFile); // open xsec file
          
  G4String OneLine;
  G4String matName;
  G4int pZ, pA;
  G4double En, Loss;
  G4bool oneread=false;

  istringstream isst;
  
  if(!fi.good()){ //file doesn't exist / cant't be found / can't be opened
    G4cout << "Cannot find / open file with energy loss table '" << TableFile << "'" << G4endl;
    
    G4ExceptionDescription ed;
    ed << "Cannot open energy loss table '" << TableFile << "'";
    G4Exception("ReadTable", "StopSim_ElTable", FatalException, ed);
    
  }
  
  std::vector<G4double> EntryEn;
  std::vector<G4double> EntryLoss;

  while(!fi.eof()){
    getline(fi, OneLine);
    //drop comments and empty lines
    if(OneLine.substr(0,1) == "#" || OneLine.length()==0) continue;
    
    isst.str(OneLine);
      // first entry
      if(!oneread){
          isst >> pZ >> pA >> matName;
          G4cout << "  El. stopping power for ion Z=" << pZ << ", A=" << pA << " in material '" << matName << "' loaded from file "<<TableFile << G4endl;
          oneread=true;
      }else{
          isst >> En >> Loss;
          EntryEn.push_back(En*MeV);
          EntryLoss.push_back(Loss*MeV*cm2/(0.001*g));
      }
     isst.clear();
  }
  fi.close();
  
   
  ///fill loss table vectors
  if(!oneread || EntryEn.empty()){
    G4ExceptionDescription ed;
    ed << "Energy loss table '" << TableFile << "' has no header line or no data points";
    G4Exception("ReadTable", "StopSim_ElTable", FatalException, ed);
  }
  StopSimReport::Instance()->RegisterTable(StopSimReport::kElectronic, pZ, pA, matName, TableFile,
      *std::min_element(EntryEn.begin(), EntryEn.end()),
      *std::max_element(EntryEn.begin(), EntryEn.end()), EntryEn.size());

  TableZ.push_back(pZ);
  TableA.push_back(pA);
  TableMaterial.push_back(matName);
  TableEmin.push_back(*std::min_element(EntryEn.begin(), EntryEn.end()));
  
  ExternalLossTable.push_back(StopSimFreeVector(EntryEn.size()+2, 0, 1*TeV));
  //an entry at zero energy
  ExternalLossTable.back().PutValues(0,0*eV, 0);
  for(unsigned int i=0; i<EntryEn.size(); i++){
    ExternalLossTable.back().PutValues(i+1,EntryEn[i], EntryLoss[i]);    
  }
  //an entry at 1 TeV
  ExternalLossTable.back().PutValues(EntryEn.size()+1,1.*TeV, EntryLoss.back());
}

// #########################################################################


void StopSimElStopModel::ComputeExternalRangeTables(){

  ExternalEnergyRangeTable.clear();
  ExternalRangeEnergyTable.clear();
  
  for(unsigned int c=0; c<TableMaterial.size(); c++){

      G4ParticleDefinition* theProjectile = G4ParticleTable::GetParticleTable()->GetIonTable()->GetIon(TableZ[c],TableA[c],0.);   // FindIon: only this thread's ions in MT
      G4double projMass=theProjectile -> GetPDGMass();
      
      //nuclean mass over projectile mass
      G4double massRatio = G4GenericIon::Definition()->GetPDGMass() / projMass;
      
      ///energy-range-table (range as funtion of energy)
      ExternalEnergyRangeTable.push_back(StopSimFreeVector(ExternalLossTable[c].GetVectorLength(),0,1*TeV));
      
      //zero range at zero energy
      ExternalEnergyRangeTable.back().PutValues(0, 0., 0.);

      //numberical integration binning
      G4int nBinsRange=100;
      G4double binLowerBoundary=0;
      G4double binUpperBoundary;  
      G4double binCenter;
      G4double deltaEn;
      G4double dedxValue;
      G4double range=0;
      G4double beta;

      //numerical integration of the ion range
      for(size_t i = 0; i < ExternalLossTable[c].GetVectorLength()-1; i++) {
	  if(i<ExternalLossTable[c].GetVectorLength()-1) deltaEn = (ExternalLossTable[c].GetLowEdgeEnergy(i+1) - binLowerBoundary)/nBinsRange;
	  else deltaEn=(1*TeV - binLowerBoundary)/nBinsRange;
	  binUpperBoundary = binLowerBoundary+deltaEn;
	  
	  for(size_t j = 0; j < nBinsRange; j++) {
	      binCenter = binLowerBoundary + 0.5 * deltaEn;
	      //beta=v/c=sqrt(1-m0²/m²) with m=m0+Ekin 
	      G4double beta=sqrt(1-(((projMass/MeV)*(projMass/MeV))/(((binCenter/MeV+projMass/MeV)*(binCenter/MeV+projMass/MeV)))));
	      
	      if(binCenter < TableEmin[c])	// below the table: Geant4 built-in, as during tracking
	        dedxValue = G4IonParametrisedLossModel::ComputeDEDXPerVolume(G4Material::GetMaterial(TableMaterial[c]), theProjectile, binCenter, DBL_MAX)*GetScaleFactor(beta);
	      else
	        dedxValue = ExternalLossTable[c].Value(binCenter)*GetScaleFactor(beta)*G4Material::GetMaterial(TableMaterial[c])->GetDensity();

	      if(dedxValue > 0.0) range += deltaEn / dedxValue;
	      
	      binLowerBoundary += deltaEn;
	      binUpperBoundary += deltaEn;
	  }
	  if(i<ExternalLossTable[c].GetVectorLength()-1) binLowerBoundary = ExternalLossTable[c].GetLowEdgeEnergy(i+1);
	  ExternalEnergyRangeTable.back().PutValues(i+1, binUpperBoundary, range);
      }

      ///range-energy-table (energy as funtion of range)
      G4double lowerRangeEdge = ExternalEnergyRangeTable.back().Value(0);
      G4double upperRangeEdge = ExternalEnergyRangeTable.back().Value(1*TeV);

      ExternalRangeEnergyTable.push_back(StopSimFreeVector(ExternalLossTable[c].GetVectorLength(),
						    lowerRangeEdge,
						    upperRangeEdge));

      for(size_t i = 0; i < ExternalLossTable[c].GetVectorLength(); i++) {
	  G4double energy = ExternalEnergyRangeTable.back().GetLowEdgeEnergy(i);
	  ExternalRangeEnergyTable.back().PutValues(i, ExternalEnergyRangeTable.back().Value(energy), energy);
      }  
  }
  
  RangeTablesComputed=true;
}

// #########################################################################

void StopSimElStopModel::PrintDEDXTable(
                   const G4ParticleDefinition* particle,  // Projectile (ion) 
                   const G4Material* material,  // Absorber material
                   G4double lowerBoundary,      // Minimum energy
                   G4double upperBoundary,      // Maximum energy
                   G4int nmbBins,               // Number of bins
                   G4bool logScaleEnergy) {     // Logarithmic scaling of energy

  G4double atomicMassNumber = particle -> GetAtomicMass();
  G4double materialDensity = material -> GetDensity();

  G4cout << "# dE/dx table for " << particle -> GetParticleName() 
         << " in material " << material -> GetName()
         << " of density " << materialDensity / g * cm3
         << " g/cm3"
         << G4endl
         << "# Projectile mass number A1 = " << atomicMassNumber
         << G4endl
         << "# ------------------------------------------------------"
         << G4endl;
  G4cout << "#"
         << std::setw(13) << std::right << "E"
         << std::setw(14) << "E/A1"
         << std::setw(14) << "dE/dx"
         << std::setw(14) << "1/rho*dE/dx"
         << G4endl;
  G4cout << "#"
         << std::setw(13) << std::right << "(MeV)"
         << std::setw(14) << "(MeV)"
         << std::setw(14) << "(MeV/µm)"
         << std::setw(14) << "(MeV*cm2/mg)"
         << G4endl
         << "# ------------------------------------------------------"
         << G4endl;

  G4double energyLowerBoundary = lowerBoundary;
  G4double energyUpperBoundary = upperBoundary; 

  if(logScaleEnergy) {

     energyLowerBoundary = std::log(energyLowerBoundary);
     energyUpperBoundary = std::log(energyUpperBoundary); 
  }

  G4double deltaEnergy = (energyUpperBoundary - energyLowerBoundary) / 
                                                           G4double(nmbBins);

  for(int i = 0; i < nmbBins + 1; i++) {

      G4double energy = energyLowerBoundary + i * deltaEnergy;
      if(logScaleEnergy) energy = std::exp(energy);

      G4double dedx = ComputeDEDXPerVolume(material, particle, energy, DBL_MAX);
      G4cout.precision(6);
      G4cout << std::setw(14) << std::right << energy / MeV
             << std::setw(14) << energy / atomicMassNumber / MeV
             << std::setw(14) << dedx / MeV * micrometer
             << std::setw(14) << dedx / materialDensity / (MeV*cm2/(0.001*g)) 
             << G4endl;
  }
}

/// #########################################################################
/// #####################            scaling            #####################
/// #########################################################################

void StopSimElStopModel::AddScalePoint(G4ThreeVector Value){
 std::vector<G4double> newPt;
 
 newPt.push_back(Value.x());
 newPt.push_back(Value.y());
 
 ScalePtVec.push_back(newPt);
}

// #########################################################################

void StopSimElStopModel::PrepareScaling(){
  sort (ScalePtVec.begin(), ScalePtVec.end());
    
  if(ScalePtVec[0][0]!=0.){
      std::vector<G4double> aVec;
      aVec.push_back(0.);
      aVec.push_back(ScalePtVec[0][1]);
      ScalePtVec.insert(ScalePtVec.begin(), aVec);
  }
   
  if((*(ScalePtVec.end()-1))[0]!=1.){
      std::vector<G4double> aVec;
      aVec.push_back(1.);
      aVec.push_back((*(ScalePtVec.end()-1))[1]);
      ScalePtVec.push_back(aVec);
  } 
    
  G4cout << "	Scaling the ELECTRONIC stopping power according to the following points:" <<G4endl;
  G4cout << "		beta	scaling (%)" << G4endl;
  for(unsigned int i=0; i < ScalePtVec.size(); i++){
        G4cout << std::fixed << std::setprecision(3) << "               "<<ScalePtVec[i][0]<<"  "<<ScalePtVec[i][1]<< G4endl;
  }
  
  ScaleFktComputed = true;

  for(int i=130; i>=70; i-=2){
	if(i<100) G4cout << " ";
	G4cout << i<<"%  |";
	for(double j=0; j<=0.2; j+=0.0025){
		if(int(GetScaleFactor(j)*100)<=i+1 && (GetScaleFactor(j)*100)>=i-1){
		  G4cout << "+";
		}else{
		  if(i==100){
		    G4cout << "-";
		  }else G4cout << " ";
		}
// 		G4cout << "  scaleFac=" << int(GetScaleFactor(j)*100) << " i=" << i << " j=" << j << " pos=" << pos << G4endl;
	}
// 	G4cout << "pos=" << pos <<" -> beta=" << pos*0.01<<G4endl;
	G4cout << G4endl;

  }
  G4cout << "      +|-------------------|-------------------|-------------------|-------------------|"<<G4endl;
  G4cout << "      ";
  for(int i=0; i < 5; i++){
	if(i<2) G4cout << " ";
        G4cout << std::fixed << std::setprecision(1) << i*5<<"%                 ";
  }
  G4cout << G4endl;
  
  //re-calculate range tables with scaled stopping powers
  ComputeExternalRangeTables();
}

// #########################################################################

G4double StopSimElStopModel::GetScaleFactor(const G4double beta){  
  if(ScalePtVec.size()){
    if(!ScaleFktComputed) PrepareScaling();
    
    unsigned int index=0;
    while(beta>ScalePtVec[index][0]){
	index++;
	if(index==(ScalePtVec.size()-1)) break;
    }
    if(index==0)index++;
     
    return (ScalePtVec[index-1][1] + (ScalePtVec[index][1]-ScalePtVec[index-1][1])*(beta-ScalePtVec[index-1][0])/(ScalePtVec[index][0]-ScalePtVec[index-1][0]))/100.;
  
  }else{
    return 1.;
  }
  
}
// #########################################################################

G4String StopSimElStopModel::HandOverReport(){
  std::ostringstream os;
  for(unsigned int c=0; c<TableZ.size(); c++){
    const G4Material* mat = G4Material::GetMaterial(TableMaterial[c], false);
    const G4ParticleDefinition* ion = G4IonTable::GetIonTable()->GetIon(TableZ[c], TableA[c], 0.);
    if(!mat || !ion) continue;
    const G4double E = TableEmin[c];
    const G4double unit = mat->GetDensity()*MeV*cm2/(0.001*g);
    const G4double tab = GetDEDXfromTable(c, E)*mat->GetDensity();
    const G4double g4 = G4IonParametrisedLossModel::ComputeDEDXPerVolume(mat, ion, E, DBL_MAX);
    char line[300];
    std::snprintf(line, sizeof line, "  %-5s Z=%-3d A=%-3d %-14s E=%-8.4g MeV  table %-10.4g Geant4 %-10.4g MeV/(mg/cm2)  table/Geant4 = %.3f\n",
                  "el.", TableZ[c], TableA[c], TableMaterial[c].c_str(), E/MeV,
                  tab/unit, g4/unit, g4>0 ? tab/g4 : 0.);
    os << line;
  }
  return os.str();
}
