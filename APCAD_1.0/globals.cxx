/// ****************************************************************
/// ** FILE: globals.cxx
/// ** provides global functions for fitting, file-path handling etc.
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

//Standart classes
#include <iostream>
#include <cstdlib>
#include <sstream>
#include <string>

//Own classes
#include "readmatrix.h"
#include "histohandler.h"
#include "decayhandler.h"
#include "fitmanager3D.h"
#include "sessionhandler.h"


///
#include <iostream>
#include <iomanip>
///

#include "globals.h"
#include "gammaSpec.h"

/// ////////////////////////////////////////////////////////////
/// Public Functions
/// ///////////////////////////////////////////////////////////

int pThisTbin;
Double_t TwoPi=8*atan2(1,1);

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

/// //////////////////////////////////////////////////////////////////
/// relative file path of "instring" for the current directory "cwd"
/// //////////////////////////////////////////////////////////////////

string RelPath(string instring, string cwd){
  if(instring == "---") return instring; //do nothing if file path is "---" (=no file set)
  if(instring.substr(0,3) == "../") return instring; //do nothing if file path is relative
  
  //ensure that cwd ends with '/'
  if(cwd.substr(cwd.length()-1, 1) != "/"){
    cwd = cwd + "/";
  }
  
  string out;

  int nextInPath=0;
  int prevInPath=0;
  int nextInCWD=0;
  int prevInCWD=0;
  bool same=true;

  nextInPath=instring.find_first_of("/",0);
  nextInCWD=instring.find_first_of("/",0);

  //number of common directories in target filename and cwd
  while(same){
	  prevInPath=nextInPath;
	  prevInCWD=nextInCWD;

	  nextInPath=instring.find_first_of("/",nextInPath+1);
	  nextInCWD=cwd.find_first_of("/",nextInCWD+1);
	  
	  if(nextInPath<0 || nextInCWD<0) same=false;
	  else same=(instring.substr(prevInPath+1, nextInPath-prevInPath-1)==cwd.substr(prevInCWD+1, nextInCWD-prevInCWD-1));
  }

  //number of subdirectories that one has to go down in order to reach the common file path of target and cwd
  int nDirs;
  if(int(cwd.length()) == prevInPath) nDirs=0;
  else nDirs=std::count(cwd.begin()+prevInPath+1, cwd.end(), '/')+1;

  //file path from common folder to target filename
  string toFolder=instring.substr(prevInPath+1, instring.length()-prevInPath-1);

  //generate relative path
  for(int i=1; i<nDirs; i++) out.append("../");
  out.append(toFolder);

  return out;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

/// //////////////////////////////////////////////////////////////////
/// absolute file path of "instring" for the current directory "cwd"
/// //////////////////////////////////////////////////////////////////

string AbsPath(string instring, string cwd){

  if(instring == "---") return instring; //do nothing if file path is "---" (=no file set)
  if(instring.substr(0,1) == "/") return instring; //do nothing if file path is absolute
  
  //ensure that cwd ends with '/'
  if(cwd.substr(cwd.length()-1, 1) != "/"){
    cwd = cwd + "/";
  }
  
  int goback=0;
  string relFolder="../";
  string::size_type start = 0;

  // count appearences of "../" in the relative path
  while ((start = instring.find(relFolder, start)) != string::npos) {
      ++goback;
      start += relFolder.length(); 
  }

  // the relative path without the "../"
  string remainer = instring.substr(goback*3, instring.length()-goback*3);

  // the absolute path that is common between the input and the cwd
  string toCommon=cwd.substr(0, cwd.length()-1); //exclude last '/'
  int lastSlash=0;

  for(int i=0; i<goback; i++){
    lastSlash=toCommon.find_last_of("/", toCommon.length());
    toCommon=toCommon.substr(0,lastSlash); //remove the last dir in the cwd
  }
  toCommon.append("/");

  // common path + the remainer of the relative path = absolute path
  string out=toCommon.append(remainer);

  return toCommon;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

/// //////////////////////////////////////////////////////////////////
/// replace expression "search" in string "subject" by "replace"
/// //////////////////////////////////////////////////////////////////

void ReplaceStringInPlace(std::string& subject, const std::string& search,
                          const std::string& replace) {
    size_t pos = 0;
    while((pos = subject.find(search, pos)) != std::string::npos) {
         subject.replace(pos, search.length(), replace);
         pos += replace.length();
    }
}

/// /////////////////////
/// BACKGROUND FUNCTION
/// /////////////////////

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

Double_t pBGFunc_from3D(Double_t *x, Double_t *par){
  // ---------- Function description ---------------------
  // It's for a 1D-Gamma Background, so the only variable of the function N(E) is Energy E
    FitManager3D* fitter = FitManager3D::getInstance();
    
    bool rangeflag=false;
    for(int i=0; i<int((fitter->GetCurrentBGFitRegions()).size()); i+=2){
       if(((x[0]-(0.5*fitter->GetERes()))>=(fitter->GetCurrentBGFitRegions())[i]) && ((x[0]-(0.5*fitter->GetERes())) <= (fitter->GetCurrentBGFitRegions())[i+1])){
	rangeflag=true;
	break;
      }
    }	//calling with parameters in regions that I want to do the fit in? -> rangeflag true = yes
    
    if(rangeflag){    
	Double_t val=0;	
	for(int i=0; i<=fitter->GetBGorder(); i++){
	  val+=par[i]*pow((x[0]-(0.5*fitter->GetERes())),i);
	  //cout << "order " << fitter->GetBGorder() <<": add " << par[i] <<"*"<<x[0]<<"^"<<fitter->GetBGorder()-i<<"->"<<val<<endl;
	}
	return val;
    }else{	//out of range
      TF1::RejectPoint();
      return 0;
    } 
}

/// ///////////////////////////////////////////
/// LINESHAPE FIT FUNCTION - COMPARISON + Chi²
/// ///////////////////////////////////////////

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void pFitFCN(Int_t &npar, Double_t *gin, Double_t &f, Double_t *par, Int_t iflag) {
  //npar= number of free parameters
  //gin -> gradients
  //f -> return value (chi² / likelyhood)
  //par -> vector of parameters
  //iflag -> flag stating what is this call for
    
  FitManager3D* fitter = FitManager3D::getInstance();
//   SessionHandler* sHandler = SessionHandler::getInstance();

  
  if(fitter->GetCancelFit()){
    f=-1;
    return;
  }
  
  /// check if calling with parameters different from the ones the last lineshape was calculated with
  /// if they're different, the lineshape is recalculated
  /// ////////////////////////////////////////////////////////////////////////////////////////////////////
  fitter->CheckForNewPars(par);
  
  /// calculate log-likelihood function
  /// ////////////////////////////
  //chi²-Value  
  Double_t logLikeli = 0.;
  Double_t emin;
  Double_t emax;
  Double_t ErrSq;
//   Double_t ErrSqrs=0;
//   Double_t funcErr=0;
  
  for(int i=0; i<fitter->GetThetaBins(); i++){
    while(i<fitter->GetThetaBins() && fitter->IsExcluded(i)) i++;       //don't use excluded angluar bins
    if(i>= fitter->GetThetaBins()){
      f = logLikeli;// /(fitter->GetNFitBins()-npar);
      break;
    }
    
    for(unsigned int k=0; k<(*(fitter->GetFitRegions()))[i].size(); k+=2){      //stay inside fit fitter->GetFitRegions() (energy limits)
        emin=(*(fitter->GetFitRegions()))[i][k];
        emax=(*(fitter->GetFitRegions()))[i][k+1];
        
      for(int j=int((emin-fitter->GetEMin())/fitter->GetERes()); j<int((emax-fitter->GetEMin())/fitter->GetERes()); j++){
	ErrSq=fitter->GetExpDataErrorSquare(i,j);
         if(ErrSq>0){
            /// 'old' ansatz: likelyhood function with uncertainties for fit function
	    //logLikeli += ln(2Pi*(daterror²+funcerror²)) + (fit-dat)²/(daterror²+funcerror²)
            // no assymetric error by log-likelihood function - >take max of SumSpecErrorUp, Lo
            /*
            funcErr=max(fitter->GetSumSpec()[i].spec[j].errorUP,fitter->GetSumSpec()[i].spec[j].errorLO);
            ErrSqrs = funcErr*funcErr + fitter->GetExpDataErrorSquare(i,j);
	    if(ErrSqrs<1){
		ErrSqrs=1;
	    }
	    
            logLikeli += log(TwoPi*ErrSqrs) + (fitter->GetSumSpec()[i].spec[j].cont-(fitter->GetExpDataCont(i,j)))*(fitter->GetSumSpec()[i].spec[j].cont-(fitter->GetExpDataCont(i,j)))/ErrSqrs; 
	    */
            /// burried. back to chisquare.
//         }
	   logLikeli += (fitter->GetSumSpec()->N[i][j]-(fitter->GetExpDataCont(i,j)))*(fitter->GetSumSpec()->N[i][j]-(fitter->GetExpDataCont(i,j)))/ErrSq;
	 }
      }
    }
  }
  
  //check if this is the best FCN so far in a fit
  if(logLikeli<fitter->GetLastFCNshown()){
	if(fitter->GetShowShapeAtFit() && fitter->GetFitFramPlotWin()) fitter->GetFitFramPlotWin()->Update(false);
	fitter->SetLastFCNshown(logLikeli);
  }
  
  //give pars to the fit tracker / status
  if(fitter->GetFTracker()) fitter->GetFTracker()->FeedPars(par, logLikeli);
  else if(fitter->GetFStatus()){
    fitter->GetFStatus()->Update(fitter->GetLastFCNshown());
  }

  f = logLikeli;// /(fitter->GetNFitBins()-npar);
//    cout << setprecision (2)<< f <<  endl;

}

/// ///////////////////////////////////
/// RANDOM NUMBERS FROM DISTRIBUTIONS
/// ///////////////////////////////////

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

float pGetGaussRND(float sigma){
    //return a random number sampled from a gaussian distribution with sigma
    
    if(sigma == 0.) return 0.;
    
    float x1= (float)random() / RAND_MAX;
    float x2= (float)random() / RAND_MAX;

    return sigma*(sqrt( -2 * log(x1) ) * cos( 2*M_PI *x2 ));
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

 double pRandomSinus(double ThetaLow, double ThetaHigh){
  
   float x1= (float)random() / RAND_MAX;
   
   double degree = M_PI/180;
   
  return acos(cos(ThetaLow*degree)+(cos(ThetaHigh*degree)-cos(ThetaLow*degree))*x1);
}