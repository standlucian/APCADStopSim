/// ****************************************************************
/// ** FILE: shapeCalcTask.cxx
/// ** calculates lineshapes from decay curves and other parameters
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#include "shapeCalcTask.h"

#include <iomanip>
#include <cstdlib>
#include <iostream>

using namespace std;

/// ///////////////////////////////////////////
/// ShapeCalcTask doing the calculation of shapes for one angle bin in one thread
/// ///////////////////////////////////////////

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

ShapeCalcTask::ShapeCalcTask(ShapeInfo* sInfo, int tBin, bool allShapes):SI(sInfo), thetaBin(tBin), CalcAllShapes(allShapes){
  
    //This function calculates the lineshape for ONE polar angle.
    fManager3D=FitManager3D::getInstance();
    mReader = MatrixReader::getInstance();
    
    //Energy alignment
    eAlign=fManager3D->GetAlignment(thetaBin);
    
    //get Response-Function parameters
    RespPars = new Double_t[fManager3D->GetNParsResp()];
    
    int offset=fManager3D->GetNParsAlignment();
    for(int i=0; i<fManager3D->GetNParsResp(); i++){
      RespPars[i]=SI->ParArr[thetaBin*fManager3D->GetNParsResp()+i+offset];
//       cout << "USE angle " << thetaBin << " respPar " << i << " = " << RespPars[i] << endl;
    }
      
    //Instance of DetResponse for calculation of detector response
    DetResp = new DetResponse(RespPars, thetaBin);
    
    ProcessShapeInfo(SI);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void ShapeCalcTask::ProcessShapeInfo(ShapeInfo* SInfo){
    
    bool NeedCalculation=(SInfo->NeedsUpdate || CalcAllShapes);
    
    ///Main transition
    if(SInfo->visible && NeedCalculation){
	//Clear gamma spectrum
	SInfo->s3D->Clear(thetaBin);
	if(SInfo->Stopped){
	  DetResp->Response(SInfo->E0 + eAlign, SInfo->Norm*SInfo->AngDist->Stopped[thetaBin], SInfo->s3D);
	  return; //stopped decays are not allowed to have Feeders, stop here
	}
	//clear Shift-Distribution
	mReader->ClearShiftDist(SInfo->sDist[thetaBin]); 
	
	//SInfo->dFunc includes contributions from unfed decay and fed decays with same angular distribution 
	//(decay-function composed in ShapeCalculator::UpdateShapeInfo)
	//add shiftDist for longlived state
	if(SInfo->LongLived){
	    GetLongLivedShiftDist(SInfo->Norm, SInfo->AngDist, SInfo->sDist);
	}else if(SInfo->ShortLived){
	    //calculate Doppler-Shift-Distribution from decay-function for shortlived states
	    if(SI->tau>0) GetShiftDist(SInfo->dFunc, SInfo->AngDist, SInfo->sDist);
	}
	//Add Shift-Dist for fed parts with other angular distribution
	for(unsigned int i=0; i<SInfo->FeedingPointers.size(); i++){
	  if(SInfo->FedPartHasAngDist[i]){
	      if(SInfo->FeedingPointers[i]->ShortLived) GetShiftDist(SInfo->FedPartDecayFuncs[i], SInfo->FedPartAngDists[i], SInfo->sDist);
	      else GetLongLivedShiftDist(SInfo->FeedingIntensities[i], SInfo->FedPartAngDists[i], SInfo->sDist);
	  }
	}
	//calculate lineshape from Doppler-Shift-Distribution
	CalcFromShiftDist(SInfo->E0, SInfo->sDist, SInfo->s3D);
    }
    
    ///Feeders
    for(unsigned int i=0; i<SInfo->FeedingPointers.size(); i++){
	ProcessShapeInfo(SInfo->FeedingPointers[i]);
    }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void ShapeCalcTask::GetShiftDist(d_data* dFunc, AngDistStruct *AngDist, DopplerShiftDist** sDist){ 
  Double_t fac;
  //loop over time bins
  for(int i=0; i<mReader->GetTimesBins() + mReader->GetExtTimesBins(); i++){
	fac=dFunc[i].A*AngDist->Flying[thetaBin][i];
	//loop over shift bins
	for(int j=mReader->GetLowestFilledShiftBin(thetaBin,i); j<mReader->GetHighestFilledShiftBin(thetaBin,i); j++){
	    //contributions with angular distribution only the theta_gamma (independent from phi)
	    // -> W(theta_gamma, phi_gamma_particle) = 1 + A20*P2(cos(theta_gamma)) + A40*P4(cos(theta_gamma))
	    sDist[thetaBin][j].p+=fac*(mReader->GetProjectionsConst(0)[thetaBin]).dat[i][j].N; 
	    
	    //contributions with angular distribution in phi_gamma_particle
	    //->W (theta_gamma, phi_gamma_particle) = Akq*Pkq(cos(theta_gamma, phi_gamma_particle))
	    if(fManager3D->GetPGphiOrder()>=1 && mReader->GetNprojections() >= 3){
		sDist[thetaBin][j].p+=dFunc[i].A*AngDist->A21*(mReader->GetProjectionsConst(1)[thetaBin]).dat[i][j].N; 
		sDist[thetaBin][j].p+=dFunc[i].A*AngDist->A22*(mReader->GetProjectionsConst(2)[thetaBin]).dat[i][j].N;
		
		if(fManager3D->GetPGphiOrder()==2 && mReader->GetNprojections() == 7){
		    sDist[thetaBin][j].p+=dFunc[i].A*AngDist->A41*(mReader->GetProjectionsConst(3)[thetaBin]).dat[i][j].N;
		    sDist[thetaBin][j].p+=dFunc[i].A*AngDist->A42*(mReader->GetProjectionsConst(4)[thetaBin]).dat[i][j].N;
		    sDist[thetaBin][j].p+=dFunc[i].A*AngDist->A43*(mReader->GetProjectionsConst(5)[thetaBin]).dat[i][j].N;
		    sDist[thetaBin][j].p+=dFunc[i].A*AngDist->A44*(mReader->GetProjectionsConst(6)[thetaBin]).dat[i][j].N;
		}
	    }
	}
  }
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void ShapeCalcTask::GetLongLivedShiftDist(Double_t n_counts, AngDistStruct *AngDist, DopplerShiftDist** sDist){   
    Int_t timeBin=mReader->GetTimesBins() + mReader->GetExtTimesBins() - 1;
    
    for(int j=mReader->GetLowestFilledShiftBin(thetaBin,timeBin); j<mReader->GetHighestFilledShiftBin(thetaBin,timeBin); j++){
	    //contributions with angular distribution only the theta_gamma (independent from phi)
	    // -> W(theta_gamma, phi_gamma_particle) = 1 + A20*P2(cos(theta_gamma)) + A40*P4(cos(theta_gamma))
            sDist[thetaBin][j].p+=n_counts*(mReader->GetProjectionsConst(0)[thetaBin]).dat[timeBin][j].N*AngDist->Flying[thetaBin][timeBin]; 
	    
	    //contributions with angular distribution in phi_gamma_particle
	    //->W (theta_gamma, phi_gamma_particle) = Akq*Pkq(cos(theta_gamma, phi_gamma_particle))
	    if(fManager3D->GetPGphiOrder()>=1 && mReader->GetNprojections() >= 3){
		sDist[thetaBin][j].p+=n_counts*AngDist->A21*(mReader->GetProjectionsConst(1)[thetaBin]).dat[timeBin][j].N; 
		sDist[thetaBin][j].p+=n_counts*AngDist->A22*(mReader->GetProjectionsConst(2)[thetaBin]).dat[timeBin][j].N;
		
		if(fManager3D->GetPGphiOrder()==2 && mReader->GetNprojections() == 7){
		    sDist[thetaBin][j].p+=n_counts*AngDist->A41*(mReader->GetProjectionsConst(3)[thetaBin]).dat[timeBin][j].N;
		    sDist[thetaBin][j].p+=n_counts*AngDist->A42*(mReader->GetProjectionsConst(4)[thetaBin]).dat[timeBin][j].N;
		    sDist[thetaBin][j].p+=n_counts*AngDist->A43*(mReader->GetProjectionsConst(5)[thetaBin]).dat[timeBin][j].N;
		    sDist[thetaBin][j].p+=n_counts*AngDist->A44*(mReader->GetProjectionsConst(6)[thetaBin]).dat[timeBin][j].N;
		}
	    }
    }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void ShapeCalcTask::CalcFromShiftDist(Double_t E0, DopplerShiftDist** sDist, gammaSpec *s3D){
  
  Double_t n_counts;
  
  for(Int_t i=mReader->GetLowestFilledShiftBin(thetaBin); i<mReader->GetHighestFilledShiftBin(thetaBin); i++){
	n_counts = sDist[thetaBin][i].p;
	
	DetResp->Response(E0*(1+(sDist[thetaBin][i].shift))+eAlign, n_counts, s3D); 
  }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

ShapeCalcTask::~ShapeCalcTask(){
  delete[] RespPars;
  delete DetResp;
}