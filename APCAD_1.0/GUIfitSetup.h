/// ****************************************************************
/// ** FILE: GUIfitSetup.h
/// ** provides GUI for setting fit options
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#ifndef FitSetupFrame_h
#define FitSetupFrame_h 1

#include <iostream>
#include <vector>
#include <iomanip>

#include "TGFrame.h"
#include "TGTableLayout.h"
#include "TGListBox.h"
#include "TGButton.h"
#include "TGLabel.h"
#include "TGNumberEntry.h"
#include "TGComboBox.h"

#include "readmatrix.h"
#include "fitmanager3D.h"
#include "sessionhandler.h"


using std::ios;
using namespace std;

class FitSetupFrame : public TGVerticalFrame
{
public:
  FitSetupFrame(TGCompositeFrame* cont);
  ~FitSetupFrame();
  
  void ToggleFeederContrib(int action);
  
  void ApplyNumThreads(int n);
  
  void ApplyPGphiOrder(int n);

  ClassDef(FitSetupFrame,0)

private:
  
  void InitFriends();
  
  SessionHandler* sHandler;
  FitManager3D* fManager3D;
  
  TGRadioButton *FeederPercentButton, *FeederCountsButton;
  TGNumberEntryField *MachinePrecNumber, *ErrDefNumber;
  TGCheckButton *TrackFitCheck, *SimFitAlignCheck;
  TGComboBox *TrackParCombo, *NumThreads_combo, *PGphi_combo;

  
    
};

#endif