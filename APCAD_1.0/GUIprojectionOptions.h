/// ****************************************************************
/// ** FILE: GUIprojectionOptions.h
/// ** provides GUI for setting options for ion trace projections
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#ifndef ProjectOptionsFrame_h
#define ProjectOptionsFrame_h 1

#include <iostream>
#include <cmath>
#include <vector>

#include "TGFrame.h"
#include "TGTableLayout.h"
#include "TGLabel.h"
#include "TGButton.h"
#include "TGListBox.h"
#include "TGSlider.h"

#include "readmatrix.h"
#include "fitmanager3D.h"
#include "sessionhandler.h"

using std::ios;
using namespace std;

class ProjectOptionsFrame : public TGVerticalFrame
{
public:
  ProjectOptionsFrame(TGCompositeFrame* cont);
  
  ~ProjectOptionsFrame();
  
  void InitFriends();
  
  void ToggleExitVelDopplerCorr();
  
  void Apply();
  
  void ApplyNumThreads(Int_t nT);
  
  void ApplyPGphi(Int_t nP);
  
  void ToggleBetaMeasured(Int_t ind);
  
  void NumTracesSliderMoved(Int_t np);

  ClassDef(ProjectOptionsFrame,0)

private:
  
  MatrixReader* mReader;
  SessionHandler* sHandler;
  FitManager3D* fManager3D;
  sessionInfo* sInfo;
  
  TGNumberEntryField *tMaxNumber, *tResNumber, *ExitVelFixedValNumber;
  TGNumberEntryField *ExitVelErrorNumber, *ExitVelOffsetNumber, *DeExcPositionOffsetNumber, *TargetLongPosNumber, *BeamPosXNumber, *BeamPosYNumber, *PosResNumber;
  TGCheckButton *ExitVelDopplerCorrButton, *IonVectorMeasuredButton;
  TGRadioButton *BetaMeasuredButton, *BetaFixedButton;
  TGCheckButton *VertexKnown_check;
  
  TGComboBox *NumThreads_combo, *PGphi_combo;
  
  TGLabel *ExitVelErrorLabel, *ExitVelErrorLabel2, *ExitVelOffsetLabel, *DeExcPositionOffsetLabel, *DeExcPositionOffsetLabel2, *NumTracesLabel;
  TGLabel *TargetLongPosLabel, *TargetLongPosLabel2, *BeamPosLabel, *BeamPosLabel2, *NumThreadsGFrameLabel2, *ExitVelFixedValLabel, *ExitVelFixedValLabel2;
  
  TGHSlider *NumTracesSlider;
  
  bool BetaMeasured, DopplerCorr;
  
  int TotalTraces;
  
};

#endif