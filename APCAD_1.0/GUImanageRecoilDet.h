/// ****************************************************************
/// ** FILE: GUImanageRecoilDet.h
/// ** provides GUI for managing recoil detectors and setting hit-patterns
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#ifndef ManageRecoilDetFrame_h
#define ManageRecoilDetFrame_h 1

#include <iostream>
#include <cmath>
#include <vector>

#include "TGFrame.h"
#include "TGTableLayout.h"
#include "TGLabel.h"
#include "TGButton.h"
#include "TGListBox.h"

#include "readmatrix.h"
#include "fitmanager3D.h"
#include "sessionhandler.h"
#include "GUIdataFrame.h"

using std::ios;
using namespace std;

class ManageRecoilDetFrame : public TGVerticalFrame
{
public:
  ManageRecoilDetFrame(TGCompositeFrame* cont);
  
  ~ManageRecoilDetFrame();
  
  void DeleteRecoilCond();
  
  void AssignHitPat();
  
  void RemoveHitPat();
  
  void InitFriends();
  
  void DetSelect(Int_t id);

  ClassDef(ManageRecoilDetFrame,0)

private:
  
  MatrixReader* mReader;
  SessionHandler* sHandler;
  sessionInfo* sInfo;
  
  TGListBox *remove_recoil_listbox;
  TGLabel *remove_recoil_label;
  TGHorizontalFrame *remove_recoil_hf;
  TGTextButton *remove_recoil_remove_button;
  TGLabel *InfoLabel, *InfoLabel2;
    
  TH2F* HitPatHist;
 
  TRootEmbeddedCanvas *Plot_HitPat_embcanvas;
  TCanvas *Plot_HitPat_canvas;
  
};



/// HitPattern definition Window class

class HitPatDefWindow : public TGTransientFrame
{
public:
   HitPatDefWindow(const TGWindow *p, const TGWindow *main, Int_t* C1, Int_t* C2, Int_t* UW, bool circular);
  
  ~HitPatDefWindow();
  
  void ReadCombos();
  
  void Cancel();
  
  void ToggleUseWhich(int i);
  
  ClassDef(HitPatDefWindow,0)

private:
   Int_t *C1choice;
   Int_t *C2choice;
   Int_t *UseWhich;
   
   TGComboBox *C1Combo, *C2Combo, *C3Combo, *C4Combo;
  TGRadioButton *ApplyToWhichButton1, *ApplyToWhichButton2, *ApplyToWhichButton3;

};

#endif