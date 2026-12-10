/// ****************************************************************
/// ** FILE: detResponse.h
/// ** Provides detector response functions
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#ifndef detResponse_h
#define detResponse_h 1

#include "gammaSpec.h"
#include "sessionhandler.h"

using namespace std;


/// Response base class
class RespBase
{
public:
  RespBase(const Double_t* parameters, Int_t tBin, Int_t os):RespPars(parameters), thetaBin(tBin), offset(os){/*empty*/};
  
  virtual ~RespBase(){/* empty */};
  
  
  const Double_t *RespPars;
  Int_t thetaBin;
  int offset;	    //an offset in parameter number depending on wether width is function of energy
  
  virtual void Response(Double_t En, Double_t n_counts, Double_t fwhm, Double_t erf_norm, gammaSpec* Spec3D)=0;
  
  Double_t FractionGauss(Double_t En, Double_t a, Double_t b,  Double_t erf_norm);
  
  void StepFunc(Double_t En, Double_t height, Double_t fwhm, Double_t erf_norm, gammaSpec* Spec3D);
  
private:
  
};
  


/// Interface class
class DetResponse
{
public:
  DetResponse(const Double_t* parameters, Int_t tBin);
  //constructor
  
  ~DetResponse();
  //default destructor
  
  void Response(Double_t En, Double_t n_counts, gammaSpec* Spec3D);
  //call response function
  
  
private:
  const Double_t *RespPars;
  Int_t thetaBin;  
  bool WithStep;		//add step function to response
  bool WithEFunc;	//width is functin of gamma-ray energy: w=w0+w1*sqrt(E), w0, w1 are the first two parameters
  Double_t fwhm;	    //FWHM of the gaussian part, may be calculated as function of energy
  Double_t erf_norm; //2*sqrt(log(2))/fwhm = 1/(sqrt2 * sigma)
  Int_t StepPar;		//index of the parameter containing the step-function height
  
  RespBase *ActualResponse;
};


/// Gaussian Response
class GaussianResponse : public RespBase
{
public:
  GaussianResponse(const Double_t* parameters, Int_t tBin, Int_t os):RespBase(parameters, tBin, os){/*empty*/};
  //constructor
  
  void Response(Double_t En, Double_t n_counts, Double_t fwhm, Double_t erf_norm, gammaSpec* Spec3D);
  
private:
  Double_t fraction;
  Int_t b1, b2;
};

/// Response with GAMANAL tail
class GamanalResponse : public RespBase
{
public:
  GamanalResponse(const Double_t* parameters, Int_t tBin, Int_t os):RespBase(parameters, tBin, os){sq2Pi = sqrt(8*atan2(1,1));};
  //constructor
  
  void Response(Double_t En, Double_t n_counts, Double_t fwhm, Double_t erf_norm, gammaSpec* Spec3D);
  
private:
  Double_t sq2Pi; //sqrt(2*Pi);
  
  Double_t FractionTailGAMANAL(Double_t En, Double_t a, Double_t b, Double_t par2, Double_t par3, Double_t fwhm);
  //Integral of response function with low-energy tail of the GAMANAL type [see e.g. NIM A 178 (1980), 499-512] 
  //with centroid E0 from E=a to b satisfying FractionGAMANAL(E0, -intfy, infty)=1
    
};


/// Response with HYPERMET tail
class HypermetResponse : public RespBase
{
public:
  HypermetResponse(const Double_t* parameters, Int_t tBin, Int_t os):RespBase(parameters, tBin, os){sq2=sqrt(2);};
  //constructor
  
  void Response(Double_t En, Double_t n_counts, Double_t fwhm, Double_t erf_norm, gammaSpec* Spec3D);
  
private:
  Double_t sq2; //sqrt(2)
  
  Double_t FractionTailHYPERMET(Double_t En, Double_t a, Double_t b, Double_t par2, Double_t par3, Double_t fwhm);
  //Integral of response function with low-energy tail of the GAMANAL type [see e.g. NIM A 178 (1980), 499-512] 
  //with centroid E0 from E=a to b satisfying FractionGAMANAL(E0, -intfy, infty)=1
   
};



#endif