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
// * This  code  implementation is the result of  the  fixed and *
// * technical work of the GEANT4 collaboration.                      *
// * By using,  copying,  modifying or  distributing the software (or *
// * any work based  on the software)  you  agree  to acknowledge its *
// * use  in  resulting  fixed  publications,  and indicate your *
// * acceptance of all terms of the Geant4 Software license.          *
// ********************************************************************
//
//      ---------------- G4TransferReaction -----------------
//                 by Christian Stahl, Mai 2012
// --------------------------------------------------------------------


#include "G4TransferReaction.hh"
#include "G4Threading.hh"
#include "G4Event.hh"
#include "G4EventManager.hh"
#include "StopSimDiagnostics.hh"
#include "StopSimReport.hh"

#include <algorithm>
#include <cstdio>
#include <map>
#include <sstream>


using std::istringstream;


struct xsecdataTransfer{
    G4double angle;	//CM Scattering angle of the Projectile
    G4double xsec;	//make this an array if more than 1 excited states are considered
};

struct xsecentryTransfer{
    std::vector<xsecdataTransfer> xsec;
    G4double en;
    G4double xsec_sum;
    G4double inv_mfp;
};

std::vector<G4TransferReaction::Sampled> G4TransferReaction::sSampled;
std::mutex G4TransferReaction::sCountersMutex;

void G4TransferReaction::ResetCounters()
{
  std::lock_guard<std::mutex> lock(sCountersMutex);
  sSampled.clear();
}


// Constructor
G4TransferReaction::G4TransferReaction(const G4String& processName):
  G4VDiscreteProcess(processName, fHadronic)
{
  //initilializing some standart values, can be changed via macro
  TwoPi=8*atan2(1,1);
  deg2rad=TwoPi/360.;
  VerboseLevel = 0;
  prevMat=0;
  id=-1;
  Enhance=1;
  messenger = new StopSimTransferMessenger(this);
  WriteOutKinematics = false;
  if(WriteOutKinematics){
	G4cout <<"Syntax in kinematic file 'kin.dat' (P-> Projectile, R->Recoil):"<<G4endl;
	G4cout <<"Ptheta(lab)[°] <> Rtheta(lab)[°] <> Ptheta(COM)[°] <> Eout-Ein[MeV] <> PkinE[MeV] <> RkinE[MeV] <> beamE[MeV]"<<G4endl;
  }
  
  XSecFile="";
  
}

// Destructor
G4TransferReaction::~G4TransferReaction() {
  delete messenger;
}


G4bool G4TransferReaction::IsApplicable(const G4ParticleDefinition& particle) 
{

G4int Z=static_cast<G4int>(particle.GetPDGCharge());
  	G4int A=particle.GetBaryonNumber();
///
//   G4cout<<"***>>G4InelasticCoulombScattering::IsApplicable: PDG="<<particle.GetPDGEncoding()<<", A="
//        <<A<<", Z="<<Z<<G4endl;
///

  	if      (particle == *( G4Deuteron::Deuteron()     )) return true;
  	else if (particle == *( G4Alpha::Alpha()           )) return true;
  	else if (particle == *( G4Triton::Triton()         )) return true;
  	else if (particle == *( G4He3::He3()               )) return true;
  	else if (particle == *( G4GenericIon::GenericIon() )) return true;
  	else if (Z > 0 && A > 0)                              return true;

  return false;
}
	
