/// ****************************************************************
/// ** FILE: GUIbgFit.h
/// ** provides GUI for fitting background
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#ifndef BGfitFrame_h
#define BGfitFrame_h 1

#include <iostream>
#include <vector>
#include <algorithm>
#include <typeinfo>

#include "fitmanager3D.h"
#include "sessionhandler.h"

#include "TGFrame.h"
#include "TGTableLayout.h"
#include "TH1.h"
#include "TRootEmbeddedCanvas.h"
#include "TGLabel.h"
#include "TGComboBox.h"
#include "TGButton.h"
#include "TGNumberEntry.h"
#include "TCanvas.h"
#include "TRootEmbeddedCanvas.h"
#include "TLine.h"
#include "TBox.h"
#include "TFrame.h"
#include <TSystem.h>
#include <TApplication.h>

using std::ios;
using namespace std;

class BGfitFrame : public TGVerticalFrame
{
public:
  BGfitFrame(TGCompositeFrame* cont);
  
  ~BGfitFrame();
  
  void InitFriends();
  
  void ApplyBGpars();
  
  void DrawBG();
  
  void FitBGallRegionsAllAngles();
  
  void FitBGallRegions();
  
  void FitBG(Int_t tBin=-1, Int_t BGregion=-1, Bool_t UseCurPars=kTRUE, Bool_t verbose=kTRUE);
  
  void SetBGoneAngle(Int_t tBin=-1, Int_t BGregion=-1, Bool_t draw=kTRUE);
  
  void SetBGallAngles();
  
  void EstimateStartVals();
  
  void GetSize();
  
  void SetBGangle(Int_t id);
  
  void AddBGregion();
  
  void UpdateBGregionCombo();
  
  void BGregionChange(int dir);
  
  void CopyBGregions();
  
  void RemoveBGregion(Int_t index);
  
  void RemoveBGregionButton();
  
  void SetBGFitRegions(Int_t event, Int_t px, Int_t py, TObject *);

  void UpdateBGFitRegionLines(bool resize);
  
  void DeleteFitRegions();
  
  void UpdateGUIvalues();
  
  void ToggleSimFit();
  
  void CopyFitRegions();
  
  void SliderMoved();
  
  void KeyHit(Int_t key){cout << "Key '" << key << "'" << endl;};

  ClassDef(BGfitFrame,0)

private:
  
    FitManager3D* fManager3D;
    SessionHandler* sHandler;
    sessionInfo* sInfo;
    
    string tmp_string;
  
    TH1F *datahist, *bghist;
  
    TGHorizontalFrame *FitBGaction_hf, *FitBGaction_hf2, *FitBGaction_hf3;
    TRootEmbeddedCanvas *FitBGaction_embcanvas;
    TGGroupFrame *BGfitFunctionGFrame;
    TCanvas *FitBGaction_canvas;
    TGLabel *FitBGaction_LabelAngle, *FitBGaction_LabelFFunc;
    TGComboBox *FitBGaction_selAngle, *BGregionsSel;
    TGNumberEntry *FitBGaction_bgo;
    TGTextButton *FitBGaction_ApplyButton, *FitBGaction_FitButton, *FitBGaction_ResetButton, *FitBGaction_EstimateButton, *FitBGaction_DeleteFitRegionsButton;
    TGTextButton *FitBGaction_SetForAllButton, *FitBGaction_CopyFitRegionsButton, *FitBGaction_GoThetaForward_button, *FitBGaction_GoThetaBack_button;
    TGTextButton *FitBGaction_FitAllRegionsButton, *FitBGaction_FitAllRegionsAllAnglesButton;
    TGCheckButton *SimFitBGcheck;
    vector<TGNumberEntryField*> FitBGaction_BGpars;
    vector<TGLabel*> FitBGaction_BGparsText;
    TGDoubleHSlider *Hslider;
    
    int last_bgo;       //bg polynomial order used in the last fit
    int BG_AngleSel;
    int BG_RegionSel;
    
    //Set BG Fit Regions
    vector<Double_t> BGborders_vector;
    vector<Double_t>::iterator SFR_moved_iter;
    bool SFR_moving;
    
    Int_t X1, X2;
    Double_t Y1, Y2;
  
};

#endif