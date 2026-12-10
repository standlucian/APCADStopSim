/// ****************************************************************
/// ** FILE: gammaSpec.cxx
/// ** provides gamma-ray spectra
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#include "gammaSpec.h"


gammaSpec::gammaSpec(int n_Theta, Double_t E_min, Double_t E_max, Double_t E_res):nThetaBins(n_Theta), Emin(E_min), Emax(E_max), Eres(E_res), nEbins(int((E_max-E_min)/E_res+0.5)){
  fManager3D = FitManager3D::getInstance();
  
  
  theta = new Double_t[nThetaBins];
  
  N = new Double_t*[nThetaBins];
  E = new Double_t[nEbins];
  for(int i=0; i<nThetaBins; i++){
    N[i]=new Double_t[nEbins];
    theta[i]=fManager3D->GetTheta(i);
  }
  for(int i=0; i<nEbins; i++){
    E[i]=Emin + i*Eres;
  }
  
  Clear();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

gammaSpec::gammaSpec(gammaSpec* orig){
  fManager3D = FitManager3D::getInstance();
  
  nThetaBins=orig->GetNthetaBins();
  Emin=orig->GetEMin();
  Emax=orig->GetEMax();
  Eres=orig->GetERes();
  nEbins=orig->GetNEbins();
  
  theta = new Double_t[nThetaBins];
  
  N = new Double_t*[nThetaBins];
  E = new Double_t[nEbins];
  for(int i=0; i<nThetaBins; i++){
    N[i]=new Double_t[nEbins];
    theta[i]=orig->theta[i];
  }
  for(int i=0; i<nEbins; i++){
    E[i]=Emin + i*Eres;
  }
  
  Clear();
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

gammaSpec::~gammaSpec(){
  delete[] theta;
  delete[] E;
  for(int i=0; i<nThetaBins; i++){
    delete[] N[i];
  }  
  delete[] N;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

Int_t gammaSpec::GetBin(Double_t En){
   if(En<=Emax && En>=Emin){
     return int((En-Emin)/Eres);  
  }
  else{
     return -100;
  }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void gammaSpec::Clear(){
  for(int i=0; i<nThetaBins; i++){
    for(int j=0; j<nEbins; j++){
      N[i][j]=0;
    }
  }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void gammaSpec::Clear(Int_t tBin){
  for(int j=0; j<nEbins; j++){
    N[tBin][j]=0;
  }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void gammaSpec::CopyByAngle(int thisSpecAngle, gammaSpec *otherSpec, int otherAngle){
  for(int e=0; e<nEbins; e++){
    N[thisSpecAngle][e]=otherSpec->N[otherAngle][e];
  }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

gammaSpec gammaSpec::operator+(gammaSpec const& rhs){
  
  //check if spectra are compatible
  if(nThetaBins != rhs.nThetaBins || nEbins != rhs.nEbins || E[0] != rhs.E[0] || theta[0] != rhs.theta[0] || E[nEbins-1] != rhs.E[nEbins-1] || theta[nThetaBins-1] != rhs.theta[nThetaBins -1]){
    cout <<" trying to add (+) imcompatible gamma spectra!" << endl;
    return rhs;
  }
  
  gammaSpec sum(this);
  
  for(int i=0; i<nThetaBins; i++){
    for(int e=0; e<nEbins; e++){
      sum.N[i][e] = N[i][e] + rhs.N[i][e];
    }
  }
  
  return sum;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void gammaSpec::operator+=(gammaSpec const& rhs){
  
  //check if spectra are compatible
  if(nThetaBins != rhs.nThetaBins || nEbins != rhs.nEbins || E[0] != rhs.E[0] || theta[0] != rhs.theta[0] || E[nEbins-1] != rhs.E[nEbins-1] || theta[nThetaBins-1] != rhs.theta[nThetaBins -1]){
    cout <<" trying to add (+=) imcompatible gamma spectra!" << endl;
    
    cout << "lhs: nEbins = " << nEbins << ", E[0]=" << E[0] << ", E[last]=" << E[nEbins-1] <<", nThetaBins=" << nThetaBins <<", theta[0]=" << theta[0] << ", theta[last]=" << theta[nThetaBins-1] << endl;
    cout << "rhs: nEbins = " << rhs.nEbins << ", E[0]=" << rhs.E[0] << ", E[last]=" << rhs.E[nEbins-1] <<", nThetaBins=" << rhs.nThetaBins <<", theta[0]=" << rhs.theta[0] << ", theta[last]=" << rhs.theta[nThetaBins-1] << endl;
    return;
  }
  
  for(int i=0; i<nThetaBins; i++){
    for(int e=0; e<nEbins; e++){
      N[i][e] += rhs.N[i][e];
    }
  }
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void gammaSpec::operator=(gammaSpec const& rhs){
  //check if spectra are compatible
  if(nThetaBins != rhs.nThetaBins || nEbins != rhs.nEbins || E[0] != rhs.E[0] || theta[0] != rhs.theta[0] || E[nEbins-1] != rhs.E[nEbins-1] || theta[nThetaBins-1] != rhs.theta[nThetaBins -1]){
    cout <<" trying to assign (=) imcompatible gamma spectra!" << endl;
    return;
  }
  
  for(int i=0; i<nThetaBins; i++){
    for(int e=0; e<nEbins; e++){
      N[i][e] = rhs.N[i][e];
    }
  }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void gammaSpec::operator*(double const& rhs){  
  for(int i=0; i<nThetaBins; i++){
    for(int e=0; e<nEbins; e++){
      N[i][e] *= rhs;
    }
  }
}