void G4TransferReaction::ReadXSecTable(){
  const G4bool talk = G4Threading::IsMasterThread();   // every thread reads the table: print once
  
if(talk) G4cout << "TRANSFER will use the following masses:"<<G4endl;
if(talk) G4cout << "     projectile/beam (Z="<< std::fixed << std::setprecision(3)<<beamZ<<", A=" << beamA << "):\t"<<NucProp.GetNuclearMass(beamA, beamZ)/MeV << " MeV/c²"<<G4endl;
if(talk) G4cout << "     beam-like recoil (Z="<<beamZ + (targetZ-recoilZ)<<", A=" << beamA + (targetA-recoilA)<< "):\t"<<NucProp.GetNuclearMass(beamA + (targetA-recoilA), beamZ + (targetZ-recoilZ))/MeV <<" MeV/c²"<<G4endl;
if(talk) G4cout << "     target ion (Z="<<targetZ<<", A=" << targetA << "):\t\t"<<NucProp.GetNuclearMass(targetA, targetZ)/MeV <<" MeV/c²"<< G4endl;
if(talk) G4cout << "     target-like recoil (Z="<<recoilZ<<", A=" << recoilA << "):\t"<<NucProp.GetNuclearMass(recoilA, recoilZ)/MeV <<" MeV/c²"<< G4endl;
if(talk) G4cout << "     _______________________________________" << G4endl;
if(talk) G4cout << "     --> resulting Q-Value: " << (NucProp.GetNuclearMass(beamA, beamZ)+NucProp.GetNuclearMass(targetA, targetZ)-NucProp.GetNuclearMass(beamA + (targetA-recoilA), beamZ + (targetZ-recoilZ))-NucProp.GetNuclearMass(recoilA, recoilZ))/keV << "keV" << G4endl << G4endl;

//define ejectile and recoil
    theEjectileDefinition = G4ParticleTable::GetParticleTable()->GetIonTable()->GetIon(beamZ + (targetZ-recoilZ), beamA + (targetA-recoilA),0);
    theRecoilDefinition = G4ParticleTable::GetParticleTable()->GetIonTable()->GetIon(recoilZ,recoilA,0);
  
  
if(talk) G4cout << "TRANSFER::ReadXSecTable XSEC from file " << XSecFile << G4endl;
	ParseXSecFile(XSecFile);
	{	// angle-sampling check in the end-of-run summary
		std::vector<G4double> tE, tA;
		GetTableGrid(tE, tA);
		StopSimDiagnostics::Instance()->SetTransferTable(tE, tA, fAboveMax, fTableAngleRecoil);
	}

	for(unsigned int i=0; i<xsecTable.size(); i++){
		xsecTable[i].xsec_sum = 0.;
		//no solid angle weighting: differential cross section in the cross section table (as given in the file) is weighted,
		//that means that every angular bin in the cross section table contains the diffrential cross section integrated over the angular bin
		for(unsigned int j=0; j<xsecTable[i].xsec.size(); j++){
			xsecTable[i].xsec_sum += xsecTable[i].xsec[j].xsec*TwoPi;
		}
		// with solid angle weighting:
			/*if(xsecTable[i].xsec.size()>1){
				xsecTable[i].xsec_sum = xsecTable[i].xsec[0].xsec*std::sin(xsecTable[i].xsec[0].angle/rad)*0.5*(xsecTable[i].xsec[1].angle/rad-xsecTable[i].xsec[0].angle/rad)*TwoPi;
				for(unsigned int j=1; j<xsecTable[i].xsec.size()-1; j++){
					G4double tstart=0.5*(xsecTable[i].xsec[j].angle/degree-xsecTable[i].xsec[j-1].angle/degree);
					G4double tstop=0.5*(xsecTable[i].xsec[j+1].angle/degree-xsecTable[i].xsec[j].angle/degree);
					xsecTable[i].xsec_sum += xsecTable[i].xsec[j].xsec*std::sin(xsecTable[i].xsec[j].angle/rad)*(tstop+tstart)*deg2rad*TwoPi;
				}
				xsecTable[i].xsec_sum += xsecTable[i].xsec[xsecTable[i].xsec.size()-1].xsec*std::sin(xsecTable[i].xsec[xsecTable[i].xsec.size()-1].angle/rad)*0.5*(xsecTable[i].xsec[xsecTable[i].xsec.size()-1].angle/rad-xsecTable[i].xsec[xsecTable[i].xsec.size()-2].angle/rad)*TwoPi;
			}else xsecTable[i].xsec_sum = xsecTable[i].xsec[0].xsec*2*TwoPi;*/
	}

if(xsecTable.size()>0){
  if(talk) G4cout << "TRANSFER::ReadXSecTable finsihed. Read XSecs for " << xsecTable.size() << " energies and " <<xsecTable[0].xsec.size() << " angles"<<G4endl;
 
  G4int nEbins=G4int(xsecTable.size());
  G4double* E_vals = new G4double[nEbins];
  
  G4int nTbins=G4int(xsecTable[0].xsec.size());
  G4double* T_vals = new G4double[nTbins];
  
  for(int i=0; i<nEbins; i++){
    E_vals[i]=xsecTable[i].en*MeV;
  }
  for(int i=0; i<nTbins; i++){
    T_vals[i]=xsecTable[0].xsec[i].angle/deg2rad*degree;
  }
  
  std::vector<std::vector<G4double> > diffXsec;
  std::vector<G4double> diffXsec_E;
  
  //create vector with differential cross section for creating the histogram
  for(int en=0; en<nEbins; en++){
    for(int theta=0; theta<nTbins; theta++){			    
      diffXsec_E.push_back(xsecTable[en].xsec[theta].xsec);
    }
    diffXsec.push_back(diffXsec_E);
    diffXsec_E.clear(); 
  }

//   create histogramm with cross sections
  StopSimHisto::getInstance()->XSecHistoTransfer(nEbins, E_vals, nTbins, T_vals, beamZ, beamA, targetZ, targetA, diffXsec);
  
  delete[] E_vals;
  delete[] T_vals;
  
}else G4cout << "TRANSFER::ReadXSecTable NOT READ!" << G4endl;


}



void G4TransferReaction::AddMaterial(G4Material* newMat){
  
  
    KnownMaterials.push_back(newMat);
    id=KnownMaterials.size()-1;
    
    //no reactions in vacuum
    if(newMat->GetName() == "Vacuum"){
      TargetIsoDens.push_back(0.);
      return;
    }
  
    //number of elements in the material
    G4int nE=prevMat->GetNumberOfElements(); 
    
	const G4double* NOfNucPerVolume = prevMat->GetVecNbOfAtomsPerVolume();
	const G4ElementVector* ElementVector = prevMat->GetElementVector();
	G4IsotopeVector** IsoVec = new G4IsotopeVector*[nE]; //Array to be filled with pointers to element i's Isotope Vector
	G4double** AbundanceVec = new G4double*[nE];
	
	G4double ThisTargetDensity=0.;
	for(int i=0; i<nE; i++){
			IsoVec[i]=(*ElementVector)[i]->GetIsotopeVector();
			AbundanceVec[i] = (*ElementVector)[i]->GetRelativeAbundanceVector();
			if(VerboseLevel>0) G4cout << "TRANSFER::GMFP: Element "<<i+1<<" is " << (*ElementVector)[i]->GetName() << " having "<< std::fixed << std::setprecision(3) << NOfNucPerVolume[i]*cm3 <<" Atoms/cm³ and " << G4int((*IsoVec[i]).size())<< " stable isotopes" <<G4endl;
				for(int j=0; j<G4int((*IsoVec[i]).size()); j++){
					if((*IsoVec[i])[j]->GetZ() == targetZ && (*IsoVec[i])[j]->GetN() == targetA){
						ThisTargetDensity=NOfNucPerVolume[i]*AbundanceVec[i][j];
						if(VerboseLevel>1) G4cout << "THIS IS THE TRANSFER NUCLEUS!" << G4endl;
					}
					if(VerboseLevel>0) G4cout << "             " << j+1 <<": " << (*IsoVec[i])[j]->GetName() << " with Z=" <<(*IsoVec[i])[j]->GetZ()<<", A="<< (*IsoVec[i])[j]->GetN()<<", relative Abundance "<< std::fixed << std::setprecision(3) <<AbundanceVec[i][j]<< G4endl;
				}
	
	}
	delete IsoVec;
	delete AbundanceVec;
	
    TargetIsoDens.push_back(ThisTargetDensity);
}



