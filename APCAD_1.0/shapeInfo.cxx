/// ****************************************************************
/// ** FILE: shapeInfo.cxx
/// ** holds information about and spectra of one lineshape
/// ** (can be LOI or any contaminant)
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#include "shapeInfo.h"

#include <iomanip>
#include <cstdlib>
#include <iostream>

using namespace std;

// -----------------------------------------------
// Constructor
// -----------------------------------------------

ShapeInfo::ShapeInfo(bool vis, bool lLived, bool sLived, bool stpd){  
  FitManager3D* fManager3D = FitManager3D::getInstance();
  MatrixReader* mReader = MatrixReader::getInstance();
  
  if(lLived && sLived) cout << "ShapeInfo Cstr: New shape is long- and shortlived!" << endl;
  if(lLived && stpd) cout << "ShapeInfo Cstr: New shape is longlived and stopped!" << endl;
  if(sLived && stpd) cout << "ShapeInfo Cstr: New shape is shortlived and stopped!" << endl;
  
  NeedsUpdate=true; //after creation the shape has to be calculated completely
  
  nThetaBins=fManager3D->GetThetaBins();
  E0=0;
  Norm=0.;
  tau=0;
  visible=vis;
  LongLived=lLived;
  ShortLived=sLived;
  Stopped=stpd;
  if(visible) dFunc=DecayHandler::getInstance()->GetEmptyFunction(false);
  else dFunc=NULL;
  if(ShortLived) nPars=fManager3D->GetNParsShapeShortLived();
  else if(LongLived) nPars=fManager3D->GetNParsShapeLongLived();
  if(Stopped) nPars=fManager3D->GetNParsShapeStopped();
  
  nParsShape=nPars;
  
  if(visible) nPars += fManager3D->GetNParsAngDist();
  else{
    nPars -= 1; //no energy information needed
    nParsShape -= 1;
  }
  
  if(visible){
      //visible feeders have their own gamma-spectrum
      s3D = new gammaSpec(nThetaBins, fManager3D->GetEMin(), fManager3D->GetEMax(), fManager3D->GetERes());
      
      //.. and their own angular Distribution
      AngDist = new AngDistStruct;
      AngDist->Flying = new Double_t *[nThetaBins]; 
      AngDist->P2stopped = new Double_t [nThetaBins]; 
      AngDist->P4stopped = new Double_t [nThetaBins]; 
      AngDist->Stopped = new Double_t [nThetaBins];  
      AngDist->A20=0;
      AngDist->A40=0;
      
      AngDist->A21=0;
      AngDist->A22=0;
      
      AngDist->A41=0;
      AngDist->A42=0;
      AngDist->A43=0;
      AngDist->A44=0;
      /// ///////////////// ///
      /// PhiDist temporary ///
      /// ///////////////// ///
        
//       AngDist->A20=0;
//       AngDist->A21=-0.2721960062458126;
//       AngDist->A22=0.20393648657629912;
//       
//       AngDist->A40=0;
//       AngDist->A41=0.2102211835974148;
//       AngDist->A42=-0.28831139398894456;
//       AngDist->A43=0.2329011938355033;
//       AngDist->A44=-0.12499493367078215;      
      
      
      /// ////////////////////
      
      
      int UsedTbins=mReader->GetTimesBins()+mReader->GetExtTimesBins();
      Double_t cosT;
      
      for(int i=0; i<nThetaBins; i++){
	  AngDist->Stopped[i] = 1;
	  cosT=cos(fManager3D->GetTheta(i) * TMath::DegToRad());
	  AngDist->P2stopped[i]=1.5*pow(cosT,2)-0.5;
	  AngDist->P4stopped[i]=(35*pow(cosT,4) - 30*pow(cosT,2) + 3)/8;
	  
	  AngDist->Flying[i]=new Double_t[UsedTbins];
	  for(int j=0;j<UsedTbins;j++){
	    AngDist->Flying[i][j]=1;
	  }
      }
      
      //.. and Doppler-shift distribution, if they are not stopped
      if(!Stopped){
	sDist = new DopplerShiftDist*[nThetaBins];
	for(int i=0; i<nThetaBins; i++){
	  sDist[i]=mReader->GetEmptyShiftDist();
	}
      }else sDist=NULL;
  }else{
      AngDist=NULL;
      s3D=NULL;
      sDist=NULL;
  }
  
  if(fManager3D->GetSCalc()) ParArr = fManager3D->GetSCalc()->GetLastPars();
  
  Radio=false;
  
}

// -----------------------------------------------
// Destructor
// -----------------------------------------------

ShapeInfo::~ShapeInfo(){ 
  //delete Feeders
  for(unsigned int i=0; i<FeedingPointers.size(); i++){
    if(FedPartHasAngDist[i]){ //fed fraction has own angular distribution
      DeleteAngDist(FedPartAngDists[i]);
    }
    delete[] FedPartDecayFuncs[i];
  }
  FedPartAngDists.clear();
  FedPartHasAngDist.clear();
  FeedingTimes.clear();
  FeederNPars.clear();
  FeedingIntensities.clear();
  FeedingPointers.clear();
  FedPartDecayFuncs.clear();
  
  //delete shape itself
  if(dFunc) delete[] dFunc;
  if(visible){
    delete s3D;
    DeleteAngDist(AngDist);
    if(!Stopped){
      for(int i=0; i<nThetaBins; i++){
	delete[] sDist[i];
      }
      delete[] sDist;
    }
  }
  
}

// -----------------------------------------------
// Delete Angular distribution object
// -----------------------------------------------
void ShapeInfo::DeleteAngDist(AngDistStruct *AngDist){
  for(int i=0; i<nThetaBins; i++){
	delete[] AngDist->Flying[i];
  }
  delete[] AngDist->Flying;
  delete[] AngDist->Stopped;
  delete[] AngDist->P2stopped;
  delete[] AngDist->P4stopped;
  
  delete AngDist;
  AngDist=NULL;
}