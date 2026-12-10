/// ****************************************************************
/// ** FILE: GUIgeometry.h
/// ** provides GUI for displaying the experimental setup
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#ifndef GeometryFrame_h
#define GeometryFrame_h 1

#include "TGFrame.h"
#include "TGTableLayout.h"
#include "TCanvas.h"
#include "TRootEmbeddedCanvas.h"
#include "TGeoBBox.h"
#include "TGeoManager.h"
#include "TGeoVolume.h"
#include "TGeoMaterial.h"
#include "TGeoMedium.h"
#include "TGeoMatrix.h"
#include "TView3D.h"
#include "TGButton.h"

#include <cmath>

#include "fitmanager3D.h"
#include "sessionhandler.h"
#include "readmatrix.h"

using std::ios;
using namespace std;

class GeometryFrame : public TGVerticalFrame
{
public:
  GeometryFrame(TGCompositeFrame* cont);
  
  ~GeometryFrame();
  
  void InitFriends();
  
  void DrawCircRecoilDet(Double_t theta1, Double_t theta2, Double_t phi1, Double_t phi2, Double_t d, Double_t xPos,Double_t yPos);
  
  void DrawRectRecoilDet(Double_t x1, Double_t x2, Double_t y1, Double_t y2, Double_t d, Double_t theta, Double_t phi, Double_t rot);

  void DrawTrace(Double_t vX, Double_t vY, Double_t vZ, Double_t theta, Double_t phi, Double_t IsBeamLike, Double_t scale);
  
  void DrawPoint(Double_t vX, Double_t vY, Double_t vZ, Color_t lcolor);
  
  void DrawCircGamDet(Double_t rad, Double_t dist, Double_t theta, Double_t phi);
  
  void DrawFullGamDet(Double_t theta1, Double_t theta2, Double_t phi1, Double_t phi2, Double_t dist, Color_t lcolor);
  
  ClassDef(GeometryFrame,0)

private:
    FitManager3D* fManager3D;
    SessionHandler* sHandler;
    MatrixReader* mReader;
    
    Double_t zAxisR;
    Double_t WorldSize;
    Double_t PI;
    
    int GamDetCounter, TraceCounter;
    
    TRootEmbeddedCanvas *geom_embcanvas;
    TCanvas *geom_canvas;
    
    TGeoManager* geoManager;
    TGeoVolume *WorldVol;
    TGeoMedium *med, *WorldMed;
  
};

#endif