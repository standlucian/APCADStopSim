/// ****************************************************************
/// ** FILE: GUIalign.h
/// ** provides GUI for setting, saving and loading energy offsets to
/// ** the gamma-ray spectra
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#ifndef AlignSpecFrame_h
#define AlignSpecFrame_h 1

#include <iostream>
#include <vector>

#include "TGFrame.h"
#include "TGTableLayout.h"
#include "TGListBox.h"
#include "TGButton.h"
#include "TGLabel.h"
#include "TGNumberEntry.h"

#include "fitmanager3D.h"


using std::ios;
using namespace std;

class FitManager3D;

class AlignSpecFrame : public TGVerticalFrame
{
public:
  AlignSpecFrame(TGCompositeFrame* cont);
  ~AlignSpecFrame();
  
  void ApplyVals();
  
  void ResetForm();
  
  void Import();
  
  void Export();
  
    //public objects: 

  ClassDef(AlignSpecFrame,0)

private:
  
  void InitFriends();
  
  FitManager3D* fManager3D;
  
  vector<TGHorizontalFrame*> FrameVec;
  vector<TGLabel*> LabelVec;
  vector<TGNumberEntryField*> NumberVec;
  
  TGTextButton *ApplyButton, *ClearButton, *ExportButton, *ImportButton;
    
};

#endif