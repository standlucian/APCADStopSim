/// ****************************************************************
/// ** FILE: GUIexcludeAngles.h
/// ** provides GUI for excluding polar angles from fit
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#ifndef ExcludeAnglesFrame_h
#define ExcludeAnglesFrame_h 1

#include <iostream>

#include "TGFrame.h"
#include "TGTableLayout.h"
#include "TGComboBox.h"
#include "TGListBox.h"
#include "TGButton.h"
#include "TGFont.h"

#include "fitmanager3D.h"

using std::ios;
using namespace std;

class ExcludeAnglesFrame : public TGVerticalFrame
{
public:
  ExcludeAnglesFrame(TGCompositeFrame* cont);
  
  ~ExcludeAnglesFrame();
  
  void InitFriends();
  
  void InclAll();
  
  void ExclAll();
  
  void SetState(int sel);
  
  void Update();

  ClassDef(ExcludeAnglesFrame,0)

private:
    FitManager3D* fManager3D;
    
    TGHorizontalFrame *exclude_hf, *ExclAng_ActOnAll_hf;
    TGListBox *active_list, *inactive_list;
    TGTextButton *includeAll_button, *excludeAll_button;
  
};

#endif