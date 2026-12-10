/// ****************************************************************
/// ** FILE: shapeCalculator.cxx
/// ** handles lineshape clalculations in multiple threads:
/// ** defines necessary calculations and distributes them
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#include "shapeCalculator.h"


/// ////////////////////////////////////
/// ShapeCalculator organizing the lineshape calculation
/// ////////////////////////////////////

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

ShapeCalculator::ShapeCalculator(Int_t nT)
{  
//   cout << "** Creating ShapeCalulator object" << endl;
  
  //number of threads
  nThreads = nT;
  
  //instance of FitManager3D
  fManager3D=FitManager3D::getInstance();
  
  //instance of DecayHandler
  dHandler=DecayHandler::getInstance();
  
  //instance of MatrixReader
  mReader=MatrixReader::getInstance();
  
  //number of theta-bins
  nThetaBins=fManager3D->GetThetaBins();
  
  //define shape-Info object for lineshape of interest
  ShapeInfoLOI = new ShapeInfo(true, false, true, false);
  
  //define array for last parameters
  LastParList = new Double_t[fManager3D->GetNPars()];
  
  //init spectrum for background
  BGspec = new gammaSpec(nThetaBins, fManager3D->GetEMin(), fManager3D->GetEMax(), fManager3D->GetERes());
  
  //init temp spectrum
  tempSpec = new gammaSpec(nThetaBins, fManager3D->GetEMin(), fManager3D->GetEMax(), fManager3D->GetERes());
  
  //first calculation of the lineshape: calculate everything
  FullUpdate=true;
  
  //array of bool indicating whether all shapes have to be calculated for particular angle bins
  NeedCalcAngle = new bool[nThetaBins];
  
  //by default, calculate all shapes
  CalcWhichShape=-1;
  
}

// -----------------------------------------------
// Destructor
// -----------------------------------------------
ShapeCalculator::~ShapeCalculator(){
  
  delete ShapeInfoLOI;
  for(unsigned int i=0; i<ShapeInfoContaminants.size(); i++){
    delete ShapeInfoContaminants[i];
  }
  ShapeInfoContaminants.clear();
  
  delete[] LastParList;
  
  delete BGspec;
  delete tempSpec;
  delete[] NeedCalcAngle;
}

// -----------------------------------------------
// Calculate Lineshapes after check what's new
// -----------------------------------------------
void ShapeCalculator::CalcShapes(const Double_t* par){
  
  //update Background
  if(FullUpdate) CalcFullBG(par);
  else UpdateBG(par);
  
  ///check for parameter changes affecting all shapes  
  int offset=0;
  
  //flag for which angle-bins all shapes have to be updated
  for(int i=0; i<nThetaBins; i++) NeedCalcAngle[i]=false;
  
  if(!FullUpdate){
      //change in alignment?
      if(SessionHandler::getInstance()->GetSInfoPointer()->SimFitAlignment){
	for(int i=offset; i<offset + fManager3D->GetNParsAlignment(); i++){
	  if(LastParList[i] != par[i]){
	      //parameter i changed
	      NeedCalcAngle[i]=true;;
	  }
	}
	offset+=fManager3D->GetNParsAlignment();
      }
      
      //change in response?
      for(int i=offset; i<offset + fManager3D->GetNParsDet(); i++){
	if(LastParList[i] != par[i]){
	      //parameter i changed, have to find out what angle it belongs to
	      NeedCalcAngle[int(i/fManager3D->GetNParsResp())]=true;
	  }
      }
      
      //checks for changes in Lineshapes are done by UpdateShapeInfo - function
      
  }
  
  offset=0;
  
  ///update energy alignment
  if(SessionHandler::getInstance()->GetSInfoPointer()->SimFitAlignment){
    for(int i=0; i<fManager3D->GetNParsAlignment(); i++){
      fManager3D->SetAlignment(i, par[i]);
    }
    offset+=fManager3D->GetNParsAlignment();
  }
  
  ///update ShapeInfo of LOI
  offset += fManager3D->GetNParsDet() + fManager3D->GetNParsBG();
  UpdateShapeInfo(ShapeInfoLOI, par, offset);
  
  offset+=ShapeInfoLOI->nPars;
  for(unsigned int i=0; i<ShapeInfoLOI->FeederNPars.size(); i++){
    offset += ShapeInfoLOI->FeederNPars[i];
  }
  
  ///update ShapeInfos of contaminants
  for(unsigned int i=0; i<ShapeInfoContaminants.size(); i++){
    UpdateShapeInfo(ShapeInfoContaminants[i], par, offset);
    offset+=ShapeInfoContaminants[i]->nPars;
    for(unsigned int f=0; f<ShapeInfoContaminants[i]->FeederNPars.size(); f++){
      offset += ShapeInfoContaminants[i]->FeederNPars[f];
    }
  }
  
  //Start the Jobs
  ShapeCalcThreadHandler(nThreads, this);
  
  //submit spectrum to FitManager3D
  SubmitSpectra();
  
  //next time, don't force calculation of everything
  FullUpdate=false;
  
  //update list for last parameters
  for(int i=0; i<fManager3D->GetNPars(); i++){
    LastParList[i]=par[i];
  }
}

