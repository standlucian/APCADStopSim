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
#include "G4ios.hh"

#include "StopSimSteppingAction.hh"
#include "G4VProcess.hh"
#include "G4Track.hh"
#include "globals.hh"
#include "G4SteppingManager.hh"
#include "G4ThreeVector.hh"
#include "StopSimSteppingMessenger.hh"
#include "TH2F.h"

#include "StopSimHisto.hh"


//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....
StopSimSteppingAction* StopSimSteppingAction::fStepper = 0;

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

StopSimSteppingAction* StopSimSteppingAction::getInstance()
{
  if(!fStepper) {
    fStepper = new StopSimSteppingAction();
  }
  return fStepper;
}

StopSimSteppingAction::StopSimSteppingAction()
{ 
	messenger = new StopSimSteppingMessenger(this);
	
	for(int i = 0; i<16; i++) HitCount[i]=0;
	
	//Hit Counter:
	//0-> # primaries
	//1-> # excitations in layer 1
	//2-> # excitations in layer 2
	//3-> # excitations in layer 3
	//4-> # multiple excition occured in layer 1
	//5-> # multiple excition occured in layer 2
	//6-> # multiple excition occured in layer 3
	//7-> # escaped target-like ions
	//8-> # target-like ions stopped  in layer 1
	//9-> # target-like ions stopped  in layer 2
	//10-> # target-like ions stopped  in layer 3
	//11-> # escaped beam-like ions
	//12-> # beam-like ions stopped  in layer 1
	//13-> # beam-like ions stopped  in layer 2
	//14-> # beam-like ions stopped  in layer 3
	//15-> # Counted ions (written to file)
	
	
	histo = StopSimHisto::getInstance();	//copy of the 'StopSimhisto' singleton object for data writeout
	histo->SetStepper(this);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

StopSimSteppingAction::~StopSimSteppingAction()
{
 delete messenger;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSimSteppingAction::UserSteppingAction(const G4Step* fStep) 
{
  G4Track* fTrack = fStep->GetTrack();
  if(fTrack->GetParentID()==0. && fTrack->GetDefinition()->GetParticleType()=="nucleus"){	//it's a primary
	if(fStep->GetPreStepPoint()->GetLocalTime()==0.){	//new primary
		SecondaryNumber=0.;
		if(Verbose>0 && ((HitCount[0]+1)%500==0)){
		  G4cout << "Written: "<<HitCount[15]<<"/"<<HitCount[0]+1<<" ("<< std::fixed << std::setprecision(4)<<double(HitCount[15])/std::max(HitCount[0],1)*100<<"%)   ";
		  G4cout << "Exc: "<<HitCount[1]+HitCount[2]+HitCount[3]<<"/"<<HitCount[0]+1<<" ("<< std::fixed << std::setprecision(4)<<double(HitCount[1]+HitCount[2]+HitCount[3])/std::max(HitCount[0],1)*100<<"%) ["<<HitCount[1]<<"|"<<HitCount[2]<<"|"<<HitCount[3]<<"]   ";
		  G4cout << "mult. Exc: "<<HitCount[4]+HitCount[5]+HitCount[6]<<" ("<< std::fixed << std::setprecision(3)<<double(HitCount[4]+HitCount[5]+HitCount[6])/std::max(1,HitCount[15]+HitCount[4]+HitCount[5]+HitCount[6])*100<<"%) ["<<HitCount[4]<<"|"<<HitCount[5]<<"|"<<HitCount[6]<<"]   ";
		  G4cout << G4endl << "	Target-like: Leaving target "<<HitCount[7]<<" ("<< std::fixed << std::setprecision(3)<<double(HitCount[7])/std::max(1,(HitCount[1]+HitCount[2]+HitCount[3]))*100<<"%), ";
		  G4cout << "stopped "<<HitCount[8]+HitCount[9]+HitCount[10]<<" ("<< std::fixed << std::setprecision(3)<<double(HitCount[8]+HitCount[9]+HitCount[10])/std::max(1,(HitCount[1]+HitCount[2]+HitCount[3]))*100<<"%) ["<<HitCount[8]<<"|"<<HitCount[9]<<"|"<<HitCount[10]<<"]   ";
		  G4cout << "Beam-like: Leaving target "<<HitCount[11]<<" ("<< std::fixed << std::setprecision(3)<<double(HitCount[11])/(HitCount[11]+HitCount[12]+HitCount[13]+HitCount[14])*100<<"%), ";
		  G4cout << "stopped "<< HitCount[12]+HitCount[13]+HitCount[14]<<" ("<< std::fixed << std::setprecision(3)<<double(HitCount[12]+HitCount[13]+HitCount[14])/(HitCount[11]+HitCount[12]+HitCount[13]+HitCount[14])*100<<"%) ["<<HitCount[12]<<"|"<<HitCount[13]<<"|"<<HitCount[14]<<"]"<<G4endl;
		}
		HitCount[0]++;
		histo->NewBeamLike(fStep);
	}
	histo->BeamLikeInteraction(fStep);

  }else if(fStep->GetTrack()->GetDynamicParticle()->GetDefinition()->GetBaryonNumber()>=1){  //it's a massive secondary
	
    	if(histo->WasExcitedByCoulex()){	//secondary stems from coulex reaction
		if(fStep->GetPreStepPoint()->GetLocalTime()==0.){	//initial step
		  histo->NewTargetLike(fStep);
		}
		histo->TargetLikeInteraction(fStep);
	}
	
	if(histo->WasExcitedByTransfer()){ 	//secondary stems from transfer reaction
 		if(fStep->GetPreStepPoint()->GetLocalTime()==0.){
 		      SecondaryNumber++;
		      if(SecondaryNumber==1){ //it's the target-like nucleus
			histo->NewTargetLike(fStep);
		      }else{	//it's the beam-like nucleus
			histo->NewBeamLikeFromTransfer(fStep);
		      }
 		}
		if(SecondaryNumber==2){	//it's the beam-like nucleus
		    histo->BeamLikeInteraction(fStep);
		}else if(SecondaryNumber==1){	//it's the target-like nucleus
		    histo->TargetLikeInteraction(fStep);
		}
	  
	}
  }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSimSteppingAction::setVerbose(G4int v){
  Verbose = v;
}
