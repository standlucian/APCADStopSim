/// ****************************************************************
/// ** FILE: GUIfitRegions.h
/// ** provides GUI for setting fit regions
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#ifndef FitRegionsFrame_h
#define FitRegionsFrame_h 1

#include <iostream>
#include <vector>
#include <algorithm>

#include "TGFrame.h"
#include "TGTableLayout.h"
#include "TH1.h"
#include "TList.h"
#include "TGButton.h"
#include "TRootEmbeddedCanvas.h"
#include "TCanvas.h"
#include "TGComboBox.h"
#include "TLine.h"
#include "TBox.h"
#include "TFrame.h"

#include "fitmanager3D.h"
#include "sessionhandler.h"

using std::ios;
using namespace std;

class FitRegionsFrame : public TGVerticalFrame
{
public:
  FitRegionsFrame(TGCompositeFrame* cont);
  
  ~FitRegionsFrame();
  
  void InitFriends();
  
  void FitRegionsClear(bool all);
  
  void FitRegionsSelectAngle(int i);
  
  void SetFitRegionsAuto();
  
  void SetFitRegionsEvent(Int_t event, Int_t px, Int_t py, TObject *);
  
  void SetFitRegionsForAll();
  
  void UpdateFitRegionLines(bool resize);
  
  void SliderMoved();
  
  void GetSize();

  ClassDef(FitRegionsFrame,0)

private:
    FitManager3D* fManager3D;
    SessionHandler* sHandler;

    TH1F* datahist;
    
    Int_t X1, X2;
    Double_t Y1, Y2;
    
    vector<Double_t>::iterator SFR_moved_iter;
    bool SFR_moving;
    
    TRootEmbeddedCanvas *FitRegions_embcanvas;
    TCanvas *FitRegions_canvas;    
    TGComboBox *FitRegions_AngleSelect_Combo;
    TGTextButton *FitRegions_ClearAll_button, *GoThetaBack_button, *GoThetaForward_button, *FitRegions_SetForAll_button, *FitRegions_AutoSet_button;
    TGTextButton *FitRegions_ClearThis_button;
    TGDoubleHSlider *Hslider;  
};

#endif