// -----------------------------------------------
// Update ShapeInfo -> read parameters
// -----------------------------------------------
void ShapeCalculator::UpdateShapeInfo(ShapeInfo* SI, const Double_t* par, int ParOffset){

  ///how to calculate the lineshape:
  // - the decay function of the unfed fraction of the decays plus the contribution of all feeder WITHOUT an own angular 
  //   distribution contribute to the SAME decay function
  // - feeders WITH an own angular distribution have their own decay functions
  
  bool FeedingInPercent = SessionHandler::getInstance()->GetSInfoPointer()->FeedingInPercent;
  int offset=ParOffset;
  int offsetFed=offset+SI->nPars;
  
  //flag whether shape has to be updated
  SI->NeedsUpdate=false; //assume no update needed
  
  bool AngDistUpdate=false; //ang dist needs update?
  
  //pointer to parameter array
  SI->ParArr = par;
  
  //number of unfed events - calculate if "feeding in percent" - option is chosen
  //otherwise, 'unfedFraction' remains 1 for the following calculations.
  Double_t unfedFraction=1.;
  if(FeedingInPercent){
      Int_t add=0;
      for(unsigned int i=0; i<SI->FeedingPointers.size(); i++){
	unfedFraction-=par[offsetFed+add]/100.;
	add+=SI->FeederNPars[i];
      }
  }
  
  //check if feeding fractions/events have changed
  Int_t add=0;
  for(unsigned int i=0; i<SI->FeedingPointers.size(); i++){
      if(LastParList[offsetFed+add] != par[offsetFed+add]) SI->NeedsUpdate=true;
      add+=SI->FeederNPars[i];
  }
  
  //unfed part
  SI->E0=par[offset];
      if(LastParList[offset] != par[offset]) SI->NeedsUpdate=true;
  SI->Norm=par[offset+1]*unfedFraction;
      if(LastParList[offset+1] != par[offset+1]) SI->NeedsUpdate=true;
  if(SI->ShortLived){
    SI->tau=par[offset+2];
      if(LastParList[offset+2] != par[offset+2]) SI->NeedsUpdate=true;
  }else SI->tau=-1.;
  SI->AngDist->A20=par[offset+SI->nParsShape];
      if(LastParList[offset+SI->nParsShape] != par[offset+SI->nParsShape]) {SI->NeedsUpdate=true; AngDistUpdate=true;}
  SI->AngDist->A40=par[offset+SI->nParsShape+1];  
      if(LastParList[offset+SI->nParsShape+1] != par[offset+SI->nParsShape+1]) {SI->NeedsUpdate=true; AngDistUpdate=true;}
  
  if(fManager3D->GetPGphiOrder()>=1){
    SI->AngDist->A21=par[offset+SI->nParsShape+2];
	if(LastParList[offset+SI->nParsShape+2] != par[offset+SI->nParsShape+2]) SI->NeedsUpdate=true;
    SI->AngDist->A22=par[offset+SI->nParsShape+3];
	if(LastParList[offset+SI->nParsShape+3] != par[offset+SI->nParsShape+3]) SI->NeedsUpdate=true;
    if(fManager3D->GetPGphiOrder()==2){
      SI->AngDist->A41=par[offset+SI->nParsShape+4];  
	  if(LastParList[offset+SI->nParsShape+4] != par[offset+SI->nParsShape+4]) SI->NeedsUpdate=true;
      SI->AngDist->A42=par[offset+SI->nParsShape+5];  
	  if(LastParList[offset+SI->nParsShape+5] != par[offset+SI->nParsShape+5]) SI->NeedsUpdate=true;
      SI->AngDist->A43=par[offset+SI->nParsShape+6];  
	  if(LastParList[offset+SI->nParsShape+6] != par[offset+SI->nParsShape+6]) SI->NeedsUpdate=true;
      SI->AngDist->A44=par[offset+SI->nParsShape+7];  
	  if(LastParList[offset+SI->nParsShape+7] != par[offset+SI->nParsShape+7]) SI->NeedsUpdate=true;
    }
  }
  
  //Calculate angular distribution of main (fed) transition if necessary
  if(AngDistUpdate) CalcAngDist(SI->AngDist);
  
  ///loop over feeders
  int offsetVisPart;
  for(unsigned int i=0; i<SI->FeedingPointers.size(); i++){
      //flag whether ang dist update is necessary for feeder peak
      AngDistUpdate=false;
      
      //flag whether lineshape calculation is necessary for feeder peak
      SI->FeedingPointers[i]->NeedsUpdate = false;
      
      //pointer to parameter array
      SI->FeedingPointers[i]->ParArr = par;
      
      //number of events
      if(FeedingInPercent){
	SI->FeedingPointers[i]->Norm = par[offset+1]*par[offsetFed]/100.;
	    if((LastParList[offset+1] != par[offset+1]) || (LastParList[offsetFed] != par[offsetFed])) SI->FeedingPointers[i]->NeedsUpdate=true; //updating of fed decay is already checked
      }else{
	SI->FeedingPointers[i]->Norm = par[offsetFed];
	    if(LastParList[offsetFed] != par[offsetFed]) SI->FeedingPointers[i]->NeedsUpdate=true; //updating of fed decay is already checked
      }
	  
      ///tau for shortlived feeder
      if(SI->FeedingPointers[i]->ShortLived){
	  if(SI->FeedingPointers[i]->visible) SI->FeedingPointers[i]->tau = par[offsetFed+1];
	  SI->FeedingTimes[i] = par[offsetFed+1];
	      if(LastParList[offsetFed+1] != par[offsetFed+1]) {SI->FeedingPointers[i]->NeedsUpdate=true; SI->NeedsUpdate=true;};
      }else if(SI->FeedingPointers[i]->LongLived){
	  if(SI->FeedingPointers[i]->visible) SI->FeedingPointers[i]->tau = -1.;
	  SI->FeedingTimes[i] = -1.;
      }
      
      ///ShapeInfo for feeder peak
      if(SI->FeedingPointers[i]->visible){
	  
	  if(SI->FeedingPointers[i]->ShortLived) offsetVisPart=offsetFed+1;
	  else offsetVisPart=offsetFed;
	  
	  if(SI->FedPartHasAngDist[i]) offsetVisPart+=fManager3D->GetNParsAngDist();
	  
	  SI->FeedingPointers[i]->E0 = par[offsetVisPart+1];
	      if(LastParList[offsetVisPart+1] != par[offsetVisPart+1]) SI->FeedingPointers[i]->NeedsUpdate=true;
	  
	  SI->FeedingPointers[i]->AngDist->A20=par[offsetVisPart+2];
	      if(LastParList[offsetVisPart+2] != par[offsetVisPart+2]) {SI->FeedingPointers[i]->NeedsUpdate=true; AngDistUpdate=true;};
	  SI->FeedingPointers[i]->AngDist->A40=par[offsetVisPart+3];
	      if(LastParList[offsetVisPart+3] != par[offsetVisPart+3]) {SI->FeedingPointers[i]->NeedsUpdate=true; AngDistUpdate=true;};
	  
	  if(fManager3D->GetPGphiOrder()>=1){
	    SI->FeedingPointers[i]->AngDist->A21=par[offsetVisPart+4];
		if(LastParList[offsetVisPart+4] != par[offsetVisPart+4]) SI->FeedingPointers[i]->NeedsUpdate=true;
	    SI->FeedingPointers[i]->AngDist->A22=par[offsetVisPart+5];
		if(LastParList[offsetVisPart+5] != par[offsetVisPart+5]) SI->FeedingPointers[i]->NeedsUpdate=true;
	    if(fManager3D->GetPGphiOrder()==2){
	      SI->FeedingPointers[i]->AngDist->A41=par[offsetVisPart+6];  
		  if(LastParList[offsetVisPart+6] != par[offsetVisPart+6]) SI->FeedingPointers[i]->NeedsUpdate=true;
	      SI->FeedingPointers[i]->AngDist->A42=par[offsetVisPart+7];  
		  if(LastParList[offsetVisPart+7] != par[offsetVisPart+7]) SI->FeedingPointers[i]->NeedsUpdate=true;
	      SI->FeedingPointers[i]->AngDist->A43=par[offsetVisPart+8];  
		  if(LastParList[offsetVisPart+8] != par[offsetVisPart+8]) SI->FeedingPointers[i]->NeedsUpdate=true;
	      SI->FeedingPointers[i]->AngDist->A44=par[offsetVisPart+9];
		  if(LastParList[offsetVisPart+9] != par[offsetVisPart+9]) SI->FeedingPointers[i]->NeedsUpdate=true;
	    }
	  }
	  
	  //calculate angular distribution of feeding transition
	  if(AngDistUpdate) CalcAngDist(SI->FeedingPointers[i]->AngDist);
      }
      
      ///Fed fraction
      
      //flag wheter ang dist update is necessary
      AngDistUpdate=false;
      
      SI->FeedingIntensities[i] = SI->FeedingPointers[i]->Norm;  //assuming branching ratio of 1 here, if it makes update necessary was checked already
      if(SI->FedPartHasAngDist[i]){
	if(SI->FeedingPointers[i]->ShortLived){
	  SI->FedPartAngDists[i]->A20=par[offsetFed+2];
	      if(LastParList[offsetFed+2] != par[offsetFed+2]) {SI->NeedsUpdate=true; AngDistUpdate=true;}
	  SI->FedPartAngDists[i]->A40=par[offsetFed+3];
	      if(LastParList[offsetFed+3] != par[offsetFed+3]) {SI->NeedsUpdate=true; AngDistUpdate=true;}
	  if(fManager3D->GetPGphiOrder()>=1){
	    SI->FedPartAngDists[i]->A21=par[offsetFed+4];
		if(LastParList[offsetFed+4] != par[offsetFed+4]) SI->NeedsUpdate=true;
	    SI->FedPartAngDists[i]->A22=par[offsetFed+5];
		if(LastParList[offsetFed+5] != par[offsetFed+5]) SI->NeedsUpdate=true;
	    if(fManager3D->GetPGphiOrder()==2){
	      SI->FedPartAngDists[i]->A41=par[offsetFed+6];
		  if(LastParList[offsetFed+6] != par[offsetFed+6]) SI->NeedsUpdate=true;
	      SI->FedPartAngDists[i]->A42=par[offsetFed+7];
		  if(LastParList[offsetFed+7] != par[offsetFed+7]) SI->NeedsUpdate=true;
	      SI->FedPartAngDists[i]->A43=par[offsetFed+8];
		  if(LastParList[offsetFed+7] != par[offsetFed+7]) SI->NeedsUpdate=true;
	      SI->FedPartAngDists[i]->A44=par[offsetFed+9];
		  if(LastParList[offsetFed+7] != par[offsetFed+7]) SI->NeedsUpdate=true;
	    }
	  }
	}else if(SI->FeedingPointers[i]->LongLived){
	  SI->FedPartAngDists[i]->A20=par[offsetFed+1];
	      if(LastParList[offsetFed+1] != par[offsetFed+1]) {SI->NeedsUpdate=true; AngDistUpdate=true;}
	  SI->FedPartAngDists[i]->A40=par[offsetFed+2];
	      if(LastParList[offsetFed+2] != par[offsetFed+2]) {SI->NeedsUpdate=true; AngDistUpdate=true;}
	  if(fManager3D->GetPGphiOrder()>=1){
	    SI->FedPartAngDists[i]->A21=par[offsetFed+3];
		if(LastParList[offsetFed+3] != par[offsetFed+3]) SI->NeedsUpdate=true;
	    SI->FedPartAngDists[i]->A22=par[offsetFed+4];
		if(LastParList[offsetFed+4] != par[offsetFed+4]) SI->NeedsUpdate=true;
	    if(fManager3D->GetPGphiOrder()==2){
	      SI->FedPartAngDists[i]->A41=par[offsetFed+5];
		  if(LastParList[offsetFed+5] != par[offsetFed+5]) SI->NeedsUpdate=true;
	      SI->FedPartAngDists[i]->A42=par[offsetFed+6];
		  if(LastParList[offsetFed+6] != par[offsetFed+6]) SI->NeedsUpdate=true;
	      SI->FedPartAngDists[i]->A43=par[offsetFed+7];
		  if(LastParList[offsetFed+7] != par[offsetFed+7]) SI->NeedsUpdate=true;
	      SI->FedPartAngDists[i]->A44=par[offsetFed+8];
		  if(LastParList[offsetFed+8] != par[offsetFed+8]) SI->NeedsUpdate=true;
	    }
	  }
	}
	//calculate fed fraction angular distribution
	if(AngDistUpdate) CalcAngDist(SI->FedPartAngDists[i]);
      }
      
      offsetFed+=SI->FeederNPars[i];
  }
  
  //Calculate Decay functions
  CalcDecays(SI);
  
}

