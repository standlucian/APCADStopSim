/// ****************************************************************
/// ** FILE: gammaSpec.cxx
/// ** provides gamma-ray spectra
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#ifndef gammaspec_h
#define gammaspec_h 1

#include "fitmanager3D.h"

using std::ios;
using namespace std;

class FitManager3D;

class gammaSpec
{
public:
  //default constructor
  gammaSpec(int n_Theta, Double_t E_min, Double_t E_max, Double_t E_res);
  //copy constructor, returns EMPTY spectrum
  gammaSpec(gammaSpec* orig);
  
  
  ~gammaSpec();
  
  void Clear();
  
  void Clear(Int_t tBin);
  
  //copy spectrum in angle-bin 'otherAngle' in spectrum 'otherSpec' into angle-bin "thisSpecAngle' of this object
  void CopyByAngle(int thisSpecAngle, gammaSpec *otherSpec, int otherAngle);
  
  inline Double_t GetEMax(){return Emax;};
  inline Double_t GetEMin(){return Emin;};
  inline Double_t GetERes(){return Eres;};
  inline Int_t GetNEbins(){return nEbins;};
  inline Int_t GetNthetaBins(){return nThetaBins;};
  
  Int_t GetBin(Double_t En);
  
  Double_t **N;
  Double_t *E;
  Double_t *theta;
  
  //Operators
  gammaSpec operator+(gammaSpec const& rhs);
  void operator+=(gammaSpec const& rhs);
  void operator=(gammaSpec const& rhs);
  void operator*(double const& rhs);
  
private:
  
  FitManager3D* fManager3D;
  
  int nThetaBins;
  Double_t Emin;
  Double_t Emax;
  Double_t Eres;
  int nEbins;
};

#endif