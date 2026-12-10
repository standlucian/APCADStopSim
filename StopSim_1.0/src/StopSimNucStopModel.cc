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
// $Id: StopSimNucStopping.cc,v 0.1 2015-11-25 Christian Stahl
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
// First implementation: 30. 11. 2015
//
// Class description:
//    provides nuclear stopping powers for ions, either from external files
//    or from standard Geant4-class G4ICRU49NuclearStoppingModel for ions heavier than He
//
// =========================================================================== 

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

#include "StopSimNucStopModel.hh"
#include <algorithm>

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

using namespace std;

StopSimNucStopModel::StopSimNucStopModel(const G4String& nam) 
  : G4ICRU49NuclearStoppingModel(nam), thisLossFlucFlag(false)
{  
  
  //invoke scaling messenger
  sMessenger = new StopSimScaleNucDEDXMessenger(this);
  ScaleFktComputed = false;
  DoScale = false;
  
  thisG4pow = G4Pow::GetInstance();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

StopSimNucStopModel::~StopSimNucStopModel()
{}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

G4double StopSimNucStopModel::ComputeMyDEDXPerVolume(const G4Material* mat,
						   const G4ParticleDefinition* particle,
						   G4double kinEnergy,
						   G4double a){
  G4double nloss=0; 
  
  //Check if a Loss Table for this Ion/Material combination was provided by the user
  G4int index = GetLossTableIndex(mat, particle);
  
  if(index>=0 && kinEnergy >= TableEmin[index]){  //external table available and in range
    nloss = GetDEDXfromTable(index, kinEnergy)*mat->GetDensity();
    
    // (energy-)straggling, adapted from G4ICRU49NuclearStoppingModel
    if(thisLossFlucFlag){
	G4double rm, m1, m2, z1, z2;
	
	G4int pZ=static_cast<G4int>(particle->GetPDGCharge());  //projectile Z
	G4int pA=particle->GetBaryonNumber();    
	
	G4double fluc;
	
	m1 = particle->GetPDGMass()/CLHEP::amu_c2;
	m2 = mat->GetA()*mole/g;
	z1 = pZ;
	z2 = mat->GetZ();
	
	rm = (m1 + m2) * ( thisG4pow->Z23(z1) + thisG4pow->Z23(z2) );

	G4double er = 32.536 * m2 * kinEnergy/keV / ( z1 * z2 * rm ) ;  // reduced energy    
	G4double sig = 4.0 * m1 * m2 / ((m1 + m2)*(m1 + m2)*(4.0 + 0.197/(er*er) + 6.584/er));
	
	fluc=G4RandGauss::shoot(1.0,sig);
	nloss*=fluc;
    }
    
  }else{ //no external table, or below its lowest energy: use Geant4-class
    G4ICRU49NuclearStoppingModel::SetFluctuationFlag(thisLossFlucFlag);
    nloss = G4ICRU49NuclearStoppingModel::ComputeDEDXPerVolume(mat, particle, kinEnergy, a);
    G4ICRU49NuclearStoppingModel::SetFluctuationFlag(false);
  }
  
  //scale it?
  if(DoScale){
    //beta=v/c=sqrt(1-m0²/m²) with m=m0+Ekin 
    G4double beta=sqrt(1-((((particle -> GetPDGMass())/MeV)*((particle -> GetPDGMass())/MeV))/(((kinEnergy/MeV+(particle -> GetPDGMass())/MeV)*(kinEnergy/MeV+(particle -> GetPDGMass())/MeV)))));   
    nloss *= GetScaleFactor(beta);
    
  }
  
  return nloss;
}

// #########################################################################

void StopSimNucStopModel::PrintDEDXTable(
                   const G4ParticleDefinition* particle,  // Projectile (ion) 
                   const G4Material* material,  // Absorber material
                   G4double lowerBoundary,      // Minimum energy
                   G4double upperBoundary,      // Maximum energy
                   G4int nmbBins,               // Number of bins
                   G4bool logScaleEnergy) {     // Logarithmic scaling of energy

  G4double atomicMassNumber = particle -> GetAtomicMass();
  G4double materialDensity = material -> GetDensity();
  
  G4bool oldFlag=thisLossFlucFlag;
  thisLossFlucFlag=false;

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

      G4double dedx = ComputeMyDEDXPerVolume(material, particle, energy, DBL_MAX);
      G4cout.precision(6);
      G4cout << std::setw(14) << std::right << energy / MeV
             << std::setw(14) << energy / atomicMassNumber / MeV
             << std::setw(14) << dedx / MeV * micrometer
             << std::setw(14) << dedx / materialDensity / (MeV*cm2/(0.001*g)) 
             << G4endl;
  }
  
  thisLossFlucFlag=oldFlag;
}