// -----------------------------------------------
// Calculate the decay functions
// -----------------------------------------------
void ShapeCalculator::CalcDecays(ShapeInfo* SI){
  //Calculate decay function contribution from unfed part and feeders without own angular distribution
  if(SI->NeedsUpdate){
    //unfed fraction
    dHandler->NoFeeder(SI->tau, SI->Norm, SI->dFunc);
    
    //loop over feeders without own angular distribution
    for(unsigned int i=0; i<SI->FeedingPointers.size(); i++){  
      if(!SI->FedPartHasAngDist[i]){  //add contribution to decay-function of unfed part
	if(SI->FeedingPointers[i]->LongLived){
	  dHandler->FeedLongLived(SI->FeedingIntensities[i], SI->dFunc);   
	}else{
	  dHandler->AddFeedDecay(SI->FeedingIntensities[i], SI->FeedingTimes[i], SI->tau, SI->dFunc);
	}
      }
    }
    
  }
  
  ///loop over feeders with own angular distribution
  for(unsigned int i=0; i<SI->FeedingPointers.size(); i++){  
      //parameters unchanged?
      if(!SI->FeedingPointers[i]->NeedsUpdate) continue;
      
      //Decay function for feeder peak
      if(SI->FeedingPointers[i]->visible){
	  if(SI->FeedingPointers[i]->ShortLived){
	      dHandler->NoFeeder(SI->FeedingPointers[i]->tau, SI->FeedingPointers[i]->Norm, SI->FeedingPointers[i]->dFunc);
	  }// else if(SI->FeedingPointers[i]->LongLived) -> no decay function needed
      }
      
      //Fed fraction - only the ones with own angular distribution
      if(SI->FedPartHasAngDist[i]){	//calculate feeder's own decay function
	if(SI->FeedingPointers[i]->ShortLived){
	  dHandler->FeedDecay(SI->FeedingIntensities[i], SI->FeedingTimes[i], SI->tau, SI->FedPartDecayFuncs[i]);
	}// else if(SI->FeedingPointers[i]->LongLived) -> no decay function needed
      }
  }
}

