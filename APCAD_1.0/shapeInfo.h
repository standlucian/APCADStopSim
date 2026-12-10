/// ****************************************************************
/// ** FILE: shapeInfo.h
/// ** holds information about and spectra of one lineshape
/// ** (can be LOI or any contaminant)
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#ifndef ShapeInfo_h
#define ShapeInfo_h 1

#include "shapeCalculator.h"

struct AngDistStruct;

class ShapeInfo {	//contains all info for a lineshape, except for response and background
public:
  
  //default contructor
//   ShapeInfo(){ShapeInfo(true, true, false);};
  
  //constructor
  ShapeInfo(bool vis, bool lLived, bool sLived, bool stpd);
  
  //delete an angular distribution object
  void DeleteAngDist(AngDistStruct *AngDist);
  
  //destructor
  ~ShapeInfo();
  
  Double_t E0;
  Double_t Norm;
  Double_t tau;
  vector<Double_t> 	FeedingTimes;
  vector<Double_t> 	FeedingIntensities;
  vector<AngDistStruct*>	FedPartAngDists;		//angular distribution of the fed part of the lineshape
  vector<d_data*>	FedPartDecayFuncs;	//decay functions of the fed part of the lineshape
  vector<bool>		FedPartHasAngDist;
  vector<Int_t>		FeederNPars;
  vector<ShapeInfo*>	FeedingPointers;
  gammaSpec *s3D;
  d_data* dFunc;
  DopplerShiftDist** sDist;
  bool visible;
  bool LongLived;
  bool ShortLived;
  bool Stopped;
  AngDistStruct* AngDist;
  const Double_t* ParArr;
  int nPars;
  int nParsShape;
  int nThetaBins;
  
  bool Radio;
  
  bool NeedsUpdate;	//flag whether shape has to be calculated
};

#endif