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

#include "StopSimHisto.hh"
#include "StopSimReport.hh"
#include "StopSimDiagnostics.hh"
#include "StopSimRunControl.hh"
#include "TObjString.h"

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

StopSimHisto* StopSimHisto::fHisto = 0;

StopSimHisto* StopSimHisto::getInstance()
{
  if(!fHisto) {
    fHisto = new StopSimHisto();
  }
  return fHisto;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....
void StopSimHisto::dispose()
{
  delete fHisto;
  fHisto = 0;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....
StopSimHisto::StopSimHisto()
{
  verbose    = 1;
  histName   = "StopSim";
  
  hfileROOT = NULL;
  ElStopHistoArr = NULL;
  NucStopHistoArr = NULL;
  CenterOffset=0.;
  MaxTrackLength=0;
  MaxBeta=0.;
  haveMaxTTheta=false;
  haveMinTTheta=false;
  haveMaxBTheta=false;
  haveMinBTheta=false;
  TrackBeamLike=true;
  ForceTargetLike=false;
  ForceBeamLike=true;
  KillInLayer2=false;
  KillInLayer3=false;
  ForceExcitation=false;
  
  gROOT->ProcessLine("#include <vector>");
  
  messenger = new StopSimHistoMessenger(this);

}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

StopSimHisto::~StopSimHisto()
{
  delete messenger;
  
  if(ElStopHistoArr) delete[] ElStopHistoArr;
  if(NucStopHistoArr) delete[] NucStopHistoArr;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSimHisto::book()
{ 
  if(histName.length()<5 || (histName.substr(histName.length()-5, histName.length())!=G4String(".root"))){
        histName+=G4String(".root");  
  }
  if(hfileROOT) delete hfileROOT;
  hfileROOT = new TFile(histName.c_str() ,"RECREATE","ROOT file for StopSim");
  G4cout << "Writing to root file: " << histName << G4endl;

  // A Root Tree
  TraceTree = new TTree("TraceTree","Stopping Traces Tree");
  
  // create branches. array for the velocity, double for time, beta, energy of secondary and secondary theta and phi
  
  TraceTree->Branch("Velocity X", &velX);
  TraceTree->Branch("Velocity Y", &velY);
  TraceTree->Branch("Velocity Z", &velZ);
  TraceTree->Branch("Velocity Beta", &velBeta);
  
  TraceTree->Branch("Layer", &LayerVec);
  
  TraceTree->Branch("Vertex", vertex, "vertex[3]/F");
  
  TraceTree->Branch("ExitTtheta",&ExitTtheta,"ExitTtheta/F");
  TraceTree->Branch("ExitTphi",&ExitTphi,"ExitTphi/F");
  TraceTree->Branch("ExitTbeta",&ExitTbeta,"ExitTbeta/F");
  TraceTree->Branch("ExitTkinE",&ExitTkinE,"ExitTkinE/F");
  TraceTree->Branch("ExitTpoint", TargetLikeExitPoint, "TargetLikeExitPoint[3]/F");
  
  TraceTree->Branch("ExitBtheta",&ExitBtheta,"ExitBtheta/F");
  TraceTree->Branch("ExitBphi",&ExitBphi,"ExitBphi/F");
  TraceTree->Branch("ExitBbeta",&ExitBbeta,"ExitBbeta/F");
  TraceTree->Branch("ExitBkinE",&ExitBkinE,"ExitBkinE/F");
  TraceTree->Branch("ExitBpoint", BeamLikeExitPoint, "BeamLikeExitPoint[3]/F");
  
  TraceTree->Branch("TargetLikeStopped",&TargetLikeStopped,"TargetLikeStopped/O");
  TraceTree->Branch("TargetLikeEscaped",&TargetLikeEscaped,"TargetLikeEscaped/O");
  
  TraceTree->Branch("BeamLikeStopped",&BeamLikeStopped,"BeamLikeStopped/O");
  TraceTree->Branch("BeamLikeEscaped",&BeamLikeEscaped,"BeamLikeEscaped/O");
  
  //make directory for cross section histograms and stopping powers
  XSecDir = hfileROOT->mkdir("Cross sections");
  dEdxDir = hfileROOT->mkdir("Stopping Powers");
  hfileROOT->cd();
}  
//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSimHisto::WriteInfos(G4double BeamE, G4ParticleDefinition* primary, StopSimPhysicsList *PhysList){
  
  std::istringstream isst;
  
  //print stopping powers and create histograms with stopping powers
  dEdxDir->cd();
  ElStopHistoArr = new TH1F*[LayerMatVec.size()];
  NucStopHistoArr = new TH1F*[LayerMatVec.size()];
  
  G4cout << G4endl << "ELECTRONIC STOPPING POWER:" << G4endl;
  G4cout << "==========================" << G4endl;
  for(unsigned int t=0; t<LayerMatVec.size(); t++){
      PhysList->GetElStopModel()->PrintDEDXTable(primary,// Projectile (ion) 
                          LayerMatVec[t], // target material
                          1*MeV,          // Minimum energy
                          1.1*BeamE,          // Maximum energy
                          11,             // Number of bins
                          false);           // Logarithmic scaling of energy
      G4cout << G4endl;
      
      CreateStopHistos(primary, LayerMatVec[t], 1.1*BeamE, t, PhysList);
  }
  
  
  G4cout << G4endl << "NUCELAR STOPPING POWER:" << G4endl;
  G4cout << "=======================" << G4endl;
  for(unsigned int t=0; t<LayerMatVec.size(); t++){
      PhysList->GetNucStopModel()->PrintDEDXTable(primary,// Projectile (ion) 
                              LayerMatVec[t], // target material
                          1*MeV,          // Minimum energy
                          1.1*BeamE*MeV,          // Maximum energy
                          11,             // Number of bins
                          false);           // Logarithmic scaling of energy
      G4cout << G4endl;
  }
  
  hfileROOT->cd();
  
  //write infos on target
  sprintf(LayerMat0, "Vacuum");
  if(LayerMatVec.size()){
    nLayers=LayerMatVec.size();
    isst.str(LayerMatVec[0]->GetName());
    isst>>LayerMat1;
    isst.clear();
    if(nLayers>1){
      isst.str(LayerMatVec[1]->GetName());
      isst>>LayerMat2;
      isst.clear();
    }
    if(nLayers>2){
      isst.str(LayerMatVec[2]->GetName());
      isst>>LayerMat3;
      isst.clear();
    }
    if(nLayers>3){
      isst.str(LayerMatVec[3]->GetName());
      isst>>LayerMat4;
      isst.clear();
    }
    if(nLayers>4){
      isst.str(LayerMatVec[4]->GetName());
      isst>>LayerMat5;
      isst.clear();
    }
    LayerThick = new Float_t[nLayers];
    for(int i=0; i<nLayers; i++){
	LayerThick[i]=LayerThickVec[i]/(mg/cm2);
    }
  }else{
    nLayers=5;
    LayerThick = new Float_t[nLayers];
    for(int i=0; i<nLayers; i++){
	LayerThick[i]=0.;
    }
    isst.str("layer 1");
    isst>>LayerMat1;
    isst.clear();
    isst.str("layer 2");
    isst>>LayerMat2;
    isst.clear();
    isst.str("layer 3");
    isst>>LayerMat3;
    isst.clear();
    isst.str("layer 4");
    isst>>LayerMat4;
    isst.clear();
    isst.str("layer 5");
    isst>>LayerMat5;
    isst.clear();
  }
    
  // Tree with Info on target and data
  InfoTree = new TTree("InfoTree", "Info Tree");
  
  Float_t TimeRes=tRes/picosecond;
  Float_t MaxTime=(MaxTrackLength-1)*tRes/picosecond;
  
  G4cout << "maximum track length=" << MaxTrackLength << " points => tMax=" << MaxTime << "ps" << G4endl;
  G4cout << "maximum ion velocity=" << MaxBeta*100. << "%" << G4endl;
  
  // Infos on materials and thicknesses etc.
  InfoTree->Branch("nLayers",&nLayers,"nLayers/I");
  InfoTree->Branch("Material1",&LayerMat1,"LayerMat1/C");
  InfoTree->Branch("Material2",&LayerMat2,"LayerMat2/C");
  InfoTree->Branch("Material3",&LayerMat3,"LayerMat3/C");
  InfoTree->Branch("Material4",&LayerMat4,"LayerMat4/C");
  InfoTree->Branch("Material5",&LayerMat5,"LayerMat5/C");
  InfoTree->Branch("Thickness",LayerThick,"LayerThick[nLayers]/F");
  InfoTree->Branch("TimeRes",&TimeRes,"timeRes/F");
  InfoTree->Branch("MaxTime",&MaxTime,"MaxTime/F");
  InfoTree->Branch("MaxBeta",&MaxBeta,"MaxBeta/F");
  InfoTree->Branch("TrackBeamLike",&TrackBeamLike,"TrackBeamLike/O");
  InfoTree->Branch("BeamIons",&nBeamIons,"BeamIons/L");
  InfoTree->Branch("Reactions",&nReactions,"Reactions/L");
  InfoTree->Branch("RecordedReactions",&nRecorded,"RecordedReactions/L");
  nBeamIons = StopSimRunControl::Instance()->GetEvents();
  nReactions = StopSimRunControl::Instance()->GetReactions();
  nRecorded = StopSimRunControl::Instance()->GetRecorded();
  InfoTree->Fill();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSimHisto::WriteHistos(){
  
//   G4float tMax=4.*picosecond;
// MaxTrackLength*tRes/picosecond;

   G4cout << "Creating histograms...";
   G4float beta, time;

   betahist = new TH2F("betahist", "absolute velocity vs. time", MaxTrackLength, -(0.5*tRes)/picosecond, (MaxTrackLength-0.5)*tRes/picosecond, 512, 0., MaxBeta*1.01);
   BetaLayerHist = new TH2F("BetaLayerHist", "absolute velocity vs. layer number", 512, 0., MaxBeta*1.01, nLayers+1, -0.5, 0.5+nLayers);
   TimeLayerHist = new TH2F("TimeLayerHist", "time vs. layer number", MaxTrackLength, -(0.5*tRes)/picosecond, (MaxTrackLength-0.5)*tRes/picosecond, nLayers+1, -0.5, 0.5+nLayers);
   BetaTimeLayerHist = new TH3F("BetaTimeLayerHist", "Target layer number vs. time and velocity", 512, 0., MaxBeta*1.01, MaxTrackLength, -(0.5*tRes)/picosecond, (MaxTrackLength-0.5)*tRes/picosecond, nLayers+1, -0.5, 0.5+nLayers);
     
   std::vector<Float_t> *velBetaReadPointer, *LayerVecReadPointer;
   std::vector<Float_t> dummyVecBeta, dummyVecLayer;
   G4bool BLikeEscape, BLikeStopped, TLikeEscape, TLikeStopped;
   G4float ReadExitBbeta, ReadExitTbeta;
   
   velBetaReadPointer=&dummyVecBeta;
   LayerVecReadPointer=&dummyVecLayer;
   
   TBranch *b_velBeta, *b_LayerVec;
   TBranch *b_ExitBbeta, *b_ExitTbeta, *b_BeamLikeStopped, *b_BeamLikeEscaped, *b_TargetLikeStopped, *b_TargetLikeEscaped;
   
   TraceTree->SetBranchAddress("Velocity Beta", &velBetaReadPointer, &b_velBeta);
   TraceTree->SetBranchAddress("Layer", &LayerVecReadPointer, &b_LayerVec);
      
   TraceTree->SetBranchAddress("ExitBbeta", &ReadExitBbeta, &b_ExitBbeta);
   TraceTree->SetBranchAddress("ExitTbeta", &ReadExitTbeta, &b_ExitTbeta);
   
   TraceTree->SetBranchAddress("BeamLikeStopped", &BLikeStopped, &b_BeamLikeStopped);
   TraceTree->SetBranchAddress("BeamLikeEscaped", &BLikeEscape, &b_BeamLikeEscaped);
   TraceTree->SetBranchAddress("TargetLikeStopped", &TLikeStopped, &b_TargetLikeStopped);
   TraceTree->SetBranchAddress("TargetLikeEscaped", &TLikeEscape, &b_TargetLikeEscaped);
   
   //number of entries
   G4int n_entries = TraceTree->GetEntries();
      
   //read it
   for(int i=0; i<n_entries; i++){
	b_velBeta->GetEntry(i);
	b_LayerVec->GetEntry(i);
	b_BeamLikeStopped->GetEntry(i);
	b_BeamLikeEscaped->GetEntry(i);
	b_TargetLikeStopped->GetEntry(i);
	b_TargetLikeEscaped->GetEntry(i);
	b_ExitBbeta->GetEntry(i);
	b_ExitTbeta->GetEntry(i);
	
//  	G4cout << "Histo for trace " << i+1 << "/" << n_entries << ": Bstopped=" << BLikeStopped <<", Bescaped=" << BLikeEscape << ", ExitBeta=" << ReadExitBbeta <<", "<< velBetaReadPointer->size()<<" points"<< G4endl;
	      
	for(unsigned int p=0; p<velBetaReadPointer->size(); p++){
	    beta=(*velBetaReadPointer)[p];
	    time=p*tRes/picosecond;
// 	    G4cout << "	t=" << time <<", beta=" << beta << "  vx=" << (*velXReadPointer)[p] << ", vy=" << (*velYReadPointer)[p] << ", vz=" << (*velZReadPointer)[p]<< G4endl;
	    betahist->Fill(time, beta);
	    BetaLayerHist->Fill(beta, (*LayerVecReadPointer)[p]);
	    TimeLayerHist->Fill(time,(*LayerVecReadPointer)[p]);
	    BetaTimeLayerHist->Fill(beta, time, (*LayerVecReadPointer)[p]);
	}
	if(G4int(velBetaReadPointer->size()) < MaxTrackLength){
	      // layer the ion ended in (was read one element past the end of the vector:
	      // undefined behaviour, which put stopped ions in random layers in these histograms)
	      const Float_t lastLayer = LayerVecReadPointer->empty() ? 0 : LayerVecReadPointer->back();
	      if((BLikeStopped && TrackBeamLike) || (TLikeStopped && !TrackBeamLike)){
		for(int p=G4int(velBetaReadPointer->size()); p<MaxTrackLength; p++){
		    time=p*tRes/picosecond;
		    betahist->Fill(time, 0.);
		    BetaLayerHist->Fill(0., lastLayer);
		    TimeLayerHist->Fill(time,lastLayer);
		    BetaTimeLayerHist->Fill(0., time, lastLayer);
		}
	      }else if(BLikeEscape && TrackBeamLike){
		for(int p=G4int(velBetaReadPointer->size()); p<MaxTrackLength; p++){
		    time=p*tRes/picosecond;
		    betahist->Fill(time, ReadExitBbeta);
		    BetaLayerHist->Fill(ReadExitBbeta, 0);
		    TimeLayerHist->Fill(time,0);   // was Fill(ReadExitBbeta,0): beta on the time axis
		    BetaTimeLayerHist->Fill(ReadExitBbeta, time, 0);
		}
	      }else if(TLikeEscape && !TrackBeamLike){
		for(int p=G4int(velBetaReadPointer->size()); p<MaxTrackLength; p++){
		    time=p*tRes/picosecond;		    
		    betahist->Fill(time, ReadExitTbeta);
		    BetaLayerHist->Fill(ReadExitTbeta, 0);
		    TimeLayerHist->Fill(time,0);   // was Fill(ReadExitTbeta,0): beta on the time axis
		    BetaTimeLayerHist->Fill(ReadExitTbeta, time, 0);
		}
	      }
	}
	
   }
   G4cout << "done." << G4endl;
   
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSimHisto::save(G4double BeamE, G4ParticleDefinition* primary, StopSimPhysicsList *PhysList)
{
  WriteInfos(BeamE, primary, PhysList);
  WriteHistos();
  
  G4cout << "ROOT: files writing..." << G4endl;
  // stopping-power provenance, readable with  ((TObjString*)f->Get("StopSimReport"))->GetString()
  hfileROOT->cd();
  TObjString((StopSimRunControl::Instance()->Summary() + StopSimReport::Instance()->FullReport()).c_str()).Write("StopSimReport");
  StopSimDiagnostics::Instance()->Write(hfileROOT, histName);
  hfileROOT->Write();
  G4cout << "ROOT: files closing..." << G4endl;
  hfileROOT->Close();

  delete hfileROOT;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSimHisto::CreateStopHistos(G4ParticleDefinition* primary, G4Material* material, G4double BeamE, G4int LayerIndex, StopSimPhysicsList *PhysList){
  G4int nBins=512;
  
  G4double StopEl, StopNuc;
  G4double materialDensity=material -> GetDensity();
  
  G4int pZ=static_cast<G4int>(primary->GetPDGCharge());  //projectile Z
  G4int pA=primary->GetBaryonNumber();                   //projectile A
  
  char hName[512];
  char hDesc[512];
  
  sprintf(hName, "dEdx_El_Z_%i_A_%i_in_%s", pZ, pA, const_cast<char*>(material->GetName().c_str()));
  sprintf(hDesc, "el. dEdx of %s in %s", const_cast<char*>(primary->GetParticleName().c_str()), const_cast<char*>(material->GetName().c_str()));
  ElStopHistoArr[LayerIndex] = new TH1F(hName, hDesc, nBins, 0., BeamE);
  
  sprintf(hName, "dEdx_Nuc_Z_%i_A_%i_in_%s", pZ, pA, const_cast<char*>(material->GetName().c_str()));
  sprintf(hDesc, "nucl. dEdx of %s in %s", const_cast<char*>(primary->GetParticleName().c_str()), const_cast<char*>(material->GetName().c_str()));
  NucStopHistoArr[LayerIndex] = new TH1F(hName, hDesc, nBins, 0., BeamE);
  
  G4double en;
  
  for(int i=1; i<=nBins; i++){
    
    en = (i-0.5)/nBins * BeamE;
    
    StopEl=PhysList->GetElStopModel()->ComputeDEDXPerVolume(material, primary, en, DBL_MAX) / materialDensity / (MeV*cm2/(0.001*g));
    StopNuc=PhysList->GetNucStopModel()->ComputeMyDEDXPerVolume(material, primary, en, DBL_MAX) / materialDensity / (MeV*cm2/(0.001*g));
    
    ElStopHistoArr[LayerIndex]->SetBinContent(i, StopEl);
    NucStopHistoArr[LayerIndex]->SetBinContent(i, StopNuc);
  }
  
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSimHisto::NewBeamLike(const G4Step* fStep){
  
  BeamLikeWasInTarget = false;
  ExcitedByCoulex = false;
  ExcitedByTransfer = false;
  BeamLikeStopped = false;
  BeamLikeEscaped  = false;
  TargetLikeStopped = false;
  TargetLikeEscaped = false;
  TrackOmitted = false;
  WriteThisTrack = false;
  
  IPlist.clear();
    
  vertex[0]=(fStep->GetPreStepPoint()->GetPosition()).getX()/millimeter;
  vertex[1]=(fStep->GetPreStepPoint()->GetPosition()).getY()/millimeter;
  vertex[2]=(fStep->GetPreStepPoint()->GetPosition()).getZ()/millimeter - CenterOffset/millimeter;
  
  BeamLikeExitPoint[0]=0.;
  BeamLikeExitPoint[1]=0.;
  BeamLikeExitPoint[2]=0.;
  
  TargetLikeExitPoint[0]=0.;
  TargetLikeExitPoint[1]=0.;
  TargetLikeExitPoint[2]=0.;
  
  //if tracking the beam-like ion, write velocity vector
  //for the the new beam-like ion, take the PreStepPoint for the first information
  if(TrackBeamLike && (!ForceExcitation || ExcitedByCoulex || ExcitedByTransfer)){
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
  
  if(KillInLayer2){
      if(aPoint.layer>=2 && (!ExcitedByCoulex && !ExcitedByTransfer)){
	OmitTrack(fStep);
      }
  }else if(KillInLayer3){
      if(aPoint.layer>=3 && (!ExcitedByCoulex && !ExcitedByTransfer)){
	OmitTrack(fStep);
      }
  }
  
  if(TrackBeamLike && !ForceExcitation) IPlist.push_back(aPoint);
  
  if(TrackBeamLike && (!ForceExcitation || ExcitedByCoulex || ExcitedByTransfer) && GetPreviousLayer(fStep)==0 && aPoint.layer>0){       //ion was transported to the target, start tracking here
    IPlist.clear();
    aPoint.t=fStep->GetPreStepPoint()->GetProperTime();
    aPoint.vel[0]=fStep->GetPreStepPoint()->GetBeta()*((fStep->GetPreStepPoint()->GetMomentumDirection()).getX());
    aPoint.vel[1]=fStep->GetPreStepPoint()->GetBeta()*((fStep->GetPreStepPoint()->GetMomentumDirection()).getY());
    aPoint.vel[2]=fStep->GetPreStepPoint()->GetBeta()*((fStep->GetPreStepPoint()->GetMomentumDirection()).getZ());
    aPoint.beta=fStep->GetPreStepPoint()->GetBeta();
    aPoint.layer=GetLayer(fStep);
    IPlist.push_back(aPoint);
    
    vertex[0]=(fStep->GetPostStepPoint()->GetPosition()).getX()/millimeter;
    vertex[1]=(fStep->GetPostStepPoint()->GetPosition()).getY()/millimeter;
    vertex[2]=(fStep->GetPostStepPoint()->GetPosition()).getZ()/millimeter - CenterOffset/millimeter;
  }
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSimHisto::NewBeamLikeFromTransfer(const G4Step* fStep){
  
  if(TrackBeamLike){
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

void StopSimHisto::NewTargetLike(const G4Step* fStep){
  
  if(!TrackBeamLike){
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

void StopSimHisto::BeamLikeInteraction(const G4Step* fStep){
  
  if(TrackOmitted){	//have to kill the track again if OmitTrack() was called for a track of a secondary
    fStep->GetTrack()->SetTrackStatus(fKillTrackAndSecondaries);
    return;
  }
    
  aPoint.layer=GetLayer(fStep); //needed to check if leaving world or killing in target layer 2 or 3
  
  if(aPoint.layer>0) BeamLikeWasInTarget=true;
  else if(BeamLikeWasInTarget){	//particle leaving the target - kill it -> nothing will change anymore..
    fStep->GetTrack()->SetTrackStatus(fStopAndKill);
  }
  
  if(KillInLayer2){
      if(aPoint.layer>=2 && (!ExcitedByCoulex && !ExcitedByTransfer)){
	OmitTrack(fStep);
      }
  }else if(KillInLayer3){
      if(aPoint.layer>=3 && (!ExcitedByCoulex && !ExcitedByTransfer)){
	OmitTrack(fStep);
      }
  }
  
  //write velocity vector
  if(TrackBeamLike && (!ForceExcitation || ExcitedByCoulex || ExcitedByTransfer)){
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

void StopSimHisto::TargetLikeInteraction(const G4Step* fStep){
  
  if(TrackOmitted){
    fStep->GetTrack()->SetTrackStatus(fKillTrackAndSecondaries);
  }
  
  aPoint.layer=GetLayer(fStep); //needed to check if leaving world
  
  //write velocity vector
  if(!TrackBeamLike){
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

void StopSimHisto::ExcitationReaction(const G4Step* fStep, G4bool coulex, G4bool transfer, G4int layer){
  
  stepper->ExcitedIon(layer);
  if(ExcitedByCoulex || ExcitedByTransfer){
    stepper->MultExc(layer);
    OmitTrack(fStep);
    return;
  }
  
  vertex[0]=(fStep->GetPostStepPoint()->GetPosition()).getX()/millimeter;
  vertex[1]=(fStep->GetPostStepPoint()->GetPosition()).getY()/millimeter;
  vertex[2]=(fStep->GetPostStepPoint()->GetPosition()).getZ()/millimeter - CenterOffset/millimeter;
  
  StopSimRunControl::Instance()->ReactionHappened();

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

void StopSimHisto::OmitTrack(const G4Step* fStep){
  
  fStep->GetTrack()->SetTrackStatus(fKillTrackAndSecondaries);
  TrackOmitted=true;
  IPlist.clear();
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSimHisto::BeamLikeDone(const G4Step* fStep){
  if(!TrackOmitted){
      ExitBtheta=(fStep->GetPostStepPoint()->GetMomentumDirection()).getTheta()/degree;
      ExitBphi=(fStep->GetPostStepPoint()->GetMomentumDirection()).getPhi()/degree;
      ExitBbeta=fStep->GetPostStepPoint()->GetBeta();
      ExitBkinE=fStep->GetPostStepPoint()->GetKineticEnergy()/MeV;
      
      if((!fStep->GetTrack()->GetNextVolume()) || (fStep->GetTrack()->GetNextVolume()->GetName()=="World")){	//ion escaped from the target
	stepper->EscapedPrimary();
	BeamLikeEscaped=true;
	if(ForceBeamLike){
	  if(haveMaxBTheta && ExitBtheta > MaxBTheta/degree) OmitTrack(fStep);
	  if(haveMinBTheta && ExitBtheta < MinBTheta/degree) OmitTrack(fStep);
	}
	
	BeamLikeExitPoint[0]=(fStep->GetPostStepPoint()->GetPosition()).getX()/millimeter;
	BeamLikeExitPoint[1]=(fStep->GetPostStepPoint()->GetPosition()).getY()/millimeter;
	BeamLikeExitPoint[2]=(fStep->GetPostStepPoint()->GetPosition()).getZ()/millimeter - CenterOffset/millimeter;;
	
      }else{	//ion is stopped in the target
	BeamLikeStopped=true;
	stepper->StoppedPrimary(GetLayer(fStep));
	if(ForceBeamLike){
	  OmitTrack(fStep);
	}
      }      
  }
  
  if(ForceExcitation && (!ExcitedByCoulex && !ExcitedByTransfer)){	//ion not excited - omit track
    OmitTrack(fStep);
  }
  
  if(!TrackOmitted && (TrackBeamLike || WriteThisTrack)){
    WriteTrack();    
  }
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSimHisto::TargetLikeDone(const G4Step* fStep){
  if(!TrackOmitted){
      ExitTtheta=(fStep->GetPostStepPoint()->GetMomentumDirection()).getTheta()/degree;
      ExitTphi=(fStep->GetPostStepPoint()->GetMomentumDirection()).getPhi()/degree;
      ExitTbeta=fStep->GetPostStepPoint()->GetBeta();
      ExitTkinE=fStep->GetPostStepPoint()->GetKineticEnergy()/MeV;
      
      if((!fStep->GetTrack()->GetNextVolume()) || (fStep->GetTrack()->GetNextVolume()->GetName()=="World")){	//ion escaped
	stepper->EscapedSecondary();
	TargetLikeEscaped=true;
	
	if(ForceTargetLike){
	  if(haveMaxTTheta && ExitTtheta > MaxTTheta/degree) OmitTrack(fStep);
	  if(haveMinTTheta && ExitTtheta < MinTTheta/degree) OmitTrack(fStep);
	}
	
	TargetLikeExitPoint[0]=(fStep->GetPostStepPoint()->GetPosition()).getX()/millimeter;
	TargetLikeExitPoint[1]=(fStep->GetPostStepPoint()->GetPosition()).getY()/millimeter;
	TargetLikeExitPoint[2]=(fStep->GetPostStepPoint()->GetPosition()).getZ()/millimeter - CenterOffset/millimeter;;
	
      } else{	//ion is stopped
	TargetLikeStopped=true;
	stepper->StoppedSecondary(GetLayer(fStep));
	if(ForceTargetLike){
	  OmitTrack(fStep);
	}
      }
  }
  
  if(!TrackOmitted && !TrackBeamLike){
    WriteThisTrack=true;    
  }

}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSimHisto::WriteTrack(){
  stepper->CountedIon();
  
 /* G4cout << " <<<<< Writing Track >>>>>" << G4endl;
 
  G4cout << "	TrackBeamLike = " << TrackBeamLike << G4endl;
  G4cout << "	ExcitedByCoulex = " << ExcitedByCoulex  << G4endl;
  G4cout << "	ExcitedByTransfer = "<<ExcitedByTransfer << G4endl;
  G4cout << "	BeamLikeStopped = "<<BeamLikeStopped << G4endl;
  G4cout << "	BeamLikeEscaped  = "<<BeamLikeEscaped << G4endl;
  G4cout << "	TargetLikeStopped = "<<TargetLikeStopped << G4endl;
  G4cout << "	TargetLikeEscaped = "<<TargetLikeEscaped << G4endl;
    
  G4cout << "	vertex[0] = " << vertex[0]*1000 << "µm" << G4endl;
  G4cout << "	vertex[1] = " << vertex[1]*1000 << "µm" << G4endl;
  G4cout << "	vertex[2] = " << vertex[2]*1000 << "µm" << G4endl << G4endl;
  
  if(BeamLikeEscaped){
    G4cout << "	ExitBtheta = " << ExitBtheta << G4endl;
    G4cout << "	ExitBphi = " << ExitBphi << G4endl;
    G4cout << "	ExitBbeta = " << ExitBbeta << G4endl;
  }
  G4cout << "	ExitBkinE = " << ExitBkinE << G4endl << G4endl;
  
  
  if(TargetLikeEscaped){
    G4cout << "	ExitTtheta = " << ExitTtheta << G4endl;
    G4cout << "	ExitTphi = " << ExitTphi << G4endl;
    G4cout << "	ExitTbeta = " << ExitTbeta << G4endl;
  }
  G4cout << "	ExitTkinE = " << ExitTkinE << G4endl<< std::fixed << std::setprecision(5) << G4endl;*/         
     
  
   InterpolateTrack();

   {  // end-of-run diagnostics (bookkeeping only)
     StopSimDiagnostics::Trace d;
     d.nPoints = G4int(velBeta.size());
     d.stopped = TrackBeamLike ? BeamLikeStopped : TargetLikeStopped;
     d.escaped = TrackBeamLike ? BeamLikeEscaped : TargetLikeEscaped;
     d.endLayer = LayerVec.empty() ? 0 : G4int(LayerVec.back());
     d.reactionLayer = (ExcitedByCoulex || ExcitedByTransfer) ? ExcitationLayer : -1;
     d.transfer = ExcitedByTransfer;
     d.vertexZ_um = vertex[2]*millimeter/micrometer;
     d.beta0 = velBeta.empty() ? 0. : velBeta[0];
     const G4double v = velBeta.empty() ? 0. : std::sqrt(velX[0]*velX[0] + velY[0]*velY[0] + velZ[0]*velZ[0]);
     d.angle0_deg = v > 0 ? std::acos(std::max(-1., std::min(1., velZ[0]/v)))/degree : 0.;
     StopSimDiagnostics::Instance()->TraceWritten(d);
   }

   TraceTree->Fill();
   if(ExcitedByCoulex || ExcitedByTransfer) StopSimRunControl::Instance()->ReactionRecorded();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSimHisto::InterpolateTrack(){
  velX.clear();
  velY.clear();
  velZ.clear();
  velBeta.clear();
  LayerVec.clear();
  
  
  G4int CurIndex = 0;
  G4double TimeOffset=IPlist[0].t;
  G4double AFac; 
  
  G4int MaxAllowedLength=5000; //maximum number of points written

  /// first point in track
  velX.push_back(IPlist[0].vel[0]);
  velY.push_back(IPlist[0].vel[1]);
  velZ.push_back(IPlist[0].vel[2]);
  velBeta.push_back(IPlist[0].beta);
  LayerVec.push_back(IPlist[0].layer);

  //look for new maximum beta
  if(IPlist[0].beta > MaxBeta) MaxBeta=IPlist[0].beta;

  /// find the next point beeing at least tRes behind the last recorded point
  while((tRes*velX.size())<(IPlist.back().t-TimeOffset) && (G4int(velX.size()) < MaxAllowedLength-1)){
    
	  while(CurIndex < int(IPlist.size() - 1) && ((IPlist[CurIndex].t/picosecond-TimeOffset/picosecond) <= tRes*velX.size()/picosecond)){
	    CurIndex++;
	  }
	  //Interpolate between the points at CurIndex and CurIndex-1;
		    AFac=((tRes*velX.size() + TimeOffset) - IPlist[CurIndex-1].t)/(IPlist[CurIndex].t - IPlist[CurIndex-1].t);
		  
		    velX.push_back(IPlist[CurIndex-1].vel[0] + ((IPlist[CurIndex].vel[0] - IPlist[CurIndex-1].vel[0])*AFac));
		    velY.push_back(IPlist[CurIndex-1].vel[1] + ((IPlist[CurIndex].vel[1] - IPlist[CurIndex-1].vel[1])*AFac));
		    velZ.push_back(IPlist[CurIndex-1].vel[2] + ((IPlist[CurIndex].vel[2] - IPlist[CurIndex-1].vel[2])*AFac));
		    velBeta.push_back(IPlist[CurIndex-1].beta + ((IPlist[CurIndex].beta - IPlist[CurIndex-1].beta)*AFac));
		    LayerVec.push_back(IPlist[CurIndex].layer);
  }

  /// last point in track
  velX.push_back(IPlist.back().vel[0]);
  velY.push_back(IPlist.back().vel[1]);
  velZ.push_back(IPlist.back().vel[2]);
  velBeta.push_back(IPlist.back().beta);
  LayerVec.push_back(IPlist.back().layer);
  if(G4int(velX.size())>MaxTrackLength) MaxTrackLength=G4int(velX.size());
  
  
  if(G4int(velX.size()) >= MaxAllowedLength) G4cout << "Maximum track length of " << MaxAllowedLength<< " reached!" << G4endl;
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

G4int StopSimHisto::GetLayer(const G4Step* fStep){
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

G4int StopSimHisto::GetPreviousLayer(const G4Step* fStep){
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

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSimHisto::LayerInfo(G4Material* mat, G4float thick){
     LayerMatVec.push_back(mat);
     LayerThickVec.push_back(thick);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSimHisto::setFileName(const G4String& nam) 
{
  histName = nam;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSimHisto::PrintInfo(){
	G4cout << G4endl << "***********************************" << G4endl;
	G4cout << 	    "***   Data acquistion settings: ***" << G4endl;
	G4cout << 	    "*********************************************************************************************" << G4endl;
	G4cout << "***   TIMESTEPS are "<<tRes/picosecond<<"ps"<<G4endl;
	
	if(TrackBeamLike) G4cout << "***   Tracking beam-like ions"<<G4endl;
	else G4cout << "***   Tracking target-like ions"<<G4endl;
	if(ForceTargetLike || ForceBeamLike){
	  G4cout << "***   COINCIDENCE CONDITION SET:" << G4endl;
	  if(ForceTargetLike){
	    G4cout << "***      Only Events with escaping target-like Recoil are recorded"<<G4endl;
	    if(haveMaxTTheta && haveMinTTheta) G4cout << "***      Tracking only when target-like Recoil leaves with " << MinTTheta/degree << "deg < Theta < " << MaxTTheta/degree << "deg" << G4endl;
	    else if(haveMaxTTheta) G4cout << "***      Tracking only when target-like Recoil leaves with Theta < " << MaxTTheta/degree << "deg" << G4endl;
	    else if(haveMinTTheta) G4cout << "***      Tracking only when target-like Recoil leaves with Theta > " << MinTTheta/degree << "deg" << G4endl;
	    else G4cout << "***       Tracking for all target-like Recoil exit angles Theta" << G4endl;
	  }  
	  if(ForceBeamLike){
	    G4cout << "***      Only Events with escaping beam-like Recoil are recorded"<<G4endl;
	    if(haveMaxBTheta && haveMinBTheta) G4cout << "***      Tracking only when beam-like Recoil leaves with " << MinBTheta/degree << "deg < Theta < " << MaxBTheta/degree << "deg" << G4endl;
	    else if(haveMaxTTheta) G4cout << "***      Tracking only when beam-like Recoil leaves with Theta < " << MaxBTheta/degree << "deg" << G4endl;
	    else if(haveMinTTheta) G4cout << "***      Tracking only when beam-like Recoil leaves with Theta > " << MinBTheta/degree << "deg" << G4endl;
	    else G4cout << "***      Tracking for all beam-like Recoil exit angles Theta" << G4endl;
	  }
	}else G4cout << "***   COINCIDENCE CONDITION -NOT- SET: Tracks of beam-like ions are recorded nevertheless "<<G4endl<<"***                                   target-like and beam-like Recoils are stopped in the target."<<G4endl;
	if(KillInLayer3 && !KillInLayer2) G4cout << "***   NOT TRACKING ions that are not excited in the first or second target layer" << G4endl;
	else if(KillInLayer2)  G4cout << "***   NOT TRACKING ions that are not excited in the first target layer" << G4endl;
	if(ForceExcitation || ForceTargetLike)G4cout << "***   ONLY WRITING DATA of excited ions" << G4endl;
	else G4cout << "***   WRITING DATA of all ions - excited or not" << G4endl;  
	
	G4cout << 	    "*********************************************************************************************" << G4endl;
	
} 

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSimHisto::XSecHistoTransfer(int nEbins, double *E_vals, int nTbins, double *T_vals, int pZ, int pA, int tZ, int tA, std::vector<std::vector<G4double> > XsecTable){
	char name_buff[500];
	char desc_buff[500];
	
	sprintf(name_buff, "XSecTableTransfer_Z%i_A%i", tZ, tA);
	sprintf(desc_buff, "Differential transfer reaction cross section in mb for target Z=%i, A=%i, beam Z=%i, A=%i as function of beam energy", tZ, tA, pZ, pA);
	
	G4double* Tbins=new G4double[nTbins+1];
	Tbins[0]=(T_vals[0]-0.5*(T_vals[1]-T_vals[0]))/degree;
	for(int t=1; t<nTbins; t++){
	  Tbins[t]=(T_vals[t-1]+0.5*(T_vals[t]-T_vals[t-1]))/degree;
	}
	Tbins[nTbins]=(T_vals[nTbins-1]+0.5*(T_vals[nTbins-1]-T_vals[nTbins-2]))/degree;
		
	G4double* Ebins=new G4double[nEbins+1];
	Ebins[0]=std::max(-0.5, (E_vals[0]-0.5*(E_vals[1]-E_vals[0]))/MeV);
	for(int t=1; t<nEbins; t++){
	  Ebins[t]=(E_vals[t-1]+0.5*(E_vals[t]-E_vals[t-1]))/MeV;
	}
	Ebins[nEbins]=E_vals[nEbins-1]/MeV+0.5;
	
	XSecDir->cd();
	TH2F* XsecHist = new TH2F(name_buff, desc_buff, nEbins, Ebins, nTbins, Tbins);
	XsecHist->GetXaxis()->SetTitle("Projektile kinetic Energy [MeV]");
	XsecHist->GetYaxis()->SetTitle("CM scattering angle [deg]");
	
	for(int e=0; e<nEbins; e++){
	  for(int t=0; t<nTbins; t++){
	    XsecHist->Fill(E_vals[e]/MeV, T_vals[t]/degree, XsecTable[e][t]/barn*1000);
	  }
	}
	
	hfileROOT->cd();
	
	delete Tbins;
	delete Ebins;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSimHisto::XSecHisto(int nEbins, double *E_vals, int nTbins, double *T_vals, int pZ, int pA, int tZ, int tA, std::vector<std::vector<G4double> > XsecTable){
	char name_buff[500];
	char desc_buff[500];
	
	sprintf(name_buff, "XSecTable_Z%i_A%i", tZ, tA);
	sprintf(desc_buff, "Differential reaction cross section in mb for target Z=%i, A=%i, beam Z=%i, A=%i as function of beam energy", tZ, tA, pZ, pA);
	
	
	G4double Tmin=T_vals[0]/degree-0.5*(T_vals[1]/degree-T_vals[0]/degree);
	G4double Tmax=T_vals[nTbins-1]/degree + 0.5*(T_vals[1]/degree-T_vals[0]/degree);
	
	XSecDir->cd();
	TH2F* XsecHist = new TH2F(name_buff, desc_buff, nEbins, E_vals[0]-0.5*(E_vals[1]-E_vals[0]), E_vals[nEbins-1] + 0.5*(E_vals[1]-E_vals[0]), nTbins, Tmin, Tmax);
	XsecHist->GetXaxis()->SetTitle("Projektile kinetic Energy [MeV]");
	XsecHist->GetYaxis()->SetTitle("CM scattering angle [deg]");
	
	G4cout << "XsecHist: " << nEbins<< " Ebins from " << E_vals[0]-0.5*(E_vals[1]-E_vals[0]) << " to " <<  E_vals[nEbins-1] + 0.5*(E_vals[1]-E_vals[0]) <<", " 
	<< nTbins <<" theta bins from " << Tmin << " to " << Tmax << G4endl;
	
	for(int e=0; e<nEbins; e++){
	  for(int t=0; t<nTbins; t++){
	    XsecHist->Fill(E_vals[e]/MeV, T_vals[t]/degree, XsecTable[e][t]/barn*1000);
	  }
	}
	
	hfileROOT->cd();
}
void StopSimHisto::XSecHistoClx(int nEbins, double *E_vals, int nTbins, double *T_vals, int pZ, int pA, int tZ, int tA, std::vector<std::vector<G4double> > XsecTableClx){
	char name_buff[500];
	char desc_buff[500];
	
	sprintf(name_buff, "XSecTableClx_Z%i_A%i", tZ, tA);
	sprintf(desc_buff, "Differential reaction cross section in mb calculated with CLX for target Z=%i, A=%i, beam Z=%i, A=%i as function of beam energy", tZ, tA, pZ, pA);
	
	
	G4double Tmin=T_vals[0]/degree-0.5*(T_vals[1]/degree-T_vals[0]/degree);
	G4double Tmax=T_vals[nTbins-1]/degree + 0.5*(T_vals[1]/degree-T_vals[0]/degree);
	
	XSecDir->cd();
	TH2F* XsecHistClx = new TH2F(name_buff, desc_buff, nEbins, E_vals[0]-0.5*(E_vals[1]-E_vals[0]), E_vals[nEbins-1] + 0.5*(E_vals[1]-E_vals[0]), nTbins, Tmin, Tmax);
	XsecHistClx->GetXaxis()->SetTitle("Projektile kinetic Energy [MeV]");
	XsecHistClx->GetYaxis()->SetTitle("CM scattering angle [deg]");
	
	for(int e=0; e<nEbins; e++){
	  for(int t=0; t<nTbins; t++){
	    XsecHistClx->Fill(E_vals[e]/MeV, T_vals[t]/degree, XsecTableClx[e][t]/barn*1000);
	  }
	}
	
	hfileROOT->cd();
}
void StopSimHisto::XSecHistoDweiko(int nEbins, double *E_vals, int nTbins, double *T_vals, int pZ, int pA, int tZ, int tA, std::vector<std::vector<G4double> > XsecTableDweiko){
	char name_buff[500];
	char desc_buff[500];
	
	sprintf(name_buff, "XSecTableDweiko_Z%i_A%i", tZ, tA);
	sprintf(desc_buff, "Differential reaction cross section in mb calculated with DWEIKO for target Z=%i, A=%i, beam Z=%i, A=%i as function of beam energy", tZ, tA, pZ, pA);
	
	
	G4double Tmin=T_vals[0]/degree-0.5*(T_vals[1]/degree-T_vals[0]/degree);
	G4double Tmax=T_vals[nTbins-1]/degree + 0.5*(T_vals[1]/degree-T_vals[0]/degree);
	
	XSecDir->cd();
	TH2F* XsecHistDweiko = new TH2F(name_buff, desc_buff, nEbins, E_vals[0]-0.5*(E_vals[1]-E_vals[0]), E_vals[nEbins-1] + 0.5*(E_vals[1]-E_vals[0]), nTbins, Tmin, Tmax);
	XsecHistDweiko->GetXaxis()->SetTitle("Projektile kinetic Energy [MeV]");
	XsecHistDweiko->GetYaxis()->SetTitle("CM scattering angle [deg]");
	
	for(int e=0; e<nEbins; e++){
	  for(int t=0; t<nTbins; t++){
	    XsecHistDweiko->Fill(E_vals[e]/MeV, T_vals[t]/degree, XsecTableDweiko[e][t]/barn*1000);
	  }
	}
	
	hfileROOT->cd();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....