// -----------------------------------------------
// Give spectra to FitManager3D
// -----------------------------------------------
void ShapeCalculator::SubmitSpectra(){
  gammaSpec* MainSpec = fManager3D->GetSumSpec();
//   cout << "submit" << endl;
  
  ///LOI
  for(int t=0; t<nThetaBins; t++){
    for(int i=0; i<ShapeInfoLOI->s3D->GetNEbins(); i++){
      MainSpec->N[t][i] = ShapeInfoLOI->s3D->N[t][i] + BGspec->N[t][i];	//LOI + background
    }
  }
  
  ///LOI feeders
  for(unsigned int f=0; f<ShapeInfoLOI->FeedingPointers.size(); f++){
    if(ShapeInfoLOI->FeedingPointers[f]->visible){
	for(int t=0; t<nThetaBins; t++){
	  for(int i=0; i<ShapeInfoLOI->FeedingPointers[f]->s3D->GetNEbins(); i++){
	    MainSpec->N[t][i] += ShapeInfoLOI->FeedingPointers[f]->s3D->N[t][i];
	  }
	}
    }
  }
  
  ///Contaminants
  for(unsigned int c=0; c<ShapeInfoContaminants.size(); c++){
    for(int t=0; t<nThetaBins; t++){
      for(int i=0; i<ShapeInfoContaminants[c]->s3D->GetNEbins(); i++){
	MainSpec->N[t][i] += ShapeInfoContaminants[c]->s3D->N[t][i];
      }
    }
  
    ///Cont. Feeders
    for(unsigned int f=0; f<ShapeInfoContaminants[c]->FeedingPointers.size(); f++){
      if(ShapeInfoContaminants[c]->FeedingPointers[f]->visible){
	  for(int t=0; t<nThetaBins; t++){
	    for(int i=0; i<ShapeInfoContaminants[c]->FeedingPointers[f]->s3D->GetNEbins(); i++){
	      MainSpec->N[t][i] += ShapeInfoContaminants[c]->FeedingPointers[f]->s3D->N[t][i];
	    }
	  }
      }
    }
  }
}


// -----------------------------------------------
// Get Peak areas for LOI
// -----------------------------------------------
void ShapeCalculator::GetLOIpeakAreas(){
  float Area;
  for(int t=0; t<nThetaBins; t++){
    Area=0;
    for(int i = mReader->GetLowestFilledShiftBin(t); i <= mReader->GetHighestFilledShiftBin(t); i++){
	Area+=ShapeInfoLOI->sDist[t][i].p;
    }
    cout << /*"Angle-bin " << t+1 << ": Area=" << */int(Area+0.5) << endl;
  }
}

// -----------------------------------------------
// update Background
// -----------------------------------------------
void ShapeCalculator::UpdateBG(const Double_t* par){
    
  //check if the background has to be updated
  if(SessionHandler::getInstance()->GetSInfoPointer()->SimFitBG){
    
    vector<vector<int> > updateBG;
    //in 'updateBG': List of BG functions to be recalculated
    // updateBG[?][0]: theta bin of function to be updated
    // updateBG[?][1]: region of function to be updated
    vector<int> checkVec = vector<int> (2,0);
    int parOffset=fManager3D->GetNParsDet() + fManager3D->GetNParsAlignment();
    
    for(int i=parOffset; i<parOffset+fManager3D->GetNParsBG(); i++){
     
       if((LastParList[i]!=par[i]) && 	//parameter has changed
	 ((updateBG.size()==0) || ((updateBG.back()[0] != fManager3D->GetBGLUT(i-parOffset,0)) || (updateBG.back()[1] != fManager3D->GetBGLUT(i-parOffset,1))))){ // no bg function in the list yet or last in the list is not the same as looking at now
	 checkVec[0] = fManager3D->GetBGLUT(i-parOffset,0);
	 checkVec[1] = fManager3D->GetBGLUT(i-parOffset,1);
	 updateBG.push_back(checkVec);        
       }
    }
    
    for(unsigned int i=0; i<updateBG.size(); i++){
	CalcBG(updateBG[i][0],updateBG[i][1], par);
    }
  }

}

// -----------------------------------------------
// calculate Background for complete spectrum
// -----------------------------------------------
void ShapeCalculator::CalcFullBG(const Double_t* par){
  for(int t=0; t<nThetaBins; t++){
    for(unsigned int r=1; r<=(*(fManager3D->GetBGRegions()))[t].size()+1; r++){
      CalcBG(t,r, par);
    }
  }
}

