/// ****************************************************************
/// ** FILE: fitmanager2D.cxx
/// ** Manages the fit of lineshapes to experimental data, holds and
/// ** manages fit parameters
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#include <iostream>
#include <fstream>
#include <sstream>
#include <cstdlib>
#include <string>
#include <algorithm>

#include "fitmanager3D.h"
#include "shapeCalculator.h"

#include "rootapp.h"
#include "TVirtualFitter.h"
#include "TFitter.h"

#include "time.h"

using std::ios;
using namespace std;

FitManager3D* FitManager3D::fFitter = 0;

int FitManager3D::n_RespFuncTypes = 12;
  
FitManager3D* FitManager3D::getInstance()
{
    if(!fFitter) {
        fFitter = new FitManager3D();
    }
    return fFitter;
}
 
//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

FitManager3D::FitManager3D(){
  
    //pointers to instances of the other singleton classes
    histo = HistoHandler::getInstance();    
    sHandler = SessionHandler::getInstance();
    reader = MatrixReader::getInstance();
    rApp = sHandler->GetRApp();
    FTracker = NULL;
    FStatus = NULL;
    
    //Shape Calculator
    SCalc = NULL;

    BGfitCurTbin = 0;
    BGfitCurRegion = 0;
    ThetaBins=0;
    BGdata = NULL;
        
    ExcludedAngles = NULL;
    dataExp = NULL;
    dataExpErr = NULL;
    SumSpec = NULL;
    bg_onetheta = NULL;
    
    detPar_description = NULL;
    
    /// energy alignment
	n_pars_alignment=0;
    
    /// Lineshape function
        
        n_pars_shape_shortlived = 3;
	par_description_shortlived = new char*[n_pars_shape_shortlived];
        par_description_shortlived[0]=(char*)"Gamma E0 [keV]";
        par_description_shortlived[1]=(char*)"No. of events";
        par_description_shortlived[2]=(char*)"Lifetime [ps]";
	
        n_pars_shape_longlived = 2;
	par_description_longlived = new char*[n_pars_shape_longlived];
        par_description_longlived[0]=(char*)"Gamma E0 [keV]";
        par_description_longlived[1]=(char*)"No. of events";
	
        n_pars_shape_stopped = 2;
	par_description_stopped = new char*[n_pars_shape_stopped];
        par_description_stopped[0]=(char*)"Gamma E0 [keV]";
        par_description_stopped[1]=(char*)"No. of events";
	
    /// Angular distribution function
	
	n_pars_angDist = 2;
	par_description_AngDist = new char*[8];
        par_description_AngDist[0]=(char*)"AngDist A20";
        par_description_AngDist[1]=(char*)"AngDist A40";
        par_description_AngDist[2]=(char*)"AngDist a21";
        par_description_AngDist[3]=(char*)"AngDist a22";
        par_description_AngDist[4]=(char*)"AngDist a41";
        par_description_AngDist[5]=(char*)"AngDist a42";
        par_description_AngDist[6]=(char*)"AngDist a43";
        par_description_AngDist[7]=(char*)"AngDist a44";
	
    /// Detector Response-Function
    
        RespFunctype_description = new char*[n_RespFuncTypes];
        RespFunctype_description[0] = (char*)"Gaussian";
        RespFunctype_description[1] = (char*)"Gaussian + Low-E Tail (GAMANAL)";    
        RespFunctype_description[2] = (char*)"Gaussian + Low-E Tail (HYPERMET)";
        RespFunctype_description[3] = (char*)"Gaussian + step-function";
        RespFunctype_description[4] = (char*)"Gaussian + step-function + Low-E Tail (GAMANAL)";    
        RespFunctype_description[5] = (char*)"Gaussian + step-function + Low-E Tail (HYPERMET)";
	
        RespFunctype_description[6] = (char*)"Gaussian, width by Energy";
        RespFunctype_description[7] = (char*)"Gaussian + Low-E Tail (GAMANAL), width by Energy";    
        RespFunctype_description[8] = (char*)"Gaussian + Low-E Tail (HYPERMET), width by Energy";
        RespFunctype_description[9] = (char*)"Gaussian + step-function, width by Energy";
        RespFunctype_description[10] = (char*)"Gaussian + step-function + Low-E Tail (GAMANAL), width by Energy";    
        RespFunctype_description[11] = (char*)"Gaussian + step-function + Low-E Tail (HYPERMET), width by Energy";
        
        n_parsResp = new int[n_RespFuncTypes];
	//one will be added, if response function includes a step-function (variable RespFunc_step)
	//another one will be added, if peak width is function on energy (w=w0 + w1*sqrt(E))
        n_parsResp[0]=1;        //Gaussian
        n_parsResp[1]=4;        //Gaussian + Low-E Tail
        n_parsResp[2]=4;        //Gaussian + Low-E Tail + Step-Function
        n_parsResp[3]=2;        //Gaussian + step-function
        n_parsResp[4]=5;        //Gaussian + step-function + Low-E Tail
        n_parsResp[5]=5;        //Gaussian + step-function + Low-E Tail + Step-Function
        
        n_parsResp[6]=2;        //Gaussian, width by Energy
        n_parsResp[7]=5;        //Gaussian + Low-E Tail, width by Energy
        n_parsResp[8]=5;        //Gaussian + Low-E Tail + Step-Function, width by Energy
        n_parsResp[9]=3;        //Gaussian + step-function, width by Energy
        n_parsResp[10]=6;        //Gaussian + step-function + Low-E Tail, width by Energy
        n_parsResp[11]=6;        //Gaussian + step-function + Low-E Tail + Step-Function, width by Energy
        
        n_pars_resp_max = 6;	//one extra for the step-function height
        
        respPar_description = new char**[n_RespFuncTypes];
        for(int i=0; i<n_RespFuncTypes; i++){
         respPar_description[i]=new char*[n_parsResp[i]+1];      
        }
        
        // without step-function, without energy-dependent width
        respPar_description[0][0]=(char*)"Resolution FWHM";
                
        respPar_description[1][0]=(char*)"Resolution FWHM";
        respPar_description[1][1]=(char*)"Tail Area";
        respPar_description[1][2]=(char*)"Tail Steepness";
        respPar_description[1][3]=(char*)"PeakAsymmetry";
        
        respPar_description[2][0]=(char*)"Resolution FWHM";
        respPar_description[2][1]=(char*)"Tail Area";
        respPar_description[2][2]=(char*)"Tail Steepness";
        respPar_description[2][3]=(char*)"Tail Diffuseness";
	
	//with step-function, without energy-dependent width
        respPar_description[3][0]=(char*)"Resolution FWHM";
        respPar_description[3][1]=(char*)"Step-function Height";
                
        respPar_description[4][0]=(char*)"Resolution FWHM";
        respPar_description[4][1]=(char*)"Tail Area";
        respPar_description[4][2]=(char*)"Tail Steepness";
        respPar_description[4][3]=(char*)"PeakAsymmetry";
        respPar_description[4][4]=(char*)"Step-function Height";
        
        respPar_description[5][0]=(char*)"Resolution FWHM";
        respPar_description[5][1]=(char*)"Tail Area";
        respPar_description[5][2]=(char*)"Tail Steepness";
        respPar_description[5][3]=(char*)"Tail Diffuseness";
        respPar_description[5][4]=(char*)"Step-function Height";
	
        // without step-function, with energy-dependent width
        respPar_description[6][0]=(char*)"Resolution FWHM w0";
        respPar_description[6][1]=(char*)"Resolution FWHM w1";
                
        respPar_description[7][0]=(char*)"Resolution FWHM w0";
        respPar_description[7][1]=(char*)"Resolution FWHM w1";
        respPar_description[7][2]=(char*)"Tail Area";
        respPar_description[7][3]=(char*)"Tail Steepness";
        respPar_description[7][4]=(char*)"PeakAsymmetry";
        
        respPar_description[8][0]=(char*)"Resolution FWHM w0";
        respPar_description[8][1]=(char*)"Resolution FWHM w1";
        respPar_description[8][2]=(char*)"Tail Area";
        respPar_description[8][3]=(char*)"Tail Steepness";
        respPar_description[8][4]=(char*)"Tail Diffuseness";
	
	//with step-function, with energy-dependent width
        respPar_description[9][0]=(char*)"Resolution FWHM w0";
        respPar_description[9][1]=(char*)"Resolution FWHM w1";
        respPar_description[9][2]=(char*)"Step-function Height";
                
        respPar_description[10][0]=(char*)"Resolution FWHM w0";
        respPar_description[10][1]=(char*)"Resolution FWHM w1";
        respPar_description[10][2]=(char*)"Tail Area";
        respPar_description[10][3]=(char*)"Tail Steepness";
        respPar_description[10][4]=(char*)"PeakAsymmetry";
        respPar_description[10][5]=(char*)"Step-function Height";
        
        respPar_description[11][0]=(char*)"Resolution FWHM w0";
        respPar_description[11][1]=(char*)"Resolution FWHM w1";
        respPar_description[11][2]=(char*)"Tail Area";
        respPar_description[11][3]=(char*)"Tail Steepness";
        respPar_description[11][4]=(char*)"Tail Diffuseness";
        respPar_description[11][5]=(char*)"Step-function Height";
    
    n_pars_det=1;       //# fit parameters for detector response description (will be modified when number of angular bins is known)
    n_pars_bg=0;        //# fit parameters for background (will be modified by number of angular bins and polynomial order for the distinct BG's)
    
    nPars=n_pars_det + n_pars_shape_shortlived + n_pars_angDist;   //total number of fit parameters, for the LOI only
    lastNPars=0;        
    nFitBins=1;
    
    CancelFit=false;
    ShowShapeAtFit=false;
    FitFramePlotWindow=NULL;
    
    //Minuit Fitter-Object
    minuit = new TMinuit(1024);
    minuit->SetFCN(pFitFCN);
    minuit->Command("SET NOGradient");
    
    //BG-Fitter object
    BGFitter = TVirtualFitter::Fitter(0, 50);
    
    //number of threads to be used for calculating the lineshape
    //init with zero, will be set to a useful number when data is loaded
    nThreadsShape = 0;
    
    //maximum multipole order for particle-gamma angular correlation in phi
    PGphiOrder=0;
    
    //Initialize parameter list for current lineshape of interest
    InitParList(&FitParlist, n_pars_shape_shortlived + n_pars_angDist);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

FitManager3D::~FitManager3D(){
  
  // delete every contaminant
  while(ContList.size()){
    RemoveContaminant(0);
  };
 
  if(detPar_description) delete[] detPar_description;
  
  for(int i=0; i<n_RespFuncTypes; i++){
     delete[] respPar_description[i];
  }
  
  delete[] respPar_description;
  delete[] RespFunctype_description;
  delete[] n_parsResp;
  
  delete[] par_description_shortlived;
  delete[] par_description_longlived;
  delete[] par_description_stopped;
  delete[] par_description_AngDist;
  
  if(BGdata) delete BGdata;
  
  BGparlist.start.clear();
  BGparlist.prec.clear();
  BGparlist.fixed.clear();
  BGparlist.range.clear();
  BGparlist.rangeHI.clear();
  BGparlist.rangeLO.clear();
  BGparlist.bgo.clear();
  
  DeleteParList(&FitParlist);
  
  DeleteParList(&DetParList);
  
  DeleteParList(&CommonParList);
  
  DeleteParList(&AlignmentParList);
  
  if(dataExp) delete dataExp;
  if(dataExpErr) delete dataExpErr;
  if(SumSpec) delete SumSpec;
  if(bg_onetheta) delete bg_onetheta;  
  
  delete histo;  
  
  delete minuit;
  
  fFitter = 0;
  
  if(SCalc) delete SCalc;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitManager3D::ConstructCommonParList(){
  
  if(lastNPars != nPars){ //NEW SIZE FOR COMMON PAR LIST
	  InitParList(&CommonParList, nPars);
  }
  
  Int_t parcount = 0;
  
  //parameters for energy alignment
  if(sHandler->GetSInfoPointer()->SimFitAlignment){
    for(int i=0; i<n_pars_alignment; i++){
      CopyPar(&CommonParList, i+parcount, &AlignmentParList, i);
    }
    parcount+=ThetaBins;
  }
  
  //parameters for detector properties
  for(int i=0; i<n_pars_det; i++){
    CopyPar(&CommonParList, i+parcount, &DetParList, i);
  }
  parcount+=n_pars_det;
  
  //parameters for the background
  for(int i=0; i<n_pars_bg; i++){
     CommonParList.start[i+parcount]=BGparlist.start[BGparsLUT[i][0]][BGparsLUT[i][1]-1][BGparsLUT[i][2]];
     CommonParList.prec[i+parcount]=BGparlist.prec[BGparsLUT[i][0]][BGparsLUT[i][1]-1][BGparsLUT[i][2]];
     CommonParList.fixed[i+parcount]=BGparlist.fixed[BGparsLUT[i][0]][BGparsLUT[i][1]-1][BGparsLUT[i][2]];
     CommonParList.range[i+parcount]=BGparlist.range[BGparsLUT[i][0]][BGparsLUT[i][1]-1][BGparsLUT[i][2]];
     CommonParList.rangeHI[i+parcount]=BGparlist.rangeHI[BGparsLUT[i][0]][BGparsLUT[i][1]-1][BGparsLUT[i][2]];
     CommonParList.rangeLO[i+parcount]=BGparlist.rangeLO[BGparsLUT[i][0]][BGparsLUT[i][1]-1][BGparsLUT[i][2]];
  }
  parcount += n_pars_bg;
  
  ///parameters for lineshape of interest
  for(int i=0; i<n_pars_shape_shortlived+n_pars_angDist; i++){
    CopyPar(&CommonParList, i+parcount, &FitParlist, i);
  }
  parcount += n_pars_shape_shortlived+n_pars_angDist;
  
  //feeders for LOI
  for(unsigned int f=0; f<GetLOIFeeders()->size(); f++){
    for(int i=0; i<(*GetLOIFeeders())[f].npars; i++){
      CopyPar(&CommonParList, i+parcount, &((*GetLOIFeeders())[f].parlist), i);
    }
    parcount+=(*GetLOIFeeders())[f].npars;
  }
  
  ///parameters for contaminants  
  for(vector<ContaminantsStruct>::iterator c= ContList.begin() ; c<ContList.end(); c++){
    for(int i=0; i<c->npars; i++){
      CopyPar(&CommonParList, i+parcount, &((*c).parlist), i);
    }
    parcount+=c->npars;
    //feeders for Contaminant
    for(unsigned int f=0; f<(*c).FeederVec.size(); f++){
      for(int i=0; i<((*c).FeederVec)[f].npars; i++){
	CopyPar(&CommonParList, i+parcount, &(((*c).FeederVec)[f].parlist), i);
      }
      parcount+=((*c).FeederVec)[f].npars;
    }
  }
   
  lastNPars=nPars;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitManager3D::DistributeCommonParList(parameterlist plist){
  Int_t parcount = 0;
  
  //parameters for energy alignment
  if(sHandler->GetSInfoPointer()->SimFitAlignment){
    for(int i=0; i<n_pars_alignment; i++){
      CopyPar(&AlignmentParList, i, &plist, i+parcount);
      Alignment[i]=AlignmentParList.start[i];
    }
    parcount+=n_pars_alignment;
  }
  
  //detector properties
  for(int i=0; i<n_pars_det; i++){
    CopyPar(&DetParList, i, &plist, i+parcount);
  }
  parcount += n_pars_det;
  
  //parameters for the background 
  for(int i=0; i<n_pars_bg; i++){
    BGparlist.start[BGparsLUT[i][0]][BGparsLUT[i][1]-1][BGparsLUT[i][2]]=plist.start[i+parcount];
    BGparlist.prec[BGparsLUT[i][0]][BGparsLUT[i][1]-1][BGparsLUT[i][2]]=plist.prec[i+parcount];
    BGparlist.fixed[BGparsLUT[i][0]][BGparsLUT[i][1]-1][BGparsLUT[i][2]]=plist.fixed[i+parcount];
    BGparlist.range[BGparsLUT[i][0]][BGparsLUT[i][1]-1][BGparsLUT[i][2]]=plist.range[i+parcount];
    BGparlist.rangeHI[BGparsLUT[i][0]][BGparsLUT[i][1]-1][BGparsLUT[i][2]]=plist.rangeHI[i+parcount];
    BGparlist.rangeLO[BGparsLUT[i][0]][BGparsLUT[i][1]-1][BGparsLUT[i][2]]=plist.rangeLO[i+parcount];
  }
  parcount+=n_pars_bg;
  
  //lineshape of interest
  for(int i=0; i<n_pars_shape_shortlived+n_pars_angDist; i++){
    CopyPar(&FitParlist, i, &plist, i+parcount);
  }
  parcount += n_pars_shape_shortlived+n_pars_angDist;
  
  //LOI feeders
  for(unsigned int f=0; f<GetLOIFeeders()->size(); f++){
    for(int i=0; i<(*GetLOIFeeders())[f].npars; i++){
	CopyPar(&((*GetLOIFeeders())[f].parlist), i, &plist, i+parcount);
    }
    parcount+=(*GetLOIFeeders())[f].npars;
  }
  
  //contaminants   (parcount already counted up by the loop over LOI feeders)
  for(vector<ContaminantsStruct>::iterator c= ContList.begin() ; c< ContList.end(); c++){
    for(int i=0; i<c->npars; i++){
	CopyPar(&((*c).parlist), i, &plist, i+parcount);
    }
    parcount+=c->npars;  
    
    //feeders for Contaminant
    for(unsigned int f=0; f<(*c).FeederVec.size(); f++){
      for(int i=0; i<((*c).FeederVec)[f].npars; i++){
	CopyPar(&(((*c).FeederVec)[f].parlist), i, &plist, i+parcount);
      }
      parcount+=((*c).FeederVec)[f].npars;
    }
  }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitManager3D::PrintPars(){
 int parOffset=0;
 
 cout << "List of Parameters:" << endl;
 
 //parameters for energy alignment
  if(sHandler->GetSInfoPointer()->SimFitAlignment){
    cout << "------------------------"<<endl;
    cout << "Energy alignment:" << endl;
    for(int i=0; i<n_pars_alignment; i++){
      cout << "   ("<<i<<").start = "<<AlignmentParList.start[i] << "   Common["<<i<<"] = "  << CommonParList.start[i+parOffset];
      if(CommonParList.fixed[i+parOffset]) cout << " F ";
      if(CommonParList.range[i+parOffset]) cout << " R ";
      cout << endl;
    }
    parOffset+=n_pars_alignment;
  }
 
  //parameters for detector properties (response functions)
  cout << "------------------------"<<endl;
  cout << "Detector properties:" << endl;
  for(int i=0; i<n_pars_det; i++){
  //     cout << detPar_description[i] << endl;
      cout << "   ("<<i<<").start = "<<DetParList.start[i] << "   Common["<<i+parOffset<<"] = "  << CommonParList.start[i+parOffset];
      if(CommonParList.fixed[i+parOffset]) cout << " F ";
      if(CommonParList.range[i+parOffset]) cout << " R ";
      cout << endl;
  }
  parOffset+=n_pars_det;
    
  //parameters for the background 
  cout << "BACKGROUND parameters:"<<endl;
  cout << "------------------------" << endl;
  cout << "------------------------" << endl;
  for(int i=0; i<n_pars_bg; i++){
    cout << "  bg[" << BGparsLUT[i][0] <<"]["<<BGparsLUT[i][1]<< "]["<<BGparsLUT[i][2]<< "] = " <<BGparlist.start[BGparsLUT[i][0]][BGparsLUT[i][1]-1][BGparsLUT[i][2]];
    if(BGparlist.fixed[BGparsLUT[i][0]][BGparsLUT[i][1]-1][BGparsLUT[i][2]]) cout << " F ";
    if(BGparlist.range[BGparsLUT[i][0]][BGparsLUT[i][1]-1][BGparsLUT[i][2]]) cout << " R ";
     cout << " = Common["<<i+parOffset<<"] = "  << CommonParList.start[i+parOffset];
    if(CommonParList.fixed[i+parOffset]) cout << " F ";
    if(CommonParList.range[i+parOffset]) cout << " R ";
    cout << endl;
  }
 parOffset+=n_pars_bg;
 
 cout << "LINESHAPE of interest:" <<endl;
 cout << "------------------------" << endl;
 cout << "------------------------" << endl;
 for(int i=0; i<n_pars_shape_shortlived+n_pars_angDist; i++){
    cout << "   ("<<i<<").start = "<<FitParlist.start[i] << "   Common["<<i+parOffset<<"] = "  << CommonParList.start[i+parOffset];
    if(CommonParList.fixed[i+parOffset]) cout << " F ";
    if(CommonParList.range[i+parOffset]) cout << " R ";
    cout << endl;   
 } 
 parOffset+=n_pars_shape_shortlived+n_pars_angDist;
 
 if(!LOIFeederList.size()) cout << " NO FEEDERS" << endl;
 for(unsigned int f=0; f<LOIFeederList.size(); f++){
   cout << "	Feeder "<<f+1<<"/" << LOIFeederList.size() << endl;
   cout << "	------------------------" << endl;
   for(int i=0; i<LOIFeederList[f].npars; i++){
    cout << "	("<<i<<").start = "<<LOIFeederList[f].parlist.start[i] << "   Common["<<i+parOffset<<"] = "  << CommonParList.start[i+parOffset];
    if(CommonParList.fixed[i+parOffset]) cout << " F ";
    if(CommonParList.range[i+parOffset]) cout << " R ";
    cout << endl;   
   }
    parOffset+=LOIFeederList[f].npars;
   cout << endl;
  }
 
 int contcount=0;
 for(vector<ContaminantsStruct>::iterator c= ContList.begin() ; c< ContList.end(); c++){
   contcount++;
          cout << "CONTAMINANT #" << contcount<<": " <<endl;
          cout << "------------------------" << endl;
          cout << "------------------------" << endl;
          for(int i=0; i<(*c).npars; i++){
            cout << "   Cont " <<contcount<<" ("<<i<<").start = " << (*c).parlist.start[i] << " Common["<<parOffset+i<<"] = "  << CommonParList.start[parOffset+i];
	    if(CommonParList.fixed[parOffset+i]) cout << " F ";
	    if(CommonParList.range[parOffset+i]) cout << " R ";
	    cout << endl;
          
          }     
          parOffset+=(*c).npars;
	  if(!(*c).FeederVec.size()) cout << " NO FEEDERS" << endl;
	  for(unsigned int f=0; f<(*c).FeederVec.size(); f++){
	    cout << "	Feeder "<<f+1<<"/" << (*c).FeederVec.size() << endl;
	    cout << "	------------------------" << endl;
	    for(int i=0; i<(*c).FeederVec[f].npars; i++){
	      cout << "	("<<i<<").start = "<<(*c).FeederVec[f].parlist.start[i] << "   Common["<<i+parOffset<<"] = "  << CommonParList.start[i+parOffset];
	      if(CommonParList.fixed[i+parOffset]) cout << " F ";
	      if(CommonParList.range[i+parOffset]) cout << " R ";
	      cout << endl;   
	    }
	    parOffset+=(*c).FeederVec[f].npars;
	    cout << endl;
	  }
  }
 
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitManager3D::CheckForNewPars(const vector<Double_t> par){ 
  //generate array of Doubles with fit parameters
  Double_t* parlist = new Double_t[nPars]; 
  for(int i=0; i<nPars; i++) parlist[i] = CommonParList.start[i];
  
  CheckForNewPars(parlist);
  
  delete parlist;
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitManager3D::CheckForNewPars(const Double_t* par){ 
  //forward demand for full update to ShapeCalculator
  if(FunctionRefresh) SCalc->ForceFullUpdate();
  //update lineshape
  SCalc->CalcShapes(par);
  //reset FunctionRefresh
  FunctionRefresh = false;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitManager3D::RebuildSCalc(){
  //don't do anything if SCalc object wasn't initialized yet
  if(!SCalc) return;
  
  //Create new Instance of ShapeCalculator
  delete SCalc;
  SCalc = new ShapeCalculator(nThreadsShape);
  //update contaminants and feeders
  SCalc->GetContaminants();
  SCalc->GetFeeders();
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitManager3D::GetComponents(vector<vector<TH1F*> >* SpecVec){
    for(unsigned int i=0; i<SpecVec->size(); i++){
      for(unsigned int j=0; j<(*SpecVec)[i].size(); j++){
        delete (*SpecVec)[i][j];
      }
      (*SpecVec)[i].clear();
    }
    SpecVec->clear();
    
    //LOI
    SCalc->GetComponentSpecs(SpecVec, 0); 
    
    //Contaminants
    if(ContList.size()){
       for(unsigned int i=0; i<ContList.size(); i++){
	 SCalc->GetComponentSpecs(SpecVec, i+1); 
       }
    }
} 

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitManager3D::GetSingleShapeHistos(vector<vector<TH1F*> >* SpecVec){
   for(unsigned int i=0; i<SpecVec->size(); i++){
      for(unsigned int j=0; j<(*SpecVec)[i].size(); j++){
        delete (*SpecVec)[i][j];
      }
      (*SpecVec)[i].clear();
    }
    SpecVec->clear();
    
    gammaSpec* TempSpec = new gammaSpec(SCalc->GetLOIspec());  //use copy constructor to create temporary spectrum;
    
    char desc[256];
    char title[256];
    
    //LOI
    (*TempSpec)=*(SCalc->GetLOIspec());
    (*TempSpec)+=*(SCalc->GetBGspec());
  
    
    vector<TH1F*> emptyVec;
    for(int t=0; t<ThetaBins; t++){
      sprintf(title, "LOI%i", t+1);
      sprintf(desc, "LOI for angle bin %i", t+1);
      TH1F* thisHist = histo->exportSpec(TempSpec, title, desc, t);
      emptyVec.push_back(thisHist);
    }
    SpecVec->push_back(emptyVec);
    
    
    if(ContList.size()){
       for(unsigned int i=0; i<ContList.size(); i++){
            (*TempSpec)=*(SCalc->GetContSpec(i));
	    (*TempSpec)+=*(SCalc->GetBGspec());
	  
	    
	    vector<TH1F*> emptyVec;
	    for(int t=0; t<ThetaBins; t++){
	      sprintf(title, "Contaminant%i%i", i+1, t+1);
	      sprintf(desc, "Contaminant %i for angle bin %i", i+1, t+1);
	      TH1F* thisHist = histo->exportSpec(TempSpec, title, desc, t);
	      emptyVec.push_back(thisHist);
	    }
	    SpecVec->push_back(emptyVec);
       }
    }

    delete TempSpec;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

Int_t FitManager3D::GetNBGFitRegions(Int_t theta, Int_t region){
  if(BGFitRegions[theta].size() < 2) return 0;
  if(BGregions[theta].size()==0) return Int_t(BGFitRegions[theta].size()/2.);
  else{
    Int_t counter=0;
    
    Double_t regionMin, regionMax;
    regionMin=Emin;
    if(region>1) regionMin=BGregions[theta][region-2];
    if(static_cast<unsigned int>(region) <= BGregions[theta].size()) regionMax=BGregions[theta][region-1];
    else regionMax=Emax;
    
    for(unsigned int i=0; i<BGFitRegions[theta].size()-1; i+=2){
	if(BGFitRegions[theta][i] > regionMax){
	  return counter;
	}
	if(BGFitRegions[theta][i+1]>regionMin && BGFitRegions[theta][i] < regionMax){
	  counter++;
	}
    }
    
    return counter;
  }
}
  
//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitManager3D::FitBG(gammaSpec* spec, int tbin, int region, bool verbose){
    
    Double_t regionEMin = Emin;
    Double_t regionEMax = Emax;
    bool apply=false;
    
    if(region>1) regionEMin = BGregions[tbin][region-2];
    if(static_cast<unsigned int>(region) <= BGregions[tbin].size()) regionEMax = BGregions[tbin][region-1];
  
    if(BGdata) delete BGdata;
    BGdata = histo->exportSpecErr(dataExp, dataExpErr, "bgdat", "BG Data", tbin);
    BGfitCurTbin=tbin;
    BGfitCurRegion=region;
    TF1* bgfunc = new TF1("bgFunc", pBGFunc_from3D, Emin, Emax, (BGparlist.bgo)[tbin][region-1]+1);
    //need dynamic array with parameters
    Double_t ParArray[(BGparlist.bgo)[tbin][region-1]+1];
    for(int i=0; i<(BGparlist.bgo)[tbin][region-1]+1; i++){
	ParArray[i]=(BGparlist.start)[tbin][region-1][i];
    }
    
    bgfunc->SetParameters(ParArray);
    TFitResultPtr fitRpointer=BGdata->Fit(bgfunc, "QNS", "", regionEMin, regionEMax); //Options: L for using likelyhood function instead of chisquare, Q for minimal console output, N for neither storing nor drawing the resulting function, S for returning the fit result pointer
    TMatrixDSym CovMat = fitRpointer->GetCovarianceMatrix();
    Int_t fitResult = int(fitRpointer);
    
    if(fitResult==0){ //fit successfull
	  
          if(verbose){
	      char tmp[100];
	      sprintf(tmp, "Fit successfull with Chi2=%.2e. (Chi2/NDF=%.2e)", bgfunc->GetChisquare(),  bgfunc->GetChisquare()/bgfunc->GetNDF());
	      new ShowMessage(0,0, tmp);
	  }
          apply=true;
    }else if(fitResult<0){
          bool dec;
          new ShowYesNo(sHandler->GetClRoot(), sHandler->GetSWin(),(char*)"An error not connected with the\nminimization procedure occured\n\nMaybe a wrong function is used?\nBad start values?\n \nDo you want to use the results anyways?",dec);
          if(dec){
                
		apply=true;
          }
    }else if(fitResult>0){
          int impErr=int(fitResult/1000);
          int hessErr=int((fitResult-(1000*impErr))/100);
          int minosErr=int((fitResult - (1000*impErr) - (100*hessErr))/10);
          int migradErr=int(fitResult - (1000*impErr) - (100*hessErr) - (10*minosErr));
          string mess;
          if(verbose) mess = "A problem with the following task(s) occured:\n\n";
          else{
	    mess = "At polar angle bin " + stringify(tbin+1) + " in BG region " + stringify(region) + ":\n" + "A problem with the following task(s) occured:\n\n";
	  }
          if(impErr) mess.append("The 'improve Result' - routine\n");
          if(hessErr) mess.append("The error calculation via the Hesse matrix\n");
          if(minosErr) mess.append("The 'Minos'-routine\n");
          if(migradErr) mess.append("The 'Migrad'-routine\n");
          mess.append("\nDo you want to continue anyways?");
          
          bool dec;
          new ShowYesNo(sHandler->GetClRoot(), sHandler->GetSWin(),const_cast<char*>(mess.c_str()),dec);
          if(dec){
                apply=true;  
          }
    }
    
    if(apply){
	  //read parameters
          bgfunc->GetParameters(ParArray);
	  //write parameters & errors
	  for(int i=0; i<(BGparlist.bgo)[tbin][region-1]+1; i++){
	      (BGparlist.start)[tbin][region-1][i]=ParArray[i];
              (BGparlist.prec)[tbin][region-1][i]=CovMat[i][i];
          }
	  ConstructCommonParList();
	  
	  //generate array of Doubles with fit parameters
	  Double_t* parlist = new Double_t[nPars]; 
	  for(int i=0; i<nPars; i++) parlist[i] = CommonParList.start[i];
	  
	  SCalc->CalcBG(tbin, region, parlist);
	  bg_onetheta->CopyByAngle(0, SCalc->GetBGspec(), tbin);
	  
	  delete parlist;
	  
	  ApplyPars();
    }
    
    delete bgfunc;
    
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitManager3D::SetBGoneforall(vector<Double_t> BGpars, int region){
    
  for(int i=0; i<ThetaBins; i++){
    SetBGoneTheta(BGpars, i, region);
  }
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitManager3D::SetBGoneTheta(vector<Double_t> BGpars, int t, int region){
  //set paramters
  SetBGstartpars(t, region, BGpars);
  
  //generate array of Doubles with fit parameters
  Double_t* parlist = new Double_t[nPars]; 
  for(int i=0; i<nPars; i++) parlist[i] = CommonParList.start[i];
   
  //calculate Background, parameters are already in the CommonParList
  SCalc->CalcBG(t, region, parlist);
  
  delete parlist;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitManager3D::SetBGstartpars(int tbin, int region, vector<Double_t> pars){
  InitBGPars(tbin, region, pars.size()-1);
  
  //copy of vector
  vector<Double_t> copyVec = pars;
  (BGparlist.start)[tbin][region-1]=copyVec;
  
  ConstructCommonParList();
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitManager3D::CreateBGparsLUT(){
    if(BGparsLUT.size()) BGparsLUT.clear();
    vector<Int_t> tmpVec;
    BGfirstPar.clear();
    vector<Int_t> ThisAngleFirstPars;
    
    for(int i=0; i<ThetaBins; i++){
	ThisAngleFirstPars.clear();
	for(unsigned int r=1; r<=BGregions[i].size()+1; r++){
	    ThisAngleFirstPars.push_back(BGparsLUT.size());
	    for(int j=0; j<BGparlist.bgo[i][r-1]+1; j++){
		tmpVec.clear();
		tmpVec.push_back(i);
		tmpVec.push_back(r);
		tmpVec.push_back(j);
		BGparsLUT.push_back(tmpVec);
	    }
	}
	BGfirstPar.push_back(ThisAngleFirstPars);
    }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitManager3D::SetBGoneforall(gammaSpec* spec){
  if(spec->GetNthetaBins()>1){
    cout << "FitManager3D::SetBGoneforall EXPECTS A GAMMASPEC WITH ONLY ONE ANGULAR BIN (bg_onetheta)" << endl;
    return;
  }
  
  for(int i=0; i<ThetaBins; i++){
    SCalc->GetBGspec()->CopyByAngle(i, spec, 0);
  }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitManager3D::SetSimFitAlignment(bool sf){
  
  bool WasOn = sHandler->GetSInfoPointer()->SimFitAlignment;
  
  if(WasOn == sf) return; //nothing to do - nothing changed

  sHandler->GetSInfoPointer()->SimFitAlignment = sf;
  if(WasOn){
    nPars-=ThetaBins;
    n_pars_alignment=0;
    DeleteParList(&AlignmentParList);
  }else{
    nPars+=ThetaBins;
    n_pars_alignment=ThetaBins;
    InitParList(&AlignmentParList, ThetaBins);
    for(int i=0; i<ThetaBins; i++){
      AlignmentParList.start[i]=Alignment[i];
      AlignmentParList.fixed[i]=true;
    }
  }
  
  //get the parameters re-ordered in the common par list (they are still in the "small" parameter lists)
  ConstructCommonParList();
  
  //upate ShapeCalculator
  RebuildSCalc();
}
//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitManager3D::SetPGphiOrder(int n){
 int new_nPars_ad=0;
 if(n==0){
   new_nPars_ad=2; //A20, A40
   reader->ProposeNProjections(1);
 }else if(n==1){
   new_nPars_ad=4; //A20, a21, a22, A40
   if(reader->GetNprojections()<3) new ShowMessage(sHandler->GetClRoot(), sHandler->GetSWin(),(char*) "Projected stopping-matrices with sufficient components\nin particle-gamma phi-correlations (>=3) are needed.\n\nProvide a suitable projected stopping-matrix, otherwise\nthe fit-parameters for the phi-correlation have no effect.");
   reader->ProposeNProjections(3);
 }else if(n==2){
   new_nPars_ad=8; //A20, a21, a22, A40, a41, a42, a43, a44
   if(reader->GetNprojections()<7) new ShowMessage(sHandler->GetClRoot(), sHandler->GetSWin(),(char*) "Projected stopping-matrices with sufficient components\nin particle-gamma phi-correlations (>=7) are needed.\n\nProvide a suitable projected stopping-matrix, otherwise\nthe fit-parameters for the phi-correlation have no effect.");
   reader->ProposeNProjections(7);
 }

 ///remove AngDist parameters from parameter-lists
 if(n<PGphiOrder){
    ///LOI
    for(int i=new_nPars_ad; i<n_pars_angDist; i++){
      RemoveParListEntry(&FitParlist, n_pars_shape_shortlived+new_nPars_ad);
    }
    nPars-=(n_pars_angDist-new_nPars_ad); 
    
    ///LOI feeder
    for(unsigned int f=0; f<GetLOIFeeders()->size(); f++){
	int ParOffset=1;
	if(!(*GetLOIFeeders())[f].IsLongLived) ParOffset=2;
	
      //entries for AngDist of fed fraction
      if((*GetLOIFeeders())[f].HasOwnAngDist){
	for(int i=new_nPars_ad; i<n_pars_angDist; i++){
	  RemoveParListEntry(&((*GetLOIFeeders())[f].parlist), ParOffset+new_nPars_ad);
	  (*GetLOIFeeders())[f].parDesc.erase((*GetLOIFeeders())[f].parDesc.begin() + ParOffset+new_nPars_ad);
	}
	nPars-=(n_pars_angDist-new_nPars_ad);
	(*GetLOIFeeders())[f].npars-=(n_pars_angDist-new_nPars_ad);	
	ParOffset+=new_nPars_ad;
      }
      
      //entries for AngDist of feeding transition, if visible
      if((*GetLOIFeeders())[f].IsVisible){
	for(int i=new_nPars_ad; i<n_pars_angDist; i++){
	  RemoveParListEntry(&((*GetLOIFeeders())[f].parlist), ParOffset+1+new_nPars_ad);
	  (*GetLOIFeeders())[f].parDesc.erase((*GetLOIFeeders())[f].parDesc.begin() + ParOffset+1+new_nPars_ad);
	}
	nPars-=(n_pars_angDist-new_nPars_ad); //A20 & A40 stay
	(*GetLOIFeeders())[f].npars-=(n_pars_angDist-new_nPars_ad);
      }
    }
    
    ///Contaminants
    int nParsShape=0;
    for(unsigned int c=0; c<ContList.size(); c++){
      if(ContList[c].ShortLived) nParsShape=n_pars_shape_shortlived;
      else if(ContList[c].LongLived) nParsShape=n_pars_shape_longlived;
      else if(ContList[c].Stopped) nParsShape=n_pars_shape_stopped;
      
      for(int i=new_nPars_ad; i<n_pars_angDist; i++){
	RemoveParListEntry(&(ContList[c].parlist), nParsShape+new_nPars_ad);
      }
      nPars-=(n_pars_angDist-new_nPars_ad);
      ContList[c].npars-=(n_pars_angDist-new_nPars_ad);
      
      ///Contaminant feeder
      for(unsigned int f=0; f<ContList[c].FeederVec.size(); f++){
	  int ParOffset=1;
	  if(!ContList[c].FeederVec[f].IsLongLived) ParOffset=2;
	  
	//entries for AngDist of fed fraction
	if(ContList[c].FeederVec[f].HasOwnAngDist){
	  
	  for(int i=new_nPars_ad; i<n_pars_angDist; i++){
	    RemoveParListEntry(&(ContList[c].FeederVec[f].parlist), ParOffset+new_nPars_ad);
	    ContList[c].FeederVec[f].parDesc.erase(ContList[c].FeederVec[f].parDesc.begin() + ParOffset+new_nPars_ad);
	  }
	  nPars-=(n_pars_angDist-new_nPars_ad);
	  ContList[c].FeederVec[f].npars-=(n_pars_angDist-new_nPars_ad);	
	  ParOffset+=new_nPars_ad;
	}
	
	//entries for AngDist of feeding transition, if visible
	if(ContList[c].FeederVec[f].IsVisible){	  
	  for(int i=new_nPars_ad; i<n_pars_angDist; i++){
	    RemoveParListEntry(&(ContList[c].FeederVec[f].parlist), ParOffset+1+new_nPars_ad);
	    ContList[c].FeederVec[f].parDesc.erase(ContList[c].FeederVec[f].parDesc.begin() + ParOffset+1+new_nPars_ad);
	  }
	  nPars-=(n_pars_angDist-new_nPars_ad);
	  ContList[c].FeederVec[f].npars-=(n_pars_angDist-new_nPars_ad);
	}
      }      
    }
    
    /// new number of AngDist parameters
    PGphiOrder=n; 
    n_pars_angDist=new_nPars_ad;
    ConstructCommonParList(); //also adapts its size  
    RebuildSCalc();
    
    return;
 }if(n>PGphiOrder){

    ///add AngDist parameters to parameter-lists
    ///LOI
    for(int i=n_pars_angDist; i<new_nPars_ad; i++){
      InsertParListEntry(&FitParlist, n_pars_shape_shortlived+n_pars_angDist);
    }
    
    nPars+=(new_nPars_ad-n_pars_angDist);

    ///LOI feeder
    for(unsigned int f=0; f<GetLOIFeeders()->size(); f++){
      int ParOffset=1;
      if(!(*GetLOIFeeders())[f].IsLongLived) ParOffset=2;
      
      //entries for AngDist of fed fraction
      if((*GetLOIFeeders())[f].HasOwnAngDist){	
	for(int i=n_pars_angDist; i<new_nPars_ad; i++){
	  InsertParListEntry(&((*GetLOIFeeders())[f].parlist), ParOffset+n_pars_angDist);
	  //insert parameter description
	  string desc("fed fraction ");
	  desc.append(par_description_AngDist[new_nPars_ad-(i-n_pars_angDist+1)]);
	  (*GetLOIFeeders())[f].parDesc.insert((*GetLOIFeeders())[f].parDesc.begin() + ParOffset+n_pars_angDist, desc);
	}
	nPars+=(new_nPars_ad-n_pars_angDist);
	(*GetLOIFeeders())[f].npars+=(new_nPars_ad-n_pars_angDist);
	ParOffset+=new_nPars_ad;
      }
      
      //entries for AngDist of feeding transition, if visible
      if((*GetLOIFeeders())[f].IsVisible){
	for(int i=n_pars_angDist; i<new_nPars_ad; i++){
	  InsertParListEntry(&((*GetLOIFeeders())[f].parlist), ParOffset+n_pars_angDist+1);
	  //insert parameter description
	  string desc("feeder peak ");
	  desc.append(par_description_AngDist[new_nPars_ad-(i-n_pars_angDist+1)]);
	  (*GetLOIFeeders())[f].parDesc.insert((*GetLOIFeeders())[f].parDesc.begin() + ParOffset+n_pars_angDist+1, desc);
	}
	nPars+=(new_nPars_ad-n_pars_angDist);
	(*GetLOIFeeders())[f].npars+=(new_nPars_ad-n_pars_angDist);
      }
    }
    
    ///Contaminants
    int nParsShape=0;
    for(unsigned int c=0; c<ContList.size(); c++){
      if(ContList[c].ShortLived) nParsShape=n_pars_shape_shortlived;
      else if(ContList[c].LongLived) nParsShape=n_pars_shape_longlived;
      else if(ContList[c].Stopped) nParsShape=n_pars_shape_stopped;
      
      for(int i=n_pars_angDist; i<new_nPars_ad; i++){
	InsertParListEntry(&(ContList[c].parlist), nParsShape+n_pars_angDist);
      }
      nPars+=(new_nPars_ad-n_pars_angDist);
      ContList[c].npars+=(new_nPars_ad-n_pars_angDist);
      
      ///Contaminant feeder
      for(unsigned int f=0; f<ContList[c].FeederVec.size(); f++){
	  int ParOffset=1;
	  if(!ContList[c].FeederVec[f].IsLongLived) ParOffset=2;
	    
	  //entries for AngDist of fed fraction
	  if(ContList[c].FeederVec[f].HasOwnAngDist){	    
	    for(int i=n_pars_angDist; i<new_nPars_ad; i++){
	      InsertParListEntry(&(ContList[c].FeederVec[f].parlist), ParOffset+n_pars_angDist);
	      //insert parameter description
	      string desc("fed fraction ");
	      desc.append(par_description_AngDist[new_nPars_ad-(i-n_pars_angDist+1)]);
	      ContList[c].FeederVec[f].parDesc.insert(ContList[c].FeederVec[f].parDesc.begin() + ParOffset+n_pars_angDist, desc);
	    }
	    nPars+=(new_nPars_ad-n_pars_angDist);
	    ContList[c].FeederVec[f].npars+=(new_nPars_ad-n_pars_angDist);	
	    ParOffset+=new_nPars_ad;
	  }
	  //entries for AngDist of feeding transition, if visible
	  if(ContList[c].FeederVec[f].IsVisible){
	    for(int i=n_pars_angDist; i<new_nPars_ad; i++){
	      InsertParListEntry(&(ContList[c].FeederVec[f].parlist), ParOffset+n_pars_angDist+1);
	      //insert parameter description
	      string desc("feeder peak ");
	      desc.append(par_description_AngDist[new_nPars_ad-(i-n_pars_angDist+1)]);
	      ContList[c].FeederVec[f].parDesc.insert(ContList[c].FeederVec[f].parDesc.begin() + ParOffset+n_pars_angDist+1, desc);
	    }
	    nPars+=(new_nPars_ad-n_pars_angDist);
	    ContList[c].FeederVec[f].npars+=(new_nPars_ad-n_pars_angDist);
	  }
      }
    }
    
    /// new number of AngDist parameters
    PGphiOrder=n; 
    n_pars_angDist=new_nPars_ad;
    ConstructCommonParList(); //also adapts its size   
    RebuildSCalc();
    
    return;
 }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitManager3D::AddContaminant(vector<Double_t> pars){
    //parameters in vector pars:
    // 0 - Contaminant is shortlived (0), longlived (1) or stopped (2)
    // 1 - rest energy
    // 2 - n_counts
    // 3 - (lifetime)
    // 4 - angDist A2
    // 5 - angDist A4
    
    if(pars[0]==0) cout << "** Adding Contaminant " << Contaminants.size()+1 <<" (short-lived)" << endl;
    else if(pars[0]==1)  cout << "** Adding Contaminant " << Contaminants.size()+1 <<" (long-lived)" << endl;
    else if(pars[0]==2)  cout << "** Adding Contaminant " << Contaminants.size()+1 <<" (stopped)" << endl;

    if(pars[2]==0){
      new ShowMessage(sHandler->GetClRoot(), sHandler->GetSWin(),(char*) "No events..");
      return;     //do nothing if there's no counts in the peak
    }
    
    ContaminantsStruct NewCont;
    
    NewCont.ShortLived=(pars[0]==0);
    NewCont.LongLived=(pars[0]==1);
    NewCont.Stopped=(pars[0]==2);
    
    //Number of parameters
    if(NewCont.ShortLived) NewCont.npars=n_pars_shape_shortlived + n_pars_angDist;
    if(NewCont.LongLived) NewCont.npars=n_pars_shape_longlived + n_pars_angDist;
    if(NewCont.Stopped) NewCont.npars=n_pars_shape_stopped + n_pars_angDist;
    nPars+=NewCont.npars;
    
    InitParList(&(NewCont.parlist), NewCont.npars);
    
    for(int i=0; i<NewCont.npars; i++){
      NewCont.parlist.start[i] = pars[i+1];
      //fix pars of new contaminants:
      NewCont.parlist.fixed[i] = true;
    }
    
    Contaminants.push_back(pars);
    ContList.push_back(NewCont);
    
    ConstructCommonParList();
    
    //update ShapeCalculator object
    SCalc->GetContaminants();
    SCalc->GetFeeders();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitManager3D::RemoveContaminant(int sel){
      
      nPars-=(*(ContList.begin()+sel)).npars;
      for(unsigned int i=0; i<(*(ContList.begin()+sel)).FeederVec.size(); i++){
	nPars-=(*(ContList.begin()+sel)).FeederVec[i].npars;
      }
      
      DeleteParList(&(*(ContList.begin()+sel)).parlist);
      
      ContList.erase(ContList.begin()+sel);
      
      Contaminants.erase(Contaminants.begin()+sel);
      
      ConstructCommonParList();
      
      minuit->Command("CLEAR");   
      
      ApplyPars();
      
      //update ShapeCalculator object
      SCalc->GetContaminants();
      SCalc->GetFeeders();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitManager3D::InitParList(parameterlist* plist, int nParameters, bool radio){
  if(radio) cout << "** Init Parameterlist with " << nParameters<< " parameters" << endl;
  
  DeleteParList(plist);
  
  (*plist).start = vector<Double_t>(nParameters, 0);
  (*plist).prec= vector<Double_t>(nParameters, 0.1);
  (*plist).fixed = vector<bool>(nParameters, false);
  (*plist).range = vector<bool>(nParameters, false);
  (*plist).rangeHI = vector<Double_t>(nParameters, 0);
  (*plist).rangeLO = vector<Double_t>(nParameters, 0);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitManager3D::DeleteParList(parameterlist* plist){
  if((*plist).start.size()){
      (*plist).start.clear();
      (*plist).prec.clear();
      (*plist).fixed.clear();
      (*plist).range.clear();
      (*plist).rangeHI.clear();
      (*plist).rangeLO.clear();
  }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitManager3D::RemoveParListEntry(parameterlist* plist, int n){
      (*plist).start.erase((*plist).start.begin() + n);
      (*plist).prec.erase((*plist).prec.begin() + n);
      (*plist).fixed.erase((*plist).fixed.begin() + n);
      (*plist).range.erase((*plist).range.begin() + n);
      (*plist).rangeHI.erase((*plist).rangeHI.begin() + n);
      (*plist).rangeLO.erase((*plist).rangeLO.begin() + n);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitManager3D::InsertParListEntry(parameterlist* plist, int n){
      (*plist).start.insert((*plist).start.begin() + n, 0);
      (*plist).prec.insert((*plist).prec.begin() + n, 0.1);
      (*plist).fixed.insert((*plist).fixed.begin() + n, true);
      (*plist).range.insert((*plist).range.begin() + n, false);
      (*plist).rangeHI.insert((*plist).rangeHI.begin() + n, 0);
      (*plist).rangeLO.insert((*plist).rangeLO.begin() + n, 0);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitManager3D::CopyPar(parameterlist* p2, int n2, parameterlist* p1, int n1){
  //copies parameter n1 from list p1 to parameter n2 from list p2
  (*p2).start[n2]=(*p1).start[n1];
  (*p2).prec[n2]=(*p1).prec[n1];
  (*p2).fixed[n2]=(*p1).fixed[n1];
  (*p2).range[n2]=(*p1).range[n1];
  (*p2).rangeHI[n2]=(*p1).rangeHI[n1];
  (*p2).rangeLO[n2]=(*p1).rangeLO[n1];
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....


void FitManager3D::InitBGPars(){
  BGparlist.start.clear();
  BGparlist.prec.clear();
  BGparlist.fixed.clear();
  BGparlist.range.clear();
  BGparlist.rangeHI.clear();
  BGparlist.rangeLO.clear();
  BGparlist.bgo.clear();
  
  //Re-set the vector with the number of bg regions for each polar angle
  BGregions.clear();
  vector<Double_t> EmptyVec;
  BGregions = vector<vector<Double_t> > (ThetaBins, EmptyVec);
  
  
  BGparlist.bgo = vector<vector<Int_t> > (ThetaBins, vector<Int_t> (1, 1));
  BGparlist.start = vector<vector<vector<Double_t> > > (ThetaBins, vector<vector<Double_t> > (1, vector<Double_t> (2, 0)));
  BGparlist.prec = vector<vector<vector<Double_t> > > (ThetaBins, vector<vector<Double_t> > (1, vector<Double_t> (2, 0)));
  BGparlist.fixed = vector<vector<vector<bool> > > (ThetaBins, vector<vector<bool> > (1, vector<bool> (2, false)));
  BGparlist.range = vector<vector<vector<bool> > > (ThetaBins, vector<vector<bool> > (1, vector<bool> (2, false)));
  BGparlist.rangeHI = vector<vector<vector<Double_t> > > (ThetaBins, vector<vector<Double_t> > (1, vector<Double_t> (2, 0)));
  BGparlist.rangeLO = vector<vector<vector<Double_t> > > (ThetaBins, vector<vector<Double_t> > (1, vector<Double_t> (2, 0)));
  
  nPars-=n_pars_bg;
  n_pars_bg=2*ThetaBins;
  nPars+=n_pars_bg;
  CreateBGparsLUT();
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitManager3D::InitBGPars(int tbin, int region, int bgo){
  if(static_cast<unsigned int>(region) > BGregions[tbin].size() + 1){	//a new region
    cout << "INIT BG Pars for new Region! CREATE NEW REGION FIRST!!!!!!!!!" << endl;      
  }else{	//replace a region
      nPars-=n_pars_bg;
      n_pars_bg=n_pars_bg+bgo-(BGparlist.bgo)[tbin][region-1];
      nPars+=n_pars_bg;
      (BGparlist.bgo)[tbin][region-1] = bgo;
      
      (BGparlist.start)[tbin].erase((BGparlist.start)[tbin].begin() + region-1);
	(BGparlist.start)[tbin].insert((BGparlist.start)[tbin].begin() + max(region-1, 0), vector<Double_t> (bgo+1, 0));
	
      (BGparlist.prec)[tbin].erase((BGparlist.prec)[tbin].begin() + region-1);
	(BGparlist.prec)[tbin].insert((BGparlist.prec)[tbin].begin() + max(region-1, 0), vector<Double_t> (bgo+1, 0));
	
      (BGparlist.fixed)[tbin].erase((BGparlist.fixed)[tbin].begin() + region-1);
	(BGparlist.fixed)[tbin].insert((BGparlist.fixed)[tbin].begin() + max(region-1, 0), vector<bool> (bgo+1, 0));
	
      (BGparlist.range)[tbin].erase((BGparlist.range)[tbin].begin() + region-1);
	(BGparlist.range)[tbin].insert((BGparlist.range)[tbin].begin() + max(region-1, 0), vector<bool> (bgo+1, 0));
	
      (BGparlist.rangeHI)[tbin].erase((BGparlist.rangeHI)[tbin].begin() + region-1);
	(BGparlist.rangeHI)[tbin].insert((BGparlist.rangeHI)[tbin].begin() + max(region-1, 0), vector<Double_t> (bgo+1, 0));
	
      (BGparlist.rangeLO)[tbin].erase((BGparlist.rangeLO)[tbin].begin() + region-1);
	(BGparlist.rangeLO)[tbin].insert((BGparlist.rangeLO)[tbin].begin() + max(region-1, 0), vector<Double_t> (bgo+1, 0));
  }
    
  CreateBGparsLUT();
  
  ConstructCommonParList();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitManager3D::AddBGRegion(int tbin){
  if(BGregions[tbin].size()==0){
	BGregions[tbin].push_back((Emin+Emax)/2.);
  }else{
	BGregions[tbin].push_back((BGregions[tbin].back()+Emax)/2.);
  }
  
  int bgo=1;
  
  (BGparlist.bgo)[tbin].push_back(bgo);
  (BGparlist.start)[tbin].push_back(vector<Double_t> (bgo+1, 0));
  (BGparlist.prec)[tbin].push_back(vector<Double_t> (bgo+1, 0));
  (BGparlist.fixed)[tbin].push_back(vector<bool> (bgo+1, false));
  (BGparlist.range)[tbin].push_back(vector<bool> (bgo+1, false));
  (BGparlist.rangeHI)[tbin].push_back(vector<Double_t> (bgo+1, 0));
  (BGparlist.rangeLO)[tbin].push_back(vector<Double_t> (bgo+1, 0));
  nPars+=bgo+1;
  n_pars_bg+=bgo+1;
      
  CreateBGparsLUT();
  ConstructCommonParList();
}
//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitManager3D::RemoveBGRegion(Int_t tbin, Int_t region, bool RemoveFromRegionVec){
    if(RemoveFromRegionVec) BGregions[tbin].erase(BGregions[tbin].begin()+max(region-2,0));
    int bgo=(BGparlist.bgo)[tbin][region-1];
    nPars-=(bgo+1);
    n_pars_bg-=(bgo+1);
    
    (BGparlist.bgo)[tbin].erase((BGparlist.bgo)[tbin].begin() + max(region -1,0));
    (BGparlist.start)[tbin].erase((BGparlist.start)[tbin].begin() + max(region -1,0));
    (BGparlist.prec)[tbin].erase((BGparlist.prec)[tbin].begin() + max(region -1,0));
    (BGparlist.fixed)[tbin].erase((BGparlist.fixed)[tbin].begin() + max(region -1,0));
    (BGparlist.range)[tbin].erase((BGparlist.range)[tbin].begin() + max(region -1,0));
    (BGparlist.rangeHI)[tbin].erase((BGparlist.rangeHI)[tbin].begin() + max(region -1,0));
    (BGparlist.rangeLO)[tbin].erase((BGparlist.rangeLO)[tbin].begin() + region -1);
        
    CreateBGparsLUT();
    ConstructCommonParList();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitManager3D::InitDetPars(int oldRType){ 
  
  parameterlist oldPars;  
  Int_t old_nParsResp=0;
  bool HadTail = false;
  bool HadStep = false;
  bool HadEFunc = false;
  bool KeepPars = false;
  
  if(oldRType >= 0){
    KeepPars=true;
    old_nParsResp=n_parsResp[oldRType];
    HadTail = oldRType%(n_RespFuncTypes/4)>0;
    HadStep = oldRType%(n_RespFuncTypes/2) >= (n_RespFuncTypes/4);
    HadEFunc= oldRType >= (n_RespFuncTypes/2);
    InitParList(&oldPars, n_pars_det);
    //remember old parameters
    for(int i=0; i<n_pars_det; i++){
	CopyPar(&oldPars, i, &DetParList, i);
    }
  }
  
  if(DetParList.start.size()){  
      //delete detector parameter list
      DeleteParList(&DetParList);
  }  
  if(detPar_description) delete[] detPar_description;

  int newRespType=sHandler->GetSInfoPointer()->respFtype;
  
  nPars-=n_pars_det;
  int new_nParsResp=n_parsResp[newRespType];
  n_pars_det=new_nParsResp*ThetaBins;
  nPars+=n_pars_det;
  
  bool HaveTail  = newRespType%(n_RespFuncTypes/4)>0;
  bool HaveStep = newRespType%(n_RespFuncTypes/2) >= (n_RespFuncTypes/4);
  bool HaveEFunc= newRespType >= (n_RespFuncTypes/2);
  int offset=0;
  if(HaveEFunc) offset=1;
  
  //new parameter list
  InitParList(&DetParList, n_pars_det);
  detPar_description = new char*[n_pars_det];
  
  //new parameter descriptions
  for(int i=0; i<n_pars_det; i++){
    detPar_description[i] = new char[40];
    sprintf(detPar_description[i], "Angle %i %s", int(i/new_nParsResp)+1, respPar_description[newRespType][i%new_nParsResp]);
  }
  
  if(KeepPars){
    if(HaveEFunc && !HadEFunc){ //width now is a function of energy, but wasn't before
      for(int i=0; i<ThetaBins; i++){
	InsertParListEntry(&oldPars, i*(old_nParsResp+1)); //insert another parameter
	CopyPar(&oldPars, i*(old_nParsResp+1), &oldPars, i*(old_nParsResp+1)+1);	//copy old FWHM to w0 and w1
	//new w1: (w-w0)/sqrt(1MeV) where w is old width
	oldPars.start[i*(old_nParsResp+1)+1] = (oldPars.start[i*(old_nParsResp+1)]-1)/sqrt(1000.);
	oldPars.start[i*(old_nParsResp+1)] = 1.;
      }
      old_nParsResp++;
    }else if(HadEFunc && !HaveEFunc){ //width was a function of energy, but now is no more
      double w;
      for(int i=0; i<ThetaBins; i++){
	w=oldPars.start[i*(old_nParsResp-1)] + sqrt(1000.)*oldPars.start[i*(old_nParsResp-1)+1];
	RemoveParListEntry(&oldPars, i*(old_nParsResp-1)); //remove parameter
	oldPars.start[i*(old_nParsResp-1)] = w;
      }
      old_nParsResp--;
    }
  }
  
  
  for(int i=0; i<ThetaBins; i++){
      if(KeepPars){
	    //restore old FWHMs   
	    CopyPar(&DetParList, i*new_nParsResp, &oldPars, i*old_nParsResp);
            if(HaveEFunc) CopyPar(&DetParList, i*new_nParsResp+1, &oldPars, i*old_nParsResp+1);
      }else{
	    //standard FWHM's
            DetParList.start[i*new_nParsResp]=3.;
            DetParList.prec[i*new_nParsResp]=0.05;
            DetParList.fixed[i*new_nParsResp]=true;
            DetParList.range[i*new_nParsResp]=false;
            DetParList.rangeHI[i*new_nParsResp]=0.;
            DetParList.rangeLO[i*new_nParsResp]=0.;
	    if(HaveEFunc){
	      DetParList.start[i*new_nParsResp]=1.;
	      
	      DetParList.start[i*new_nParsResp+1]=0.06325;
	      DetParList.prec[i*new_nParsResp+1]=0.05;
	      DetParList.fixed[i*new_nParsResp+1]=true;
	      DetParList.range[i*new_nParsResp+1]=false;
	      DetParList.rangeHI[i*new_nParsResp+1]=0.;
	      DetParList.rangeLO[i*new_nParsResp+1]=0.;
	    }
      }
      
      //restore Step heights
      if(HadStep && HaveStep){
	  CopyPar(&DetParList, (i+1)*new_nParsResp-1, &oldPars, (i+1)*old_nParsResp-1);
      }else if(HaveStep){	//standard Step height
	  DetParList.start[(i+1)*new_nParsResp-1]=0.2;
	  DetParList.prec[(i+1)*new_nParsResp-1]=0.05;
	  DetParList.fixed[(i+1)*new_nParsResp-1]=true;
	  DetParList.range[(i+1)*new_nParsResp-1]=false;
	  DetParList.rangeHI[(i+1)*new_nParsResp-1]=0.;
	  DetParList.rangeLO[(i+1)*new_nParsResp-1]=0.;	      
      }
      
      //restore tail parameters
      if(HadTail && HaveTail){
	  CopyPar(&DetParList, i*new_nParsResp+offset+1, &oldPars, i*new_nParsResp+offset+1);
	  CopyPar(&DetParList, i*new_nParsResp+offset+2, &oldPars, i*new_nParsResp+offset+2);
	  CopyPar(&DetParList, i*new_nParsResp+offset+3, &oldPars, i*new_nParsResp+offset+3);
      }else if (HaveTail){	//standard parameters
	  DetParList.start[i*new_nParsResp+offset+1]=0.2;
	  DetParList.prec[i*new_nParsResp+offset+1]=0.05;
	  DetParList.fixed[i*new_nParsResp+offset+1]=true;
	  DetParList.range[i*new_nParsResp+offset+1]=false;
	  DetParList.rangeHI[i*new_nParsResp+offset+1]=0.;
	  DetParList.rangeLO[i*new_nParsResp+offset+1]=0.;
	  
	  if(newRespType==1 || newRespType==4) DetParList.start[i*new_nParsResp+offset+2]=1;	//GAMANAL-type
	  else DetParList.start[i*new_nParsResp+offset+2]=0.5;	//HYPERMET-type
	  DetParList.prec[i*new_nParsResp+offset+2]=0.05;
	  DetParList.fixed[i*new_nParsResp+offset+2]=true;
	  DetParList.range[i*new_nParsResp+offset+2]=false;
	  DetParList.rangeHI[i*new_nParsResp+offset+2]=0.;
	  DetParList.rangeLO[i*new_nParsResp+offset+2]=0.;
	  
	  DetParList.start[i*new_nParsResp+offset+3]=0.2;
	  DetParList.prec[i*new_nParsResp+offset+3]=0.05;
	  DetParList.fixed[i*new_nParsResp+offset+3]=true;
	  DetParList.range[i*new_nParsResp+offset+3]=false;
	  DetParList.rangeHI[i*new_nParsResp+offset+3]=0.;
	  DetParList.rangeLO[i*new_nParsResp+offset+3]=0.;
      }
  }
  
  DeleteParList(&oldPars);
  
  //bring ShapeCalculator up to date
  RebuildSCalc();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitManager3D::ApplyPars(parameterlist* plist){
//     for(int i=0; i<nPars; i++){
//     cout << " this par " << i << " = " << (*plist).start[i]<< " common = " << CommonParList.start[i]<< endl; 
//       
//     }
    
    Double_t stepsizeScale=0.05;
    Double_t stepsize;
    
  //switch off minuit output
  minuit->Command("SET PRINT -1"); 
   
  //clear all parameter settings
  minuit->Command("CLEAR");
  
  char newchar[100];
  
  //parameter offset
  int parOffset=0;
  
  ///Parameters for energy alignment
  if(sHandler->GetSInfoPointer()->SimFitAlignment){
    for(int i=0; i<n_pars_alignment; i++){
	  if((*plist).start[i] ==0) stepsize=0.01;
	  else stepsize=abs(stepsizeScale*(*plist).start[i]);
	  
          sprintf(newchar, "Energy offset angle %i", i+1);
          if((*plist).fixed[i]){
                    minuit->DefineParameter(i, newchar,    (*plist).start[i], stepsize, 0,0);
                    minuit->FixParameter(i);
          }else if((*plist).range[i]){
                 minuit->DefineParameter(i, newchar, (*plist).start[i], stepsize, (*plist).rangeLO[i],(*plist).rangeHI[i]);
          }
          
          else{
                    minuit->DefineParameter(i, newchar,    (*plist).start[i], stepsize, 0,0);
          }
    }
    parOffset=n_pars_alignment;
  }
  
  //Give parameters to the minuit fitter object
  ///Parameters for Detetctor properties (response functions)
  for(int i=parOffset; i<parOffset+n_pars_det; i++){
    if((*plist).start[i] ==0) stepsize=0.01;
    else stepsize=abs(stepsizeScale*(*plist).start[i]);
    
    if((*plist).fixed[i]){
              minuit->DefineParameter(i, detPar_description[i-parOffset],    (*plist).start[i], stepsize, 0,0);
              minuit->FixParameter(i);
    }else if((*plist).range[i]){
              minuit->DefineParameter(i, detPar_description[i-parOffset], (*plist).start[i], stepsize, (*plist).rangeLO[i],(*plist).rangeHI[i]);
    }
    else{
              minuit->DefineParameter(i, detPar_description[i-parOffset],    (*plist).start[i], stepsize, 0,0);
    }
    
  }
  
  parOffset+=n_pars_det;
  
  ///background parameters
  if(sHandler->GetSInfoPointer()->SimFitBG){
      for(int i=parOffset; i<parOffset+n_pars_bg; i++){
	  if((*plist).start[i] ==0) stepsize=0.01;
	  else stepsize=abs(stepsizeScale*(*plist).start[i]);
	  
          sprintf(newchar, "BG angle %i coeff. %i", BGparsLUT[i-parOffset][0]+1, BGparsLUT[i-parOffset][1]);
          if((*plist).fixed[i]){
                    minuit->DefineParameter(i, newchar,    (*plist).start[i], stepsize, 0,0);
                    minuit->FixParameter(i);
          }else if((*plist).range[i]){
                 minuit->DefineParameter(i, newchar, (*plist).start[i], stepsize, (*plist).rangeLO[i],(*plist).rangeHI[i]);
          }
          
          else{
                    minuit->DefineParameter(i, newchar,    (*plist).start[i], stepsize, 0,0);
          }
      }
  }
  
  parOffset+=n_pars_bg;
  
  ///lineshape of interest
  //parameters for the shape
  for(int i=parOffset; i<n_pars_shape_shortlived+parOffset; i++){
    if((*plist).start[i] ==0) stepsize=0.01;
    else stepsize=abs(stepsizeScale*(*plist).start[i]);

    sprintf(newchar, "LOI %s", par_description_shortlived[i-parOffset]);
    if((*plist).fixed[i]){
              minuit->DefineParameter(i,newchar,    (*plist).start[i], stepsize, 0,0);
              minuit->FixParameter(i);
    }else if((*plist).range[i]){
             minuit->DefineParameter(i, newchar, (*plist).start[i], stepsize, (*plist).rangeLO[i],(*plist).rangeHI[i]);
    }
    else{
              minuit->DefineParameter(i, newchar,    (*plist).start[i], stepsize, 0,0);
    }
    
  }
  parOffset+=n_pars_shape_shortlived;
  
  //parameters for the AngDist
  for(int i=parOffset; i<n_pars_angDist+parOffset; i++){
    if((*plist).start[i] ==0) stepsize=0.01;
    else stepsize=abs(stepsizeScale*(*plist).start[i]);

    sprintf(newchar, "LOI %s", par_description_AngDist[i-parOffset]);
    if((*plist).fixed[i]){
              minuit->DefineParameter(i,newchar,    (*plist).start[i], stepsize, 0,0);
              minuit->FixParameter(i);
    }else if((*plist).range[i]){
             minuit->DefineParameter(i, newchar, (*plist).start[i], stepsize, (*plist).rangeLO[i],(*plist).rangeHI[i]);
    }
    else{
              minuit->DefineParameter(i, newchar,    (*plist).start[i], stepsize, 0,0);
    }
    
  }
  parOffset+=n_pars_angDist;
  
  //Feeders
  for(unsigned int f=0; f<GetLOIFeeders()->size(); f++){
      for(int i=parOffset; i<parOffset+(*(GetLOIFeeders()))[f].npars; i++){
	if((*plist).start[i] ==0) stepsize=0.01;
	else stepsize=abs(stepsizeScale*(*plist).start[i]);
	  
	sprintf(newchar, "LOI feeder %i: %s",f+1, const_cast<char*>((*(GetLOIFeeders()))[f].parDesc[i-parOffset].c_str()));
	if((*plist).fixed[i]){
		  minuit->DefineParameter(i, newchar,    (*plist).start[i], stepsize, 0,0);
		  minuit->FixParameter(i);
	}else if((*plist).range[i]){
		minuit->DefineParameter(i, newchar, (*plist).start[i], stepsize, (*plist).rangeLO[i],(*plist).rangeHI[i]);
	}
	else{
		  minuit->DefineParameter(i, newchar,    (*plist).start[i], stepsize, 0,0);
	}
      }
      
      parOffset+=(*(GetLOIFeeders()))[f].npars;
  }
  
  
  ///contaminants
  for(unsigned int c=0; c<ContList.size(); c++){
    
      int shape_pars=0;
      if(ContList[c].ShortLived) shape_pars = n_pars_shape_shortlived;
      if(ContList[c].LongLived) shape_pars = n_pars_shape_longlived;
      if(ContList[c].Stopped) shape_pars = n_pars_shape_stopped;
      
      if(ContList[c].npars != shape_pars + n_pars_angDist){
	cout << "cont para def: Cont npars=" << ContList[c].npars << ", pars_shape=" << shape_pars <<", angDist pars=" << n_pars_angDist << endl;
      }
      
      //parameters for the lineshape
      for(int i=parOffset; i<parOffset+shape_pars; i++){
	
	if((*plist).start[i] ==0) stepsize=0.01;
	else stepsize=abs(stepsizeScale*(*plist).start[i]);
	  
	if(ContList[c].ShortLived) sprintf(newchar, "Cont %i %s", c+1, par_description_shortlived[i-parOffset]);
	if(ContList[c].LongLived) sprintf(newchar, "Cont %i %s", c+1, par_description_longlived[i-parOffset]);
	if(ContList[c].Stopped) sprintf(newchar, "Cont %i %s", c+1, par_description_stopped[i-parOffset]);
	  
	if((*plist).fixed[i]){
                  minuit->DefineParameter(i, newchar, (*plist).start[i], stepsize, 0,0);
                  minuit->FixParameter(i);
        } else if((*plist).range[i]){
                 minuit->DefineParameter(i, newchar, (*plist).start[i], stepsize, (*plist).rangeLO[i],(*plist).rangeHI[i]);
        }
        
        else{
                  minuit->DefineParameter(i, newchar,    (*plist).start[i], stepsize, 0,0);
        }
      }
      parOffset+=shape_pars;
      
      //parameters for the angular distribution
      for(int i=parOffset; i<parOffset+n_pars_angDist; i++){
	
	if((*plist).start[i] ==0) stepsize=0.01;
	else stepsize=abs(stepsizeScale*(*plist).start[i]);
	  
	sprintf(newchar, "Cont %i %s", c+1, par_description_AngDist[i-parOffset]);
	  
	if((*plist).fixed[i]){
                  minuit->DefineParameter(i, newchar, (*plist).start[i], stepsize, 0,0);
                  minuit->FixParameter(i);
        } else if((*plist).range[i]){
                 minuit->DefineParameter(i, newchar, (*plist).start[i], stepsize, (*plist).rangeLO[i],(*plist).rangeHI[i]);
        }
        
        else{
                  minuit->DefineParameter(i, newchar,    (*plist).start[i], stepsize, 0,0);
        }
      }
      parOffset+=n_pars_angDist;
      
      //feeders for Contaminant
      for(unsigned int f=0; f<ContList[c].FeederVec.size(); f++){
	for(int i=parOffset; i<parOffset+(ContList[c].FeederVec)[f].npars; i++){
	  if((*plist).start[i] ==0) stepsize=0.01;
	  else stepsize=abs(stepsizeScale*(*plist).start[i]);
	  
	  sprintf(newchar, "Cont %i feeder  %i: %s", c+1, f+1, const_cast<char*>((ContList[c].FeederVec)[f].parDesc[i-parOffset].c_str()));
	  if((*plist).fixed[i]){
		    minuit->DefineParameter(i, newchar, (*plist).start[i], stepsize, 0,0);
		    minuit->FixParameter(i);
	  }else if((*plist).range[i]){
		    minuit->DefineParameter(i, newchar, (*plist).start[i], stepsize, (*plist).rangeLO[i],(*plist).rangeHI[i]);
	  }
	  
	  else{
		    minuit->DefineParameter(i, newchar,    (*plist).start[i], stepsize, 0,0);
	  }
	}
	parOffset+=(ContList[c].FeederVec)[f].npars;
      }
  }  
  
  
  //show parameters
//    minuit->Command("SHOW PAR", 0, 0);
//    cout << "------------------------------------------" << endl;
//    cout <<  minuit->GetNumberFreeParameters() << " free Parameters, " <<  minuit->GetNumberTotalParameters()<<" Parameters in total." <<endl;

  //reset minuit output to standart
  minuit->Command("SET PRINT 1");   
    
//    minuit->Command("SHOW PAR", 0, 0);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitManager3D::Fit(int meth, int stepmax, int MinosPar){
// selecting fit method from variable "meth":
//  1 -> SEEK
//  2 -> SIMPLEX
//  3 -> MIGRAD
//  4 -> MINOS
//  5 -> automatic mode (kombination of different methods)
cout << "FM3D:: with "<<stepmax<<" iteratons maximum with Method "<<meth << endl;

  //check if Fit regions are set for all angles. If not, set them to the whole spectrum
  
  for(int i=0; i< ThetaBins; i++){
    if(FitRegions[i].size()<2){
      FitRegions[i].clear();
      FitRegions[i].push_back(Emin);
      FitRegions[i].push_back(Emax);
    }else{
        //if uneven number of fit region points for an angle drop the last one
        if(FitRegions[i].size()%2){
          FitRegions[i].erase(FitRegions[i].end()-1);
        }
    }
  }
  
  //generate parameter list
  ConstructCommonParList();
  
  LastFCNshown=LastFCN;

// USE MINUIT:
cout << "_____________MINUIT start___________" << endl;
flush(cout);
  
   if(FTracker) delete FTracker;
   if(FStatus) delete FStatus;
   if(sHandler->GetSInfoPointer()->TrackFit){
     FTracker = new FitTracker(0,0,sHandler->GetSInfoPointer()->TrackPar);
   }else{
     FStatus = new FitStatus(0,0, GetNFitBins() - CountNFreePars());
   }

   //the command line
   char cmd_char[300];
   
   int SeekDevs = 2; //seek searches in 2 standart deviations (=5% of the value??) around the given values
   int Tol=0.1;      // convergence criterium: range in Chi² to define convergence=Tol

   //make current startvalues the "last fit values"
   /*for(int i=0; i<n_pars_shape; i++){
     FitParlist.last[i]=FitParlist.start[i];
   }*/

// minuit->Command("CMD", arg, nargs) calls the MINUIT command CMD with argument Double_t array arg with nargs arguments

   
   //set output level to maximum
   minuit->Command("SET PRINT 1");
   
   //set machine precision
   cout << "eps set to " << sHandler->GetSInfoPointer()->MINUITprec << endl;
   sprintf(cmd_char, "SET EPS %e", sHandler->GetSInfoPointer()->MINUITprec);
   cout << cmd_char << endl;
   minuit->Command(cmd_char);
   
   minuit->SetMaxIterations(stepmax);
   cout << "Stepmax=" << minuit->GetMaxIterations()<<endl;

   switch(meth){
       case 1:{       
          cout << "FM3D::Fit use SEEK" << endl;
	  sprintf(cmd_char, "SEEK %i %i", stepmax, SeekDevs);
          minuit->Command(cmd_char);
          break;
       }
       case 2:{
          cout << "FM3D::Fit use SIMPLEX" << endl;
	  sprintf(cmd_char, "SIMPLEX %i %i", stepmax, Tol);
          minuit->Command(cmd_char);
          break;
       }
       case 3:{
          cout << "FM3D::Fit use MIGRAD" << endl;
	  sprintf(cmd_char, "MIGRAD %i %i", stepmax, Tol);
          minuit->Command(cmd_char);
          break;
       }
       case 4:{
          cout << "FM3D::Fit use MINOS" << endl;
	  sprintf(cmd_char, "MINOS %i %i", stepmax, MinosPar);
          minuit->Command(cmd_char);
	  
          break;
       }
       default:{
          cout << "unknown Fit routine" << endl;
          break;
       }
   }
   
   if(CancelFit){
     CancelFit=false;
     if(FTracker){
	delete FTracker;
	FTracker = NULL;
     }else if(FStatus){
       delete FStatus;
       FStatus=NULL;
     }
     return;
   }
     
   //update parameters
   for(int i=0; i<nPars; i++){
      if(!(sHandler->GetSInfoPointer()->SimFitBG) && i==n_pars_det) i+=n_pars_bg;
      minuit->GetParameter(i, (CommonParList.start)[i], (CommonParList.prec)[i]);
   }
   
   //distribute it
   DistributeCommonParList();
   
//    cout << "fit setFWHM = " << (CommonParList.last)[0] << endl;
   
   //show result  
//    minuit->Command("SHOW PAR");


cout << "_____________MINUIT done____________" << endl;
Double_t ErrUp, ErrLo, ErrPar, Corr;
Int_t tauParNo = n_pars_det+n_pars_bg+2;
if(sHandler->GetSInfoPointer()->SimFitAlignment) tauParNo += n_pars_alignment;

minuit->mnerrs(tauParNo, ErrUp, ErrLo, ErrPar, Corr);
	  cout <<std::setprecision(3)<< "tau(LOI)=" 
	  <<(CommonParList.start)[tauParNo]<< ", ErrLo=" << ErrLo << ", ErrUp=" << ErrUp << ", par. Error=" 
	  << ErrPar <<", gl. Corr=" << Corr << endl;
	  if((meth==4) && (MinosPar!=(tauParNo+1))){
		    minuit->mnerrs(MinosPar-1, ErrUp, ErrLo, ErrPar, Corr);
		    cout << "par " << MinosPar << "=" 
		    <<(CommonParList.start)[MinosPar-1]<< ", ErrLo=" << ErrLo << ", ErrUp=" << ErrUp << ", par. Error=" 
		    << ErrPar <<", gl. Corr=" << Corr  <<std::setprecision(1) << endl;
	  }
	  cout << "status is " << minuit->GetStatus() << endl;
// 	  cout << "status=" << minuit->GetStatus() << endl;
	  
   //set output level to quiet
   minuit->Command("SET PRINT -1");

   if(FTracker){
     delete FTracker;
     FTracker = NULL;
   }else if(FStatus){
     delete FStatus;
     FStatus=NULL;
   }
   
   //Get current fcn value
   GetFCN();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

Double_t FitManager3D::GetFCN(vector<Double_t> pars){
  
  bool AngleActive=false;
  
  for(int i=0; i<ThetaBins; i++){
      if(!ExcludedAngles[i]){
	AngleActive=true;
	break;
      }
  }
  if(!AngleActive) return 0;
  
 //set output level to quiet
 minuit->Command("SET PRINT -1");
 
 //generate array of Doubles with fit parameters
 Double_t* parlist = new Double_t[nPars]; 
 for(int i=0; i<nPars; i++) parlist[i] = pars[i];
 
 SetRefresh(true);
 Double_t f;
 TStopwatch timer;
 timer.Start();
 pFitFCN(nPars, NULL, f, parlist, 0);
 timer.Stop();
 
 LastFCN=f;
 cout << "** Lineshape calculation took " << int(timer.RealTime()*10000)/10. << "ms"<< endl;
 
 //reset output level
 minuit->Command("SET PRINT 1");
 
 delete parlist;
 
 return f;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitManager3D::AutoSetFitRegions(){
  Double_t maxShift,maxE0;
  Double_t minShift,minE0;
  Double_t vsum;
  Int_t offset=n_pars_alignment;
  if(CommonParList.start[offset]==0 || CommonParList.start[offset+n_pars_det+n_pars_bg]==0){
    new ShowMessage(sHandler->GetClRoot(), sHandler->GetSWin(),(char*) "Please give start values for Gamma rest energy and detector resolution under Fit/Perfom Fit first");
    return;
  }
  if(!reader->GetTsRes() || !reader->GetTsMax() || !reader->GetTimesBins()){  //no stopping matrix set
    new ShowMessage(sHandler->GetClRoot(), sHandler->GetSWin(),(char*) "Please provide a stopping matrix first");
    return;
  }
    
  //find the min and max rest Energy of all calculated lineshapes (lineshape of interest and contaminants)
  //first assume there's only the lineshape of interest:
  minE0=CommonParList.start[offset+n_pars_det+n_pars_bg];
  maxE0=CommonParList.start[offset+n_pars_det+n_pars_bg];
  
  for(unsigned int l=0; l<ContList.size(); l++){
     if(ContList[l].parlist.start[0]>maxE0) maxE0=ContList[l].parlist.start[0];
     if(ContList[l].parlist.start[0]<minE0) minE0=ContList[l].parlist.start[0];      
  }
  
//   cout << "Emin=" << minE0 << ", Emax=" << maxE0 << endl;
   
  for(int i=0; i<ThetaBins; i++){
//     cout << "Theta Bin " << i << endl;
    int k=reader->GetShiftBins()-1;
    Double_t CountLimit=0.01; //Projections are normed to 1*(solid angle boost factor), so condition is that max shift is, where ~1% of the ion tracks have been counted
			      /// change that for relativistic beams!! (beta>~15%)
    do{
      vsum=0;
      for(int j=0; j<reader->GetTimesBins(); j++){
        vsum+=(reader->GetProjections()[i]).dat[j][k].N;          //sum over all time bins
      }
 //     cout <<"k=" << k << " b=" << (-1)*reader->GetShiftMax()+k*reader->GetShiftRes() << " vsum=" << vsum << endl;
      k--;
    }while(vsum<CountLimit && k>0);

    maxShift=(-1)*reader->GetShiftMax()+k*reader->GetShiftRes();
//     cout << "	MaxShift=" << maxShift << endl;
    
    k=0;
    do{
      vsum=0;
      for(int j=0; j<reader->GetTimesBins(); j++){
        vsum+=(reader->GetProjections()[i]).dat[j][k].N;          //sum over all timee bins
      }
 //     cout <<"k=" << k << " b=" << (-1)*reader->GetShiftMax()+k*reader->GetShiftRes() << " vsum=" << vsum << endl;
      k++;
    }while(vsum<CountLimit && k<reader->GetShiftBins());
    minShift=(-1)*reader->GetShiftMax()+k*reader->GetShiftRes();
//     cout << "	MinShift=" << minShift << endl;
        
    if(ThetaBinCenters[i]<90){   //forward angles
          FitRegions[i].push_back(minE0*(1+minShift)-(CommonParList.start[offset]*CommonParList.start[offset+i+1]));
          FitRegions[i].push_back(maxE0*(1+maxShift)+3.5*(CommonParList.start[offset]*CommonParList.start[offset+i+1]));
// 	  cout << "	Forward angle: lowE=" << minE0*(1+minShift)-(CommonParList.start[0]*CommonParList.start[i+1])<<endl;
// 	  cout << "	Forward angle: highE=" << maxE0*(1+maxShift)+3.5*(CommonParList.start[0]*CommonParList.start[i+1])<<endl;
    }else{
          FitRegions[i].push_back(minE0*(1+minShift)-3.5*(CommonParList.start[offset]*CommonParList.start[offset+i+1]));
          FitRegions[i].push_back(maxE0*(1+maxShift)+(CommonParList.start[offset]*CommonParList.start[offset+i+1]));
// 	  cout << "	Backward angle: lowE=" << minE0*(1+minShift)-3.5*(CommonParList.start[0]*CommonParList.start[i+1])<<endl;
// 	  cout << "	Backward angle: highE=" << maxE0*(1+maxShift)+(CommonParList.start[0]*CommonParList.start[i+1])<<endl;
    }
    
  }
  
  CountNFitBins();
    
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

Bool_t FitManager3D::IsInFitRegion(Int_t t, Int_t e){
  
  Int_t LastBinIn;
  Int_t NextBorder=0;
  Int_t BorderCounter=0;
  if(FitRegions[t].size()>1){
    if(e<SumSpec->GetBin(FitRegions[t][0])) {return false;}
    if(FitRegions[t].size() % 2 == 0){
      LastBinIn = SumSpec->GetBin(FitRegions[t][FitRegions[t].size()-1]);
    }else{
      LastBinIn = SumSpec->GetBin(FitRegions[t][FitRegions[t].size()-2]);
    }
    if(e>LastBinIn){return false;}
    
    NextBorder = SumSpec->GetBin(FitRegions[t][BorderCounter]);
    while(e>NextBorder && BorderCounter<int(FitRegions[t].size()-1)){
      BorderCounter++;
      NextBorder = SumSpec->GetBin(FitRegions[t][BorderCounter]);
    }
    if(BorderCounter%2 == 0){
      return false;
    }else{
      return true;
    }
  }else{
    return false;  
  }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitManager3D::FixPar(int i, Double_t val){
  CommonParList.fixed[i]=true;
  CommonParList.start[i]=val;
  
  DistributeCommonParList();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitManager3D::UnFixPar(int i){
  CommonParList.fixed[i]=false;
  
  DistributeCommonParList();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitManager3D::RangePar(int i, Double_t lo, Double_t hi){  
   CommonParList.range[i]=true;
   if(lo>hi){
     Double_t tmp;
     tmp = lo;
     lo = hi;
     hi=tmp;
   }
   
   CommonParList.rangeHI[i]=hi;
   CommonParList.rangeLO[i]=lo;
   if(CommonParList.start[i] > CommonParList.rangeHI[i]) CommonParList.start[i] = CommonParList.rangeHI[i];
   if(CommonParList.start[i] < CommonParList.rangeLO[i]) CommonParList.start[i] = CommonParList.rangeLO[i];
   
   DistributeCommonParList();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitManager3D::UnRangePar(int i){  
   CommonParList.range[i]=false;
   
   DistributeCommonParList();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitManager3D::FreePar(int i){
  
  //switch off minuit output
  minuit->Command("SET PRINT -1");
  
  CommonParList.fixed[i]=false;
  CommonParList.range[i]=false;
  
  minuit->Release(i);
  
  //reset output from minuit
  minuit->Command("SET PRINT 1");
  
  DistributeCommonParList();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitManager3D::CountNFitBins(){
  nFitBins=0;
  for(int th=0; th<ThetaBins; th++){
       while(IsExcluded(th)){
          th++;
          if(th==ThetaBins){
            if(nFitBins==0)nFitBins=1;  //Avoid division by 0
            return;
          }
        }     
       if(FitRegions[th].size()){
           for(unsigned int k=0; k<FitRegions[th].size(); k+=2){
                nFitBins+=int((FitRegions[th][k+1]- FitRegions[th][k])/Eres);
            }
        }else{
        nFitBins+=Ebins;
        
        }
  }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

Int_t FitManager3D::CountNFreePars(){
 Int_t freePars=nPars;
 Int_t firstPar=0;
 
 if(sHandler->GetSInfoPointer()->SimFitAlignment){	//fitting the energy alignment simultaneously
    firstPar=n_pars_alignment;	//offset = number of parameters for energy alignment = number of theta-bins
    for(int i=0; i<n_pars_alignment; i++){
      if(CommonParList.fixed[i]) freePars--;
    }
 }
 if(sHandler->GetSInfoPointer()->SimFitBG){	//fitting the BG simultaneously
    for(int i=firstPar; i<nPars; i++){
      if(CommonParList.fixed[i]) freePars--;
    }
 }else{		//fitting the BG NOT simultaneously
   for(int i=firstPar; i<n_pars_det; i++){	
      if(CommonParList.fixed[i]) freePars--;
    }
    //skip the BG parameters
    for(int i=n_pars_det+n_pars_bg; i<nPars; i++){
      if(CommonParList.fixed[i]) freePars--;
    }
    freePars-=n_pars_bg;
 }
 
 return freePars;  
}


//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitManager3D::ReadData3DFromText(char name[]){
    ifstream fi; 
    fi.open(name); // data file
    
    cout << "******************   Loading experimental Data from ASCII file   *********************" << endl; 
    
    //check wether file is not empty, write data into Double_t[3] vector
    char mess[200];
    while (!(fi)) {
	sprintf(mess, "File containing the experimental data\n\n%s\n\nnot found. Please locate it!", name);
	if(sHandler->GetRApp()->GetSesWin()) new ShowMessage(sHandler->GetClRoot(), sHandler->GetSWin(), mess);
	else new ShowMessage(sHandler->GetClRoot(), sHandler->GetRWin(), mess);
      
	const char *filetypes[] = { "SPC spectra",    "*.spc",
                              "TV spectra",     "*.spe",
                              "ROOT files",    "*.root",
                              "All files",     "*",
                              0,               0 };
	TGFileInfo fi_info;
	fi_info.fFileTypes = filetypes;
	fi_info.fIniDir    = StrDup(sHandler->GetCWD());
	if(sHandler->GetRApp()->GetSesWin()) new TGFileDialog(sHandler->GetClRoot(), sHandler->GetSWin(), kFDOpen, &fi_info);
	else new TGFileDialog(sHandler->GetClRoot(), sHandler->GetRWin(), kFDOpen, &fi_info);
	if(fi_info.fFilename){
	    sprintf(name, "%s", fi_info.fFilename);
	}
	fi.open(name); // data file
    }
    
    istringstream isst;// (stringstream::in | stringstream::out); 
    string OneLine;
    vector<datapoint> dataspec;
    Double_t ev_count=0;        //counts the events in the file
    datapoint tempdata;
    // will be theta - e - counts = tempdata[0] - tempdata[1] - tempdata[2]
  
    while(!fi.eof()){
        getline(fi, OneLine);
        if(!OneLine.empty() && !(OneLine[0] == '#')){   //drop empty lines and comments marked with #
          isst.str(OneLine);
          tempdata.dN=0;
          isst >> tempdata.t >> tempdata.E >> tempdata.N >> tempdata.dN;
          if(tempdata.dN==0){ //assume square root errors if no errors are given
              if(tempdata.N>0){
                  tempdata.dN=sqrt(tempdata.N);
              }else if(tempdata.N<0){ 
		tempdata.dN=sqrt((-1)*tempdata.N);
	      }/*else{	//error 1 for N=0;
		tempdata.dN=1.;
	      }*/
          }
          dataspec.push_back(tempdata);
          ev_count+=tempdata.N;
          isst.clear();
        }
    }
    fi.close();
    
    Double_t first_theta=dataspec[0].t;
    Ebins=0;
    while(dataspec[Ebins].t<=first_theta && Ebins<int(dataspec.size())){
            Ebins++;
	    
    }
    
//     Ebins--;

    if(dataspec.back().t == first_theta){  // ONLY ONE THETA BIN
//       Tres=0;
//       Tmin=first_theta;
//       Tmax=first_theta;
      ThetaBins=1;
    }else{
//       Tres=dataspec[Ebins].t-first_theta;
//       Tmin=first_theta;
//       Tmax=dataspec.back().t+Tres;
      ThetaBins=dataspec.size()/Ebins;
    }
    
    Eres=dataspec[1].E-dataspec[0].E;
    Emin=dataspec[0].E;
    Emax=dataspec[Ebins-1].E+Eres;
    if(abs(dataspec[2].E-dataspec[1].E - Eres)>1.e-10){	//numerically significant different
      cout << "** READ DATA FROM TEXTFILE: Energy bins seem to be not equidistant - cannot proceed with this data!"<<endl;
      if(sHandler->GetRApp()->GetSesWin()) new ShowMessage(sHandler->GetClRoot(), sHandler->GetSWin(), (char*)"                  READ DATA FROM TEXTFILE:\n\nEnergy bins seem to be not equidistant - cannot proceed with this data!");
      else new ShowMessage(sHandler->GetClRoot(), sHandler->GetRWin(), (char*)"                  READ DATA FROM TEXTFILE:\n\nEnergy bins seem to be not equidistant - cannot proceed with this data!");
      return;
      Ebins=0;
    }
    //background parameter list
    InitBGPars();
    
    if(dataExp){ 
        cout << "** ReadData3DFromText: Deleting old experimental Data object"<<endl;
        delete dataExp;
        dataExp=NULL;
    }
    
    if(dataExpErr){ 
        cout << "** ReadData3DFromText: Deleting old experimental Data Error object"<<endl;
        delete dataExpErr;
        dataExpErr=NULL;
    }
    
    if(SumSpec){
        cout << "** ReadData3DFromText: Deleting old sum spectrum object"<<endl;
      delete SumSpec;
      SumSpec = NULL;
    }
    
    if(bg_onetheta){   
        cout << "** ReadData3DFromText: Deleting old One-Angle Background object"<<endl;
        delete bg_onetheta;
        bg_onetheta = NULL;
    }
    
    if(SCalc){
        cout << "** ReadData3DFromText: Deleting old ShapeCalculator object"<<endl;
      delete SCalc;
    } 
    
    //define minimum and maximum theta angle, arrays of theta bin centers, low-edges and widths
    if(ThetaBins>1){
      Tmin = dataspec[0].t-0.5*(dataspec[Ebins].t-dataspec[0].t);
      Tmax = dataspec[(ThetaBins-1)*Ebins].t+0.5*(dataspec[(ThetaBins-1)*Ebins].t-dataspec[(ThetaBins-2)*Ebins].t);
    }else{
      Tmin = dataspec[0].t-2.5;
      Tmax = dataspec[0].t+2.5;
    }
    
    ThetaBinLowEdges.clear();
    ThetaBinWidths.clear();
    ThetaBinCenters.clear();
    
    ThetaBinLowEdges.push_back(Tmin);
    ThetaBinCenters.push_back(dataspec[0].t);
    for(int j=1; j<ThetaBins; j++){
      ThetaBinCenters.push_back(dataspec[j*Ebins].t);
      ThetaBinLowEdges.push_back(ThetaBinCenters[j-1] + 0.5*(ThetaBinCenters[j]-ThetaBinCenters[j-1]));
      ThetaBinWidths.push_back(ThetaBinLowEdges[j]-ThetaBinLowEdges[j-1]);
    }
    ThetaBinLowEdges.push_back(Tmax);
    ThetaBinWidths.push_back(ThetaBinLowEdges[ThetaBins]-ThetaBinLowEdges[ThetaBins-1]);
    
    cout << "** ReadData3DFromText: Creating spectrum objects" << endl;
    dataExp = new gammaSpec(ThetaBins, Emin, Emax, Eres);
    dataExpErr = new gammaSpec(ThetaBins, Emin, Emax, Eres);
    SumSpec = new gammaSpec(ThetaBins, Emin, Emax, Eres);
    bg_onetheta = new gammaSpec(1, Emin, Emax, Eres);
    
    //Array with information on polar angle bin exclusion
    if(ExcludedAngles) delete[] ExcludedAngles;
    ExcludedAngles = new bool[ThetaBins]; 
    
    //fill exp. Data to gammaSpec object
    for(int i=0; i<ThetaBins; i++){
     for(int j=0; j<Ebins; j++){
        dataExp->N[i][j]=dataspec[(i*Ebins)+j].N;
        dataExpErr->N[i][j]=dataspec[(i*Ebins)+j].dN;
      }
      ExcludedAngles[i]=false;
    }
    
    //print some information
    cout << "** Read experimental data from text file '"<<name<<"': "<<endl
         <<"** "<<ThetaBins<<" polar angle bins from " << Tmin <<"° to "<<Tmax<<"°"<<endl
         <<"** "<<Ebins<<" Energy bins from "<<Emin<<"keV to "<<Emax<<"keV"<<endl
         <<"** "<<ev_count<<" Events in the spectra"<<endl;   
    
     
    //Init Array and vectors containing infos on gamma detector solid angle, projected ion tracks, ...
    reader->InitPolarAngles(ThetaBins); 
    
    //init FitRegions Array of Vectors
    if(FitRegions.size()){FitRegions.clear();}
    FitRegions = vector<vector<Double_t> > (ThetaBins, vector<Double_t>(0));
    
    //init BGRegions Array of Vectors
    if(BGFitRegions.size()){BGFitRegions.clear();}
    BGFitRegions = vector<vector<Double_t> > (ThetaBins, vector<Double_t>(0));
        
    //init the Alignment vector (offsets in energy)
    Alignment.clear();
    Alignment = vector<Double_t> (ThetaBins, 0.);
    
    //find useful number of threads to be used
    nThreadsShape = min(reader->getNumCores(), ThetaBins);
    
    //Create Instance of ShapeCalculator
    SCalc = new ShapeCalculator(nThreadsShape);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

Double_t FitManager3D::GetCountsOverBG(int th, int Elo, int Ehi, bool refreshFunction){
  if(refreshFunction){
	ApplyPars();
	FunctionRefresh=true;
	
	//switch off minuit output
	minuit->Command("SET PRINT -1");
	
	minuit->Command("CALL FCN");
	
	//reset minuit output
	minuit->Command("SET PRINT 1");  
	
	FunctionRefresh=false;
    }
 
    Elo = max(0, Elo);
    Ehi = min(Ehi, Ebins-1);
    
    Double_t counts=0.;
    
    for(int i=Elo; i<=Ehi; i++){
       counts+=(dataExp->N[th][i] - SCalc->GetBGspec()->N[th][i]);
    }
    return counts;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

Double_t FitManager3D::GetCountsOverBGtotal(int Elo, int Ehi, bool refreshFunction){
  if(refreshFunction){
	ApplyPars();
	FunctionRefresh=true;
	
	//switch off minuit output
	minuit->Command("SET PRINT -1");
	
	minuit->Command("CALL FCN");
	
	//reset minuit output
	minuit->Command("SET PRINT 1");  
	
	FunctionRefresh=false;
    }
 
    Elo = max(0, Elo);
    Ehi = min(Ehi, Ebins-1);
    
    Double_t counts=0.;
    for(int th=0; th<ThetaBins; th++){
      if(!IsExcluded(th)){
	for(int i=Elo; i<=Ehi; i++){
	  counts+=(dataExp->N[th][i] - SCalc->GetBGspec()->N[th][i]);
	}
      }
    }
    return counts;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

TH1F* FitManager3D::GetFitHisto(int th, bool refreshFunction){
  if(refreshFunction){
      ApplyPars();
      FunctionRefresh=true;
      
      //switch off minuit output
      minuit->Command("SET PRINT -1");
      
      minuit->Command("CALL FCN");
      
      //reset minuit output
      minuit->Command("SET PRINT 1");  
      
      FunctionRefresh=false;
  }
  char txt[100];
  char txt2[100];
  sprintf(txt, "Fit%i", th);
  sprintf(txt2, "Fit function for angle bin %i", th);
  return histo->exportSpec(SumSpec, txt, txt2,th); 
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

TH2F* FitManager3D::GetFitHisto(bool refreshFunction){
  if(refreshFunction){
      ApplyPars();
      FunctionRefresh=true;
      
      //switch off minuit output
      minuit->Command("SET PRINT -1");
      
      minuit->Command("CALL FCN");
      
      //reset minuit output
      minuit->Command("SET PRINT 1");  
      
      FunctionRefresh=false;
  }
  return histo->export3DSpec(SumSpec, "FitHist3D", "Fit3D"); 
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

TH1F* FitManager3D::GetFitResidualHisto(int th, bool refreshFunction){
  
  if(refreshFunction){
      ApplyPars();
      FunctionRefresh=true;
      
      //switch off minuit output
      minuit->Command("SET PRINT -1");
      
      minuit->Command("CALL FCN");
      
      //reset minuit output
      minuit->Command("SET PRINT 1");  
      
      FunctionRefresh=false;
  }
  char txt[100];
  char txt2[100];
  sprintf(txt, "FitResHist%i", th);
  sprintf(txt2, "Fit Residuals for angle bin %i", th);
  return histo->exportResidualSpec(dataExp, dataExpErr, SumSpec, txt, txt2, th); 
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

TH1F* FitManager3D::GetFitResidualHistoRange(int th, bool refreshFunction){
  
  if(refreshFunction){
      ApplyPars();
      FunctionRefresh=true;
      
      //switch off minuit output
      minuit->Command("SET PRINT -1");
      
      minuit->Command("CALL FCN");
      
      //reset minuit output
      minuit->Command("SET PRINT 1");  
      
      FunctionRefresh=false;
  }
  char txt[100];
  char txt2[100];
  sprintf(txt, "FitResHistRange%i", th);
  sprintf(txt2, "Fit Residuals inside fit regions for angle bin %i", th);
  return histo->exportResidualSpecRange(dataExp, dataExpErr, SumSpec, txt, txt2, th); 
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

TH1F* FitManager3D::GetFitResidualDist(int th, Double_t firstE, Double_t lastE, bool refreshFunction){
  if(refreshFunction){
      ApplyPars();
      FunctionRefresh=true;
      
      //switch off minuit output
      minuit->Command("SET PRINT -1");
      
      minuit->Command("CALL FCN");
      
      //reset minuit output
      minuit->Command("SET PRINT 1");  
      
      FunctionRefresh=false;
  }
  char txt[100];
  char txt2[100];
  sprintf(txt, "FitResDistHist%i", th);
  sprintf(txt2, "Fit Residuals distribution for angle bin %i", th);
  return histo->exportResidualDist(dataExp, dataExpErr, SumSpec, txt, txt2, th, firstE, lastE); 
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

Double_t FitManager3D::GetFitResidualMean(int th, Double_t firstE, Double_t lastE){
  Double_t mean=0.;
  Double_t emin, emax;
  Int_t bins=0;
  for(unsigned int k=0; k<FitRegions[th].size(); k+=2){      //mean only over fit regions and within region given by firstE, lastE
      if(firstE>=0 && lastE>=0){
	  emin=max(firstE, FitRegions[th][k]);
	  emax=min(lastE, FitRegions[th][k+1]);
      }else{
	  emin=FitRegions[th][k];
	  emax=FitRegions[th][k+1];
      }
        
      for(int i=int((emin-GetEMin())/GetERes()); i<int((emax-GetEMin())/GetERes()); i++){
	bins++;
	if(dataExpErr->N[th][i]>0) mean+=(dataExp->N[th][i]-SumSpec->N[th][i])/(sqrt(dataExpErr->N[th][i]*dataExpErr->N[th][i]));
       
      }
  }
  if(mean==0) return mean;
  else return mean/bins;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

TH2F* FitManager3D::GetFitResidualHisto(bool refreshFunction){
  if(refreshFunction){
      ApplyPars();
      FunctionRefresh=true;
      
      //switch off minuit output
      minuit->Command("SET PRINT -1");
      
      minuit->Command("CALL FCN");
      
      //reset minuit output
      minuit->Command("SET PRINT 1");  
      
      FunctionRefresh=false;
  }
  return histo->export3DresidualSpec(dataExp, dataExpErr, SumSpec, "FitResHist3D", "Fit3D Residuals"); 
}


//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

TH2F* FitManager3D::GetData(){
return histo->export3DSpecAllErr(dataExp, dataExpErr, "ExpDataFull", "Experimental Data TH2");
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

TH1F* FitManager3D::GetData(int th){
  char txt[100];
  char txt2[100];
  sprintf(txt, "ExpData%i", th);
  sprintf(txt2, "Experimental Data for angle bin %i", th+1);
  
 return histo->exportSpecErr(dataExp, dataExpErr, txt, txt2, th);  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

TH1F* FitManager3D::GetDataRange(int th){char txt[100];
  char txt2[100];
  sprintf(txt, "ExpDataRanged%i", th);
  sprintf(txt2, "Experimental Data in the fit regions for angle bin %i", th+1);
  return histo->exportSpecErrRange(dataExp, dataExpErr, txt, txt2, th);  
}


//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

Int_t FitManager3D::GetThetaBin(float f){
  
  if(f > Tmax || f< Tmin) return -1;
  Int_t bin=0;
  while(f>ThetaBinLowEdges[bin+1]){
    bin++;
  }
  
  return bin;  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitManager3D::SetNThreadsFit(int n){
  nThreadsShape=n;
  SCalc->SetNThreads(n);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

Double_t FitManager3D::GetExpDataCont(int i, int j){return dataExp->N[i][j];}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

Double_t FitManager3D::GetExpDataErrorSquare(int i, int j){return dataExpErr->N[i][j]*dataExpErr->N[i][j];}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitManager3D::PlotOneAngle(Double_t theta){
  WriteFileOneAngle(theta, (char *)"tmpOneTheta.spc");
  cout << "** PlotFit: create plot command file"<<endl;
  ofstream of("plot.gnu", ios::out); // output file
  of << "set title 'GAMMA SPECTRUM: Data, fit and background for angle theta="<<theta<<"°'"<< endl;
  of << "set xrange ["<<Emin<<":"<<Emax<<"]"<<endl;
  of << "set xlabel 'E [keV]'" << endl;
  of << "set ylabel 'N'" << endl;
  of << "set grid" << endl;
  of << "p 'tmpOneTheta.spc' u 1:2 w histeps t 'data'"<<endl;    
  of << "replot 'tmpOneTheta.spc' u 1:3 w histeps t 'Fit'"<<endl;
  of << "replot 'tmpOneTheta.spc' u 1:4 w histeps t 'Background'"<<endl;
  of.close();
  cout << "** PlotSpec: file closed. calling gnuplot"<<endl;
  if(system("gnuplot -persist plot.gnu")){};
  if(system("rm plot.gnu")){};
//  if(system("rm tmp.spc")){};
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitManager3D::WriteFileOneAngle(Int_t tbin, char name[]){
  cout << "** writing spectrum, spectum uncertainty, fit, background, residuals and FitRegion-Flag (1, 0) to file " << name <<endl;
  ofstream of(name, ios::out); // output file
  Double_t En; 
  
  ApplyPars();
  
  FunctionRefresh=true;
  
  //switch off minuit output
  minuit->Command("SET PRINT -1");
  
  minuit->Command("CALL FCN");
  
  //reset minuit output
  minuit->Command("SET PRINT 1");  
  
  FunctionRefresh=false;

  
  for(int i=0; i<Ebins; i++){
    En=Emin + i*Eres;  
    if(dataExpErr->N[tbin][i] > 0) of <<En <<"        "<<dataExp->N[tbin][i]<<"        "<<dataExpErr->N[tbin][i] <<"	"
       <<SumSpec->N[tbin][i]<<"     "<<SCalc->GetBGspec()->N[tbin][i] <<"	" <<(dataExp->N[tbin][i]-SumSpec->N[tbin][i])/(dataExpErr->N[tbin][i])<< "	" << IsInFitRegion(tbin, i) << endl; 
    else  of <<En <<"        "<<dataExp->N[tbin][i]<<"        "<<0 <<"	" <<SumSpec->N[tbin][i]<<"     "<<SCalc->GetBGspec()->N[tbin][i] 
       <<"	" <<(dataExp->N[tbin][i]-SumSpec->N[tbin][i])<< "	" << IsInFitRegion(tbin, i)<<endl; 
  }
  of.close();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitManager3D::Write3Dfile(char name[]){
    cout << "** Saving fit histogram in file '" << name <<"'"<<endl;
  
    ofstream of(name, ios::out); // output file
 
    Double_t En, theta;
  
    ApplyPars();
    
    FunctionRefresh=true;
    
    //switch off minuit output
    minuit->Command("SET PRINT -1");
    
    minuit->Command("CALL FCN");
    
    //reset minuit output
    minuit->Command("SET PRINT 1");  
    
    FunctionRefresh=false;
    
    of << "# angle\tenergy\tfit\tbackground\tresiduals\tdata\tdataError\tfit-region-flag"<<endl;
    for(int j=0; j<ThetaBins; j++){//=tincr){
        theta=ThetaBinCenters[j];
        for(int i=0; i<Ebins; i++){//+=eincr){
            En=Emin + i*Eres;
	    
	    if(dataExpErr->N[j][i] > 0) of << theta << "	" << En <<"        "<<SumSpec->N[j][i]<<"     "<<SCalc->GetBGspec()->N[j][i] <<"	" <<(dataExp->N[j][i]-SumSpec->N[j][i])/(dataExpErr->N[j][i])<< "	" <<dataExp->N[j][i]<<"        "<<dataExpErr->N[j][i] <<"	"<< IsInFitRegion(j, i)<<endl; 
	    else  of << theta << "	" << En <<"        " <<SumSpec->N[j][i]<<"     "<<SCalc->GetBGspec()->N[j][i] <<"	" <<(dataExp->N[j][i]-SumSpec->N[j][i])<< "	" <<dataExp->N[j][i]<<"        "<<0 <<"	"<< IsInFitRegion(j, i)<<endl; 
	    
        }
     }
    of.close();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitManager3D::ExportFit(){
  
    Bool_t IsASCII=false;
    Bool_t IsROOT=false;
    
    const char *filetypes[] = { "ASCII spectrum",    "*.spc",
                              "ROOT file",    "*.root",
                              0,               0 };
    TGFileInfo fi;
    fi.fFileTypes = filetypes;
    fi.fIniDir    = StrDup(sHandler->GetCWD());
    new TGFileDialog(sHandler->GetClRoot(), sHandler->GetSWin(), kFDSave, &fi);
    
    string tmp_string, fName;
    if(fi.fFilename){
	tmp_string = string(fi.fFilename);
    }else{
      return;
    }
    
    fName=tmp_string;
    
    if(fi.fFileTypeIdx==0) IsASCII=true;
    if(fi.fFileTypeIdx==2) IsROOT=true;

    if(IsASCII && (tmp_string.substr(tmp_string.length()-4, tmp_string.length()) != ".spc")) fName.append(".spc");
    if(IsROOT && (tmp_string.substr(tmp_string.length()-5, tmp_string.length()) != ".root")) fName.append(".root");
  
    if(IsASCII){	//export to ascii
	Write3Dfile(const_cast<char*>(fName.c_str()));
    }else if(IsROOT){	//export to root
	histo->Save(const_cast<char*>(fName.c_str()), GetFitHisto(), "APCAD calculated lineshape", true);
    }
      
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitManager3D::Plot3D(){
  Write3Dfile((char *)"3Dtmp.spc");
  ofstream of("plot3D.gnu", ios::out);          // output file
  of << "set title 'GAMMA SPECTRUM: Data, fit and background'"<< endl;
  of << "set xrange ["<<Tmin<<":"<<Tmax<<"]"<<endl;
  of << "set xlabel 'polar angle [°]'" << endl;
  of << "set ylabel 'E [keV]'" << endl;
  of << "set yrange ["<<Emin<<":"<<Emax<<"]"<<endl;
  of << "set zlabel 'N'" << endl;
  of << "set grid" << endl;
  of << "set pointsize 0.3"<<endl;
  of << "sp '3Dtmp.spc' u 1:2:6 w lines t 'Background' lt 3"<<endl;  
  of << "replot '3Dtmp.spc' u 1:2:5 w lines t 'Fit' lt 2"<<endl;
  of << "replot '3Dtmp.spc' u 1:2:3 w points lt 1 pt 7 t 'Data'"<<endl;
  of.close();
  cout << "** Plot3D: Calling gnuplot"<<endl;
  if(system("gnuplot -persist plot3D.gnu")){};
  if(system("rm plot3D.gnu")){}; 
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