// output of the function must be in units of length! L=1/sig_V,sig_V=SUM(n(j,i)*sig(j,i)),
// where n(i,j) is a number of nuclei of the isotop j of the element i in V=1(lengtUnit^3)
// ********** All CHIPS cross sections are calculated in the surface units ************
G4double G4TransferReaction::GetMeanFreePath(const G4Track& aTrack, G4double,
                                           G4ForceCondition* Fc)
{
//  //reject interaction in other layer than layer 1
//  if(aTrack.GetVolume()->GetName()!="Target1"){
// 	return DBL_MAX;
//  }

 // Allow this process for Primaries only
 if(aTrack.GetParentID()!=0) return DBL_MAX;

  // static const G4double mProt = G4Proton::Proton()->GetPDGMass()/MeV;// proton Mass in MeV
 G4double inv_MFP = 0; 	//inverse mean free path -> will contain sums of partial inverse mfp's for the present isotopes
 G4double mfp=0;	// mean free path

  *Fc = NotForced;   //Force Condition NotForced means: PostStepDoIt of this process is not forced unless this process limits the step, i.e. this process was chosen to happen next

/// ///////////////////////////////// ///
/// collect information on projectile
/// ///////////////////////////////// ///

  const G4DynamicParticle* projectile = aTrack.GetDynamicParticle();
  G4ParticleDefinition* projectileDefinition=projectile->GetDefinition();
  //Can process be applied to this particle?
  if( !IsApplicable(*projectileDefinition)) G4cout<<"-Warning-G4TransferReaction::GetMeanFreePath: notImplementedParticle"<<G4endl;
	//Projectile mass and charge number, kinetic energy
  	G4int pZ=static_cast<G4int>(projectileDefinition->GetPDGCharge());
  	G4int pA=projectileDefinition->GetBaryonNumber();
	G4double pKinE= projectile->GetKineticEnergy(); 


/// //////////////////
  /// q-value vs. eKin - criterium?
/// //////////////////
//   if(pKinE<=ExE) return DBL_MAX;

  if(VerboseLevel>3) G4cout << "TRANSFER::GMFP: Projectile: Z="<<pZ<<" A="<<pA<<" ("<<projectileDefinition->GetParticleName()<<"), E="<<pKinE/MeV<<"MeV"<<G4endl;

/// ////////////////////////////////////////////
/// Block collecting information on target and calculate mean free paths if necessary
/// ////////////////////////////////////////////
// check wether material is in the list in vector 'KnownMaterials'. If not, collect data on it and save list of Isotopes present in this material with their Z,A and nucleus density in the vector Isotopes[i][j] where i is the id of the material (to be found from vector KnownMaterials[i], numbering is same for both, and j refers to the different isotopes. Get number of Isotopes in Material i with Isotopes[i].size()
  
  if(prevMat==0 || prevMat != aTrack.GetMaterial()){
    prevMat = aTrack.GetMaterial();
    id=-1;
    for(int i=0; i<G4int(KnownMaterials.size()); i++){
	if(KnownMaterials[i]==prevMat){ 
		id=size_t(i);
		if(VerboseLevel>1) G4cout<<"COULEX::GMFP: Material " << prevMat->GetName() <<" is known (id " <<id<<")."<<G4endl;
	}
    }
    if(id==-1){  //current Material not yet in the list
      
        if(G4Threading::IsMasterThread()) G4cout << "TRANSFER::GMFP: Calculating cross sections for projectile " << projectileDefinition->GetParticleName()<<" in material "<<  prevMat->GetName() << G4endl;
	if(VerboseLevel>1) G4cout<<"COULEX::GMFP: Material " << prevMat->GetName() <<" is unknown and consists of " <<prevMat->GetNumberOfElements()<<" Element(s)"<<G4endl;
	AddMaterial(prevMat);
    }

  }else{
	 if(VerboseLevel>1) G4cout<<"COULEX::GMFP: Still in Material " << prevMat->GetName() <<" (id " <<id<<")"<<G4endl;
  }


  //array with energies in the cross section tables
  if(xsecTable.size()==0){
      ReadXSecTable();
      if(xsecTable.size()==0){
	G4cout << "No transfer cross section table available!" << G4endl;
	return DBL_MAX;
      }
  }
  
  //isotope for transfer reaction not contained in current target material?
  if(TargetIsoDens[id]==0.) return DBL_MAX;
  
  
  
/// //////////////////////////////////////////////////////////// ///
/// Calculate mean free path for current energy by interpolation ///
/// //////////////////////////////////////////////////////////// ///

	G4int iE0, iE1;
	EnergyBracket(pKinE, iE0, iE1);	//outside the table: clamped to the edge value

	//linear interpolation of inverse mean free path for each isotope in this material
	//with f(E)->inverse MFP at Energy E, E0 energy of the sample with first energy smaller than pKinE (index idE-1), E1 energy of the sample with first energy bigger than pKinE (index idE):
	//f(E)=f(E0)+(f(E1)-f(E0))/(E1-E0)*(E-E0)

	if(VerboseLevel>3){G4cout <<"TRANSFER::GMFP: Interpolating for pKinE="<< std::fixed << std::setprecision(3)<<pKinE/MeV<<"MeV: bracket "<<iE0<<"-"<<iE1<<", E[idE-1]="<<  xsecTable[iE0].en/MeV; if(iE1!=iE0) G4cout <<"MeV, E[idE]="<< xsecTable[iE1].en/MeV;
	  G4cout<<G4endl;
	  G4cout <<"           xsec[idE-1]="<<  (1/xsecTable[iE0].xsec_sum)/millibarn; 
	  if(iE1!=iE0) G4cout <<std::scientific << std::setprecision(1)<<"mbarn, xsec[idE]="<< (1/xsecTable[iE1].xsec_sum)/millibarn;
	  G4cout<<G4endl;
	}
	
	if(iE0==iE1) inv_MFP=TargetIsoDens[id]*xsecTable[iE0].xsec_sum;
	else inv_MFP=TargetIsoDens[id]*(xsecTable[iE0].xsec_sum + ((xsecTable[iE1].xsec_sum-xsecTable[iE0].xsec_sum)/(xsecTable[iE1].en-xsecTable[iE0].en))*(pKinE-xsecTable[iE0].en));
                
	if(VerboseLevel>3) G4cout << " interpolated mfp="<<std::scientific << std::setprecision(1)<<(1/inv_MFP)/micrometer<<"µm"<<G4endl; 
	inv_MFP*=Enhance;		//Apply Enhancement factor set via the macro
	if(VerboseLevel>3){
		G4cout << "TRANSFER::GMFP: MFP="<<std::scientific << std::setprecision(1) << (1/inv_MFP)/micrometer << "µm";
        	if(Enhance!=1) G4cout <<", cross section was enhanced by a factor of "<< std::fixed<<Enhance << G4endl;
	}

   mfp=1/inv_MFP;
   if(mfp>DBL_MAX) return DBL_MAX;
   else return mfp;

     //return 0.001*nanometer;  //dummy output: forcing reaction
}