// -----------------------------------------------
// calculate Background for theta-bin i and region j
// -----------------------------------------------
void ShapeCalculator::CalcBG(int i, int j, const Double_t* par, gammaSpec* spec, int TargetThetaBin){
  //if no TargetThetaBin is specified (value -1), use the correct bin 'i' as Target bin
  if(TargetThetaBin == -1) TargetThetaBin = i;
  
  //find min and max energy of the function region
  Double_t regionEMin = spec->GetEMin();
  Double_t regionEMax = spec->GetEMax();
    
  if(j>1) regionEMin = fManager3D->GetBGRegion(i, j-2);
  if(static_cast<unsigned int>(j)<=(*(fManager3D->GetBGRegions()))[i].size()) regionEMax = fManager3D->GetBGRegion(i,j-1);

  //re-calculate background spectrum
  for(int k=spec->GetBin(regionEMin); k<spec->GetBin(regionEMax); k++){
      spec->N[TargetThetaBin][k]=par[fManager3D->GetBGfirstPar(i, j-1)];
      for(int l=1; l<=fManager3D->GetBGorder(i, j); l++){
	spec->N[TargetThetaBin][k]+=par[fManager3D->GetBGfirstPar(i, j-1)+l]*pow(spec->E[k],l);
      }
  }
}

// -----------------------------------------------
// Collect information on Contaminants
// -----------------------------------------------
void ShapeCalculator::GetContaminants(){
  
  //delete all ShapeInfo objects for contaminants
  for(unsigned int i=0; i<ShapeInfoContaminants.size(); i++){
    delete ShapeInfoContaminants[i];
  }
  ShapeInfoContaminants.clear();
  
  //structure of ContaminantsStruct:
  /*
  parameterlist parlist;
  Bool_t ShortLived;
  Bool_t LongLived;
  Bool_t Stopped;
  SpecCreator* creator2D;
  Spec3D* creator3D;
  Int_t npars;
  d_data* dFunc;
  vector<FeederStruct> FeederVec;
  */
    
  for(unsigned int i=0; i<fManager3D->GetContVec()->size(); i++){
    ShapeInfo* thisSI = new ShapeInfo(true, (*(fManager3D->GetContVec()))[i].LongLived, (*(fManager3D->GetContVec()))[i].ShortLived, (*(fManager3D->GetContVec()))[i].Stopped);
    thisSI->nPars = (*(fManager3D->GetContVec()))[i].npars;
    thisSI->E0 = (*(fManager3D->GetContVec()))[i].parlist.start[0];
    thisSI->Norm = (*(fManager3D->GetContVec()))[i].parlist.start[1];
    if(thisSI->ShortLived){
      thisSI->tau = (*(fManager3D->GetContVec()))[i].parlist.start[2];
      thisSI->AngDist->A20 = (*(fManager3D->GetContVec()))[i].parlist.start[3];
      thisSI->AngDist->A40 = (*(fManager3D->GetContVec()))[i].parlist.start[4];
      if(fManager3D->GetPGphiOrder()>=1){
	thisSI->AngDist->A21 = (*(fManager3D->GetContVec()))[i].parlist.start[5];
	thisSI->AngDist->A22 = (*(fManager3D->GetContVec()))[i].parlist.start[6];
	if(fManager3D->GetPGphiOrder()==2){
	  thisSI->AngDist->A41 = (*(fManager3D->GetContVec()))[i].parlist.start[7];
	  thisSI->AngDist->A42 = (*(fManager3D->GetContVec()))[i].parlist.start[8];
	  thisSI->AngDist->A43 = (*(fManager3D->GetContVec()))[i].parlist.start[9];
	  thisSI->AngDist->A44 = (*(fManager3D->GetContVec()))[i].parlist.start[10];
	}
      }
    }else{
      thisSI->tau = -1.;
      thisSI->AngDist->A20 = (*(fManager3D->GetContVec()))[i].parlist.start[2];
      thisSI->AngDist->A40 = (*(fManager3D->GetContVec()))[i].parlist.start[3];
      if(fManager3D->GetPGphiOrder()>=1){
	thisSI->AngDist->A21 = (*(fManager3D->GetContVec()))[i].parlist.start[4];
	thisSI->AngDist->A22 = (*(fManager3D->GetContVec()))[i].parlist.start[5];
	if(fManager3D->GetPGphiOrder()==2){
	  thisSI->AngDist->A41 = (*(fManager3D->GetContVec()))[i].parlist.start[6];
	  thisSI->AngDist->A42 = (*(fManager3D->GetContVec()))[i].parlist.start[7];
	  thisSI->AngDist->A43 = (*(fManager3D->GetContVec()))[i].parlist.start[8];
	  thisSI->AngDist->A44 = (*(fManager3D->GetContVec()))[i].parlist.start[9];
	}
      }
    }
    ShapeInfoContaminants.push_back(thisSI);
    
     /*cout << "Added Contaminant #" << i+1 << " with Llived=" << thisSI->LongLived << ", Slived=" << thisSI->ShortLived << ", Stopped=" << thisSI->Stopped << endl;
     cout << "   E0=" << thisSI->E0 << endl;
     cout << "   Norm=" << thisSI->Norm << endl;
     cout << "   tau=" << thisSI->tau << endl;
     cout << "   A20=" << thisSI->AngDist->A20 << endl;
     cout << "   A40=" << thisSI->AngDist->A40 << endl;
     cout << "   nPars=" << thisSI->nPars << endl;*/   
  }
  
  //update list for last parameters
  delete[] LastParList;
  LastParList = new Double_t[fManager3D->GetNPars()];
}

// -----------------------------------------------
// Collect information on Feeders
// -----------------------------------------------
void ShapeCalculator::GetFeeders(){
  //LOI feeders
  ImportFeeders(ShapeInfoLOI, fManager3D->GetLOIFeeders());
  
  //Contaminant's Feeders
  for(unsigned int i=0; i<ShapeInfoContaminants.size(); i++){
    ImportFeeders(ShapeInfoContaminants[i], &((*(fManager3D->GetContVec()))[i].FeederVec));
  }
  
  //update list for last parameters
  delete[] LastParList;
  LastParList = new Double_t[fManager3D->GetNPars()];
}

