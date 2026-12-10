/// **********************************************************************
/// ** FILE: readmatrix.cc
/// ** Loading and storing stopping matrices, handling projections, 
/// ** do trace selection
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// ***********************************************************************

#include <iostream>
#include <fstream>
#include <iomanip>
#include <cstdlib>
#include <cmath>
#include <string>
#include <algorithm>

#include <TROOT.h>
#include <TTree.h>
#include <TFile.h>
#include <TH2F.h>
#include <TH1D.h>
#include <TBranch.h>
#include <TVector3.h>
#include <TRotation.h>

#include "readmatrix.h"
#include "fitmanager3D.h"
#include "sessionhandler.h"
#include "projector.h"
#include "NormArr.h"

MatrixReader* MatrixReader::fReader = 0;

MatrixReader* MatrixReader::getInstance()
{
    if(!fReader) {
	fReader = new MatrixReader();
    }
    return fReader;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

MatrixReader::MatrixReader(){
    
    VMAX=0.0950226/2.; //results in shiftMax=0.05xxxxx
    
    shiftMax=sqrt(1-VMAX*VMAX)/(1-VMAX) - 1;//, but set it now 0.1 for downwards-compatibility
    shift_bins=1023;
    shiftRes=2*shiftMax/shift_bins;
    cTimesPS = 0.299792458;	//speed of light times one picosecond in millimeter;
    time_bins=1;		//init with 1 to avoid problems when initiating dynamic arrays
    TracesRead=false;
    
    ProposedExtTime=0.;	//Time for tracking ions after they are stopped / have left the target to be used for the next projection
    ProposedExtTRes=10.;//Time resolution for tracking ions after they are stopped / have left the target to be used for the next projection
    ExtTime=0.;		//Time for tracking ions after they are stopped / have left the target
    ExtTRes=10.;	//Time resolution for tracking ions after they are stopped / have left the target
    ExtTime_bins=0;
    ProposedExitVelDopplerCorr=false;
    ExitVelDopplerCorr=false;
    ProposedExitVelError=0.;
    ExitVelError=0.;
    ProposedExitVelOffset=0.;
    ExitVelOffset=0.;
    ProposedDeExcPositionOffset=0.;
    DeExcPositionOffset=0.;
    ProposedTargetLongPos=0;
    TargetLongPos=0;
    BeamXPos=0.;
    ProposedBeamXPos=0.;
    BeamYPos=0.;
    ProposedBeamYPos=0.;
    ProposedPosRes=5/2.35;		//Detector Position Resolution, to be used for the next projection
    PosRes=5/2.35;			//Detector Position Resolution
    ProposedVertexKnown=true;
    VertexKnown=true;
    ProposedBetaMeasured=true;
    BetaMeasured=true;
    ProposedBetaFixedVal=0.1;
    BetaFixedVal=0.1;
    ProposedIonDirMeasured=true;
    IonDirMeasured=true;
    
    
    PI=4*atan2(1,1)/180; //to transform from degree to rad
   
    nProjections = 1; // each weighted by cos(n*phi_gamma_particle), n=0, ..., 4
    ProposedNProjections = 1;
    nProjThreads = min(nProjections,getNumCores());
    
    projections=NULL;
    HighestFilledShiftBin=NULL;
    LowestFilledShiftBin=NULL;
    HighestFilledShiftBinPerTime=NULL;
    LowestFilledShiftBinPerTime=NULL;
    NeedProjectionUpdate=false;
    theta_bins=0;
    
    GammaType=0;      //type of the germanium detectors:
                      //0 - full Germanium array (AGATA/GRETA-Type)
                      //1 - cylindrical Germanium Detector
    GammaGridSpacing=1.;//spacing of the meshpoint for numerical integration of ion trajetory
			//projections over the gamma detector solid angle
			//for gamma det type 0-> mesh in azimuth angle, value is in degree
			//for gama det type 1-> mesh in x and y on the detector front face, value is in mm
    
    sHandler = SessionHandler::getInstance();
}

MatrixReader::~MatrixReader(){
  
  if(projections){
    for(int i=0; i<theta_bins; i++){
      for(int n=0; n<nProjections; n++) DeleteStopMat(&(projections[n][i]));
      delete[] HighestFilledShiftBinPerTime[i];
      delete[] LowestFilledShiftBinPerTime[i];
    }
    
    delete[] HighestFilledShiftBin;
    delete[] LowestFilledShiftBin;
    
    delete[] HighestFilledShiftBinPerTime;
    delete[] LowestFilledShiftBinPerTime;
  }
  
  for(unsigned int i=0; i<RecoilHitPatHists.size(); i++){
    if(RecoilHitPatHists[i]) delete RecoilHitPatHists[i];
  }
  RecoilHitPatHists.clear();
  
  RecoilHitPatUseWhichAxis.clear();
  
  fReader=0;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

//function vor the effective solid angle element

Double_t MatrixReader::OmegaCorr(TVector3 IonPos,TVector3 DetPos, TVector3 DiffVec){

  Double_t TanKorr = abs((DetPos.Mag())/(DiffVec.Mag()));
  Double_t AngleKorr = abs((DetPos.Unit())*(DiffVec.Unit()));

  return (TanKorr*TanKorr*AngleKorr);

}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

Double_t MatrixReader::GetP2(TVector3 IonPos,TVector3 DetPos, TVector3 Photoemission, TVector3 VeloVector){
  
  // Polar angle transformation calculated as described in the introduction in: 
  // P.M.S. Lesser, D. Cline / Nuclear Instruments and Methods in Physics Research A 614 (2010) 41–46
  
  TVector3 UnitZ;  
  UnitZ.SetXYZ(0,0,1);
    
  Double_t CosThetaR=UnitZ*VeloVector.Unit();
  Double_t CosAlpha=VeloVector.Unit()*Photoemission.Unit();
  Double_t CosThetaL=UnitZ*DetPos.Unit();
    
  Double_t betaBoost=VeloVector.Mag();
  Double_t GammaBoost=1./sqrt((1-(betaBoost*betaBoost)));
    
  Double_t const1=CosThetaL-(CosThetaR*(betaBoost*GammaBoost -((GammaBoost-1)*CosAlpha)));
  Double_t const2=GammaBoost*(1.-(betaBoost*CosAlpha));
  Double_t costR=const1/const2;
  
 return  (1.5*pow(costR,2)-0.5);
}  

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

Double_t MatrixReader::GetP4(TVector3 IonPos,TVector3 DetPos, TVector3 Photoemission, TVector3 VeloVector){

  // Polar angle transformation calculated as described in the introduction in: 
  // P.M.S. Lesser, D. Cline / Nuclear Instruments and Methods in Physics Research A 614 (2010) 41–46
  
  TVector3 UnitZ;  
  UnitZ.SetXYZ(0,0,1);
    
  Double_t CosThetaR=UnitZ*VeloVector.Unit();
  Double_t CosAlpha=VeloVector.Unit()*Photoemission.Unit();
  Double_t CosThetaL=UnitZ*DetPos.Unit();
    
  Double_t betaBoost=VeloVector.Mag();
  Double_t GammaBoost=1./sqrt((1-(betaBoost*betaBoost)));
    
  Double_t const1=CosThetaL-(CosThetaR*(betaBoost*GammaBoost -((GammaBoost-1)*CosAlpha)));
  Double_t const2=GammaBoost*(1.-(betaBoost*CosAlpha));
  Double_t costR=const1/const2;
    
  return  ((35*pow(costR,4) - 30*pow(costR,2) + 3)/8);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void MatrixReader:: CreateDummyStopFile(){
    cout << "** Creating a dummy - Stopping Matrix" << endl;
    
    n_layers=0;
//     shift_bins=5;
//     shiftRes=2*shiftMax/shift_bins;
    
    tRes=0.1;
    tMax=0.2;
    time_bins=2;
    ProposedExtTime=0.;	//Time for tracking ions after they are stopped / have left the target to be used for the next projection
    ProposedExtTRes=10.;//Time resolution for tracking ions after they are stopped / have left the target to be used for the next projection
    ExtTime=0.;		//Time for tracking ions after they are stopped / have left the target
    ExtTRes=10.;	//Time resolution for tracking ions after they are stopped / have left the target
    ExtTime_bins=0;
       
    NeedProjectionUpdate=false;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void MatrixReader::ProjectDummy(){
    cout << "** Creating dummy Projections"<<endl;
    FitManager3D* fManager3D = FitManager3D::getInstance();
    
    InitProjections();
        
    int shift_bin=GetShiftBin(0.);
    Double_t cosT;
    
    for(int t=0; t<theta_bins; t++){
        
        for(int n=0; n<nProjections; n++) ClearStopMat(&projections[n][t]);  //make sure stopmat 'projections' is empty 
	cosT=cos(fManager3D->GetTheta(t)*3.141586/180.); //cosine of angular bin center
	
        //loop over time bins
        for(int j=0; j<(time_bins+ExtTime_bins); j++){
	    //'0'-component in phi gets a unit entry at zero shift - all decays occur at shift zero
	    projections[0][t].dat[j][shift_bin].N=1;
	    projections[0][t].tsum[j]=1;
	    //the other phi-components are set to zero, such that they have no effect. they are zero already by construction.
// 	    for(int n=1; n<nProjections; n++){
// 		projections[n][t].dat[j][shift_bin].N=0;
// 		projections[n][t].tsum[j]=0;
// 	    }
	    LowestFilledShiftBinPerTime[t][j]=shift_bin-1;
	    HighestFilledShiftBinPerTime[t][j]=shift_bin+1;
	    LegendrePolynomeHist[t][j].P2=1.5*cosT*cosT-0.5;
	    LegendrePolynomeHist[t][j].P4=(35.*pow(cosT,4) - 30.*pow(cosT,2) + 3.)/8.;
        }
        LowestFilledShiftBin[t]=shift_bin-1;
	HighestFilledShiftBin[t]=shift_bin+1;
    }
    AbsLowestFilledShiftBin=shift_bin-1;
    AbsHighestFilledShiftBin=shift_bin+1;
    
    (*(sHandler->GetSInfoPointer())).proj_exported=false;
    if(sHandler->GetRApp()->GetSesWin()) sHandler->GetRApp()->GetSesWin()->SetProjText("---");
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

bool MatrixReader::read(char stopfile[]) {
    
    TFile* f_file = new TFile(stopfile);
    //check wether file is there
    char mess[200];
    while (!(f_file->IsOpen())) {
	if(string(stopfile) == "---") sprintf(mess, "Please specify the file containing the stopping matrix");
        else sprintf(mess, "File containing the stopping matrix\n\n%s\n\nnot found. Please locate it!", stopfile);
	new ShowMessage(0,0, mess);
      
	const char *filetypes[] = { "ROOT files",    "*.root",
				    "All files",     "*",
				    0,               0 };
	TGFileInfo fi;
	fi.fFileTypes = filetypes;
	fi.fIniDir    = StrDup(sHandler->GetCWD());
	new TGFileDialog(sHandler->GetClRoot(), sHandler->GetSWin(), kFDOpen, &fi);
	
	if(fi.fFilename){
	    sprintf(stopfile, "%s", fi.fFilename);
	    cout << "Stop_FIle='" << stopfile << "'" << endl;
	}
	f_file = new TFile(stopfile);
    }
    
    cout << "***************************   Reading Stopping Matrix   ******************************" << endl;
    cout << "** File: '" << stopfile << "'" << endl;
        
    //load info tree    
    if(!readStopFileInfo(f_file, true)){
      cout << "** No info-tree in the file. Canceling." << endl;
      return false;
    }
    
    //load trace tree  
    TTree* t_trace = (TTree*)f_file->Get("TraceTree");
    if(!t_trace){
      new ShowMessage(0,0, (char*) "Stop-File doesn't contain traces!");
      cout << "** No traces in the file. Canceling." << endl;
      return false;
    }
        
    //update stopfile variable of the session handler
    sprintf((*(sHandler->GetSInfoPointer())).stop_file, "%s", AbsPath(stopfile, sHandler->GetCWD()).c_str());
    
    //update file name shown in the gui window
    if(sHandler->GetRApp()->GetSesWin()) sHandler->GetRApp()->GetSesWin()->SetStopText(stopfile);
    
    // Set branch addresses and branch pointers
    t_trace->SetMakeClass(1);
    
    //number of entries
    int n_entries = t_trace->GetEntries();
    

    t_trace->SetBranchAddress("Vertex", vertex, &b_vertex);
    t_trace->SetBranchAddress("ExitTtheta", &ExitTtheta, &b_exitTtheta);
    t_trace->SetBranchAddress("ExitTphi", &ExitTphi, &b_exitTphi);
    t_trace->SetBranchAddress("ExitTbeta", &ExitTbeta, &b_exitTbeta);
    t_trace->SetBranchAddress("ExitTkinE", &ExitTkinE, &b_exitTkinE);
    t_trace->SetBranchAddress("ExitTpoint", ExitTpoint, &b_exitTpoint);
    t_trace->SetBranchAddress("TargetLikeStopped", &tLikeStopped, &b_tLikeStopped);
    t_trace->SetBranchAddress("TargetLikeEscaped", &tLikeEscaped, &b_tLikeEscaped);
    t_trace->SetBranchAddress("ExitBtheta", &ExitBtheta, &b_exitBtheta);
    t_trace->SetBranchAddress("ExitBphi", &ExitBphi, &b_exitBphi);
    t_trace->SetBranchAddress("ExitBbeta", &ExitBbeta, &b_exitBbeta);
    t_trace->SetBranchAddress("ExitBkinE", &ExitBkinE, &b_exitBkinE);
    t_trace->SetBranchAddress("ExitBpoint", ExitBpoint, &b_exitBpoint);
    t_trace->SetBranchAddress("BeamLikeStopped", &bLikeStopped, &b_bLikeStopped);
    t_trace->SetBranchAddress("BeamLikeEscaped", &bLikeEscaped, &b_bLikeEscaped);
  
    //read infos about the traces
    TraceInfoVec.clear();
    traceInfo anInfo;
    if(n_entries>2){
	cout << "** "<<n_entries<<" ion tracks in this stopping-file" << endl;
	for(int i=0; i<n_entries; i++){	
	      b_vertex->GetEntry(i);
	      b_exitTtheta->GetEntry(i); 
	      b_exitTphi->GetEntry(i); 
	      b_exitTbeta->GetEntry(i); 
	      b_exitTkinE->GetEntry(i); 
	      b_exitTpoint->GetEntry(i); 
	      b_tLikeStopped->GetEntry(i); 
	      b_tLikeEscaped->GetEntry(i); 
	      b_exitBtheta->GetEntry(i); 
	      b_exitBphi->GetEntry(i); 
	      b_exitBbeta->GetEntry(i); 
	      b_exitBkinE->GetEntry(i); 
	      b_exitBpoint->GetEntry(i); 
	      b_bLikeStopped->GetEntry(i); 
	      b_bLikeEscaped->GetEntry(i);
	  
	      anInfo.vertex[0]=vertex[0];
	      anInfo.vertex[1]=vertex[1];
	      anInfo.vertex[2]=vertex[2];
	      anInfo.ExitTtheta = ExitTtheta;
	      anInfo.ExitTphi = ExitTphi;
	      anInfo.ExitTbeta = ExitTbeta;
	      anInfo.ExitTkinE = ExitTkinE;
	      anInfo.ExitTpoint[0] = ExitTpoint[0];
	      anInfo.ExitTpoint[1] = ExitTpoint[1];
	      anInfo.ExitTpoint[2] = ExitTpoint[2];
	      anInfo.tLikeStopped = tLikeStopped;
	      anInfo.tLikeEscaped = tLikeEscaped;
	      anInfo.ExitBtheta = ExitBtheta;
	      anInfo.ExitBphi = ExitBphi;
	      anInfo.ExitBbeta = ExitBbeta;
	      anInfo.ExitBkinE = ExitBkinE;
	      anInfo.ExitBpoint[0] = ExitBpoint[0];
	      anInfo.ExitBpoint[1] = ExitBpoint[1];
	      anInfo.ExitBpoint[2] = ExitBpoint[2];
	      anInfo.bLikeStopped = bLikeStopped;
	      anInfo.bLikeEscaped = bLikeEscaped;
	      
	      TraceInfoVec.push_back(anInfo);
	}
    }
    else cout << "** ATTENTION: Only "<< n_entries <<"entries in the Stopping Matrix!" << endl;
        
    f_file->Close();
    delete f_file;
    NeedProjectionUpdate=true;
    TracesRead=true;
    
    //set number of traces to be used in projection to maximum
    NumTracesUsed = n_entries;
    
    //apply particle conditions
    ApplyPartConds(false);
    
    return true;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

bool MatrixReader::readStopFileInfo(TFile* f_file, bool radio){
  TTree *t_info = (TTree*)f_file->Get("InfoTree");    
    
  if(t_info){
      // Set branch addresses and branch pointers
      t_info->SetMakeClass(1);
      
      //read number of target layers
      t_info->SetBranchAddress("nLayers", &n_layers, &b_nLayers);
      b_nLayers->GetEntry(0);
  
      //Infos on target layers
      //Init array
      layer_thick = new Float_t[n_layers];
      t_info->SetBranchAddress("Material1", &layer_mat1, &b_layer_mat1);
      t_info->SetBranchAddress("Material2", &layer_mat2, &b_layer_mat2);
      t_info->SetBranchAddress("Material3", &layer_mat3, &b_layer_mat3);
      t_info->SetBranchAddress("Material4", &layer_mat4, &b_layer_mat4);
      t_info->SetBranchAddress("Material5", &layer_mat5, &b_layer_mat5);
      t_info->SetBranchAddress("Thickness", layer_thick, &b_layer_thick); 
      //read it
      
      b_layer_thick->GetEntry(0);
      b_layer_mat1->GetEntry(0);
      b_layer_mat2->GetEntry(0);
      b_layer_mat3->GetEntry(0);
      b_layer_mat4->GetEntry(0);
      b_layer_mat5->GetEntry(0);
      
      layer_mat = new Char_t*[n_layers];
      layer_mat[0]=layer_mat1;
      if(n_layers>1) layer_mat[1]=layer_mat2;
      if(n_layers>2) layer_mat[2]=layer_mat3;
      if(n_layers>3) layer_mat[3]=layer_mat4;
      if(n_layers>4) layer_mat[4]=layer_mat5;
      
      if(radio){
	if(n_layers==1) cout << "** Target consists of 1 layer: " << layer_thick[0] << "mg/cm2 of " << layer_mat[0] << endl;
	else{
	  cout << "** Target consists of "<<n_layers<<" layers:"<<endl;
	  for(int i=0; i<n_layers; i++){
	      cout << "   #" << i+1 <<":" << layer_thick[i] << "mg/cm2 of " << layer_mat[i] << endl;
	  }
	}
      }
      
      //Infos on time resolution, maximum tracking time, tracking beam or target-like ion
      
      if(radio) cout << "***********************   Stopping Matrix Characteristics   **************************" << endl;
      Float_t TimeResRead, MaxTimeRead, MaxBetaRead;
      t_info->SetBranchAddress("TimeRes", &TimeResRead, &b_TimeRes); 
      t_info->SetBranchAddress("MaxTime", &MaxTimeRead, &b_MaxTime); 
      t_info->SetBranchAddress("MaxBeta", &MaxBetaRead, &b_MaxBeta); 
      t_info->SetBranchAddress("TrackBeamLike", &TrackBeamLike, &b_TrackBeamLike);
      b_TimeRes->GetEntry(0);
      b_MaxTime->GetEntry(0);
      b_MaxBeta->GetEntry(0);
      b_TrackBeamLike->GetEntry(0);
      
      tRes = TimeResRead;
      tMax = MaxTimeRead;
      time_bins = MaxTimeRead/TimeResRead+2;
      VMAX=1.1*MaxBetaRead;
      shiftMax=sqrt(1-VMAX*VMAX)/(1-VMAX)-1;
      shiftRes=2*shiftMax/shift_bins;
      
      if(radio){
	cout << std::setprecision(2) << "** Time Resolution: "<<tRes*1000<<"fs"<<endl;
	cout << "** Ion tracking time: "<<tMax<<"ps"<<endl;
	cout << "** "<<time_bins <<" Time-Bins in the histograms"<<endl;
	if(TrackBeamLike) cout << "** Tracking beam-like particles"<<endl;
	else cout << "** Tracking target-like particles"<<endl;
	cout << "** Maximum ion velocity: " << int(MaxBetaRead*1000)/10. << "% of c"<< std::setprecision(1) << endl;
      }
      
      return true;
      
  }else{
    new ShowMessage(0,0, (char*) "Stop-File is corrupted: Doesn't contain an info-tree. Can't read it!");
    return false;
  }
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void MatrixReader::ApplyPartConds(bool radio){
  int count=1;
  
  AcceptedTracesVec.clear();
  RecoilGatedData.clear();
  
  if(RecoilCondInfoVec.size()) cout << "** " << RecoilCondInfoVec.size() << " conditions on recoiling ions:" << endl;
  else cout << "** No conditions on recoiling ions" << endl;
  for(vector<vector<Double_t> >::iterator i=RecoilCondInfoVec.begin(); i<RecoilCondInfoVec.end(); i++){
    if((*i)[1]==1) cout << "** condition #" << count << " on beam-like ions";
    else cout << "** condition #" << count << " on target-like ions";
    if((*i)[0]==2){   //rectangular
	cout <<": Rectangular detector" <<endl;
	ApplyPartRectCond(&(*i), radio);
	count++;
    }else if((*i)[0]==1){    //circluar
	cout <<": Circular detector" << endl;
	ApplyPartCircCond(&(*i), radio);
	count++;
    }else continue; //nonsense
    if(RecoilHitPatHists[count-2]) ApplyRecoilHitPattern(count-2, RecoilHitPatUseWhichAxis[count-2], radio);
    else cout << "**    No Recoil hit-pattern specified" << endl; 
  }
  if(RecoilCondInfoVec.size() > 1){
    int nAcc=0;
    for(unsigned int a=0; a<AcceptedTracesVec.size(); a++){
      nAcc += AcceptedTracesVec[a].size();
    }
    cout << "**  In total, accepted " << nAcc << " / " << TraceInfoVec.size() << " tracks" << endl;
  }
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void MatrixReader::ApplyPartCircCond(vector<Double_t>* CondInfo, bool radio){  
  if(RecoilCondInfoVec.size()==0){		//no condition so far
	if(RecoilGatedData.size()!=0) RecoilGatedData.clear();	//originaldata might be in it, so clear it now
  }
  RecoilGatedData.push_back(ApplyPartCircCond(&TraceInfoVec, CondInfo, radio));
  
  //limit number of traces used for projection if necessary
  NumTracesUsed = min(GetNumAccpetedTraces(), NumTracesUsed);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void MatrixReader::ApplyPartRectCond(vector<Double_t> *CondInfo, bool radio){
  if(RecoilCondInfoVec.size()==0){		//no condition so far
	if(RecoilGatedData.size()!=0) RecoilGatedData.clear();	//originaldata might be in it, so clear it now
  }
  RecoilGatedData.push_back(ApplyPartRectCond(&TraceInfoVec, CondInfo, radio));
  
  //limit number of traces used for projection if necessary
  NumTracesUsed = min(GetNumAccpetedTraces(), NumTracesUsed);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

vector<Int_t> MatrixReader::ApplyPartCircCond(vector<traceInfo>* datavec, vector<Double_t>* CondInfo, bool radio){
      
    //all measures with respect to the beam center at target position
    //=> ProposedBeamXPos, ProposedBeamYPos, ProposedTargetLongPos is origin here
    
    Bool_t ForBeamLike = ((*CondInfo)[1]==1);
    Double_t COND_PART_THETA_MIN=(*CondInfo)[2]*PI;
    Double_t COND_PART_THETA_MAX=(*CondInfo)[3]*PI;
    Double_t COND_PART_PHI_MIN=(*CondInfo)[4]*PI;
    Double_t COND_PART_PHI_MAX=(*CondInfo)[5]*PI;
    
    if(COND_PART_THETA_MIN>COND_PART_THETA_MAX){
      Double_t tmp = COND_PART_THETA_MIN;
      COND_PART_THETA_MIN=COND_PART_THETA_MAX;
      COND_PART_THETA_MAX=tmp;
    }
    if(COND_PART_PHI_MIN>COND_PART_PHI_MAX){
      Double_t tmp = COND_PART_PHI_MIN;
      COND_PART_PHI_MIN=COND_PART_PHI_MAX;
      COND_PART_PHI_MAX=tmp;
    }
   
    vector<Int_t> cutvec;
    
    vector<Double_t> AcceptedTrace;
    vector<vector<Double_t> > OneAcceptedTraceVec;
    
    TVector3 RecoilVec = TVector3(0,0,1);
    TVector3 VertexVec = TVector3(0,0,0);
    TVector3 VertexVecOrig = TVector3(0,0,0);
    TVector3 UnitZVec = TVector3(0,0,1);
    TVector3 PositionVec = TVector3((*CondInfo)[7],(*CondInfo)[8],0);
    Double_t dist=(*CondInfo)[6];
    Double_t scale;
    
    //distance should be negative, if particle detector is placed upstream and positive, if particle detector is placed downstream of the target
    if((*CondInfo)[2] > 90){
      dist = (-1)*fabs(dist);
    }else{
      dist = fabs(dist);
    }
    
    for(unsigned int i=0; i<(*datavec).size(); i++){
	      
	    //skip this trace if respective particle didn't leave the target
	    if(ForBeamLike && (*datavec)[i].bLikeStopped) continue;
	    if(!ForBeamLike && (*datavec)[i].tLikeStopped) continue;
	    
	    //define recoil vertex vector
	    VertexVecOrig.SetX((*datavec)[i].vertex[0]);
	    VertexVecOrig.SetY((*datavec)[i].vertex[1]);
	    VertexVecOrig.SetZ((*datavec)[i].vertex[2]);
	    
	    //copy for transformation of coordinate system
	    VertexVec=VertexVecOrig;
	    
	    //shift vertex by the lateral position of the circular detector (= transform to a coordinate system where the CD is centered at (x|y)=(0|0))
	    VertexVec-=PositionVec;
	    
	    //define recoil momentum vector
	    RecoilVec=UnitZVec;	//fastest way to get the magnitude back to unity
	    if(ForBeamLike){
	      RecoilVec.SetTheta((*datavec)[i].ExitBtheta*PI);
	      RecoilVec.SetPhi((*datavec)[i].ExitBphi*PI);
	    }else{
	      RecoilVec.SetTheta((*datavec)[i].ExitTtheta*PI);
	      RecoilVec.SetPhi((*datavec)[i].ExitTphi*PI);
	    }
	    
	    //expand the recoil vector to the detector plane
	    scale = (dist-VertexVec.z())/RecoilVec.z();
	    
	    //if scale factor is negative, recoil moved away from detector plane
	    if(scale<0){
	      continue;
	    }
	    
	    RecoilVec*=scale;
	    
	    //add the vertex
	    RecoilVec+=VertexVec;
	    
	    //check wether secondary particle kinetic condititions are matched if conditions are used
	    if((RecoilVec.Theta() > COND_PART_THETA_MIN) && (RecoilVec.Theta() < COND_PART_THETA_MAX) && (RecoilVec.Phi() > COND_PART_PHI_MIN) && (RecoilVec.Phi() < COND_PART_PHI_MAX)){
	      cutvec.push_back(i);
	      AcceptedTrace.clear();
	      AcceptedTrace.push_back(VertexVecOrig.x());
	      AcceptedTrace.push_back(VertexVecOrig.y());
	      AcceptedTrace.push_back(VertexVecOrig.z());
	      if(ForBeamLike){
		AcceptedTrace.push_back((*datavec)[i].ExitBtheta*PI);
		AcceptedTrace.push_back((*datavec)[i].ExitBphi*PI);
		AcceptedTrace.push_back(1);
	      }else{
		AcceptedTrace.push_back((*datavec)[i].ExitTtheta*PI);
		AcceptedTrace.push_back((*datavec)[i].ExitTphi*PI);
		AcceptedTrace.push_back(0);
	      }
	      AcceptedTrace.push_back(scale);
	      OneAcceptedTraceVec.push_back(AcceptedTrace);
	    }
    }

    AcceptedTracesVec.push_back(OneAcceptedTraceVec);
    
    if(radio){
      char mess[200];
      sprintf(mess, "This particles detector selected %i out of %i ion tracks.",  int(cutvec.size()), int((*datavec).size()));
      new ShowMessage(0,0, mess);
    }
    
    cout << "**    "<< cutvec.size()<<" / "<<(*datavec).size()<<" ion tracks kept by detector-geometry"<<endl;
    
    //limit number of traces used for projection if necessary
    NumTracesUsed = min(GetNumAccpetedTraces(), NumTracesUsed);
    
    return cutvec;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

vector<Int_t> MatrixReader::ApplyPartRectCond(vector<traceInfo>* datavec, vector<Double_t>* CondInfo, bool radio){

    vector<Int_t> cutvec;
    vector<Double_t> AcceptedTrace;
    vector<vector<Double_t> > OneAcceptedTraceVec;
    Double_t x1, x2, y1, y2;  //cartesion coordinates of the corners of the rectangular detector 
    
    Double_t scale;
    Bool_t ForBeamLike = ((*CondInfo)[1]==1);
    
    //all measures with respect to the beam center at target position
    //=> ProposedBeamXPos, ProposedBeamYPos, ProposedTargetLongPos is origin here
    
    //need to rotate such that axes are aligned with detector sides
    //The inverse of the rotations that are to be applied to the detector are applied to the ion tracks, so they are transformed
    //into a reference frame where the detector lies in the x-y-plane and it's perpendicular sides are aligned with the axes
    //In this frame, the "hit-condition" (wether the target-like recoils hit the detector) is far more easy to formulate.
    //The track of the projectile belonging to selected target-like recoils is of course still recorded in the unrotated, unshifted lab-frame    
    
    //make sure x1 is smaller than x2 and y1 smaller than y2
    if((*CondInfo)[2]<(*CondInfo)[4]){
      x1=(*CondInfo)[2];
      x2=(*CondInfo)[4];
    }else{
      x1=(*CondInfo)[4];
      x2=(*CondInfo)[2];
    }
    if((*CondInfo)[3]<(*CondInfo)[5]){
      y1=(*CondInfo)[3];
      y2=(*CondInfo)[5];
    }else{
      y1=(*CondInfo)[5];
      y2=(*CondInfo)[3];
    }
    if(x1==x2 || y1==y2){	//no area
      new ShowMessage(0,0, (char*) "The defined detector has zero area and will not be used.");
      return cutvec;
    }
    if((*CondInfo)[9]==0){
      new ShowMessage(0,0, (char*) "The defined detector is at the target position and will not be used.");
      return cutvec;
    }
    
    TVector3 RecoilVec = TVector3(1,0,0);
    TVector3 VertexVecOrig = TVector3(0,0,0);
    TVector3 VertexVec = TVector3(0,0,0);
    TVector3 DetNormalVec = TVector3(0,0,1);
    TVector3 UnitZVec = TVector3(0,0,1);
     
    //Rotations to be applied to recoil momentum vector
    TRotation DetRotation;	//the full rotation matrix
    
    //Rotate Coordinate System such that normal vector of the detector plan coincides with the z-axis
    
    DetRotation.RotateZ(-(*CondInfo)[7]*PI);    //rotate by (-1) * detector phi
    DetRotation.RotateY(-(*CondInfo)[6]*PI);    //rotate by (-1) * detector theta
    DetRotation.RotateZ((*CondInfo)[7]*PI-(*CondInfo)[8]*PI);  	//rotate by (-1) * rotation around detector plane rotation angle - phi
    DetNormalVec.SetTheta((*CondInfo)[6]*PI);	//detector plane normal vector theta angle
    DetNormalVec.SetPhi((*CondInfo)[7]*PI);	//detector plane normal vector theta angle
    Double_t dist = fabs((*CondInfo)[9]);				//distance of detector to target
    
    //check wether secondary particle hits the detector
    for(unsigned int i=0; i<(*datavec).size(); i++){
	//skip this trace if respective particle didn't leave the target
	if(ForBeamLike && (*datavec)[i].bLikeStopped) continue;
	if(!ForBeamLike && (*datavec)[i].tLikeStopped) continue;
	
	//define recoil momentum vector
	RecoilVec=UnitZVec;	//fastest way to get the magnitude back to unity
	if(ForBeamLike){
	  RecoilVec.SetTheta((*datavec)[i].ExitBtheta*PI);
	  RecoilVec.SetPhi((*datavec)[i].ExitBphi*PI);
	}else{
	  RecoilVec.SetTheta((*datavec)[i].ExitTtheta*PI);
	  RecoilVec.SetPhi((*datavec)[i].ExitTphi*PI);
	}
	
	//check if recoil momentum has a component towards the detector plane
	if(DetNormalVec*RecoilVec > 0){
	
	    //define recoil vertex vector
	    VertexVecOrig.SetX((*datavec)[i].vertex[0]);
	    VertexVecOrig.SetY((*datavec)[i].vertex[1]);
	    VertexVecOrig.SetZ((*datavec)[i].vertex[2]);
	    
	    //copy of Vertex vector for transformation of coordinate system
	    VertexVec=VertexVecOrig;
	    	    
	    //Apply Rotation to the recoil momentum and vertex vector
	    RecoilVec*=DetRotation;
	    VertexVec*=DetRotation;
	
	    //Expand recoil momentum vector such that it hits the detector plane
	    scale=(dist - VertexVec.z())/RecoilVec.z();
	    RecoilVec*=scale;
	    
	    //Shift recoil momentum vector by the vertex vector
	    RecoilVec+=VertexVec;
	    
	    //in this rotated coordinate system, the origin of the detector plane lies on the z-axis and the sides of the rectangular 
	    //detector are parallel to the x- and y-axis, so we just have to check wether the recoil hits the detector plane in the
	    //rectangle between (x1|y1) and (x2|y2)	
	    
	    if(x1<RecoilVec.x() && x2>RecoilVec.x() && y1<RecoilVec.y() && y2>RecoilVec.y()){
	      cutvec.push_back(i);
	      AcceptedTrace.clear();
	      AcceptedTrace.push_back(VertexVecOrig.x());
	      AcceptedTrace.push_back(VertexVecOrig.y());
	      AcceptedTrace.push_back(VertexVecOrig.z());
	      if(ForBeamLike){
		AcceptedTrace.push_back((*datavec)[i].ExitBtheta*PI);
		AcceptedTrace.push_back((*datavec)[i].ExitBphi*PI);
		AcceptedTrace.push_back(1);
	      }else{
		AcceptedTrace.push_back((*datavec)[i].ExitTtheta*PI);
		AcceptedTrace.push_back((*datavec)[i].ExitTphi*PI);
		AcceptedTrace.push_back(0);
	      }
	      AcceptedTrace.push_back(scale);
	      OneAcceptedTraceVec.push_back(AcceptedTrace);
	    }
	}
    }  

    AcceptedTracesVec.push_back(OneAcceptedTraceVec);
    
    if(radio){
      char mess[200];
      sprintf(mess, "This particles detector selected %i out of %i ion tracks.",  int(cutvec.size()), int((*datavec).size()));
      new ShowMessage(0,0, mess);
    }
    
    cout << "**    "<< cutvec.size()<<" / "<<(*datavec).size()<<" ion tracks kept by detector-geometry"<<endl;
    
    
    //limit number of traces used for projection if necessary
    NumTracesUsed = min(GetNumAccpetedTraces(), NumTracesUsed);
    
    return cutvec;

}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void MatrixReader::ApplyRecoilHitPattern(int idx, int UseWhichAxis, bool radio){
  cout << "**    Applying Recoil hit-pattern" << endl; 
  
  //remember which axis to normalize to:
  // 1=both axes
  // 2=x-axis only (=phi for circular detectors)
  // 3=y-axis only (=theta for circular detectors)  
  RecoilHitPatUseWhichAxis[idx]=UseWhichAxis;
  
  
  //hitogram limits
  double xMin=RecoilHitPatHists[idx]->GetXaxis()->GetBinLowEdge(1);
  double xMax=RecoilHitPatHists[idx]->GetXaxis()->GetBinUpEdge(RecoilHitPatHists[idx]->GetNbinsX());
  double yMin=RecoilHitPatHists[idx]->GetYaxis()->GetBinLowEdge(1);
  double yMax=RecoilHitPatHists[idx]->GetYaxis()->GetBinUpEdge(RecoilHitPatHists[idx]->GetNbinsY());
  
  //pointer to HitPattern 
  TH2F* HitPat=NULL;
  if(UseWhichAxis==1) HitPat=(TH2F*) RecoilHitPatHists[idx];
  else if(UseWhichAxis==2){ //only x-axis ->Project HitPat to x-axis, but int TH2F with only one y-bin in the correct width
    Double_t* xLowEdges = new Double_t[RecoilHitPatHists[idx]->GetNbinsX()+1];
    for(int i=1; i<=RecoilHitPatHists[idx]->GetNbinsX(); i++) xLowEdges[i-1]=RecoilHitPatHists[idx]->GetXaxis()->GetBinLowEdge(i);
    xLowEdges[RecoilHitPatHists[idx]->GetNbinsX()]=xMax;
    
    //create projection and fill it
    HitPat = new TH2F("HitPat_px", "HitPat px", RecoilHitPatHists[idx]->GetNbinsX(), xLowEdges, 1, yMin, yMax);
    for(int i=1; i<=RecoilHitPatHists[idx]->GetNbinsX(); i++) HitPat->SetBinContent(i, 1,  RecoilHitPatHists[idx]->Integral(i, i, 1, RecoilHitPatHists[idx]->GetNbinsY()));
    
    delete[] xLowEdges;
  }else if(UseWhichAxis==3){ //only y-axis ->Project HitPat to y-axis, but int TH2F with only one x-bin in the correct width
    Double_t* yLowEdges = new Double_t[RecoilHitPatHists[idx]->GetNbinsY()+1];
    for(int i=1; i<=RecoilHitPatHists[idx]->GetNbinsY(); i++) yLowEdges[i-1]=RecoilHitPatHists[idx]->GetYaxis()->GetBinLowEdge(i);
    yLowEdges[RecoilHitPatHists[idx]->GetNbinsY()]=yMax;
    
    //create projection and fill it
    HitPat = new TH2F("HitPat_py", "HitPat py", 1, xMin, xMax, RecoilHitPatHists[idx]->GetNbinsY(), yLowEdges);
    for(int i=1; i<=RecoilHitPatHists[idx]->GetNbinsY(); i++) HitPat->SetBinContent(1, i, RecoilHitPatHists[idx]->Integral(1, RecoilHitPatHists[idx]->GetNbinsX(),i,i));
    
    delete[] yLowEdges;
  }
  
  //vector with the same dimension as the hitpattern histogram, each "bin" is a vector
  //entries will be:
  //RecoilDistVec[x][y]=vector with indices of traces hitting bin x,y of the HitPat
  //indeces of traces refer to the index of the trace in the vectors AcceptedTracesVec[idx] and RecoilGatedData[idx]
  
  //( vector with trace info: AcceptedTracesVec[idx]
  //  vector of indices: RecoilGatedData[idx] )
  
  int OrigNumTraces=RecoilGatedData[idx].size();
  int HitPatXbins=HitPat->GetNbinsX();
  int HitPatYbins=HitPat->GetNbinsY();
  
  vector<int> vec1D;
  vector<vector<int> > vec2D = vector<vector<int> > (HitPatYbins, vec1D);
  vector<vector<vector<int> > > RecoilDistVec = vector<vector<vector<int> > > (HitPatXbins, vec2D);
  //vector of indices of dropped traces
  vector<int> DroppedIndexVec;
    
  //detector is rectangular?
  bool circular=RecoilCondInfoVec[idx][0]==1;
  
  TVector3 HitVec, CircShiftVec;
  Double_t vX, vY, vZ;
  Double_t theta, phi, scale;
  
  if(circular) CircShiftVec.SetXYZ(RecoilCondInfoVec[idx][7], RecoilCondInfoVec[idx][8], 0);
  
  int xBin, yBin;
  double thisPhi;
  
  for(unsigned int t=0; t<AcceptedTracesVec[idx].size(); t++){
    vX=AcceptedTracesVec[idx][t][0];
    vY=AcceptedTracesVec[idx][t][1];
    vZ=AcceptedTracesVec[idx][t][2];
    
    theta=AcceptedTracesVec[idx][t][3]/PI;
    phi=AcceptedTracesVec[idx][t][4]/PI;
    scale= AcceptedTracesVec[idx][t][6];
    
    //point where the recoil hits the detector - doesn't matter if beam- or target-like, that's already absorbed in the AcceptedTracesVec
    HitVec.SetXYZ(scale*sin(theta*PI)*cos(phi*PI)+vX,
		  scale*sin(theta*PI)*sin(phi*PI)+vY,
		  scale*cos(theta*PI)+vZ); 
    
    //find bin-number in the hitpattern for this recoil
    if(circular){
      //have to shift HitVec by the position of the circular detector
      HitVec-=CircShiftVec;
      
      thisPhi=HitVec.Phi()/PI;
      //phi is not unique! theta can only be between 0...180 degree
      while(thisPhi>xMax){
	thisPhi-=360.;
      }
      while(thisPhi<xMin){
	thisPhi+=360.;
      }
      
      xBin=HitPat->GetXaxis()->FindBin(thisPhi);
      yBin=HitPat->GetYaxis()->FindBin(HitVec.Theta()/PI);
    }else{
      xBin=HitPat->GetXaxis()->FindBin(HitVec.X());
      yBin=HitPat->GetYaxis()->FindBin(HitVec.Y());
    }
    
    //check if in range of HitPattern, if so then add to RecoilDistVec
    if(xBin>0 && xBin <= HitPatXbins && yBin>0 && yBin <= HitPatYbins){
      RecoilDistVec[xBin-1][yBin-1].push_back(t);
    }else DroppedIndexVec.push_back(t);
  }
  
  //normalize to histogram
  NormArr na(&RecoilDistVec, HitPat, &DroppedIndexVec, 0.01);
  
  //sort dropped index vector
  sort(DroppedIndexVec.begin(), DroppedIndexVec.end());
  
  //drop traces, reverse order
  if(DroppedIndexVec.size()) for(int i=(int)DroppedIndexVec.size()-1; i>=0; i--){
	  AcceptedTracesVec[idx].erase(AcceptedTracesVec[idx].begin()+DroppedIndexVec[i]);
	  RecoilGatedData[idx].erase(RecoilGatedData[idx].begin()+DroppedIndexVec[i]);
  }
  
  //if only one axis used, delete the (projected) hit-pattern
  if(UseWhichAxis!=1) delete HitPat;
  
  
  if(radio){
    char mess[200];
    sprintf(mess, "Hit-Pattern matching selected %i out of %i ion tracks.",  int(RecoilGatedData[idx].size()), OrigNumTraces);
    new ShowMessage(0,0, mess);
  }
  cout << "**    "<< RecoilGatedData[idx].size() <<" / "<< OrigNumTraces <<" ion tracks kept by Hit-Pattern matching"<<endl;
  
  //limit number of traces used for projection if necessary
  NumTracesUsed = min(GetNumAccpetedTraces(), NumTracesUsed);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

int MatrixReader::GetNumAccpetedTraces(){
  if(RecoilGatedData.size()==0){	//no condition
	  return int(TraceInfoVec.size());
    }else{
      int num=0;
      for(unsigned int i=0; i<RecoilGatedData.size(); i++){
	num += int(RecoilGatedData[i].size());
      }
      return num;
    }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void MatrixReader::InitPolarAngles(int thetaBins){
    //init Gamma detector solid angle Array of Vectors
    
//     cout << "** InitPolarAngles for " << thetaBins << " angle bins" << endl;
    if(GammaSolidInfo.size()>0) GammaSolidInfo.clear();
    vector<Double_t> aVec;
    GammaSolidInfo = vector<vector<Double_t> >(thetaBins, aVec);
    theta_bins=thetaBins;
	
    FitManager3D* fManager3D = FitManager3D::getInstance();
    
    //array with azimuth angle bins of width 1deg covered by gamma detector
    if(Omega.size()) Omega.clear();
    
    for(int i=0; i<thetaBins; i++){
      Omega.push_back(360.*PI*(cos(PI*fManager3D->GetThetaLowEdge(i))-cos(PI*fManager3D->GetThetaHighEdge(i))));  //standart value: covering phi from -Pi to Pi
    }
}   

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void MatrixReader::AddGammaDetector(int th, vector<Double_t> pars){

  FitManager3D* fManager3D = FitManager3D::getInstance();
    
  GammaSolidInfo[th].push_back(pars[0]);  
  GammaSolidInfo[th].push_back(pars[1]);
  GammaSolidInfo[th].push_back(pars[2]);
  
//   if(GammaType==0){ //full Germanium detector with 3 parameters phi_min, phi_max, distToTarget
//       //sort the entrys in FitManager3D's vector GammaSolidInfo
//       sort (GammaSolidInfo[th].begin(), GammaSolidInfo[th].end());
//   }else if(GammaType==1){ //cylindric detector with 3 parameters
//       cout << "Adding Cylinder Det" << endl;
//   }else cout << "MatrixReader::AddGammaDetector UNKNOWN DET TYPE" << endl;
  
  UpdateSolidAngles();
   
  fManager3D->SetRefresh(true);

}  

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void MatrixReader::RemoveGammaDetector(int th, int index){
  if(GammaType==0){ //full Germanium detector with 3 parameters
      GammaSolidInfo[th].erase(GammaSolidInfo[th].begin()+index + 2);
      GammaSolidInfo[th].erase(GammaSolidInfo[th].begin()+index + 1);
      GammaSolidInfo[th].erase(GammaSolidInfo[th].begin()+index);
  }else if(GammaType==1){ //cylindric detector with 3 parameters
      GammaSolidInfo[th].erase(GammaSolidInfo[th].begin()+index + 2);
      GammaSolidInfo[th].erase(GammaSolidInfo[th].begin()+index + 1);
      GammaSolidInfo[th].erase(GammaSolidInfo[th].begin()+index);  
  }
  
  UpdateSolidAngles();
}  

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void MatrixReader::UpdateSolidAngles(){
  FitManager3D* fManager3D = FitManager3D::getInstance();
  Double_t theta_min, theta_max;
  
  for(int th=0; th<fManager3D->GetThetaBins(); th++){
      Omega[th]=0;
      
      theta_min=fManager3D->GetThetaLowEdge(th);
      theta_max=fManager3D->GetThetaHighEdge(th);
      
      if(GammaType==0){ //full Germanium detector with 3 parameters phi_min, phi_max, DistToTarget
            if(GammaSolidInfo[th].size()==0){
                  Omega[th]+=360.*PI*(cos(PI*(theta_min))-cos(PI*(theta_max)));
            }else{
                for(unsigned int j=0; j<GammaSolidInfo[th].size(); j+=3){
                              Omega[th]+=(GammaSolidInfo[th][j+1]-GammaSolidInfo[th][j])*PI*(cos(PI*(theta_min))-cos(PI*(theta_max)));
                }
            }
      }else if(GammaType==1){ //cylindric detector with 3 parameters
            if(GammaSolidInfo[th].size()==0){
                  //standard detector with r=40mm, d=150mm
                  Omega[th]=8*atan2(1,1)*(1-cos(atan(40./150)));
            }else{
                  for(unsigned int j=0; j<GammaSolidInfo[th].size(); j+=3){
                              Omega[th]+=8*atan2(1,1)*(1-cos(atan(GammaSolidInfo[th][j]/GammaSolidInfo[th][j+1])));
                  }                  
            }
      }
  }
  
  //force re-calculation of complete lineshape at the next call in order to re-calculate the angular distributions
  fManager3D->SetRefresh(true);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void MatrixReader::InitProjections(){
  cout << "*************************   Initializing Projections   *******************************"<<endl;
    
    //number of extension time-bins
    ExtTime_bins=int(ProposedExtTime/ProposedExtTRes);
    ExtTRes=ProposedExtTRes;
    ExtTime=ExtTime_bins*ExtTRes;
    
    if(projections){
      for(int n=0; n<nProjections; n++){
	for(int i=0; i<theta_bins; i++){
	  DeleteStopMat(&(projections[n][i]));
	  if(n==0){
	    delete[] HighestFilledShiftBinPerTime[i];
	    delete[] LowestFilledShiftBinPerTime[i];
	  }
	}
      }
	
      delete[] HighestFilledShiftBin;
      delete[] LowestFilledShiftBin;
      
      delete[] HighestFilledShiftBinPerTime;
      delete[] LowestFilledShiftBinPerTime;
    }
    
    nProjections=ProposedNProjections;
    
    projections = new stopmat*[nProjections];
    
    for(int n=0; n<nProjections; n++){
      projections[n] = new stopmat[theta_bins];
    }
    
    LowestFilledShiftBin = new Int_t[theta_bins];
    HighestFilledShiftBin = new Int_t[theta_bins];
    
    LowestFilledShiftBinPerTime = new Int_t *[theta_bins];
    HighestFilledShiftBinPerTime = new Int_t *[theta_bins];
    
    for(int n=0; n<nProjections; n++){
      	for(int i=0; i<theta_bins; i++){
	  GetEmptyStopmat(&(projections[n][i]));
	}
    }
    
    for(int i=0; i<theta_bins; i++){      
      LowestFilledShiftBin[i]=shift_bins;
      HighestFilledShiftBin[i]=0;
      
      LowestFilledShiftBinPerTime[i] = new Int_t[time_bins+ExtTime_bins];
      HighestFilledShiftBinPerTime[i] = new Int_t[time_bins+ExtTime_bins];
      
      for(int t=0; t<time_bins+ExtTime_bins; t++){
	 LowestFilledShiftBinPerTime[i][t]=shift_bins;
	 HighestFilledShiftBinPerTime[i][t]=0;
      }
      
    }
    
    AbsLowestFilledShiftBin=shift_bins;
    AbsHighestFilledShiftBin=0;
    
    cout << "** Initialized " << nProjections << " Projection matrices, each for " << theta_bins << " theta bins, " << time_bins+ExtTime_bins << " time bins and " << shift_bins << " shift bins" << endl;
    cout << "** Memory consumptions: " << sizeof(stopmatentry)*(time_bins+ExtTime_bins)*shift_bins/(1024.*1024)<<"MB each one per theta, "<<
    nProjections*sizeof(stopmatentry)*(time_bins+ExtTime_bins)*shift_bins/(1024.*1024)*(theta_bins)<<"MB in total"<< endl;
    
    FitManager3D::getInstance()->RebuildSCalc();
    GetEmptyLegendrePolynomeHist(&LegendrePolynomeHist);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void MatrixReader::ClearProjections(){
  
  
  for(int n=0; n<nProjections; n++){
    for(int i=0; i<theta_bins; i++){
      ClearStopMat(&(projections[n][i])); 
    }
  }
    
  for(int i=0; i<theta_bins; i++){
    LowestFilledShiftBin[i]=shift_bins;
    HighestFilledShiftBin[i]=0; 
    for(int t=0; t<time_bins+ExtTime_bins; t++){
	 LowestFilledShiftBinPerTime[i][t]=shift_bins;
	 HighestFilledShiftBinPerTime[i][t]=0;
    }  
  }
  AbsLowestFilledShiftBin=shift_bins;
  AbsHighestFilledShiftBin=0;
  GetEmptyLegendrePolynomeHist(&LegendrePolynomeHist);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void MatrixReader::DoAllProjections(){
  if(!TracesRead){
    new ShowMessage(0,0, (char*) "Please specify a stopping-file first.");
    return;
  }
  
  //read it again number of time-bins from Stop-file since Stop-File may have changed
  //for simplicity, just read the complete info tree from the stop-file again
  TFile* f_file = new TFile((*(sHandler->GetSInfoPointer())).stop_file);
  
  //check wether file is there
  char mess[200];
  char* stopfile = (*(sHandler->GetSInfoPointer())).stop_file;
  
  while (!(f_file->IsOpen())) {
      if(string(stopfile) == "---") sprintf(mess, "Please specify the file containing the stopping matrix");
      else sprintf(mess, "File containing the stopping matrix\n\n%s\n\nnot found. Please locate it!", stopfile);
      new ShowMessage(0,0, mess);
    
      const char *filetypes[] = { "ROOT files",    "*.root",
				  "All files",     "*",
				  0,               0 };
				  
      TGFileInfo fi;
      fi.fFileTypes = filetypes;
      fi.fIniDir    = StrDup(sHandler->GetCWD());
      new TGFileDialog(sHandler->GetClRoot(), sHandler->GetSWin(), kFDOpen, &fi);
      
      if(fi.fFilename){
	 
	    sprintf(stopfile, "%s", fi.fFilename);
	    cout << "Stop_FIle='" << stopfile << "'" << endl;
      }
      f_file = new TFile(stopfile);
  }
  
  //load info tree    
  if(!readStopFileInfo(f_file, false)) return;
  
  InitProjections();
  
  //apply particle-conditions again
  ApplyPartConds(false);

  ExitVelDopplerCorr=ProposedExitVelDopplerCorr;
  ExitVelError=ProposedExitVelError;
  ExitVelOffset=ProposedExitVelOffset;
  DeExcPositionOffset=ProposedDeExcPositionOffset;
  TargetLongPos=ProposedTargetLongPos;
  BeamXPos=ProposedBeamXPos;
  BeamYPos=ProposedBeamYPos;
  PosRes=ProposedPosRes;
  VertexKnown=ProposedVertexKnown;
  BetaMeasured=ProposedBetaMeasured;
  BetaFixedVal=ProposedBetaFixedVal;
  IonDirMeasured=ProposedIonDirMeasured;
  
  vector<Int_t> IndexVec;  
  
  if(RecoilGatedData.size()==0){	//no condition
	for(int i=0; i<int(TraceInfoVec.size()); i++) IndexVec.push_back(i);
  }else{
	for(unsigned int i=0; i<RecoilGatedData.size(); i++){
	  for(int j=0; j<int(RecoilGatedData[i].size()); j++) IndexVec.push_back(RecoilGatedData[i][j]);
	}
	sort (IndexVec.begin(), IndexVec.end());
  }
    
  if(IndexVec.size()==0){
	cout << "** DoProjection: NO ENTRIES! Break." << endl;
	new ShowMessage(0,0, (char*) "No ion traces selected!");
        return;       
  }
  
  (*(sHandler->GetSInfoPointer())).proj_exported = false;
  if(sHandler->GetRApp()->GetSesWin()) sHandler->GetRApp()->GetSesWin()->SetProjText("---");
  
  TStopwatch timer;
  timer.Start();
  
  pWin=new ProgressWindow(sHandler->GetClRoot(), sHandler->GetSWin(), (char*) "Projecting Ion traces...", (char*) "traces projected", NumTracesUsed, true);
  
  Projector* pr = new Projector(&IndexVec, nProjThreads);
  
  bool projected=pr->Start();
  
  pWin->CloseWindow();
  
  delete pr; 
  
  timer.Stop();
  Int_t timeH = int(timer.RealTime())/3600;
  Int_t timeM = int(timer.RealTime())/60 - timeH*60;
  Int_t timeS = int(timer.RealTime())%60;
  cout << "** Projecting took " << timeH << "h "<< timeM << "m "<< timeS << "s" << endl;
  
  
  if(projected && string((*(sHandler->GetSInfoPointer())).stop_file)!="---"){  //stop file specified
      NeedProjectionUpdate = false;
      bool dec;
      new ShowYesNo(sHandler->GetClRoot(), sHandler->GetSWin(), (char*)"Export the Projections?", dec);
      if(dec){
        ExportProjections();
      }
  }else ProjectDummy();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

Bool_t MatrixReader::IncrementProgressBar(Double_t* status){
   return pWin->SetStatus(status);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void MatrixReader::ExportProjections(){
    
    if(NeedProjectionUpdate){
	bool dec;
	new ShowYesNo(sHandler->GetClRoot(), sHandler->GetSWin(), (char*)"Projections are not up to date. Export them anyways?", dec);
	if(!dec){
	  return;
	}
    }
    sessionInfo *sInfo = sHandler->GetSInfoPointer();
    
    const char *filetypes[] = {"Projections",    "*.proj",
                              0,               0 };
    TGFileInfo fi;
    fi.fFileTypes = filetypes;
    fi.fIniDir    = StrDup(sHandler->GetCWD());
    new TGFileDialog(sHandler->GetClRoot(), sHandler->GetSWin(), kFDSave, &fi);
    
    string tmp_string;
    if(fi.fFilename){
	tmp_string = string(fi.fFilename);
    }else{
      return;
    }
    
    //check for file ending - must be "*.proj"
    if(tmp_string.substr(tmp_string.length() -5,5)!= ".proj"){
	  tmp_string.append(".proj");
    }
    
    sprintf((*sInfo).proj_file, "%s", tmp_string.c_str()); 
    (*sInfo).proj_exported=true;
    HistoHandler::getInstance()->exportProjections(projections, (*sInfo).proj_file);
    
    if(sHandler->GetRApp()->GetSesWin()) sHandler->GetRApp()->GetSesWin()->SetProjText(tmp_string);
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void MatrixReader::ImportProjections(char fname[]){
  string name_string=string(fname);
  
  cout << "*********************************   Importing Projections   **************************" << endl;
  cout << "** File: '" << name_string << "':" << endl;
  
  sessionInfo *sInfo = sHandler->GetSInfoPointer();
  
  (*sInfo).proj_exported=true;
  
  //set projection file path in sInfo - variable
  sprintf((*sInfo).proj_file, "%s", fname);
  
  vector<TH2D*> Proj;
  TH1F *P2hist;
  TH1F *P4hist;
  
  //check wether file exists
  struct stat stFileInfo; 
  bool exist=false;
  bool opened=false;
  bool zombie=true;
  
  // Check the file attributes - if it's 0, the file exists.
  exist=(stat(fname,&stFileInfo)==0);
  
  TFile* ProjFile;
  ProjFile=NULL;
  if(exist){
    ProjFile= new TFile(fname, "READ");
    opened = (ProjFile->IsOpen());
    if(opened) zombie = ProjFile->IsZombie();
  }
    
  char mess[200];
  
  if(!opened || !exist || zombie) {
	
	if(!exist){
	  sprintf(mess, "File containing the projection\n\n%s\n\nnot found. Please (re-)locate it!", fname);
	  new ShowMessage(0,0, mess);
	}else if(!opened){
	  sprintf(mess, "File containing the projection\n\n%s\n\n can not be opened. Please (re-)specify it!", fname);
	  new ShowMessage(0,0, mess);
	}else if(zombie){
	  sprintf(mess, "File containing the projection\n\n%s\n\nis a Zombie! Cannot use it!", fname);
	  new ShowMessage(0,0, mess);
	}
      
	const char *filetypes[] = { "ROOT files",    "*.proj",
				    "All files",     "*",
				    0,               0 };
	TGFileInfo fi;
	fi.fFileTypes = filetypes;
	fi.fIniDir    = StrDup(sHandler->GetCWD());
	new TGFileDialog(sHandler->GetClRoot(), sHandler->GetSWin(), kFDOpen, &fi);
	
	if(fi.fFilename){
	    sprintf(fname, "%s", fi.fFilename);
	    sprintf((*sInfo).proj_file, "%s", fi.fFilename);
	}
	
	exist=(stat(fname,&stFileInfo)==0);
	if(exist){
	    ProjFile = new TFile(fname);
	    opened = (ProjFile->IsOpen());
	    if(!opened){
	      sprintf(mess, "File containing the projection\n\n%s\n\nnot found or can not be opened.", fname);
	      new ShowMessage(0,0, mess);
	      return;
	    }
	    else if(ProjFile->IsZombie()){
	      sprintf(mess, "File containing the projection\n\n%s\n\nis a Zombie! Cannot use it!", fname);
	      new ShowMessage(0,0, mess);
	      return;
	    }
	}else{
	  (*(sHandler->GetSInfoPointer())).proj_exported=false;
          read(sHandler->GetSInfoPointer()->stop_file);
	  ApplyPartConds();
	  return;
	}
  }
  
  //statistics variables
  Int_t thetaBins;
  Int_t phiComps=1;
  Int_t timeBinsCut;
  Int_t timeBinsExt;
  Double_t TimeRes=0.005;
  Double_t TimeResExt=0.005;
  Double_t sMax=0.1;
  Bool_t DopplerCorr;
  Double_t BetaError;
  Double_t BetaOffset=0.;
  Double_t DeEscPosOffset=0.;
  Double_t TLongPos=0.;
  Double_t BxPos=0.;
  Double_t ByPos=0.;
  Double_t PositionRes=5./2.35;
  Bool_t VKnown=true;
  Bool_t BMeasured=true;
  Double_t BFixedVal=0.1;
  Bool_t IonDirMeas=true;
  
  
  //load tree with statistics
  TTree* t_stat = (TTree*)ProjFile->Get("IonStats");
  if(t_stat){
      t_stat->SetMakeClass(1);
      
      //set Branches 
      TBranch* b_tBins;
      TBranch* b_phiComps;
      TBranch* b_timeBinsCut;
      TBranch* b_timeBinsExt;
      TBranch* b_sMax;
      TBranch* b_tRes;
      TBranch* b_tResExt;
      TBranch* b_ExitVelDopplerCorr;
      TBranch* b_ExitVelError;
      TBranch* b_ExitVelOffset;
      TBranch* b_DeExcPosOffset;
      TBranch* b_TLongPos;
      TBranch* b_BxPos;
      TBranch* b_ByPos;
      TBranch* b_PosRes;
      TBranch* b_VertexKnown;
      TBranch* b_BetaMeasured;
      TBranch* b_BetaFixedVal;
      TBranch* b_IonDirMeasured;
      
      //set Branch Adresses for non-array variables
      t_stat->SetBranchAddress("theta_bins" , &thetaBins, &b_tBins);
      
      if(t_stat->FindBranch("phi components")){
	t_stat->SetBranchAddress("phi components", &phiComps, &b_phiComps);
      }
      
      t_stat->SetBranchAddress("timeBinsCut", &timeBinsCut, &b_timeBinsCut);
      t_stat->SetBranchAddress("timeBinsExt", &timeBinsExt, &b_timeBinsExt);
      t_stat->SetBranchAddress("Max Doppler Shift", &sMax, &b_sMax);
      t_stat->SetBranchAddress("Time Resolution", &TimeRes, &b_tRes);
      t_stat->SetBranchAddress("Time Resolution Extended", &TimeResExt, &b_tResExt);
      t_stat->SetBranchAddress("Doppler Correction on Ion Exit Velocity", &DopplerCorr, &b_ExitVelDopplerCorr);
      t_stat->SetBranchAddress("Ion Exit Velocity uncertainty", &BetaError, &b_ExitVelError);
      
      if(t_stat->FindBranch("Ion Exit Velocity offset")){
	t_stat->SetBranchAddress("Ion Exit Velocity offset", &BetaOffset, &b_ExitVelOffset);
      }
      if(t_stat->FindBranch("de-excitation position offset")){
	t_stat->SetBranchAddress("de-excitation position offset", &DeEscPosOffset, &b_DeExcPosOffset);
      }
      if(t_stat->FindBranch("target longitudinal position")){
	t_stat->SetBranchAddress("target longitudinal position", &TLongPos, &b_TLongPos);
      }
      if(t_stat->FindBranch("beam x position")){
	t_stat->SetBranchAddress("beam x position", &BxPos, &b_BxPos);
      }
      if(t_stat->FindBranch("beam y position")){
	t_stat->SetBranchAddress("beam y position", &ByPos, &b_ByPos);
      }
      if(t_stat->FindBranch("position resolution")){
	t_stat->SetBranchAddress("position resolution", &PositionRes, &b_PosRes);
      }
      if(t_stat->FindBranch("vertex known")){
	t_stat->SetBranchAddress("vertex known", &VKnown, &b_VertexKnown);
      }
      if(t_stat->FindBranch("beta measured")){
	t_stat->SetBranchAddress("beta measured", &BMeasured, &b_BetaMeasured);
      }
      if(t_stat->FindBranch("fixed exit beta")){
	t_stat->SetBranchAddress("fixed exit beta", &BFixedVal, &b_BetaFixedVal);
      }
      if(t_stat->FindBranch("ion direction measured")){
	t_stat->SetBranchAddress("ion direction measured", &IonDirMeas, &b_IonDirMeasured);
      }
      
      Int_t n_entries=t_stat->GetEntries();
      
      //get values
      b_tBins->GetEntry(n_entries-1);
      
      if(t_stat->FindBranch("phi components")){
	b_phiComps->GetEntry(n_entries-1);
      }
      
      b_timeBinsCut->GetEntry(n_entries-1);
      b_timeBinsExt->GetEntry(n_entries-1);
      theta_bins=thetaBins;
      b_sMax->GetEntry(n_entries-1);
      b_tRes->GetEntry(n_entries-1);
      b_tResExt->GetEntry(n_entries-1);
      b_ExitVelDopplerCorr->GetEntry(n_entries-1);
      b_ExitVelError->GetEntry(n_entries-1);
      
      if(t_stat->FindBranch("Ion Exit Velocity offset")){
	b_ExitVelOffset->GetEntry(n_entries-1);	
      }
      if(t_stat->FindBranch("de-excitation position offset")){
	b_DeExcPosOffset->GetEntry(n_entries-1);
      }
      if(t_stat->FindBranch("target longitudinal position")){
	b_TLongPos->GetEntry(n_entries-1);
      }
      if(t_stat->FindBranch("beam x position")){
	b_BxPos->GetEntry(n_entries-1);
      }
      if(t_stat->FindBranch("beam y position")){
	b_ByPos->GetEntry(n_entries-1);
      }
      if(t_stat->FindBranch("position resolution")){
	b_PosRes->GetEntry(n_entries-1);
      }
      if(t_stat->FindBranch("vertex known")){
	b_VertexKnown->GetEntry(n_entries-1);
      }
      if(t_stat->FindBranch("beta measured")){
	b_BetaMeasured->GetEntry(n_entries-1);
      }
      if(t_stat->FindBranch("fixed exit beta")){
	b_BetaFixedVal->GetEntry(n_entries-1);
      }
      if(t_stat->FindBranch("ion direction measured")){
	b_IonDirMeasured->GetEntry(n_entries-1);
      }
      
      time_bins=timeBinsCut;
      ProposedNProjections=phiComps;
      tRes=TimeRes;
      tMax=timeBinsCut*tRes;
      ExtTime_bins=timeBinsExt;
      
      ExtTime=timeBinsExt*TimeResExt;
      ProposedExtTime=ExtTime;
      
      ProposedExtTRes=ExtTRes;
      ExtTRes=TimeResExt;
      
      ProposedExitVelDopplerCorr=DopplerCorr;      
      ExitVelDopplerCorr=DopplerCorr;
      
      ProposedExitVelError=BetaError; 
      ExitVelError=BetaError;
      
      ExitVelOffset=BetaOffset;
      ProposedExitVelOffset=BetaOffset;
      
      DeExcPositionOffset=DeEscPosOffset;
      ProposedDeExcPositionOffset=DeEscPosOffset;
      
      TargetLongPos=TLongPos;
      ProposedTargetLongPos=TLongPos;
      
      BeamXPos=BxPos;
      ProposedBeamXPos=BeamXPos;
      
      BeamYPos=ByPos;
      ProposedBeamYPos=BeamYPos;
      
      PosRes=PositionRes;
      ProposedPosRes=PosRes;
      
      VertexKnown=VKnown;
      ProposedVertexKnown=VertexKnown;

      BetaMeasured=BMeasured;
      ProposedBetaMeasured=BetaMeasured;
      
      BetaFixedVal=BFixedVal;
      ProposedBetaFixedVal=BetaFixedVal;
      
      IonDirMeasured=IonDirMeas;
      ProposedIonDirMeasured=IonDirMeasured;
      
      shiftMax=sMax;
      shiftRes=2*shiftMax/shift_bins;
      
      cout << "*****************************   Recoiling Ion Characteristics   **********************" << endl;
      cout << "** Recoiling Ion Characteristics:" << endl;
      cout << "** Recoiling Ions come to rest or leave the target after max. "<< std::fixed << std::setprecision(3)<< tMax<< std::fixed << std::setprecision(2)<<"ps (Time-Bin #" <<time_bins << ")"<< endl;
      if(ExtTime_bins>0) cout << "** Recoiling Ions are then tracked for " << ExtTime << " more ps with a resolution of " << ExtTRes << " (" << ExtTime_bins << " bins)" << endl;
      else cout << "** Recoiling Ions are then no longer tracked" << endl;
      if(ExitVelDopplerCorr){
	if(BetaMeasured){
	  cout << "** Doppler-correction is performed with measured ion exit velocity" << endl;
	  if(ExitVelError>0.) cout << "** An uncertainty of " << ExitVelError << "% of the exit velocity in assumed" << endl;
	  else cout << "** The exit velocity is assumed to be known exact" << endl;
	  if(ExitVelOffset != 0.) cout << "** Applying an offset of " << ExitVelOffset << "c on the assumed ion velocity for Doppler-Correction" << endl;
	  else cout << "** Applying NO offset on the assumed ion velocity for Doppler-Correction" << endl;
	}else cout << "** Doppler-correction is performed with fixed ion exit velocity of " << BetaFixedVal << "c" << endl;
	if(ExitVelOffset != 0.) cout << "** Applying an offset of " << DeExcPositionOffset << "mm on the assumed de-excitation position for Doppler-Correction" << endl;
	else cout << "** Applying NO offset on the assumed de-excitation position for Doppler-Correction" << endl;
	if(IonDirMeasured) cout << "** Direction of ions leaving the target was measured and is used in Doppler-Correction" << endl;
	else cout << "** Direction of ions leaving the target was NOT measured. Using beam-axis in Doppler-Correction" << endl;
      }else cout << "** NO Doppler-correction is performed " << endl;
      if(TargetLongPos==0) cout << "** Target centered at the origin" << endl;
      else if(TargetLongPos>0) cout << "** Target shifted "<< TargetLongPos << "mm downstream"<< endl;
      else if(TargetLongPos<0) cout << "** Target shifted "<< (-1.)*TargetLongPos << "mm upstream"<< endl;
      if(BeamXPos || BeamYPos) cout << "** Beam shifted to (" << BeamXPos << "mm | " << BeamYPos << "mm)" << endl;
      else cout << "** Beam centered at the origin" << endl;
      cout << "** Assuming a position resolution of " << PosRes*2.35 << "mm for AGATA-like detectors" << endl;
      if(VertexKnown) cout << "** Lateral Ion position (=reaction vertex x,y position) is measured" << endl;
      else cout << "** Reaction vertex assumed at target center" << endl;
      
  }else{
      new ShowMessage(0,0, (char*) "File doesn't contain the necessary information, cannot proceed!");
      cout << "** No Ion Statistics tree in projection file" << endl;
      return;
  }
  cout << std::fixed << std::setprecision(1);
  
  
  //projection histograms
  char proj_char[100];
  
  //Polynome histogram names
  char p2_char[100];
  char p4_char[100];
  
  //init projection arrays
  InitProjections();
  
  ///backwards-compatibility!
  Bool_t IsOldProjection=(ProjFile)->Get("Proj_0");  
  if(IsOldProjection){ 
    cout << "** Importing Projections for " << theta_bins << " theta bins:" << endl;
  }else cout << "** Importing Projections with " << nProjections << " phi-components for " << theta_bins << " theta bins:" << endl;
  
  cout <<"** [";
  flush(cout);
  
  for(int th=0; th<theta_bins; th++){
	cout << ".";
	flush(cout);
	
	for(int n=0; n<nProjections; n++){
	    if(IsOldProjection) sprintf(proj_char, "Proj_%i", th);
	    else sprintf(proj_char, "Proj_Phi_%i_theta_%i", n, th);
	    
	    Proj.push_back((TH2D*)(ProjFile)->Get(proj_char));
	}
	
	sprintf(p2_char, "P2_%i", th);
	sprintf(p4_char, "P4_%i", th);
	P2hist=(TH1F*)(ProjFile)->Get(p2_char);
	P4hist=(TH1F*)(ProjFile)->Get(p4_char);
	
	//read LegendrePolynome histograms
	
	if((P2hist->GetEntries()!=0)&&(P4hist->GetEntries()!=0)) {	//don't do anything if there's no entries
	    for(int time=0; time<time_bins+ExtTime_bins; time++){
		  LegendrePolynomeHist[th][time].P2=P2hist->GetBinContent(time+1);
		  LegendrePolynomeHist[th][time].P4=P4hist->GetBinContent(time+1);
	    }
	}
	
	//read projected stopping matrices and highest/lowest fille shift bins
	for(int n=0; n<nProjections; n++){
	    if(Proj[n]->GetEntries()!=0) {	//don't do anything if there's no entries
		for(int time=0; time<time_bins+ExtTime_bins; time++){
		      for(int vel=0; vel<shift_bins; vel++){
			  projections[n][th].dat[time][vel].N=Proj[n]->GetBinContent(time+1, vel+1);
			  if(projections[n][th].dat[time][vel].N){
			      if(vel > HighestFilledShiftBin[th]) HighestFilledShiftBin[th] = vel;
			      if(vel < LowestFilledShiftBin[th]) LowestFilledShiftBin[th] = vel;
			      if(vel > HighestFilledShiftBinPerTime[th][time]) HighestFilledShiftBinPerTime[th][time] = vel;
			      if(vel < LowestFilledShiftBinPerTime[th][time]) LowestFilledShiftBinPerTime[th][time] = vel;
			  }
		      }
		}
	    }
	}
	
	//reduce range of highest/lowest filled shift-bin by one
	for(int time=0; time<time_bins+ExtTime_bins; time++){
		  LowestFilledShiftBinPerTime[th][time]--;
		  HighestFilledShiftBinPerTime[th][time]++;
	}
	LowestFilledShiftBin[th]--;
	HighestFilledShiftBin[th]++;
      
	if(HighestFilledShiftBin[th] > AbsHighestFilledShiftBin) AbsHighestFilledShiftBin = HighestFilledShiftBin[th];
	if(LowestFilledShiftBin[th] < AbsLowestFilledShiftBin) AbsLowestFilledShiftBin = LowestFilledShiftBin[th];
	
	for(int n=0; n<nProjections; n++) delete Proj[n];
	Proj.clear();
	delete P2hist;
	delete P4hist;
  }  
    
  cout << "] done." << endl;
  
  if(sHandler->GetRApp()->GetSesWin()) sHandler->GetRApp()->GetSesWin()->SetProjText(name_string);
  NeedProjectionUpdate=false;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

TH1D* MatrixReader::GetTimeDist(Double_t vel, TH2F* mat){
    if(!mat){
	cout <<"** GetTimeDist: No matrix received! Break."<<endl;
	return NULL;
    }
    Int_t first = Int_t(shift_bins*(vel-shiftMax)/(2*shiftMax));
    TH1D* time_dist = mat->ProjectionX("time_dist", first, first+1, "");
    cout << "** Created Time distribution for beta="<<vel*100<<"%. Mean is "<< std::fixed << std::setprecision(2) <<time_dist->GetMean(1)<<"(+-"<<time_dist->GetMean(11)<<")ps"<< std::fixed << std::setprecision(1)<<endl;
    return time_dist;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void MatrixReader::GetEmptyStopmat(stopmat* mat){

  stopmatentry entry;
  entry.N=0;
  
  Int_t UsedTbins=time_bins+ExtTime_bins;
//   cout << "Empty Stop mat with " << UsedTbins << " time bins " << endl;
  try
  {
    (*mat).dat = vector<vector<stopmatentry> > (UsedTbins, vector<stopmatentry> (shift_bins, entry));
  }
  catch (std::bad_alloc& ba)
  {
    std::cout << "Could not get empty stopmat (matrix): " << ba.what() << std::endl;
  }
  
  try
  {
    (*mat).tsum= vector<Double_t> (UsedTbins, 0);  
  }
  catch (std::bad_alloc& ba)
  {
    std::cout << "Could not get empty stopmat (tsum): " << ba.what() << std::endl;
  }
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void MatrixReader::GetEmptyLegendrePolynomeHist(vector<vector<LegendrePolynome> > *poHist){
  poHist->clear();
  
  
  Int_t UsedTbins=time_bins+ExtTime_bins;
  
  LegendrePolynome lp;
  lp.P2=0.;
  lp.P4=0.;
  
  
  try
  {
    (*poHist) = vector<vector<LegendrePolynome> >(theta_bins, vector<LegendrePolynome> (UsedTbins, lp));
  }
  catch (std::bad_alloc& ba)
  {
    std::cout << "Could not get legendre polynome hist: " << ba.what() << std::endl;
  }
  
}

// //....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....
// 
// void MatrixReader::GetEmptyAvLPHist(){
//   AvLPHist.clear();
//   
//   LegendrePolynome lp;
//   lp.P2=0.;
//   lp.P4=0.;
//   
//   AvLPHist=vector<LegendrePolynome> (theta_bins, lp);
// }
// 
// //....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void MatrixReader::ClearStopMat(stopmat* mat){  
  stopmatentry entry;
  entry.N=0;
   
  ((*mat).dat).clear();
  ((*mat).tsum).clear();
  (*mat).dat = vector<vector<stopmatentry> > (time_bins+ExtTime_bins, vector<stopmatentry> (shift_bins, entry));
  (*mat).tsum= vector<Double_t> (time_bins+ExtTime_bins, 0);
//   for(int i=0; i<time_bins; i++){
//       (*mat).tsum[i]=0;
//     for(int j=0; j<shift_bins; j++){
//       (*mat).dat[i][j] =0;
//     }
//   }  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void MatrixReader::DeleteStopMat(stopmat* mat){
  /*for(int i=0; i<time_bins; i++){
     cout << "mReader del (*mat).dat["<<i<<"]"<<endl;
    delete (*mat).dat[i];
  }  
  delete (*mat).dat;
  delete (*mat).tsum;*/
  ((*mat).dat).clear();
  ((*mat).tsum).clear();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

ShiftDist MatrixReader::GetEmptyShiftDist(){ 
  ShiftDist dist=new DopplerShiftDist[shift_bins];
  for(int i=0; i<shift_bins; i++){
      dist[i].shift = -shiftMax + (i+0.5)*shiftRes;
      dist[i].p=0;
    }
  return dist;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void MatrixReader::ClearShiftDist(ShiftDist vdist){ 
  for(int i = AbsLowestFilledShiftBin; i < AbsHighestFilledShiftBin; i++){
      vdist[i].p=0;
  }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

int MatrixReader::GetTBin(float t){
  if(t<tMax) return int(t/tRes);  
  else if(ExtTime_bins>0 && t<(tMax+ExtTime)) return int((t-tMax)/ExtTRes);
  else return -1;  
}
//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

int MatrixReader::GetShiftBin(Double_t v){
  if((v<shiftMax)&&(v>-shiftMax)) return int((v+shiftMax)/shiftRes);  
  else return -1;  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

int MatrixReader::getNumCores() {
  //stolen from http://stackoverflow.com/questions/150355/programmatically-find-the-number-of-cores-on-a-machine
#ifdef WIN32
    SYSTEM_INFO sysinfo;
    GetSystemInfo(&sysinfo);
    return sysinfo.dwNumberOfProcessors;
#elif MACOS
    int nm[2];
    size_t len = 4;
    uint32_t count;

    nm[0] = CTL_HW; nm[1] = HW_AVAILCPU;
    sysctl(nm, 2, &count, &len, NULL, 0);

    if(count < 1) {
        nm[1] = HW_NCPU;
        sysctl(nm, 2, &count, &len, NULL, 0);
        if(count < 1) { count = 1; }
    }
    return count;
#else
    return sysconf(_SC_NPROCESSORS_ONLN);
#endif
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void MatrixReader::PrintShiftDist(ShiftDist spec){
  for(int i=0; i<shift_bins; i++){
    cout << "Shift="  <<spec[i].shift*100 <<"	p="<<spec[i].p<< endl;
  }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void MatrixReader::WriteShiftDist2File(char name[], ShiftDist spec){
  cout << "** writing velocity distribution to file " << name <<endl;
  ofstream of(name, ios::out); // output file
  
  for(int i=0; i<shift_bins; i++){
    of <<spec[i].shift*100 <<"	"<<spec[i].p<< endl;
  }
    
  of.close();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....



void MatrixReader::PlotShiftDist(ShiftDist spec){
  WriteShiftDist2File((char *)"tmp.spc", spec);
  cout << "** PlotShiftDist: create plot command file"<<endl;
  ofstream of("plot.gnu", ios::out); // output file
  of << "set title 'DOPPLER-SHIFT DISTRIBUTION'"<< endl;
  of << "set xrange ["<<(-100)*shiftMax<<":"<<shiftMax*100<<"]"<<endl;
  of << "set xlabel 'E_s/E [percent]'" << endl;
  of << "set ylabel 'N'" << endl;
  of << "set grid" << endl;
  of << "p 'tmp.spc' u 1:2 notitle"<<endl;
  of.close();
  cout << "** PlotShiftDist: file closed. calling gnuplot"<<endl;
  if(system("gnuplot -persist plot.gnu")){};
  if(system("rm plot.gnu")){};
//  system("rm tmp.spc");
}