/// ///////////////////////////////////// ///
/// Post Step Do It: Generate Final state ///
/// ///////////////////////////////////// ///
G4VParticleChange* G4TransferReaction::PostStepDoIt(const G4Track& track, const G4Step& step)
{
//variables needed here
    std::vector<G4double> inv_mfp_vec;	//in entry #i: sum of interpolated inverse MFP's up to isotopes #i in this material
    G4double max_xsec=0;	//maximum differential cross section of an angle bin at this projectile energy
    G4double rnd2;
    G4double rnd1;
    G4double pAngleTheta;	//projectile polar angle in CM System
    G4double pAnglePsi;		//projectile polar angle in Lab System 
    G4double tAnglePsi;		//target (recoil) polar angle in Lab System
    G4double pAnglePhi;		//projectile azimuthal in Lab System (arbitary if no polarisation)
    G4double tAnglePhi;  	//recoil azimuthal in Lab System (arbitary if no polarisation) = pAnglePhi+180°
    G4double pKinE;		//projectile kinetic Energy before scattering off target nucleus in Lab System
    G4double pKinEScat;		//projectile kinetic Energy after scattering off target nucleus in Lab System
    G4double tKinEScat;		//target (recoil) kinetic energy in Lab system

/// Information on projectile
    const G4DynamicParticle* projectile = track.GetDynamicParticle();	//pointer to Projectile
    G4ParticleDefinition* projectileDefinition=projectile->GetDefinition();
    pKinE= projectile->GetKineticEnergy(); 				//projectile kinetic Energy
    G4ParticleMomentum pDir = projectile->GetMomentumDirection();	//projectile direction: It is a unit three-vector
    //G4double Momentum = projectile->GetTotalMomentum(); 		//Momentum
    G4int pZ=static_cast<G4int>(projectileDefinition->GetPDGCharge());  //projectile Z
    G4int pA=projectileDefinition->GetBaryonNumber();			//projectile A
    if(VerboseLevel>1) G4cout << "TRANSFER::PSDI: Projectile Z="<<pZ<<", A="<<pA<<", Ekin="<< std::fixed << std::setprecision(3)<<pKinE/MeV<<"MeV"<<G4endl;

/// Information on Target
    //Target Material cannot have changed since MFP was calculated last time (it's recalculated at material boundaries)
    // -> we are in the material prevMat with index 'id' in the KnownMaterials and Isotope vector
    // Sample on what Isotope in this Material to scatter off weighted by the MFP's for the distinct isotopes

	G4int iE0, iE1;
	EnergyBracket(pKinE, iE0, iE1);	//outside the table: clamped to the edge value
    {
      const G4Event* ev = G4EventManager::GetEventManager()->GetConstCurrentEvent();
      std::lock_guard<std::mutex> lock(sCountersMutex);
      sSampled.push_back({ev ? long(ev->GetEventID()) : 0L, pKinE});
    }

    //linear interpolation of inverse mean free path for each isotope in this material
    //with f(E)->inverse MFP at Energy E, E0 energy of the sample with first energy smaller than pKinE (index idE-1), E1 energy of the sample with first energy bigger than pKinE (index idE):
    //f(E)=f(E0)+(f(E1)-f(E0))/(E1-E0)*(E-E0)

    // array of interpolated cross section per angle bin
    xsecdataTransfer aDatum;
    std::vector<xsecdataTransfer> xsec_interpol (xsecTable[0].xsec.size(), aDatum);

    for(unsigned int i=0; i<xsecTable[0].xsec.size(); i++){
	xsec_interpol[i].angle=xsecTable[iE1].xsec[i].angle;
	//interpolate cross section:
	if(iE0==iE1) xsec_interpol[i].xsec=xsecTable[iE0].xsec[i].xsec;
	else xsec_interpol[i].xsec=xsecTable[iE0].xsec[i].xsec + (xsecTable[iE1].xsec[i].xsec-xsecTable[iE0].xsec[i].xsec)*(pKinE-xsecTable[iE0].en)/(xsecTable[iE1].en - xsecTable[iE0].en);

	//find maximum differential cross section among all angles theta
	if(xsec_interpol[i].xsec>max_xsec)max_xsec=xsec_interpol[i].xsec;

	if(VerboseLevel>1)G4cout << "TRANSFER::PSDI: angle: " << std::fixed << std::setprecision(3)<< xsec_interpol[i].angle/degree << "°, interpolated: " << std::fixed << std::setprecision(3)<< xsecTable[iE0].xsec[i].xsec/millibarn<<"mb + ("<< std::fixed << std::setprecision(3)<<xsecTable[iE1].xsec[i].xsec/millibarn<<"mb - "<<xsecTable[iE0].xsec[i].xsec/millibarn<<"mb) * "<< std::fixed << std::setprecision(3)<<(iE0==iE1 ? 0. : (pKinE-xsecTable[iE0].en)/(xsecTable[iE1].en - xsecTable[iE0].en))<<"="<< std::fixed << std::setprecision(3)<<xsec_interpol[i].xsec/millibarn<<"mb"<<G4endl;
    }

/// pick projectile scattering angle (CMS)
// notice: target angle in CMS is necessarily projectile angle - Pi
// lab angles are with respect to the direction of motion of the projectile before scattering

    //pick angle bin according to differential cross section distribution
	G4int idT;
	

    do{
	rnd2=max_xsec*G4UniformRand();	//random double between 0 and the maximum cross section per angle for this energy
	//random angle between 0 and 180, or up to the table's last angle if the cross-section is 0 above it
	rnd1=(fAboveMax==0 ? fMaxAngle : 180)*G4UniformRand();
	idT=0;	//store index of first angle bin with angle higher than rnd1
	if(xsec_interpol.size() > 1){
		while(rnd1>xsec_interpol[idT].angle/degree && idT < G4int(xsec_interpol.size())-1){
			 idT++;	//store index of first Energy bin with Energy higher than pKinE
		}
	}

	if(idT<0){
		idT=0;
	}else if(idT>=G4int(xsec_interpol.size())){
		idT = xsec_interpol.size()-1;
	}	
    }while(rnd2>xsec_interpol[idT].xsec);

    //find particle polar angle in CM system
    pAngleTheta=rnd1*degree;	//random angle within the bin just chosen
    if(pAngleTheta/degree<0) pAngleTheta=0;
    if(pAngleTheta/degree>180) pAngleTheta=180*degree;
    
    {
      std::vector<G4double> xs(xsec_interpol.size());
      for(size_t i=0; i<xs.size(); i++) xs[i]=xsec_interpol[i].xsec;
      StopSimDiagnostics::Instance()->TransferSampled(pKinE/MeV, pAngleTheta/degree, xs);
    }
    // the table may give the recoil's CM angle; the kinematics below need the ejectile's
    if(fTableAngleRecoil) pAngleTheta = 180*degree - pAngleTheta;
    if(VerboseLevel>1) G4cout << "	      CM projectile polar scattering angle is "<< std::fixed << std::setprecision(3)<<pAngleTheta/degree<<"° (bin #" << idT <<")"<<G4endl;

    pAnglePhi = 360*G4UniformRand()*degree; 	//projectile azimuthal angle phi is arbitary (no polarisation involved)
    if(pAnglePhi/degree > 180)tAnglePhi = pAnglePhi-180*degree;		//recoil will get azimuthal angle pAnglePhi+180° to conserve momentum
    else tAnglePhi = pAnglePhi+180*degree;

/// Calculate kinematics in Lab system
    //formulas taken from A.M.Baldin, W.L. Goldanksij, L.L. Reosenthal: "Kinematik der Kernreaktionen", Akademie-Verlag Berling, 1963

    G4double V2, Ei, pi2, pi, Eg, Eg2, EgCOM2, A1, A2, rho1, rho2, mi, mi2, mii, m1, m1_2, m2, m2_2, t1cos, t2cos;
    G4double pEg, tEg;

    G4int newPz, newPa;

    newPz = pZ + (targetZ-recoilZ);
    newPa = pA + (targetA-recoilA);

    mi = NucProp.GetNuclearMass(pA, pZ)/MeV;	//projectile / beam ion mass before transfer
    mi2 = mi*mi;
    mii = NucProp.GetNuclearMass(targetA, targetZ)/MeV;	//target nucleus mass before TRANSFER
    m1=NucProp.GetNuclearMass(newPa, newPz)/MeV+ExE/MeV;	//beam-like recoil mass after transfer (gains 'weight' by excitation)
    m1_2=m1*m1;
    m2=NucProp.GetNuclearMass(recoilA, recoilZ)/MeV;            //target-like recoil mass after transfer
    m2_2=m2*m2;
    Ei = pKinE/MeV+mi;			//projectile initial total energy
    pi2 = Ei*Ei - mi2;	//projectile initial momentum
    pi = std::sqrt(pi2);
    Eg=Ei+mii;				//total energy in lab system
    Eg2 = Eg*Eg;
    V2=pi2/Eg2;				//a factor
    EgCOM2 = Eg2*(1-V2);		//total energy in COM system
    A1=Eg2-pi2+m1_2-m2_2;		//a factor
    A2=Eg2-pi2+m2_2-m1_2;		//a factor

    rho1=std::sqrt(Ei*Ei-mi2)*A1/(Eg*std::sqrt(A1*A1-4*EgCOM2*m1_2));
    rho2=std::sqrt(Ei*Ei-mi2)*A2/(Eg*std::sqrt(A2*A2-4*EgCOM2*m2_2));

    pAnglePsi  = std::atan(std::sin(pAngleTheta/rad)*std::sqrt(1-V2) / (std::cos(pAngleTheta/rad)+rho1))*rad;
    if(pAnglePsi<0)pAnglePsi+=180*degree;	//force positive angles: atan gives angles between -90° and 90°, I want between 0° and 180°
    t1cos = std::cos(pAnglePsi/rad);
        
    tAnglePsi  = std::atan(std::sin(pAngleTheta/rad)*std::sqrt(1-V2) / ((-1.0)*std::cos(pAngleTheta/rad)+rho2))*rad;
    if(tAnglePsi<0)tAnglePsi+=180*degree;	//force positive angles: atan gives angles between -90° and 90°, I want between 0° and 180°
    t2cos = std::cos(tAnglePsi/rad);
        
    if(VerboseLevel>0) G4cout << "TRANSFER::PSDI: Projectile lab polar angle: "<< std::fixed << std::setprecision(3)<<pAnglePsi/degree<<"°, recoil lab polar angle: "<<std::fixed << std::setprecision(3)<<tAnglePsi/degree<<"°"<<G4endl<<"	      Projectile lab azimuthal angle: "<< std::fixed << std::setprecision(3)<<pAnglePhi/degree<<"°, recoil lab azimuthal angle: "<< std::fixed << std::setprecision(3)<<tAnglePhi/degree<<"°"<<G4endl;

    //projectile and recoil lab total energies after scattering
    
    //Take care of branching in inverse kinematics: occurs if rho1,2>1. 
    //Branching means there are 2 COM angles for 1 LAB angle. The branches 
    //merge at the point where the lab angle as a function of the COM angle is maximum.
    //If branching occurs, for angles below and above the critical angle (where the branches merge)
    //different signs have to be used in the energy formula.
          
    G4double pAngleMaxCOM = acos(-1./rho1)*rad;
  // 	  G4double pAngleMaxLAB = atan(sin(pAngleMaxCOM/rad)*sqrt(1-V2) / (cos(pAngleMaxCOM/rad)+rho1))*rad; 
    
    G4double tAngleMaxCOM = acos(1./rho2)*rad;
  // 	  G4double tAngleMaxLAB = atan(sin(tAngleMaxCOM/rad)*sqrt(1-V2) / (((-1.)*cos(tAngleMaxCOM/rad))+rho2))*rad; 
    
  // 	  G4double pAngleCrit = atan(sin(tAngleMaxCOM/rad)*sqrt(1-V2) / (cos(tAngleMaxCOM/rad)+rho1))*rad; 
  // 	  G4double tAngleCrit = atan(sin(pAngleMaxCOM/rad)*sqrt(1-V2) / (((-1.)*cos(pAngleMaxCOM/rad))+rho2))*rad; 

    
    if(rho1>1 && pAngleTheta>pAngleMaxCOM){		//branching for beam-like particle?
	    pEg = A1*Eg - pi*t1cos*std::sqrt(A1*A1 -4*m1_2*(Eg2 - pi2*t1cos*t1cos));
    }else{
	    pEg = A1*Eg + pi*t1cos*std::sqrt(A1*A1 -4*m1_2*(Eg2 - pi2*t1cos*t1cos));
    }
    if(rho2>1 && pAngleTheta<tAngleMaxCOM){		//branching for target-like particle?
	    tEg = A2*Eg - pi*t2cos*std::sqrt(A2*A2 -4*m2_2*(Eg2 - pi2*t2cos*t2cos));
    }else{
	    tEg = A2*Eg + pi*t2cos*std::sqrt(A2*A2 -4*m2_2*(Eg2 - pi2*t2cos*t2cos));
    }

    pEg /= 2*(Eg2 - pi2*t1cos*t1cos);
    tEg /= 2*(Eg2 - pi2*t2cos*t2cos);
    
    pKinEScat=(pEg-m1)*MeV;
    tKinEScat=(tEg-m2)*MeV;
    
    if(VerboseLevel>0)G4cout << "TRANSFER::PSDI: recoil kinetic Energy: " << std::fixed << std::setprecision(3)<< tKinEScat/MeV <<"MeV, scattered projectile kinetic Energy: "<< std::fixed << std::setprecision(3)<<pKinEScat/MeV<<"MeV, Q=" << pKinE/MeV - tKinEScat/MeV - pKinEScat/MeV<<"MeV"<<G4endl;    

     // a file showing the kinematics of the reaction

     if(WriteOutKinematics){
	std::ofstream of("kine.dat", std::ios::app); // output file
	of << pAnglePsi/degree << "	"<< tAnglePsi/degree << "	"<< pAngleTheta/degree<<"	"<<pKinEScat/MeV+tKinEScat/MeV + ExE/MeV - pKinE/MeV<<"	"<<pKinEScat/MeV<<"	"<<tKinEScat/MeV<<"	" << pKinE/MeV<<std::endl;
	of. close();
     }
    
/// Init particle change
    aParticleChange.Initialize(track);
//     G4TouchableHandle trTouchable = track.GetTouchableHandle();
    
/// Create ejectile (projectile after transfer)
// G4cout << ">>>>>>>>>>>>>>>>> GENERATING PROJECTILE-LIKE RECOIL" << G4endl;
    G4double sinpPsi = std::sin(pAnglePsi/rad);
    G4ThreeVector EjectileDirection(std::cos(pAnglePhi/rad)*sinpPsi,std::sin(pAnglePhi/rad)*sinpPsi,std::cos(pAnglePsi/rad));
    EjectileDirection.rotateUz(pDir);
    G4DynamicParticle* theEjectile = new G4DynamicParticle(theEjectileDefinition, EjectileDirection.unit(), pKinEScat);
    aParticleChange.SetNumberOfSecondaries(2);
    aParticleChange.AddSecondary(theEjectile);   
    
/// Create recoiling target ion
// G4cout << ">>>>>>>>>>>>>>>>> GENERATING TARGET-LIKE RECOIL" << G4endl;
    //if(VerboseLevel>1)
    if(VerboseLevel>0)G4cout << "TRANSFER::PSDI: RECOIL identified as " << theRecoilDefinition->GetParticleName() << G4endl;
    G4double sintPsi = std::sin(tAnglePsi/rad);
    G4ThreeVector recoilDirection(std::cos(tAnglePhi/rad)*sintPsi,std::sin(tAnglePhi/rad)*sintPsi,std::cos(tAnglePsi/rad));	//so far with respect to the direction of the projectile before scattering
    recoilDirection.rotateUz(pDir);		//Transforming reference frame: 'New z-axis' is the projectile incident direction
    if(VerboseLevel>0)G4cout <<"	      After rotating reference frame to direction of incident projectile:"<<G4endl<<"	      recoil polar angle: "<<recoilDirection.theta()*rad/degree<<"°, azimuthal angle: "<<recoilDirection.phi()*rad/degree<<"°, Ekin="<<tKinEScat/MeV<<G4endl;
    G4DynamicParticle* theRecoil = new G4DynamicParticle(theRecoilDefinition, recoilDirection.unit(), tKinEScat);
    //G4Track* RecoilTrack = new G4Track(theRecoil, localtime, position );
    //RecoilTrack->SetTouchableHandle(trTouchable);
    aParticleChange.AddSecondary(theRecoil);   
    //aParticleChange.AddSecondary( RecoilTrack );
 
    
    
/// Delete projectile as it is before the transfer reaction
//     aParticleChange.ProposeMomentumDirection( 0., 0., 0. ) ;
    aParticleChange.ProposeLocalEnergyDeposit(0.);//pKinE-pKinEScat);
    aParticleChange.ProposeTrackStatus( fStopAndKill ) ;
    
    if(VerboseLevel>0)G4cout <<"TRANSFER::PSDI: ---------------------------------------------------"<<G4endl<< G4endl;
    
    return G4VDiscreteProcess::PostStepDoIt(track,step);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......
// Strict cross-section table reader.
// Format: one "E[MeV] theta_cm[deg] xsec[mb]" triple per line; '#' starts a
// comment; blank lines are ignored. Every energy must have the same angle grid.
// Energies are sorted ascending (with a warning if the file was not).

void G4TransferReaction::ParseXSecFile(const G4String& file)
{
  std::ifstream fi(file);
  if(!fi.good()){
    G4ExceptionDescription ed;
    ed << "Cannot open the transfer cross-section table '" << file << "'";
    G4Exception("G4TransferReaction::ParseXSecFile", "StopSim_XSec01", FatalException, ed);
    return;
  }

  std::map<G4double, std::map<G4double, G4double> > table;   // E -> (theta -> xsec), file units
  std::vector<G4double> fileOrder;                            // energies in order of appearance
  std::string line;
  G4int lineNo = 0;
  while(std::getline(fi, line)){
    lineNo++;
    std::string body = line.substr(0, line.find('#'));
    if(body.find_first_not_of(" \t\r") == std::string::npos) continue;   // blank or comment
    std::istringstream is(body);
    G4double en, th, xs;
    std::string extra;
    if(!(is >> en >> th >> xs) || (is >> extra)){
      G4ExceptionDescription ed;
      ed << file << ", line " << lineNo << ": expected exactly three numbers "
         << "(E[MeV] theta_cm[deg] xsec[mb]), got: '" << line << "'";
      G4Exception("G4TransferReaction::ParseXSecFile", "StopSim_XSec02", FatalException, ed);
      return;
    }
    if(en <= 0 || th < 0 || th > 180 || xs < 0){
      G4ExceptionDescription ed;
      ed << file << ", line " << lineNo << ": out of range (need E>0, 0<=theta<=180, xsec>=0): '" << line << "'";
      G4Exception("G4TransferReaction::ParseXSecFile", "StopSim_XSec03", FatalException, ed);
      return;
    }
    if(!table.count(en)) fileOrder.push_back(en);
    if(table[en].count(th)){
      G4ExceptionDescription ed;
      ed << file << ", line " << lineNo << ": duplicate entry for E=" << en << " MeV, theta=" << th << " deg";
      G4Exception("G4TransferReaction::ParseXSecFile", "StopSim_XSec04", FatalException, ed);
      return;
    }
    table[en][th] = xs;
  }
  if(table.empty()){
    G4ExceptionDescription ed;
    ed << "The transfer cross-section table '" << file << "' contains no data";
    G4Exception("G4TransferReaction::ParseXSecFile", "StopSim_XSec05", FatalException, ed);
    return;
  }

  // identical angle grids
  const std::map<G4double, G4double>& first = table.begin()->second;
  for(const auto& e : table){
    G4bool same = e.second.size() == first.size();
    for(auto a = e.second.begin(), b = first.begin(); same && a != e.second.end(); ++a, ++b)
      same = (a->first == b->first);
    if(!same){
      G4ExceptionDescription ed;
      ed << file << ": the angle grid at E=" << e.first << " MeV (" << e.second.size()
         << " angles) differs from the one at E=" << table.begin()->first << " MeV ("
         << first.size() << " angles). Every energy needs the same angles.";
      G4Exception("G4TransferReaction::ParseXSecFile", "StopSim_XSec06", FatalException, ed);
      return;
    }
  }

  xsecTable.clear();
  for(const auto& e : table){
    xsecentryTransfer entry;
    entry.en = e.first*MeV;
    for(const auto& t : e.second){
      xsecdataTransfer d;
      d.angle = t.first*degree;
      d.xsec = t.second*millibarn;
      entry.xsec.push_back(d);
    }
    xsecTable.push_back(entry);
  }

  // above the last angle: the user has to say what the cross-section is
  fMaxAngle = first.rbegin()->first;
  if(fMaxAngle < 180 && fAboveMax < 0){
    G4ExceptionDescription ed;
    ed << file << ": the table's angles end at theta_cm = " << fMaxAngle << " deg, but theta_cm is sampled over 0-180 deg.\n"
       << "Say what the cross-section is above " << fMaxAngle << " deg, in the macro before /run/beamOn:\n"
       << "  /StopSim/Transfer/aboveMaxAngle zero   # no reactions above " << fMaxAngle << " deg\n"
       << "  /StopSim/Transfer/aboveMaxAngle last   # the " << fMaxAngle << " deg value continues up to 180 deg\n"
       << "(APCAD StopSim form: Physics tab, transfer section.)";
    G4Exception("G4TransferReaction::ParseXSecFile", "StopSim_XSec07", FatalException, ed);
    return;
  }

  // summary (printed now, stored in the output file's report)
  std::ostringstream os;
  os << "\n================ StopSim: transfer cross-section table ================\n"
     << "  file: " << file << "\n"
     << "  " << xsecTable.size() << " energies, " << first.size() << " angles each\n"
     << "  energies " << table.begin()->first << " - " << table.rbegin()->first << " MeV, theta_cm "
     << first.begin()->first << " - " << first.rbegin()->first << " deg\n";
  if(!std::is_sorted(fileOrder.begin(), fileOrder.end()))
    os << "  NOTE: energies in the file were not in ascending order; they have been sorted.\n";
  os << "  Angles are the " << (fTableAngleRecoil ? "RECOIL's (target-like residual)" : "EJECTILE's (beam-like)")
     << " CM angle (/StopSim/Transfer/tableAngle)" << (fTableAngleRecoil ? ": theta_ejectile = 180 deg - theta_table" : "") << ".\n";
  os << "  Outside the energy range the cross-section of the nearest table energy is used.\n";
  if(fMaxAngle < 180)
    os << "  The last angle is " << fMaxAngle << " deg; above it the cross-section is "
       << (fAboveMax==0 ? "0 (theta_cm sampled only up to that angle)" : "the last value, up to 180 deg")
       << " (/StopSim/Transfer/aboveMaxAngle).\n";
  os << "=======================================================================\n";
  fTableSummary = os.str();
  if(G4Threading::IsMasterThread()) G4cout << fTableSummary << G4endl;   // once, not per thread
  StopSimReport::Instance()->SetSection("1 transfer cross-section table", fTableSummary);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void G4TransferReaction::EnergyBracket(G4double E, G4int& i0, G4int& i1) const
{
  const G4int n = G4int(xsecTable.size());
  if(n <= 1 || E <= xsecTable.front().en){
    // at or below the first energy (E equal to it: same value either way)
    if(n > 1 && E == xsecTable.front().en){ i0 = 0; i1 = 1; return; }
    i0 = i1 = 0; return;
  }
  if(E > xsecTable.back().en){ i0 = i1 = n-1; return; }
  // first energy >= E
  G4int k = 1;
  while(k < n-1 && E > xsecTable[k].en) k++;
  i0 = k-1; i1 = k;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

G4String G4TransferReaction::ReactionSummary(long nEvents) const
{
  long nReactions = 0, nBelow = 0, nAbove = 0;
  G4double reacEmin = DBL_MAX, reacEmax = 0;
  {
    std::lock_guard<std::mutex> lock(sCountersMutex);
    for(const Sampled& r : sSampled){
      if(r.event >= nEvents) continue;
      nReactions++;
      if(!xsecTable.empty() && r.E < xsecTable.front().en) nBelow++;
      else if(!xsecTable.empty() && r.E > xsecTable.back().en) nAbove++;
      reacEmin = std::min(reacEmin, r.E);
      reacEmax = std::max(reacEmax, r.E);
    }
  }
  std::ostringstream os;
  os << "\n================ StopSim: transfer reactions vs. cross-section table ================\n";
  if(nReactions == 0 || xsecTable.empty()){
    os << "  no transfer reactions sampled\n";
  }else{
    os << "  reactions sampled: " << nReactions << ", beam energy at the reaction "
       << reacEmin/MeV << " - " << reacEmax/MeV << " MeV (table " << xsecTable.front().en/MeV
       << " - " << xsecTable.back().en/MeV << " MeV)\n";
    if(nBelow || nAbove){
      char buf[200];
      std::snprintf(buf, sizeof buf, "  outside the table (cross-section clamped to the edge): below %ld (%.2f%%), above %ld (%.2f%%)\n",
                    nBelow, 100.*nBelow/nReactions, nAbove, 100.*nAbove/nReactions);
      os << buf;
      if(double(nBelow+nAbove)/nReactions > 0.01)
        os << "  WARNING: more than 1% of the reactions fall outside the table's energy range.\n";
    }
  }
  os << "=====================================================================================\n";
  return os.str();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void G4TransferReaction::GetTableGrid(std::vector<G4double>& energies_MeV, std::vector<G4double>& angles_deg) const
{
  energies_MeV.clear(); angles_deg.clear();
  for(const auto& e : xsecTable) energies_MeV.push_back(e.en/MeV);
  if(!xsecTable.empty()) for(const auto& a : xsecTable[0].xsec) angles_deg.push_back(a.angle/degree);
}
