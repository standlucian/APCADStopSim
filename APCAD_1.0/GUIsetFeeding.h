/// ****************************************************************
/// ** FILE: GUIsetFeeding.h
/// ** provides GUI for feeder definition
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#ifndef SetFeedingFrame_h
#define SetFeedingFrame_h 1

#include <iostream>

#include "TGFrame.h"
#include "TGTableLayout.h"
#include "TGButton.h"
#include "TGButtonGroup.h"

#include "fitmanager3D.h"
#include "sessionhandler.h"

using std::ios;
using namespace std;

struct FeederStruct;

class SetFeedingFrame : public TGVerticalFrame
{
public:
  SetFeedingFrame(TGCompositeFrame* cont);
  
  ~SetFeedingFrame();
  
  void InitFriends();
  
  void SelectShape(Int_t shape);
  
  void SelectFeeder(Int_t feeder);
  
  void AddFeeder();
  
  void DeleteFeeder();
  
  void ToggleCheck(Int_t sel);
  
  void ApplyVals();
  
  void ResetVals();

  ClassDef(SetFeedingFrame,0)

private:
    FitManager3D* fManager3D;
    SessionHandler* sHandler;
    sessionInfo* sInfo;
    
    FeederStruct *fStruct;
    vector<TGHorizontalFrame*> Fit_pars_hf;
    vector<TGNumberEntryField*> Fit_pars_val; 
    vector<TGLabel*>  Fit_pars_text;
    
    TGListBox *LineSelectList, *FeederSelectList;
    TGCheckButton *IsVisibleCheck, *OwnAngDistCheck, *IsLongLivedCheck;
    TGTextButton *AddButton, *RemoveButton;
    TGTextButton *ApplyButton, *ResetButton;
    
    TGVerticalFrame *Fit_pars_VFrame,*FeederParVFrame1;
    TGCanvas *Fit_pars_Can; 
    
};

#endif