/// ****************************************************************
/// ** FILE: shapeCalcTask.h
/// ** calculates lineshapes from decay curves and other parameters
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#ifndef shapeCalcTask_h
#define shapeCalcTask_h 1

#include "readmatrix.h"
#include "fitmanager3D.h"
#include "decayhandler.h"
#include "gammaSpec.h"
#include "detResponse.h"
#include "shapeInfo.h"
#include "shapeCalculator.h"

/// ///////////////////////////////////////////
/// ShapeCalcTask doing the calculation of a shape for one angle-bin in one Thread
/// ///////////////////////////////////////////

class ShapeCalculator;
class ShapeInfo;
struct AngDistStruct;

class ShapeCalcTask{

public:
      //cstr
      ShapeCalcTask(ShapeInfo* sInfo, int tBin, bool allShapes);
      //dstr
      ~ShapeCalcTask();
  
      char msg[256];
   
private:
  
  void GetShiftDist(d_data* dFunc, AngDistStruct *AngDist, DopplerShiftDist** sDist);
  void GetLongLivedShiftDist(Double_t n_counts, AngDistStruct *AngDist, DopplerShiftDist** sDist);
  
  void CalcFromShiftDist(Double_t E0, DopplerShiftDist** sDist, gammaSpec *s3D);
  
  
  void ProcessShapeInfo(ShapeInfo* SInfo);
  
  FitManager3D* fManager3D;
  MatrixReader* mReader;
  DetResponse* DetResp;
  
//   ShapeCalcJob* thisShapeCalcJob;
  ShapeInfo *SI;
  int thetaBin;
  Double_t *RespPars;
  Double_t eAlign;
  
  bool CalcAllShapes;
  
};

#endif
