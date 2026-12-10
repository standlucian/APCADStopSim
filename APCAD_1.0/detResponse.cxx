/// ****************************************************************
/// ** FILE: detResponse.cxx
/// ** Provides detector response functions
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************


#include "detResponse.h"
#include "fitmanager3D.h"

/// ///////////////////////
/// Interface Class
/// ///////////////////////

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

DetResponse::DetResponse(const Double_t* parameters, Int_t tBin):RespPars(parameters), thetaBin(tBin), fwhm(parameters[0]), erf_norm(1.6651092222/parameters[0]){
  
  //select response function
  int rType=SessionHandler::getInstance()->GetSInfoPointer()->respFtype;
  
  FitManager3D* fManager3D=FitManager3D::getInstance();
  
  WithStep = (rType%(fManager3D->n_RespFuncTypes/2)) >= (fManager3D->n_RespFuncTypes/4);
  WithEFunc= rType>=(fManager3D->n_RespFuncTypes/2);
 
  Int_t offset=0;
  if(WithEFunc) offset=1;
  
  rType=rType%(fManager3D->n_RespFuncTypes/4);
  
  StepPar = FitManager3D::getInstance()->GetNParsResp(rType)+offset;
    
  switch(rType){
      case 0: 
	  ActualResponse = new GaussianResponse(RespPars, thetaBin, offset);
          break;
      case 1: 
	  ActualResponse = new GamanalResponse(RespPars, thetaBin, offset);
          break;
      case 2: 
	  ActualResponse = new HypermetResponse(RespPars, thetaBin, offset);
          break;
      default: cout << "XXX UNKNOWN RESPONSE FUNCTION TYPE: " <<SessionHandler::getInstance()->GetSInfoPointer()->respFtype << endl;
          break;

  }  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

DetResponse::~DetResponse(){
  delete ActualResponse;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void DetResponse::Response(Double_t En, Double_t n_counts, gammaSpec* Spec3D){
  if(WithEFunc){
    fwhm=RespPars[0]+RespPars[1]*sqrt(En);
    erf_norm=1.6651092222/fwhm;
  }
  
  ActualResponse->Response(En, n_counts, fwhm, erf_norm, Spec3D);
  if(WithStep && n_counts){
    ActualResponse->StepFunc(En, n_counts*RespPars[StepPar]/100., fwhm, erf_norm, Spec3D);
  }
}

/// ///////////////////////
/// Response Base Class
/// ///////////////////////

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

Double_t RespBase::FractionGauss(Double_t En, Double_t a, Double_t b, Double_t erf_norm){
  if(a>=b) return 0;
  return (erf((En-a)*erf_norm) - erf((En-b)*erf_norm))/2;
}
//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void RespBase::StepFunc(Double_t En, Double_t height, Double_t fwhm, Double_t erf_norm, gammaSpec* Spec3D){
//   cout << "RespBase: RespPar[0]=" << fwhm << endl;
//   cout << "          RespPar[1]=" << RespPars[1] << endl;
//   cout << "          RespPar[2]=" << RespPars[2] << endl;
//   cout << "          RespPar[3]=" << RespPars[2] << endl;
//   cout << "          RespPar[4]=" << RespPars[3] << endl;
  
  
  //step function only contributes below the peak position plus 3 fwhm
  //do nothing if peak is below the low energy end of the spectrum
  if(En+3*fwhm < Spec3D->GetEMin()) return;
  
  int lowBin = Spec3D->GetBin(max(Spec3D->GetEMin(), En-3*fwhm));
  int highBin = Spec3D->GetBin(min(Spec3D->GetEMax(), En+3*fwhm));
  
  //for all energies below peak minus 3 fwhm, add a constant value
  for(int ebin=0; ebin < lowBin; ebin++){
    Spec3D->N[thetaBin][ebin]+=height;
  }
  
  //for all energies between peak energy plus/minus 3 fwhm, add an error function-like step
  for(int ebin=lowBin; ebin <= highBin; ebin++){
    Spec3D->N[thetaBin][ebin]+=0.5*height*erfc((Spec3D->E[ebin]+0.5*Spec3D->GetERes()-En)*erf_norm);
  }
}

/// ///////////////////////
/// Gaussian Response
/// ///////////////////////

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void GaussianResponse::Response(Double_t En, Double_t n_counts, Double_t fwhm, Double_t erf_norm, gammaSpec* Spec3D){
  if(!n_counts) return;
  
  //give response from -3fwhm to +3fwhm of detector resolution
  if(En+3*fwhm < Spec3D->GetEMin() || En-3*fwhm > Spec3D->GetEMax()) return;
  
  //first and last energy bin to be filled
  b1=Spec3D->GetBin(max(Spec3D->GetEMin(), En-3*fwhm));
  b2=Spec3D->GetBin(min(Spec3D->GetEMax(), En+3*fwhm));
  
  
   for(Int_t bin=b1; bin<=b2; bin++){
       //spec[GetBin(ene)].cont+=Spec3D->GetERes()*n_counts*gauss_norm*exp(-(ene-En)*(ene-En)/sigma2);	//approximation
       fraction=(erf((En-Spec3D->E[bin])*erf_norm) - erf((En-(Spec3D->E[bin]+Spec3D->GetERes()))*erf_norm))/2;
       Spec3D->N[thetaBin][bin]+=n_counts*fraction;	//exact number
   }
  
}

/// ///////////////////////
/// GAMANAL Response
/// ///////////////////////

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void GamanalResponse::Response(Double_t En, Double_t n_counts, Double_t fwhm, Double_t erf_norm, gammaSpec* Spec3D){
  
  //no counts -> no response
  if(!n_counts) return;
  
  //if tail has less than 10^-5 of the peak area use a gaussian
  if(RespPars[1+offset]<1e-6){
    GaussianResponse GaussResp(RespPars, thetaBin, offset);
    GaussResp.Response(En, n_counts, fwhm, erf_norm, Spec3D);
    return;
  }
    
  //do nothing if peak is outside spectrum
  if(RespPars[1+offset]*FractionTailGAMANAL(En, Spec3D->GetEMin(),Spec3D->GetEMax(), RespPars[2+offset], RespPars[3+offset], fwhm)+ (1-RespPars[1+offset])*FractionGauss(En, Spec3D->GetEMin(),Spec3D->GetEMax(), erf_norm)<0.00001){
   return;  //less then 10e-5 of the counts are within the spectrum
  }
  
  //tail is on the left side, on the right side calculate spectrum until 3*fwhm of the gaussian part
  Double_t upperE = 3*fwhm;
  
  //find the first bin for the loop (going from high to low energy): either the last bin or the one corresponding to En+upperE
  Int_t loop_bin=Spec3D->GetBin(min(Spec3D->GetEMax(),En+upperE+Spec3D->GetERes()));
  Double_t SumArea=0.;
  Double_t fraction;
  
  
  //loop over energy bins in reverse order
  do{
     fraction=RespPars[1+offset]*FractionTailGAMANAL(En, Spec3D->E[loop_bin], Spec3D->E[loop_bin]+Spec3D->GetERes(), RespPars[2+offset], RespPars[3+offset], fwhm) + (1-RespPars[1+offset])*FractionGauss(En, Spec3D->E[loop_bin], Spec3D->E[loop_bin]+Spec3D->GetERes(), erf_norm);   
       Spec3D->N[thetaBin][loop_bin]+=n_counts*fraction;
       SumArea+=fraction;
    loop_bin--;
  }while(1-SumArea>0.0001 && loop_bin>0); //run the loop until at least 99.99% of the events are distributed
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

Double_t GamanalResponse::FractionTailGAMANAL(Double_t En, Double_t a, Double_t b, Double_t par2, Double_t par3, Double_t fwhm){
  if(a>b) return FractionTailGAMANAL(En, b, a, par2, par3, fwhm);
  if(a>En) return 0;
  if(b>En) return FractionTailGAMANAL(En, a, En, par2, par3, fwhm);

  Double_t sqP3=sqrt(par3);
  Double_t sq2P3=sqrt(2*par3);
  
  return (exp((-1)*En*par2)*((-2)*(exp(a*par2)-exp(b*par2))*sqP3 + (exp((En*par2)+((par2*par2*fwhm*fwhm)/(2*par3)))*par2*sq2Pi*fwhm*(erf(((En-b)*par3 + par2*fwhm*fwhm)/(sq2P3*fwhm))-erf(((En-a)*par3 + par2*fwhm*fwhm)/(sq2P3*fwhm))))))/(2*sqP3 - (exp((par2*par2*fwhm*fwhm)/(2*par3))*par2*sq2Pi*fwhm*(1-erf((par2*fwhm)/(sq2P3)))));
  
}

/// ///////////////////////
/// HYPERMET Response
/// ///////////////////////

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void HypermetResponse::Response(Double_t En, Double_t n_counts, Double_t fwhm, Double_t erf_norm, gammaSpec* Spec3D){
  
  //no counts -> no response
  if(!n_counts) return;
  
  //if tail has less than 10^-5 of the peak area use a gaussian
  if(RespPars[1+offset]<1e-6){
    GaussianResponse GaussResp(RespPars, thetaBin, offset);
    GaussResp.Response(En, n_counts, fwhm, erf_norm, Spec3D);
    return;
  }
    
  //do nothing if peak is outside spectrum
  if(RespPars[1+offset]*FractionTailHYPERMET(En, Spec3D->GetEMin(),Spec3D->GetEMax(), RespPars[2+offset], RespPars[3+offset], fwhm)+ (1-RespPars[1+offset])*FractionGauss(En, Spec3D->GetEMin(),Spec3D->GetEMax(), erf_norm)<0.00001){
   return;  //less then 10e-5 of the counts are within the spectrum
  }
  
  //tail is on the left side, on the right side calculate spectrum until 3*fwhm of the gaussian part
  Double_t upperE = 3*fwhm;
  
  //find the first bin for the loop (going from high to low energy): either the last bin or the one corresponding to En+upperE
  Int_t loop_bin=Spec3D->GetBin(min(Spec3D->GetEMax(),En+upperE+Spec3D->GetERes()));
  Double_t SumArea=0.;
  Double_t fraction;
  
  //loop over energy bins in reverse order
  do{
     fraction=RespPars[1+offset]*FractionTailHYPERMET(En, Spec3D->E[loop_bin], Spec3D->E[loop_bin]+Spec3D->GetERes(), RespPars[2+offset], RespPars[3+offset], fwhm) + (1-RespPars[1+offset])*FractionGauss(En, Spec3D->E[loop_bin], Spec3D->E[loop_bin]+Spec3D->GetERes(), erf_norm);   
       Spec3D->N[thetaBin][loop_bin]+=n_counts*fraction;
       SumArea+=fraction;
    loop_bin--;
  }while(1-SumArea>0.0001 && loop_bin>0); //run the loop until at least 99.99% of the events are distributed
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

Double_t HypermetResponse::FractionTailHYPERMET(Double_t En, Double_t a, Double_t b, Double_t par2, Double_t par3, Double_t fwhm){
  
  
   if(a>b) return FractionTailHYPERMET(En, b, a, par2, par3, fwhm);
   Double_t E1=a-En;
   Double_t E2=b-En;
  return 0.5*(
                erf(((E2)/(par3*fwhm))+((sq2-1)*0.5*par2*par3*fwhm))
              - erf(((E1)/(par3*fwhm))+((sq2-1)*0.5*par2*par3*fwhm))
              + exp(-0.25*par2*(((1-2*sq2)*par2*par3*par3*fwhm*fwhm)))*(
                    +exp(E2*par2)*(1-erf(((E2)/(par3*fwhm)) + ((par2*par3*fwhm)/(sq2))))
                    -exp(E1*par2)*(1-erf(((E1)/(par3*fwhm)) + ((par2*par3*fwhm)/(sq2))))
              ));
}