// -----------------------------------------------
// import set of Feeders
// -----------------------------------------------
void ShapeCalculator::ImportFeeders(ShapeInfo* SI, vector<FeederStruct> *FeederVec){
  //remove Feeders
  for(unsigned int i=0; i<SI->FeedingPointers.size(); i++){
    if(SI->FedPartHasAngDist[i]){ //fed fraction has own angular distribution
      SI->DeleteAngDist(SI->FedPartAngDists[i]);
    }
    delete SI->FeedingPointers[i];
  }
  SI->FedPartAngDists.clear();
  SI->FedPartDecayFuncs.clear();
  SI->FedPartHasAngDist.clear();
  SI->FeedingTimes.clear();
  SI->FeederNPars.clear();
  SI->FeedingIntensities.clear();
  SI->FeedingPointers.clear();
  
  //import all feeders
  for(unsigned int i=0; i<FeederVec->size(); i++){
    
      //number of fit parameters for this feeder
      SI->FeederNPars.push_back((*FeederVec)[i].npars);
      
      //number of events from this feeder
      Double_t norm;
      if(SessionHandler::getInstance()->GetSInfoPointer()->FeedingInPercent) norm = SI->Norm*(*FeederVec)[i].parlist.start[0]/100.;
      else norm=(*FeederVec)[i].parlist.start[0];
      
      /*cout << "Feeder #" << i+1 << " with " << (*FeederVec)[i].npars << " parameters" << endl;
      for(int p=0; p<(*FeederVec)[i].npars; p++){
	cout << "  par #" << p << ": " << (*FeederVec)[i].parlist.start[p] << endl;
      }  */
      
      ///fed fraction
      //assuming branching ratio of 1 here
      SI->FeedingIntensities.push_back(norm); 
            
      Int_t parOffset=1;
      if((*FeederVec)[i].IsLongLived){
	  SI->FeedingTimes.push_back(-1.);
      }
      else{
	  SI->FeedingTimes.push_back((*FeederVec)[i].parlist.start[parOffset++]);
      }
      
      //angular distribution of the fed fraction
      SI->FedPartHasAngDist.push_back((*FeederVec)[i].HasOwnAngDist);
      if(SI->FedPartHasAngDist.back()){	  
	  //init a new Decay Function, if Feeder is Shortlived
	  if(!(*FeederVec)[i].IsLongLived) SI->FedPartDecayFuncs.push_back(dHandler->GetEmptyFunction(false));
	  else SI->FedPartDecayFuncs.push_back(NULL);
	  
	  //init a new AngDist
	  SI->FedPartAngDists.push_back(new AngDistStruct);
	  
	  SI->FedPartAngDists.back()->Flying = new Double_t *[nThetaBins]; 
	  SI->FedPartAngDists.back()->P2stopped = new Double_t [nThetaBins]; 
	  SI->FedPartAngDists.back()->P4stopped = new Double_t [nThetaBins]; 
	  SI->FedPartAngDists.back()->Stopped = new Double_t [nThetaBins];
	  SI->FedPartAngDists.back()->A20 = (*FeederVec)[i].parlist.start[parOffset++];
	  SI->FedPartAngDists.back()->A40 = (*FeederVec)[i].parlist.start[parOffset++];
	  if(fManager3D->GetPGphiOrder()>=1){
	    SI->FedPartAngDists.back()->A21 = (*FeederVec)[i].parlist.start[parOffset++];
	    SI->FedPartAngDists.back()->A22 = (*FeederVec)[i].parlist.start[parOffset++];
	    if(fManager3D->GetPGphiOrder()==2){
	      SI->FedPartAngDists.back()->A41 = (*FeederVec)[i].parlist.start[parOffset++];
	      SI->FedPartAngDists.back()->A42 = (*FeederVec)[i].parlist.start[parOffset++];
	      SI->FedPartAngDists.back()->A43 = (*FeederVec)[i].parlist.start[parOffset++];
	      SI->FedPartAngDists.back()->A44 = (*FeederVec)[i].parlist.start[parOffset++];
	    }
	  }
	    
	  Double_t cosT;
	  int UsedTbins=mReader->GetTimesBins()+mReader->GetExtTimesBins();
	  
	  for(int i=0; i<nThetaBins; i++){
	      SI->FedPartAngDists.back()->Stopped[i] = 1;
	      cosT=cos(fManager3D->GetTheta(i) * TMath::DegToRad());
	      SI->FedPartAngDists.back()->P2stopped[i]=1.5*pow(cosT,2)-0.5;
	      SI->FedPartAngDists.back()->P4stopped[i]=(35*pow(cosT,4) - 30*pow(cosT,2) + 3)/8;
	      
	      SI->FedPartAngDists.back()->Flying[i]=new Double_t[UsedTbins];
	      for(int j=0;j<UsedTbins;j++){
		SI->FedPartAngDists.back()->Flying[i][j]=1;
	      }
	  }
      }else{
	SI->FedPartAngDists.push_back(SI->AngDist);	//angular distribution same as for the unfed part
	SI->FedPartDecayFuncs.push_back(NULL);
      }
      
      ///feeding transition
      //ShapeInfo object for the feeding transition
      ShapeInfo* FeederShapeInfo = new ShapeInfo((*FeederVec)[i].IsVisible, (*FeederVec)[i].IsLongLived, !(*FeederVec)[i].IsLongLived, false);
      
      //parameters for the feeding transition
      if(FeederShapeInfo->visible){
	FeederShapeInfo->E0 = (*FeederVec)[i].parlist.start[parOffset++];
	FeederShapeInfo->AngDist->A20 = (*FeederVec)[i].parlist.start[parOffset++];
	FeederShapeInfo->AngDist->A40 = (*FeederVec)[i].parlist.start[parOffset++];
	if(fManager3D->GetPGphiOrder()>=1){
	    FeederShapeInfo->AngDist->A21 = (*FeederVec)[i].parlist.start[parOffset++];
	    FeederShapeInfo->AngDist->A22 = (*FeederVec)[i].parlist.start[parOffset++];
	    if(fManager3D->GetPGphiOrder()==2){
	      FeederShapeInfo->AngDist->A41 = (*FeederVec)[i].parlist.start[parOffset++];
	      FeederShapeInfo->AngDist->A42 = (*FeederVec)[i].parlist.start[parOffset++];
	      FeederShapeInfo->AngDist->A43 = (*FeederVec)[i].parlist.start[parOffset++];
	      FeederShapeInfo->AngDist->A44 = (*FeederVec)[i].parlist.start[parOffset++];
	    }
	}
	FeederShapeInfo->Norm = norm;
	if(FeederShapeInfo->ShortLived) FeederShapeInfo->tau = (*FeederVec)[i].parlist.start[1];
	else FeederShapeInfo->tau = -1.;
      }
      SI->FeedingPointers.push_back(FeederShapeInfo);
      
  }
  
  //update list for last parameters
  delete[] LastParList;
  LastParList = new Double_t[fManager3D->GetNPars()];
}

