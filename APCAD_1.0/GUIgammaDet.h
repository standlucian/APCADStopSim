/// ****************************************************************
/// ** FILE: GUIgammaDet.h
/// ** provides GUI for defining gamma-detectors
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#ifndef GammaDetFrame_h
#define GammaDetFrame_h 1

#include <iostream>

#include "TGFrame.h"
#include "TGTableLayout.h"
#include "TGComboBox.h"
#include "TGButton.h"
#include "TGNumberEntry.h"
#include "TCanvas.h"
#include "TRootEmbeddedCanvas.h"
#include "TGraph.h"
#include "TGButtonGroup.h"
#include "TGLabel.h"
#include "TH2.h"
#include "TBox.h"
#include "TArc.h"

#include "readmatrix.h"
#include "fitmanager3D.h"
#include "sessionhandler.h"

using std::ios;
using namespace std;

class GammaDetFrame : public TGVerticalFrame
{
public:
  GammaDetFrame(TGCompositeFrame* cont);
  
  ~GammaDetFrame();
  
  void ChooseGammaAngle(Int_t th);
  
  void ChooseGammaType(Int_t action);
  
  void ExportDets();
  
  void GammaFullGeAction(int what);
  
  void GammaFullGeUpdate();
  
  void GammaCylinderAction(int what);
  
  void GammaCylinderUpdate();
  
  void ImportDets();
  
  void SetGridSpacing();
  
  void WeightAngDist();

  ClassDef(GammaDetFrame,0)

private:
  
  void InitFriends();
  
  MatrixReader* mReader;
  SessionHandler* sHandler;
  FitManager3D* fManager3D;
  sessionInfo* sInfo;
  
  TH2F  *GammaSolidHist;
  TGCompositeFrame* container;
  
  Double_t PI;
  bool change;
    
    TGVerticalFrame *GammaSolid_vf1, *GammaSolid_chooseType_button_vf, *GammaSolid_GridSpace_vf, *GammaSolid_CheckBox_vf;
    TGHorizontalFrame *GammaSolid_hf1, *GammaSolid_hf2, *GammaSolid_set_hf, *GammaSolid_hf4, *GammaSolid_hf5, *GammaSolid_chooseType_hf, *GammaSolid_GridSpace_hf;
    TGComboBox *GammaSolid_theta_combo, *GammaSolid_remove_combo;
    TGTextButton *GammaSolid_GoThetaBack_button, *GammaSolid_GoThetaForward_button, *GammaSolid_GridSpace_button;
    TGLabel *GammaSolid_val1_label, *GammaSolid_val2_label, *GammaSolid_val3_label,*GammaSolid_GridSpace_label;
    TGNumberEntry *GammaSolid_val1_number, *GammaSolid_val2_number, *GammaSolid_val3_number,*GammaSolid_GridSpace_number;
    TGTextButton *GammaSolid_apply_button, *GammaSolid_reset_button, *GammaSolid_set_button, *GammaSolid_remove_button, *GammaSolid_import_button, *GammaSolid_export_button;
    TRootEmbeddedCanvas *GammaSolid_embcanvas;
    TCanvas *GammaSolid_canvas;
    TGraph *AngDistGraph;
    TGVButtonGroup *GammaSolid_chooseType_Bgroup;
    TGRadioButton *GammaSolid_chooseType_radio_fullGe, *GammaSolid_chooseType_radio_cylinder;
    TGGroupFrame *GammaSolid_gf;
    TGCheckButton *AngDist_useGammaSolid_check;
  
};

#endif