/// ****************************************************************
/// ** FILE: projector.cxx
/// ** projects stopping matrices on detector positions
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#include "projector.h"

#include <iomanip>
#include <cstdlib>
#include <iostream>

using namespace std;

/// ////////////////////////////////////
/// Projector organizing the ThreadProjections
/// ////////////////////////////////////

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

Projector::Projector(vector<Int_t> *IndexVec, Int_t nT):nThreads(nT){
   
  mReader=MatrixReader::getInstance();  
  
  float neededRAM=sizeof(stopmatentry)*nThreads*(mReader->GetTimesBins()+mReader->GetExtTimesBins())*mReader->GetShiftBins()*(FitManager3D::getInstance()->GetThetaBins()); //projections
  neededRAM += sizeof(float)*2*nThreads*(mReader->GetTimesBins()+mReader->GetExtTimesBins())*(FitManager3D::getInstance()->GetThetaBins()); //polynome histograms
  neededRAM/=(1024.*1024); //byte to MB
  
  cout << "** Projecting in " << nThreads << " threads will need " << neededRAM <<"MB of RAM"<< endl;
  
  //init counter for progress bar
  ProgressCounter=new Double_t[mReader->GetNprojections()];
  for(int i=0; i<mReader->GetNprojections(); i++) ProgressCounter[i]=0;
  
  //number of traces to be projected  
  UsedTraces=min((int) IndexVec->size(), mReader->GetNumTracesUsed());
  
  //number of sub-divisions of the data and number of Jobs
  int DataDivisions=int(UsedTraces/(10*nThreads)); //divide into packs of 10 traces per job
  nJobs=nThreads*mReader->GetNprojections()*DataDivisions;
  
  //distribute traces amongst Jobs
  DistributedIndicesVec = vector<vector<Int_t> >(nThreads*DataDivisions, vector<Int_t>());
  int DataDivisionIndex=0;
  for(int i=0; i<UsedTraces; i++){
    DistributedIndicesVec[DataDivisionIndex].push_back((*IndexVec)[i]);
    DataDivisionIndex++;
    if(DataDivisionIndex == nThreads*DataDivisions) DataDivisionIndex=0;
  }
  
  int did=0;
  int PhiComp=mReader->GetNprojections()-1;
  nActThreads=0;
  
  JobVec.clear();
  for(int i=0; i<nJobs; i++){
	JobVec.push_back(new ProjectJob());
	JobVec.back()->pTask = NULL;
	JobVec.back()->IndexVec = &(DistributedIndicesVec[did]);
	JobVec.back()->mtx_file = &mtx_file;
	JobVec.back()->mtx_merge = &mtx_merge;
	JobVec.back()->mtx_cout = &mtx_cout;
	JobVec.back()->mtx_thread = &mtx_thread;
	JobVec.back()->cancel = false;
	JobVec.back()->pr = this;
	JobVec.back()->PhiComp=PhiComp;
	JobVec.back()->did=did;    
	sprintf((*(JobVec.back())).msg, "ProjectJob #%i for PhiComp %i and data-subset %i", i+1, PhiComp, did);
	
	if(--PhiComp==-1) PhiComp=mReader->GetNprojections()-1;
	if(i>0 && (i+1)%(mReader->GetNprojections()) == 0) did++;
  }
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

Projector::~Projector(){
  for(unsigned int i=0; i<JobVec.size(); i++){
    delete JobVec[i];
  }
  JobVec.clear();
  
  for(unsigned int i=0; i<ThreadVec.size(); i++){
    delete ThreadVec[i];
  }
  ThreadVec.clear();
  DistributedIndicesVec.clear();
  delete ProgressCounter;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....


int Projector::GetNActThreads(){
  //has to be thread-safe
  int a;
  mtx_thread.lock();	
    a=nActThreads;
  mtx_thread.unlock();	
  
  return a;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

bool Projector::Start(){
  
  //check whether file is there
  TFile* f_file = new TFile(SessionHandler::getInstance()->GetSInfoPointer()->stop_file);
  if(!(f_file->IsOpen())){
      new ShowMessage(0,0, (char*) "Stop-File can't be opened!");
      return false;
  }
  TTree* t_trace = (TTree*)f_file->Get("TraceTree");
  if(!t_trace){
      new ShowMessage(0,0, (char*) "Stop-File doesn't contain traces!");
      return false;
  }
  f_file->Close();
  delete f_file;
  
  //clear projections in ReadMatrix
  mReader->ClearProjections();
  
  //message
  //call projection function
  if(mReader->GetGammaType()==0){
	cout <<  "*******************   Projecting Ion Traces for Full Ge Array   **********************" << endl;
  }else if(mReader->GetGammaType()==1){
	cout <<  "******************   Projecting Ion Traces on Cylinder Detector   ********************" << endl;
  }else{
      new ShowMessage(0,0, (char*) "Unknown detector type (neither Full Ge nor Cylinder)\n\nCan't project, cancelling.");
      mReader->ProjectDummy();
      return false;
  }
   
  int nextJob=nJobs;
  int rc;
  int thisJobNumber;
  
  //start all jobs
  while(nextJob && !(JobVec.back()->cancel)){
      
	if(GetNActThreads()<nThreads){	//free thread available?
	    mtx_thread.lock();
	      //remove available thread from list
	      nActThreads++;
	      thisJobNumber=--nextJob;
	      
	  
	      //start new thread
	      ProjThread* prThread = new ProjThread(JobVec[thisJobNumber]);
	      ThreadVec.push_back(prThread);
	      
	      //start thread
	      rc = prThread->StartThread();
	      if (rc){
		printf("Error: unable to start job #%i, Error=%i",thisJobNumber, rc);
		handle_error_en(rc, "pthread_create");
		exit(-1);
	      }
	    mtx_thread.unlock();
	}
  }
  
  
  //wait for all threads to finish
  for(unsigned int i=0; i<ThreadVec.size(); i++){
    ThreadVec[i]->WaitForThread();
  }
  
  //update objects in MatrixReader
  Submit();
  
  //force full re-calculation of the lineshapes
  FitManager3D::getInstance()->SetRefresh(true);
  
  //return success  
  return true;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void Projector::Merge(ProjTask* PT){
      
  mtx_merge.lock(); ///lock by mutex, can only be perfomed by one thread at a time   
  for(int i=0; i<PT->theta_bins; i++){
    for(int t=0; t<PT->time_bins+PT->ExtTime_bins; t++){ 
	//add entries to the stopping matrix
	for(int j=0; j<PT->shift_bins; j++){
	  (mReader->GetProjections(PT->PhiComp))[i].dat[t][j].N += PT->ThreadProjections[i].dat[t][j].N;
	}
	//add entries to the normalization array for the stopping matrix
	(mReader->GetProjections(PT->PhiComp))[i].tsum[t]+= PT->ThreadProjections[i].tsum[t];
	//add entries to the array of values of the 2nd / 4th Legendre Polynome in cos(theta_gamma_RN)
	if(PT->PhiComp == 0){
	    (*(mReader->GetLegendrePadd()))[i][t].P2+=PT->ThreadLegendrePolynomeHist[i][t].P2;
	    (*(mReader->GetLegendrePadd()))[i][t].P4+=PT->ThreadLegendrePolynomeHist[i][t].P4;
	}
    }  
  }
  
  mtx_merge.unlock(); ///unlocking
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void Projector::Submit(){
  //norm distributions, find highest / lowest shift bins
  
  //distributions for all phi-components have to be normalized
  //all phi-components have entries at the same relative shifts, but they have a different weighting
  //-> highest/lowest filled shift bins can be determined solely from one phi-component
  
  for(int phi=0; phi<mReader->GetNprojections(); phi++){
      for(int t=0; t<FitManager3D::getInstance()->GetThetaBins(); t++){
	    for(int time=0; time<(mReader->GetTimesBins() + mReader->GetExtTimesBins()); time++){
		  for(int vel=0; vel<mReader->GetShiftBins(); vel++){
		      if((mReader->GetProjections(phi))[t].dat[time][vel].N){
			  (mReader->GetProjections(phi))[t].dat[time][vel].N/=(mReader->GetProjections(phi))[t].tsum[time];
			  
			  if(vel > mReader->GetHighestFilledShiftBin(t)) mReader->SetHighestFilledShiftBin(t, vel);
			  if(vel < mReader->GetLowestFilledShiftBin(t)) mReader->SetLowestFilledShiftBin(t, vel);
			  
			  if(vel > mReader->GetHighestFilledShiftBin(t, time)) mReader->SetHighestFilledShiftBinPerTime(t, time, vel);
			  if(vel < mReader->GetLowestFilledShiftBin(t, time)) mReader->SetLowestFilledShiftBinPerTime(t, time, vel);
		      }
		  }
		  
		  //Legendre Polynome values are sampled for the phi-compenent 0 (no phi-weighting) only
		  if(phi==0){
		      (*(mReader->GetLegendrePadd()))[t][time].P2/=(mReader->GetProjections())[t].tsum[time];
		      (*(mReader->GetLegendrePadd()))[t][time].P4/=(mReader->GetProjections())[t].tsum[time];
		  }
		  
		  mReader->SetHighestFilledShiftBinPerTime(t, time, mReader->GetHighestFilledShiftBin(t, time)+1);
		  mReader->SetLowestFilledShiftBinPerTime(t, time, mReader->GetLowestFilledShiftBin(t, time)-1);;
	    }
		  
	    mReader->SetHighestFilledShiftBin(t, mReader->GetHighestFilledShiftBin(t)+1);
	    mReader->SetLowestFilledShiftBin(t, mReader->GetLowestFilledShiftBin(t)-1);;
	  
	    if(mReader->GetHighestFilledShiftBin(t) > mReader->GetHighestFilledShiftBin()) mReader->SetAbsHighestFilledShiftBin(mReader->GetHighestFilledShiftBin(t));
	    if(mReader->GetLowestFilledShiftBin(t) < mReader->GetLowestFilledShiftBin()) mReader->SetAbsLowestFilledShiftBin(mReader->GetLowestFilledShiftBin(t));
      }
  }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void Projector::IncrementCounter(int phi){
  
mtx_progress.lock();
    ProgressCounter[phi]++;

   //increment returns "true" if cancel was pressed
   if(mReader->IncrementProgressBar(ProgressCounter)){
       for(int i=0; i<nJobs; i++){
 	JobVec[i]->cancel=true;
       }
   }



 mtx_progress.unlock();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void Projector::Radio(int tid, char* msg){
  mtx_cout.lock(); //reserve cout / cerr
  
  if(tid >= 0) cout << "Thread " << tid << ": " << msg;
  else cout << msg;
  
  //fill line with spaces
  int nChar = 4*nThreads + 7 - sizeof(msg)/sizeof(char);
  for(int i=0; i<nChar; i++) cout << " ";
  cout << endl;
  
  mtx_cout.unlock(); //don't need cout / cerr any more
  return;
}

/// ///////////////////////////////////////////
/// ProjTask doing the projection in one Thread
/// ///////////////////////////////////////////

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

ProjTask::ProjTask(ProjectJob* tJ):thisProjectJob(tJ){
  
    mReader=MatrixReader::getInstance();
    fManager3D=FitManager3D::getInstance();
    
    //init variables determining the dimension of the stopping matrices
    theta_bins = fManager3D->GetThetaBins();
    shift_bins = mReader->GetShiftBins();
    time_bins = mReader->GetTimesBins();
    ExtTime_bins = mReader->GetExtTimesBins();
    
    //further constants
    tRes = mReader->GetTsRes();
    ExtTRes = mReader->GetExtTRes();
    tMax = mReader->GetTsMax();    
    TargetLongPos = mReader->GetTargetLongPos();
    BeamXPos = mReader->GetBeamXPos();
    BeamYPos = mReader->GetBeamYPos();
    ExitVelOffset = mReader->GetExitVelOffset(); 
    ExitVelError = mReader->GetExitVelError();
    ExitVelDopplerCorr = mReader->GetExitVelDopplerCorr();
    DeExcPositionOffset = mReader->GetDeExcPositionOffset();
    TrackBeamLike = mReader->GetTrackBeamLike();
    PI=4*atan2(1,1)/180; //to transform from degree to rad
    cTimesPS=0.299792458;//speed of light times one picosecond in millimeter;
    
    //pointer to vector with infos on each trace
    TraceInfoVec = mReader->GetTraceInfoVecAdd();
    
    //get an own empty stopmat
    ThreadProjections = new stopmat[theta_bins];
    for(int i=0; i<theta_bins; i++){
          mReader->GetEmptyStopmat(&(ThreadProjections[i]));
    }
    
    //component for phi_gamma_particle for this job
    PhiComp=thisProjectJob->PhiComp;
    
    //get an array for LegendrePolynome sampling ONLY IF this job projects the PhiComp=0 - component
    if(PhiComp==0) mReader->GetEmptyLegendrePolynomeHist(&ThreadLegendrePolynomeHist);
    
    /// out out order!!!
    
    //call projection function
    if(mReader->GetGammaType()==0){
      DoAllProjectionsFullGe(thisProjectJob->IndexVec);
    }else if(mReader->GetGammaType()==1){
      DoAllProjectionsCylinder(thisProjectJob->IndexVec); 
    }else{
      new ShowMessage(0,0, (char*) "Unknown detector type (neither Full Ge nor Cylinder)\n\nCan't project, cancelling.");
      mReader->ProjectDummy();
      return;
    }
    
    //add this results to the final stopping matrix / LegendrePolynome sampling
    thisProjectJob->pr->Merge(this);
    
    //force full re-calculation of lineshape
    fManager3D->SetRefresh(true);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

ProjTask::~ProjTask(){
    
    for(int i=0; i<theta_bins; i++){
      mReader->DeleteStopMat(&(ThreadProjections[i]));
    }
    
    ThreadLegendrePolynomeHist.clear();
}


//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

//function for the effective solid angle element
Double_t ProjTask::OmegaCorr(TVector3 IonPos,TVector3 DetPos, TVector3 DiffVec){

  Double_t TanKorr = abs((DetPos.Mag())/(DiffVec.Mag()));
  Double_t AngleKorr = abs((DetPos.Unit())*(DiffVec.Unit()));

  return (TanKorr*TanKorr*AngleKorr);

}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

Double_t ProjTask::GetP2(TVector3 Photoemission, TVector3 VeloVector){
  
  //Photoemission = vector from Ion position to detection point = direction of gamma-ray
  //VeloVector = velocity vector of the ion
  
  // Polar angle transformation calculated as described in the introduction in: 
  // P.M.S. Lesser, D. Cline / Nuclear Instruments and Methods in Physics Research A 614 (2010) 41–46
  // Equation (5)
  
  /// /////////////////////////////////////////////////////////////////////
  /// Angular distribution defined with beam-direction as quantization axis
  TVector3 UnitZ;  
  UnitZ.SetXYZ(0,0,1);
    
  Double_t CosThetaR=UnitZ*VeloVector.Unit();
  Double_t CosAlpha=VeloVector.Unit()*Photoemission.Unit();
  Double_t CosThetaL=UnitZ*Photoemission.Unit();
    
  Double_t betaBoost=VeloVector.Mag();
  Double_t GammaBoost=1./sqrt((1-(betaBoost*betaBoost)));
    
  Double_t const1=CosThetaL-(CosThetaR*(betaBoost*GammaBoost -((GammaBoost-1)*CosAlpha)));
  Double_t const2=GammaBoost*(1.-(betaBoost*CosAlpha));
  Double_t costR=const1/const2;
  
  return  (1.5*pow(costR,2)-0.5);
  /// /////////////////////////////////////////////////////////////////////
  
  /// /////////////////////////////////////////////////////////////////////
  /// Angular distribution defined with recoil-direction as quantization axis
// //   velocity of recoiling ion (v/c)
//   Double_t betaBoost=VeloVector.Mag();
//   
// //   copy vector Ion position to detection point = direction of gamma-ray
//   TVector3 GammaVec=Photoemission;
//   
// //   rotate coordinate system such, that z-axis is along recoiling ion direction of motion
//   GammaVec.RotateUz(VeloVector.Unit());
//   
// //   cos of gamma-ray polar angle in LAB system
//   Double_t CosGammaLab = GammaVec.Unit().Z();
//   
// //   cos of gamma-ray polar angle in Recoiling Nucleus' rest system (RN)
//   Double_t CosGammaRN = (CosGammaLab-betaBoost)/(1.-betaBoost*CosGammaLab);
//   
//   
//   return  (1.5*pow(CosGammaRN,2)-0.5);
  /// /////////////////////////////////////////////////////////////////////
  
}  

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

Double_t ProjTask::GetP4(TVector3 Photoemission, TVector3 VeloVector){
  
  //Photoemission = vector from Ion position to detection point = direction of gamma-ray
  //VeloVector = velocity vector of the ion

  // Polar angle transformation calculated as described in the introduction in: 
  // P.M.S. Lesser, D. Cline / Nuclear Instruments and Methods in Physics Research A 614 (2010) 41–46
  // Equation (5)
  
  /// /////////////////////////////////////////////////////////////////////
  /// Angular distribution defined with beam-direction as quantization axis
  TVector3 UnitZ;  
  UnitZ.SetXYZ(0,0,1);
    
  Double_t CosThetaR=UnitZ*VeloVector.Unit();
  Double_t CosAlpha=VeloVector.Unit()*Photoemission.Unit();
  Double_t CosThetaL=UnitZ*Photoemission.Unit();
    
  Double_t betaBoost=VeloVector.Mag();
  Double_t GammaBoost=1./sqrt((1-(betaBoost*betaBoost)));
    
  Double_t const1=CosThetaL-(CosThetaR*(betaBoost*GammaBoost -((GammaBoost-1)*CosAlpha)));
  Double_t const2=GammaBoost*(1.-(betaBoost*CosAlpha));
  Double_t costR=const1/const2;
  
  return  ((35*pow(costR,4) - 30*pow(costR,2) + 3)/8);
  /// /////////////////////////////////////////////////////////////////////
  
  /// /////////////////////////////////////////////////////////////////////
  /// Angular distribution defined with recoil-direction as quantization axis
//   //velocity of recoiling ion (v/c)
//   Double_t betaBoost=VeloVector.Mag();
//   
//   //copy vector Ion position to detection point = direction of gamma-ray
//   TVector3 GammaVec=Photoemission;
//   
//   //rotate coordinate system such, that z-axis is along recoiling ion direction of motion
//   GammaVec.RotateUz(VeloVector.Unit());
//   
//   //cos of gamma-ray polar angle in LAB system
//   Double_t CosGammaLab = GammaVec.Unit().Z();
//   
//   //cos of gamma-ray polar angle in Recoiling Nucleus' rest system (RN)
//   Double_t CosGammaRN = (CosGammaLab-betaBoost)/(1.-betaBoost*CosGammaLab);
//   
//   return  ((35*pow(CosGammaRN,4) - 30*pow(CosGammaRN,2) + 3)/8);
  /// /////////////////////////////////////////////////////////////////////
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

Double_t ProjTask::AssocLegendre(int l, int m, Double_t x){
  
  switch(l){
    case 2:
      switch(m){
       case 1:
	 return -3*x*sqrt(1-x*x);
	 break;
       case 2:
	 return -3*(x*x-1);
	 break;
       default:
	 cout << "associated legendre polynomial for l=" << l << " m=" << m << " not implemented! (function: ProjTask::AssocLegendre)" << endl;
	 return 0.;
	 break;
     }
      break;
    case 4:
      switch(m){
       case 1:
	 return -2.5*sqrt(1-x*x)*(-3*x + 7*x*x*x);
	 break;
       case 2:
	 return -7.5*(x*x-1)*(7*x*x -1);
	 break;
       case 3:
	 return -105*x*pow(sqrt(1-x*x),3);
	 break;
       case 4:
	 return 105*pow((x*x-1),2);
	 break;
       default:
	 cout << "associated legendre polynomial for l=" << l << " m=" << m << " not implemented! (function: ProjTask::AssocLegendre)" << endl;
	 return 0.;
	 break;
     }      
      break;
    default:
      cout << "associated legendre polynomial for l=" << l << " m=" << m << " not implemented! (function: ProjTask::AssocLegendre)" << endl;
      return 0;
      break;
  }

  return 0;
}



//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

Double_t ProjTask::FactorKQ(int k, int q, Double_t costR){
  
  return 2 * (1-2*(q%2)) * sqrt(TMath::Factorial(k-q)/TMath::Factorial(k+q)) * AssocLegendre(k,q,costR);
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

Double_t ProjTask::GetPhiNorm(TVector3 Photoemission, TVector3 VeloVector, Double_t pgPhi){
  if(PhiComp==0) return 1;
  
  /// need the polar angle of gamma-ray emission in the RN rest frame
  
  //Photoemission = vector from Ion position to detection point = direction of gamma-ray
  //VeloVector = velocity vector of the ion

  // Polar angle transformation calculated as described in the introduction in: 
  // P.M.S. Lesser, D. Cline / Nuclear Instruments and Methods in Physics Research A 614 (2010) 41–46
  // Equation (5)
  
  TVector3 UnitZ;  
  UnitZ.SetXYZ(0,0,1);
    
  Double_t CosThetaR=UnitZ*VeloVector.Unit();
  Double_t CosAlpha=VeloVector.Unit()*Photoemission.Unit();
  Double_t CosThetaL=UnitZ*Photoemission.Unit();
    
  Double_t betaBoost=VeloVector.Mag();
  Double_t GammaBoost=1./sqrt((1-(betaBoost*betaBoost)));
    
  Double_t const1=CosThetaL-(CosThetaR*(betaBoost*GammaBoost -((GammaBoost-1)*CosAlpha)));
  Double_t const2=GammaBoost*(1.-(betaBoost*CosAlpha));
  Double_t costR=const1/const2;
  
  
  /// Calculation of W(thetaGamma, phiParticleGamma) 
  // according to 
  // F. Rybicki et al., Nucl. Phys. A 146 (1970) 659-676
  // using eq. (21) for even k and condition for eq. (19, 20)
  
  //assign k,q to PhiComp
  
  //PhiComp=1 -> k=2, q=1
  //PhiComp=2 -> k=2, q=2
  
  //PhiComp=3 -> k=4, q=1
  //PhiComp=4 -> k=4, q=2
  //PhiComp=5 -> k=4, q=3
  //PhiComp=6 -> k=4, q=4
  
  int k,q;
  
  switch(PhiComp){
    case 1:
      k=2;
      q=1;
      break;
    case 2:
      k=2;
      q=2;
      break;
    case 3:
      k=4;
      q=1;
      break;
    case 4:
      k=4;
      q=2;
      break;
    case 5:
      k=4;
      q=3;
      break;
    case 6:
      k=4;
      q=4;
      break;
    default:
      k=0;
      q=0;
      break;
  }
  
  if(k==0) return 1;
  
  return FactorKQ(k,q,costR)*cos(q*pgPhi*PI);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

Double_t ProjTask::GetPhiWeight(TVector3 Photoemission, TVector3 VeloVector, Double_t pgPhi){
  
  //need the polar angle of gamma-ray emission in the RN rest frame
  
  //Photoemission = vector from Ion position to detection point = direction of gamma-ray
  //VeloVector = velocity vector of the ion

  // Polar angle transformation calculated as described in the introduction in: 
  // P.M.S. Lesser, D. Cline / Nuclear Instruments and Methods in Physics Research A 614 (2010) 41–46
  // Equation (5)
  
  TVector3 UnitZ;  
  UnitZ.SetXYZ(0,0,1);
    
  Double_t CosThetaR=UnitZ*VeloVector.Unit();
  Double_t CosAlpha=VeloVector.Unit()*Photoemission.Unit();
  Double_t CosThetaL=UnitZ*Photoemission.Unit();
    
  Double_t betaBoost=VeloVector.Mag();
  Double_t GammaBoost=1./sqrt((1-(betaBoost*betaBoost)));
    
  Double_t const1=CosThetaL-(CosThetaR*(betaBoost*GammaBoost -((GammaBoost-1)*CosAlpha)));
  Double_t const2=GammaBoost*(1.-(betaBoost*CosAlpha));
  Double_t costR=const1/const2;
  
  // Calculation of W(thetaGamma, phiParticleGamma) according to 
  // F. Rybicki et al., Nucl. Phys. A 146 (1970) 659-676
  // using eq. (21) for even k and condition for eq. (19, 20)
  
  
  std::map<std::pair<int, int>, Double_t> Akq;
  
  Akq[std::make_pair(2,1)]=-0.2721960062458126;
  Akq[std::make_pair(2,2)]=0.20393648657629912;
  
  Akq[std::make_pair(4,1)]=0.2102211835974148;
  Akq[std::make_pair(4,2)]=-0.28831139398894456;
  Akq[std::make_pair(4,3)]=0.2329011938355033;
  Akq[std::make_pair(4,4)]=-0.12499493367078215;
  
  
  Double_t q1 = Akq[std::make_pair(2,1)] * FactorKQ(2,1,costR) + Akq[std::make_pair(4,1)] * FactorKQ(4,1,costR);
  Double_t q2 = Akq[std::make_pair(2,2)] * FactorKQ(2,2,costR) + Akq[std::make_pair(4,2)] * FactorKQ(4,2,costR);
  Double_t q3 = Akq[std::make_pair(4,3)] * FactorKQ(4,3,costR);
  Double_t q4 = Akq[std::make_pair(4,4)] * FactorKQ(4,4,costR);
  
  Double_t W=1 + q1*cos(1*pgPhi*PI) + q2*cos(2*pgPhi*PI) + q3*cos(3*pgPhi*PI) + q4*cos(4*pgPhi*PI);
  
  return W;
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void ProjTask::DoAllProjectionsFullGe(vector<Int_t> *IndexVec){ 
    vector<vector<TVector3> > DetPosVec;	//Vector of vectors with unit vectors to the detector solid angle element
    TVector3 DetPosVecCopy;			//A local copy of the DetPosVec used for blurring its polar angle. This represents the MEASURED detection position.
    TVector3 DetPosVecCopySmeared;		//A local copy of the DetPosVec used for imititating detecor position resolution. This represents the REAL detection position.
    Double_t projVel;				//Ion velocity projected on the detector position
    Double_t relGamma;				//relativistic gamma factor 1/sqrt(1-beta²)
    Double_t shift;				//the corresponding relative Doppler-Shift E'/E=shift
    Double_t shift2;				//its square = factor for transforming the detector solid angle
    int shiftBin;				//bin-number in the projected matrix corresponding to the calculated Doppler-shift
    Int_t zeroShiftBin=mReader->GetShiftBin(0.);		//bin-number corresponding to zero Doppler-shift
    TVector3 IonVec;                            //Velocity vector of excited ion
    TVector3 IonPosition;			//Vector with the position of the ion
    Double_t OmegaFactor=1.;			//geometric transformation of the detector solid angle element (depends on the viewpoint)
    TVector3 MotionStepAfterTarget;		//Vector discribes uniform motion per time step after particle left the target
    TVector3 DetPosIonVec;			//Vector from ion position to detector
    Double_t projExitVel;			//projected ion velocty used for Doppler correction
    Double_t DopplerCorrFactor=1;		//Factor for Doppler correction
    Double_t ExitBeta;				//Velocity with which the ion leaves the target
    Double_t ExitBetaSmeared;			//Velocity with which the ion leaves the target plus uncertainty
    Double_t ExitTheta;				//polar angle under which the ion leaves the target
    Double_t ExitPhi;				//azimuth angle under which the ion leaves the target
    
    
    Double_t pgPhi;				//azimuth angle between particle and Gamma (== phi(particle) - phi(Gamma))
    Double_t pgPhiWeight;			//value of particle-gamma angular correlation for azimuth angle pgPhi
    
    
    Bool_t stopped, escaped;			//flag whether the ion was stopped in the target or not
    TVector3 ExitPoint;				//geometric point where the ion leaves the target
    TVector3 DeExcitationPoint;			//geometric point assumed as de-excitation location for Doppler-Correction
    TVector3 ExitVelVector;			//velocity vector with which the ion leaves the target
    TVector3 AssumedDetPosIonVec;			//Vector from ion position when it leaves the target to the detector as assumed for Doppler-Correction
    TVector3 zeroVec = TVector3(0,0,0);		//a 'null-vector'
    
    Double_t PhiMinFull=-180.;
    Double_t PhiMaxFull=180.;
    Double_t DistFull=150.;
    Double_t firstPhiFull=PhiMinFull + fmod((PhiMaxFull-PhiMinFull),mReader->GetGammaGridSpacing())/2.;
    
    if(mReader->GetGammaGridSpacing() >= (PhiMaxFull-PhiMinFull)){
      firstPhiFull=(PhiMaxFull+PhiMinFull)/2.;
    }
    
    Double_t firstPhi;
    Int_t ThisTraceIndex;
    Int_t ThisThetaBin=-1;
    TVector3 InitialDirVec;
    TVector3 AssumedVertexVec;
    
    vector<TVector3> DummyVecTVector3;
    
    for(int t=0; t<theta_bins; t++){   
	DetPosVec.push_back(DummyVecTVector3);
	
	//make table with integration meshpoints for all gamma detectors defined
	//if no detector is defined, I use the values PhiMinFull, PhiMaxFull etc defined above
	
	if((*(mReader->GetGammaSolidInfoAdd()))[t].size()>0){ //are gamma detector solid angle regions set?
		for(unsigned int k=0; k<(*(mReader->GetGammaSolidInfoAdd()))[t].size(); k+=3){
			if(mReader->GetGammaGridSpacing() >= ((*(mReader->GetGammaSolidInfoAdd()))[t][k+1]-(*(mReader->GetGammaSolidInfoAdd()))[t][k])) firstPhi=((*(mReader->GetGammaSolidInfoAdd()))[t][k+1]+(*(mReader->GetGammaSolidInfoAdd()))[t][k])/2.;
			else firstPhi=(*(mReader->GetGammaSolidInfoAdd()))[t][k] + fmod(((*(mReader->GetGammaSolidInfoAdd()))[t][k+1]-(*(mReader->GetGammaSolidInfoAdd()))[t][k]),mReader->GetGammaGridSpacing())/2.;
			
			//loop over azimuth angle
			for(Double_t phi=firstPhi; phi<=(*(mReader->GetGammaSolidInfoAdd()))[t][k+1]; phi+=mReader->GetGammaGridSpacing()){
			  DetPosVec[t].push_back(TVector3(0.,0.,(*(mReader->GetGammaSolidInfoAdd()))[t][k+2]));
			  DetPosVec[t].back().SetTheta(fManager3D->GetTheta(t)*PI);
			  DetPosVec[t].back().SetPhi(phi*PI);
			}
		}
	}else{
		//loop over azimuth angle
		for(Double_t phi=firstPhiFull; phi<=PhiMaxFull; phi+=mReader->GetGammaGridSpacing()){		  
		  DetPosVec[t].push_back(TVector3(0.,0.,DistFull));
		  DetPosVec[t].back().SetTheta(fManager3D->GetTheta(t)*PI);
		  DetPosVec[t].back().SetPhi(phi*PI);
		}
	}
    }    
    
    ///load trace tree (mutex-protected)
    thisProjectJob->mtx_file->lock(); /// can only be excecuted by one thread at a time
	f_file = new TFile(SessionHandler::getInstance()->GetSInfoPointer()->stop_file);
	t_trace = (TTree*)f_file->Get("TraceTree");
	
	// Set branch addresses and branch pointers
	t_trace->SetMakeClass(1);
	
	vector<Float_t> dummyVecX, dummyVecY, dummyVecZ, dummyVecBeta;
	velXVecPointer=&dummyVecX;
	velYVecPointer=&dummyVecY;
	velZVecPointer=&dummyVecZ;
	velBetaVecPointer=&dummyVecBeta;
	
	t_trace->SetBranchAddress("Velocity X", &velXVecPointer, &b_vXtree);
	t_trace->SetBranchAddress("Velocity Y", &velYVecPointer, &b_vYtree);
	t_trace->SetBranchAddress("Velocity Z", &velZVecPointer, &b_vZtree);
	t_trace->SetBranchAddress("Velocity Beta", &velBetaVecPointer, &b_vBtree);
    
    thisProjectJob->mtx_file->unlock(); /// end of mutex
    
    //loop over ion traces selected for the different conditions on target-like recoils    
    for(unsigned int trace=0; trace<(*IndexVec).size(); trace++){
        
	ThisTraceIndex=(*IndexVec)[trace];
	b_vXtree->GetEntry(ThisTraceIndex);
	b_vYtree->GetEntry(ThisTraceIndex);
	b_vZtree->GetEntry(ThisTraceIndex);
	b_vBtree->GetEntry(ThisTraceIndex);
	
	if(TrackBeamLike){
		stopped=(*TraceInfoVec)[ThisTraceIndex].bLikeStopped;
		escaped=(*TraceInfoVec)[ThisTraceIndex].bLikeEscaped;
		ExitBeta=(*TraceInfoVec)[ThisTraceIndex].ExitBbeta;
		ExitBetaSmeared = (*TraceInfoVec)[ThisTraceIndex].ExitBbeta + GetGaussRND((*TraceInfoVec)[ThisTraceIndex].ExitBbeta*ExitVelError/100.);
		ExitTheta=(*TraceInfoVec)[ThisTraceIndex].ExitBtheta;
		ExitPhi=(*TraceInfoVec)[ThisTraceIndex].ExitBphi;
		ExitPoint.SetXYZ((*TraceInfoVec)[ThisTraceIndex].ExitBpoint[0] + BeamXPos,(*TraceInfoVec)[ThisTraceIndex].ExitBpoint[1] + BeamYPos,(*TraceInfoVec)[ThisTraceIndex].ExitBpoint[2] + TargetLongPos);
		if(mReader->GetVertexKnown()){	//lateral ion position was measured in the experiment
		    DeExcitationPoint.SetXYZ((*TraceInfoVec)[ThisTraceIndex].ExitBpoint[0] + BeamXPos,(*TraceInfoVec)[ThisTraceIndex].ExitBpoint[1] + BeamYPos, DeExcPositionOffset + TargetLongPos);
		}else{
		    DeExcitationPoint.SetXYZ(BeamXPos,BeamYPos, DeExcPositionOffset + TargetLongPos);
		}
	}else{
		stopped=(*TraceInfoVec)[ThisTraceIndex].tLikeStopped;
		escaped=(*TraceInfoVec)[ThisTraceIndex].tLikeEscaped;
		ExitBeta=(*TraceInfoVec)[ThisTraceIndex].ExitTbeta;
		ExitBetaSmeared = (*TraceInfoVec)[ThisTraceIndex].ExitTbeta + GetGaussRND((*TraceInfoVec)[ThisTraceIndex].ExitTbeta*ExitVelError/100.);
		ExitTheta=(*TraceInfoVec)[ThisTraceIndex].ExitTtheta;
		ExitPhi=(*TraceInfoVec)[ThisTraceIndex].ExitTphi;
		ExitPoint.SetXYZ((*TraceInfoVec)[ThisTraceIndex].ExitTpoint[0] + BeamXPos,(*TraceInfoVec)[ThisTraceIndex].ExitTpoint[1] + BeamYPos,(*TraceInfoVec)[ThisTraceIndex].ExitTpoint[2] + TargetLongPos);
		if(mReader->GetVertexKnown()){	//lateral ion position was measured in the experiment
		    DeExcitationPoint.SetXYZ((*TraceInfoVec)[ThisTraceIndex].ExitTpoint[0] + BeamXPos,(*TraceInfoVec)[ThisTraceIndex].ExitTpoint[1] + BeamYPos, DeExcPositionOffset + TargetLongPos);
		}else{
		    DeExcitationPoint.SetXYZ(BeamXPos,BeamYPos, DeExcPositionOffset + TargetLongPos);
		}
	}
	
	//velocity vector directly after the reacion
	InitialDirVec.SetXYZ((*velXVecPointer)[0],(*velYVecPointer)[0], (*velZVecPointer)[0]);
	InitialDirVec=InitialDirVec.Unit();
	//assumed vector to reaction vertex (as it was assumed when the data was sorted)
	if(mReader->GetVertexKnown()){	//lateral ion position was measured in the experiment
	    AssumedVertexVec.SetXYZ((*TraceInfoVec)[ThisTraceIndex].vertex[0] + BeamXPos,(*TraceInfoVec)[ThisTraceIndex].vertex[1] + BeamYPos, TargetLongPos);
	}else{	//can only assume target center as reaction vertex
	    AssumedVertexVec.SetXYZ(BeamXPos,BeamYPos, TargetLongPos);
	}
	
	//apply offset to ion exit velocity if it was measured, otherwise use fixed value
	if(mReader->GetBetaMeasured()) ExitBetaSmeared+= ExitVelOffset;
	else ExitBetaSmeared = mReader->GetBetaFixedVal();
	
// 	if(ExitVelDopplerCorr){
		if(mReader->GetIonDirMeasured()){
		      if(stopped){
			//if particle was stopped, the exit direction doesn't make sense. Use the direction after the reaction instead. 
			//(Can be measured via kinematics of reaction partner)
			ExitVelVector.SetXYZ(ExitBetaSmeared*InitialDirVec.X(),
					ExitBetaSmeared*InitialDirVec.Y(),
					ExitBetaSmeared*InitialDirVec.Z());
		      }else{
			  ExitVelVector.SetXYZ(ExitBetaSmeared*sin(ExitTheta*PI)*cos(ExitPhi*PI),
					ExitBetaSmeared*sin(ExitTheta*PI)*sin(ExitPhi*PI),
					ExitBetaSmeared*cos(ExitTheta*PI));
		      }
		}else ExitVelVector.SetXYZ(0, 0, ExitBetaSmeared);
// 	}
	
	//loop over polar angle bins
	for(int t=0; t<theta_bins; t++){
		
		//loop over integration mesh points
		for(unsigned int p=0; p<DetPosVec[t].size(); p++){
			
		  /// ///////////////////////////////////
		  /// weight for angle phi between particle and gamma
		  
		  IonVec.SetXYZ((*velXVecPointer)[0],(*velYVecPointer)[0], (*velZVecPointer)[0]); 
		  pgPhi = (IonVec.Phi() - DetPosVec[t][p].Phi())/PI;
		  if(pgPhi<-180.) pgPhi+=360.;
		  if(pgPhi>180.) pgPhi-=360.;
		  
// 		  cout << "pgPHI=" << (DetPosVec[t][p].Phi() - IonVec.Phi())*180./M_PI << endl;
		  
		  /// ///////////////////////////////////
		  
			//memorise the reaction-point
 			IonPosition.SetXYZ((*TraceInfoVec)[ThisTraceIndex].vertex[0] + BeamXPos,(*TraceInfoVec)[ThisTraceIndex].vertex[1] + BeamYPos,(*TraceInfoVec)[ThisTraceIndex].vertex[2] + TargetLongPos);
			
			//loop over ion trace points
			for (unsigned int i = 0; i < velXVecPointer->size(); i++) {
			  
			//      projection: vector v times unit vector in direction theta_p, phi_p
			//      integrate over solid angle (azimuth angle) covered by the gamma detector for this polar angle
			//      numerical integration in dPhi=mReader->GetGammaGridSpacing() steps
			
				//ion velocity vector
				IonVec.SetXYZ((*velXVecPointer)[i],(*velYVecPointer)[i], (*velZVecPointer)[i]); 
				
				//relativistic gamma factor
				relGamma = 1./sqrt(1.-((*velBetaVecPointer)[i]*(*velBetaVecPointer)[i]));
				
				//forward-integrate the position of the ion
				IonPosition = IonPosition+tRes*relGamma*cTimesPS*IonVec;
				
				//randomly sample polar angle of the detector position vector within the theta bin range
				//this is the MEASURED detection position
				DetPosVecCopy=DetPosVec[t][p];
				DetPosVecCopy.SetTheta(RandomSinus(fManager3D->GetThetaLowEdge(t), fManager3D->GetThetaHighEdge(t)));
				
				//detector position smeared with detector position resolution
				//this is the REAL detection position / first interaction point (depth is neglected)
 				DetPosVecCopySmeared.SetXYZ(DetPosVecCopy.X()+GetGaussRND(mReader->GetPosRes()),DetPosVecCopy.Y()+GetGaussRND(mReader->GetPosRes()),DetPosVecCopy.Z()+GetGaussRND(mReader->GetPosRes()));
				
				//the current theta-bin:
				ThisThetaBin = t;
				
				//Doppler-correction?
				if(ExitVelDopplerCorr){
					//MEASURED / ASSUMED vector from the ion to the detector element = gamma direction vector
					AssumedDetPosIonVec=DetPosVecCopy-DeExcitationPoint;
					//exit velocity vector projected on the gamma direction vector 
					projExitVel=ExitVelVector*AssumedDetPosIonVec.Unit(); 
					//resulting factor for Doppler-Correction
					DopplerCorrFactor=sqrt(1.-(ExitBetaSmeared*ExitBetaSmeared))/(1.-projExitVel); 
				}
				
				//REAL vector from the ion to the detector element
				DetPosIonVec = DetPosVecCopySmeared-IonPosition;
				
				//projection of the ion velocity vector on the vector to the detector element
				projVel = IonVec*DetPosIonVec.Unit();
				
				//the resulting Doppler shift in Energy: E'/E = shift
				shift = 1./(relGamma*(1.-projVel));
				
				//The bin in the projected stopping matrix correxponding to the calculated Doppler-Shift
				//if Doppler-Corrected: apply correction factor calculated for the exit velocity
				shiftBin = mReader->GetShiftBin((shift/DopplerCorrFactor)-1.);
				
				
				if(shiftBin<0){
				  cout << "WARNING: calculated Doppler-shift exceeds range of projection matrices! Check your projection options." << endl;
				  continue;
				}
				
				//the resulting relativistic transformation factor for the solid angle (it's just the square of the relative Doppler shift!)
				shift2 = shift*shift;
				
				//position-dependent geometric correction factor for the detector solid angle
				OmegaFactor = OmegaCorr(IonPosition,DetPosVecCopySmeared,DetPosIonVec);
				
				//factor for particle-gamma azimuth angular distribution as function of the gamma-ray emission direction in the RN rest-frame
				pgPhiWeight = GetPhiNorm(DetPosIonVec,IonVec, pgPhi);
				
				//remember the solid angle added above (but without corrections) for normalization purposes
				ThreadProjections[t].tsum[i]++;
				//valid bin?
				if(ThisThetaBin<0) continue;
				
				//make a contribution to the projected stopping matrix with the magnitude of the (relative) solid angle element of the detector seen by the ion
				/// pgPhi-weigthed!
				ThreadProjections[ThisThetaBin].dat[i][shiftBin].N+=shift2*OmegaFactor*pgPhiWeight;
				
				//sample value of the 2nd and 4th Legendre polynomes ONLY IF this job projects the PhiComp=0 - component
				if(PhiComp==0){
				    ThreadLegendrePolynomeHist[ThisThetaBin][i].P2+=GetP2(DetPosIonVec,IonVec);
				    ThreadLegendrePolynomeHist[ThisThetaBin][i].P4+=GetP4(DetPosIonVec,IonVec);
				}
			}
			
			if(stopped){	//ion is stopped in the target
				//fill up the trace until to the maximum time in the histograms
				for(int i=velXVecPointer->size(); i<time_bins+ExtTime_bins; i++){
					//randomly sample polar angle of the detector position vector within the theta bin range
					//this is the MEASURED detection position
					DetPosVecCopy=DetPosVec[t][p];
					DetPosVecCopy.SetTheta(RandomSinus(fManager3D->GetThetaLowEdge(t), fManager3D->GetThetaHighEdge(t)));
					
					//detector position smeared with detector position resolution
					//this is the REAL detection position / first interaction point (depth is neglected)
					DetPosVecCopySmeared.SetXYZ(DetPosVecCopy.X()+GetGaussRND(mReader->GetPosRes()),DetPosVecCopy.Y()+GetGaussRND(mReader->GetPosRes()),DetPosVecCopy.Z()+GetGaussRND(mReader->GetPosRes()));
					
					//the current theta-bin:
					ThisThetaBin = t;
					
					//Doppler-correction?
					if(ExitVelDopplerCorr){
						//MEASURED / ASSUMED vector from the ion to the detector element = gamma direction vector
						AssumedDetPosIonVec=DetPosVecCopy-DeExcitationPoint;
						//exit velocity vector projected on the gamma direction vector 
						projExitVel=ExitVelVector*AssumedDetPosIonVec.Unit(); 
						//resulting factor for Doppler-Correction
						DopplerCorrFactor=sqrt(1.-(ExitBetaSmeared*ExitBetaSmeared))/(1.-projExitVel); 
						//the corresponding shift-bin
						shiftBin=mReader->GetShiftBin((1./DopplerCorrFactor)-1.); //beta=0->shift=1
					}else shiftBin=zeroShiftBin;
					
					//REAL vector from the ion to the detector element
					DetPosIonVec = DetPosVecCopySmeared-IonPosition;
				  
					//position-dependent geometric correction factor for the detector solid angle
					//IonPosition is unchanged -> Ion at rest
					OmegaFactor = OmegaCorr(IonPosition,DetPosVecCopySmeared,DetPosIonVec);
				
					//factor for particle-gamma azimuth angular distribution as function of the gamma-ray emission direction in the RN rest-frame
					pgPhiWeight = GetPhiNorm(DetPosIonVec,zeroVec, pgPhi);
					
					//remember the solid angle added above (but without corrections) for normalization purposes
					ThreadProjections[t].tsum[i]++;
					//valid bin?
					if(ThisThetaBin<0) continue;
					
					//make a contribution to the projected stopping matrix with the magnitude of the (relative) solid angle element of the detector seen by the ion
					//shift2 is 1 because beta=0
					/// pgPhi-weigthed!
					ThreadProjections[ThisThetaBin].dat[i][shiftBin].N+=OmegaFactor*pgPhiWeight;
					
					//sample value of the 2nd and 4th Legendre polynomes ONLY IF this job projects the PhiComp=0 - component
					if(PhiComp==0){
					  ThreadLegendrePolynomeHist[ThisThetaBin][i].P2+=GetP2(DetPosIonVec,zeroVec);
					  ThreadLegendrePolynomeHist[ThisThetaBin][i].P4+=GetP4(DetPosIonVec,zeroVec);
					}
				}
			}
			else if(escaped){	//ion escaped from the target
				IonVec.SetXYZ(ExitBeta*sin(ExitTheta*PI)*cos(ExitPhi*PI),
					      ExitBeta*sin(ExitTheta*PI)*sin(ExitPhi*PI),
					      ExitBeta*cos(ExitTheta*PI));
				
				//relativistic gamma factor
				relGamma = 1./sqrt(1.-(ExitBeta*ExitBeta));      
				
				// Ion position when it leaves the target
				IonPosition=ExitPoint;
								
				//trace escaped ion until every ion escaped from the target or is stopped
				if(int(velXVecPointer->size()) < time_bins){
					
					// Path traveled by the ion per time step after it left the target
					MotionStepAfterTarget=tRes*relGamma*cTimesPS*IonVec;
					
					for(int i=velXVecPointer->size(); i<time_bins; i++){
					  
						//current time: time=i*tRes [ps] = (i-velXVecPointer->size())*tRes [ps] after the ion left the target
						//uniform motion after last particle left the target
						//forward-integrate the position of the ion 
						IonPosition=IonPosition+MotionStepAfterTarget;
						
						//randomly sample polar angle of the detector position vector within the theta bin range
						//this is the MEASURED detection position
						DetPosVecCopy=DetPosVec[t][p];
						DetPosVecCopy.SetTheta(RandomSinus(fManager3D->GetThetaLowEdge(t), fManager3D->GetThetaHighEdge(t)));
						
						//detector position smeared with detector position resolution
						//this is the REAL detection position / first interaction point (depth is neglected)
						DetPosVecCopySmeared.SetXYZ(DetPosVecCopy.X()+GetGaussRND(mReader->GetPosRes()),DetPosVecCopy.Y()+GetGaussRND(mReader->GetPosRes()),DetPosVecCopy.Z()+GetGaussRND(mReader->GetPosRes()));
						
						//the current theta-bin:
						ThisThetaBin = t;
						
						//Doppler-correction?
						if(ExitVelDopplerCorr){
							//MEASURED / ASSUMED vector from the ion to the detector element = gamma direction vector
							AssumedDetPosIonVec=DetPosVecCopy-DeExcitationPoint;
							//exit velocity vector projected on the gamma direction vector 
							projExitVel=ExitVelVector*AssumedDetPosIonVec.Unit(); 
							//resulting factor for Doppler-Correction
							DopplerCorrFactor=sqrt(1.-(ExitBetaSmeared*ExitBetaSmeared))/(1.-projExitVel); 
						}
				
						//REAL vector from the ion to the detector element
						DetPosIonVec = DetPosVecCopySmeared-IonPosition;
						
						//the ion velocity projection on the detection position
						projVel = DetPosIonVec.Unit()*IonVec;  
						
						//the resulting Doppler shift in Energy: E'/E = shift
						shift=1./(relGamma*(1.-projVel));
						
						//The bin in the projected stopping matrix correxponding to the calculated Doppler-Shift
						//if Doppler-Corrected: apply correction factor calculated for the exit velocity
						shiftBin=mReader->GetShiftBin((shift/DopplerCorrFactor)-1.);
						
						//the resulting relativistic transformation factor for the solid angle (it's just the square of the relative Doppler shift!)
						shift2 = shift*shift;
						
						//position-dependent geometric correction factor for the detector solid angle
						OmegaFactor = OmegaCorr(IonPosition,DetPosVecCopy,DetPosIonVec);
						
						//factor for particle-gamma azimuth angular distribution as function of the gamma-ray emission direction in the RN rest-frame
						pgPhiWeight = GetPhiNorm(DetPosIonVec,IonVec, pgPhi);
					
						//remember the solid angle added above (but without corrections) for normalization purposes
						ThreadProjections[t].tsum[i]++;
// 						ThreadProjections[ThisThetaBin].tsum[i]++;
						
						//valid bin?
						if(ThisThetaBin<0) continue;
						
						//make a contribution to the projected stopping matrix with the magnitude of the (relative) solid angle element of the detector seen by the ion
						/// pgPhi-weigthed!
						ThreadProjections[ThisThetaBin].dat[i][shiftBin].N+=shift2*OmegaFactor*pgPhiWeight;
					  
						//sample value of the 2nd and 4th Legendre polynomes ONLY IF this job projects the PhiComp=0 - component
						if(PhiComp==0){
						    ThreadLegendrePolynomeHist[ThisThetaBin][i].P2+=GetP2(DetPosIonVec,IonVec);
						    ThreadLegendrePolynomeHist[ThisThetaBin][i].P4+=GetP4(DetPosIonVec,IonVec);
						}
					}
				}
				
				// Path traveled by the ion per time step after it left the target (size of timestep changed)
				MotionStepAfterTarget=ExtTRes*relGamma*cTimesPS*IonVec;
				
				//trace escaped ion in the user-defined additional time-bins
				for(int j=0; j<ExtTime_bins; j++){
					//current time: time=j*ExtTRes   
					//uniform motion after last particle left the target
					//forward-integrate the position of the ion 
					IonPosition=IonPosition+MotionStepAfterTarget;
					
					//randomly sample polar angle of the detector position vector within the theta bin range
					//this is the MEASURED detection position
					DetPosVecCopy=DetPosVec[t][p];
					DetPosVecCopy.SetTheta(RandomSinus(fManager3D->GetThetaLowEdge(t), fManager3D->GetThetaHighEdge(t)));
						
					//detector position smeared with detector position resolution
					//this is the REAL detection position / first interaction point (depth is neglected)
					DetPosVecCopySmeared.SetXYZ(DetPosVecCopy.X()+GetGaussRND(mReader->GetPosRes()),DetPosVecCopy.Y()+GetGaussRND(mReader->GetPosRes()),DetPosVecCopy.Z()+GetGaussRND(mReader->GetPosRes()));
					
					//the current theta-bin:
					ThisThetaBin = t;
					
					//Doppler-correction?
					if(ExitVelDopplerCorr){
						//MEASURED / ASSUMED vector from the ion to the detector element = gamma direction vector
						AssumedDetPosIonVec=DetPosVecCopy-DeExcitationPoint;
						//exit velocity vector projected on the gamma direction vector 
						projExitVel=ExitVelVector*AssumedDetPosIonVec.Unit(); 
						//resulting factor for Doppler-Correction
						DopplerCorrFactor=sqrt(1.-(ExitBetaSmeared*ExitBetaSmeared))/(1.-projExitVel); 
					}
					
					//REAL vector from the ion to the detector element
					DetPosIonVec = DetPosVecCopySmeared-IonPosition;
					
					//the ion velocity projection on the detection position
					projVel = DetPosIonVec.Unit()*IonVec;  
					
					//the resultion Doppler shift in Energy: E'/E = shift
					shift=1./(relGamma*(1.-projVel));
					
					//The bin in the projected stopping matrix correxponding to the calculated Doppler-Shift
					//if Doppler-Corrected: apply correction factor calculated for the exit velocity
					shiftBin=mReader->GetShiftBin((shift/DopplerCorrFactor)-1.);
					
					//the resulting relativistic transformation factor for the solid angle (it's just the square of the relative Doppler shift!)
					shift2 = shift*shift;
					
					//position-dependent geometric correction factor for the detector solid angle
					OmegaFactor = OmegaCorr(IonPosition,DetPosVecCopySmeared,DetPosIonVec);
						
					//factor for particle-gamma azimuth angular distribution as function of the gamma-ray emission direction in the RN rest-frame
					pgPhiWeight = GetPhiNorm(DetPosIonVec,IonVec, pgPhi);
					
					//remember the solid angle added above (but without corrections) for normalization purposes
					ThreadProjections[t].tsum[j+time_bins]++;  
					
					//valid bin?
					if(ThisThetaBin<0) continue;
					//make a contribution to the projected stopping matrix with the magnitude of the (relative) solid angle element of the detector seen by the ion
					/// pgPhi-weigthed!
					ThreadProjections[ThisThetaBin].dat[j+time_bins][shiftBin].N+=shift2*OmegaFactor*pgPhiWeight;
					
					//sample value of the 2nd and 4th Legendre polynomes ONLY IF this job projects the PhiComp=0 - component
					if(PhiComp==0){
						ThreadLegendrePolynomeHist[ThisThetaBin][j+time_bins].P2+=GetP2(DetPosIonVec,IonVec);
						ThreadLegendrePolynomeHist[ThisThetaBin][j+time_bins].P4+=GetP4(DetPosIonVec,IonVec);
					}
				}
			}
		}
		if(thisProjectJob->cancel) break;
	}
	
	//Increment Progress Bar and check if user wants to cancel the projection
	thisProjectJob->pr->IncrementCounter(PhiComp);
	if(thisProjectJob->cancel) break;
    }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....
                  
void ProjTask::DoAllProjectionsCylinder(vector<Int_t> *IndexVec){
  
    Double_t theta_bins=fManager3D->GetThetaBins();
    
    //variables used for the integration mesh
    Double_t dx=mReader->GetGammaGridSpacing(); 		//mesh width in x-Direction [mm]
    Double_t dy_original=mReader->GetGammaGridSpacing(); 	//mesh width in y-Direction [mm]
    Double_t rad;				//radius of the detector
    Double_t dist;				//distance of the detector from the target position
    Double_t phi_center;			//distance of the detector from the target position
    Double_t av_y;				//Y Distance of an integration meshpoint from the detector center

    TVector3 CenterPos = TVector3(1,0,0);       //vector to position of the detector's center
    vector<vector<TVector3> > CenterPosVec;	//vector with all position of the detector centers
    vector<TVector3> OneAngleCenterPosVec;	//vector with all position of the detector centers, for one angle bin (one entry per detector)
    TVector3 CenterPosUnit = TVector3(1,0,0);   //unit vector pointing to position of the detector's center
    TVector3 ThisPos = TVector3(1,0,0);         //vector to the center of an integration meshpoint (rectangle)
    
    vector<vector<vector<TVector3> > > MeshPointVecReal; //vector of vectors to all meshpoints (NO UNIT VECTOR!)
						//  indices: MeshPointVecReal[angle-bin][detector-number][meshpoint-number]
    vector<TVector3> OneDetMeshPointVecReal; 	//MeshPointVecReal for one angle bin
    vector<vector<TVector3> > OneAngleMeshPointVecReal; //MeshPointVecReal for one detector
    vector<vector<vector<Double_t> > > SolidAngleVec;//std::vector of the correspondig solid angles of the meshpoints given in MeshPointVec
						//  indices: SolidAngleVec[angle-bin][detector-number][meshpoint-number]
    vector<Double_t> OneDetSolidAngleVec;	//SolidAngleVec for one detector
    vector<vector<Double_t> > OneAngleSolidAngleVec;	//SolidAngleVec for one angle bin
    vector<Double_t> av_x;    			//average x value in the different "slices". First in Range {0,1} as the stuff like area 
						//etc. is calculated for a circle with unit radius and then scaled to the actual radius
    vector<Double_t> b;          		//max X value for the different x-stripes
    vector<Double_t> OmegaRed; 			//Solid Angle covered by the different x-slices for a UNIT CIRCLE
    vector<Double_t> OneOmega; 			//Solid Angle coverd by one integration meshpoint / rectangle for the different x-slices
    vector<Double_t> dy;			//stepsize in y for the integration rectangles at the different x-slices
    vector<Int_t> n_y;          		//number of y intersections for the different x-slices
    vector<Double_t> Ymax;			//half height of the different x-slices
    
    Int_t n_x;					//number of divisions of the detector surface in x-direction
    Int_t n_x_half;
    Double_t alpha;				//useful constant for calculations
    Double_t Omega_sum;				//summed solid angle for the slices calculated so far
    Double_t Omega_det;				//solid angle covered by the whole detector
    
    //variables used for the projection    
    TVector3 IonVec;                            //Velocity vector of excited ion
    TVector3 IonPosition;			//Vector with the position of the ion 
    Double_t projVel;				//Ion velocity projected on the detector position
    Double_t relGamma;				//relativistic gamma factor 1/sqrt(1-beta²)
    Double_t shift;				//the corresponding relative Doppler-Shift E'/E=shift
    Double_t shift2;				//its square = factor for transforming the detector solid angle
    int shiftBin;				//bin-number in the projected matrix corresponding to the calculated Doppler shift
    Int_t zeroShiftBin=mReader->GetShiftBin(0.);		//bin-number corresponding to zero Doppler-shift
    TVector3 MeshPointIonVec;			//vector from ion position to meshpoint
    Double_t OmegaFactor=1;			//geometric transformation of the detector solid angle element (depends on the viewpoint)
    TVector3 MotionStepAfterTarget;		//Vector discribes uniform motion per time step after particle left the target
    Double_t DopplerCorrFactor=1;		//Factor for Doppler correction
    Double_t projExitVel;			//projected ion exit velocity used for Doppler correction		
    Bool_t stopped, escaped;			//flag whether the ion was stopped in the target or not
    Double_t ExitBeta;				//Velocity with which the ion leaves the target
    Double_t ExitBetaSmeared;			//Velocity with which the ion leaves the target plus gaussian uncertainty
    Double_t ExitTheta;				//polar angle under which the ion leaves the target
    Double_t ExitPhi;				//azimuth angle under which the ion leaves the target
    TVector3 ExitPoint;				//geometric point where the ion leaves the target
    TVector3 DeExcitationPoint;			//geometric point assumed as de-excitation location for Doppler-Correction
    TVector3 ExitVelVector;			//velocity vector with which the ion leaves the target
    TVector3 AssumedDetPosIonVec;		//Vector from ion position when it leaves the target to the detector as assumed for the Doppler-Correction
    TVector3 zeroVec = TVector3(0,0,0);		//a 'null-vector'
    
    Double_t pgPhi;				//azimuth angle between particle and Gamma (== phi(particle) - phi(Gamma))
    Double_t pgPhiWeight=0;			//value of particle-gamma angular correlation for azimuth angle pgPhi
    
    vector<Double_t> DummyVecDouble;
    vector<TVector3> DummyVecTVector3;
    
    vector<vector<Double_t> > DummyVecVecDouble;
    vector<vector<TVector3> > DummyVecVecTVector3;
    
    /// Caluculate the positions and solid angles of the integration mesh points
    /// loop theta-bins
    for(int th=0; th<theta_bins; th++){
	
	//set center of detector theta angle - obviously same for all in the same theta bin
	CenterPosUnit.SetTheta(fManager3D->GetTheta(th)*PI);
	
	OneAngleMeshPointVecReal.clear();
	OneAngleSolidAngleVec.clear();
	OneAngleCenterPosVec.clear();

	/// loop gamma detectors
	for(int det=0; det<max(1, int((*(mReader->GetGammaSolidInfoAdd()))[th].size()/3)); det++){  //3 parameters per detector -> increment by 3
	    //The circular detector is divided in to CARTESIAN rectangles with size dx*dy. For this cartesion coordinate system, the x-axis corresponds to 
	    //to the polar angle direction at the center of the detector, the y direction to the azimuth angle direction
	    //The ThreadProjections is performed to the center of each of the cartesian rectangles, their contribution to the projected stopping matrix
	    //is weighted by the SOLID ANGLE covered by that rectangle.
	    
	    
	    OneDetMeshPointVecReal.clear();	    
	    OneDetSolidAngleVec.clear();

	    if((*(mReader->GetGammaSolidInfoAdd()))[th].size()>0){
	      rad=(*(mReader->GetGammaSolidInfoAdd()))[th][3*det];
	      dist=(*(mReader->GetGammaSolidInfoAdd()))[th][3*det+1];
	      phi_center=(*(mReader->GetGammaSolidInfoAdd()))[th][3*det+2];
	    }else{  //standart detector
	      rad=40.;
	      dist=150.;
	      phi_center=0.;
	    }
	    	    
	    //set center of detector phi angle
	    CenterPosUnit.SetPhi(phi_center*PI);  
	    
	    //vector pointing to the center of the detector front
	    CenterPos = CenterPosUnit*dist;  
	    //remember it
	    OneAngleCenterPosVec.push_back(CenterPos);
	    
	    //constants
	    dx=mReader->GetGammaGridSpacing();		//re-set spacial resolution in x
	    n_x=int((2*rad)/dx + 0.5);		//number of divisions of the detector surface in x-direction
	    if(n_x < (2*rad)/dx) n_x+=1;	//round up
	    if(n_x%2) n_x+=1;			//make even
	    n_x_half=n_x/2;
	    alpha=2./n_x;          //useful constant for calculations
	    //re-define dx to make everything match:
	    dx=rad/n_x_half;
	    
	    Omega_sum=0;                   		//summed solid angle for the slices calculated so far
	    Omega_det=(1-cos(atan(rad/dist)));     	//solid angle covered by the whole detector
	    
	    av_x.clear();
	    b.clear();
	    Ymax.clear();
	    n_y.clear();
	    dy.clear();
	    OmegaRed.clear();
	    OneOmega.clear();
	    
	    for(int i=0; i<n_x_half; i++){ // calculate constants for a half circle divided by y=0 - it's the same for the other side
		av_x.push_back((0.5+i)*alpha);
		b.push_back((1+i)*alpha);  //max X value for x-stripe i
		Ymax.push_back(rad*sqrt(1-(av_x[i]*av_x[i])));
		n_y.push_back(int(2*Ymax[i]/dy_original));
		if(n_y.back()<2*Ymax.back()/dy_original) n_y.back()+=1; //round up
		
		//redefine dy
		dy.push_back((2*Ymax.back())/n_y.back());
		
		//area calculation: I need the integral of the function y(x)=2*sqrt(1-x²) from (b[i]-(2/n_x)) to b[i]
		// to improve the speed, I integrate from 0 to b[i], in the previus step I calculated from 0 to (b[i]-(2/n_x)), 
		// so I just have to substract that
		OmegaRed.push_back(2*(b[i]*sqrt(1-(b[i]*b[i])) + asin(b[i])) - Omega_sum);
		Omega_sum +=OmegaRed.back();
		
		//divide that solid angle by number of y intersection and scale it to the "real" detector solid angle
		OneOmega.push_back(Omega_det*OmegaRed[i]/(n_y[i]));
		
		//until here, av_x was for a cirlce with unit radius. now change to circle with radius "rad"
		av_x.back()*=rad;
	    }
	    
	    ///first half of the detector: going from center to the positive polar angle direction = raising in X    
	    for(int xstep=0; xstep<n_x_half; xstep++){ 
		av_y=(-1.)*Ymax[xstep]-(0.5*dy[xstep]);  
		for(int ystep=0; ystep<n_y[xstep]; ystep++){
		      av_y+=dy[xstep];
		      
		      //Vector with the center position of the current integration meshpoint / rectangle
		      ThisPos.SetXYZ(av_x[xstep], av_y, 0);
		      ThisPos.RotateUz(CenterPosUnit);
		      ThisPos +=CenterPos;
		      //scale it to magnitude 1
		      // now this is the unit vector to the surface element of the detector - that's the direction I want to project on
		      OneDetMeshPointVecReal.push_back(ThisPos);
		      OneDetSolidAngleVec.push_back(OneOmega[xstep]);
		}      
	    }
	    ///second half of the detector: going from center to the negative polar angle direction = descending in X    
	    for(int xstep=0; xstep<n_x_half; xstep++){
		//reverse x direction
		av_x[xstep]*=(-1);
		
		av_y=(-1.)*Ymax[xstep]-(0.5*dy[xstep]);     
		for(int ystep=0; ystep<n_y[xstep]; ystep++){
		      av_y+=dy[xstep];
		      
		      //Vector with the center position of the current integration meshpoint / rectangle
		      ThisPos.SetXYZ(av_x[xstep], av_y, 0);
		      ThisPos.RotateUz(CenterPosUnit);
		      ThisPos +=CenterPos;
		      //scale it to magnitude 1
		      // -> now this is the unit vector to the surface element of the detector - that's the direction I want to project on
		      OneDetMeshPointVecReal.push_back(ThisPos);
		      OneDetSolidAngleVec.push_back(OneOmega[xstep]);
		}       
	    }
	    OneAngleMeshPointVecReal.push_back(OneDetMeshPointVecReal);
	    OneAngleSolidAngleVec.push_back(OneDetSolidAngleVec);
	    
        }
        MeshPointVecReal.push_back(OneAngleMeshPointVecReal);
	SolidAngleVec.push_back(OneAngleSolidAngleVec);
	CenterPosVec.push_back(OneAngleCenterPosVec);
    }
        
    av_x.clear();
    b.clear();
    Ymax.clear();
    n_y.clear();
    dy.clear();
    OmegaRed.clear();
    OneOmega.clear();
    
    ///load trace tree (mutex-protected)
    thisProjectJob->mtx_file->lock(); /// can only be excecuted by one thread at a time
	f_file = new TFile(SessionHandler::getInstance()->GetSInfoPointer()->stop_file);
	t_trace = (TTree*)f_file->Get("TraceTree");
	
	// Set branch addresses and branch pointers
	t_trace->SetMakeClass(1);
	
	vector<Float_t> dummyVecX, dummyVecY, dummyVecZ, dummyVecBeta;
	velXVecPointer=&dummyVecX;
	velYVecPointer=&dummyVecY;
	velZVecPointer=&dummyVecZ;
	velBetaVecPointer=&dummyVecBeta;
	
	t_trace->SetBranchAddress("Velocity X", &velXVecPointer, &b_vXtree);
	t_trace->SetBranchAddress("Velocity Y", &velYVecPointer, &b_vYtree);
	t_trace->SetBranchAddress("Velocity Z", &velZVecPointer, &b_vZtree);
	t_trace->SetBranchAddress("Velocity Beta", &velBetaVecPointer, &b_vBtree);
    
    thisProjectJob->mtx_file->unlock(); /// end of mutex
    
    Int_t ThisTraceIndex;
    
    //loop over ion traces selected for the different conditions on target-like recoils    
    for(unsigned int trace=0; trace<(*IndexVec).size(); trace++){
        
	ThisTraceIndex=(*IndexVec)[trace];
	b_vXtree->GetEntry(ThisTraceIndex);
	b_vYtree->GetEntry(ThisTraceIndex);
	b_vZtree->GetEntry(ThisTraceIndex);
	b_vBtree->GetEntry(ThisTraceIndex);
	
	if(TrackBeamLike){
		stopped=(*TraceInfoVec)[ThisTraceIndex].bLikeStopped;
		escaped=(*TraceInfoVec)[ThisTraceIndex].bLikeEscaped;
		ExitBeta=(*TraceInfoVec)[ThisTraceIndex].ExitBbeta;
		ExitBetaSmeared = (*TraceInfoVec)[ThisTraceIndex].ExitBbeta + GetGaussRND((*TraceInfoVec)[ThisTraceIndex].ExitBbeta*ExitVelError/100.);
		ExitTheta=(*TraceInfoVec)[ThisTraceIndex].ExitBtheta;
		ExitPhi=(*TraceInfoVec)[ThisTraceIndex].ExitBphi;
		ExitPoint.SetXYZ((*TraceInfoVec)[ThisTraceIndex].ExitBpoint[0] + BeamXPos,(*TraceInfoVec)[ThisTraceIndex].ExitBpoint[1] + BeamYPos,(*TraceInfoVec)[ThisTraceIndex].ExitBpoint[2] + TargetLongPos);
		if(mReader->GetVertexKnown()){	//lateral ion position was measured in the experiment
		    DeExcitationPoint.SetXYZ((*TraceInfoVec)[ThisTraceIndex].ExitBpoint[0] + BeamXPos,(*TraceInfoVec)[ThisTraceIndex].ExitBpoint[1] + BeamYPos, DeExcPositionOffset + TargetLongPos);
		}else{
		    DeExcitationPoint.SetXYZ(BeamXPos,BeamYPos, DeExcPositionOffset + TargetLongPos);
		}
	}else{
		stopped=(*TraceInfoVec)[ThisTraceIndex].tLikeStopped;
		escaped=(*TraceInfoVec)[ThisTraceIndex].tLikeEscaped;
		ExitBeta=(*TraceInfoVec)[ThisTraceIndex].ExitTbeta;
		ExitBetaSmeared = (*TraceInfoVec)[ThisTraceIndex].ExitTbeta + GetGaussRND((*TraceInfoVec)[ThisTraceIndex].ExitTbeta*ExitVelError/100.);
		ExitTheta=(*TraceInfoVec)[ThisTraceIndex].ExitTtheta;
		ExitPhi=(*TraceInfoVec)[ThisTraceIndex].ExitTphi;
		ExitPoint.SetXYZ((*TraceInfoVec)[ThisTraceIndex].ExitTpoint[0] + BeamXPos,(*TraceInfoVec)[ThisTraceIndex].ExitTpoint[1] + BeamYPos,(*TraceInfoVec)[ThisTraceIndex].ExitTpoint[2] + TargetLongPos);
		if(mReader->GetVertexKnown()){	//lateral ion position was measured in the experiment
		    DeExcitationPoint.SetXYZ((*TraceInfoVec)[ThisTraceIndex].ExitTpoint[0] + BeamXPos,(*TraceInfoVec)[ThisTraceIndex].ExitTpoint[1] + BeamYPos, DeExcPositionOffset + TargetLongPos);
		}else{
		    DeExcitationPoint.SetXYZ(BeamXPos,BeamYPos, DeExcPositionOffset + TargetLongPos);
		}
	}
	
	//apply offset to ion exit velocity if it was measured, otherwise use fixed value
	if(mReader->GetBetaMeasured()) ExitBetaSmeared+= ExitVelOffset;
	else ExitBetaSmeared = mReader->GetBetaFixedVal();
	
	
	if(ExitVelDopplerCorr){
		if(mReader->GetIonDirMeasured()){
		      if(stopped){
			//if particle was stopped, the exit direction doesn't make sense. Use the direction after the reaction instead. 
			//(Can be measured via kinematics of reaction partner)
			
			//velocity vector directly after the reacion
			TVector3 InitialDirVec;
			InitialDirVec.SetXYZ((*velXVecPointer)[0],(*velYVecPointer)[0], (*velZVecPointer)[0]);
			InitialDirVec=InitialDirVec.Unit();
			
// 			ExitVelVector.SetXYZ((*velXVecPointer)[0],(*velYVecPointer)[0], (*velZVecPointer)[0]);
// 			ExitVelVector = ExitVelVector.Unit();
// 			ExitVelVector *= ExitBetaSmeared;
			
			ExitVelVector.SetXYZ(ExitBetaSmeared*InitialDirVec.X(),
					ExitBetaSmeared*InitialDirVec.Y(),
					ExitBetaSmeared*InitialDirVec.Z());
		      }else{
			  ExitVelVector.SetXYZ(ExitBetaSmeared*sin(ExitTheta*PI)*cos(ExitPhi*PI),
					ExitBetaSmeared*sin(ExitTheta*PI)*sin(ExitPhi*PI),
					ExitBetaSmeared*cos(ExitTheta*PI));
		      }
		}else ExitVelVector.SetXYZ(0, 0, ExitBetaSmeared);
	}
	
	//loop over polar angle bins
	for(int t=0; t<theta_bins; t++){
		
		//loop over detectors
		for(int d=0; d<max(1, int((*(mReader->GetGammaSolidInfoAdd()))[t].size()/3)); d++){  //3 parameters per detector -> increment by 3
		
			//no position sensitivity:
			//Doppler-correction assumes that gamma is registered at center of the detector
			if(ExitVelDopplerCorr==true){			  
				AssumedDetPosIonVec=CenterPosVec[t][d]-DeExcitationPoint;
				projExitVel=ExitVelVector*AssumedDetPosIonVec.Unit(); 
				DopplerCorrFactor=sqrt(1.-(ExitBetaSmeared*ExitBetaSmeared))/(1.-projExitVel); 
			}
		
			//loop over integration mesh points
			for(unsigned int p=0; p<MeshPointVecReal[t][d].size(); p++){
				
				/// ///////////////////////////////////
				/// weight for angle phi between particle and gamma
				
				IonVec.SetXYZ((*velXVecPointer)[0],(*velYVecPointer)[0], (*velZVecPointer)[0]); 
				pgPhi = (IonVec.Phi() - MeshPointVecReal[t][d][p].Phi())/PI;
				if(pgPhi<-180.) pgPhi+=360.;
				if(pgPhi>180.) pgPhi-=360.;
				
				/// ///////////////////////////////////
			 
				//first ion position is the reaction vertex
				IonPosition.SetXYZ((*TraceInfoVec)[ThisTraceIndex].vertex[0] + BeamXPos,(*TraceInfoVec)[ThisTraceIndex].vertex[1] + BeamYPos,(*TraceInfoVec)[ThisTraceIndex].vertex[2] + TargetLongPos);
			
				//use blurred MeshPointVec here if detector is position sensitive
				/*
				if(ExitVelDopplerCorr==true){			  
					AssumedDetPosIonVec=MeshPointVecReal[t][d][p]-DeExcitationPoint;
					projExitVel=ExitVelVector*AssumedDetPosIonVec.Unit(); 
					DopplerCorrFactor=sqrt(1.-(ExitBetaSmeared*ExitBetaSmeared))/(1.-projExitVel); 
				}*/

				//loop over ion trace points
				for (unsigned int i = 0; i < velXVecPointer->size(); i++) {
				//      ThreadProjections: vector v times unit vector in direction theta_p, phi_p
				//      integrate over solid angle (azimuth angle) covered by the gamma detector for this polar angle
				//      numerical integration in dPhi=mReader->GetGammaGridSpacing() steps
					
					//Velocity Vector
					IonVec.SetXYZ((*velXVecPointer)[i],(*velYVecPointer)[i], (*velZVecPointer)[i]); 
					
					//relativistic gamma factor
					relGamma = 1./sqrt(1.-((*velBetaVecPointer)[i]*(*velBetaVecPointer)[i]));
					
					//Position vector (forward integration of velocity vector)
					IonPosition = IonPosition+tRes*relGamma*cTimesPS*IonVec;
					
					//Vector from ion position to the detector
					MeshPointIonVec = MeshPointVecReal[t][d][p]-IonPosition;
					  
					//the ion velocity projected on the detection position
					projVel = IonVec*MeshPointIonVec.Unit();
					
					//the resulting Doppler shift in Energy: E'/E = shift
					shift = 1./(relGamma*(1.-projVel));
					
					//The bin in the projected stopping matrix corresponding to the calculated Doppler-Shift
					//if Doppler-Corrected: apply correction factor calculated for the exit velocity
					shiftBin = mReader->GetShiftBin((shift/DopplerCorrFactor)-1.);
				
					if(shiftBin<0){
					  cout << "WARNING: calculated Doppler-shift exceeds range of projection matrices! Check your projection options." << endl;
					  continue;
					}
				
					//the resulting relativstic transformation factor for the solid angle (it's just the square of the relative Doppler shift!)
					shift2 = shift*shift;
					
					//geometric correction of the detector solid angle
					OmegaFactor = OmegaCorr(IonPosition,MeshPointVecReal[t][d][p],MeshPointIonVec);
					
					//factor for particle-gamma azimuth angular distribution as function of the gamma-ray emission direction in the RN rest-frame
					pgPhiWeight = GetPhiNorm(MeshPointIonVec,IonVec, pgPhi);
					
					//make a contribution to the projected stopping matrix with the magnitude of the (relative) solid angle element of the detector seen by the ion
					/// pgPhi-weigthed!
					ThreadProjections[t].dat[i][shiftBin].N += SolidAngleVec[t][d][p]*shift2*OmegaFactor*pgPhiWeight;	//weight by transformation factor for solid angle = shift²
					//remember the solid angle added above (but without corrections) for normalization purposes
					ThreadProjections[t].tsum[i] += SolidAngleVec[t][d][p];
					
					//sample value of the 2nd and 4th Legendre polynomes ONLY IF this job projects the PhiComp=0 - component
					if(PhiComp==0){
						ThreadLegendrePolynomeHist[t][i].P2 += SolidAngleVec[t][d][p]*GetP2(MeshPointIonVec,IonVec);
						ThreadLegendrePolynomeHist[t][i].P4 += SolidAngleVec[t][d][p]*GetP4(MeshPointIonVec,IonVec);
					}
				}
				
				//fill up the trace until to the maximum time in the histograms
				if(stopped){	//ion is stopped in the target
					for(int i=velXVecPointer->size(); i<time_bins+ExtTime_bins; i++){
					  
					  //Doppler-correction?
					  if(ExitVelDopplerCorr){
						  shiftBin=mReader->GetShiftBin((1./DopplerCorrFactor)-1.); //beta=0->shift=1
					  }else shiftBin=zeroShiftBin;
					  
					  //make a contribution to the projected stopping matrix with the magnitude of the (relative) solid angle element of the detector seen by the ion
					
						//OmegaFactor still valid from the last time step in the loop for the motion in the target, shift2 is 1 because beta=0
						/// pgPhi-weigthed!
						ThreadProjections[t].dat[i][shiftBin].N += SolidAngleVec[t][d][p]*OmegaFactor*pgPhiWeight;
						ThreadProjections[t].tsum[i] += SolidAngleVec[t][d][p];
						
						//sample value of the 2nd and 4th Legendre polynomes ONLY IF this job projects the PhiComp=0 - component
						if(PhiComp==0){
								ThreadLegendrePolynomeHist[t][i].P2 += SolidAngleVec[t][d][p]*GetP2(MeshPointIonVec,zeroVec);
								ThreadLegendrePolynomeHist[t][i].P4 += SolidAngleVec[t][d][p]*GetP4(MeshPointIonVec,zeroVec);
						}
					}
				}else if(escaped){	//ion escaped from the target
					//velocity vector
					IonVec.SetXYZ(ExitBeta*sin(ExitTheta*PI)*cos(ExitPhi*PI),
						      ExitBeta*sin(ExitTheta*PI)*sin(ExitPhi*PI),
						      ExitBeta*cos(ExitTheta*PI));
					
					//relativistic gamma factor
					relGamma = 1./sqrt(1.-(ExitBeta*ExitBeta));      
					
					// Ion position when it leaves the target
					IonPosition=ExitPoint;
					
					if(int(velXVecPointer->size()) < time_bins){
						
						// Path traveled by the ion per time step after it left the target
						MotionStepAfterTarget=tRes*relGamma*cTimesPS*IonVec;
						
						for(int i=velXVecPointer->size(); i<time_bins; i++){
						  
							//current time: time=i*tRes [ps] = (i-velXVecPointer->size())*tRes [ps] after the ion left the target
							//uniform motion after last particle left the target
							//forward-integrate the position of the ion 
							IonPosition = IonPosition+MotionStepAfterTarget;
							  
							//Vector from ion position to the detector
							MeshPointIonVec = MeshPointVecReal[t][d][p]-IonPosition;
							
							//the ion velocity projected on the detection position
							projVel = MeshPointIonVec.Unit()*IonVec;
							
							//the resulting Doppler shift in Energy: E'/E = shift
							shift = 1./(relGamma*(1.-projVel));
							
							//The bin in the projected stopping matrix corresponding to the calculated Doppler-Shift
							//if Doppler-Corrected: apply correction factor calculated for the exit velocity
							shiftBin = mReader->GetShiftBin((shift/DopplerCorrFactor)-1.);
					
							//the resulting transformation factor for the solid angle (it's just the square of the relative Doppler shift!)
							shift2 = shift*shift;
					
							//geometric correction of the detector solid angle
							OmegaFactor = OmegaCorr(IonPosition,MeshPointVecReal[t][d][p],MeshPointIonVec);
							
							//factor for particle-gamma azimuth angular distribution as function of the gamma-ray emission direction in the RN rest-frame
							pgPhiWeight = GetPhiNorm(MeshPointIonVec,IonVec, pgPhi);
							
							//make a contribution to the projected stopping matrix with the magnitude of the (relative) solid angle element of the detector seen by the ion
							/// pgPhi-weigthed!
							ThreadProjections[t].dat[i][shiftBin].N += SolidAngleVec[t][d][p]*shift2*OmegaFactor*pgPhiWeight;
							//remember the solid angle added above (but without corrections) for normalization purposes
							ThreadProjections[t].tsum[i] += SolidAngleVec[t][d][p];
							
							//sample value of the 2nd and 4th Legendre polynomes ONLY IF this job projects the PhiComp=0 - component
							if(PhiComp==0){
								ThreadLegendrePolynomeHist[t][i].P2 += SolidAngleVec[t][d][p]*GetP2(MeshPointIonVec,IonVec);
								ThreadLegendrePolynomeHist[t][i].P4 += SolidAngleVec[t][d][p]*GetP4(MeshPointIonVec,IonVec);
							}
						}
					}
					
					// Path traveled by the ion per time step after it left the target (time step changed)
					MotionStepAfterTarget=ExtTRes*relGamma*cTimesPS*IonVec;
					
					for(int j=0; j<ExtTime_bins; j++){
						//current time: time=j*ExtTRes [Einheiten noch kontrollieren!!!!]  
						//uniform Moving after last particle left the target					
						IonPosition=MotionStepAfterTarget+IonPosition;
						
						//vector from ion position to the detector position
						MeshPointIonVec=MeshPointVecReal[t][d][p]-IonPosition;
						    
						//the ion velocity ThreadProjections on the detection position
						projVel = MeshPointIonVec.Unit()*IonVec;  
						
						//the resulting Doppler shift in Energy: E'/E = shift
						shift = 1./(relGamma*(1.-projVel));
						
						//The bin in the projected stopping matrix corresponding to the calculated Doppler-Shift
						//if Doppler-Corrected: apply correction factor calculated for the exit velocity     
						shiftBin=mReader->GetShiftBin((shift/DopplerCorrFactor)-1.);
						
						//the resulting transformation factor for the solid angle (it's just the square of the relative Doppler shift!)
						shift2=shift*shift;
						
						//geometric correction of the detector solid angle
						OmegaFactor = OmegaCorr(IonPosition,MeshPointVecReal[t][d][p],MeshPointIonVec);
							
						//factor for particle-gamma azimuth angular distribution as function of the gamma-ray emission direction in the RN rest-frame
						pgPhiWeight = GetPhiNorm(MeshPointIonVec,IonVec, pgPhi);
						
						//make a contribution to the projected stopping matrix with the magnitude of the (relative) solid angle element of the detector seen by the ion
						/// pgPhi-weigthed!
						ThreadProjections[t].dat[j+time_bins][shiftBin].N+=SolidAngleVec[t][d][p]*shift2*OmegaFactor*pgPhiWeight;
						//remember the solid angle added above (but without corrections) for normalization purposes
						ThreadProjections[t].tsum[j+time_bins]+=SolidAngleVec[t][d][p];
						
						//sample value of the 2nd and 4th Legendre polynomes ONLY IF this job projects the PhiComp=0 - component
						if(PhiComp==0){
								ThreadLegendrePolynomeHist[t][j+time_bins].P2+=SolidAngleVec[t][d][p]*GetP2(MeshPointIonVec,IonVec);
								ThreadLegendrePolynomeHist[t][j+time_bins].P4+=SolidAngleVec[t][d][p]*GetP4(MeshPointIonVec,IonVec);
						}
					}
				}
			}
		}
		if(thisProjectJob->cancel) break;
	}
	//Increment Progress Bar and check if user wants to cancel the projection
	thisProjectJob->pr->IncrementCounter(PhiComp);
	if(thisProjectJob->cancel) break;
    }
    
}
//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

float ProjTask::GetGaussRND(float sigma){
    //return a random number sampled from a gaussian distribution with sigma
//     return 0.;
    if(sigma == 0.) return 0.;
    
    float x1= (float)rand_r(&seed) / RAND_MAX;
    float x2= (float)rand_r(&seed) / RAND_MAX;

    return sigma*(sqrt( -2 * log(x1) ) * cos( 2*M_PI *x2 ));
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

float ProjTask::RandomSinus(float ThetaLow, float ThetaHigh){
  
   float x1= (float)rand_r(&seed) / RAND_MAX;
   
   float degree = M_PI/180;
   
  return acos(cos(ThetaLow*degree)+(cos(ThetaHigh*degree)-cos(ThetaLow*degree))*x1);
}


/// ///////////////////
/// Projection Thread
/// ///////////////////

void ProjThread::ThreadFunc(){    
    ProjectJob *thisProjectJob = (struct ProjectJob*) argument;
        
    /// start the projection task
    thisProjectJob->pTask = new ProjTask(thisProjectJob);
    
    //announce that thread is done
    thisProjectJob->mtx_thread->lock(); 
	thisProjectJob->pr->nActThreads--;
    thisProjectJob->mtx_thread->unlock(); 
    
    //delete projection task
    delete thisProjectJob->pTask;
    
    pthread_exit(NULL);
}