// -----------------------------------------------
// Calculate Angular distribution
// -----------------------------------------------
void ShapeCalculator::CalcAngDist(AngDistStruct *AngDist){
  
  for(int i=0; i<nThetaBins; i++){
    AngDist->Stopped[i]=1 + AngDist->A20*AngDist->P2stopped[i] + AngDist->A40*AngDist->P4stopped[i];
    for(int j=0; j<mReader->GetTimesBins()+mReader->GetExtTimesBins(); j++){
	AngDist->Flying[i][j]=1 + AngDist->A20*mReader->GetLegendreP2(i,j) + AngDist->A40*mReader->GetLegendreP4(i,j);
    }
  }
      
  if((SessionHandler::getInstance()->GetSInfoPointer())->UseSolidAngleForDist){
    //Weight AngDist by solid angles
    for (Int_t i=0;i<nThetaBins;i++) {
	AngDist->Stopped[i]*=mReader->GetOmega(i);
	for(Int_t j=0;j<mReader->GetTimesBins()+mReader->GetExtTimesBins();j++){
	    AngDist->Flying[i][j]*=mReader->GetOmega(i);
	}
    }
  }
}

// -----------------------------------------------
// Print parameters
// -----------------------------------------------
void ShapeCalculator::PrintPars(ShapeInfo* SI){
  cout << "-----------------------------------" << endl;
  cout << "visible=" << SI->visible << endl;
  cout << "shortlived=" << SI->ShortLived << endl;
  cout << "longlived=" << SI->LongLived << endl;
  cout << "stopped=" << SI->Stopped << endl;
  cout << "Norm=" << SI->Norm << endl;
  if(SI->visible) cout << "E0=" << SI->E0 << endl;
  if(SI->visible) cout << "A20=" << SI->AngDist->A20 << endl;
  if(SI->visible) cout << "A40=" << SI->AngDist->A40 << endl;
  if(SI->ShortLived) cout << "tau=" << SI->tau << endl;
  for(unsigned int i=0; i<SI->FeedingIntensities.size(); i++){
    cout << "FEEDER #" << i+1 << ":" << endl;
    cout << "  intensity=" << SI->FeedingIntensities[i] << ", Norm=" << SI->FeedingPointers[i]->Norm << endl;
    cout << "  FeedingTime=" << SI->FeedingTimes[i] << ", tau=" << SI->FeedingPointers[i]->tau << endl;
    
    cout << "  visible=" << SI->FeedingPointers[i]->visible << endl;
    cout << "  shortlived=" << SI->FeedingPointers[i]->ShortLived << endl;
    cout << "  longlived=" << SI->FeedingPointers[i]->LongLived << endl;
    if(SI->FeedingPointers[i]->visible) cout << "E0=" << SI->FeedingPointers[i]->E0 << endl;
    if(SI->FeedingPointers[i]->visible) cout << "A20=" << SI->FeedingPointers[i]->AngDist->A20 << endl;
    if(SI->FeedingPointers[i]->visible) cout << "A40=" << SI->FeedingPointers[i]->AngDist->A40 << endl;
  }
}

// -----------------------------------------------
// Get set of spectra of the fed fractions of a lineshape
// -----------------------------------------------
void ShapeCalculator::GetComponentSpecs(vector<vector<TH1F*> >* SpecVec, int whichShape){
  ShapeInfo* SI;
  
  if(whichShape==0) SI=ShapeInfoLOI;
  else if(whichShape>0 && whichShape <= (int) ShapeInfoContaminants.size()) SI=ShapeInfoContaminants[whichShape-1];
  else return; //nonsense

  //return, if the shape has only one component
  if(SI->FeedingIntensities.size()==0) return;
  
  //define which spectrum to calculate
  CalcWhichShape=whichShape;
  
  SI->NeedsUpdate=true;
  
  //vector for spectra of one component for all angles
  vector<TH1F*> OneSpecVec;
  
  vector<Double_t> origFedIntensities;
  for(unsigned int j=0; j<SI->FeedingPointers.size(); j++){
    origFedIntensities.push_back(SI->FeedingIntensities[j]);
  }
  
  vector<Double_t> origFeederNorms;
  for(unsigned int i=0; i<SI->FeedingPointers.size(); i++){
    origFeederNorms.push_back(SI->FeedingPointers[i]->Norm);
  }
  
  Double_t origNorm = SI->Norm;
  
  //labels
  char title[256];
  char desc[256];
  
  //unfed part
  //set all feeding intensities to zero
  for(unsigned int j=0; j<SI->FeedingPointers.size(); j++){
      SI->FeedingIntensities[j]=0;
  }
  //calculate shape
  //Set ShapeInfo parameters to last parameters from last calculation to have correct response parameters
  SI->ParArr = LastParList;
  CalcDecays(SI); //calc decay functions
  ShapeCalcThreadHandler(nThreads, this);  //calc shapes
  
  //add the background
  *(tempSpec) = *(SI->s3D);
  *(tempSpec) +=  *(BGspec);
  
  //export spectrum to TH1F and push it into OneSpecVec
  OneSpecVec.clear();
  for(int t=0; t<SI->s3D->GetNthetaBins(); t++){
    sprintf(title, "UnFedFraction%i", t);
    sprintf(desc, "UnFedFraction for angle bin %i", t);
    
    OneSpecVec.push_back(HistoHandler::getInstance()->exportSpec(tempSpec, title, desc, t));
  }
  SpecVec->push_back(OneSpecVec);
  
  //loop over Feeders
  SI->Norm=0;	//set unfed fration to zero
  for(unsigned int i=0; i<SI->FeedingPointers.size(); i++){
    
    //set all feeding intensities to zero except for the i-th one
    for(unsigned int j=0; j<SI->FeedingPointers.size(); j++){
      SI->FeedingIntensities[j]=0;
    }
    SI->FeedingIntensities[i]=origFedIntensities[i];
    
  FullUpdate=true;
    
    //force update
    SI->NeedsUpdate=true;
    SI->FeedingPointers[i]->NeedsUpdate = true;
    
    //clear decay function
    dHandler->ClearFunc(SI->dFunc);
    
    //calculate shape for i-th fed fraction
    CalcDecays(SI); //calc decay functions
    ShapeCalcThreadHandler(nThreads, this);  //calc shapes
    
    //add the background
    *(tempSpec) = *(SI->s3D);
    *(tempSpec) +=  *(BGspec);
    
    //export spectrum to TH1F and push it into OneSpecVec
    OneSpecVec.clear();
    for(int t=0; t<SI->s3D->GetNthetaBins(); t++){
      sprintf(title, "FedFraction%i%i", i+1, t);
      sprintf(desc, "FedFraction %i for angle bin %i", i+1, t);
      
      OneSpecVec.push_back(HistoHandler::getInstance()->exportSpec(tempSpec, title, desc, t));
    }
    SpecVec->push_back(OneSpecVec);
  }  
  
  //re-set norms and feeding intensities
  for(unsigned int j=0; j<SI->FeedingPointers.size(); j++){
    SI->FeedingIntensities[j] = origFedIntensities[j];
    SI->FeedingPointers[j]->Norm = origFedIntensities[j];
  }
  SI->Norm = origNorm;
  CalcDecays(SI); //calc decay functions
  
  //reset to calculation of all shapes
  CalcWhichShape=-1;
  
  //force full calculation of lineshapes on the next call
  FullUpdate=true;

//   CalcShapes(LastParList);

}

