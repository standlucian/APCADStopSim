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
#include "G4Threading.hh"
#include "StopSimReport.hh"
#include "StopSimDiagnostics.hh"
#include "StopSimRunControl.hh"
#include "StopSimStepMax.hh"
#include "StopSimHistoMessenger.hh"
#include "StopSimSteppingMessenger.hh"
#include "StopSimPhysicsList.hh"
#include "StopSimElStopModel.hh"
#include "StopSimNucStopModel.hh"
#include "TROOT.h"
#include "TDirectory.h"
#include <algorithm>
#include <sstream>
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
  MaxTrackLength=0;
  MaxBeta=0.;
  S.tRes = StopSimStepMax::tRes;   // default until /StopSim/histo/setTRes
  
  gROOT->ProcessLine("#include <vector>");
  
  messenger = new StopSimHistoMessenger(this);
  steppingMessenger = new StopSimSteppingMessenger(this);

}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

StopSimHisto::~StopSimHisto()
{
  delete messenger;
  delete steppingMessenger;
  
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
  
  Float_t TimeRes=S.tRes/picosecond;
  Float_t MaxTime=(MaxTrackLength-1)*S.tRes/picosecond;
  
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
  InfoTree->Branch("TrackBeamLike",&S.TrackBeamLike,"TrackBeamLike/O");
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
// MaxTrackLength*S.tRes/picosecond;

   G4cout << "Creating histograms...";
   G4float beta, time;

   betahist = new TH2F("betahist", "absolute velocity vs. time", MaxTrackLength, -(0.5*S.tRes)/picosecond, (MaxTrackLength-0.5)*S.tRes/picosecond, 512, 0., MaxBeta*1.01);
   BetaLayerHist = new TH2F("BetaLayerHist", "absolute velocity vs. layer number", 512, 0., MaxBeta*1.01, nLayers+1, -0.5, 0.5+nLayers);
   TimeLayerHist = new TH2F("TimeLayerHist", "time vs. layer number", MaxTrackLength, -(0.5*S.tRes)/picosecond, (MaxTrackLength-0.5)*S.tRes/picosecond, nLayers+1, -0.5, 0.5+nLayers);
   BetaTimeLayerHist = new TH3F("BetaTimeLayerHist", "Target layer number vs. time and velocity", 512, 0., MaxBeta*1.01, MaxTrackLength, -(0.5*S.tRes)/picosecond, (MaxTrackLength-0.5)*S.tRes/picosecond, nLayers+1, -0.5, 0.5+nLayers);
     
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
	    time=p*S.tRes/picosecond;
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
	      if((BLikeStopped && S.TrackBeamLike) || (TLikeStopped && !S.TrackBeamLike)){
		for(int p=G4int(velBetaReadPointer->size()); p<MaxTrackLength; p++){
		    time=p*S.tRes/picosecond;
		    betahist->Fill(time, 0.);
		    BetaLayerHist->Fill(0., lastLayer);
		    TimeLayerHist->Fill(time,lastLayer);
		    BetaTimeLayerHist->Fill(0., time, lastLayer);
		}
	      }else if(BLikeEscape && S.TrackBeamLike){
		for(int p=G4int(velBetaReadPointer->size()); p<MaxTrackLength; p++){
		    time=p*S.tRes/picosecond;
		    betahist->Fill(time, ReadExitBbeta);
		    BetaLayerHist->Fill(ReadExitBbeta, 0);
		    TimeLayerHist->Fill(time,0);   // was Fill(ReadExitBbeta,0): beta on the time axis
		    BetaTimeLayerHist->Fill(ReadExitBbeta, time, 0);
		}
	      }else if(TLikeEscape && !S.TrackBeamLike){
		for(int p=G4int(velBetaReadPointer->size()); p<MaxTrackLength; p++){
		    time=p*S.tRes/picosecond;		    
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

void StopSimHisto::LayerInfo(G4Material* mat, G4float thick){
     LayerMatVec.push_back(mat);
     LayerThickVec.push_back(thick);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSimHisto::setTimeRes(G4float t)
{
  S.tRes = t;
  StopSimStepMax::tRes = t;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSimHisto::AddTrace(StopSimTrace&& trace)
{
  std::lock_guard<std::mutex> lock(fTracesMutex);
  fTraces.push_back(std::move(trace));
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSimHisto::FinishTraces()
{
  std::lock_guard<std::mutex> lock(fTracesMutex);
  // event order (an event may hold more than one trace: keep their order)
  std::stable_sort(fTraces.begin(), fTraces.end(),
                   [](const StopSimTrace& a, const StopSimTrace& b) { return a.eventID < b.eventID; });

  // Reaction target reached: end with the event of the target-th recorded
  // reaction, as a single thread would have. Every earlier event was simulated
  // completely (events are handed out one at a time and in order, and the run
  // stops softly); later ones only because other threads were still busy.
  StopSimRunControl* rc = StopSimRunControl::Instance();
  if (rc->StoppedOnTarget()) {
    long recorded = 0;
    for (size_t i = 0; i < fTraces.size(); i++) {
      if (fTraces[i].reaction && ++recorded == rc->GetReactionTarget()) {
        const G4int lastEvent = fTraces[i].eventID;
        size_t end = i + 1;
        while (end < fTraces.size() && fTraces[end].eventID == lastEvent) {
          if (fTraces[end].reaction) recorded++;
          end++;
        }
        if (end < fTraces.size())
          G4cout << "[StopSim] Reaction target reached in event " << lastEvent << ": "
                 << fTraces.size() - end << " trace(s) of later events (simulated by other"
                    " threads meanwhile) are not written." << G4endl;
        fTraces.resize(end);
        rc->TrimToEvent(lastEvent, recorded);
        break;
      }
    }
  }

  for (const StopSimTrace& t : fTraces) {
    velX = t.velX; velY = t.velY; velZ = t.velZ; velBeta = t.velBeta; LayerVec = t.layer;
    for (int k = 0; k < 3; k++) {
      vertex[k] = t.vertex[k];
      TargetLikeExitPoint[k] = t.exitT[k];
      BeamLikeExitPoint[k] = t.exitB[k];
    }
    ExitTtheta = t.ExitTtheta; ExitTphi = t.ExitTphi; ExitTbeta = t.ExitTbeta; ExitTkinE = t.ExitTkinE;
    ExitBtheta = t.ExitBtheta; ExitBphi = t.ExitBphi; ExitBbeta = t.ExitBbeta; ExitBkinE = t.ExitBkinE;
    TargetLikeStopped = t.TargetLikeStopped; TargetLikeEscaped = t.TargetLikeEscaped;
    BeamLikeStopped = t.BeamLikeStopped; BeamLikeEscaped = t.BeamLikeEscaped;
    if (!t.velBeta.empty() && t.velBeta[0] > MaxBeta) MaxBeta = t.velBeta[0];
    if (G4int(t.velX.size()) > MaxTrackLength) MaxTrackLength = G4int(t.velX.size());
    StopSimDiagnostics::Instance()->TraceWritten(t.diag);
    TraceTree->Fill();
  }
  fTraces.clear();
  fTraces.shrink_to_fit();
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
	G4cout << "***   TIMESTEPS are "<<S.tRes/picosecond<<"ps"<<G4endl;
	
	if(S.TrackBeamLike) G4cout << "***   Tracking beam-like ions"<<G4endl;
	else G4cout << "***   Tracking target-like ions"<<G4endl;
	if(S.ForceTargetLike || S.ForceBeamLike){
	  G4cout << "***   COINCIDENCE CONDITION SET:" << G4endl;
	  if(S.ForceTargetLike){
	    G4cout << "***      Only Events with escaping target-like Recoil are recorded"<<G4endl;
	    if(S.haveMaxTTheta && S.haveMinTTheta) G4cout << "***      Tracking only when target-like Recoil leaves with " << S.MinTTheta/degree << "deg < Theta < " << S.MaxTTheta/degree << "deg" << G4endl;
	    else if(S.haveMaxTTheta) G4cout << "***      Tracking only when target-like Recoil leaves with Theta < " << S.MaxTTheta/degree << "deg" << G4endl;
	    else if(S.haveMinTTheta) G4cout << "***      Tracking only when target-like Recoil leaves with Theta > " << S.MinTTheta/degree << "deg" << G4endl;
	    else G4cout << "***       Tracking for all target-like Recoil exit angles Theta" << G4endl;
	  }  
	  if(S.ForceBeamLike){
	    G4cout << "***      Only Events with escaping beam-like Recoil are recorded"<<G4endl;
	    if(S.haveMaxBTheta && S.haveMinBTheta) G4cout << "***      Tracking only when beam-like Recoil leaves with " << S.MinBTheta/degree << "deg < Theta < " << S.MaxBTheta/degree << "deg" << G4endl;
	    else if(S.haveMaxTTheta) G4cout << "***      Tracking only when beam-like Recoil leaves with Theta < " << S.MaxBTheta/degree << "deg" << G4endl;
	    else if(S.haveMinTTheta) G4cout << "***      Tracking only when beam-like Recoil leaves with Theta > " << S.MinBTheta/degree << "deg" << G4endl;
	    else G4cout << "***      Tracking for all beam-like Recoil exit angles Theta" << G4endl;
	  }
	}else G4cout << "***   COINCIDENCE CONDITION -NOT- SET: Tracks of beam-like ions are recorded nevertheless "<<G4endl<<"***                                   target-like and beam-like Recoils are stopped in the target."<<G4endl;
	if(S.KillInLayer3 && !S.KillInLayer2) G4cout << "***   NOT TRACKING ions that are not excited in the first or second target layer" << G4endl;
	else if(S.KillInLayer2)  G4cout << "***   NOT TRACKING ions that are not excited in the first target layer" << G4endl;
	if(S.ForceExcitation || S.ForceTargetLike)G4cout << "***   ONLY WRITING DATA of excited ions" << G4endl;
	else G4cout << "***   WRITING DATA of all ions - excited or not" << G4endl;  
	
	G4cout << 	    "*********************************************************************************************" << G4endl;
	
} 

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSimHisto::XSecHistoTransfer(int nEbins, double *E_vals, int nTbins, double *T_vals, int pZ, int pA, int tZ, int tA, std::vector<std::vector<G4double> > XsecTable){
  if(!G4Threading::IsMasterThread()) return;   // ROOT objects: master only (workers build the same tables)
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
  if(!G4Threading::IsMasterThread()) return;   // ROOT objects: master only (workers build the same tables)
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
  if(!G4Threading::IsMasterThread()) return;   // ROOT objects: master only (workers build the same tables)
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
  if(!G4Threading::IsMasterThread()) return;   // ROOT objects: master only (workers build the same tables)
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