// #########################################################################

void StopSimNucStopModel::CountStep(const G4Material* mat, const G4ParticleDefinition* p, G4double kinE)
{
  StopSimReport::Instance()->CountStep(StopSimReport::kNuclear, p, mat, GetLossTableIndex(mat, p), kinE);
}

// #########################################################################
/// #####################        external tables        #####################
/// #########################################################################

   //Read stopping power table for one ion-material couple
G4int StopSimNucStopModel::GetLossTableIndex(const G4Material* material, const G4ParticleDefinition* particle) {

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
G4double StopSimNucStopModel::GetDEDXfromTable(G4int index, G4double kineticEnergy){
  // Same convention as the electronic tables (StopSimElStopModel): linear from
  // zero at E=0 up to the first table point, linear interpolation inside the
  // table, last value held constant above it.
  // (Previously: below the first point the code read TableLoss[index][-1], out of
  // bounds; above the last point it extrapolated linearly, possibly below zero.)
  const std::vector<G4double>& E = TableEn[index];
  const std::vector<G4double>& L = TableLoss[index];
  if(E.empty()) return 0.;
  if(kineticEnergy <= E.front()) return L.front()*kineticEnergy/E.front();
  if(kineticEnergy >= E.back())  return L.back();

  // first table energy >= kineticEnergy (as before), interpolate from the point below
  std::size_t i = std::lower_bound(E.begin(), E.end(), kineticEnergy) - E.begin();
  return L[i-1] + (L[i]-L[i-1])/(E[i]-E[i-1])*(kineticEnergy-E[i-1]);
}

// #########################################################################

   //Read stopping power table for one ion-material couple
void StopSimNucStopModel::ReadTable(G4String TableFile){
  
  
  /// read energy loss table from file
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
    G4Exception("ReadTable", "StopSim_NucTable", FatalException, ed);
    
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
          G4cout << "  Nucl. stopping power for ion Z=" << pZ << ", A=" << pA << " in material '" << matName << "' loaded from file "<<TableFile << G4endl;
          oneread=true;
      }else{
          isst >> En >> Loss;
          EntryEn.push_back(En*MeV);
          EntryLoss.push_back(Loss*MeV*cm2/(0.001*g));
      }
     isst.clear();
  }
  fi.close();
  
  if(!oneread || EntryEn.empty()){
    G4ExceptionDescription ed;
    ed << "Energy loss table '" << TableFile << "' has no header line or no data points";
    G4Exception("ReadTable", "StopSim_NucTable", FatalException, ed);
  }
  StopSimReport::Instance()->RegisterTable(StopSimReport::kNuclear, pZ, pA, matName, TableFile,
      *std::min_element(EntryEn.begin(), EntryEn.end()),
      *std::max_element(EntryEn.begin(), EntryEn.end()), EntryEn.size());

  TableZ.push_back(pZ);
  TableA.push_back(pA);
  TableMaterial.push_back(matName); 
  TableEmin.push_back(*std::min_element(EntryEn.begin(), EntryEn.end()));
  TableEn.push_back(EntryEn);
  TableLoss.push_back(EntryLoss); 
  