// -----------------------------------------------
// Some Getters
// -----------------------------------------------
DopplerShiftDist* ShapeCalculator::GetLOIsDist(int i){return ShapeInfoLOI->sDist[i];};

gammaSpec* ShapeCalculator::GetLOIspec(){return ShapeInfoLOI->s3D;};

gammaSpec* ShapeCalculator::GetContSpec(int i){return ShapeInfoContaminants[i]->s3D;};

gammaSpec* ShapeCalculator::GetBGspec(){return BGspec;};

Double_t* ShapeCalculator::GetLastPars(){return LastParList;};

/// ////////////////////////////// ///
/// FUNCTION CALLED BY NEW THREADS ///
/// ////////////////////////////// ///

// -----------------------------------------------
// Sorting Thread
// -----------------------------------------------
void ShapeCalcThread::ThreadFunc(){
    //lineshape calculation task
    
    if(sc->CalcWhichShape == -1){	//all shapes
	//LOI
	ShapeCalcTask sct(sc->ShapeInfoLOI, thetaBin, (sc->NeedCalcAngle[thetaBin] || sc->NeedFullUpdate()));
	//Contaminants
	for(unsigned int i=0; i<sc->ShapeInfoContaminants.size(); i++){
	  ShapeCalcTask sct(sc->ShapeInfoContaminants[i], thetaBin, (sc->NeedCalcAngle[thetaBin] || sc->NeedFullUpdate()));
	}
    }else if(sc->CalcWhichShape == 0){	//LOI only
      //LOI
	ShapeCalcTask sct(sc->ShapeInfoLOI, thetaBin, true);
    }else{	//only one contaminant
	if(sc->CalcWhichShape<0 || sc->CalcWhichShape > (int) sc->ShapeInfoContaminants.size()) return; //nonsense number
	ShapeCalcTask sct(sc->ShapeInfoContaminants[sc->CalcWhichShape-1], thetaBin, true);
    }
      
    //announce that thread is done
    mtx_thread->lock(); 
	sch->nActThreads--;
    mtx_thread->unlock(); 
    
    pthread_exit(NULL);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

ShapeCalcThread::~ShapeCalcThread(){
  
}

/// ////////////////////////// ///
/// CLASS FOR HANDLING THREADS ///
/// ////////////////////////// ///

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

int ShapeCalcThreadHandler::GetNActThreads(){
  //has to be thread-safe
  int a;
  mtx_thread.lock();	
    a=nActThreads;
  mtx_thread.unlock();	
  
  return a;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

ShapeCalcThreadHandler::ShapeCalcThreadHandler(int nT, ShapeCalculator* SC):nThreads(nT), sc(SC){
  
  FitManager3D* fManager3D = FitManager3D::getInstance();
  
  nActThreads=0;
  
  //Check for excluded angles
  unfinishedJobVec.clear();
  for(int i=0; i<fManager3D->GetThetaBins(); i++){
      if(!fManager3D->IsExcluded(i)){
	unfinishedJobVec.push_back(new ShapeCalcJob());
	unfinishedJobVec.back()->thetaBin = i;
	unfinishedJobVec.back()->sch = this;
	unfinishedJobVec.back()->sc = sc;
	unfinishedJobVec.back()->mtx_t = &mtx_thread;
	unfinishedJobVec.back()->mtx_c = &mtx_cout;
      }
  }
  
  nJobs = (int) unfinishedJobVec.size();
   
  int nextJob=nJobs;
  int rc;
  int thisJobNumber;
  
  //start all jobs
  while(nextJob){
      
	if(GetNActThreads()<nThreads){	//free thread available?
	    mtx_thread.lock();
	      //remove available thread from list
	      nActThreads++;
	      thisJobNumber=--nextJob;
	      
	  
	      //start new thread
	      ShapeCalcThread* scThread = new ShapeCalcThread(unfinishedJobVec[thisJobNumber]);
	      ThreadVec.push_back(scThread);
	      
	      //start thread
	      rc = scThread->StartThread();
	      if (rc){
		printf("Error: unable to start job #%i, Error=%i",thisJobNumber, rc);
		handle_error_en(rc, "pthread_create");
		exit(-1);
	      }
	      
	    mtx_thread.unlock();	//don't need cout / cerr any more
	}
  }
  
  
  //wait for all threads to finish
  for(unsigned int i=0; i<ThreadVec.size(); i++){
    ThreadVec[i]->WaitForThread();
  }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

ShapeCalcThreadHandler::~ShapeCalcThreadHandler(){
  for(unsigned int i=0; i<unfinishedJobVec.size(); i++){
    delete unfinishedJobVec[i];
  }
  unfinishedJobVec.clear();
  
  for(unsigned int i=0; i<ThreadVec.size(); i++){
    delete ThreadVec[i];
  }
  ThreadVec.clear();
}



