/// ****************************************************************
/// ** FILE: GUIrecoilDet.h
/// ** provides GUI for particle detector definition
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#ifndef RecoilDetFrame_h
#define RecoilDetFrame_h 1

#include <iostream>
#include <vector>

#include "TGFrame.h"
#include "TGTableLayout.h"
#include "TGListBox.h"
#include "TGButton.h"
#include "TGLabel.h"
#include "TGNumberEntry.h"

#include "readmatrix.h"
#include "fitmanager3D.h"
#include "sessionhandler.h"


using std::ios;
using namespace std;

class RecoilDetFrame : public TGVerticalFrame
{
public:
  RecoilDetFrame(TGCompositeFrame* cont);
  ~RecoilDetFrame();
  
  void ApplyPartCondVals(int type);
  
  void ClearForm();
  
    //public objects: 
    TGNumberEntry *ThetaMinNumber, *ThetaMaxNumber, *PhiMinNumber, *PhiMaxNumber;
    TGNumberEntryField *CircDistNumber, *CircPosNumberX, *CircPosNumberY;
    TGNumberEntryField *rect_recoil_x1_number, *rect_recoil_y1_number, *rect_recoil_x2_number, *rect_recoil_y2_number;
    TGNumberEntryField *rect_recoil_normal_theta_number, *rect_recoil_normal_phi_number;
    TGNumberEntryField *rect_recoil_rot_number, *rect_recoil_dist_number;

  ClassDef(RecoilDetFrame,0)

private:
  
  void InitFriends();
  
  MatrixReader* mReader;
  SessionHandler* sHandler;
  FitManager3D* fManager3D;
  
    //circular detector
    TGVerticalFrame *circ_recoil_vf2;
    TGHorizontalFrame *circ_recoil_action_hf, *circ_recoil_theta_hf, *circ_recoil_phi_hf, *circ_recoil_dist_hf, *circ_recoil_pos_hf;
    TGGroupFrame *circ_recoil_gf;
    TGTextButton *circ_recoil_apply_button, *circ_recoil_reset_button;
    TGLabel *circ_recoil_ThetaLabel, *circ_recoil_PhiLabel, *circ_recoil_ThetaLabel2, *circ_recoil_PhiLabel2, *circ_recoil_DistLabel, *circ_recoil_PosLabel;
    //choose beam- or target-like ion
    TGRadioButton *UseBeamLike, *UseTargetLike;
    TGGroupFrame *choose_BeamTarget_gf;
    TGVButtonGroup *trackBGroup;
    //rectangular detector
    TGGroupFrame *rect_recoil_gf;
    TGHorizontalFrame *rect_recoil_hf1, *rect_recoil_hf2, *rect_recoil_hf3, *rect_recoil_hf4, *rect_recoil_hf5, *rect_recoil_hf6;
    TGLabel *rect_recoil_label;
    TGLabel *rect_recoil_x1_label, *rect_recoil_y1_label, *rect_recoil_x2_label, *rect_recoil_y2_label;
    TGLabel *rect_recoil_normal_label, *rect_recoil_normal_label2, *rect_recoil_normal_label3, *rect_recoil_normal_label4;
    TGLabel *rect_recoil_normal_label5, *rect_recoil_normal_label6;
    TGLabel *rect_recoil_dist_label, *rect_recoil_dist_label2;
    TGTextButton *rect_recoil_apply_button, *rect_recoil_clear_button;
    
};

#endif