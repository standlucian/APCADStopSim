#include "StopSimTraceRecorder.hh"

#include "G4Track.hh"
#include "G4VProcess.hh"
#include "G4VPhysicalVolume.hh"
#include "G4EventManager.hh"
#include "G4Event.hh"
#include "G4SystemOfUnits.hh"
#include "StopSimSteppingAction.hh"
#include "StopSimDiagnostics.hh"
#include "StopSimRunControl.hh"

#include <algorithm>
#include <cmath>

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

StopSimTraceRecorder::StopSimTraceRecorder(StopSimSteppingAction* s)
: stepper(s), histo(StopSimHisto::getInstance()), S(histo->GetSettings())
{
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSimTraceRecorder::NewBeamLike(const G4Step* fStep){
  
  fTrace.eventID = G4EventManager::GetEventManager()->GetConstCurrentEvent()->GetEventID();
  BeamLikeWasInTarget = false;
  ExcitedByCoulex = false;
  ExcitedByTransfer = false;
  fTrace.BeamLikeStopped = false;
  fTrace.BeamLikeEscaped  = false;
  fTrace.TargetLikeStopped = false;
  fTrace.TargetLikeEscaped = false;
  TrackOmitted = false;
  WriteThisTrack = false;
  
  IPlist.clear();
    
  fTrace.vertex[0]=(fStep->GetPreStepPoint()->GetPosition()).getX()/millimeter;
  fTrace.vertex[1]=(fStep->GetPreStepPoint()->GetPosition()).getY()/millimeter;
  fTrace.vertex[2]=(fStep->GetPreStepPoint()->GetPosition()).getZ()/millimeter - S.CenterOffset/millimeter;
  
  // exit angle, beta and energy of an ion that does not leave or stop in this
  // event (e.g. no target-like ion without a reaction): 0, not the previous
  // event's values (as in the original code)
  fTrace.ExitTtheta = fTrace.ExitTphi = fTrace.ExitTbeta = fTrace.ExitTkinE = 0.;
  fTrace.ExitBtheta = fTrace.ExitBphi = fTrace.ExitBbeta = fTrace.ExitBkinE = 0.;

  fTrace.exitB[0]=0.;
  fTrace.exitB[1]=0.;
  fTrace.exitB[2]=0.;
  
  fTrace.exitT[0]=0.;
  fTrace.exitT[1]=0.;
  fTrace.exitT[2]=0.;
  
  //if tracking the beam-like ion, write velocity vector
  //for the the new beam-like ion, take the PreStepPoint for the first information
  if(S.TrackBeamLike && (!S.ForceExcitation || ExcitedByCoulex || ExcitedByTransfer)){
    aPoint.t=fStep->GetPreStepPoint()->GetProperTime();
    aPoint.vel[0]=fStep->GetPreStepPoint()->GetBeta()*((fStep->GetPreStepPoint()->GetMomentumDirection()).getX());
    aPoint.vel[1]=fStep->GetPreStepPoint()->GetBeta()*((fStep->GetPreStepPoint()->GetMomentumDirection()).getY());
    aPoint.vel[2]=fStep->GetPreStepPoint()->GetBeta()*((fStep->GetPreStepPoint()->GetMomentumDirection()).getZ());
    aPoint.beta=fStep->GetPreStepPoint()->GetBeta();
  }
  aPoint.layer=GetLayer(fStep); //needed if kill in layer x is active
  
  if(aPoint.layer>0) BeamLikeWasInTarget=true;
  else if(BeamLikeWasInTarget){	//particle left the target - kill it -> nothing will change anymore..
    fStep->GetTrack()->SetTrackStatus(fStopAndKill);
  }
  
  if(S.KillInLayer2){
      if(aPoint.layer>=2 && (!ExcitedByCoulex && !ExcitedByTransfer)){
	OmitTrack(fStep);
      }
  }else if(S.KillInLayer3){
      if(aPoint.layer>=3 && (!ExcitedByCoulex && !ExcitedByTransfer)){
	OmitTrack(fStep);
      }
  }
  
  if(S.TrackBeamLike && !S.ForceExcitation) IPlist.push_back(aPoint);
  
  if(S.TrackBeamLike && (!S.ForceExcitation || ExcitedByCoulex || ExcitedByTransfer) && GetPreviousLayer(fStep)==0 && aPoint.layer>0){       //ion was transported to the target, start tracking here
    IPlist.clear();
    aPoint.t=fStep->GetPreStepPoint()->GetProperTime();
    aPoint.vel[0]=fStep->GetPreStepPoint()->GetBeta()*((fStep->GetPreStepPoint()->GetMomentumDirection()).getX());
    aPoint.vel[1]=fStep->GetPreStepPoint()->GetBeta()*((fStep->GetPreStepPoint()->GetMomentumDirection()).getY());
    aPoint.vel[2]=fStep->GetPreStepPoint()->GetBeta()*((fStep->GetPreStepPoint()->GetMomentumDirection()).getZ());
    aPoint.beta=fStep->GetPreStepPoint()->GetBeta();
    aPoint.layer=GetLayer(fStep);
    IPlist.push_back(aPoint);
    
    fTrace.vertex[0]=(fStep->GetPostStepPoint()->GetPosition()).getX()/millimeter;
    fTrace.vertex[1]=(fStep->GetPostStepPoint()->GetPosition()).getY()/millimeter;
    fTrace.vertex[2]=(fStep->GetPostStepPoint()->GetPosition()).getZ()/millimeter - S.CenterOffset/millimeter;
  }
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSimTraceRecorder::NewBeamLikeFromTransfer(const G4Step* fStep){
  
  if(S.TrackBeamLike){
    // vertex is set in the excitation reaction
  
    IPlist.clear();
    
    aPoint.t=fStep->GetPreStepPoint()->GetProperTime();
    aPoint.vel[0]=fStep->GetPostStepPoint()->GetBeta()*((fStep->GetPreStepPoint()->GetMomentumDirection()).getX());
    aPoint.vel[1]=fStep->GetPostStepPoint()->GetBeta()*((fStep->GetPreStepPoint()->GetMomentumDirection()).getY());
    aPoint.vel[2]=fStep->GetPostStepPoint()->GetBeta()*((fStep->GetPreStepPoint()->GetMomentumDirection()).getZ());
    aPoint.beta=fStep->GetPreStepPoint()->GetBeta();
    aPoint.layer=GetLayer(fStep);
  
    IPlist.push_back(aPoint);
  }
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSimTraceRecorder::NewTargetLike(const G4Step* fStep){
  
  if(!S.TrackBeamLike){
    // vertex is set in the excitation reaction
        
    //if tracking the target-like ion, write velocity vector
    //for the the new target-like ion, take the PreStepPoint for the first information
  
    IPlist.clear();
    
    aPoint.t=fStep->GetPreStepPoint()->GetProperTime();
    aPoint.vel[0]=fStep->GetPostStepPoint()->GetBeta()*((fStep->GetPreStepPoint()->GetMomentumDirection()).getX());
    aPoint.vel[1]=fStep->GetPostStepPoint()->GetBeta()*((fStep->GetPreStepPoint()->GetMomentumDirection()).getY());
    aPoint.vel[2]=fStep->GetPostStepPoint()->GetBeta()*((fStep->GetPreStepPoint()->GetMomentumDirection()).getZ());
    aPoint.beta=fStep->GetPreStepPoint()->GetBeta();
    aPoint.layer=GetLayer(fStep);
  
    IPlist.push_back(aPoint);
  }  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSimTraceRecorder::BeamLikeInteraction(const G4Step* fStep){
  
  if(TrackOmitted){	//have to kill the track again if OmitTrack() was called for a track of a secondary
    fStep->GetTrack()->SetTrackStatus(fKillTrackAndSecondaries);
    return;
  }
    
  aPoint.layer=GetLayer(fStep); //needed to check if leaving world or killing in target layer 2 or 3
  
  if(aPoint.layer>0) BeamLikeWasInTarget=true;
  else if(BeamLikeWasInTarget){	//particle leaving the target - kill it -> nothing will change anymore..
    fStep->GetTrack()->SetTrackStatus(fStopAndKill);
  }
  
  if(S.KillInLayer2){
      if(aPoint.layer>=2 && (!ExcitedByCoulex && !ExcitedByTransfer)){
	OmitTrack(fStep);
      }
  }else if(S.KillInLayer3){
      if(aPoint.layer>=3 && (!ExcitedByCoulex && !ExcitedByTransfer)){
	OmitTrack(fStep);
      }
  }
  
  //write velocity vector
  if(S.TrackBeamLike && (!S.ForceExcitation || ExcitedByCoulex || ExcitedByTransfer)){
    aPoint.t=fStep->GetPostStepPoint()->GetProperTime();
    aPoint.vel[0]=fStep->GetPostStepPoint()->GetBeta()*((fStep->GetPostStepPoint()->GetMomentumDirection()).getX());
    aPoint.vel[1]=fStep->GetPostStepPoint()->GetBeta()*((fStep->GetPostStepPoint()->GetMomentumDirection()).getY());
    aPoint.vel[2]=fStep->GetPostStepPoint()->GetBeta()*((fStep->GetPostStepPoint()->GetMomentumDirection()).getZ());
    aPoint.beta=fStep->GetPostStepPoint()->GetBeta();
    IPlist.push_back(aPoint);
//     G4cout << " tracking " << fStep->GetTrack()->GetDynamicParticle()->GetDefinition()->GetParticleName() << G4endl;
  }
  
  if(fStep->GetPostStepPoint()->GetProcessDefinedStep()->GetProcessName()=="InelasticCoulomb") ExcitationReaction(fStep, true, false, aPoint.layer);
  else if(fStep->GetPostStepPoint()->GetProcessDefinedStep()->GetProcessName()=="Transfer") ExcitationReaction(fStep, false, true, aPoint.layer);
  else if(fStep->GetTrack()->GetTrackStatus()==3 || fStep->GetTrack()->GetTrackStatus()==2){	//Status 3 = fStopAndKill, Status 2 = fStopButAlive, mustn't be stopped by transfer reaction
	BeamLikeDone(fStep);	  
  }
 
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSimTraceRecorder::TargetLikeInteraction(const G4Step* fStep){
  
  if(TrackOmitted){
    fStep->GetTrack()->SetTrackStatus(fKillTrackAndSecondaries);
  }
  
  aPoint.layer=GetLayer(fStep); //needed to check if leaving world
  
  //write velocity vector
  if(!S.TrackBeamLike){
    aPoint.t=fStep->GetPostStepPoint()->GetProperTime();
    aPoint.vel[0]=fStep->GetPostStepPoint()->GetBeta()*((fStep->GetPostStepPoint()->GetMomentumDirection()).getX());
    aPoint.vel[1]=fStep->GetPostStepPoint()->GetBeta()*((fStep->GetPostStepPoint()->GetMomentumDirection()).getY());
    aPoint.vel[2]=fStep->GetPostStepPoint()->GetBeta()*((fStep->GetPostStepPoint()->GetMomentumDirection()).getZ());
    aPoint.beta=fStep->GetPostStepPoint()->GetBeta();
//     G4cout << " tracking " << fStep->GetTrack()->GetDynamicParticle()->GetDefinition()->GetParticleName() << G4endl;
    IPlist.push_back(aPoint);
  }
  
  if(aPoint.layer==0){	//particle leaving the target - kill it -> nothing will change anymore..
    fStep->GetTrack()->SetTrackStatus(fStopAndKill);
  }
  
  if(fStep->GetTrack()->GetTrackStatus()==3 || fStep->GetTrack()->GetTrackStatus()==2){	//Status 3 = fStopAndKill, Status 2 = fStopButAlive
    TargetLikeDone(fStep);	  
  }
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSimTraceRecorder::ExcitationReaction(const G4Step* fStep, G4bool coulex, G4bool transfer, G4int layer){
  
  stepper->ExcitedIon(layer);
  if(ExcitedByCoulex || ExcitedByTransfer){
    stepper->MultExc(layer);
    OmitTrack(fStep);
    return;
  }
  
  fTrace.vertex[0]=(fStep->GetPostStepPoint()->GetPosition()).getX()/millimeter;
  fTrace.vertex[1]=(fStep->GetPostStepPoint()->GetPosition()).getY()/millimeter;
  fTrace.vertex[2]=(fStep->GetPostStepPoint()->GetPosition()).getZ()/millimeter - S.CenterOffset/millimeter;
  
  StopSimRunControl::Instance()->ReactionHappened(fTrace.eventID);

  if(coulex){
    ExcitedByCoulex=true;
  }
  else if(transfer){
    ExcitedByTransfer=true;
  }
  
  //simulate target-like ion first
  //(automatically the case for transfer)
  if(coulex){
	fStep->GetTrack()->SetTrackStatus(fSuspend);
  }
  
  ExcitationLayer=layer;
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSimTraceRecorder::OmitTrack(const G4Step* fStep){
  
  fStep->GetTrack()->SetTrackStatus(fKillTrackAndSecondaries);
  TrackOmitted=true;
  IPlist.clear();
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSimTraceRecorder::BeamLikeDone(const G4Step* fStep){
  if(!TrackOmitted){
      fTrace.ExitBtheta=(fStep->GetPostStepPoint()->GetMomentumDirection()).getTheta()/degree;
      fTrace.ExitBphi=(fStep->GetPostStepPoint()->GetMomentumDirection()).getPhi()/degree;
      fTrace.ExitBbeta=fStep->GetPostStepPoint()->GetBeta();
      fTrace.ExitBkinE=fStep->GetPostStepPoint()->GetKineticEnergy()/MeV;
      
      if((!fStep->GetTrack()->GetNextVolume()) || (fStep->GetTrack()->GetNextVolume()->GetName()=="World")){	//ion escaped from the target
	stepper->EscapedPrimary();
	fTrace.BeamLikeEscaped=true;
	if(S.ForceBeamLike){
	  if(S.haveMaxBTheta && fTrace.ExitBtheta > S.MaxBTheta/degree) OmitTrack(fStep);
	  if(S.haveMinBTheta && fTrace.ExitBtheta < S.MinBTheta/degree) OmitTrack(fStep);
	}
	
	fTrace.exitB[0]=(fStep->GetPostStepPoint()->GetPosition()).getX()/millimeter;
	fTrace.exitB[1]=(fStep->GetPostStepPoint()->GetPosition()).getY()/millimeter;
	fTrace.exitB[2]=(fStep->GetPostStepPoint()->GetPosition()).getZ()/millimeter - S.CenterOffset/millimeter;;
	
      }else{	//ion is stopped in the target
	fTrace.BeamLikeStopped=true;
	stepper->StoppedPrimary(GetLayer(fStep));
	if(S.ForceBeamLike){
	  OmitTrack(fStep);
	}
      }      
  }
  
  if(S.ForceExcitation && (!ExcitedByCoulex && !ExcitedByTransfer)){	//ion not excited - omit track
    OmitTrack(fStep);
  }
  
  if(!TrackOmitted && (S.TrackBeamLike || WriteThisTrack)){
    WriteTrack();    
  }
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSimTraceRecorder::TargetLikeDone(const G4Step* fStep){
  if(!TrackOmitted){
      fTrace.ExitTtheta=(fStep->GetPostStepPoint()->GetMomentumDirection()).getTheta()/degree;
      fTrace.ExitTphi=(fStep->GetPostStepPoint()->GetMomentumDirection()).getPhi()/degree;
      fTrace.ExitTbeta=fStep->GetPostStepPoint()->GetBeta();
      fTrace.ExitTkinE=fStep->GetPostStepPoint()->GetKineticEnergy()/MeV;
      
      if((!fStep->GetTrack()->GetNextVolume()) || (fStep->GetTrack()->GetNextVolume()->GetName()=="World")){	//ion escaped
	stepper->EscapedSecondary();
	fTrace.TargetLikeEscaped=true;
	
	if(S.ForceTargetLike){
	  if(S.haveMaxTTheta && fTrace.ExitTtheta > S.MaxTTheta/degree) OmitTrack(fStep);
	  if(S.haveMinTTheta && fTrace.ExitTtheta < S.MinTTheta/degree) OmitTrack(fStep);
	}
	
	fTrace.exitT[0]=(fStep->GetPostStepPoint()->GetPosition()).getX()/millimeter;
	fTrace.exitT[1]=(fStep->GetPostStepPoint()->GetPosition()).getY()/millimeter;
	fTrace.exitT[2]=(fStep->GetPostStepPoint()->GetPosition()).getZ()/millimeter - S.CenterOffset/millimeter;;
	
      } else{	//ion is stopped
	fTrace.TargetLikeStopped=true;
	stepper->StoppedSecondary(GetLayer(fStep));
	if(S.ForceTargetLike){
	  OmitTrack(fStep);
	}
      }
  }
  
  if(!TrackOmitted && !S.TrackBeamLike){
    WriteThisTrack=true;    
  }

}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSimTraceRecorder::WriteTrack(){
   stepper->CountedIon();

   InterpolateTrack();

   fTrace.reaction = ExcitedByCoulex || ExcitedByTransfer;

   {  // end-of-run diagnostics (bookkeeping only)
     StopSimDiagnostics::Trace& d = fTrace.diag;
     d.nPoints = G4int(fTrace.velBeta.size());
     d.stopped = S.TrackBeamLike ? fTrace.BeamLikeStopped : fTrace.TargetLikeStopped;
     d.escaped = S.TrackBeamLike ? fTrace.BeamLikeEscaped : fTrace.TargetLikeEscaped;
     d.endLayer = fTrace.layer.empty() ? 0 : G4int(fTrace.layer.back());
     d.reactionLayer = fTrace.reaction ? ExcitationLayer : -1;
     d.transfer = ExcitedByTransfer;
     d.vertexZ_um = fTrace.vertex[2]*millimeter/micrometer;
     d.beta0 = fTrace.velBeta.empty() ? 0. : fTrace.velBeta[0];
     const G4double v = fTrace.velBeta.empty() ? 0. : std::sqrt(fTrace.velX[0]*fTrace.velX[0] + fTrace.velY[0]*fTrace.velY[0] + fTrace.velZ[0]*fTrace.velZ[0]);
     d.angle0_deg = v > 0 ? std::acos(std::max(-1., std::min(1., fTrace.velZ[0]/v)))/degree : 0.;
     StopSimDiagnostics::LastReaction(d.reacE_MeV, d.reacTheta_deg);
   }

   histo->AddTrace(StopSimTrace(fTrace));   // a copy: the event may write a second trace
   if(fTrace.reaction) StopSimRunControl::Instance()->ReactionRecorded();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSimTraceRecorder::InterpolateTrack(){
  fTrace.velX.clear();
  fTrace.velY.clear();
  fTrace.velZ.clear();
  fTrace.velBeta.clear();
  fTrace.layer.clear();
  
  
  G4int CurIndex = 0;
  G4double TimeOffset=IPlist[0].t;
  G4double AFac; 
  
  G4int MaxAllowedLength=5000; //maximum number of points written

  /// first point in track
  fTrace.velX.push_back(IPlist[0].vel[0]);
  fTrace.velY.push_back(IPlist[0].vel[1]);
  fTrace.velZ.push_back(IPlist[0].vel[2]);
  fTrace.velBeta.push_back(IPlist[0].beta);
  fTrace.layer.push_back(IPlist[0].layer);


  /// find the next point beeing at least S.tRes behind the last recorded point
  while((S.tRes*fTrace.velX.size())<(IPlist.back().t-TimeOffset) && (G4int(fTrace.velX.size()) < MaxAllowedLength-1)){
    
	  while(CurIndex < int(IPlist.size() - 1) && ((IPlist[CurIndex].t/picosecond-TimeOffset/picosecond) <= S.tRes*fTrace.velX.size()/picosecond)){
	    CurIndex++;
	  }
	  //Interpolate between the points at CurIndex and CurIndex-1;
		    AFac=((S.tRes*fTrace.velX.size() + TimeOffset) - IPlist[CurIndex-1].t)/(IPlist[CurIndex].t - IPlist[CurIndex-1].t);
		  
		    fTrace.velX.push_back(IPlist[CurIndex-1].vel[0] + ((IPlist[CurIndex].vel[0] - IPlist[CurIndex-1].vel[0])*AFac));
		    fTrace.velY.push_back(IPlist[CurIndex-1].vel[1] + ((IPlist[CurIndex].vel[1] - IPlist[CurIndex-1].vel[1])*AFac));
		    fTrace.velZ.push_back(IPlist[CurIndex-1].vel[2] + ((IPlist[CurIndex].vel[2] - IPlist[CurIndex-1].vel[2])*AFac));
		    fTrace.velBeta.push_back(IPlist[CurIndex-1].beta + ((IPlist[CurIndex].beta - IPlist[CurIndex-1].beta)*AFac));
		    fTrace.layer.push_back(IPlist[CurIndex].layer);
  }

  /// last point in track
  fTrace.velX.push_back(IPlist.back().vel[0]);
  fTrace.velY.push_back(IPlist.back().vel[1]);
  fTrace.velZ.push_back(IPlist.back().vel[2]);
  fTrace.velBeta.push_back(IPlist.back().beta);
  fTrace.layer.push_back(IPlist.back().layer);
  
  
  if(G4int(fTrace.velX.size()) >= MaxAllowedLength) G4cout << "Maximum track length of " << MaxAllowedLength<< " reached!" << G4endl;
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

G4int StopSimTraceRecorder::GetLayer(const G4Step* fStep){
  if(fStep->GetTrack()->GetNextVolume()){	//returns a NULL pointer if particle leaves the world
	if(fStep->GetTrack()->GetNextVolume()->GetName()=="Target1"){
			      return 1;
	}else if(fStep->GetTrack()->GetNextVolume()->GetName()=="Target2"){
			      return 2;
	}else if(fStep->GetTrack()->GetNextVolume()->GetName()=="Target3"){
			      return 3;
	}else if(fStep->GetTrack()->GetNextVolume()->GetName()=="Target4"){
			      return 4;
	}else if(fStep->GetTrack()->GetNextVolume()->GetName()=="Target5"){
			      return 5;
	}else if(fStep->GetTrack()->GetNextVolume()->GetName()=="World"){	//particle left the target - kill it -> nothing will change anymore..
			      return 0;
	}
  }
  return 0;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

G4int StopSimTraceRecorder::GetPreviousLayer(const G4Step* fStep){
  if(fStep->GetTrack()->GetVolume()){       //returns a NULL pointer if particle leaves the world
        if(fStep->GetTrack()->GetVolume()->GetName()=="Target1"){
                              return 1;
        }else if(fStep->GetTrack()->GetVolume()->GetName()=="Target2"){
                              return 2;
        }else if(fStep->GetTrack()->GetVolume()->GetName()=="Target3"){
                              return 3;
        }else if(fStep->GetTrack()->GetVolume()->GetName()=="Target4"){
                              return 4;
        }else if(fStep->GetTrack()->GetVolume()->GetName()=="Target5"){
                              return 5;
        }else if(fStep->GetTrack()->GetVolume()->GetName()=="World"){       //particle left the target - kill it -> nothing will change anymore..
                              return 0;
        }
  }
  return 0;
}