//   ExternalLossTable.push_back(G4LPhysicsFreeVector(EntryEn.size()+2, 0, 1*TeV));
//   //an entry at zero energy
//   ExternalLossTable.back().PutValues(0,0*eV, 0);
//   for(unsigned int i=0; i<EntryEn.size(); i++){
//     ExternalLossTable.back().PutValues(i+1,EntryEn[i], EntryLoss[i]);    
//   }
//   //an entry at 1 TeV
//   ExternalLossTable.back().PutValues(EntryEn.size()+1,1.*TeV, EntryLoss.back());
  
}

/// #########################################################################
/// #####################            scaling            #####################
/// #########################################################################

void StopSimNucStopModel::AddScalePoint(G4ThreeVector Value){
 std::vector<G4double> newPt;
 
 newPt.push_back(Value.x());
 newPt.push_back(Value.y());
 
 ScalePtVec.push_back(newPt);
}

// #########################################################################

void StopSimNucStopModel::PrepareScaling(){
  sort (ScalePtVec.begin(), ScalePtVec.end());
    
  if(ScalePtVec[0][0]!=0.){
      std::vector<G4double> aVec;
      aVec.push_back(0);
      aVec.push_back(ScalePtVec[0][1]);
      ScalePtVec.insert(ScalePtVec.begin(), aVec);
  }
   
  if((*(ScalePtVec.end()-1))[0]!=1.){
      std::vector<G4double> aVec;
      aVec.push_back(1);
      aVec.push_back((*(ScalePtVec.end()-1))[1]);
      ScalePtVec.push_back(aVec);
  } 
    
  G4cout << "	Scaling the NUCLEAR stopping power according to the following points:" <<G4endl;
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
}

// #########################################################################

G4double StopSimNucStopModel::GetScaleFactor(const G4double beta){  
  if(ScalePtVec.size()){
    if(!ScaleFktComputed) PrepareScaling();
    
    unsigned int index=0;
    while(beta>ScalePtVec[index][0]){
	index++;
	if(index==(ScalePtVec.size()-1)) break;
    }
    if(index==0)index++;
 
    return (ScalePtVec[index-1][1] + (ScalePtVec[index][1]-ScalePtVec[index-1][1])*(beta-ScalePtVec[index-1][0])/(ScalePtVec[index][0]-ScalePtVec[index-1][0]))/100;
  
  }else return 1.;
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

// #########################################################################

G4String StopSimNucStopModel::HandOverReport(){
  std::ostringstream os;
  G4ICRU49NuclearStoppingModel::SetFluctuationFlag(false);   // deterministic: no random numbers
  for(unsigned int c=0; c<TableZ.size(); c++){
    const G4Material* mat = G4Material::GetMaterial(TableMaterial[c], false);
    const G4ParticleDefinition* ion = G4IonTable::GetIonTable()->GetIon(TableZ[c], TableA[c], 0.);
    if(!mat || !ion) continue;
    const G4double E = TableEmin[c];
    const G4double unit = mat->GetDensity()*MeV*cm2/(0.001*g);
    const G4double tab = GetDEDXfromTable(c, E)*mat->GetDensity();
    const G4double g4 = G4ICRU49NuclearStoppingModel::ComputeDEDXPerVolume(mat, ion, E, DBL_MAX);
    char line[300];
    std::snprintf(line, sizeof line, "  %-5s Z=%-3d A=%-3d %-14s E=%-8.4g MeV  table %-10.4g Geant4 %-10.4g MeV/(mg/cm2)  table/Geant4 = %.3f\n",
                  "nuc.", TableZ[c], TableA[c], TableMaterial[c].c_str(), E/MeV,
                  tab/unit, g4/unit, g4>0 ? tab/g4 : 0.);
    os << line;
  }
  return os.str();
}
